#pragma once

#include <QFileInfo>
#include <QString>

// What the main window needs from settings and the system, so the gui only
// draws. Synchronous: callers run on the GUI thread.
namespace WorkspaceSystem {

// Saved "show hidden files" choice; true when the user never changed it.
bool showHiddenFiles();
void setShowHiddenFiles(bool show);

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

// Settings > General > "New tab location", in the order the panel lists it.
enum class NewTabLocation { CurrentFolder, Home, StartupLocation };

// Saved by name (general/newTabLocation). CurrentFolder when nothing, or an
// unknown name, is saved.
NewTabLocation newTabLocation();
void setNewTabLocation(NewTabLocation location);

// The folder a new tab opens at, or Home if the chosen one is missing.
QString newTabFolder(const QString& currentFolder);

// The user's templates folder for "New from template"; empty if the system
// has none.
QString templatesFolder();

// Readable, non-hidden files in folder, by name ignoring case.
QFileInfoList templateFiles(const QString& folder);

// Creates the templates folder if missing and opens it in the default app.
void openTemplatesFolder();

} // namespace WorkspaceSystem
