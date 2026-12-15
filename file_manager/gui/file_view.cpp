#include "gui/file_view.hpp"

#include <QAction>
#include <QGuiApplication>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QMenu>
#include <QModelIndex>

#include "controllers/context_menu_controller.hpp"
#include "controllers/file_actions.hpp"
#include "controllers/folder_item_counter.hpp"
#include "controllers/path_conversion.hpp"
#include "core/context_menu_action_state.hpp"
#include "core/folder_fallback.hpp"
#include "core/icon_size.hpp"
#include "gui/file_context_menu.hpp"
#include "gui/file_header_view.hpp"
#include "gui/file_row_delegate.hpp"
#include "gui/file_tile_delegate.hpp"
#include "gui/properties_dialog.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

FileView::FileView(QWidget* parent)
    : QWidget(parent)
{
    // --- Model ---
    model_ = new QFileSystemModel(this);
    model_->setRootPath(QString());
    model_->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);

    // --- Proxy (cut-state visual indicator) ---
    proxy_ = new CutStateProxyModel(this);
    proxy_->setSourceModel(model_);

    // --- Views ---
    tableView_ = new QTableView(this);
    tableView_->setModel(proxy_);

    listView_ = new QListView(this);
    listView_->setModel(proxy_);

    // --- Stacked widget + layout ---
    stack_ = new QStackedWidget(this);
    stack_->addWidget(tableView_);   // index 0
    stack_->addWidget(listView_);    // index 1

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(stack_);
    setLayout(layout);

    // --- QTableView configuration (FM / File row list) ---
    tableView_->setObjectName(QStringLiteral("fileTable"));
    tableView_->setHorizontalHeader(new FileHeaderView(tableView_));
    const FileRowDelegate::Source itemSource{
        [this](const QModelIndex& idx) { return model_->fileInfo(proxy_->mapToSource(idx)); },
        [](const QModelIndex& idx) { return idx.data(CutStateProxyModel::IsCutRole).toBool(); },
    };
    tableView_->setItemDelegate(new FileRowDelegate(tableView_, itemSource));
    tableView_->setFrameShape(QFrame::NoFrame);
    tableView_->setShowGrid(false);
    tableView_->setWordWrap(false);
    tableView_->setAlternatingRowColors(false);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setSortingEnabled(true);
    tableView_->verticalHeader()->setVisible(false);
    // Name takes the spare width so Size stays against the right edge.
    tableView_->horizontalHeader()->setStretchLastSection(false);
    tableView_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    // Design column order: Name, Kind, Modified, Size. Only the visual order
    // changes; logical columns stay QFileSystemModel's (0 Name, 1 Size,
    // 2 Type, 3 Date Modified), so sorting and tests by column number work.
    QHeaderView* header = tableView_->horizontalHeader();
    header->moveSection(header->visualIndex(2), 1);  // Kind after Name
    header->moveSection(header->visualIndex(3), 2);  // Modified after Kind
    tableView_->sortByColumn(0, Qt::AscendingOrder);
    connect(header, &QHeaderView::sortIndicatorChanged, this, &FileView::sortChanged);

    // --- Grid (FM / File tile) ---
    listView_->setObjectName(QStringLiteral("fileGrid"));
    listView_->setViewMode(QListView::IconMode);
    folderCounts_ = new FolderItemCounter(this);
    folderCounts_->setFilters(model_->filter());
    listView_->setItemDelegate(new FileTileDelegate(listView_, itemSource,
        [this](const QModelIndex& idx) {
            return folderCounts_->count(model_->filePath(proxy_->mapToSource(idx)));
        }));
    connect(folderCounts_, &FolderItemCounter::counted, this, [this](const QString& path) {
        listView_->update(proxy_->mapFromSource(model_->index(path)));
    });
    // The model watches only the shown folder: a change inside a subfolder is
    // missed until the user comes back or refreshes.
    connect(model_, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex& topLeft, const QModelIndex& bottomRight) {
                for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
                    folderCounts_->invalidate(model_->filePath(topLeft.siblingAtRow(row)));
            });
    listView_->setFrameShape(QFrame::NoFrame);
    listView_->setMovement(QListView::Static);  // icon mode lets tiles be dragged around otherwise
    listView_->setResizeMode(QListView::Adjust);
    listView_->setUniformItemSizes(true);
    listView_->setSpacing(Theme::instance().space(8));
    listView_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    // Whole rows, and the table's selection model: selectedRows(0) sees grid
    // picks, and the selection survives switching views.
    listView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    listView_->setSelectionModel(tableView_->selectionModel());
    setGridIconSize(display::iconPixels(display::IconSize::Medium));

    // --- Density (row height) from the theme ---
    applyThemeMetrics();
    connect(&Theme::instance(), &Theme::changed, this, &FileView::applyThemeMetrics);

    // --- Selection summary for the status line ---
    connect(tableView_->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &FileView::emitSelectionSummary);

    // --- Default state ---
    viewMode_     = ViewMode::Table;
    setFocusProxy(tableView_);  // focusing the FileView focuses the active list

    // --- Click / double-click connections (which one opens is a setting) ---
    const auto onClicked = [this](const QModelIndex& index) {
        // A Ctrl/Shift/Cmd click adds to the selection, so it never opens.
        const auto extend = Qt::ControlModifier | Qt::ShiftModifier | Qt::MetaModifier;
        if (singleClickOpen_ && !(QGuiApplication::keyboardModifiers() & extend))
            onItemActivated(index);
    };
    const auto onDoubleClicked = [this](const QModelIndex& index) {
        if (!singleClickOpen_)  // the first click already opened it
            onItemActivated(index);
    };
    connect(tableView_, &QTableView::clicked, this, onClicked);
    connect(listView_, &QListView::clicked, this, onClicked);
    connect(tableView_, &QTableView::doubleClicked, this, onDoubleClicked);
    connect(listView_, &QListView::doubleClicked, this, onDoubleClicked);

    // --- Directory loaded → status signal ---
    connect(model_, &QFileSystemModel::directoryLoaded,
            this, &FileView::onDirectoryLoaded);

    // --- Context menus (built once, reused per right-click) ---
    menus_ = new FileContextMenu(this);
    actions_ = new FileActions(*this, this);

    connect(menus_, &FileContextMenu::openRequested,       actions_, &FileActions::onOpen);
    connect(menus_, &FileContextMenu::openWithRequested,   actions_, &FileActions::onOpenWith);
    connect(menus_, &FileContextMenu::copyRequested,       actions_, &FileActions::onCopy);
    connect(menus_, &FileContextMenu::cutRequested,        actions_, &FileActions::onCut);
    connect(menus_, &FileContextMenu::pasteRequested,      actions_, &FileActions::onPaste);
    connect(menus_, &FileContextMenu::renameRequested,     actions_, &FileActions::onRename);
    connect(menus_, &FileContextMenu::deleteRequested,     actions_, &FileActions::onDelete);
    connect(menus_, &FileContextMenu::newFolderRequested,  actions_, &FileActions::onNewFolder);
    connect(menus_, &FileContextMenu::propertiesRequested, actions_, &FileActions::onProperties);

    connect(menus_, &FileContextMenu::sortRequested, this, &FileView::setSortColumn);
    connect(menus_, &FileContextMenu::listViewRequested,
            this, [this] { setViewMode(ViewMode::Table); });
    connect(menus_, &FileContextMenu::gridViewRequested,
            this, [this] { setViewMode(ViewMode::Grid); });
    connect(menus_, &FileContextMenu::comingSoonRequested, this, &FileView::comingSoonRequested);
    connect(menus_, &FileContextMenu::folderPropertiesRequested,
            actions_, &FileActions::onFolderProperties);

    // --- Right-click: the controller decides, the menus draw ---
    menuController_ = new ContextMenuController(*this, *actions_, this);
    connect(menuController_, &ContextMenuController::actionStateChanged,
            menus_, &FileContextMenu::applyActionState);
    connect(menuController_, &ContextMenuController::folderPropertiesEnabledChanged,
            menus_, &FileContextMenu::setFolderPropertiesEnabled);
    connect(menuController_, &ContextMenuController::itemMenuRequested,
            this, [this](const QPoint& global) { menus_->itemMenu()->exec(global); });
    connect(menuController_, &ContextMenuController::backgroundMenuRequested,
            this, [this](const QPoint& global) { menus_->backgroundMenu()->exec(global); });
    connect(menus_, &FileContextMenu::backgroundMenuAboutToShow, this, [this] {
        menuController_->prepareBackgroundMenu();
        syncSortMenu();  // sort state lives in the table header
        menus_->syncViewMode(viewMode_ == ViewMode::Grid);
    });

    // Show Hidden Files: added to this widget so its shortcut works while
    // the window is active.
    menus_->showHiddenAction()->setChecked(showHiddenFiles());
    connect(menus_, &FileContextMenu::showHiddenToggled, this, &FileView::setShowHiddenFiles);
    addAction(menus_->showHiddenAction());

    // --- Context menu policy on both views ---
    tableView_->setContextMenuPolicy(Qt::CustomContextMenu);
    listView_->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(tableView_, &QWidget::customContextMenuRequested,
            this, [this](const QPoint& pos) { menuController_->handleRequest(tableView_, pos); });
    connect(listView_, &QWidget::customContextMenuRequested,
            this, [this](const QPoint& pos) { menuController_->handleRequest(listView_, pos); });
}

