#pragma once

#include <QFileSystemModel>
#include <QList>
#include <QListView>
#include <QModelIndex>
#include <QStackedWidget>
#include <QString>
#include <QStringList>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

#include "controllers/file_view_context.hpp"
#include "gui/context_menu_action_state.hpp"
#include "gui/cut_state_proxy_model.hpp"
#include "gui/file_context_menu.hpp"

class FileActions;
class QMenu;
class QAction;
class QAbstractItemView;

enum class ViewMode { Table, List };

class FileViewTestAccess;  // forward decl — defined in tests/unit/test_file_view.cpp

class FileView : public QWidget, public FileViewContext {
    Q_OBJECT

    // Test-only read access to private navigation state.
    // Defined in tests/unit/test_file_view.cpp; production code never sees the body.
    friend class FileViewTestAccess;

public:
    explicit FileView(QWidget* parent = nullptr);
    ~FileView();

    // Navigation (not slots — callers use lambdas with connect())
    void navigateTo(const QString& path) override;
    QString currentPath() const override;

    // View mode
    void setViewMode(ViewMode mode);
    ViewMode currentViewMode() const;

    // Sorting (table mode only; no-op in list mode)
    void setSortColumn(int column, Qt::SortOrder order);

    // Which file actions are allowed for the current selection, folder and
    // clipboard. Shared by the context menu and MainWindow's File menu.
    ContextMenuActionState currentActionState() const;

    // Number of entries in the current folder (as loaded so far).
    int itemCount() const;

    // Hidden files (dotfiles). Shown by default (Req 8.2); the empty-space
    // menu's "Show Hidden Files" (Ctrl+H, Cmd+Shift+. on macOS) toggles it.
    void setShowHiddenFiles(bool show);
    bool showHiddenFiles() const;

    // Right-click menus: one for files and folders, one for empty space
    // (Figma FM / Context menu State=File/Folder and State=Background).
    QMenu* itemMenu() const { return menus_->itemMenu(); }
    QMenu* backgroundMenu() const { return menus_->backgroundMenu(); }
    // The checkable "Show Hidden Files" action, for the window's View menu.
    QAction* showHiddenAction() const { return menus_->showHiddenAction(); }

    // Creates a file in the current folder: empty when templatePath is
    // empty, otherwise a copy of the template. Asks for the name first.
    // Naming and creation live in core (FileCreation).
    void newFile(const QString& templatePath = QString());

public slots:
    void goBack();
    void goForward();
    void goUp();
    void refresh() override;

    // File actions, forwarded to FileActions. Public so MainWindow's File
    // menu can trigger them; they act on the current selection and folder.
    void onCopy();
    void onPaste();
    void onDelete();
    void onNewFolder();

signals:
    void pathChanged(const QString& newPath);
    void statusChanged(int dirCount, int fileCount);
    void canGoBackChanged(bool canGo);
    void canGoForwardChanged(bool canGo);
    void canGoUpChanged(bool canGo);
    // Selection changed: number of selected entries and the total size of
    // the selected files (folders count as 0 bytes).
    void selectionSummaryChanged(int count, qint64 bytes);
    // A menu item for a designed but unbuilt feature was chosen, e.g.
    // "Grid view". The window shows its "coming soon" screen.
    void comingSoonRequested(const QString& feature);
    void showHiddenFilesChanged(bool show);

private:
    QFileSystemModel* model_     = nullptr;  // owned
    QTableView*       tableView_ = nullptr;  // owned, stack index 0
    QListView*        listView_  = nullptr;  // owned, stack index 1
    QStackedWidget*   stack_     = nullptr;  // layout root

    QList<QString> history_;                       // ordered list of visited paths
    int            historyIndex_ = -1;             // current position in history
    ViewMode       viewMode_     = ViewMode::Table;

    // Cached capability booleans — used to emit change signals only on flip
    bool prevCanGoBack_    = false;
    bool prevCanGoForward_ = false;
    bool prevCanGoUp_      = false;

private:
    // Set historyIndex_ to newIndex, propagate the new root index to both
    // views, emit pathChanged, and emit each capability signal only when
    // its value flips relative to the last emitted value (tracked via
    // prevCanGoBack_/prevCanGoForward_/prevCanGoUp_).
    //
    // Callers (navigateTo, goBack, goForward) are responsible for any
    // history_ list mutation before invoking this helper; the helper
    // assumes history_ is already in its final shape for newIndex.
    void applyHistoryPosition(int newIndex);

private slots:
    void onItemActivated(const QModelIndex& index);
    void onDirectoryLoaded(const QString& path);

    // Context-menu action slots (Req 1.3, 1.5)
    void onContextMenuRequested(const QPoint& pos);

private:
    void syncSortMenu();

    // --- FileViewContext, for FileActions ---
    QStringList selectedPaths() const override;
    void setCutPaths(const QStringList& paths) override;
    void clearCutPaths() override;
    bool showProperties(const QString& path) override;
    QWidget* dialogParent() override;

    // --- Context-menu helpers ---
    bool        currentPathIsWritable() const;
    QAbstractItemView* activeView() const;
    void resolveSelectionForContextMenu(const QPoint& pos);
    void updateActionStates();
    // Row height and column widths from the theme; re-run when it changes.
    void applyThemeMetrics();
    void emitSelectionSummary();

    // --- Context-menu state (Req 12.1) ---
    FileActions*        actions_     = nullptr;   // owned; holds the clipboard
    CutStateProxyModel* proxy_       = nullptr;   // owned; wraps model_
    FileContextMenu*    menus_       = nullptr;   // owned; both right-click menus
};
