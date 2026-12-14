#include "gui/settings_controls.hpp"

#include <QPainter>
#include <QStyleOptionComboBox>

#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

// Room around a control for its 2 px focus ring at a 2 px offset.
int ringMargin()
{
    const Theme::Metrics m = Theme::instance().metrics();
    return m.focusRingWidth + m.focusRingOffset;
}

void paintFocusRing(QPainter& painter, const QRectF& control, qreal radius)
{
    const Theme& theme = Theme::instance();
    const Theme::Metrics m = theme.metrics();
    const qreal grow = m.focusRingOffset + m.focusRingWidth / 2.0;
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(theme.resolveColor(QStringLiteral("focus.ringColor")), m.focusRingWidth));
    painter.drawRoundedRect(control.adjusted(-grow, -grow, grow, grow), radius + grow, radius + grow);
}

void paintStateLayer(QPainter& painter, const QAbstractButton* button, const QRectF& rect,
                     qreal radius)
{
    if (!button->isEnabled()) return;
    QString layer;
    if (button->isDown()) layer = QStringLiteral("color.on-surface|pressed");
    else if (button->underMouse()) layer = QStringLiteral("color.on-surface|hover");
    if (layer.isEmpty()) return;
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::instance().resolveColor(layer));
    painter.drawRoundedRect(rect, radius, radius);
}

} // namespace

// --- SettingSwitch ----------------------------------------------------------

SettingSwitch::SettingSwitch(QWidget* parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize SettingSwitch::sizeHint() const
{
    const int m = ringMargin();
    return QSize(WorkspaceLayout::kSwitchWidth + 2 * m, WorkspaceLayout::kSwitchHeight + 2 * m);
}

void SettingSwitch::paintEvent(QPaintEvent*)
{
    const Theme& theme = Theme::instance();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) painter.setOpacity(theme.opacity(QStringLiteral("disabledContentOpacity")));

    const int m = ringMargin();
    const QRectF track(m, m, WorkspaceLayout::kSwitchWidth, WorkspaceLayout::kSwitchHeight);
    const qreal radius = track.height() / 2;
    // Thumb: 18 px, 3 px from the track's end (Figma: r = 9 at x = 11 / 41).
    const qreal thumb = theme.space(16) + theme.space(2);
    const qreal inset = (track.height() - thumb) / 2;

    if (isChecked()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(theme.color(QStringLiteral("primary")));
        painter.drawRoundedRect(track, radius, radius);
        painter.setBrush(theme.color(QStringLiteral("on-primary")));
        painter.drawEllipse(QRectF(track.right() - inset - thumb, track.top() + inset, thumb, thumb));
    } else {
        const qreal border = theme.space(2);
        const QRectF inner = track.adjusted(border / 2, border / 2, -border / 2, -border / 2);
        painter.setPen(QPen(theme.color(QStringLiteral("outline")), border));
        painter.setBrush(theme.color(QStringLiteral("surface-container-high")));
        painter.drawRoundedRect(inner, inner.height() / 2, inner.height() / 2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(theme.color(QStringLiteral("outline")));
        painter.drawEllipse(QRectF(track.left() + inset, track.top() + inset, thumb, thumb));
    }
    paintStateLayer(painter, this, track, radius);
    if (hasFocus()) paintFocusRing(painter, track, radius);
}

// --- SettingCheckBox --------------------------------------------------------

SettingCheckBox::SettingCheckBox(const QString& text, QWidget* parent)
    : QAbstractButton(parent)
{
    setText(text);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize SettingCheckBox::sizeHint() const
{
    const Theme& theme = Theme::instance();
    const QFontMetrics fm(theme.font(QStringLiteral("Body")));
    return QSize(WorkspaceLayout::kCheckboxTarget + theme.space(16) + fm.horizontalAdvance(text()),
                 WorkspaceLayout::kCheckboxTarget);
}

void SettingCheckBox::paintEvent(QPaintEvent*)
{
    const Theme& theme = Theme::instance();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) painter.setOpacity(theme.opacity(QStringLiteral("disabledContentOpacity")));

    const int target = WorkspaceLayout::kCheckboxTarget;
    const int boxSize = WorkspaceLayout::kCheckboxBox;
    const QRectF box((target - boxSize) / 2.0, (height() - boxSize) / 2.0, boxSize, boxSize);
    const qreal radius = theme.radius(QStringLiteral("small"));

    if (isChecked()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(theme.color(QStringLiteral("primary")));
        painter.drawRoundedRect(box, radius, radius);
        Theme::icon(QStringLiteral("check"), QStringLiteral("on-primary"))
            .paint(&painter, box.toRect());
    } else {
        const qreal border = theme.space(2);
        painter.setPen(QPen(theme.color(QStringLiteral("on-surface-variant")), border));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(box.adjusted(border / 2, border / 2, -border / 2, -border / 2),
                                radius, radius);
    }
    paintStateLayer(painter, this, box, radius);
    if (hasFocus()) paintFocusRing(painter, box, radius);

    painter.setFont(theme.font(QStringLiteral("Body")));
    painter.setPen(theme.color(QStringLiteral("on-surface")));
    painter.drawText(QRect(target + theme.space(16), 0, width(), height()),
                     Qt::AlignLeft | Qt::AlignVCenter, text());
}

// --- RadioOption ------------------------------------------------------------

RadioOption::RadioOption(const QString& text, QWidget* parent)
    : QAbstractButton(parent)
{
    setText(text);
    setCheckable(true);
    setAutoExclusive(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(&Theme::instance(), &Theme::changed, this, [this] { updateGeometry(); });
}

QSize RadioOption::sizeHint() const
{
    return QSize(WorkspaceLayout::kRadioOptionWidth, Theme::instance().metrics().controlHeight);
}

void RadioOption::paintEvent(QPaintEvent*)
{
    const Theme& theme = Theme::instance();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (!isEnabled()) painter.setOpacity(theme.opacity(QStringLiteral("disabledContentOpacity")));

    const QRectF tile = rect();
    const qreal radius = theme.radius(QStringLiteral("medium"));
    painter.setPen(Qt::NoPen);
    painter.setBrush(theme.color(isChecked() ? QStringLiteral("primary-container")
                                             : QStringLiteral("surface-container")));
    painter.drawRoundedRect(tile, radius, radius);
    paintStateLayer(painter, this, tile, radius);

    // Ring: 20 px, 2 px stroke; dot: 10 px. 12 px from the leading edge.
    const int size = WorkspaceLayout::kRadioSize;
    const qreal stroke = theme.space(2);
    const QRectF ring(theme.space(12), (height() - size) / 2.0, size, size);
    const QColor ringColor = theme.color(isChecked() ? QStringLiteral("primary")
                                                     : QStringLiteral("on-surface-variant"));
    painter.setPen(QPen(ringColor, stroke));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(ring.adjusted(stroke / 2, stroke / 2, -stroke / 2, -stroke / 2));
    if (isChecked()) {
        const qreal dot = size / 2.0;
        painter.setPen(Qt::NoPen);
        painter.setBrush(ringColor);
        painter.drawEllipse(QRectF(ring.center().x() - dot / 2, ring.center().y() - dot / 2, dot, dot));
    }

    if (hasFocus()) {
        const qreal w = theme.metrics().focusRingWidth;
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(theme.resolveColor(QStringLiteral("focus.ringColor")), w));
        painter.drawRoundedRect(tile.adjusted(w / 2, w / 2, -w / 2, -w / 2), radius - w / 2, radius - w / 2);
    }

    const int textLeft = int(ring.right()) + theme.space(12);
    const QFont font = theme.font(QStringLiteral("Body"));
    const QRect textRect(textLeft, 0, width() - textLeft - theme.space(8), height());
    painter.setFont(font);
    painter.setPen(theme.color(QStringLiteral("on-surface")));
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(font).elidedText(text(), Qt::ElideRight, textRect.width()));
}

