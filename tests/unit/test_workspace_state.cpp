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

TEST(WorkspaceState, SortForAColumnAndDirection)
{
    EXPECT_EQ(workspace::sortByFor(3, true), workspace::SortBy::ModifiedDesc);
    EXPECT_EQ(workspace::sortByFor(1, false), workspace::SortBy::SizeAsc);
    EXPECT_EQ(workspace::sortByFor(-1, true), workspace::SortBy::NameDesc);
    EXPECT_EQ(workspace::sortByFor(9, false), workspace::SortBy::NameAsc);
}

TEST(WorkspaceState, FolderViewRoundTripsAnyPath)
{
    const workspace::FolderView view{true, workspace::SortBy::KindDesc};
    for (const std::string folder : {"/home/a", "/odd|name|here", "C:\\Users\\x", "/with\nnewline",
                                     "/home/ünïcödé/文件", "/a b"}) {
        const std::vector<std::string> entries{workspace::folderViewEntry(folder, view)};
        ASSERT_TRUE(workspace::findFolderView(entries, folder).has_value()) << folder;
        EXPECT_EQ(*workspace::findFolderView(entries, folder), view);
    }
}

TEST(WorkspaceState, UnknownOrDamagedFolderHasNoView)
{
    const std::vector<std::string> entries{"grid|name-asc", "tiles|name-asc|/a", "grid|sideways|/a",
                                           "list|size-desc|/b"};
    EXPECT_FALSE(workspace::findFolderView(entries, "/a").has_value());
    EXPECT_FALSE(workspace::findFolderView(entries, "/c").has_value());
    EXPECT_EQ(workspace::findFolderView(entries, "/b")->sort, workspace::SortBy::SizeDesc);
}

TEST(WorkspaceState, RememberingMovesTheFolderToTheFrontWithoutDuplicates)
{
    std::vector<std::string> entries;
    entries = workspace::rememberFolderView(entries, "/a", {false, workspace::SortBy::NameAsc});
    entries = workspace::rememberFolderView(entries, "/b", {false, workspace::SortBy::NameAsc});
    entries = workspace::rememberFolderView(entries, "/a", {true, workspace::SortBy::SizeAsc});
    ASSERT_EQ(entries.size(), 2u);
    EXPECT_EQ(entries[0], "grid|size-asc|/a");
    EXPECT_TRUE(workspace::findFolderView(entries, "/a")->grid);
}

TEST(WorkspaceState, RememberingDropsTheOldestPastTheCap)
{
    std::vector<std::string> entries;
    for (int i = 0; i < 201; ++i)
        entries = workspace::rememberFolderView(entries, "/f" + std::to_string(i), {});
    EXPECT_EQ(entries.size(), 200u);
    EXPECT_FALSE(workspace::findFolderView(entries, "/f0").has_value());
    EXPECT_TRUE(workspace::findFolderView(entries, "/f200").has_value());
}

TEST(WorkspaceState, RememberingDropsDamagedEntries)
{
    const auto entries = workspace::rememberFolderView({"junk"}, "/a", {});
    EXPECT_EQ(entries.size(), 1u);
}
