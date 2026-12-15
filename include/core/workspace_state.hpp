#pragma once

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

} // namespace workspace
