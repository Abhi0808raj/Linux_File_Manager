#include "controllers/workspace_system.hpp"

#include <QSettings>
#include <QStorageInfo>

namespace {
const char* kShowHiddenKey = "view/showHiddenFiles";
} // namespace

namespace WorkspaceSystem {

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

} // namespace WorkspaceSystem