FileView::~FileView() = default;

void FileView::applyHistoryPosition()
{
    const QString path = currentPath();
    const QModelIndex sourceRoot = model_->index(path);
    const QModelIndex proxyRoot = proxy_->mapFromSource(sourceRoot);
    tableView_->setRootIndex(proxyRoot);
    listView_->setRootIndex(proxyRoot);
    folderCounts_->setFolder(path);

    emit pathChanged(path);

    // Emit capability signals only when their value flips relative to the
    // last emitted value (tracked via prevCanGo*_ cached members).
    const bool newCanGoBack    = history_.canGoBack();
    const bool newCanGoForward = history_.canGoForward();
    const bool newCanGoUp      = history_.canGoUp();

    if (newCanGoBack != prevCanGoBack_) {
        prevCanGoBack_ = newCanGoBack;
        emit canGoBackChanged(newCanGoBack);
    }
    if (newCanGoForward != prevCanGoForward_) {
        prevCanGoForward_ = newCanGoForward;
        emit canGoForwardChanged(newCanGoForward);
    }
    if (newCanGoUp != prevCanGoUp_) {
        prevCanGoUp_ = newCanGoUp;
        emit canGoUpChanged(newCanGoUp);
    }
}

void FileView::navigateTo(const QString& path)
{
    if (!FileActions::folderExists(path))
        return;

    history_.push(toPath(path));  // discards forward entries
    applyHistoryPosition();
}

