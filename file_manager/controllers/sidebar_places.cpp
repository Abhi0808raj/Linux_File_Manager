#include "controllers/sidebar_places.hpp"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStorageInfo>

#include "controllers/home_folder.hpp"
#include "controllers/path_conversion.hpp"
#include "core/volume_rules.hpp"

namespace sidebar_places {

namespace {

Place place(const QString& path)
{
    return {path, !path.isEmpty() && QFileInfo(path).isDir()};
}

Place location(QStandardPaths::StandardLocation l)
{
    return place(QStandardPaths::writableLocation(l));
}

} // namespace

Place home()      { return place(homeFolder()); }
Place documents() { return location(QStandardPaths::DocumentsLocation); }
Place downloads() { return location(QStandardPaths::DownloadLocation); }
Place pictures()  { return location(QStandardPaths::PicturesLocation); }
Place computer()  { return place(QDir::rootPath()); }

Place trash()
{
#if defined(Q_OS_MACOS)
    return place(homeFolder() + QStringLiteral("/.Trash"));
#else
    return place(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                 + QStringLiteral("/Trash/files"));
#endif
}

QList<Volume> externalVolumes()
{
    QList<Volume> volumes;
    for (const QStorageInfo& volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isValid() || !volume.isReady()
            || !volume_rules::isExternalVolume(toPath(volume.rootPath())))
            continue;
        volumes.append({volume.displayName(), place(volume.rootPath())});
    }
    return volumes;
}

QString canonicalPath(const QString& path)
{
    const QString c = QFileInfo(path).canonicalFilePath();
    return c.isEmpty() ? QDir::cleanPath(path) : c;
}

Space spaceFor(const QString& path)
{
    const QStorageInfo volume(path);
    if (!volume.isValid()) return {};
    return {true, volume.bytesAvailable(), volume.bytesTotal()};
}

} // namespace sidebar_places
