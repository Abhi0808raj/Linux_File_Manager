#pragma once

// What the main window needs from settings and the system, so the gui only
// draws. Synchronous: callers run on the GUI thread.
namespace WorkspaceSystem {

// Saved "show hidden files" choice; true when the user never changed it.
bool showHiddenFiles();
void setShowHiddenFiles(bool show);

} // namespace WorkspaceSystem
