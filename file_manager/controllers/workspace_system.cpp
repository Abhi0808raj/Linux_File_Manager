#include "controllers/workspace_system.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QUrl>

namespace {
const char* kShowHiddenKey = "view/showHiddenFiles";
} // namespace

namespace WorkspaceSystem {

QString homeFolder()
{
    return QDir::homePath();
}

bool showHiddenFiles()
{
    return QSettings().value(kShowHiddenKey, true).toBool();
}

void setShowHiddenFiles(bool show)
{
    QSettings().setValue(kShowHiddenKey, show);
}

std::optional<qint64> freeSpace(const QString& path)
{
    const QStorageInfo volume(path);
    if (!volume.isValid())
        return std::nullopt;
    return volume.bytesAvailable();
}

QString templatesFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::TemplatesLocation);
}

QFileInfoList templateFiles(const QString& folder)
{
    return QDir(folder).entryInfoList(QDir::Files | QDir::Readable, QDir::Name | QDir::IgnoreCase);
}

void openTemplatesFolder()
{
    const QString folder = templatesFolder();
    if (folder.isEmpty())
        return;
    QDir().mkpath(folder);
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

} // namespace WorkspaceSystem
