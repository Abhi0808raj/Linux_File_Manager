#include "gui/main_window.hpp"
#include "ui_mainwindow.h"

#include <QActionGroup>
#include <QDir>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QStorageInfo>
#include <QString>
#include <QToolButton>
#include <QVBoxLayout>

#include "gui/breadcrumb_bar.hpp"
#include "gui/file_format.hpp"
#include "gui/file_view.hpp"
#include "gui/folder_tab_bar.hpp"
#include "gui/navigation_sidebar.hpp"
#include "gui/search_field.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {
// Logical columns of QFileSystemModel, used by the Sort menu.
enum Column { Name = 0, Size = 1, Kind = 2, Modified = 3 };
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle(tr("File Manager"));

    setupAppearanceMenu();
    setupAppMenu();
    setupWorkspace();
    setupSortMenu();
    setupConnections();
    setupTabs();

    // On macOS the menu bar lives at the top of the screen. Elsewhere the
    // "Menu" button replaces it.
    if (!menuBar()->isNativeMenuBar())
        menuBar()->hide();

    // Start at Home. FileView owns navigation.
    fileView_->navigateTo(QDir::homePath());
}

MainWindow::~MainWindow()
{
    delete ui;
}

QPushButton* MainWindow::makeButton(const QString& text, const QString& variant)
{
    auto* button = new QPushButton(text, this);
    button->setProperty("variant", variant);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QToolButton* MainWindow::makeIconButton(QAction* action, const QIcon& icon)
{
    action->setIcon(icon);
    auto* button = new QToolButton(this);
    button->setDefaultAction(action);
    button->setProperty("variant", QStringLiteral("icon"));
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setAutoRaise(true);
    button->setIconSize(QSize(WorkspaceLayout::kNavIconSize, WorkspaceLayout::kNavIconSize));
    iconButtons_.append(button);
    return button;
}

void MainWindow::setupWorkspace()
{
    const Theme& theme = Theme::instance();

    QWidget* root = ui->centralwidget;
    root->setObjectName(QStringLiteral("workspace"));
    auto* rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(theme.space(24), theme.space(24), theme.space(24), theme.space(24));
    rootLayout->setSpacing(theme.space(20));

    // --- Application toolbar ------------------------------------------------
    auto* top = new QHBoxLayout;
    top->setSpacing(theme.space(12));

    auto* appTitle = new QLabel(tr("File Manager"), this);
    appTitle->setProperty("textStyle", QStringLiteral("subtitle"));
    appTitle->setFixedWidth(WorkspaceLayout::kAppTitleWidth);
    top->addWidget(appTitle);

    auto* search = new SearchField(tr("Search this folder"), this);
    search->setToolTip(tr("Search is not available yet"));
    top->addWidget(search);

    QPushButton* operations = makeButton(tr("Operations"), QStringLiteral("text"));
    operations->setEnabled(false);
    operations->setToolTip(tr("Operations are not available yet"));
    top->addWidget(operations);

    QPushButton* settings = makeButton(tr("Settings"), QStringLiteral("text"));
    settings->setEnabled(false);
    settings->setToolTip(tr("Settings are not available yet"));
    top->addWidget(settings);

    menuButton_ = makeButton(tr("Menu"), QStringLiteral("text"));
    top->addWidget(menuButton_);
    top->addStretch(1);
    rootLayout->addLayout(top);

    // --- Window content: sidebar + content column ---------------------------
    auto* body = new QHBoxLayout;
    body->setSpacing(theme.space(24));

    sidebar_ = new NavigationSidebar(this);
    body->addWidget(sidebar_, 0, Qt::AlignTop);

    auto* content = new QVBoxLayout;
    content->setSpacing(theme.space(16));

    folderTitle_ = new QLabel(this);
    folderTitle_->setObjectName(QStringLiteral("folderTitle"));
    folderTitle_->setProperty("textStyle", QStringLiteral("title"));
    content->addWidget(folderTitle_);

    // Folder tabs
    auto* tabRow = new QHBoxLayout;
    tabRow->setSpacing(0);  // tabs carry their own 12 px gap
    tabs_ = new FolderTabBar(this);
    tabRow->addWidget(tabs_);
    QPushButton* newTab = makeButton(tr("+ Tab"), QStringLiteral("text"));
    newTab->setToolTip(tr("Open the current folder in a new tab"));
    connect(newTab, &QPushButton::clicked, this, [this] {
        tabs_->setCurrentIndex(tabs_->addFolderTab(fileView_->currentPath()));
    });
    tabRow->addWidget(newTab);
    tabRow->addStretch(1);
    content->addLayout(tabRow);

    // Back / Forward / Up and the breadcrumb. (Placement of the history
    // buttons is temporary until the design includes them.)
    auto* navRow = new QHBoxLayout;
    navRow->setSpacing(theme.space(4));
    const QString role = QStringLiteral("on-surface-variant");
    navRow->addWidget(makeIconButton(ui->actionBack,
                                     Theme::icon(QStringLiteral("chevron_right"), role, 0, true)));
    navRow->addWidget(makeIconButton(ui->actionForward,
                                     Theme::icon(QStringLiteral("chevron_right"), role)));
    navRow->addWidget(makeIconButton(ui->actionUp,
                                     Theme::icon(QStringLiteral("chevron_right"), role, -90)));
    navRow->addSpacing(theme.space(8));
    breadcrumb_ = new BreadcrumbBar(this);
    navRow->addWidget(breadcrumb_, 1);
    navRow->addStretch(0);
    content->addLayout(navRow);

    // Actions
    auto* actionRow = new QHBoxLayout;
    actionRow->setSpacing(theme.space(8));
    QPushButton* newFolder = makeButton(tr("New folder"), QStringLiteral("filled"));
    connect(newFolder, &QPushButton::clicked, this, [this] { fileView_->onNewFolder(); });
    actionRow->addWidget(newFolder);

    QPushButton* list = makeButton(tr("List"), QStringLiteral("outlined"));
    connect(list, &QPushButton::clicked, this, [this] { fileView_->setViewMode(ViewMode::Table); });
    actionRow->addWidget(list);

    QPushButton* grid = makeButton(tr("Grid"), QStringLiteral("outlined"));
    grid->setEnabled(false);
    grid->setToolTip(tr("Grid view is not available yet"));
    actionRow->addWidget(grid);

    sortButton_ = makeButton(tr("Sort"), QStringLiteral("outlined"));
    actionRow->addWidget(sortButton_);

    QPushButton* split = makeButton(tr("Split view"), QStringLiteral("outlined"));
    split->setEnabled(false);
    split->setToolTip(tr("Split view is not available yet"));
    actionRow->addWidget(split);

    actionsButton_ = makeButton(tr("Actions"), QStringLiteral("text"));
    actionRow->addWidget(actionsButton_);
    actionRow->addStretch(1);
    content->addLayout(actionRow);

    // File list
    fileView_ = new FileView(this);
    fileView_->setObjectName(QStringLiteral("fileView"));
    content->addWidget(fileView_, 1);

    // Status line
    auto* statusRow = new QHBoxLayout;
    statusRow->setSpacing(theme.space(16));
    statusItems_ = new QLabel(this);
    statusItems_->setObjectName(QStringLiteral("statusItems"));
    statusItems_->setProperty("textStyle", QStringLiteral("caption"));
    statusSpace_ = new QLabel(this);
    statusSpace_->setObjectName(QStringLiteral("statusSpace"));
    statusSpace_->setProperty("textStyle", QStringLiteral("caption"));
    statusRow->addWidget(statusItems_);
    statusRow->addWidget(statusSpace_);
    statusRow->addStretch(1);
    content->addLayout(statusRow);

    body->addLayout(content, 1);
    rootLayout->addLayout(body, 1);

    applyThemeMetrics();
}

void MainWindow::applyThemeMetrics()
{
    const int size = Theme::instance().metrics().controlHeight;
    for (QToolButton* button : std::as_const(iconButtons_))
        button->setFixedSize(size, size);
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
    connect(editLocation, &QAction::triggered, breadcrumb_, &BreadcrumbBar::startEditing);
    addAction(editLocation);

    // FileView → workspace
    connect(fv, &FileView::pathChanged, this, &MainWindow::onPathChanged);
    connect(fv, &FileView::statusChanged, this, &MainWindow::updateStatusLine);
    connect(fv, &FileView::selectionSummaryChanged, this, [this](int count, qint64 bytes) {
        selectedCount_ = count;
        selectedBytes_ = bytes;
        updateStatusLine();
    });
    connect(fv, &FileView::canGoBackChanged,    ui->actionBack,    &QAction::setEnabled);
    connect(fv, &FileView::canGoForwardChanged, ui->actionForward, &QAction::setEnabled);
    connect(fv, &FileView::canGoUpChanged,      ui->actionUp,      &QAction::setEnabled);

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

    // Buttons with menus
    connect(menuButton_, &QPushButton::clicked, this, [this] {
        appMenu_->exec(menuButton_->mapToGlobal(QPoint(0, menuButton_->height())));
    });
    connect(sortButton_, &QPushButton::clicked, this, [this] {
        sortMenu_->exec(sortButton_->mapToGlobal(QPoint(0, sortButton_->height())));
    });
    connect(actionsButton_, &QPushButton::clicked, this, [this] {
        fileView_->showActionsMenu(actionsButton_->mapToGlobal(QPoint(0, actionsButton_->height())));
    });
}

void MainWindow::setupTabs()
{
    tabs_->addFolderTab(QDir::homePath());

    // Switching tabs opens that tab's folder. Tabs share one file list and
    // one Back/Forward history for now.
    connect(tabs_, &QTabBar::currentChanged, this, [this](int index) {
        const QString path = tabs_->tabPath(index);
        if (index >= 0 && !path.isEmpty() && path != fileView_->currentPath())
            fileView_->navigateTo(path);
    });
    connect(tabs_, &QTabBar::tabCloseRequested, this, [this](int index) {
        if (tabs_->count() > 1) tabs_->removeTab(index);
    });

    auto* newTab = new QAction(tr("New Tab"), this);
    newTab->setShortcut(QKeySequence::AddTab);
    connect(newTab, &QAction::triggered, this, [this] {
        tabs_->setCurrentIndex(tabs_->addFolderTab(fileView_->currentPath()));
    });
    auto* closeTab = new QAction(tr("Close Tab"), this);
    closeTab->setShortcut(QKeySequence::Close);
    connect(closeTab, &QAction::triggered, this, [this] {
        if (tabs_->count() > 1) tabs_->removeTab(tabs_->currentIndex());
    });
    addActions({newTab, closeTab});
}

void MainWindow::onPathChanged(const QString& path)
{
    setWindowTitle(tr("File Manager - %1").arg(path));
    folderTitle_->setText(FileFormat::folderName(path));
    breadcrumb_->setPath(path);
    sidebar_->setCurrentPath(path);
    if (tabs_->currentIndex() >= 0)
        tabs_->setTabPath(tabs_->currentIndex(), path);
    updateStatusLine();
}

void MainWindow::updateStatusLine()
{
    statusItems_->setText(FileFormat::itemSummary(fileView_->itemCount(),
                                                  selectedCount_, selectedBytes_));
    const QStorageInfo volume(fileView_->currentPath());
    statusSpace_->setText(volume.isValid() ? FileFormat::available(volume.bytesAvailable())
                                           : QString());
}

void MainWindow::setupAppMenu()
{
    appMenu_ = new QMenu(this);
    appMenu_->addActions({ui->actionNewFolder});
    appMenu_->addSeparator();
    appMenu_->addActions({ui->actionCopy, ui->actionPaste, ui->actionDelete});
    appMenu_->addSeparator();
    appMenu_->addActions({ui->actionBack, ui->actionForward, ui->actionUp, ui->actionRefresh});
    appMenu_->addSeparator();
    appMenu_->addMenu(themeMenu_);
    appMenu_->addMenu(densityMenu_);
    connect(appMenu_, &QMenu::aboutToShow, this, &MainWindow::updateFileMenuActions);
}

void MainWindow::setupSortMenu()
{
    sortMenu_ = new QMenu(this);
    auto* columns = new QActionGroup(sortMenu_);
    auto* orders = new QActionGroup(sortMenu_);

    const QList<QPair<QString, int>> byColumn = {
        {tr("Name"), Name}, {tr("Kind"), Kind}, {tr("Modified"), Modified}, {tr("Size"), Size}};
    for (const auto& [label, column] : byColumn) {
        QAction* a = columns->addAction(label);
        a->setCheckable(true);
        a->setData(column);
    }
    QAction* ascending = orders->addAction(tr("Ascending"));
    QAction* descending = orders->addAction(tr("Descending"));
    ascending->setCheckable(true);
    descending->setCheckable(true);
    sortMenu_->addActions(columns->actions());
    sortMenu_->addSeparator();
    sortMenu_->addActions(orders->actions());

    auto* header = fileView_->findChild<QHeaderView*>(QStringLiteral("fileHeader"));
    auto apply = [this, columns, descending] {
        const int column = columns->checkedAction() ? columns->checkedAction()->data().toInt() : Name;
        fileView_->setSortColumn(column, descending->isChecked() ? Qt::DescendingOrder
                                                                 : Qt::AscendingOrder);
    };
    connect(columns, &QActionGroup::triggered, this, apply);
    connect(orders, &QActionGroup::triggered, this, apply);

    // Show the current sort (it can also change by clicking a column header).
    connect(sortMenu_, &QMenu::aboutToShow, this, [columns, ascending, descending, header] {
        const int section = header ? header->sortIndicatorSection() : Name;
        for (QAction* a : columns->actions())
            a->setChecked(a->data().toInt() == section);
        const bool desc = header && header->sortIndicatorOrder() == Qt::DescendingOrder;
        descending->setChecked(desc);
        ascending->setChecked(!desc);
    });
}

void MainWindow::setupAppearanceMenu() {
    Theme& theme = Theme::instance();

    // Two independent choices: color mode and density.
    auto* modeGroup = new QActionGroup(this);
    QAction* light = modeGroup->addAction(tr("&Light"));
    QAction* dark  = modeGroup->addAction(tr("&Dark"));

    auto* densityGroup = new QActionGroup(this);
    QAction* comfortable = densityGroup->addAction(tr("&Comfortable"));
    QAction* compact     = densityGroup->addAction(tr("C&ompact"));

    for (QAction* a : {light, dark, comfortable, compact})
        a->setCheckable(true);

    themeMenu_ = ui->menuView->addMenu(tr("&Theme"));
    themeMenu_->addActions(modeGroup->actions());
    densityMenu_ = ui->menuView->addMenu(tr("&Density"));
    densityMenu_->addActions(densityGroup->actions());

    auto syncChecks = [=, &theme] {
        light->setChecked(theme.mode() == Theme::Mode::Light);
        dark->setChecked(theme.mode() == Theme::Mode::Dark);
        comfortable->setChecked(theme.density() == Theme::Density::Comfortable);
        compact->setChecked(theme.density() == Theme::Density::Compact);
    };
    syncChecks();

    connect(light, &QAction::triggered, this, [&theme] { theme.setMode(Theme::Mode::Light); });
    connect(dark,  &QAction::triggered, this, [&theme] { theme.setMode(Theme::Mode::Dark); });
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
