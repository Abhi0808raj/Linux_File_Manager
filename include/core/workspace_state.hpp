#pragma once

#include <array>
#include <string>
#include <string_view>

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

// Settings > Files & folders > "Visible columns", by the file list's logical
// column: 0 Name, 1 Size, 2 Kind, 3 Modified.
using Columns = std::array<bool, 4>;

// Saved as names joined by commas, e.g. "name,size,modified". Nothing saved
// shows every column; unknown names are ignored; Name is always shown.
Columns parseVisibleColumns(std::string_view saved);
std::string visibleColumnsText(const Columns& columns);

} // namespace workspace
