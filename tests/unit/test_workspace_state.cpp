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
