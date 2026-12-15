// tests/unit/test_folder_item_counter.cpp
//
// FolderItemCounter under QCoreApplication: no window, no `ui` label.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <unistd.h>

#include "controllers/folder_item_counter.hpp"

namespace {

class FolderItemCounterTest : public ::testing::Test {
protected:
    static void SetUpTestSuite()
    {
        if (!QCoreApplication::instance()) {
            static int argc = 0;
            static char* argv[] = {nullptr};
            new QCoreApplication(argc, argv);
        }
    }

    void SetUp() override
    {
        QDir root(dir_.path());
        root.mkpath(QStringLiteral("docs/inner"));
        for (const char* name : {"docs/a.txt", "docs/b.txt", "docs/.hidden"}) {
            QFile file(root.filePath(QString::fromLatin1(name)));
            ASSERT_TRUE(file.open(QIODevice::WriteOnly));
        }
        root.mkdir(QStringLiteral("empty"));
        counter_.setFolder(dir_.path());
    }

    QString path(const char* name) const { return dir_.filePath(QString::fromLatin1(name)); }

    // Asks for path's count and waits until it is known.
    int waitForCount(const QString& p)
    {
        QSignalSpy spy(&counter_, &FolderItemCounter::counted);
        EXPECT_EQ(counter_.count(p), -1);
        EXPECT_TRUE(spy.wait(5000));
        EXPECT_EQ(spy.count(), 1);
        return counter_.count(p);
    }

    QTemporaryDir dir_;
    FolderItemCounter counter_;
};

} // namespace

TEST_F(FolderItemCounterTest, CountsEntriesWithHiddenOnes)
{
    EXPECT_EQ(waitForCount(path("docs")), 4);  // a.txt, b.txt, .hidden, inner
    EXPECT_EQ(waitForCount(path("empty")), 0);
}

TEST_F(FolderItemCounterTest, HidingHiddenFilesRecounts)
{
    EXPECT_EQ(waitForCount(path("docs")), 4);
    counter_.setFilters(QDir::AllEntries | QDir::NoDotAndDotDot);
    EXPECT_EQ(waitForCount(path("docs")), 3);
}

TEST_F(FolderItemCounterTest, SameFolderIsCountedOnce)
{
    QSignalSpy spy(&counter_, &FolderItemCounter::counted);
    counter_.count(path("docs"));
    counter_.count(path("docs"));
    ASSERT_TRUE(spy.wait(5000));
    EXPECT_FALSE(spy.wait(300));
    EXPECT_EQ(spy.count(), 1);
}

TEST_F(FolderItemCounterTest, LeftFolderResultIsDropped)
{
    QSignalSpy spy(&counter_, &FolderItemCounter::counted);
    counter_.count(path("docs"));
    counter_.setFolder(QDir::homePath());
    EXPECT_FALSE(spy.wait(500));
}

TEST_F(FolderItemCounterTest, ChangedFolderIsCountedAgain)
{
    EXPECT_EQ(waitForCount(path("empty")), 0);
    QFile file(path("empty/new.txt"));
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    counter_.invalidate(path("empty"));
    EXPECT_EQ(waitForCount(path("empty")), 1);
}

TEST_F(FolderItemCounterTest, UnreadableFolderStaysUnknown)
{
    if (geteuid() == 0)
        GTEST_SKIP() << "root reads every folder";
    ASSERT_TRUE(QDir(dir_.path()).mkdir(QStringLiteral("locked")));
    QFile::setPermissions(path("locked"), QFileDevice::Permissions());
    EXPECT_EQ(waitForCount(path("locked")), -1);
    QFile::setPermissions(path("locked"), QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                              | QFileDevice::ExeOwner);  // so the temp dir can be removed
}
