// tests/integration/test_workspace_integration.cpp
//
// MainWindow on workspace layout v3: the app toolbar (navigation, New menu,
// folder tabs, search), the location row, the status line, the "coming
// soon" screen for unbuilt features and the saved Show Hidden Files choice.

#include <gtest/gtest.h>

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include "gui/coming_soon_page.hpp"
#include "gui/conflict_dialog.hpp"
#include "gui/dropdown_button.hpp"
#include "controllers/file_operation_queue.hpp"
#include "gui/file_view.hpp"
#include "gui/folder_tab_bar.hpp"
#include "gui/main_window.hpp"
#include "gui/navigation_sidebar.hpp"
#include "gui/operation_status.hpp"
#include "gui/search_field.hpp"
#include "gui/toast.hpp"
#include "gui/settings_page.hpp"
#include "gui/view_toggle.hpp"
#include "gui/workspace_layout.hpp"

namespace {

class WorkspaceIntegrationTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        if (!QCoreApplication::instance()) {
            static int   argc   = 0;
            static char* argv[] = { nullptr };
            new QApplication(argc, argv);
        }
        // Keep QSettings away from the user's real preferences.
        settingsDir_ = new QTemporaryDir;
        QCoreApplication::setOrganizationName(QStringLiteral("FileManagerTests"));
        QCoreApplication::setApplicationName(QStringLiteral("workspace_integration"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir_->path());
    }

    static void TearDownTestSuite() {
        delete settingsDir_;
        settingsDir_ = nullptr;
    }

    void SetUp() override { QSettings().clear(); }

    static QStringList menuTexts(const QMenu* menu) {
        QStringList out;
        for (const QAction* a : menu->actions())
            if (!a->isSeparator()) out << a->text();
        return out;
    }

    static QWidget* currentContent(MainWindow& window) {
        auto* stack = window.findChild<QStackedWidget*>(QStringLiteral("contentStack"));
        return stack ? stack->currentWidget() : nullptr;
    }

    static QString soonFeature(MainWindow& window) {
        auto* page = window.findChild<ComingSoonPage*>(QStringLiteral("comingSoonPage"));
        return page && currentContent(window) == page ? page->feature() : QString();
    }

    template <typename Pred>
    static bool waitFor(Pred done, int timeoutMs = 10000) {
        QElapsedTimer timer;
        timer.start();
        while (!done() && timer.elapsed() < timeoutMs)
            QTest::qWait(10);
        return done();
    }

    static void write(const QString& path, const QByteArray& content) {
        QFile f(path);
        ASSERT_TRUE(f.open(QIODevice::WriteOnly));
        f.write(content);
    }

    static QTemporaryDir* settingsDir_;
};

QTemporaryDir* WorkspaceIntegrationTest::settingsDir_ = nullptr;

} // namespace

// The v3 toolbar drops the app name, Operations, Menu, Sort and Actions.
TEST_F(WorkspaceIntegrationTest, ToolbarHasNoRemovedControls) {
    MainWindow window;
    const QStringList removed = {"File Manager", "Operations", "Menu", "Actions", "Sort",
                                 "New folder", "+ Tab", "List", "Grid", "Split view"};
    for (const QAbstractButton* button : window.findChildren<QAbstractButton*>())
        EXPECT_FALSE(removed.contains(button->text())) << button->text().toStdString();
    for (const QLabel* label : window.findChildren<QLabel*>())
        EXPECT_NE(label->text(), "File Manager");
    EXPECT_EQ(window.findChild<QLabel*>(QStringLiteral("folderTitle")), nullptr);
}

