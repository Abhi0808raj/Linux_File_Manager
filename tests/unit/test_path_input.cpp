#include <gtest/gtest.h>

#include "core/path_input.hpp"

using namespace path_input;
using Paths = std::vector<std::string>;

const std::string kHome = "/home/ann";

TEST(PathInputExpandHome, LeavesPlainPathsAlone)
{
    EXPECT_EQ(expandHome("", kHome), "");
    EXPECT_EQ(expandHome("/etc", kHome), "/etc");
    EXPECT_EQ(expandHome("docs/~", kHome), "docs/~");
}

TEST(PathInputExpandHome, TildeIsHome)
{
    EXPECT_EQ(expandHome("~", kHome), "/home/ann");
    EXPECT_EQ(expandHome("~/", kHome), "/home/ann/");
    EXPECT_EQ(expandHome("~/Music", kHome), "/home/ann/Music");
}

TEST(PathInputExpandHome, TildeUserIsNotLookedUp)
{
    // Pins today's behaviour: "~bob" is glued to home, not bob's home folder.
    EXPECT_EQ(expandHome("~bob", kHome), "/home/annbob");
}

TEST(PathInputCleanPath, EmptyAndRoot)
{
    EXPECT_EQ(cleanPath(""), "");
    EXPECT_EQ(cleanPath("/"), "/");
    EXPECT_EQ(cleanPath("//"), "/");
}

TEST(PathInputCleanPath, DropsTrailingAndDoubledSlashes)
{
    EXPECT_EQ(cleanPath("/home/ann/"), "/home/ann");
    EXPECT_EQ(cleanPath("/home//ann///"), "/home/ann");
}

TEST(PathInputCleanPath, ResolvesDotAndDotDot)
{
    EXPECT_EQ(cleanPath("/a/./b"), "/a/b");
    EXPECT_EQ(cleanPath("/a/../b"), "/b");
    EXPECT_EQ(cleanPath("/a/b/.."), "/a");
    EXPECT_EQ(cleanPath("/a/.."), "/");
    EXPECT_EQ(cleanPath("a/.."), ".");
    EXPECT_EQ(cleanPath("./a"), "a");
    EXPECT_EQ(cleanPath("../a"), "../a");
    EXPECT_EQ(cleanPath("a/../.."), "..");
}

TEST(PathInputCleanPath, DotDotAboveRootIsRoot)
{
    // The system opens "/" for "/..", so the breadcrumb shows no ".." crumb.
    EXPECT_EQ(cleanPath("/.."), "/");
    EXPECT_EQ(cleanPath("/../a"), "/a");
}

TEST(PathInputCleanPath, KeepsNamesThatOnlyLookLikeDots)
{
    EXPECT_EQ(cleanPath("/a/.hidden"), "/a/.hidden");
    EXPECT_EQ(cleanPath("/a/..."), "/a/...");
    EXPECT_EQ(cleanPath("~"), "~");
}

TEST(PathInputCrumbPaths, HomeItself)
{
    EXPECT_EQ(crumbPaths("/home/ann", kHome), Paths{"/home/ann"});
    EXPECT_EQ(crumbPaths("/home/ann/", kHome + "/"), Paths{"/home/ann"});
}

TEST(PathInputCrumbPaths, InsideHomeStartsAtHome)
{
    EXPECT_EQ(crumbPaths("/home/ann/Music/Live/", kHome),
              (Paths{"/home/ann", "/home/ann/Music", "/home/ann/Music/Live"}));
}

TEST(PathInputCrumbPaths, OutsideHomeStartsAtRoot)
{
    EXPECT_EQ(crumbPaths("/etc/ssh", kHome), (Paths{"/", "/etc", "/etc/ssh"}));
    EXPECT_EQ(crumbPaths("/home", kHome), (Paths{"/", "/home"}));
}

TEST(PathInputCrumbPaths, SiblingWithHomeAsPrefixIsOutsideHome)
{
    EXPECT_EQ(crumbPaths("/home/anna", kHome), (Paths{"/", "/home", "/home/anna"}));
}

TEST(PathInputCrumbPaths, Root)
{
    EXPECT_EQ(crumbPaths("/", kHome), Paths{"/"});
    EXPECT_EQ(crumbPaths("", kHome), Paths{"/"});
}

TEST(PathInputCrumbPaths, HomeAtRoot)
{
    EXPECT_EQ(crumbPaths("/", "/"), Paths{"/"});
    EXPECT_EQ(crumbPaths("/tmp", "/"), (Paths{"/", "/tmp"}));
}

TEST(PathInputCrumbPaths, CleansFirst)
{
    EXPECT_EQ(crumbPaths("/home/ann/Music/../Videos", kHome),
              (Paths{"/home/ann", "/home/ann/Videos"}));
}
