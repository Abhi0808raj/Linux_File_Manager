#pragma once

#include <optional>

#include <QFileInfo>
#include <QString>

// What the main window needs from settings and the system, so the gui only
// draws. Synchronous: callers run on the GUI thread.
namespace WorkspaceSystem {

// Where the first window and tab start.
QString homeFolder();

// Saved "show hidden files" choice; true when the user never changed it.
bool showHiddenFiles();
void setShowHiddenFiles(bool show);

// Bytes free to this user on the volume holding path; nothing if unknown.
std::optional<qint64> freeSpace(const QString& path);

// The user's templates folder for "New from template"; empty if the system
// has none.
QString templatesFolder();

// Readable, non-hidden files in folder, by name ignoring case.
QFileInfoList templateFiles(const QString& folder);

// Creates the templates folder if missing and opens it in the default app.
void openTemplatesFolder();

} // namespace WorkspaceSystem
