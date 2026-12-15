#pragma once

#include <array>

#include <QFileSystemModel>
#include <QListView>
#include <QModelIndex>
#include <QStackedWidget>
#include <QString>
#include <QStringList>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

#include "controllers/file_view_context.hpp"
#include "core/context_menu_action_state.hpp"
#include "core/navigation_history.hpp"
#include "gui/cut_state_proxy_model.hpp"
#include "gui/file_context_menu.hpp"

class ContextMenuController;
class FileActions;
class QMenu;
class QAction;
class QAbstractItemView;
class FileOperationQueue;
class FolderItemCounter;

enum class ViewMode { Table, Grid };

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

    // Settings > Appearance > "Icon size": the grid's thumbnail edge in px.
    void setGridIconSize(int pixels);

    // Settings > Files & folders > "Visible columns", by logical column;
    // Name (0) always shows.
    void setVisibleColumns(const std::array<bool, 4>& visible);

    // Settings > Files & folders > "Folders first", in every column and order.
    void setFoldersFirst(bool on) { proxy_->setFoldersFirst(on); }

    // The sort on screen, as the table header shows it.
    int sortColumn() const;
    Qt::SortOrder sortOrder() const;

    // Sorts the shared model, so the grid follows the table's order.
    void setSortColumn(int column, Qt::SortOrder order);

    // Which file actions are allowed for the current selection, folder and
    // clipboard. Shared by the context menu and MainWindow's File menu.
    ContextMenuActionState currentActionState() const;

    // Number of entries in the current folder (as loaded so far).
    int itemCount() const;

    // The selected entries of the current folder, from the model's cache (no disk access).
    QFileInfoList selectedInfos() const;

    // Hidden files (dotfiles). Shown by default (Req 8.2); the empty-space
    // menu's "Show Hidden Files" (Ctrl+H, Cmd+Shift+. on macOS) toggles it.
    void setShowHiddenFiles(bool show);
    bool showHiddenFiles() const;

    // Settings > General > "Open files and folders": open on a single click
    // instead of a double click. Off by default.
    void setSingleClickOpen(bool on) { singleClickOpen_ = on; }

    // Right-click menus: one for files and folders, one for empty space
    // (Figma FM / Context menu State=File/Folder and State=Background).
    QMenu* itemMenu() const { return menus_->itemMenu(); }
    QMenu* backgroundMenu() const { return menus_->backgroundMenu(); }
    // The checkable "Show Hidden Files" action, for the window's View menu.
    QAction* showHiddenAction() const { return menus_->showHiddenAction(); }
    // The checkable "Preview Pane" action; the window shows the pane.
    QAction* previewPaneAction() const { return menus_->previewPaneAction(); }

    // Creates a file in the current folder: empty when templatePath is
    // empty, otherwise a copy of the template. Asks for the name first.
    // Naming and creation live in core (FileCreation).
    void newFile(const QString& templatePath = QString());

    // Copies and moves started by Paste run here, off the UI thread. The
    // window shows their progress, conflicts and results. Owned by FileActions.
    FileOperationQueue* operationQueue() const;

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
    void onOpen();
    void onOpenWith();
    void onProperties();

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
    // "Terminal integration". The window shows its "coming soon" screen.
    void comingSoonRequested(const QString& feature);
    void showHiddenFilesChanged(bool show);
    // Table or grid now shows; the window's List / Grid toggle follows it.
    void viewModeChanged(ViewMode mode);
    // The sort changed: a header click, the menu's Sort By, or setSortColumn.
    void sortChanged();

private:
    QFileSystemModel* model_     = nullptr;  // owned
    QTableView*       tableView_ = nullptr;  // owned, stack index 0
    QListView*        listView_  = nullptr;  // owned, stack index 1: the grid (icon mode)
    QStackedWidget*   stack_     = nullptr;  // layout root

    NavigationHistory history_;                    // visited folders (core)
    ViewMode          viewMode_ = ViewMode::Table;
    bool              singleClickOpen_ = false;

    // Cached capability booleans — used to emit change signals only on flip
    bool prevCanGoBack_    = false;
    bool prevCanGoForward_ = false;
    bool prevCanGoUp_      = false;

private:
    // Point both views at history_'s current entry, emit pathChanged, and
    // emit each capability signal only when its value flips relative to the
    // last emitted value (tracked via prevCanGoBack_/prevCanGoForward_/
    // prevCanGoUp_). Callers (navigateTo, goBack, goForward) move history_
    // first.
    void applyHistoryPosition();

private slots:
    void onItemActivated(const QModelIndex& index);
    void onDirectoryLoaded(const QString& path);

private:
    void syncSortMenu();

    // --- FileViewContext, for FileActions ---
    QStringList selectedPaths() const override;
    void setCutPaths(const QStringList& paths) override;
    void clearCutPaths() override;
    bool showProperties(const QString& path) override;
    QWidget* dialogParent() override;

    // --- Context-menu helpers ---
    QAbstractItemView* activeView() const;
    // Row height and column widths from the theme; re-run when it changes.
    void applyThemeMetrics();
    void emitSelectionSummary();

    // --- Context-menu state (Req 12.1) ---
    FileActions*        actions_     = nullptr;   // owned; holds the clipboard
    CutStateProxyModel* proxy_       = nullptr;   // owned; wraps model_
    FileContextMenu*    menus_       = nullptr;   // owned; both right-click menus
    ContextMenuController* menuController_ = nullptr;  // owned; decides what a right-click does
    FolderItemCounter*  folderCounts_ = nullptr;  // owned; the grid's "12 items", counted off the GUI thread
};