TEST_F(WorkspaceIntegrationTest, ToolbarHoldsNavigationNewTabsAndSearch) {
    MainWindow window;
    window.resize(1280, 800);
    window.show();
    QApplication::processEvents();

    auto* cluster = window.findChild<QWidget*>(QStringLiteral("navCluster"));
    auto* newButton = window.findChild<DropdownButton*>(QStringLiteral("newButton"));
    auto* tabs = window.findChild<FolderTabBar*>();
    auto* newTab = window.findChild<QToolButton*>(QStringLiteral("newTabButton"));
    auto* search = window.findChild<SearchField*>();
    auto* sidebar = window.findChild<NavigationSidebar*>();
    ASSERT_TRUE(cluster && newButton && tabs && newTab && search && sidebar);

    EXPECT_EQ(cluster->width(), WorkspaceLayout::kNavClusterWidth);
    EXPECT_EQ(newButton->text(), "New");
    EXPECT_EQ(newButton->parentWidget(), cluster);

    // Back, Forward and Up are icon buttons in the cluster.
    int historyButtons = 0;
    for (const QToolButton* b : cluster->findChildren<QToolButton*>()) {
        const QString name = b->defaultAction() ? b->defaultAction()->objectName() : QString();
        if (name == "actionBack" || name == "actionForward" || name == "actionUp")
            ++historyButtons;
    }
    EXPECT_EQ(historyButtons, 3);

    // One toolbar row above the sidebar, in order: cluster, tabs, +, search.
    auto top = [&window](QWidget* w) { return w->mapTo(&window, QPoint(0, 0)); };
    EXPECT_LT(top(tabs).y(), top(sidebar).y());
    EXPECT_LT(top(search).y(), top(sidebar).y());
    EXPECT_LT(top(cluster).x(), top(tabs).x());
    EXPECT_LT(top(tabs).x(), top(newTab).x());
    EXPECT_LT(top(newTab).x(), top(search).x());
    // Search is right-aligned in the toolbar.
    EXPECT_EQ(top(search).x() + search->width(),
              window.centralWidget()->width() - window.centralWidget()->layout()->contentsMargins().right());
}

TEST_F(WorkspaceIntegrationTest, NewTabButtonOpensTheCurrentFolder) {
    MainWindow window;
    auto* tabs = window.findChild<FolderTabBar*>();
    auto* newTab = window.findChild<QToolButton*>(QStringLiteral("newTabButton"));
    ASSERT_TRUE(tabs && newTab);
    ASSERT_EQ(tabs->count(), 1);
    newTab->click();
    EXPECT_EQ(tabs->count(), 2);
    EXPECT_EQ(tabs->currentIndex(), 1);
    EXPECT_EQ(tabs->tabPath(1), QDir::homePath());
}

TEST_F(WorkspaceIntegrationTest, NewMenuOffersFolderFilesAndWindow) {
    MainWindow window;
    auto* menu = window.findChild<QMenu*>(QStringLiteral("newMenu"));
    auto* newButton = window.findChild<DropdownButton*>(QStringLiteral("newButton"));
    ASSERT_TRUE(menu && newButton);
    EXPECT_EQ(newButton->menu(), menu);

    emit menu->aboutToShow();
    emit menu->aboutToShow();  // rebuilt each time, never duplicated
    const QStringList items = menuTexts(menu);
    EXPECT_EQ(items.first(), "Folder");
    EXPECT_EQ(items.at(1), "Text Document");
    EXPECT_EQ(items.last(), "New Window");
    EXPECT_EQ(items.count("Folder"), 1);
    EXPECT_EQ(items.count("Text Document"), 1);
    EXPECT_EQ(items.count("New Window"), 1);

    // Folder shows the same shortcut as the File menu's New Folder.
    auto* actionNewFolder = window.findChild<QAction*>(QStringLiteral("actionNewFolder"));
    ASSERT_NE(actionNewFolder, nullptr);
    EXPECT_EQ(actionNewFolder->shortcut(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N));
    EXPECT_EQ(menu->actions().first()->shortcut(), actionNewFolder->shortcut());
    EXPECT_EQ(menu->actions().first()->shortcutContext(), Qt::WidgetShortcut);
    EXPECT_EQ(menu->actions().last()->shortcut(), QKeySequence(QKeySequence::New));
}

