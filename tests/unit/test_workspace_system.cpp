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

} // namespace
