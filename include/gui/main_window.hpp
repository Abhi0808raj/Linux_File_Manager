#pragma once

#include <QMainWindow>

// Forward declaration of the auto-generated UI class
QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class BreadcrumbBar;
class FileView;
class FolderTabBar;
class NavigationSidebar;
class QLabel;
class QMenu;
class QPushButton;
class QToolButton;

/**
 * The workspace from Figma frame "FM / Workspace · Light · comfortable"
 * (24:1087): top bar (title, search, Operations / Settings / Menu), the
 * Places sidebar, and the content column (folder title, folder tabs,
 * Back/Forward/Up + breadcrumb, action buttons, file list, status line).
 *
 * The menu bar from mainwindow.ui holds the actions. It stays native on
 * macOS and is hidden elsewhere, where the "Menu" button replaces it.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void updateFileMenuActions();
    void updateStatusLine();

private:
    void setupWorkspace();
    void setupConnections();
    void setupAppearanceMenu();
    void setupAppMenu();
    void setupSortMenu();
    void setupTabs();
    void applyThemeMetrics();
    void onPathChanged(const QString& path);

    QPushButton* makeButton(const QString& text, const QString& variant);
    QToolButton* makeIconButton(QAction* action, const QIcon& icon);

    Ui::MainWindow* ui;

    FileView*          fileView_   = nullptr;
    NavigationSidebar* sidebar_    = nullptr;
    BreadcrumbBar*     breadcrumb_ = nullptr;
    FolderTabBar*      tabs_       = nullptr;
    QLabel*            folderTitle_ = nullptr;
    QLabel*            statusItems_ = nullptr;
    QLabel*            statusSpace_ = nullptr;
    QPushButton*       menuButton_ = nullptr;
    QPushButton*       sortButton_ = nullptr;
    QPushButton*       actionsButton_ = nullptr;
    QMenu*             appMenu_    = nullptr;
    QMenu*             sortMenu_   = nullptr;
    QMenu*             themeMenu_  = nullptr;
    QMenu*             densityMenu_ = nullptr;
    QList<QToolButton*> iconButtons_;

    int    selectedCount_ = 0;
    qint64 selectedBytes_ = 0;
};