TEST_F(WorkspaceIntegrationTest, LocationRowAndStatusLine) {
    MainWindow window;
    window.resize(1280, 800);
    window.show();
    QApplication::processEvents();

    auto* toggle = window.findChild<ViewToggle*>();
    auto* split = window.findChild<QToolButton*>(QStringLiteral("splitViewButton"));
    auto* status = window.findChild<OperationStatus*>();
    auto* items = window.findChild<QLabel*>(QStringLiteral("statusItems"));
    auto* space = window.findChild<QLabel*>(QStringLiteral("statusSpace"));
    auto* files = window.findChild<QWidget*>(QStringLiteral("filesPage"));
    ASSERT_TRUE(toggle && split && status && items && space && files);

    EXPECT_EQ(toggle->view(), ViewToggle::View::List);
    EXPECT_LT(toggle->x(), split->x());
    EXPECT_TRUE(status->isHidden());  // until a file operation reports progress
    // Free space sits on the right of the status line.
    EXPECT_EQ(space->geometry().right(), files->contentsRect().right());
    EXPECT_LT(items->x(), space->x());
}

TEST_F(WorkspaceIntegrationTest, UnbuiltFeaturesShowTheComingSoonScreen) {
    MainWindow window;
    auto* files = window.findChild<QWidget*>(QStringLiteral("filesPage"));
    auto* page = window.findChild<ComingSoonPage*>(QStringLiteral("comingSoonPage"));
    auto* toggle = window.findChild<ViewToggle*>();
    auto* split = window.findChild<QToolButton*>(QStringLiteral("splitViewButton"));
    auto* settings = window.findChild<QPushButton*>(QStringLiteral("settingsButton"));
    auto* status = window.findChild<OperationStatus*>();
    auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
    ASSERT_TRUE(files && page && toggle && split && settings && status && fileView);
    ASSERT_EQ(currentContent(window), files);

    toggle->button(ViewToggle::View::Grid)->click();
    EXPECT_EQ(soonFeature(window), "Grid view");
    EXPECT_EQ(toggle->view(), ViewToggle::View::List);
    page->backButton()->click();
    EXPECT_EQ(currentContent(window), files);

    split->click();
    EXPECT_EQ(soonFeature(window), "Split view");

    // List returns to the files.
    toggle->button(ViewToggle::View::List)->click();
    EXPECT_EQ(currentContent(window), files);

    // The operation status opens the File operations screen, not "soon".
    emit status->clicked();
    auto* operations = window.findChild<QWidget*>(QStringLiteral("fileOperationsPage"));
    ASSERT_NE(operations, nullptr);
    EXPECT_EQ(currentContent(window), operations);
    toggle->button(ViewToggle::View::List)->click();

    emit fileView->comingSoonRequested(QStringLiteral("Preview pane"));
    EXPECT_EQ(soonFeature(window), "Preview pane");
}

