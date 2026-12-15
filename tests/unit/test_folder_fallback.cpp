// tests/unit/test_folder_fallback.cpp
//
// parentFolder and folderToShow (core, Qt-free): which folder the view goes
// up to, or falls back to when the shown one is gone. No disk: existence is a set.

#include <gtest/gtest.h>

#include <set>

#include "core/folder_fallback.hpp"

namespace {

// An existence check that knows only the given folders.
auto existing(std::set<fs::path> folders)
{
    return [folders](const fs::path& p) { return folders.count(p) > 0; };
}

}  // namespace

TEST(ParentFolder, GoesOneLevelUp) {
    EXPECT_EQ(parentFolder("/a/b"), fs::path("/a"));
    EXPECT_EQ(parentFolder("/a"), fs::path("/"));
}

TEST(ParentFolder, IgnoresTrailingSlash) {
    EXPECT_EQ(parentFolder("/a/b/"), fs::path("/a"));
    EXPECT_EQ(parentFolder("/a/"), fs::path("/"));
}

TEST(ParentFolder, NormalisesDotsFirst) {
    EXPECT_EQ(parentFolder("/a/./b"), fs::path("/a"));
    EXPECT_EQ(parentFolder("/a/b/../c"), fs::path("/a"));
}

TEST(ParentFolder, RootAndEmptyHaveNone) {
    EXPECT_TRUE(parentFolder("/").empty());
    EXPECT_TRUE(parentFolder("/a/..").empty());
    EXPECT_TRUE(parentFolder("").empty());
}

TEST(FolderToShow, ExistingFolderStays) {
    EXPECT_EQ(folderToShow("/a/b", existing({"/", "/a", "/a/b"})), fs::path("/a/b"));
}

TEST(FolderToShow, MissingFolderFallsBackToParent) {
    EXPECT_EQ(folderToShow("/a/b", existing({"/", "/a"})), fs::path("/a"));
    EXPECT_EQ(folderToShow("/a/b/", existing({"/", "/a"})), fs::path("/a"));
}

TEST(FolderToShow, MissingTopFolderFallsBackToRoot) {
    EXPECT_EQ(folderToShow("/a", existing({"/"})), fs::path("/"));
}

// Same as the QDir::cdUp loop it replaced: only the parent is tried.
TEST(FolderToShow, ParentMissingStaysPutEvenIfGrandparentExists) {
    EXPECT_TRUE(folderToShow("/a/b/c", existing({"/", "/a"})).empty());
    EXPECT_TRUE(folderToShow("/a/b/c", existing({"/"})).empty());
}

TEST(FolderToShow, RootItself) {
    EXPECT_EQ(folderToShow("/", existing({"/"})), fs::path("/"));
    EXPECT_TRUE(folderToShow("/", existing({})).empty());
}

TEST(FolderToShow, EmptyPathAsksNothing) {
    bool asked = false;
    EXPECT_TRUE(folderToShow("", [&](const fs::path&) { asked = true; return true; }).empty());
    EXPECT_FALSE(asked);
}
