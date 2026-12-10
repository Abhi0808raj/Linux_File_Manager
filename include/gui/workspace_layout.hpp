#pragma once

// Fixed widths from the Figma frame "FM / Workspace · Light · comfortable"
// (node 24:1087). Spacing, radii, heights and colors are NOT here: they come
// from Theme (design tokens). These are layout sizes the tokens do not cover.
namespace WorkspaceLayout {

constexpr int kSidebarWidth      = 208;  // "Places" panel
constexpr int kAppTitleWidth     = 180;  // "File Manager" label in the top bar
constexpr int kSearchFieldWidth  = 340;  // FM / Field in the top bar
constexpr int kBreadcrumbWidth   = 480;  // FM / Breadcrumb (maximum)
constexpr int kTabWidth          = 180;  // FM / Tab
constexpr int kNavIconSize       = 24;   // icons in sidebar items and file rows
constexpr int kTabIconSize       = 20;   // folder icon in a tab, search icon
constexpr int kSmallIconSize     = 16;   // tab close, breadcrumb chevron

// File list text column widths (FM / File row).
constexpr int kNameTextWidth     = 270;
constexpr int kKindTextWidth     = 104;
constexpr int kModifiedTextWidth = 166;
constexpr int kSizeTextWidth     = 90;

} // namespace WorkspaceLayout
