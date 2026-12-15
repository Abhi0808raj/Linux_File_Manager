#pragma once

#include <optional>

#include <QString>

// What the main window needs from settings and the system, so the gui only
// draws. Synchronous: callers run on the GUI thread.
namespace WorkspaceSystem {

// Saved "show hidden files" choice; true when the user never changed it.
bool showHiddenFiles();
void setShowHiddenFiles(bool show);

// Bytes free to this user on the volume holding path; nothing if unknown.
std::optional<qint64> freeSpace(const QString& path);

} // namespace WorkspaceSystem
