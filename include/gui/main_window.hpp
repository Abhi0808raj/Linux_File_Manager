#pragma once

#include <QMainWindow>

#include "controllers/workspace_system.hpp"

// Forward declaration of the auto-generated UI class
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class BreadcrumbBar;
class ComingSoonPage;
class DropdownButton;
class FileOperation;
class FileOperationsPage;
class FileView;
class FolderTabBar;
class NavigationSidebar;
class OperationStatus;
class PreviewPane;
class QLabel;
class QMenu;
class QSplitter;
class QStackedWidget;
class QToolButton;
class SearchField;
class Toast;
class SettingsPage;
class ViewToggle;

/**
 * The workspace from Figma "FM / Workspace" (layout v3):
 *
 *   App toolbar   Back / Forward / Up, "New" menu | folder tabs, + | search
 *   Sidebar       Places (Favorites, Devices) and Settings
 *   Content       location row (breadcrumb, List/Grid toggle, split view),
 *                 file list with an optional preview pane, status line
 *                 (items, file operation progress, free space on the right)
 *
 * Copies and moves run in the background: the status line shows the
 * running one, clicking it opens the File operations screen, name
 * conflicts open the Conflict dialog, and a toast reports each result.
 *
 * Settings opens as a "Settings" tab: SettingsPage replaces the sidebar
 * and the content column while that tab is current.
 *
 * Features that are designed but not built yet (split view,
 * search, terminal) replace the content column with a
 * ComingSoonPage until "Back to files" (or "Back to settings" when it
 * was opened from Settings).
 *
 * The menu bar from mainwindow.ui holds the actions. It stays native on
 * macOS and is hidden elsewhere; the actions are also added to the window
 * so their shortcuts work everywhere.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

    /// Shows the "coming soon" screen for feature, e.g. tr("Grid view").
    void showComingSoon(const QString& feature);
    /// Returns from the "coming soon" screen or Settings to the file list.
    void showFiles();
    /// Shows the File operations screen (copy and move jobs).
    void showOperations();
    /// Opens (or switches to) the Settings tab.
    void showSettings();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void updateFileMenuActions();
    void updateStatusLine();

private:
    void setupWorkspace();
    void setupConnections();
    void setupAppearanceMenu();
    void setupNewMenu();
    void rebuildNewMenu();
    void setupTabs();
    void restoreViewSettings();
    void applySortSetting(bool always);
    void applyFolderView(bool always);
    void applySort(WorkspaceSystem::SortBy sort);
    void saveFolderView();
    void applyThemeMetrics();
    void onPathChanged(const QString& path);
    void updateOperationStatus();
    void onOperationFinished(FileOperation* operation);
    void askAboutConflict(FileOperation* operation, const QString& incoming,
                          const QString& existing, int remaining);
    void showSettingsPage();
    bool canCloseTab(int index) const;
    void setPreviewVisible(bool show);
    void updatePreview();
    void restorePreviewWidth();

    QToolButton* makeIconButton(QAction* action, const QIcon& icon);

    Ui::MainWindow* ui;

    FileView*          fileView_    = nullptr;
    NavigationSidebar* sidebar_     = nullptr;
    BreadcrumbBar*     breadcrumb_  = nullptr;
    FolderTabBar*      tabs_        = nullptr;
    SearchField*       search_      = nullptr;
    DropdownButton*    newButton_   = nullptr;
    ViewToggle*        viewToggle_  = nullptr;
    OperationStatus*   operationStatus_ = nullptr;
    PreviewPane*       previewPane_ = nullptr;
    QSplitter*         splitter_    = nullptr;  // file list | preview pane
    QStackedWidget*    contentStack_ = nullptr;
    QWidget*           filesPage_   = nullptr;
    ComingSoonPage*    comingSoon_  = nullptr;
    FileOperationsPage* operationsPage_ = nullptr;
    Toast*             toast_       = nullptr;
    SettingsPage*      settingsPage_ = nullptr;
    QWidget*           comingSoonReturn_ = nullptr;  // page "Back" returns to
    QLabel*            statusItems_ = nullptr;
    QLabel*            statusSpace_ = nullptr;
    QWidget*           statusBar_ = nullptr;
    QMenu*             newMenu_     = nullptr;
    QMenu*             themeMenu_   = nullptr;
    QMenu*             densityMenu_ = nullptr;
    QAction*           newTabAction_    = nullptr;
    QAction*           splitViewAction_ = nullptr;
    QAction*           newFolderItem_   = nullptr;  // "Folder" in the New menu
    QAction*           newTextItem_     = nullptr;  // "Text Document"
    QAction*           openTemplates_   = nullptr;
    QAction*           newWindow_       = nullptr;
    QList<QToolButton*> iconButtons_;

    // The "Sort by" setting last put on the list: re-applied only when it
    // changes, so returning from Settings keeps a header-click sort.
    WorkspaceSystem::SortBy appliedSort_ = WorkspaceSystem::SortBy::NameAsc;
    // Set while the window puts a saved view on screen, so it is not saved
    // back as the user's choice.
    bool applyingView_ = false;

    int    selectedCount_ = 0;
    qint64 selectedBytes_ = 0;
};
