#include "gui/file_context_menu.hpp"

#include <QAction>
#include <QActionGroup>
#include <QKeySequence>
#include <QList>
#include <QMenu>
#include <QPair>
#include <QWidget>

FileContextMenu::FileContextMenu(QWidget* parent)
    : QObject(parent)
{
    buildItemMenu(parent);
    buildBackgroundMenu(parent);
}

// FM / Context menu, State=File/Folder.
void FileContextMenu::buildItemMenu(QWidget* parent)
{
    itemMenu_ = new QMenu(parent);

    actOpen_       = new QAction(tr("Open"), this);
    actOpenWith_   = new QAction(tr("Open With..."), this);
    actCopy_       = new QAction(tr("Copy"), this);
    actCut_        = new QAction(tr("Cut"), this);
    actPaste_      = new QAction(tr("Paste"), this);
    actRename_     = new QAction(tr("Rename"), this);
    actDelete_     = new QAction(tr("Delete"), this);
    actNewFolder_  = new QAction(tr("New Folder"), this);
    actProperties_ = new QAction(tr("Properties"), this);

    itemMenu_->addAction(actOpen_);
    itemMenu_->addAction(actOpenWith_);
    itemMenu_->addSeparator();
    itemMenu_->addAction(actCopy_);
    itemMenu_->addAction(actCut_);
    itemMenu_->addAction(actPaste_);
    itemMenu_->addSeparator();
    itemMenu_->addAction(actRename_);
    itemMenu_->addAction(actDelete_);
    itemMenu_->addSeparator();
    itemMenu_->addAction(actNewFolder_);
    itemMenu_->addSeparator();
    itemMenu_->addAction(actProperties_);

    connect(actOpen_,       &QAction::triggered, this, &FileContextMenu::openRequested);
    connect(actOpenWith_,   &QAction::triggered, this, &FileContextMenu::openWithRequested);
    connect(actCopy_,       &QAction::triggered, this, &FileContextMenu::copyRequested);
    connect(actCut_,        &QAction::triggered, this, &FileContextMenu::cutRequested);
    connect(actPaste_,      &QAction::triggered, this, &FileContextMenu::pasteRequested);
    connect(actRename_,     &QAction::triggered, this, &FileContextMenu::renameRequested);
    connect(actDelete_,     &QAction::triggered, this, &FileContextMenu::deleteRequested);
    connect(actNewFolder_,  &QAction::triggered, this, &FileContextMenu::newFolderRequested);
    connect(actProperties_, &QAction::triggered, this, &FileContextMenu::propertiesRequested);
}

