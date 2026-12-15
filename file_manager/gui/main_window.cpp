#include "gui/main_window.hpp"
#include "ui_mainwindow.h"

#include <QActionGroup>
#include <QCloseEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QString>
#include <QScopedValueRollback>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "gui/breadcrumb_bar.hpp"
#include "gui/coming_soon_page.hpp"
#include "gui/conflict_dialog.hpp"
#include "gui/dropdown_button.hpp"
#include "gui/file_format.hpp"
#include "controllers/file_operation_queue.hpp"
#include "controllers/sidebar_places.hpp"
#include "controllers/workspace_system.hpp"
#include "gui/file_operations_page.hpp"
#include "gui/file_view.hpp"
#include "gui/folder_tab_bar.hpp"
#include "gui/navigation_sidebar.hpp"
#include "gui/operation_status.hpp"
#include "gui/operation_text.hpp"
#include "gui/preview_pane.hpp"
#include "gui/search_field.hpp"
#include "gui/settings_page.hpp"
#include "gui/theme.hpp"
#include "gui/toast.hpp"
#include "gui/view_toggle.hpp"
#include "gui/workspace_layout.hpp"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle(tr("File Manager"));

    setupAppearanceMenu();
    setupWorkspace();
    setupNewMenu();
    setupConnections();
    setupTabs();
    restoreViewSettings();

    // On macOS the menu bar lives at the top of the screen. Elsewhere it is
    // hidden; the toolbar, context menus and shortcuts cover its actions.
    if (!menuBar()->isNativeMenuBar())
        menuBar()->hide();

    // Open the folder of the tab setupTabs selected (last session's, or the
    // startup location). FileView owns navigation. The file list starts with
    // keyboard focus, as in other file managers.
    fileView_->navigateTo(tabs_->tabPath(tabs_->currentIndex()));
    fileView_->setFocus(Qt::OtherFocusReason);
}

MainWindow::~MainWindow()
{
    delete ui;
}