QString FileView::currentPath() const
{
    return toQString(history_.current());
}

void FileView::setViewMode(ViewMode mode)
{
    if (mode == viewMode_)
        return;
    // Hiding the focused view would move focus elsewhere: hand it over.
    const bool hadFocus = activeView()->hasFocus();
    stack_->setCurrentIndex(mode == ViewMode::Table ? 0 : 1);
    viewMode_ = mode;
    setFocusProxy(activeView());
    if (hadFocus)
        activeView()->setFocus(Qt::OtherFocusReason);
    emit viewModeChanged(mode);
}

ViewMode FileView::currentViewMode() const
{
    return viewMode_;
}

int FileView::sortColumn() const
{
    return tableView_->horizontalHeader()->sortIndicatorSection();
}

Qt::SortOrder FileView::sortOrder() const
{
    return tableView_->horizontalHeader()->sortIndicatorOrder();
}

void FileView::setSortColumn(int column, Qt::SortOrder order)
{
    // The table sorts the shared model (its header keeps the indicator), so
    // this also orders the grid while the table is hidden.
    tableView_->sortByColumn(column, order);
}

void FileView::goBack()
{
    if (history_.back())
        applyHistoryPosition();
}

void FileView::goForward()
{
    if (history_.forward())
        applyHistoryPosition();
}

void FileView::goUp()
{
    const fs::path up = parentFolder(history_.current());
    if (!up.empty())
        navigateTo(toQString(up));
}
void FileView::refresh()
{
    const QString path = currentPath();
    if (path.isEmpty()) return;

    // The folder may have been deleted since it was opened: fall back to its parent.
    const fs::path shown = folderToShow(history_.current(), [](const fs::path& p) {
        return FileActions::folderExists(toQString(p));
    });
    if (shown.empty())
        return;  // neither it nor its parent exists: give up silently
    if (shown != history_.current()) {
        navigateTo(toQString(shown));
        return;
    }

    // Force the model to re-read this directory.  setRootPath("") then back to
    // the current path triggers QFileSystemModel::directoryLoaded which fires
    // statusChanged via our existing onDirectoryLoaded slot.
    model_->setRootPath(QString());
    model_->setRootPath(path);
    folderCounts_->clear();

    // Re-set root indexes so the views display the freshly-reloaded data.
    const QModelIndex sourceRoot = model_->index(path);
    const QModelIndex proxyRoot = proxy_->mapFromSource(sourceRoot);
    tableView_->setRootIndex(proxyRoot);
    listView_->setRootIndex(proxyRoot);
}

// Double-click handler: opens the entry like the Open menu item (folders
// in the view, files in their default application). Connected to both
// tableView_ and listView_ (the grid) in the constructor.
void FileView::onItemActivated(const QModelIndex& index)
{
    if (!index.isValid())
        return;
    actions_->openPath(model_->filePath(proxy_->mapToSource(index)));
}

void FileView::onDirectoryLoaded(const QString& path)
{
    // Count subdirectories and files in the loaded directory
    int dirCount  = 0;
    int fileCount = 0;

    const QModelIndex parent = model_->index(path);
    const int rows = model_->rowCount(parent);
    for (int i = 0; i < rows; ++i) {
        const QModelIndex child = model_->index(i, 0, parent);
        if (model_->isDir(child))
            ++dirCount;
        else
            ++fileCount;
    }

    emit statusChanged(dirCount, fileCount);
}

