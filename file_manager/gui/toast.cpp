#include "gui/toast.hpp"

#include <QAccessible>
#include <QApplication>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include "gui/icon_widget.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

Toast::Toast(QWidget* parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("toast"));
    setFixedWidth(WorkspaceLayout::kToastWidth);
    const Theme& theme = Theme::instance();

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(theme.space(16), theme.space(8), theme.space(8), theme.space(8));
    layout->setSpacing(theme.space(12));
    setMinimumHeight(theme.space(48));

    icon_ = new IconWidget(Theme::icon(QStringLiteral("error"), QStringLiteral("inverse-on-surface")),
                           WorkspaceLayout::kTabIconSize, this);
    layout->addWidget(icon_);
    label_ = new QLabel(this);
    label_->setObjectName(QStringLiteral("toastMessage"));
    label_->setWordWrap(true);
    layout->addWidget(label_, 1);
    action_ = new QPushButton(this);
    action_->setObjectName(QStringLiteral("toastAction"));
    action_->setCursor(Qt::PointingHandCursor);
    layout->addWidget(action_);
    connect(action_, &QPushButton::clicked, this, [this] {
        dismiss();
        emit actionTriggered();
    });

    const Theme::Shadow shadow = theme.elevation(QStringLiteral("overlay"));
    auto* effect = new QGraphicsDropShadowEffect(this);
    effect->setOffset(shadow.offset);
    effect->setBlurRadius(shadow.blur);
    effect->setColor(shadow.color);
    setGraphicsEffect(effect);

    timer_.setSingleShot(true);
    timer_.setInterval(kTimeoutMs);
    connect(&timer_, &QTimer::timeout, this, [this] {
        // Never while the pointer or keyboard focus is on it.
        if (underMouse() || isAncestorOf(QApplication::focusWidget()))
            restartTimer();
        else
            dismiss();
    });

    parent->installEventFilter(this);
    hide();
}

void Toast::showMessage(const QString& message, const QString& action, Kind kind)
{
    kind_ = kind;
    icon_->setVisible(kind == Kind::Error);
    label_->setText(message);
    action_->setText(action);
    action_->setAccessibleDescription(message);
    setAccessibleName(message);

    adjustSize();
    place();
    // Non-blocking: showing the toast must not take keyboard focus (Qt hands
    // it to the first focusable widget when the window has none).
    QWidget* previousFocus = QApplication::focusWidget();
    show();
    raise();
    if (QWidget* now = QApplication::focusWidget(); now && now != previousFocus && isAncestorOf(now)) {
        if (previousFocus)
            previousFocus->setFocus(Qt::OtherFocusReason);
        else
            now->clearFocus();
    }

    if (kind == Kind::Error)
        timer_.stop();
    else
        restartTimer();

    QAccessibleAnnouncementEvent announcement(this, message);
    announcement.setPoliteness(kind == Kind::Error ? QAccessible::AnnouncementPoliteness::Assertive
                                                   : QAccessible::AnnouncementPoliteness::Polite);
    QAccessible::updateAccessibility(&announcement);
}

void Toast::dismiss()
{
    timer_.stop();
    hide();
}

QString Toast::message() const
{
    return label_->text();
}

void Toast::setAnchor(QWidget* anchor)
{
    if (anchor_)
        anchor_->removeEventFilter(this);
    anchor_ = anchor;
    if (anchor_)
        anchor_->installEventFilter(this);
}

bool Toast::eventFilter(QObject* watched, QEvent* event)
{
    const bool host = watched == parentWidget() || watched == anchor_;
    if (host && (event->type() == QEvent::Resize || event->type() == QEvent::Move) && isVisible())
        place();
    return QFrame::eventFilter(watched, event);
}

void Toast::enterEvent(QEnterEvent* event)
{
    timer_.stop();
    QFrame::enterEvent(event);
}

void Toast::leaveEvent(QEvent* event)
{
    if (isVisible() && kind_ == Kind::Success)
        restartTimer();
    QFrame::leaveEvent(event);
}

void Toast::place()
{
    QWidget* host = parentWidget();
    const int h = heightForWidth(width()) > 0 ? heightForWidth(width()) : sizeHint().height();
    resize(width(), h);
    if (anchor_) {
        const QRect area(anchor_->mapTo(host, QPoint(0, 0)), anchor_->size());
        move(area.left(), area.bottom() + 1 - h - Theme::instance().space(16));
    } else {
        move((host->width() - width()) / 2, host->height() - h - Theme::instance().space(24));
    }
}

void Toast::restartTimer()
{
    timer_.start();
}
