// tests/unit/test_navigation_history.cpp
//
// NavigationHistory (core, Qt-free): push, back, forward, forward-entry
// truncation and the canGo* flags.

#include <gtest/gtest.h>

#include <vector>

#include "core/navigation_history.hpp"

namespace fs = std::filesystem;

TEST(NavigationHistory, StartsEmpty) {
    NavigationHistory h;
    EXPECT_TRUE(h.current().empty());
    EXPECT_EQ(h.index(), -1);
    EXPECT_TRUE(h.entries().empty());
    EXPECT_FALSE(h.canGoBack());
    EXPECT_FALSE(h.canGoForward());
    EXPECT_FALSE(h.canGoUp());
    EXPECT_FALSE(h.back());
    EXPECT_FALSE(h.forward());
}

TEST(NavigationHistory, PushMakesCurrent) {
    NavigationHistory h;
    h.push("/a");
    EXPECT_EQ(h.current(), fs::path("/a"));
    EXPECT_FALSE(h.canGoBack());
    h.push("/b");
    EXPECT_EQ(h.current(), fs::path("/b"));
    EXPECT_EQ(h.index(), 1);
    EXPECT_TRUE(h.canGoBack());
    EXPECT_FALSE(h.canGoForward());
}

TEST(NavigationHistory, BackAndForward) {
    NavigationHistory h;
    h.push("/a");
    h.push("/b");
    h.push("/c");

    EXPECT_TRUE(h.back());
    EXPECT_EQ(h.current(), fs::path("/b"));
    EXPECT_TRUE(h.canGoForward());
    EXPECT_TRUE(h.back());
    EXPECT_EQ(h.current(), fs::path("/a"));
    EXPECT_FALSE(h.back());  // at the start: no move
    EXPECT_EQ(h.current(), fs::path("/a"));

    EXPECT_TRUE(h.forward());
    EXPECT_TRUE(h.forward());
    EXPECT_EQ(h.current(), fs::path("/c"));
    EXPECT_FALSE(h.forward());  // at the end: no move
    EXPECT_EQ(h.index(), 2);
}

TEST(NavigationHistory, PushTruncatesForwardEntries) {
    NavigationHistory h;
    h.push("/a");
    h.push("/b");
    h.push("/c");
    h.back();
    h.back();
    h.push("/d");

    const std::vector<fs::path> expected{"/a", "/d"};
    EXPECT_EQ(h.entries(), expected);
    EXPECT_EQ(h.index(), 1);
    EXPECT_FALSE(h.canGoForward());
}

TEST(NavigationHistory, CanGoUpIsFalseAtRoot) {
    NavigationHistory h;
    h.push("/");
    EXPECT_FALSE(h.canGoUp());
    h.push("/usr");
    EXPECT_TRUE(h.canGoUp());
    h.back();
    EXPECT_FALSE(h.canGoUp());
}

TEST(NavigationHistory, CanGoUpIsFalseForEmptyPath) {
    NavigationHistory h;
    h.push("");
    EXPECT_TRUE(h.current().empty());
    EXPECT_FALSE(h.canGoUp());
}