// Checks the sort the table shows now; clicking a column header changes it too.
void FileView::setVisibleColumns(const std::array<bool, 4>& visible)
{
    for (int column = 1; column < int(visible.size()); ++column)
        tableView_->setColumnHidden(column, !visible[column]);
}

void FileView::syncSortMenu()
{
    const QHeaderView* header = tableView_->horizontalHeader();
    menus_->syncSort(header->sortIndicatorSection(), header->sortIndicatorOrder());
}

void FileView::setShowHiddenFiles(bool show)
{
    menus_->showHiddenAction()->setChecked(show);
    QDir::Filters filter = model_->filter();
    if (filter.testFlag(QDir::Hidden) == show)
        return;
    filter.setFlag(QDir::Hidden, show);
    model_->setFilter(filter);
    folderCounts_->setFilters(filter);
    // The model re-filters loaded folders without a new directoryLoaded.
    if (!currentPath().isEmpty())
        onDirectoryLoaded(currentPath());
    emit showHiddenFilesChanged(show);
}

bool FileView::showHiddenFiles() const
{
    return model_->filter().testFlag(QDir::Hidden);
}

void FileView::newFile(const QString& templatePath)
{
    actions_->newFile(templatePath);
}

FileOperationQueue* FileView::operationQueue() const
{
    return actions_->queue();
}

void FileView::onCopy()      { actions_->onCopy(); }
void FileView::onPaste()     { actions_->onPaste(); }
void FileView::onDelete()    { actions_->onDelete(); }
void FileView::onNewFolder() { actions_->onNewFolder(); }
void FileView::onOpen()      { actions_->onOpen(); }
void FileView::onOpenWith()  { actions_->onOpenWith(); }
void FileView::onProperties() { actions_->onProperties(); }

void FileView::setCutPaths(const QStringList& paths)
{
    proxy_->setCutPaths(QSet<QString>(paths.begin(), paths.end()));
}

void FileView::clearCutPaths()
{
    proxy_->clearCutPaths();
}

bool FileView::showProperties(const QString& path)
{
    return PropertiesDialog::showFor(path, this);
}

QWidget* FileView::dialogParent()
{
    return this;
}

QStringList FileView::selectedPaths() const
{
    QStringList paths;
    QAbstractItemView* view = activeView();
    if (!view || !view->selectionModel())
        return paths;

    const QModelIndexList rows = view->selectionModel()->selectedRows(0);
    for (const QModelIndex& proxyIdx : rows) {
        const QModelIndex sourceIdx = proxy_->mapToSource(proxyIdx);
        paths << model_->filePath(sourceIdx);
    }
    return paths;
}

QFileInfoList FileView::selectedInfos() const
{
    QFileInfoList infos;
    QAbstractItemView* view = activeView();
    if (!view || !view->selectionModel())
        return infos;
    for (const QModelIndex& row : view->selectionModel()->selectedRows(0))
        if (row.parent() == view->rootIndex())  // selection survives leaving the folder
            infos << model_->fileInfo(proxy_->mapToSource(row));
    return infos;
}

QAbstractItemView* FileView::activeView() const
{
    return (stack_->currentIndex() == 0)
        ? static_cast<QAbstractItemView*>(tableView_)
        : static_cast<QAbstractItemView*>(listView_);
}

ContextMenuActionState FileView::currentActionState() const
{
    return menuController_->actionState();
}

void FileView::applyThemeMetrics()
{
    // QTableView rows are sized by the vertical header, not by ::item QSS.
    QHeaderView* rows = tableView_->verticalHeader();
    const int rowHeight = Theme::instance().metrics().rowHeight;
    rows->setMinimumSectionSize(rowHeight);
    rows->setDefaultSectionSize(rowHeight);
    rows->setSectionResizeMode(QHeaderView::Fixed);

    // Column widths follow the design's text widths plus row padding.
    for (int column = 0; column < model_->columnCount(); ++column)
        tableView_->setColumnWidth(column, FileRowDelegate::columnWidth(column));
    QHeaderView* header = tableView_->horizontalHeader();
    header->setFixedHeight(header->sizeHint().height());
    const int icon = WorkspaceLayout::kNavIconSize;
    tableView_->setIconSize(QSize(icon, icon));
}

void FileView::setGridIconSize(int pixels)
{
    listView_->setIconSize(QSize(pixels, pixels));  // the tile delegate sizes tiles from it
}

int FileView::itemCount() const
{
    const QModelIndex root = model_->index(currentPath());
    return root.isValid() ? model_->rowCount(root) : 0;
}

void FileView::emitSelectionSummary()
{
    const QModelIndexList rows = tableView_->selectionModel()->selectedRows(0);
    qint64 bytes = 0;
    for (const QModelIndex& row : rows) {
        const QModelIndex src = proxy_->mapToSource(row);
        if (!model_->isDir(src)) bytes += model_->size(src);
    }
    emit selectionSummaryChanged(rows.size(), bytes);
}
