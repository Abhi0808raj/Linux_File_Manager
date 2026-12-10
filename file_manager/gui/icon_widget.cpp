#include "gui/icon_widget.hpp"

#include <QPainter>

IconWidget::IconWidget(const QIcon& icon, int size, QWidget* parent)
    : QWidget(parent), icon_(icon)
{
    setFixedSize(size, size);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void IconWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    icon_.paint(&painter, rect(), Qt::AlignCenter,
                isEnabled() ? QIcon::Normal : QIcon::Disabled);
}
