#pragma once

#include <string_view>

// Settings > Appearance > "Icon size" for the grid view. Plain C++17: no Qt.
namespace display {

// In the order the panel lists them.
enum class IconSize { Small, Medium, Large };

// Edge of the file thumbnail in the grid, in px: 48, 64 or 96.
int iconPixels(IconSize size);

// The saved name: "small", "medium" or "large". Saving by name keeps the
// user's choice if the list is reordered.
const char* iconSizeName(IconSize size);

// Medium when the name is empty or unknown.
IconSize parseIconSize(std::string_view name);

} // namespace display