QToolButton* MainWindow::makeIconButton(QAction* action, const QIcon& icon)
{
    action->setIcon(icon);
    auto* button = new QToolButton(this);
    button->setDefaultAction(action);
    button->setProperty("variant", QStringLiteral("icon"));
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setAutoRaise(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setIconSize(QSize(WorkspaceLayout::kNavIconSize, WorkspaceLayout::kNavIconSize));
    iconButtons_.append(button);
    return button;
}

void MainWindow::setupWorkspace()
{
    const Theme& theme = Theme::instance();
    const QString iconRole = QStringLiteral("on-surface-variant");

    QWidget* root = ui->centralwidget;
    root->setObjectName(QStringLiteral("workspace"));
    auto* rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(theme.space(24), theme.space(24), theme.space(24), theme.space(24));
    rootLayout->setSpacing(theme.space(20));

    // --- App toolbar ----------------------------------------------------------
    // Navigation cluster, folder tabs and "+", then search on the right.
    auto* toolbar = new QHBoxLayout;
    toolbar->setSpacing(theme.space(12));

    auto* navCluster = new QWidget(this);
    navCluster->setObjectName(QStringLiteral("navCluster"));
    navCluster->setFixedWidth(WorkspaceLayout::kNavClusterWidth);
    auto* nav = new QHBoxLayout(navCluster);
    nav->setContentsMargins(0, 0, 0, 0);
    nav->setSpacing(theme.space(4));
    nav->addWidget(makeIconButton(ui->actionBack, Theme::icon(QStringLiteral("back"), iconRole)));
    nav->addWidget(makeIconButton(ui->actionForward, Theme::icon(QStringLiteral("forward"), iconRole)));
    nav->addWidget(makeIconButton(ui->actionUp, Theme::icon(QStringLiteral("arrow_up"), iconRole)));
    nav->addSpacing(theme.space(8));
    newButton_ = new DropdownButton(tr("New"), navCluster);
    newButton_->setObjectName(QStringLiteral("newButton"));
    newButton_->setToolTip(tr("Create a folder or file"));
    nav->addWidget(newButton_);
    nav->addStretch(1);
    toolbar->addWidget(navCluster);

    tabs_ = new FolderTabBar(this);
    toolbar->addWidget(tabs_);
    newTabAction_ = new QAction(tr("New Tab"), this);
    newTabAction_->setObjectName(QStringLiteral("actionNewTab"));
    newTabAction_->setShortcut(QKeySequence::AddTab);
    newTabAction_->setToolTip(tr("Open a new tab"));
    QToolButton* newTab = makeIconButton(newTabAction_, Theme::icon(QStringLiteral("plus"), iconRole));
    newTab->setObjectName(QStringLiteral("newTabButton"));
    toolbar->addWidget(newTab);
    toolbar->addStretch(1);

    search_ = new SearchField(tr("Search this folder"), this);
    toolbar->addWidget(search_);
    rootLayout->addLayout(toolbar);

    // --- Window content: sidebar + content column ---------------------------
    auto* body = new QHBoxLayout;
    body->setSpacing(theme.space(24));

    sidebar_ = new NavigationSidebar(this);
    body->addWidget(sidebar_, 0, Qt::AlignTop);

    contentStack_ = new QStackedWidget(this);
    contentStack_->setObjectName(QStringLiteral("contentStack"));
    filesPage_ = new QWidget(contentStack_);
    filesPage_->setObjectName(QStringLiteral("filesPage"));
    auto* content = new QVBoxLayout(filesPage_);
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(theme.space(16));

    // Location row: breadcrumb, then the view controls on the right.
    auto* location = new QHBoxLayout;
    location->setSpacing(theme.space(8));
    breadcrumb_ = new BreadcrumbBar(filesPage_);
    location->addWidget(breadcrumb_, 1);
    viewToggle_ = new ViewToggle(filesPage_);
    location->addWidget(viewToggle_);
    splitViewAction_ = new QAction(tr("Split View"), this);
    splitViewAction_->setObjectName(QStringLiteral("actionSplitView"));
    splitViewAction_->setToolTip(tr("Split view"));
    QToolButton* split = makeIconButton(splitViewAction_, Theme::icon(QStringLiteral("split"), iconRole));
    split->setObjectName(QStringLiteral("splitViewButton"));
    location->addWidget(split);
    content->addLayout(location);

    // File list, and the preview pane on its right (hidden unless turned on)
    splitter_ = new QSplitter(Qt::Horizontal, filesPage_);
    splitter_->setChildrenCollapsible(false);
    fileView_ = new FileView(splitter_);
    fileView_->setObjectName(QStringLiteral("fileView"));
    previewPane_ = new PreviewPane(splitter_);
    previewPane_->hide();
    splitter_->addWidget(fileView_);
    splitter_->addWidget(previewPane_);
    // The pane shows the selection, so its buttons act on it like the context menu.
    connect(previewPane_, &PreviewPane::openRequested, fileView_, &FileView::onOpen);
    connect(previewPane_, &PreviewPane::openWithRequested, fileView_, &FileView::onOpenWith);
    connect(previewPane_, &PreviewPane::propertiesRequested, fileView_, &FileView::onProperties);
    splitter_->setStretchFactor(0, 3);
    splitter_->setStretchFactor(1, 1);
    content->addWidget(splitter_, 1);

    // Status line: item counts and file operations on the left, free space
    // on the right. In its own widget so Settings can hide it.
    statusBar_ = new QWidget(filesPage_);
    statusBar_->setObjectName(QStringLiteral("statusBar"));
    auto* statusRow = new QHBoxLayout(statusBar_);
    statusRow->setContentsMargins(0, 0, 0, 0);
    statusRow->setSpacing(theme.space(16));
    statusItems_ = new QLabel(filesPage_);
    statusItems_->setObjectName(QStringLiteral("statusItems"));
    statusItems_->setProperty("textStyle", QStringLiteral("caption"));
    operationStatus_ = new OperationStatus(filesPage_);
    statusSpace_ = new QLabel(filesPage_);
    statusSpace_->setObjectName(QStringLiteral("statusSpace"));
    statusSpace_->setProperty("textStyle", QStringLiteral("caption"));
    statusRow->addWidget(statusItems_);
    statusRow->addWidget(operationStatus_);
    statusRow->addStretch(1);
    statusRow->addWidget(statusSpace_);
    content->addWidget(statusBar_);

    comingSoon_ = new ComingSoonPage(contentStack_);
    operationsPage_ = new FileOperationsPage(fileView_->operationQueue(), contentStack_);
    settingsPage_ = new SettingsPage(contentStack_);
    contentStack_->addWidget(filesPage_);
    contentStack_->addWidget(comingSoon_);
    contentStack_->addWidget(operationsPage_);
    contentStack_->addWidget(settingsPage_);
    contentStack_->setCurrentWidget(filesPage_);

    body->addWidget(contentStack_, 1);
    rootLayout->addLayout(body, 1);

    // FM / Toast floats over the window, outside the layout, at the bottom
    // left of the file list: inside the content column, above the status line.
    toast_ = new Toast(root);
    toast_->setAnchor(fileView_);

    applyThemeMetrics();
}

void MainWindow::applyThemeMetrics()
{
    const int size = Theme::instance().metrics().controlHeight;
    for (QToolButton* button : std::as_const(iconButtons_))
        button->setFixedSize(size, size);
}

void MainWindow::showComingSoon(const QString& feature)
{
    if (contentStack_->currentWidget() != comingSoon_)
        comingSoonReturn_ = contentStack_->currentWidget();
    comingSoon_->backButton()->setText(comingSoonReturn_ == settingsPage_ ? tr("Back to settings")
                                                                          : tr("Back to files"));
    comingSoon_->showFeature(feature);
    contentStack_->setCurrentWidget(comingSoon_);
    comingSoon_->setFocus(Qt::OtherFocusReason);
}

void MainWindow::showOperations()
{
    contentStack_->setCurrentWidget(operationsPage_);
    operationsPage_->setFocus(Qt::OtherFocusReason);
}

void MainWindow::showFiles()
{
    // Leaving Settings selects the folder tab showing the file list (tabs
    // share one FileView), without renavigating.
    if (tabs_->isSettingsTab(tabs_->currentIndex())) {
        int folderTab = -1;
        for (int i = 0; i < tabs_->count() && folderTab < 0; ++i)
            if (tabs_->tabPath(i) == fileView_->currentPath()) folderTab = i;
        for (int i = 0; i < tabs_->count() && folderTab < 0; ++i)
            if (!tabs_->isSettingsTab(i)) folderTab = i;
        const QSignalBlocker blocker(tabs_);
        tabs_->setCurrentIndex(folderTab);
    }
    sidebar_->show();
    search_->lineEdit()->setPlaceholderText(tr("Search this folder"));

    if (contentStack_->currentWidget() == filesPage_)
        return;
    contentStack_->setCurrentWidget(filesPage_);
    // Re-read here so a change made in Settings applies as soon as the list is back.
    fileView_->setSingleClickOpen(WorkspaceSystem::itemActivation()
                                  == WorkspaceSystem::ItemActivation::SingleClick);
    statusBar_->setVisible(WorkspaceSystem::showStatusBar());
    fileView_->setGridIconSize(display::iconPixels(WorkspaceSystem::iconSize()));
    setPreviewVisible(WorkspaceSystem::showPreviewPane());
    fileView_->setShowHiddenFiles(WorkspaceSystem::showHiddenFiles());
    fileView_->setVisibleColumns(WorkspaceSystem::visibleColumns());
    fileView_->setFoldersFirst(WorkspaceSystem::foldersFirst());
    applyFolderView(false);
    fileView_->setFocus(Qt::OtherFocusReason);
}

void MainWindow::setPreviewVisible(bool show)
{
    if (show && previewPane_->isHidden())
        // Next turn of the event loop: at startup the splitter has no real width yet.
        QTimer::singleShot(0, this, &MainWindow::restorePreviewWidth);
    previewPane_->setVisible(show);
    fileView_->previewPaneAction()->setChecked(show);
    // Hidden: stop reading, and updatePreview() does nothing until it is shown again.
    previewPane_->setSelection(show ? fileView_->selectedInfos() : QFileInfoList());
}

void MainWindow::restorePreviewWidth()
{
    if (previewPane_->isHidden())
        return;
    const int available = splitter_->width() - splitter_->handleWidth();
    if (const int width = WorkspaceSystem::previewWidth(available))
        splitter_->setSizes({available - width, width});
}

void MainWindow::updatePreview()
{
    if (!previewPane_->isHidden())
        previewPane_->setSelection(fileView_->selectedInfos());
}

void MainWindow::showSettings()
{
    const int index = tabs_->addSettingsTab();
    if (tabs_->currentIndex() != index)
        tabs_->setCurrentIndex(index);  // currentChanged shows the page
    else
        showSettingsPage();
}

void MainWindow::showSettingsPage()
{
    sidebar_->hide();
    search_->lineEdit()->setPlaceholderText(tr("Search settings"));
    contentStack_->setCurrentWidget(settingsPage_);
    settingsPage_->setFocus(Qt::OtherFocusReason);
}

// The last folder tab stays open: the file list always belongs to one.
bool MainWindow::canCloseTab(int index) const
{
    if (tabs_->count() <= 1) return false;
    const int folderTabs = tabs_->count() - (tabs_->settingsTabIndex() >= 0 ? 1 : 0);
    return tabs_->isSettingsTab(index) || folderTabs > 1;
}

// "New" (FM / Menu): Folder, Text Document, one item per file in the
// user's Templates folder, Open Templates Folder, then New Window.
void MainWindow::setupNewMenu()
{
    newMenu_ = new QMenu(this);
    newMenu_->setObjectName(QStringLiteral("newMenu"));
    newButton_->setMenu(newMenu_);

    // The File menu's New Folder owns the window-wide shortcut. The New
    // menu's copy shows it and answers only while the menu is open, so the
    // two never compete.
    ui->actionNewFolder->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    newFolderItem_ = new QAction(tr("Folder"), this);
    newFolderItem_->setShortcut(ui->actionNewFolder->shortcut());
    newFolderItem_->setShortcutContext(Qt::WidgetShortcut);
    newFolderItem_->setShortcutVisibleInContextMenu(true);
    connect(newFolderItem_, &QAction::triggered, this, [this] {
        showFiles();
        fileView_->onNewFolder();
    });

    newTextItem_ = new QAction(tr("Text Document"), this);
    connect(newTextItem_, &QAction::triggered, this, [this] {
        showFiles();
        fileView_->newFile();
    });

    openTemplates_ = new QAction(tr("Open Templates Folder"), this);
    connect(openTemplates_, &QAction::triggered, this, &WorkspaceSystem::openTemplatesFolder);

    newWindow_ = new QAction(tr("New Window"), this);
    newWindow_->setObjectName(QStringLiteral("actionNewWindow"));
    newWindow_->setShortcut(QKeySequence::New);
    newWindow_->setShortcutVisibleInContextMenu(true);
    connect(newWindow_, &QAction::triggered, this, [] {
        auto* window = new MainWindow;
        window->setAttribute(Qt::WA_DeleteOnClose);
        window->show();
    });
    addAction(newWindow_);

    // Templates can change between openings, so the list is rebuilt each time.
    connect(newMenu_, &QMenu::aboutToShow, this, &MainWindow::rebuildNewMenu);
    rebuildNewMenu();
}

void MainWindow::rebuildNewMenu()
{
    newMenu_->clear();  // deletes the template items the menu owns

    const bool canCreate = fileView_->currentActionState().newFolder;
    newFolderItem_->setEnabled(canCreate);
    newTextItem_->setEnabled(canCreate);

    newMenu_->addAction(newFolderItem_);
    newMenu_->addSeparator();
    newMenu_->addAction(newTextItem_);

    const QString folder = WorkspaceSystem::templatesFolder();
    if (!folder.isEmpty()) {
        const QFileInfoList templates = WorkspaceSystem::templateFiles(folder);
        for (const QFileInfo& info : templates) {
            QAction* item = newMenu_->addAction(info.completeBaseName());
            item->setToolTip(info.fileName());
            item->setEnabled(canCreate);
            const QString path = info.absoluteFilePath();
            connect(item, &QAction::triggered, this, [this, path] {
                showFiles();
                fileView_->newFile(path);
            });
        }
        newMenu_->addAction(openTemplates_);
    }
    newMenu_->addSeparator();
    newMenu_->addAction(newWindow_);
}

void MainWindow::setupConnections() {
    FileView* fv = fileView_;

    // Initial action states must match an empty FileView: no history yet,
    // so back/forward/up are all impossible. FileView's capability signals
    // are flip-only (Requirements 3.9–3.11) — they do not re-emit "false"
    // on the first home navigation because the value never changed from
    // its starting false. Without this explicit init the buttons would
    // show enabled at startup but they'd do nothing.
    ui->actionBack->setEnabled(false);
    ui->actionForward->setEnabled(false);
    ui->actionUp->setEnabled(false);

    // Keyboard shortcuts. The actions are added to the window so their
    // shortcuts work even where the menu bar is hidden.
    ui->actionBack->setShortcut(QKeySequence::Back);
    ui->actionForward->setShortcut(QKeySequence::Forward);
    ui->actionUp->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Up));
    ui->actionRefresh->setShortcut(QKeySequence::Refresh);
    addActions({ui->actionBack, ui->actionForward, ui->actionUp, ui->actionRefresh,
                ui->actionNewFolder, ui->actionCopy, ui->actionPaste, ui->actionDelete});

    auto* editLocation = new QAction(tr("Edit Location"), this);
    editLocation->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
    connect(editLocation, &QAction::triggered, this, [this] {
        showFiles();
        breadcrumb_->startEditing();
    });
    addAction(editLocation);

    // FileView → workspace
    connect(fv, &FileView::pathChanged, this, &MainWindow::onPathChanged);
    connect(fv, &FileView::statusChanged, this, &MainWindow::updateStatusLine);
    connect(fv, &FileView::selectionSummaryChanged, this, [this](int count, qint64 bytes) {
        selectedCount_ = count;
        selectedBytes_ = bytes;
        updateStatusLine();
        updatePreview();
    });
    connect(fv, &FileView::canGoBackChanged,    ui->actionBack,    &QAction::setEnabled);
    connect(fv, &FileView::canGoForwardChanged, ui->actionForward, &QAction::setEnabled);
    connect(fv, &FileView::canGoUpChanged,      ui->actionUp,      &QAction::setEnabled);
    connect(fv, &FileView::comingSoonRequested, this, &MainWindow::showComingSoon);

    // History actions → FileView
    connect(ui->actionBack,    &QAction::triggered, fv, &FileView::goBack);
    connect(ui->actionForward, &QAction::triggered, fv, &FileView::goForward);
    connect(ui->actionUp,      &QAction::triggered, fv, &FileView::goUp);
    connect(ui->actionRefresh, &QAction::triggered, fv, &FileView::refresh);

    // File actions → FileView (they act on the current selection and folder).
    connect(ui->actionNewFolder, &QAction::triggered, fv, &FileView::onNewFolder);
    connect(ui->actionCopy,      &QAction::triggered, fv, &FileView::onCopy);
    connect(ui->actionPaste,     &QAction::triggered, fv, &FileView::onPaste);
    connect(ui->actionDelete,    &QAction::triggered, fv, &FileView::onDelete);

    // Enable File menu items from the same rules as the context menu, each
    // time a menu opens. Without this, Copy with nothing selected would
    // overwrite the clipboard with an empty selection.
    connect(ui->menuFile, &QMenu::aboutToShow, this, &MainWindow::updateFileMenuActions);

    // Sidebar and breadcrumb navigation
    connect(sidebar_, &NavigationSidebar::locationRequested, fv, &FileView::navigateTo);
    connect(breadcrumb_, &BreadcrumbBar::pathRequested, fv, &FileView::navigateTo);

    // Location row view controls. The toggle follows the view, which the
    // context menu's View Mode can also change.
    connect(viewToggle_, &ViewToggle::viewRequested, this, [this](ViewToggle::View view) {
        fileView_->setViewMode(view == ViewToggle::View::Grid ? ViewMode::Grid : ViewMode::Table);
        showFiles();
    });
    connect(fv, &FileView::viewModeChanged, this, [this](ViewMode mode) {
        viewToggle_->setView(mode == ViewMode::Grid ? ViewToggle::View::Grid : ViewToggle::View::List);
        if (applyingView_)
            return;
        if (WorkspaceSystem::rememberFolderView()) {
            saveFolderView();  // this folder's own view, not the default
            return;
        }
        if (WorkspaceSystem::gridView() == (mode == ViewMode::Grid))
            return;  // applying the saved view, not a new choice
        WorkspaceSystem::setGridView(mode == ViewMode::Grid);
        settingsPage_->reloadCategory(SettingsPage::Category::FilesAndFolders);
    });

    connect(fv, &FileView::sortChanged, this, [this] {
        // Without "Remember folder view" a header click sorts for now only.
        if (!applyingView_ && WorkspaceSystem::rememberFolderView())
            saveFolderView();
    });

    // Preview Pane in the file list's menu: the same saved value as Settings > Appearance.
    connect(fv->previewPaneAction(), &QAction::triggered, this, [this](bool show) {
        WorkspaceSystem::setShowPreviewPane(show);
        setPreviewVisible(show);
        settingsPage_->reloadCategory(SettingsPage::Category::Appearance);
    });
    connect(splitter_, &QSplitter::splitterMoved, this,
            [this] { WorkspaceSystem::setPreviewWidth(previewPane_->width()); });
    connect(splitViewAction_, &QAction::triggered, this, [this] { showComingSoon(tr("Split view")); });

    // Search runs on Enter once it exists.
    connect(search_->lineEdit(), &QLineEdit::returnPressed, this, [this] {
        if (!search_->lineEdit()->text().trimmed().isEmpty())
            showComingSoon(tr("Search"));
    });

    connect(sidebar_, &NavigationSidebar::settingsRequested, this, &MainWindow::showSettings);
    connect(settingsPage_, &SettingsPage::comingSoonRequested, this, &MainWindow::showComingSoon);
    connect(comingSoon_, &ComingSoonPage::backRequested, this, [this] {
        if (comingSoonReturn_ == settingsPage_ && tabs_->isSettingsTab(tabs_->currentIndex()))
            showSettingsPage();
        else
            showFiles();
    });

    // File operations: status line, File operations screen, toasts, conflicts.
    FileOperationQueue* queue = fv->operationQueue();
    connect(operationStatus_, &OperationStatus::clicked, this, &MainWindow::showOperations);
    connect(operationsPage_, &FileOperationsPage::backRequested, this, &MainWindow::showFiles);
    connect(toast_, &Toast::actionTriggered, this, [this] {
        if (toast_->kind() == Toast::Kind::Error)
            showOperations();  // "Details"
    });
    for (auto signal : {&FileOperationQueue::operationAdded, &FileOperationQueue::operationChanged,
                        &FileOperationQueue::operationRemoved})
        connect(queue, signal, this, &MainWindow::updateOperationStatus);
    connect(queue, &FileOperationQueue::operationFinished, this, &MainWindow::onOperationFinished);
    connect(queue, &FileOperationQueue::conflictRequested, this,
            [this](FileOperation* op, const FileOperation::Conflict& c) {
                askAboutConflict(op, c.source, c.existing, c.remaining);
            });
}