// FM / Context menu, State=Background: what can be done to the folder itself.
void FileContextMenu::buildBackgroundMenu(QWidget* parent)
{
    backgroundMenu_ = new QMenu(parent);
    backgroundMenu_->setObjectName(QStringLiteral("backgroundMenu"));

    // New Folder and Paste share the item menu's actions, so their enabled
    // state comes from the same rules (applyActionState()).
    backgroundMenu_->addAction(actNewFolder_);
    backgroundMenu_->addAction(actPaste_);
    backgroundMenu_->addSeparator();

    // Sort By: logical columns of QFileSystemModel (0 Name, 1 Size, 2 Type,
    // 3 Date Modified), listed in the design's column order.
    QMenu* sortMenu = backgroundMenu_->addMenu(tr("Sort By"));
    sortMenu->setObjectName(QStringLiteral("sortMenu"));
    sortColumns_ = new QActionGroup(sortMenu);
    const QList<QPair<QString, int>> columns = {
        {tr("Name"), 0}, {tr("Kind"), 2}, {tr("Date Modified"), 3}, {tr("Size"), 1}};
    for (const auto& [label, column] : columns) {
        QAction* a = sortColumns_->addAction(label);
        a->setCheckable(true);
        a->setData(column);
    }
    sortMenu->addActions(sortColumns_->actions());
    sortMenu->addSeparator();
    auto* orders = new QActionGroup(sortMenu);
    actSortAscending_ = orders->addAction(tr("Ascending"));
    actSortDescending_ = orders->addAction(tr("Descending"));
    actSortAscending_->setCheckable(true);
    actSortDescending_->setCheckable(true);
    sortMenu->addActions(orders->actions());

    auto applySort = [this] {
        QAction* checked = sortColumns_->checkedAction();
        emit sortRequested(checked ? checked->data().toInt() : 0,
                           actSortDescending_->isChecked() ? Qt::DescendingOrder
                                                           : Qt::AscendingOrder);
    };
    connect(sortColumns_, &QActionGroup::triggered, this, applySort);
    connect(orders, &QActionGroup::triggered, this, applySort);

    // View Mode: List or Grid, one checked. The owner syncs it before showing.
    QMenu* viewMenu = backgroundMenu_->addMenu(tr("View Mode"));
    viewMenu->setObjectName(QStringLiteral("viewModeMenu"));
    auto* views = new QActionGroup(viewMenu);
    actListView_ = viewMenu->addAction(tr("List"));
    actGridView_ = viewMenu->addAction(tr("Grid"));
    for (QAction* action : {actListView_, actGridView_}) {
        action->setCheckable(true);
        views->addAction(action);
    }
    actListView_->setChecked(true);
    connect(actListView_, &QAction::triggered, this, &FileContextMenu::listViewRequested);
    connect(actGridView_, &QAction::triggered, this, &FileContextMenu::gridViewRequested);

    // Show Hidden Files: Cmd+Shift+. as in Finder on macOS (Cmd+H hides the
    // app there), Ctrl+H elsewhere. The owner adds it to its widget so the
    // shortcut works while the window is active.
    actShowHidden_ = backgroundMenu_->addAction(tr("Show Hidden Files"));
    actShowHidden_->setCheckable(true);
#ifdef Q_OS_MACOS
    actShowHidden_->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Period));
#else
    actShowHidden_->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
#endif
    actShowHidden_->setShortcutContext(Qt::WindowShortcut);
    actShowHidden_->setShortcutVisibleInContextMenu(true);
    connect(actShowHidden_, &QAction::triggered, this, &FileContextMenu::showHiddenToggled);

    // Checkable; the owner shows or hides the pane and keeps the check current.
    actPreviewPane_ = backgroundMenu_->addAction(tr("Preview Pane"));
    actPreviewPane_->setCheckable(true);
    QAction* terminal = backgroundMenu_->addAction(tr("Open Terminal Here"));
    connect(terminal, &QAction::triggered, this,
            [this] { emit comingSoonRequested(tr("Terminal integration")); });
    backgroundMenu_->addSeparator();

    actFolderProperties_ = backgroundMenu_->addAction(tr("Properties"));
    connect(actFolderProperties_, &QAction::triggered,
            this, &FileContextMenu::folderPropertiesRequested);

    connect(backgroundMenu_, &QMenu::aboutToShow,
            this, &FileContextMenu::backgroundMenuAboutToShow);
}

void FileContextMenu::applyActionState(const ContextMenuActionState& state)
{
    actOpen_->setEnabled(state.open);
    actOpenWith_->setEnabled(state.openWith);
    actCopy_->setEnabled(state.copy);
    actCut_->setEnabled(state.cut);
    actPaste_->setEnabled(state.paste);
    actRename_->setEnabled(state.rename);
    actDelete_->setEnabled(state.del);
    actNewFolder_->setEnabled(state.newFolder);
    actProperties_->setEnabled(state.properties);
}

// Checks the sort the table shows now; clicking a column header changes it too.
void FileContextMenu::syncSort(int section, Qt::SortOrder order)
{
    for (QAction* a : sortColumns_->actions())
        a->setChecked(a->data().toInt() == section);
    const bool descending = order == Qt::DescendingOrder;
    actSortDescending_->setChecked(descending);
    actSortAscending_->setChecked(!descending);
}

void FileContextMenu::syncViewMode(bool grid)
{
    (grid ? actGridView_ : actListView_)->setChecked(true);
}

void FileContextMenu::setFolderPropertiesEnabled(bool enabled)
{
    actFolderProperties_->setEnabled(enabled);
}