TEST_F(WorkspaceIntegrationTest, SettingsOpensAsATabInPlaceOfTheSidebar) {
    MainWindow window;
    auto* files = window.findChild<QWidget*>(QStringLiteral("filesPage"));
    auto* settingsPage = window.findChild<SettingsPage*>(QStringLiteral("settingsPage"));
    auto* button = window.findChild<QPushButton*>(QStringLiteral("settingsButton"));
    auto* tabs = window.findChild<FolderTabBar*>();
    auto* sidebar = window.findChild<NavigationSidebar*>();
    auto* search = window.findChild<SearchField*>();
    ASSERT_TRUE(files && settingsPage && button && tabs && sidebar && search);

    button->click();
    EXPECT_EQ(currentContent(window), settingsPage);
    ASSERT_EQ(tabs->count(), 2);
    EXPECT_TRUE(tabs->isSettingsTab(tabs->currentIndex()));
    EXPECT_EQ(tabs->tabText(tabs->currentIndex()), "Settings");
    EXPECT_TRUE(tabs->tabPath(tabs->currentIndex()).isEmpty());
    EXPECT_TRUE(sidebar->isHidden());
    EXPECT_EQ(search->lineEdit()->placeholderText(), "Search settings");

    // Opening it again reuses the tab.
    window.showSettings();
    EXPECT_EQ(tabs->count(), 2);

    // The folder tab brings the files and the sidebar back.
    tabs->setCurrentIndex(0);
    EXPECT_EQ(currentContent(window), files);
    EXPECT_FALSE(sidebar->isHidden());
    EXPECT_EQ(search->lineEdit()->placeholderText(), "Search this folder");

    // The last folder tab cannot be closed; the Settings tab can.
    emit tabs->tabCloseRequested(0);
    EXPECT_EQ(tabs->count(), 2);
    emit tabs->tabCloseRequested(tabs->settingsTabIndex());
    EXPECT_EQ(tabs->count(), 1);
    EXPECT_EQ(tabs->settingsTabIndex(), -1);
}

TEST_F(WorkspaceIntegrationTest, NavigatingFromSettingsReturnsToTheFolderTab) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    MainWindow window;
    auto* files = window.findChild<QWidget*>(QStringLiteral("filesPage"));
    auto* tabs = window.findChild<FolderTabBar*>();
    auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
    ASSERT_TRUE(files && tabs && fileView);

    window.showSettings();
    fileView->navigateTo(dir.path());
    EXPECT_EQ(currentContent(window), files);
    EXPECT_FALSE(tabs->isSettingsTab(tabs->currentIndex()));
    EXPECT_EQ(tabs->tabPath(tabs->currentIndex()), fileView->currentPath());
    EXPECT_GE(tabs->settingsTabIndex(), 0);  // Settings stays open
}

TEST_F(WorkspaceIntegrationTest, ComingSoonFromSettingsGoesBackToSettings) {
    MainWindow window;
    auto* page = window.findChild<ComingSoonPage*>(QStringLiteral("comingSoonPage"));
    auto* settingsPage = window.findChild<SettingsPage*>(QStringLiteral("settingsPage"));
    ASSERT_TRUE(page && settingsPage);

    window.showSettings();
    settingsPage->requestComingSoon(QStringLiteral("Plugin management"));
    EXPECT_EQ(soonFeature(window), "Plugin management");
    EXPECT_EQ(page->backButton()->text(), "Back to settings");
    page->backButton()->click();
    EXPECT_EQ(currentContent(window), settingsPage);

    // From the files it still says "Back to files".
    window.showFiles();
    window.showComingSoon(QStringLiteral("Split view"));
    EXPECT_EQ(page->backButton()->text(), "Back to files");
}

TEST_F(WorkspaceIntegrationTest, SettingsCategoriesAndResetConfirmation) {
    SettingsPage settings;
    using Category = SettingsPage::Category;
    EXPECT_EQ(settings.currentCategory(), Category::General);
    settings.showCategory(Category::About);
    EXPECT_EQ(settings.currentCategory(), Category::About);

    // Every category has its panel, headed by its name.
    const QStringList names = {"General", "Appearance", "Files & folders", "Previews",
                               "File operations", "Plugins", "Keyboard & accessibility", "About"};
    for (int i = 0; i < names.size(); ++i) {
        QWidget* panel = settings.panel(static_cast<Category>(i));
        ASSERT_NE(panel, nullptr) << names[i].toStdString();
        bool headed = false;
        for (const QLabel* label : panel->findChildren<QLabel*>())
            headed |= label->property("textStyle") == "headline" && label->text() == names[i];
        EXPECT_TRUE(headed) << names[i].toStdString();
    }

    // About's "Keyboard shortcuts…" opens that category.
    for (QPushButton* b : settings.panel(Category::About)->findChildren<QPushButton*>())
        if (b->text() == QStringLiteral("Keyboard shortcuts…")) b->click();
    EXPECT_EQ(settings.currentCategory(), Category::KeyboardAndAccessibility);

    // "Reset this category…" asks first; Cancel closes without resetting.
    auto* reset = settings.panel(Category::General)->findChild<QPushButton*>(
        QStringLiteral("resetCategoryButton"));
    ASSERT_NE(reset, nullptr);
    reset->click();
    auto* dialog = settings.findChild<QDialog*>(QStringLiteral("resetDialog"));
    ASSERT_NE(dialog, nullptr);
    EXPECT_TRUE(dialog->isVisible());
    auto* cancel = dialog->findChild<QPushButton*>(QStringLiteral("resetCancel"));
    ASSERT_NE(cancel, nullptr);
    EXPECT_TRUE(cancel->isDefault());
    cancel->click();
    EXPECT_FALSE(dialog->isVisible());
}