// --- SelectBox --------------------------------------------------------------

SelectBox::SelectBox(QWidget* parent)
    : QComboBox(parent)
{
    setProperty("variant", QStringLiteral("select"));
    setCursor(Qt::PointingHandCursor);
    const auto applyMetrics = [this] {
        setFixedSize(WorkspaceLayout::kSelectWidth, Theme::instance().metrics().controlHeight);
    };
    applyMetrics();
    connect(&Theme::instance(), &Theme::changed, this, applyMetrics);
}

void SelectBox::showPopup()
{
    open_ = true;
    QComboBox::showPopup();
    update();
}

void SelectBox::hidePopup()
{
    QComboBox::hidePopup();
    open_ = false;
    update();
}

void SelectBox::paintEvent(QPaintEvent* event)
{
    QComboBox::paintEvent(event);

    const Theme& theme = Theme::instance();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int size = WorkspaceLayout::kTabIconSize;
    const QRect chevron(width() - theme.space(8) - size, (height() - size) / 2, size, size);
    Theme::icon(QStringLiteral("chevron_down"))
        .paint(&painter, chevron, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);

    if (hasFocus() || open_) {
        const qreal w = theme.metrics().focusRingWidth;
        const qreal radius = theme.radius(QStringLiteral("medium"));
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(theme.color(QStringLiteral("primary")), w));
        painter.drawRoundedRect(QRectF(rect()).adjusted(w / 2, w / 2, -w / 2, -w / 2),
                                radius - w / 2, radius - w / 2);
    }
}
