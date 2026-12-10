#include "gui/dropdown_button.hpp"

#include <QPainter>
#include <QPainterPath>

#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {
// FM / Dropdown button: label, 4 px gap, chevron, 8 px right padding.
int gap()          { return Theme::instance().space(4); }
int rightPadding() { return Theme::instance().space(8); }
} // namespace

DropdownButton::DropdownButton(const QString& text, QWidget* parent)
    : QToolButton(parent)
{
    setText(text);
    setAccessibleName(text);
    setPopupMode(QToolButton::InstantPopup);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(&Theme::instance(), &Theme::changed, this, [this] { updateGeometry(); update(); });
}

int DropdownButton::leftPadding() const
{
    // 16 px in Comfortable, 12 px in Compact.
    const Theme& theme = Theme::instance();
    return theme.density() == Theme::Density::Compact ? theme.space(12) : theme.space(16);
}

QSize DropdownButton::sizeHint() const
{
    const Theme& theme = Theme::instance();
    const QFontMetrics fm(theme.font(QStringLiteral("Label")));
    const int width = leftPadding() + fm.horizontalAdvance(text()) + gap()
                      + WorkspaceLayout::kSmallIconSize + rightPadding();
    return QSize(width, theme.metrics().controlHeight);
}

void DropdownButton::paintEvent(QPaintEvent*)
{
    const Theme& theme = Theme::instance();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF body = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = body.height() / 2;
    QPainterPath pill;
    pill.addRoundedRect(body, radius, radius);

    const bool enabled = isEnabled();
    painter.setPen(Qt::NoPen);
    painter.setBrush(enabled ? theme.color(QStringLiteral("primary-container"))
                             : theme.resolveColor(QStringLiteral("color.on-surface|disabledContainer")));
    painter.drawPath(pill);

    if (enabled && (isDown() || underMouse())) {
        const QString layer = isDown() ? QStringLiteral("color.on-primary-container|pressed")
                                       : QStringLiteral("color.on-primary-container|hover");
        painter.setBrush(theme.resolveColor(layer));
        painter.drawPath(pill);
    }

    if (hasFocus()) {
        const qreal ring = theme.metrics().focusRingWidth;
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(theme.resolveColor(QStringLiteral("focus.ringColor")), ring));
        painter.drawRoundedRect(body.adjusted(ring / 2, ring / 2, -ring / 2, -ring / 2),
                                radius - ring / 2, radius - ring / 2);
    }

    const QString role = enabled ? QStringLiteral("on-primary-container") : QString();
    const QColor textColor = enabled ? theme.color(role)
                                     : theme.resolveColor(QStringLiteral("color.on-surface|disabledContent"));
    const int iconSize = WorkspaceLayout::kSmallIconSize;
    const QRect iconRect(width() - rightPadding() - iconSize, (height() - iconSize) / 2,
                         iconSize, iconSize);
    const QRect textRect(leftPadding(), 0, iconRect.left() - gap() - leftPadding(), height());

    painter.setFont(theme.font(QStringLiteral("Label")));
    painter.setPen(textColor);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text());

    Theme::icon(QStringLiteral("chevron_down"),
                enabled ? role : QStringLiteral("on-surface"))
        .paint(&painter, iconRect, Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
}
