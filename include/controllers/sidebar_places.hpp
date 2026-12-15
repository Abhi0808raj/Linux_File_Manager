#pragma once

#include <QList>
#include <QString>

// What the sidebar shows, looked up on the system. The sidebar adds the
// labels and icons. These calls touch the disk and run synchronously.
namespace sidebar_places {

struct Place {
    QString path;
    bool available = false;  // a folder exists at path
};

struct Volume {
    QString name;  // QStorageInfo::displayName()
    Place place;
};

Place home();
Place documents();
Place downloads();
Place pictures();
Place trash();     // the folder that holds trashed files
Place computer();  // the file system root

// Mounted, ready drives that volume_rules::isExternalVolume accepts, in the system's order.
QList<Volume> externalVolumes();

// path with symlinks resolved, or cleaned up when it does not exist.
QString canonicalPath(const QString& path);

struct Space {
    bool valid = false;  // false when no volume holds path
    qint64 available = 0;
    qint64 total = 0;
};

// Free and total bytes of the volume holding path.
Space spaceFor(const QString& path);

} // namespace sidebar_places