// FM / Operation status: the running job, else a failed job waiting for
// review, else hidden.
void MainWindow::updateOperationStatus()
{
    const FileOperationQueue* queue = fileView_->operationQueue();
    if (const FileOperation* op = queue->current()) {
        operationStatus_->showProgress(OperationText::status(*op), op->percent());
        return;
    }
    const auto& ops = queue->operations();
    for (auto it = ops.crbegin(); it != ops.crend(); ++it) {
        if ((*it)->state() == FileOperation::State::Failed) {
            operationStatus_->showError(OperationText::status(**it));
            return;
        }
    }
    operationStatus_->clear();
}

void MainWindow::onOperationFinished(FileOperation* operation)
{
    updateOperationStatus();
    if (operation->state() == FileOperation::State::Failed)
        toast_->showMessage(OperationText::failureTitle(*operation), tr("Details"), Toast::Kind::Error);
    else
        toast_->showMessage(OperationText::title(*operation), tr("Dismiss"));
}

// FM / Dialog State=Conflict. The job waits until it is answered; closing
// the dialog cancels the transfer and never replaces.
void MainWindow::askAboutConflict(FileOperation* operation, const QString& incoming,
                                  const QString& existing, int remaining)
{
    auto* dialog = new ConflictDialog(incoming, existing, remaining, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    QPointer<FileOperation> op(operation);
    connect(dialog, &QDialog::finished, this, [op, dialog] {
        if (op)
            op->answerConflict(dialog->resolution(), dialog->applyToAll());
    });
    // Cancelled from the File operations screen meanwhile: nothing to answer.
    connect(operation, &FileOperation::finished, dialog, &QDialog::reject);
    dialog->open();
}

// Closing the window tears down the queue, which cancels its jobs and
// leaves a half-copied folder behind, so ask first. Dismissing keeps copying.
void MainWindow::closeEvent(QCloseEvent* event)
{
    if (fileView_->operationQueue()->isBusy()) {
        QMessageBox box(QMessageBox::Question, tr("Cancel the transfer and quit?"),
                        tr("Cancel the transfer and quit?"), QMessageBox::NoButton, this);
        box.setInformativeText(tr("Files are still being copied or moved. If you quit now, "
                                  "only some of them will be in the destination folder."));
        QPushButton* keep = box.addButton(tr("Keep copying"), QMessageBox::RejectRole);
        QPushButton* quit = box.addButton(tr("Cancel and quit"), QMessageBox::DestructiveRole);
        box.setDefaultButton(keep);
        box.setEscapeButton(keep);
        box.exec();
        if (box.clickedButton() != quit) {
            event->ignore();
            return;
        }
    }

    // shortcut: with several windows open, the last window closed wins; save per window if that matters.
    // Settings is not saved: stand in with the folder tab showing the file list.
    int selected = tabs_->currentIndex();
    for (int i = 0; i < tabs_->count() && tabs_->isSettingsTab(selected); ++i)
        if (tabs_->tabPath(i) == fileView_->currentPath()) selected = i;
    QStringList folders;
    int current = 0;
    for (int i = 0; i < tabs_->count(); ++i) {
        if (tabs_->isSettingsTab(i))
            continue;
        if (i == selected)
            current = folders.size();
        folders << tabs_->tabPath(i);
    }
    WorkspaceSystem::setSavedTabs(folders, current);
    // A window resize changes the pane's width too, without splitterMoved.
    if (!previewPane_->isHidden())
        WorkspaceSystem::setPreviewWidth(previewPane_->width());
    QMainWindow::closeEvent(event);
}

void MainWindow::setupTabs()
{
    // Before currentChanged is connected, so filling the bar navigates nowhere.
    const WorkspaceSystem::Tabs startup = WorkspaceSystem::startupTabs();
    for (const QString& folder : startup.folders)
        tabs_->addFolderTab(folder);
    tabs_->setCurrentIndex(startup.current);

    // Switching tabs opens that tab's folder. Tabs share one file list and
    // one Back/Forward history for now.
    connect(tabs_, &QTabBar::currentChanged, this, [this](int index) {
        if (tabs_->isSettingsTab(index)) {
            showSettingsPage();
            return;
        }
        showFiles();
        const QString path = tabs_->tabPath(index);
        if (index >= 0 && !path.isEmpty() && path != fileView_->currentPath())
            fileView_->navigateTo(path);
    });
    connect(tabs_, &QTabBar::tabCloseRequested, this, [this](int index) {
        if (canCloseTab(index)) tabs_->removeTab(index);
    });

    connect(newTabAction_, &QAction::triggered, this, [this] {
        tabs_->setCurrentIndex(
            tabs_->addFolderTab(WorkspaceSystem::newTabFolder(fileView_->currentPath())));
    });
    auto* closeTab = new QAction(tr("Close Tab"), this);
    closeTab->setShortcut(QKeySequence::Close);
    connect(closeTab, &QAction::triggered, this, [this] {
        if (canCloseTab(tabs_->currentIndex())) tabs_->removeTab(tabs_->currentIndex());
    });
    addActions({newTabAction_, closeTab});
}

// Hidden files are shown unless the user turned them off last time; List or
// Grid is as the user left it.
void MainWindow::restoreViewSettings()
{
    fileView_->setShowHiddenFiles(WorkspaceSystem::showHiddenFiles());
    fileView_->setVisibleColumns(WorkspaceSystem::visibleColumns());
    fileView_->setSingleClickOpen(WorkspaceSystem::itemActivation()
                                  == WorkspaceSystem::ItemActivation::SingleClick);
    statusBar_->setVisible(WorkspaceSystem::showStatusBar());
    fileView_->setGridIconSize(display::iconPixels(WorkspaceSystem::iconSize()));
    setPreviewVisible(WorkspaceSystem::showPreviewPane());
    fileView_->setFoldersFirst(WorkspaceSystem::foldersFirst());
    applyFolderView(true);
    // Saved only when the user clicks it (or presses its shortcut), so applying
    // the default after a reset does not write it back as a choice.
    connect(fileView_->showHiddenAction(), &QAction::triggered, this, [this](bool show) {
        WorkspaceSystem::setShowHiddenFiles(show);
        settingsPage_->reloadCategory(SettingsPage::Category::FilesAndFolders);
    });
    ui->menuView->addSeparator();
    ui->menuView->addAction(fileView_->showHiddenAction());
}

void MainWindow::applySortSetting(bool always)
{
    const WorkspaceSystem::SortBy sort = WorkspaceSystem::sortBy();
    if (!always && sort == appliedSort_)
        return;
    applySort(sort);
}

void MainWindow::applySort(WorkspaceSystem::SortBy sort)
{
    appliedSort_ = sort;
    const Qt::SortOrder order = workspace::sortDescending(sort) ? Qt::DescendingOrder : Qt::AscendingOrder;
    if (fileView_->sortColumn() != workspace::sortColumn(sort) || fileView_->sortOrder() != order)
        fileView_->setSortColumn(workspace::sortColumn(sort), order);
}

// List / Grid and sort for the folder on screen: its own with "Remember folder
// view", else "Default view" and "Sort by".
void MainWindow::applyFolderView(bool always)
{
    const QScopedValueRollback<bool> applying(applyingView_, true);
    if (WorkspaceSystem::rememberFolderView()) {
        const workspace::FolderView view = WorkspaceSystem::folderView(fileView_->currentPath());
        fileView_->setViewMode(view.grid ? ViewMode::Grid : ViewMode::Table);
        applySort(view.sort);
        return;
    }
    fileView_->setViewMode(WorkspaceSystem::gridView() ? ViewMode::Grid : ViewMode::Table);
    applySortSetting(always);
}

void MainWindow::saveFolderView()
{
    WorkspaceSystem::setFolderView(
        fileView_->currentPath(),
        {fileView_->currentViewMode() == ViewMode::Grid,
         workspace::sortByFor(fileView_->sortColumn(), fileView_->sortOrder() == Qt::DescendingOrder)});
}

void MainWindow::onPathChanged(const QString& path)
{
    showFiles();
    if (WorkspaceSystem::rememberFolderView())
        applyFolderView(false);
    setWindowTitle(FileFormat::folderName(path));
    breadcrumb_->setPath(path);
    sidebar_->setCurrentPath(path);
    WorkspaceSystem::setLastFolder(path);
    if (tabs_->currentIndex() >= 0)
        tabs_->setTabPath(tabs_->currentIndex(), path);
    updateStatusLine();
    updatePreview();
}

void MainWindow::updateStatusLine()
{
    statusItems_->setText(FileFormat::itemSummary(fileView_->itemCount(),
                                                  selectedCount_, selectedBytes_));
    const sidebar_places::Space space = sidebar_places::spaceFor(fileView_->currentPath());
    statusSpace_->setText(space.valid ? FileFormat::available(space.available) : QString());
}

void MainWindow::setupAppearanceMenu() {
    Theme& theme = Theme::instance();

    // Two independent choices: color mode and density.
    auto* modeGroup = new QActionGroup(this);
    QAction* light = modeGroup->addAction(tr("&Light"));
    QAction* dark  = modeGroup->addAction(tr("&Dark"));
    QAction* system = modeGroup->addAction(tr("&System"));

    auto* densityGroup = new QActionGroup(this);
    QAction* comfortable = densityGroup->addAction(tr("&Comfortable"));
    QAction* compact     = densityGroup->addAction(tr("C&ompact"));

    for (QAction* a : {light, dark, system, comfortable, compact})
        a->setCheckable(true);

    themeMenu_ = ui->menuView->addMenu(tr("&Theme"));
    themeMenu_->addActions(modeGroup->actions());
    densityMenu_ = ui->menuView->addMenu(tr("&Density"));
    densityMenu_->addActions(densityGroup->actions());

    auto syncChecks = [=, &theme] {
        light->setChecked(theme.modeChoice() == ModeChoice::Light);
        dark->setChecked(theme.modeChoice() == ModeChoice::Dark);
        system->setChecked(theme.modeChoice() == ModeChoice::System);
        comfortable->setChecked(theme.density() == Theme::Density::Comfortable);
        compact->setChecked(theme.density() == Theme::Density::Compact);
    };
    syncChecks();

    connect(light, &QAction::triggered, this, [&theme] { theme.setModeChoice(ModeChoice::Light); });
    connect(dark,  &QAction::triggered, this, [&theme] { theme.setModeChoice(ModeChoice::Dark); });
    connect(system, &QAction::triggered, this,
            [&theme] { theme.setModeChoice(ModeChoice::System); });
    connect(comfortable, &QAction::triggered, this,
            [&theme] { theme.setDensity(Theme::Density::Comfortable); });
    connect(compact, &QAction::triggered, this,
            [&theme] { theme.setDensity(Theme::Density::Compact); });

    connect(&theme, &Theme::changed, this, [this, syncChecks] {
        syncChecks();
        applyThemeMetrics();
    });
}

void MainWindow::updateFileMenuActions() {
    const ContextMenuActionState state = fileView_->currentActionState();
    ui->actionNewFolder->setEnabled(state.newFolder);
    ui->actionCopy->setEnabled(state.copy);
    ui->actionPaste->setEnabled(state.paste);
    ui->actionDelete->setEnabled(state.del);
}