TEST_F(WorkspaceIntegrationTest, ResetCategoryRestoresDefaultsOnScreen) {
    SettingsPage settings;
    settings.show();
    using Category = SettingsPage::Category;
    auto startupSelect = [&] {
        return settings.panel(Category::General)->findChild<QComboBox*>();  // first row
    };
    startupSelect()->setCurrentIndex(2);  // Documents
    ASSERT_EQ(QSettings().value("general/startupLocation").toString(), QStringLiteral("documents"));

    settings.panel(Category::General)->findChild<QPushButton*>(QStringLiteral("resetCategoryButton"))->click();
    auto* dialog = settings.findChild<QDialog*>(QStringLiteral("resetDialog"));
    ASSERT_NE(dialog, nullptr);
    dialog->findChild<QPushButton*>(QStringLiteral("resetConfirm"))->click();

    EXPECT_FALSE(QSettings().contains("general/startupLocation"));
    EXPECT_EQ(startupSelect()->currentIndex(), 0);  // the rebuilt panel shows Home
}

TEST_F(WorkspaceIntegrationTest, SearchShowsComingSoonOnEnterWithText) {
    MainWindow window;
    auto* search = window.findChild<SearchField*>();
    ASSERT_NE(search, nullptr);
    auto* files = window.findChild<QWidget*>(QStringLiteral("filesPage"));

    emit search->lineEdit()->returnPressed();  // empty: nothing happens
    EXPECT_EQ(currentContent(window), files);

    search->lineEdit()->setText(QStringLiteral("report"));
    emit search->lineEdit()->returnPressed();
    EXPECT_EQ(soonFeature(window), "Search");
}

TEST_F(WorkspaceIntegrationTest, NavigatingLeavesTheComingSoonScreen) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    MainWindow window;
    auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
    auto* files = window.findChild<QWidget*>(QStringLiteral("filesPage"));
    ASSERT_TRUE(fileView && files);

    window.showComingSoon(QStringLiteral("Grid view"));
    ASSERT_NE(currentContent(window), files);
    fileView->navigateTo(dir.path());
    EXPECT_EQ(currentContent(window), files);
}

TEST_F(WorkspaceIntegrationTest, HiddenFilesDefaultOnAndRemembered) {
    {
        MainWindow window;
        auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
        ASSERT_NE(fileView, nullptr);
        EXPECT_TRUE(fileView->showHiddenFiles());

        fileView->showHiddenAction()->trigger();
        EXPECT_FALSE(fileView->showHiddenFiles());
        EXPECT_EQ(QSettings().value("view/showHiddenFiles"), QVariant(false));
    }
    MainWindow reopened;
    auto* fileView = reopened.findChild<FileView*>(QStringLiteral("fileView"));
    ASSERT_NE(fileView, nullptr);
    EXPECT_FALSE(fileView->showHiddenFiles());
}

// --- Background copy and move (Figma 24:1087 status line, 24:2235 screen) ---

