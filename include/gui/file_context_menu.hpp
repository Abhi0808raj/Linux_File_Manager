#pragma once

#include <QObject>
#include <QString>

#include "core/context_menu_action_state.hpp"

class QAction;
class QActionGroup;
class QMenu;
class QWidget;

/**
 * The file list's right-click menus (Figma FM / Context menu): one for files
 * and folders (State=File/Folder) and one for empty space (State=Background).
 * Built once and reused for every right-click.
 *
 * The menus only report what was chosen; the owner does the work and feeds
 * state back in with applyActionState(), syncSort() and
 * setFolderPropertiesEnabled().
 */
class FileContextMenu : public QObject {
    Q_OBJECT

public:
    // The menus are created as children of parent so they inherit its style.
    explicit FileContextMenu(QWidget* parent);

    QMenu* itemMenu() const { return itemMenu_; }
    QMenu* backgroundMenu() const { return backgroundMenu_; }
    // The checkable "Show Hidden Files" action. The owner adds it to a
    // widget so its shortcut works and keeps its checked state current.
    QAction* showHiddenAction() const { return actShowHidden_; }
    // The checkable "Preview Pane" action. The owner acts on triggered(bool)
    // and keeps its checked state current.
    QAction* previewPaneAction() const { return actPreviewPane_; }

    // Enables the file actions allowed for the current selection.
    void applyActionState(const ContextMenuActionState& state);
    // Checks the Sort By entries matching the given column and order.
    void syncSort(int section, Qt::SortOrder order);
    // Checks View Mode > Grid when grid is true, else List.
    void syncViewMode(bool grid);
    // The background menu's "Properties" (of the current folder).
    void setFolderPropertiesEnabled(bool enabled);

signals:
    void openRequested();
    void openWithRequested();
    void copyRequested();
    void cutRequested();
    void pasteRequested();
    void renameRequested();
    void deleteRequested();
    void newFolderRequested();
    void propertiesRequested();

    // Sort By: a logical QFileSystemModel column and an order.
    void sortRequested(int column, Qt::SortOrder order);
    // View Mode > List and View Mode > Grid.
    void listViewRequested();
    void gridViewRequested();
    // A menu item for a designed but unbuilt feature, e.g. "Terminal integration".
    void comingSoonRequested(const QString& feature);
    void showHiddenToggled(bool show);
    void folderPropertiesRequested();
    // The background menu is about to open; refresh its state now.
    void backgroundMenuAboutToShow();

private:
    void buildItemMenu(QWidget* parent);
    void buildBackgroundMenu(QWidget* parent);

    QMenu*        itemMenu_       = nullptr;  // child of the parent widget
    QMenu*        backgroundMenu_ = nullptr;  // child of the parent widget
    QActionGroup* sortColumns_    = nullptr;
    QAction*      actSortDescending_ = nullptr;
    QAction*      actSortAscending_  = nullptr;
    QAction*      actShowHidden_     = nullptr;
    QAction*      actPreviewPane_    = nullptr;
    QAction*      actListView_       = nullptr;
    QAction*      actGridView_       = nullptr;
    QAction*      actFolderProperties_ = nullptr;

    // Created once, reused; only enabled state changes per show.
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
