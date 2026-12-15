#pragma once

#include <QString>
#include <QStringList>

// The breadcrumb and its location field, with the user's real home folder.
// The path rules themselves are pure, in core/path_input.

// The folder a path typed in the location field names ("~" is home), cleaned;
// empty when it is not a folder. Reads the disk on the calling thread.
QString typedFolder(const QString& typed);

// Breadcrumb targets for a folder: home or "/" first, then each folder below.
QStringList breadcrumbPaths(const QString& path);
