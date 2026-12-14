#pragma once

#include "core/context_menu_action_state.hpp"

#include <QObject>
#include <QPoint>

class FileActions;
class FileViewContext;
class FileViewTestAccess;
class QAbstractItemView;

// Decides what a right-click in the file view does: which entries end up
// selected, which actions are enabled, and which menu opens. The gui draws
// the menus from its signals; this class never sees a menu.
class ContextMenuController : public QObject {
    Q_OBJECT

    // Test-only: lets the integration tests resolve a selection without
    // opening a menu.
    friend class FileViewTestAccess;

public:
    // actions supplies the clipboard; both must outlive the controller.
    ContextMenuController(FileViewContext& context, const FileActions& actions,
                          QObject* parent = nullptr);

    // Which file actions are allowed for the current selection, folder and
    // clipboard.
    ContextMenuActionState actionState() const;

    // A right-click at pos (viewport coordinates) in view: a click outside
    // the selection selects only the clicked row, a click inside keeps it,
    // a click on empty space clears it. Then emits actionStateChanged and
    // itemMenuRequested or backgroundMenuRequested.
    void handleRequest(QAbstractItemView* view, const QPoint& pos);

    // The empty-space menu is about to show (right-click or keyboard).
    void prepareBackgroundMenu();

signals:
    void actionStateChanged(const ContextMenuActionState& state);
    void itemMenuRequested(const QPoint& globalPos);
    void backgroundMenuRequested(const QPoint& globalPos);
    void folderPropertiesEnabledChanged(bool enabled);

private:
    static void resolveSelection(QAbstractItemView* view, const QPoint& pos);

    FileViewContext&   context_;
    const FileActions& actions_;
};
