#include "gui/file_view.hpp"

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QMenu>
#include <QModelIndex>

#include "controllers/file_actions.hpp"
#include "gui/context_menu_action_state.hpp"
#include "gui/file_context_menu.hpp"
#include "gui/file_header_view.hpp"
#include "gui/file_row_delegate.hpp"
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
    tableView_->setItemDelegate(new FileRowDelegate(tableView_, {
        [this](const QModelIndex& idx) { return model_->fileInfo(proxy_->mapToSource(idx)); },
        [](const QModelIndex& idx) { return idx.data(CutStateProxyModel::IsCutRole).toBool(); },
    }));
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

    // --- QListView configuration ---
    listView_->setViewMode(QListView::ListMode);

    // --- Density (row height) from the theme ---
    applyThemeMetrics();
    connect(&Theme::instance(), &Theme::changed, this, &FileView::applyThemeMetrics);

    // --- Selection summary for the status line ---
    connect(tableView_->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &FileView::emitSelectionSummary);

    // --- Default state ---
    viewMode_     = ViewMode::Table;
    setFocusProxy(tableView_);  // focusing the FileView focuses the active list
    historyIndex_ = -1;

    // --- Double-click connections ---
    connect(tableView_, &QTableView::doubleClicked,
            this, &FileView::onItemActivated);
    connect(listView_, &QListView::doubleClicked,
            this, &FileView::onItemActivated);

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
    connect(menus_, &FileContextMenu::comingSoonRequested, this, &FileView::comingSoonRequested);
    connect(menus_, &FileContextMenu::folderPropertiesRequested,
            actions_, &FileActions::onFolderProperties);
    connect(menus_, &FileContextMenu::backgroundMenuAboutToShow, this, [this] {
        updateActionStates();
        syncSortMenu();
        menus_->setFolderPropertiesEnabled(!currentPath().isEmpty());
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
            this, &FileView::onContextMenuRequested);
    connect(listView_, &QWidget::customContextMenuRequested,
            this, &FileView::onContextMenuRequested);
}

FileView::~FileView() = default;

void FileView::applyHistoryPosition(int newIndex)
{
    // Caller is responsible for any history_ mutation before calling this
    // helper; we only move the index, refresh the active root, and emit the
    // capability/path signals.
    historyIndex_ = newIndex;

    const QString path = currentPath();
    const QModelIndex sourceRoot = model_->index(path);
    const QModelIndex proxyRoot = proxy_->mapFromSource(sourceRoot);
    tableView_->setRootIndex(proxyRoot);
    listView_->setRootIndex(proxyRoot);

    emit pathChanged(path);

    // Emit capability signals only when their value flips relative to the
    // last emitted value (tracked via prevCanGo*_ cached members).
    const bool newCanGoBack    = historyIndex_ > 0;
    const bool newCanGoForward = historyIndex_ < history_.size() - 1;
    const bool newCanGoUp      = !path.isEmpty() && path != QDir::rootPath();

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
    if (!QDir(path).exists())
        return;

    // Discard forward entries when navigating from a mid-history position
    if (historyIndex_ < history_.size() - 1)
        history_.erase(history_.begin() + historyIndex_ + 1, history_.end());

    history_.append(path);
    applyHistoryPosition(historyIndex_ + 1);
}

QString FileView::currentPath() const
{
    if (historyIndex_ < 0 || historyIndex_ >= history_.size())
        return QString();
    return history_[historyIndex_];
}

void FileView::setViewMode(ViewMode mode)
{
    stack_->setCurrentIndex(mode == ViewMode::Table ? 0 : 1);
    viewMode_ = mode;
    setFocusProxy(activeView());
}

ViewMode FileView::currentViewMode() const
{
    return viewMode_;
}

void FileView::setSortColumn(int column, Qt::SortOrder order)
{
    // Only the QTableView supports column sorting; the QListView has no
    // notion of columns, so this is inherently a no-op when the active
    // view is ListMode (the sort indicator on the table is updated either
    // way, which is the documented behavior).
    tableView_->sortByColumn(column, order);
}

