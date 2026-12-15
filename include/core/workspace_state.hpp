#pragma once

#include <array>
#include <string>
#include <optional>
#include <string_view>
#include <vector>

// Window layout remembered between sessions (not preferences). Plain C++17: no Qt.
namespace workspace {

// The saved view name: "grid" or "list".
const char* viewModeName(bool grid);

// True only for "grid"; anything else, or nothing saved, is the list.
bool parseGridView(std::string_view name);

// The preview pane's width to restore in a splitter `available` px wide:
// `saved` kept between 200 px (the pane's minimum) and half the room, so a
// width saved in a bigger window cannot squeeze out the file list. 0 when
// nothing is saved or there is no room yet: keep the default split.
int clampPreviewWidth(int saved, int available);

// Settings > Files & folders > "Sort by", in the panel's order: each logical
// column ascending, then descending.
enum class SortBy { NameAsc, NameDesc, SizeAsc, SizeDesc, KindAsc, KindDesc, ModifiedAsc, ModifiedDesc };

int sortColumn(SortBy sort);       // the file list's logical column
bool sortDescending(SortBy sort);
// Saved by name ("name-asc" … "modified-desc"), so reordering the list keeps
// the choice. NameAsc when nothing, or an unknown name, is saved.
const char* sortByName(SortBy sort);
SortBy parseSortBy(std::string_view name);
// The choice for a logical column and direction; a column outside 0..3 is Name.
SortBy sortByFor(int column, bool descending);

// Settings > Files & folders > "Remember folder view": one folder's own view.
struct FolderView {
    bool grid = false;
    SortBy sort = SortBy::NameAsc;
    bool operator==(const FolderView& other) const { return grid == other.grid && sort == other.sort; }
};

// One saved folder, "grid|name-asc|/the/path": the path goes last, so it may
// hold any character, "|" included.
std::string folderViewEntry(const std::string& folder, const FolderView& view);

// The folder's view among saved entries; none when it has no entry, or only
// a damaged one.
std::optional<FolderView> findFolderView(const std::vector<std::string>& entries,
                                         const std::string& folder);

// The entries with folder's view first and any older entry for it dropped,
// cut to the newest `cap`, so the list cannot grow forever.
std::vector<std::string> rememberFolderView(std::vector<std::string> entries,
                                            const std::string& folder, const FolderView& view,
                                            size_t cap = 200);

// Settings > Files & folders > "Visible columns", by the file list's logical
// column: 0 Name, 1 Size, 2 Kind, 3 Modified.
using Columns = std::array<bool, 4>;

// Saved as names joined by commas, e.g. "name,size,modified". Nothing saved
// shows every column; unknown names are ignored; Name is always shown.
Columns parseVisibleColumns(std::string_view saved);
std::string visibleColumnsText(const Columns& columns);

} // namespace workspace
