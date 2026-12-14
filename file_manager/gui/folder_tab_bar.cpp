#include "gui/folder_tab_bar.hpp"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include "gui/file_format.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {
int tabGap() { return Theme::instance().space(4); }
// Tab data of the Settings tab; folder tabs hold an absolute path.
const QString kSettingsTab = QStringLiteral("fm:settings");
} // namespace

FolderTabBar::FolderTabBar(QWidget* parent)
    : QTabBar(parent)
{
    setObjectName(QStringLiteral("folderTabs"));
    setDrawBase(false);
    setExpanding(false);
    setUsesScrollButtons(true);
    setElideMode(Qt::ElideRight);
    setMouseTracking(true);
    setFocusPolicy(Qt::TabFocus);
    connect(&Theme::instance(), &Theme::changed, this, [this] { updateGeometry(); update(); });
}

int FolderTabBar::addFolderTab(const QString& path)
{
    const int index = addTab(FileFormat::folderName(path));
    setTabPath(index, path);
    return index;
}

void FolderTabBar::setTabPath(int index, const QString& path)
{
    setTabData(index, path);
    setTabText(index, FileFormat::folderName(path));
    setTabToolTip(index, path);
}

QString FolderTabBar::tabPath(int index) const
{
    return isSettingsTab(index) ? QString() : tabData(index).toString();
}

int FolderTabBar::addSettingsTab()
{
    int index = settingsTabIndex();
    if (index >= 0) return index;
    index = addTab(tr("Settings"));
    setTabData(index, kSettingsTab);
    setTabToolTip(index, tr("Settings"));
    return index;
}

bool FolderTabBar::isSettingsTab(int index) const
{
    return index >= 0 && tabData(index).toString() == kSettingsTab;
}

int FolderTabBar::settingsTabIndex() const
{
    for (int i = 0; i < count(); ++i)
        if (isSettingsTab(i)) return i;
    return -1;
}

QSize FolderTabBar::tabSizeHint(int) const
{
    return QSize(WorkspaceLayout::kTabWidth + tabGap(), Theme::instance().metrics().controlHeight);
}

QSize FolderTabBar::minimumTabSizeHint(int index) const
{
    return tabSizeHint(index);
}

QRect FolderTabBar::tabBody(int index) const
{
    return tabRect(index).adjusted(0, 0, -tabGap(), 0);
}

QRect FolderTabBar::closeRect(int index) const
{
    // FM / Tab: 12 px left padding, 8 px right padding, 16 px close icon.
    const QRect body = tabBody(index);
    const int size = WorkspaceLayout::kSmallIconSize;
    return QRect(body.right() - Theme::instance().space(8) - size + 1,
                 body.top() + (body.height() - size) / 2, size, size);
}

void FolderTabBar::paintEvent(QPaintEvent*)
{
    const Theme& theme = Theme::instance();
    const qreal radius = theme.radius(QStringLiteral("medium"));
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    for (int i = 0; i < count(); ++i) {
        const QRect body = tabBody(i);
        if (!body.intersects(rect())) continue;
        const bool active = i == currentIndex();

        painter.setPen(Qt::NoPen);
        if (active) {
            painter.setBrush(theme.color(QStringLiteral("primary-container")));
            painter.drawRoundedRect(body, radius, radius);
        }
        if (i == hoveredTab_) {
            painter.setBrush(theme.resolveColor(QStringLiteral("color.on-surface|hover")));
            painter.drawRoundedRect(body, radius, radius);
        }
        if (active) {
            // 3 px indicator, inset 8 px, top corners rounded.
            const qreal h = theme.metrics().selectionIndicatorWidth;
            const QRectF bar(body.left() + theme.space(8), body.bottom() + 1 - h,
                             body.width() - 2 * theme.space(8), h);
            QPainterPath path;
            path.addRoundedRect(bar.adjusted(0, 0, 0, theme.space(2)), theme.space(2), theme.space(2));
            painter.save();
            painter.setClipRect(bar);
            painter.setBrush(theme.color(QStringLiteral("primary")));
            painter.drawPath(path);
            painter.restore();
        }
        if (active && hasFocus()) {
            const qreal ring = theme.metrics().focusRingWidth;
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(theme.resolveColor(QStringLiteral("focus.ringColor")), ring));
            painter.drawRoundedRect(QRectF(body).adjusted(ring / 2, ring / 2, -ring / 2, -ring / 2),
                                    radius - ring / 2, radius - ring / 2);
        }

        const int iconSize = WorkspaceLayout::kTabIconSize;
        const QRect iconRect(body.left() + theme.space(12),
                             body.top() + (body.height() - iconSize) / 2, iconSize, iconSize);
        Theme::icon(isSettingsTab(i) ? QStringLiteral("settings") : QStringLiteral("folder"))
            .paint(&painter, iconRect);

        const QRect close = closeRect(i);
        Theme::icon(QStringLiteral("close")).paint(&painter, close);

        const int textLeft = iconRect.right() + 1 + theme.space(8);
        const QRect textRect(textLeft, body.top(), close.left() - theme.space(8) - textLeft, body.height());
        const QFont font = theme.font(QStringLiteral("Label"));
        painter.setFont(font);
        painter.setPen(theme.color(active ? QStringLiteral("on-primary-container")
                                          : QStringLiteral("on-surface")));
        painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetrics(font).elidedText(tabText(i), Qt::ElideRight, textRect.width()));
    }
}

void FolderTabBar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        const QPoint pos = event->position().toPoint();
        for (int i = 0; i < count(); ++i) {
            // A slightly larger hit area than the 16 px icon.
            const int slop = Theme::instance().space(4);
            if (closeRect(i).adjusted(-slop, -slop, slop, slop).contains(pos)) {
                emit tabCloseRequested(i);
                return;
            }
            // Clicks in the gap between tabs select nothing.
            if (tabRect(i).contains(pos) && !tabBody(i).contains(pos)) return;
        }
    }
    QTabBar::mousePressEvent(event);
}

void FolderTabBar::mouseMoveEvent(QMouseEvent* event)
{
    int hovered = tabAt(event->position().toPoint());
    if (hovered >= 0 && !tabBody(hovered).contains(event->position().toPoint())) hovered = -1;
    if (hovered != hoveredTab_) {
        hoveredTab_ = hovered;
        update();
    }
    QTabBar::mouseMoveEvent(event);
}

void FolderTabBar::leaveEvent(QEvent* event)
{
    hoveredTab_ = -1;
    update();
    QTabBar::leaveEvent(event);
}