void FileView::goBack()
{
    if (historyIndex_ <= 0)
        return;
    applyHistoryPosition(historyIndex_ - 1);
}

void FileView::goForward()
{
    if (historyIndex_ >= history_.size() - 1)
        return;
    applyHistoryPosition(historyIndex_ + 1);
}

void FileView::goUp()
{
    const QString cur = currentPath();
    if (cur.isEmpty())
        return;

    QDir d(cur);
    if (!d.cdUp())
        return;
    navigateTo(d.absolutePath());
}
void FileView::refresh()
{
    const QString path = currentPath();
    if (path.isEmpty()) return;

    // If the current path no longer exists, walk up to find an existing ancestor.
    if (!QDir(path).exists()) {
        QDir d(path);
        while (d.cdUp()) {
            if (d.exists()) {
                navigateTo(d.absolutePath());
                return;
            }
        }
        // No ancestor exists (extremely rare) — give up silently.
        return;
    }

    // Force the model to re-read this directory.  setRootPath("") then back to
    // the current path triggers QFileSystemModel::directoryLoaded which fires
    // statusChanged via our existing onDirectoryLoaded slot.
    model_->setRootPath(QString());
    model_->setRootPath(path);

    // Re-set root indexes so the views display the freshly-reloaded data.
    const QModelIndex sourceRoot = model_->index(path);
    const QModelIndex proxyRoot = proxy_->mapFromSource(sourceRoot);
    tableView_->setRootIndex(proxyRoot);
    listView_->setRootIndex(proxyRoot);
}

// Double-click handler: opens the entry like the Open menu item (folders
// in the view, files in their default application). Connected to both
// tableView_ and listView_ in the constructor.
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

// ---------------------------------------------------------------------------
// Context-menu slot and helpers
// ---------------------------------------------------------------------------

void FileView::onContextMenuRequested(const QPoint& pos)
{
    resolveSelectionForContextMenu(pos);
    updateActionStates();
    const QPoint global = activeView()->viewport()->mapToGlobal(pos);
    // Empty space gets the folder menu; files and folders get their own.
    if (activeView()->indexAt(pos).isValid())
        menus_->itemMenu()->exec(global);
    else
        menus_->backgroundMenu()->exec(global);
}

// Checks the sort the table shows now; clicking a column header changes it too.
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

void FileView::onCopy()      { actions_->onCopy(); }
void FileView::onPaste()     { actions_->onPaste(); }
void FileView::onDelete()    { actions_->onDelete(); }
void FileView::onNewFolder() { actions_->onNewFolder(); }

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

bool FileView::currentPathIsWritable() const
{
    return QFileInfo(currentPath()).isWritable();
}

QAbstractItemView* FileView::activeView() const
{
    return (stack_->currentIndex() == 0)
        ? static_cast<QAbstractItemView*>(tableView_)
        : static_cast<QAbstractItemView*>(listView_);
}

void FileView::resolveSelectionForContextMenu(const QPoint& pos)
{
    QAbstractItemView* view = activeView();
    if (!view)
        return;

    const QModelIndex idx = view->indexAt(pos);
    QItemSelectionModel* sel = view->selectionModel();
    if (!sel)
        return;

    if (idx.isValid()) {
        // If the clicked index is not already part of the selection, replace selection
        if (!sel->isSelected(idx)) {
            sel->select(idx, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
        // Otherwise preserve existing multi-selection (no-op)
    } else {
        // Empty-area click — clear selection
        sel->clearSelection();
    }
}

ContextMenuActionState FileView::currentActionState() const
{
    const QStringList paths = selectedPaths();
    const int selectionCount = paths.size();
    const bool isWritable = currentPathIsWritable();
    const bool clipboardEmpty = actions_->clipboard().isEmpty();

    // Determine if the single selected item is a file
    bool selectionIsFile = false;
    if (selectionCount == 1) {
        selectionIsFile = QFileInfo(paths.first()).isFile();
    }

    return ContextMenuActionState::compute(selectionCount, isWritable, clipboardEmpty, selectionIsFile);
}

void FileView::updateActionStates()
{
    menus_->applyActionState(currentActionState());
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