TEST_F(WorkspaceIntegrationTest, PasteShowsProgressThenAToast) {
    QTemporaryDir dir;
    write(dir.filePath("a.txt"), "a");
    QDir(dir.path()).mkdir("dst");
    MainWindow window;
    window.resize(1280, 800);
    window.show();
    auto* status = window.findChild<OperationStatus*>();
    auto* toast = window.findChild<Toast*>();
    auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
    ASSERT_TRUE(status && toast && fileView);

    FileOperation* op = fileView->operationQueue()->enqueue(
        FileOperation::Kind::Copy, {dir.filePath("a.txt")}, dir.filePath("dst"));

    EXPECT_FALSE(status->isHidden()) << "the status line shows the running job";
    EXPECT_EQ(status->text(), "Preparing to copy 1 item");
    ASSERT_TRUE(waitFor([op] { return op->isFinished(); }));
    EXPECT_TRUE(status->isHidden());
    EXPECT_TRUE(toast->isVisible());
    EXPECT_EQ(toast->message(), "1 item copied");
    EXPECT_TRUE(QFile::exists(dir.filePath("dst/a.txt")));
}

TEST_F(WorkspaceIntegrationTest, NameConflictOpensTheConflictDialog) {
    QTemporaryDir dir;
    QDir(dir.path()).mkdir("dst");
    write(dir.filePath("a.txt"), "new");
    write(dir.filePath("dst/a.txt"), "old");
    MainWindow window;
    window.show();
    auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
    ASSERT_NE(fileView, nullptr);

    FileOperation* op = fileView->operationQueue()->enqueue(
        FileOperation::Kind::Copy, {dir.filePath("a.txt")}, dir.filePath("dst"));
    ConflictDialog* dialog = nullptr;
    ASSERT_TRUE(waitFor([&] { return (dialog = window.findChild<ConflictDialog*>()) != nullptr; }));
    EXPECT_FALSE(op->isFinished()) << "the job waits for the answer";

    dialog->keepBothButton()->click();
    ASSERT_TRUE(waitFor([op] { return op->isFinished(); }));
    EXPECT_EQ(op->state(), FileOperation::State::Completed);
    QFile copy(dir.filePath("dst/a (copy).txt"));
    ASSERT_TRUE(copy.open(QIODevice::ReadOnly));
    EXPECT_EQ(copy.readAll(), "new");
}

TEST_F(WorkspaceIntegrationTest, FailedJobShowsReviewAndDetailsOpensTheScreen) {
    QTemporaryDir dir;
    QDir(dir.path()).mkdir("dst");
    write(dir.filePath("a.txt"), "a");
    QFile::setPermissions(dir.filePath("dst"), QFile::ReadOwner | QFile::ExeOwner);
    if (QFileInfo(dir.filePath("dst")).isWritable())
        GTEST_SKIP() << "running with permissions that ignore read-only folders";
    MainWindow window;
    window.show();
    auto* status = window.findChild<OperationStatus*>();
    auto* toast = window.findChild<Toast*>();
    auto* fileView = window.findChild<FileView*>(QStringLiteral("fileView"));
    auto* operations = window.findChild<QWidget*>(QStringLiteral("fileOperationsPage"));
    ASSERT_TRUE(status && toast && fileView && operations);

    FileOperation* op = fileView->operationQueue()->enqueue(
        FileOperation::Kind::Copy, {dir.filePath("a.txt")}, dir.filePath("dst"));
    ASSERT_TRUE(waitFor([op] { return op->isFinished(); }));

    EXPECT_TRUE(status->isError());
    EXPECT_EQ(status->text(), "1 file could not be copied · Review");
    EXPECT_EQ(toast->kind(), Toast::Kind::Error);
    toast->actionButton()->click();  // "Details"
    EXPECT_EQ(currentContent(window), operations);

    fileView->operationQueue()->dismiss(op);
    EXPECT_TRUE(status->isHidden()) << "dismissing the failure clears the status line";
    QFile::setPermissions(dir.filePath("dst"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}
