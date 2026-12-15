// tests/unit/test_tab_restore.cpp
//
// tabsToRestore (core, Qt-free): which saved tabs reopen and which is selected.
// No disk: existence is a set.

#include <gtest/gtest.h>

#include <set>

#include "core/tab_restore.hpp"

namespace {

auto existing(std::set<fs::path> folders)
{
    return [folders](const fs::path& p) { return folders.count(p) > 0; };
}

const std::vector<fs::path> kSaved = {"/a", "/b", "/c", "/d"};

}  // namespace

TEST(TabsToRestore, AllExist) {
    const RestoredTabs tabs = tabsToRestore(kSaved, 2, existing({"/a", "/b", "/c", "/d"}));
    EXPECT_EQ(tabs.folders, kSaved);
    EXPECT_EQ(tabs.current, 2);
}

TEST(TabsToRestore, MissingBeforeCurrentKeepsTheSameFolderSelected) {
    const RestoredTabs tabs = tabsToRestore(kSaved, 2, existing({"/b", "/c", "/d"}));
    EXPECT_EQ(tabs.folders, (std::vector<fs::path>{"/b", "/c", "/d"}));
    EXPECT_EQ(tabs.folders[tabs.current], fs::path("/c"));
}

TEST(TabsToRestore, MissingAfterCurrentKeepsTheIndex) {
    const RestoredTabs tabs = tabsToRestore(kSaved, 1, existing({"/a", "/b"}));
    EXPECT_EQ(tabs.folders, (std::vector<fs::path>{"/a", "/b"}));
    EXPECT_EQ(tabs.current, 1);
}

TEST(TabsToRestore, MissingCurrentSelectsTheNextTab) {
    const RestoredTabs tabs = tabsToRestore(kSaved, 1, existing({"/a", "/c", "/d"}));
    EXPECT_EQ(tabs.folders[tabs.current], fs::path("/c"));
}

TEST(TabsToRestore, MissingLastCurrentSelectsThePreviousTab) {
    const RestoredTabs tabs = tabsToRestore(kSaved, 3, existing({"/a", "/b"}));
    EXPECT_EQ(tabs.folders[tabs.current], fs::path("/b"));
}

TEST(TabsToRestore, AllMissingIsEmpty) {
    const RestoredTabs tabs = tabsToRestore(kSaved, 2, existing({}));
    EXPECT_TRUE(tabs.folders.empty());
    EXPECT_EQ(tabs.current, 0);
}

TEST(TabsToRestore, OutOfRangeIndexIsClamped) {
    EXPECT_EQ(tabsToRestore(kSaved, 9, existing({"/a", "/b", "/c", "/d"})).current, 3);
    EXPECT_EQ(tabsToRestore(kSaved, -1, existing({"/a", "/b", "/c", "/d"})).current, 0);
}

TEST(TabsToRestore, NothingSavedIsEmpty) {
    const RestoredTabs tabs = tabsToRestore({}, 0, existing({"/a"}));
    EXPECT_TRUE(tabs.folders.empty());
    EXPECT_EQ(tabs.current, 0);
}
