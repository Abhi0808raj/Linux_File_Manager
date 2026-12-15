#include "controllers/workspace_system.hpp"

#include <iterator>

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

#include "controllers/home_folder.hpp"
#include "controllers/path_conversion.hpp"
#include "core/tab_restore.hpp"
#include "core/workspace_state.hpp"

namespace {
const char* kShowHiddenKey = "view/showHiddenFiles";
const char* kVisibleColumnsKey = "files/visibleColumns";
const char* kSortByKey = "files/sortBy";
const char* kFoldersFirstKey = "files/foldersFirst";
const char* kRememberFolderViewKey = "files/rememberFolderView";
const char* kFolderViewsKey = "folderViews/recent";
const char* kStartupKey = "general/startupLocation";
const char* kLastFolderKey = "general/lastFolder";
const char* kRestoreTabsKey = "general/restoreTabs";
const char* kTabsKey = "general/tabs";
const char* kCurrentTabKey = "general/currentTab";
// Indexed by StartupLocation.
const char* const kStartupNames[] = {"home", "desktop", "documents", "last"};
const char* kActivationKey = "general/openItemsWith";
// Indexed by ItemActivation.
const char* const kActivationNames[] = {"double", "single"};
const char* kNewTabKey = "general/newTabLocation";
// Indexed by NewTabLocation.
const char* const kNewTabNames[] = {"current", "home", "startup"};
const char* kStatusBarKey = "appearance/showStatusBar";
const char* kIconSizeKey = "appearance/iconSize";
const char* kPreviewPaneKey = "appearance/showPreviewPane";
const char* kViewModeKey = "workspace/viewMode";
const char* kPreviewWidthKey = "workspace/previewWidth";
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

SortBy sortBy()
{
    return workspace::parseSortBy(QSettings().value(kSortByKey).toString().toStdString());
}

void setSortBy(SortBy sort)
{
    QSettings().setValue(kSortByKey, QLatin1String(workspace::sortByName(sort)));
}

bool foldersFirst()
{
    return QSettings().value(kFoldersFirstKey, true).toBool();
}

void setFoldersFirst(bool on)
{
    QSettings().setValue(kFoldersFirstKey, on);
}

bool rememberFolderView()
{
    return QSettings().value(kRememberFolderViewKey, false).toBool();
}

void setRememberFolderView(bool on)
{
    QSettings().setValue(kRememberFolderViewKey, on);
}

namespace {
std::vector<std::string> savedFolderViews()
{
    std::vector<std::string> entries;
    for (const QString& entry : QSettings().value(kFolderViewsKey).toStringList())
        entries.push_back(entry.toStdString());
    return entries;
}
} // namespace

workspace::FolderView folderView(const QString& folder)
{
    if (rememberFolderView())
        if (const auto saved = workspace::findFolderView(savedFolderViews(), folder.toStdString()))
            return *saved;
    return {gridView(), sortBy()};
}

void setFolderView(const QString& folder, const workspace::FolderView& view)
{
    if (folder.isEmpty())
        return;
    QStringList entries;
    for (const std::string& entry :
         workspace::rememberFolderView(savedFolderViews(), folder.toStdString(), view))
        entries << QString::fromStdString(entry);
    QSettings().setValue(kFolderViewsKey, entries);
}

workspace::Columns visibleColumns()
{
    return workspace::parseVisibleColumns(
        QSettings().value(kVisibleColumnsKey).toString().toStdString());
}

void setColumnVisible(int column, bool visible)
{
    workspace::Columns columns = visibleColumns();
    if (column <= 0 || column >= int(columns.size()))
        return;  // Name always shows
    columns[column] = visible;
    QSettings().setValue(kVisibleColumnsKey,
                         QString::fromStdString(workspace::visibleColumnsText(columns)));
}

void resetFilesAndFolders()
{
    QSettings settings;
    for (const char* key : {kShowHiddenKey, kVisibleColumnsKey, kViewModeKey, kSortByKey, kFoldersFirstKey,
                            kRememberFolderViewKey})
        settings.remove(QLatin1String(key));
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

bool restoreTabs()
{
    return QSettings().value(kRestoreTabsKey, false).toBool();
}

void setRestoreTabs(bool restore)
{
    QSettings().setValue(kRestoreTabsKey, restore);
}

void setSavedTabs(const QStringList& folders, int current)
{
    QSettings settings;
    settings.setValue(kTabsKey, folders);
    settings.setValue(kCurrentTabKey, current);
}

Tabs savedTabs()
{
    QSettings settings;
    return {settings.value(kTabsKey).toStringList(), settings.value(kCurrentTabKey, 0).toInt()};
}

Tabs startupTabs()
{
    if (restoreTabs()) {
        const Tabs saved = savedTabs();
        std::vector<fs::path> folders;
        for (const QString& folder : saved.folders)
            folders.push_back(toPath(folder));
        const RestoredTabs kept = tabsToRestore(folders, saved.current, [](const fs::path& p) {
            return QFileInfo(toQString(p)).isDir();
        });
        if (!kept.folders.empty()) {
            Tabs tabs{{}, kept.current};
            for (const fs::path& folder : kept.folders)
                tabs.folders << toQString(folder);
            return tabs;
        }
    }
    return {{startupFolder()}, 0};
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

NewTabLocation newTabLocation()
{
    const QString saved = QSettings().value(kNewTabKey).toString();
    for (int i = 0; i < int(std::size(kNewTabNames)); ++i)
        if (saved == QLatin1String(kNewTabNames[i]))
            return static_cast<NewTabLocation>(i);
    return NewTabLocation::CurrentFolder;
}

void setNewTabLocation(NewTabLocation location)
{
    QSettings().setValue(kNewTabKey, QLatin1String(kNewTabNames[int(location)]));
}

QString newTabFolder(const QString& currentFolder)
{
    QString folder;
    switch (newTabLocation()) {
    case NewTabLocation::CurrentFolder:
        folder = currentFolder;
        break;
    case NewTabLocation::Home:
        break;
    case NewTabLocation::StartupLocation:
        folder = startupFolder();
        break;
    }
    return !folder.isEmpty() && QFileInfo(folder).isDir() ? folder : homeFolder();
}

void resetGeneral()
{
    QSettings settings;
    for (const char* key : {kStartupKey, kRestoreTabsKey, kActivationKey, kNewTabKey})
        settings.remove(QLatin1String(key));
}

bool showStatusBar()
{
    return QSettings().value(kStatusBarKey, true).toBool();
}

void setShowStatusBar(bool show)
{
    QSettings().setValue(kStatusBarKey, show);
}

void resetStatusBar()
{
    QSettings().remove(QLatin1String(kStatusBarKey));
}

IconSize iconSize()
{
    return display::parseIconSize(QSettings().value(kIconSizeKey).toString().toStdString());
}

void setIconSize(IconSize size)
{
    QSettings().setValue(kIconSizeKey, QLatin1String(display::iconSizeName(size)));
}

void resetIconSize()
{
    QSettings().remove(QLatin1String(kIconSizeKey));
}

bool showPreviewPane()
{
    return QSettings().value(kPreviewPaneKey, false).toBool();
}

void setShowPreviewPane(bool show)
{
    QSettings().setValue(kPreviewPaneKey, show);
}

void resetPreviewPane()
{
    QSettings().remove(QLatin1String(kPreviewPaneKey));
}

bool gridView()
{
    return workspace::parseGridView(QSettings().value(kViewModeKey).toString().toStdString());
}

void setGridView(bool grid)
{
    QSettings().setValue(kViewModeKey, QLatin1String(workspace::viewModeName(grid)));
}

int previewWidth(int available)
{
    return workspace::clampPreviewWidth(QSettings().value(kPreviewWidthKey, 0).toInt(), available);
}

void setPreviewWidth(int width)
{
    QSettings().setValue(kPreviewWidthKey, width);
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
