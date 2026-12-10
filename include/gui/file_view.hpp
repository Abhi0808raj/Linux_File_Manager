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

#include "gui/clipboard_manager.hpp"
#include "gui/context_menu_action_state.hpp"
#include "gui/cut_state_proxy_model.hpp"

class QMenu;
class QAction;
class QAbstractItemView;

enum class ViewMode { Table, List };

class FileViewTestAccess;  // forward decl — defined in tests/unit/test_file_view.cpp

class FileView : public QWidget {
    Q_OBJECT

    // Test-only read access to private navigation state.
    // Defined in tests/unit/test_file_view.cpp; production code never sees the body.
    friend class FileViewTestAccess;

public:
    explicit FileView(QWidget* parent = nullptr);
    ~FileView();

    // Navigation (not slots — callers use lambdas with connect())
    void navigateTo(const QString& path);
    QString currentPath() const;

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

    // Shows the file action menu (the same one as right-click) for the
    // current selection at globalPos. Used by the "Actions" button.
    void showActionsMenu(const QPoint& globalPos);

public slots:
    void goBack();
    void goForward();
    void goUp();
    void refresh();

    // File actions. Public so MainWindow's File menu can trigger them;
    // they act on the current selection and folder.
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
    void onOpen();
    void onOpenWith();
    void onCut();
    void onRename();
    void onProperties();

private:
    // --- Context-menu helpers ---
    QStringList selectedPaths() const;
    bool        currentPathIsWritable() const;
    QAbstractItemView* activeView() const;
    void resolveSelectionForContextMenu(const QPoint& pos);
    void updateActionStates();
    // Row height and column widths from the theme; re-run when it changes.
    void applyThemeMetrics();
    void emitSelectionSummary();

    // --- Context-menu state (Req 12.1) ---
    ClipboardManager    clipboard_;
    CutStateProxyModel* proxy_       = nullptr;   // owned; wraps model_
    QMenu*              contextMenu_ = nullptr;   // owned; built once

    // QAction* — created once, reused; only enabled state mutates per show
    QAction* actOpen_       = nullptr;
    QAction* actOpenWith_   = nullptr;
    QAction* actCopy_       = nullptr;
    QAction* actCut_        = nullptr;
    QAction* actPaste_      = nullptr;
    QAction* actRename_     = nullptr;
    QAction* actDelete_     = nullptr;
    QAction* actNewFolder_  = nullptr;
    QAction* actProperties_ = nullptr;
};
