#include "gui/item_painting.hpp"

#include <QAbstractItemView>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionViewItem>

#include "gui/theme.hpp"

namespace ItemPainting {

RowState rowState(const QStyleOptionViewItem& option, const QAbstractItemView* view,
                  const QModelIndex& index, int hoveredRow)
{
    RowState s;
    s.selected = option.state.testFlag(QStyle::State_Selected);
    s.active   = view && view->hasFocus() && view->isActiveWindow();
    s.focused  = s.active && view->currentIndex().isValid()
                 && view->currentIndex().row() == index.row();
    s.hovered  = hoveredRow >= 0 && hoveredRow == index.row();
    return s;
}

void paintRow(QPainter* painter, const QRectF& rect, const RowState& state,
              qreal indicatorX, qreal indicatorInset, bool indicator)
{
    const Theme& theme = Theme::instance();
    const qreal radius = theme.radius(QStringLiteral("medium"));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);

    if (state.selected) {
        painter->setBrush(theme.resolveColor(state.active ? QStringLiteral("selection.fill")
                                                          : QStringLiteral("selection.unfocusedFill")));
        painter->drawRoundedRect(rect, radius, radius);
    }
    if (state.hovered) {
        painter->setBrush(theme.resolveColor(QStringLiteral("color.on-surface|hover")));
        painter->drawRoundedRect(rect, radius, radius);
    }
    if (state.selected && indicator) {
        const qreal width = theme.metrics().selectionIndicatorWidth;
        const QRectF bar(indicatorX, rect.top() + indicatorInset,
                         width, rect.height() - 2 * indicatorInset);
        painter->setBrush(theme.resolveColor(state.active
                              ? QStringLiteral("selection.indicatorColor")
                              : QStringLiteral("selection.unfocusedIndicatorColor")));
        painter->drawRoundedRect(bar, width / 2, width / 2);
    }
    if (state.focused) {
        const qreal ring = theme.metrics().focusRingWidth;
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(theme.resolveColor(QStringLiteral("focus.ringColor")), ring));
        const QRectF inner = rect.adjusted(ring / 2, ring / 2, -ring / 2, -ring / 2);
        painter->drawRoundedRect(inner, radius - ring / 2, radius - ring / 2);
    }
    painter->restore();
}

} // namespace ItemPainting
