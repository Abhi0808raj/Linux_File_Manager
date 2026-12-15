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

TEST_F(WorkspaceSystemTest, FreeSpaceOfAnExistingFolder)
{
    const std::optional<qint64> free = WorkspaceSystem::freeSpace(QDir::tempPath());
    ASSERT_TRUE(free.has_value());
    EXPECT_GE(*free, 0);
}

TEST_F(WorkspaceSystemTest, FreeSpaceUnknownForEmptyPath)
{
    EXPECT_FALSE(WorkspaceSystem::freeSpace(QString()).has_value());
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
