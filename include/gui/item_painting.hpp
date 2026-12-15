#pragma once

#include <QRectF>

class QPainter;
class QStyleOptionViewItem;
class QAbstractItemView;
class QModelIndex;

// Shared painting for selectable rows: FM / Navigation item (sidebar) and
// FM / File row (file list). Both follow the same rules from the design:
//   Selected            primary-container fill + 3 px primary leading bar
//   Selected, unfocused neutral fill + neutral bar (view lost focus)
//   Hover               on-surface state layer at hoverOpacity
//   Focus               2 px primary border, independent of selection
namespace ItemPainting {

struct RowState {
    bool selected = false;
    bool active   = true;   // the view (or window) has focus
    bool focused  = false;  // this row is the keyboard focus
    bool hovered  = false;
};

/// Reads the row state for index from option and view.
RowState rowState(const QStyleOptionViewItem& option, const QAbstractItemView* view,
                  const QModelIndex& index, int hoveredRow);

/// Paints the row background, indicator and focus border into rect.
/// indicatorX is the bar's left edge; indicatorInset its top/bottom inset.
/// Without indicator, no bar: FM / File tile marks selection with a check badge.
void paintRow(QPainter* painter, const QRectF& rect, const RowState& state,
              qreal indicatorX, qreal indicatorInset, bool indicator = true);

} // namespace ItemPainting
