#include "controllers/workspace_system.hpp"

#include <iterator>

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

#include "controllers/home_folder.hpp"

namespace {
const char* kShowHiddenKey = "view/showHiddenFiles";
const char* kStartupKey = "general/startupLocation";
const char* kLastFolderKey = "general/lastFolder";
// Indexed by StartupLocation.
const char* const kStartupNames[] = {"home", "desktop", "documents", "last"};
const char* kActivationKey = "general/openItemsWith";
// Indexed by ItemActivation.
const char* const kActivationNames[] = {"double", "single"};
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

StartupLocation startupLocation()
{
    const QString saved = QSettings().value(kStartupKey).toString();
    for (int i = 0; i < int(std::size(kStartupNames)); ++i)
        if (saved == QLatin1String(kStartupNames[i]))
            return static_cast<StartupLocation>(i);
    return StartupLocation::Home;
}

void setStartupLocation(StartupLocation location)
{
    QSettings().setValue(kStartupKey, QLatin1String(kStartupNames[int(location)]));
}

void setLastFolder(const QString& folder)
{
    QSettings().setValue(kLastFolderKey, folder);
}

QString startupFolder()
{
    QString folder;
    switch (startupLocation()) {
    case StartupLocation::Home:
        break;
    case StartupLocation::Desktop:
        folder = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
        break;
    case StartupLocation::Documents:
        folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        break;
    case StartupLocation::LastVisited:
        folder = QSettings().value(kLastFolderKey).toString();
        break;
    }
    return !folder.isEmpty() && QFileInfo(folder).isDir() ? folder : homeFolder();
}

ItemActivation itemActivation()
{
    const QString saved = QSettings().value(kActivationKey).toString();
    for (int i = 0; i < int(std::size(kActivationNames)); ++i)
        if (saved == QLatin1String(kActivationNames[i]))
            return static_cast<ItemActivation>(i);
    return ItemActivation::DoubleClick;
}

void setItemActivation(ItemActivation activation)
{
    QSettings().setValue(kActivationKey, QLatin1String(kActivationNames[int(activation)]));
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
