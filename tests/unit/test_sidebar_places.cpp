#include <gtest/gtest.h>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "controllers/sidebar_places.hpp"

TEST(SidebarPlaces, CanonicalPathResolvesSymlinks)
{
    QTemporaryDir tmp;
    ASSERT_TRUE(tmp.isValid());
    const QString real = tmp.path() + QStringLiteral("/real");
    ASSERT_TRUE(QDir().mkdir(real));
    const QString link = tmp.path() + QStringLiteral("/link");
    ASSERT_TRUE(QFile::link(real, link));

    EXPECT_EQ(sidebar_places::canonicalPath(link), sidebar_places::canonicalPath(real));
}

// A place that is gone (unmounted drive) still compares by its cleaned-up path.
TEST(SidebarPlaces, CanonicalPathOfMissingPathIsCleaned)
{
    EXPECT_EQ(sidebar_places::canonicalPath(QStringLiteral("/no/such//dir/../place/")),
              QStringLiteral("/no/such/place"));
}

TEST(SidebarPlaces, HomeAndComputerAreAvailable)
{
    EXPECT_EQ(sidebar_places::home().path, QDir::homePath());
    EXPECT_TRUE(sidebar_places::home().available);
    EXPECT_EQ(sidebar_places::computer().path, QDir::rootPath());
    EXPECT_TRUE(sidebar_places::computer().available);
}

TEST(SidebarPlaces, SpaceForRootIsValid)
{
    const sidebar_places::Space space = sidebar_places::spaceFor(QDir::rootPath());
    EXPECT_TRUE(space.valid);
    EXPECT_GT(space.total, 0);
    EXPECT_GE(space.available, 0);
}

TEST(SidebarPlaces, SpaceUnknownForEmptyPath)
{
    EXPECT_FALSE(sidebar_places::spaceFor(QString()).valid);
}
