#include "controllers/context_menu_controller.hpp"

#include "controllers/file_actions.hpp"
#include "controllers/file_view_context.hpp"

#include <QAbstractItemView>
#include <QFileInfo>
#include <QItemSelectionModel>

ContextMenuController::ContextMenuController(FileViewContext& context,
                                             const FileActions& actions,
                                             QObject* parent)
    : QObject(parent)
    , context_(context)
    , actions_(actions)
{
}

ContextMenuActionState ContextMenuController::actionState() const
{
    const QStringList paths = context_.selectedPaths();
    const int selectionCount = paths.size();
    const bool isWritable = QFileInfo(context_.currentPath()).isWritable();
    const bool clipboardEmpty = actions_.clipboard().isEmpty();

    // Determine if the single selected item is a file
    bool selectionIsFile = false;
    if (selectionCount == 1) {
        selectionIsFile = QFileInfo(paths.first()).isFile();
    }

    return ContextMenuActionState::compute(selectionCount, isWritable, clipboardEmpty, selectionIsFile);
}

void ContextMenuController::handleRequest(QAbstractItemView* view, const QPoint& pos)
{
    resolveSelection(view, pos);
    emit actionStateChanged(actionState());
    const QPoint global = view->viewport()->mapToGlobal(pos);
    // Empty space gets the folder menu; files and folders get their own.
    if (view->indexAt(pos).isValid())
        emit itemMenuRequested(global);
    else
        emit backgroundMenuRequested(global);
}

void ContextMenuController::prepareBackgroundMenu()
{
    emit actionStateChanged(actionState());
    emit folderPropertiesEnabledChanged(!context_.currentPath().isEmpty());
}

void ContextMenuController::resolveSelection(QAbstractItemView* view, const QPoint& pos)
{
    if (!view)
        return;

    const QModelIndex idx = view->indexAt(pos);
    QItemSelectionModel* sel = view->selectionModel();
    if (!sel)
        return;

    if (idx.isValid()) {
        // If the clicked index is not already part of the selection, replace selection
        if (!sel->isSelected(idx)) {
            sel->select(idx, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        }
        // Otherwise preserve existing multi-selection (no-op)
    } else {
        // Empty-area click — clear selection
        sel->clearSelection();
    }
}
