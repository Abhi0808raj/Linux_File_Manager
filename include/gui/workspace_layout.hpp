#pragma once

// Fixed widths from the Figma frame "FM / Workspace · Light · comfortable"
// (node 24:1087, design v3). Spacing, radii, heights and colors are NOT here:
// they come from Theme (design tokens). These are layout sizes the tokens do
// not cover.
namespace WorkspaceLayout {

constexpr int kSidebarWidth      = 208;  // "Places" panel
// Back / Forward / Up + New in the toolbar. Sidebar (208) + window gap (24)
// - toolbar gap (8), so the folder tabs line up with the content column.
constexpr int kNavClusterWidth   = 224;
constexpr int kSearchFieldWidth  = 280;  // FM / Field at the right of the toolbar
constexpr int kTabWidth          = 160;  // FM / Tab in the toolbar
constexpr int kStatePanelWidth   = 400;  // FM / State panel (the "Soon" screen)
constexpr int kProgressWidth     = 96;   // FM / Operation status progress track
constexpr int kProgressCardWidth = 400;  // FM / Progress
constexpr int kProgressTrackHeight = 6;  // FM / Progress track
constexpr int kToastWidth        = 420;  // FM / Toast
constexpr int kDialogWidth       = 560;  // FM / Dialog
constexpr int kNavIconSize       = 24;   // icons in sidebar items and file rows
constexpr int kTabIconSize       = 20;   // folder icon in a tab, search icon
constexpr int kSmallIconSize     = 16;   // tab close, breadcrumb and menu chevrons

// File list text column widths (FM / File row). The name column takes the
// remaining width; these are the fixed columns to its right.
constexpr int kNameTextWidth     = 270;  // minimum
constexpr int kKindTextWidth     = 104;
constexpr int kModifiedTextWidth = 166;
constexpr int kSizeTextWidth     = 90;

// Settings pages (Figma "FM / Settings · General", node 23:644, and the
// other categories on page 03).
constexpr int kSettingsNavWidth     = 240;  // "Settings categories" panel
constexpr int kSettingsContentWidth = 920;  // "Settings content" column
constexpr int kSelectWidth          = 240;  // FM / Select in a setting row
constexpr int kSwitchWidth          = 52;   // FM / Switch track
constexpr int kSwitchHeight         = 24;
constexpr int kRadioOptionWidth     = 220;  // FM / Radio option tile
constexpr int kRadioSize            = 20;   // ring diameter
constexpr int kCheckboxTarget       = 24;   // FM / Checkbox target
constexpr int kCheckboxBox          = 18;   // box inside the target
constexpr int kBadgeWidth           = 90;   // plugin status badge (minimum)
constexpr int kShortcutNameWidth    = 180;  // "Keyboard shortcuts" name column
constexpr int kResetDialogWidth     = 640;  // FM / Settings · Reset confirmation

} // namespace WorkspaceLayout
