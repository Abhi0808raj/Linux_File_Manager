// tests/unit/test_workspace_state.cpp
//
// Remembered List/Grid choice and preview pane width. Qt-free.

#include <gtest/gtest.h>

#include "core/workspace_state.hpp"

TEST(WorkspaceState, ViewModeNamesRoundTrip)
{
    EXPECT_STREQ(workspace::viewModeName(true), "grid");
    EXPECT_STREQ(workspace::viewModeName(false), "list");
    EXPECT_TRUE(workspace::parseGridView(workspace::viewModeName(true)));
    EXPECT_FALSE(workspace::parseGridView(workspace::viewModeName(false)));
}

TEST(WorkspaceState, EmptyOrUnknownViewModeIsList)
{
    EXPECT_FALSE(workspace::parseGridView(""));
    EXPECT_FALSE(workspace::parseGridView("Grid"));
    EXPECT_FALSE(workspace::parseGridView("icons"));
}

TEST(WorkspaceState, SavedPreviewWidthThatFitsIsKept)
{
    EXPECT_EQ(workspace::clampPreviewWidth(320, 1000), 320);
    EXPECT_EQ(workspace::clampPreviewWidth(500, 1000), 500);
}

TEST(WorkspaceState, HugePreviewWidthLeavesTheFileListHalf)
{
    EXPECT_EQ(workspace::clampPreviewWidth(3000, 1000), 500);
    EXPECT_EQ(workspace::clampPreviewWidth(501, 1000), 500);
}

TEST(WorkspaceState, TinyPreviewWidthGrowsToThePaneMinimum)
{
    EXPECT_EQ(workspace::clampPreviewWidth(50, 1000), 200);
    // A narrow window: half the room wins over the minimum.
    EXPECT_EQ(workspace::clampPreviewWidth(50, 300), 150);
}

TEST(WorkspaceState, NothingSavedOrNoRoomKeepsTheDefaultSplit)
{
    EXPECT_EQ(workspace::clampPreviewWidth(0, 1000), 0);
    EXPECT_EQ(workspace::clampPreviewWidth(-5, 1000), 0);
    EXPECT_EQ(workspace::clampPreviewWidth(300, 0), 0);
}

TEST(WorkspaceState, NothingSavedShowsEveryColumn)
{
    const workspace::Columns all{true, true, true, true};
    EXPECT_EQ(workspace::parseVisibleColumns(""), all);
}

TEST(WorkspaceState, VisibleColumnsIgnoreUnknownNamesAndKeepName)
{
    const workspace::Columns nameAndSize{true, true, false, false};
    EXPECT_EQ(workspace::parseVisibleColumns("size,bogus"), nameAndSize);
    const workspace::Columns nameOnly{true, false, false, false};
    EXPECT_EQ(workspace::parseVisibleColumns("name"), nameOnly);
    EXPECT_EQ(workspace::parseVisibleColumns(","), nameOnly);
}

TEST(WorkspaceState, VisibleColumnsRoundTrip)
{
    for (int bits = 0; bits < 16; ++bits) {
        const workspace::Columns columns{true, bool(bits & 2), bool(bits & 4), bool(bits & 8)};
        EXPECT_EQ(workspace::parseVisibleColumns(workspace::visibleColumnsText(columns)), columns);
    }
    // Name is written even when hidden was asked for, so "only Name" is not "nothing saved".
    EXPECT_EQ(workspace::visibleColumnsText({false, false, false, false}), "name");
}

TEST(WorkspaceState, SortNamesRoundTrip)
{
    for (int i = 0; i < 8; ++i) {
        const auto sort = workspace::SortBy(i);
        EXPECT_EQ(workspace::parseSortBy(workspace::sortByName(sort)), sort);
    }
}

TEST(WorkspaceState, UnknownSortIsNameAscending)
{
    EXPECT_EQ(workspace::parseSortBy(""), workspace::SortBy::NameAsc);
    EXPECT_EQ(workspace::parseSortBy("size"), workspace::SortBy::NameAsc);
}

TEST(WorkspaceState, SortMapsToTheListsLogicalColumns)
{
    // QFileSystemModel's columns: 0 Name, 1 Size, 2 Kind, 3 Modified.
    EXPECT_EQ(workspace::sortColumn(workspace::SortBy::NameDesc), 0);
    EXPECT_EQ(workspace::sortColumn(workspace::SortBy::SizeAsc), 1);
    EXPECT_EQ(workspace::sortColumn(workspace::SortBy::KindDesc), 2);
    EXPECT_EQ(workspace::sortColumn(workspace::SortBy::ModifiedAsc), 3);
    EXPECT_FALSE(workspace::sortDescending(workspace::SortBy::ModifiedAsc));
    EXPECT_TRUE(workspace::sortDescending(workspace::SortBy::ModifiedDesc));
}
