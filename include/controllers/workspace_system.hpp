#pragma once

#include <QFileInfo>
#include <QString>
#include <QStringList>

#include "core/icon_size.hpp"
#include "core/workspace_state.hpp"

// What the main window needs from settings and the system, so the gui only
// draws. Synchronous: callers run on the GUI thread.
namespace WorkspaceSystem {

// Saved "show hidden files" choice; true when the user never changed it.
bool showHiddenFiles();
void setShowHiddenFiles(bool show);

// Settings > Files & folders > "Sort by" (files/sortBy). Name ascending until
// chosen. Clicking a column header sorts for now and does not change it.
using SortBy = workspace::SortBy;
SortBy sortBy();
void setSortBy(SortBy sort);

// Settings > Files & folders > "Folders first" (files/foldersFirst); on until
// turned off, as the list already put folders first by Name on Linux.
bool foldersFirst();
void setFoldersFirst(bool on);

// Settings > Files & folders > "Remember folder view" (files/rememberFolderView);
// off until turned on. Turning it off keeps the folders already saved.
bool rememberFolderView();
void setRememberFolderView(bool on);

// The view a folder opens with: its own when remembering and one is saved,
// else "Default view" and "Sort by".
workspace::FolderView folderView(const QString& folder);
// Saves folder's own view, newest first, at most 200 folders (folderViews/recent).
void setFolderView(const QString& folder, const workspace::FolderView& view);

// Settings > Files & folders > "Visible columns" (files/visibleColumns), by
// logical column (workspace::Columns). Every column until changed; Name
// cannot be hidden.
workspace::Columns visibleColumns();
void setColumnVisible(int column, bool visible);

// "Reset this category…" for Files & folders: its preferences go back to
// their defaults. Folders saved by "Remember folder view" are kept: they are
// history, not preferences.
void resetFilesAndFolders();

// Settings > General > "Startup location", in the order the panel lists it.
enum class StartupLocation { Home, Desktop, Documents, LastVisited };

// Saved by name (general/startupLocation), so reordering the list keeps the
// user's choice. Home when nothing, or an unknown name, is saved.
StartupLocation startupLocation();
void setStartupLocation(StartupLocation location);

// Remembered on every folder change, for "Last visited folder".
void setLastFolder(const QString& folder);

// The folder a new window opens at: the chosen one, or Home if it is missing
// (deleted, or on a drive that is no longer mounted).
QString startupFolder();

// Settings > General > "Restore previous tabs"; off until turned on.
bool restoreTabs();
void setRestoreTabs(bool restore);

// Folder tabs, and which one is selected.
struct Tabs {
    QStringList folders;
    int current = 0;
};

// The last closed window's folder tabs, saved whether or not restoring is on.
void setSavedTabs(const QStringList& folders, int current);
Tabs savedTabs();

// The tabs a new window opens: the saved ones that still exist when restoring
// is on, else one tab at startupFolder().
Tabs startupTabs();

// Settings > General > "Open files and folders", in the order the panel lists it.
enum class ItemActivation { DoubleClick, SingleClick };

// Saved by name (general/openItemsWith). DoubleClick when nothing, or an
// unknown name, is saved.
ItemActivation itemActivation();
void setItemActivation(ItemActivation activation);

// Settings > General > "New tab location", in the order the panel lists it.
enum class NewTabLocation { CurrentFolder, Home, StartupLocation };

// Saved by name (general/newTabLocation). CurrentFolder when nothing, or an
// unknown name, is saved.
NewTabLocation newTabLocation();
void setNewTabLocation(NewTabLocation location);

// The folder a new tab opens at, or Home if the chosen one is missing.
QString newTabFolder(const QString& currentFolder);

// "Reset this category…" for General: its four preferences go back to their
// defaults. The last folder and the saved tabs are kept: they are history,
// not preferences.
void resetGeneral();

// Settings > Appearance > "Show status bar"; on until turned off, as it was
// always shown before the setting existed.
bool showStatusBar();
void setShowStatusBar(bool show);
void resetStatusBar();

// Settings > Appearance > "Icon size" for the grid view. The enum and its
// pixel sizes live in core (display::IconSize).
using IconSize = display::IconSize;

// Saved by name (appearance/iconSize). Medium when nothing, or an unknown
// name, is saved.
IconSize iconSize();
void setIconSize(IconSize size);
void resetIconSize();

// Settings > Appearance > "Show preview pane"; off until turned on.
bool showPreviewPane();
void setShowPreviewPane(bool show);
// Back to the default (hidden).
void resetPreviewPane();

// Settings > Files & folders > "Default view", also set by the List / Grid
// toggle. By name (workspace/viewMode); List when nothing, or an unknown
// name, is saved.
bool gridView();
void setGridView(bool grid);

// Remembered window layout, not a preference: no Settings switch, and
// "Reset this category" keeps it.
// The preview pane's last width (workspace/previewWidth), clamped for a
// splitter `available` px wide (workspace::clampPreviewWidth). 0: keep the
// default split.
int previewWidth(int available);
void setPreviewWidth(int width);

// The user's templates folder for "New from template"; empty if the system
// has none.
QString templatesFolder();

// Readable, non-hidden files in folder, by name ignoring case.
QFileInfoList templateFiles(const QString& folder);

// Creates the templates folder if missing and opens it in the default app.
void openTemplatesFolder();

} // namespace WorkspaceSystem
