// tests/unit/test_workspace_system.cpp
//
// WorkspaceSystem under QCoreApplication: no window, no `ui` label.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>

#include "controllers/workspace_system.hpp"

namespace {

class WorkspaceSystemTest : public ::testing::Test {
protected:
    static void SetUpTestSuite()
    {
        if (!QCoreApplication::instance()) {
            static int argc = 0;
            static char* argv[] = {nullptr};
            new QCoreApplication(argc, argv);
        }
        // Keep QSettings away from the user's real preferences.
        settingsDir_ = new QTemporaryDir;
        QCoreApplication::setOrganizationName(QStringLiteral("FileManagerTests"));
        QCoreApplication::setApplicationName(QStringLiteral("workspace_system"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir_->path());
    }

    static void TearDownTestSuite()
    {
        delete settingsDir_;
        settingsDir_ = nullptr;
    }

    void SetUp() override { QSettings().clear(); }

    static QTemporaryDir* settingsDir_;
};

QTemporaryDir* WorkspaceSystemTest::settingsDir_ = nullptr;

TEST_F(WorkspaceSystemTest, HiddenFilesShownUntilTurnedOff)
{
    EXPECT_TRUE(WorkspaceSystem::showHiddenFiles());
    WorkspaceSystem::setShowHiddenFiles(false);
    EXPECT_FALSE(WorkspaceSystem::showHiddenFiles());
    WorkspaceSystem::setShowHiddenFiles(true);
    EXPECT_TRUE(WorkspaceSystem::showHiddenFiles());
}

TEST_F(WorkspaceSystemTest, HiddenFilesUseTheExistingKey)
{
    // Users who already chose keep their choice.
    QSettings().setValue(QStringLiteral("view/showHiddenFiles"), false);
    EXPECT_FALSE(WorkspaceSystem::showHiddenFiles());
}

TEST_F(WorkspaceSystemTest, ResetFilesAndFoldersRestoresDefaults)
{
    WorkspaceSystem::setShowHiddenFiles(false);
    WorkspaceSystem::setColumnVisible(2, false);
    WorkspaceSystem::setGridView(true);
    WorkspaceSystem::setSortBy(WorkspaceSystem::SortBy::SizeDesc);
    WorkspaceSystem::setFoldersFirst(false);
    WorkspaceSystem::setRememberFolderView(true);
    WorkspaceSystem::setFolderView(QStringLiteral("/kept"), {true, WorkspaceSystem::SortBy::SizeAsc});
    WorkspaceSystem::resetFilesAndFolders();
    EXPECT_FALSE(WorkspaceSystem::rememberFolderView());
    // Saved folders are history: kept, so turning the switch back on restores them.
    WorkspaceSystem::setRememberFolderView(true);
    EXPECT_TRUE(WorkspaceSystem::folderView(QStringLiteral("/kept")).grid);
    WorkspaceSystem::setRememberFolderView(false);
    EXPECT_TRUE(WorkspaceSystem::foldersFirst());
    EXPECT_EQ(WorkspaceSystem::sortBy(), WorkspaceSystem::SortBy::NameAsc);
    EXPECT_FALSE(WorkspaceSystem::gridView());
    EXPECT_TRUE(WorkspaceSystem::showHiddenFiles());
    EXPECT_TRUE(WorkspaceSystem::visibleColumns()[2]);
    // Removed, not written: a later default change reaches users who never chose.
    EXPECT_FALSE(QSettings().contains(QStringLiteral("view/showHiddenFiles")));
}

TEST_F(WorkspaceSystemTest, HiddenColumnIsRemembered)
{
    EXPECT_TRUE(WorkspaceSystem::visibleColumns()[3]);
    WorkspaceSystem::setColumnVisible(3, false);
    EXPECT_FALSE(WorkspaceSystem::visibleColumns()[3]);
    EXPECT_TRUE(WorkspaceSystem::visibleColumns()[1]);
    WorkspaceSystem::setColumnVisible(3, true);
    EXPECT_TRUE(WorkspaceSystem::visibleColumns()[3]);
}

TEST_F(WorkspaceSystemTest, NameColumnCannotBeHidden)
{
    WorkspaceSystem::setColumnVisible(0, false);
    EXPECT_TRUE(WorkspaceSystem::visibleColumns()[0]);
    EXPECT_FALSE(QSettings().contains(QStringLiteral("files/visibleColumns")));
}

TEST_F(WorkspaceSystemTest, SortIsNameAscendingUntilChosen)
{
    EXPECT_EQ(WorkspaceSystem::sortBy(), WorkspaceSystem::SortBy::NameAsc);
    WorkspaceSystem::setSortBy(WorkspaceSystem::SortBy::ModifiedDesc);
    EXPECT_EQ(WorkspaceSystem::sortBy(), WorkspaceSystem::SortBy::ModifiedDesc);
    EXPECT_EQ(QSettings().value(QStringLiteral("files/sortBy")).toString(), "modified-desc");
}

TEST_F(WorkspaceSystemTest, FoldersFirstUntilTurnedOff)
{
    EXPECT_TRUE(WorkspaceSystem::foldersFirst());
    WorkspaceSystem::setFoldersFirst(false);
    EXPECT_FALSE(WorkspaceSystem::foldersFirst());
}

TEST_F(WorkspaceSystemTest, FolderViewIsTheDefaultUntilRememberingIsOn)
{
    EXPECT_FALSE(WorkspaceSystem::rememberFolderView());
    WorkspaceSystem::setGridView(true);
    WorkspaceSystem::setSortBy(WorkspaceSystem::SortBy::ModifiedDesc);
    WorkspaceSystem::setFolderView(QStringLiteral("/a"), {false, WorkspaceSystem::SortBy::SizeAsc});

    // Off: every folder uses Default view and Sort by.
    const workspace::FolderView defaults{true, WorkspaceSystem::SortBy::ModifiedDesc};
    EXPECT_EQ(WorkspaceSystem::folderView(QStringLiteral("/a")), defaults);

    // On: a saved folder has its own; others still use the defaults.
    WorkspaceSystem::setRememberFolderView(true);
    const workspace::FolderView own{false, WorkspaceSystem::SortBy::SizeAsc};
    EXPECT_EQ(WorkspaceSystem::folderView(QStringLiteral("/a")), own);
    EXPECT_EQ(WorkspaceSystem::folderView(QStringLiteral("/b")), defaults);
}

TEST_F(WorkspaceSystemTest, NoFolderViewIsSavedForAnEmptyPath)
{
    WorkspaceSystem::setFolderView(QString(), {true, WorkspaceSystem::SortBy::SizeAsc});
    EXPECT_FALSE(QSettings().contains(QStringLiteral("folderViews/recent")));
}

TEST_F(WorkspaceSystemTest, StartupIsHomeUntilChosen)
{
    EXPECT_EQ(WorkspaceSystem::startupLocation(), WorkspaceSystem::StartupLocation::Home);
    EXPECT_EQ(WorkspaceSystem::startupFolder(), QDir::homePath());
}

TEST_F(WorkspaceSystemTest, StartupChoiceIsSavedByName)
{
    using WorkspaceSystem::StartupLocation;
    for (StartupLocation location : {StartupLocation::Home, StartupLocation::Desktop,
                                     StartupLocation::Documents, StartupLocation::LastVisited}) {
        WorkspaceSystem::setStartupLocation(location);
        EXPECT_EQ(WorkspaceSystem::startupLocation(), location);
    }
    EXPECT_EQ(QSettings().value(QStringLiteral("general/startupLocation")).toString(),
              QStringLiteral("last"));
}

TEST_F(WorkspaceSystemTest, UnknownStartupChoiceIsHome)
{
    QSettings().setValue(QStringLiteral("general/startupLocation"), QStringLiteral("nowhere"));
    EXPECT_EQ(WorkspaceSystem::startupLocation(), WorkspaceSystem::StartupLocation::Home);
}

TEST_F(WorkspaceSystemTest, StartupOpensTheLastVisitedFolder)
{
    QTemporaryDir folder;
    ASSERT_TRUE(folder.isValid());
    WorkspaceSystem::setStartupLocation(WorkspaceSystem::StartupLocation::LastVisited);
    WorkspaceSystem::setLastFolder(folder.path());
    EXPECT_EQ(WorkspaceSystem::startupFolder(), folder.path());
}

TEST_F(WorkspaceSystemTest, StartupFallsBackToHomeWhenTheFolderIsGone)
{
    QTemporaryDir folder;
    ASSERT_TRUE(folder.isValid());
    WorkspaceSystem::setStartupLocation(WorkspaceSystem::StartupLocation::LastVisited);
    WorkspaceSystem::setLastFolder(folder.filePath(QStringLiteral("deleted")));
    EXPECT_EQ(WorkspaceSystem::startupFolder(), QDir::homePath());

    // Never visited anything yet.
    QSettings().remove(QStringLiteral("general/lastFolder"));
    EXPECT_EQ(WorkspaceSystem::startupFolder(), QDir::homePath());
}

TEST_F(WorkspaceSystemTest, RestoreTabsIsOffUntilTurnedOn)
{
    EXPECT_FALSE(WorkspaceSystem::restoreTabs());
    WorkspaceSystem::setRestoreTabs(true);
    EXPECT_TRUE(WorkspaceSystem::restoreTabs());
    WorkspaceSystem::setRestoreTabs(false);
    EXPECT_FALSE(WorkspaceSystem::restoreTabs());
}

TEST_F(WorkspaceSystemTest, SavedTabsRoundTrip)
{
    const QStringList folders = {QStringLiteral("/a"), QStringLiteral("/b")};
    WorkspaceSystem::setSavedTabs(folders, 1);
    EXPECT_EQ(WorkspaceSystem::savedTabs().folders, folders);
    EXPECT_EQ(WorkspaceSystem::savedTabs().current, 1);
}

TEST_F(WorkspaceSystemTest, StartupTabsAreTheSavedOnesThatExist)
{
    QTemporaryDir a, b;
    ASSERT_TRUE(a.isValid() && b.isValid());
    WorkspaceSystem::setRestoreTabs(true);
    WorkspaceSystem::setSavedTabs({a.path(), a.filePath(QStringLiteral("deleted")), b.path()}, 2);
    const WorkspaceSystem::Tabs tabs = WorkspaceSystem::startupTabs();
    EXPECT_EQ(tabs.folders, QStringList({a.path(), b.path()}));
    EXPECT_EQ(tabs.current, 1);
}

TEST_F(WorkspaceSystemTest, StartupTabsIgnoreSavedTabsWhenOff)
{
    QTemporaryDir a;
    ASSERT_TRUE(a.isValid());
    WorkspaceSystem::setSavedTabs({a.path()}, 0);
    const WorkspaceSystem::Tabs tabs = WorkspaceSystem::startupTabs();
    EXPECT_EQ(tabs.folders, QStringList({WorkspaceSystem::startupFolder()}));
    EXPECT_EQ(tabs.current, 0);
}

TEST_F(WorkspaceSystemTest, StartupTabsFallBackWhenAllAreGone)
{
    QTemporaryDir a;
    ASSERT_TRUE(a.isValid());
    WorkspaceSystem::setRestoreTabs(true);
    WorkspaceSystem::setSavedTabs({a.filePath(QStringLiteral("deleted"))}, 0);
    EXPECT_EQ(WorkspaceSystem::startupTabs().folders, QStringList({WorkspaceSystem::startupFolder()}));

    // Never saved any.
    QSettings().remove(QStringLiteral("general/tabs"));
    EXPECT_EQ(WorkspaceSystem::startupTabs().folders, QStringList({WorkspaceSystem::startupFolder()}));
}

TEST_F(WorkspaceSystemTest, TemplatesAreVisibleFilesByNameIgnoringCase)
{
    QTemporaryDir folder;
    ASSERT_TRUE(folder.isValid());
    for (const char* name : {"B.txt", "a.md", ".hidden"}) {
        QFile file(folder.filePath(QString::fromUtf8(name)));
        ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    }
    ASSERT_TRUE(QDir(folder.path()).mkdir(QStringLiteral("subfolder")));

    QStringList names;
    for (const QFileInfo& info : WorkspaceSystem::templateFiles(folder.path()))
        names << info.fileName();
    EXPECT_EQ(names, (QStringList{QStringLiteral("a.md"), QStringLiteral("B.txt")}));
}

TEST_F(WorkspaceSystemTest, NoTemplatesInAMissingFolder)
{
    QTemporaryDir folder;
    ASSERT_TRUE(folder.isValid());
    EXPECT_TRUE(WorkspaceSystem::templateFiles(folder.filePath(QStringLiteral("missing"))).isEmpty());
}

TEST_F(WorkspaceSystemTest, ItemsOpenWithDoubleClickUntilChosen)
{
    EXPECT_EQ(WorkspaceSystem::itemActivation(), WorkspaceSystem::ItemActivation::DoubleClick);
}

TEST_F(WorkspaceSystemTest, ItemActivationIsSavedByName)
{
    using WorkspaceSystem::ItemActivation;
    WorkspaceSystem::setItemActivation(ItemActivation::SingleClick);
    EXPECT_EQ(WorkspaceSystem::itemActivation(), ItemActivation::SingleClick);
    EXPECT_EQ(QSettings().value(QStringLiteral("general/openItemsWith")).toString(),
              QStringLiteral("single"));

    WorkspaceSystem::setItemActivation(ItemActivation::DoubleClick);
    EXPECT_EQ(WorkspaceSystem::itemActivation(), ItemActivation::DoubleClick);
    EXPECT_EQ(QSettings().value(QStringLiteral("general/openItemsWith")).toString(),
              QStringLiteral("double"));
}

TEST_F(WorkspaceSystemTest, UnknownItemActivationIsDoubleClick)
{
    QSettings().setValue(QStringLiteral("general/openItemsWith"), QStringLiteral("triple"));
    EXPECT_EQ(WorkspaceSystem::itemActivation(), WorkspaceSystem::ItemActivation::DoubleClick);
}

TEST_F(WorkspaceSystemTest, NewTabIsCurrentFolderUntilChosen)
{
    EXPECT_EQ(WorkspaceSystem::newTabLocation(), WorkspaceSystem::NewTabLocation::CurrentFolder);
}

TEST_F(WorkspaceSystemTest, NewTabChoiceIsSavedByName)
{
    using WorkspaceSystem::NewTabLocation;
    for (NewTabLocation location : {NewTabLocation::CurrentFolder, NewTabLocation::Home,
                                    NewTabLocation::StartupLocation}) {
        WorkspaceSystem::setNewTabLocation(location);
        EXPECT_EQ(WorkspaceSystem::newTabLocation(), location);
    }
    EXPECT_EQ(QSettings().value(QStringLiteral("general/newTabLocation")).toString(),
              QStringLiteral("startup"));
}

TEST_F(WorkspaceSystemTest, UnknownNewTabChoiceIsCurrentFolder)
{
    QSettings().setValue(QStringLiteral("general/newTabLocation"), QStringLiteral("nowhere"));
    EXPECT_EQ(WorkspaceSystem::newTabLocation(), WorkspaceSystem::NewTabLocation::CurrentFolder);
}

TEST_F(WorkspaceSystemTest, NewTabOpensTheChosenFolder)
{
    using WorkspaceSystem::NewTabLocation;
    QTemporaryDir current;
    QTemporaryDir last;
    ASSERT_TRUE(current.isValid());
    ASSERT_TRUE(last.isValid());

    EXPECT_EQ(WorkspaceSystem::newTabFolder(current.path()), current.path());

    WorkspaceSystem::setNewTabLocation(NewTabLocation::Home);
    EXPECT_EQ(WorkspaceSystem::newTabFolder(current.path()), QDir::homePath());

    WorkspaceSystem::setNewTabLocation(NewTabLocation::StartupLocation);
    WorkspaceSystem::setStartupLocation(WorkspaceSystem::StartupLocation::LastVisited);
    WorkspaceSystem::setLastFolder(last.path());
    EXPECT_EQ(WorkspaceSystem::newTabFolder(current.path()), last.path());
}

TEST_F(WorkspaceSystemTest, NewTabFallsBackToHomeWhenTheFolderIsGone)
{
    QTemporaryDir folder;
    ASSERT_TRUE(folder.isValid());
    EXPECT_EQ(WorkspaceSystem::newTabFolder(folder.filePath(QStringLiteral("deleted"))),
              QDir::homePath());
    EXPECT_EQ(WorkspaceSystem::newTabFolder(QString()), QDir::homePath());
}

TEST_F(WorkspaceSystemTest, ResetGeneralRestoresDefaultsAndKeepsHistory)
{
    using namespace WorkspaceSystem;
    setStartupLocation(StartupLocation::Documents);
    setRestoreTabs(true);
    setItemActivation(ItemActivation::SingleClick);
    setNewTabLocation(NewTabLocation::Home);
    setLastFolder(QStringLiteral("/tmp"));
    setSavedTabs({QStringLiteral("/tmp")}, 0);

    resetGeneral();

    EXPECT_EQ(startupLocation(), StartupLocation::Home);
    EXPECT_FALSE(restoreTabs());
    EXPECT_EQ(itemActivation(), ItemActivation::DoubleClick);
    EXPECT_EQ(newTabLocation(), NewTabLocation::CurrentFolder);
    // History, not preferences: still there.
    EXPECT_EQ(QSettings().value(QStringLiteral("general/lastFolder")).toString(), QStringLiteral("/tmp"));
    EXPECT_EQ(savedTabs().folders, QStringList({QStringLiteral("/tmp")}));
}

TEST_F(WorkspaceSystemTest, StatusBarShownUntilTurnedOff)
{
    EXPECT_TRUE(WorkspaceSystem::showStatusBar());
    WorkspaceSystem::setShowStatusBar(false);
    EXPECT_FALSE(WorkspaceSystem::showStatusBar());
    WorkspaceSystem::setShowStatusBar(true);
    EXPECT_TRUE(WorkspaceSystem::showStatusBar());
}

TEST_F(WorkspaceSystemTest, ResetStatusBarShowsItAgain)
{
    WorkspaceSystem::setShowStatusBar(false);
    WorkspaceSystem::resetStatusBar();
    EXPECT_TRUE(WorkspaceSystem::showStatusBar());
}

TEST_F(WorkspaceSystemTest, IconSizeIsMediumUntilChosen)
{
    EXPECT_EQ(WorkspaceSystem::iconSize(), WorkspaceSystem::IconSize::Medium);
}

TEST_F(WorkspaceSystemTest, IconSizeIsSavedByName)
{
    using WorkspaceSystem::IconSize;
    WorkspaceSystem::setIconSize(IconSize::Large);
    EXPECT_EQ(WorkspaceSystem::iconSize(), IconSize::Large);
    EXPECT_EQ(QSettings().value(QStringLiteral("appearance/iconSize")).toString(), QStringLiteral("large"));
    WorkspaceSystem::setIconSize(IconSize::Small);
    EXPECT_EQ(QSettings().value(QStringLiteral("appearance/iconSize")).toString(), QStringLiteral("small"));
}

TEST_F(WorkspaceSystemTest, UnknownIconSizeIsMedium)
{
    QSettings().setValue(QStringLiteral("appearance/iconSize"), QStringLiteral("enormous"));
    EXPECT_EQ(WorkspaceSystem::iconSize(), WorkspaceSystem::IconSize::Medium);
}

TEST_F(WorkspaceSystemTest, ResetIconSizeGoesBackToMedium)
{
    WorkspaceSystem::setIconSize(WorkspaceSystem::IconSize::Small);
    WorkspaceSystem::resetIconSize();
    EXPECT_EQ(WorkspaceSystem::iconSize(), WorkspaceSystem::IconSize::Medium);
    EXPECT_FALSE(QSettings().contains(QStringLiteral("appearance/iconSize")));
}

TEST_F(WorkspaceSystemTest, PreviewPaneHiddenUntilTurnedOn)
{
    EXPECT_FALSE(WorkspaceSystem::showPreviewPane());
    WorkspaceSystem::setShowPreviewPane(true);
    EXPECT_TRUE(WorkspaceSystem::showPreviewPane());
    EXPECT_TRUE(QSettings().value(QStringLiteral("appearance/showPreviewPane")).toBool());
    WorkspaceSystem::setShowPreviewPane(false);
    EXPECT_FALSE(WorkspaceSystem::showPreviewPane());
}

TEST_F(WorkspaceSystemTest, ResetPreviewPaneHidesIt)
{
    WorkspaceSystem::setShowPreviewPane(true);
    WorkspaceSystem::resetPreviewPane();
    EXPECT_FALSE(WorkspaceSystem::showPreviewPane());
    EXPECT_FALSE(QSettings().contains(QStringLiteral("appearance/showPreviewPane")));
}

TEST_F(WorkspaceSystemTest, ViewModeIsListUntilGridIsChosen)
{
    EXPECT_FALSE(WorkspaceSystem::gridView());
    WorkspaceSystem::setGridView(true);
    EXPECT_TRUE(WorkspaceSystem::gridView());
    EXPECT_EQ(QSettings().value(QStringLiteral("workspace/viewMode")).toString(), "grid");
    WorkspaceSystem::setGridView(false);
    EXPECT_FALSE(WorkspaceSystem::gridView());
    EXPECT_EQ(QSettings().value(QStringLiteral("workspace/viewMode")).toString(), "list");
}

TEST_F(WorkspaceSystemTest, UnknownViewModeIsList)
{
    QSettings().setValue(QStringLiteral("workspace/viewMode"), QStringLiteral("columns"));
    EXPECT_FALSE(WorkspaceSystem::gridView());
}

TEST_F(WorkspaceSystemTest, PreviewWidthIsRememberedAndClampedToTheWindow)
{
    EXPECT_EQ(WorkspaceSystem::previewWidth(1000), 0);  // nothing saved: default split
    WorkspaceSystem::setPreviewWidth(320);
    EXPECT_EQ(WorkspaceSystem::previewWidth(1000), 320);
    EXPECT_EQ(QSettings().value(QStringLiteral("workspace/previewWidth")).toInt(), 320);
    EXPECT_EQ(WorkspaceSystem::previewWidth(400), 200);  // the file list keeps half
}

TEST_F(WorkspaceSystemTest, ResettingAppearanceKeepsTheRememberedLayout)
{
    WorkspaceSystem::setGridView(true);
    WorkspaceSystem::setPreviewWidth(320);
    WorkspaceSystem::resetIconSize();
    WorkspaceSystem::resetPreviewPane();
    WorkspaceSystem::resetStatusBar();
    EXPECT_TRUE(WorkspaceSystem::gridView());
    EXPECT_EQ(WorkspaceSystem::previewWidth(1000), 320);
}

} // namespace
