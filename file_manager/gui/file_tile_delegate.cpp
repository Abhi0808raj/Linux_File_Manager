#include "gui/file_tile_delegate.hpp"

#include <QListView>
#include <QPainter>

#include "gui/file_format.hpp"
#include "gui/item_painting.hpp"
#include "gui/theme.hpp"

namespace {
// FM / File tile at a 64 px thumbnail is 176 × 140: 12 px padding, the name
// 8 px below the thumbnail, the detail 8 px below the name.
constexpr int kPad = 12;
constexpr int kExtraWidth = 112;   // 176 - 64
constexpr int kExtraHeight = 76;   // 140 - 64
constexpr int kBadge = 20;
constexpr int kBadgeIcon = 14;
} // namespace

FileTileDelegate::FileTileDelegate(QListView* view, FileRowDelegate::Source source,
                                   std::function<int(const QModelIndex&)> itemCount)
    : QStyledItemDelegate(view), view_(view), source_(std::move(source)),
      itemCount_(std::move(itemCount))
{
    // Hover reaches the delegate as State_MouseOver.
    view_->setMouseTracking(true);
    view_->viewport()->setAttribute(Qt::WA_Hover);
}

QSize FileTileDelegate::sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const
{
    const int thumb = view_->iconSize().width();
    return QSize(thumb + kExtraWidth, thumb + kExtraHeight);
}

void FileTileDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                             const QModelIndex& index) const
{
    const Theme& theme = Theme::instance();
    const QFileInfo info = source_.fileInfo ? source_.fileInfo(index) : QFileInfo();
    const QRect tile = option.rect;
    const int thumb = view_->iconSize().width();

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const int hovered = option.state.testFlag(QStyle::State_MouseOver) ? index.row() : -1;
    const ItemPainting::RowState state = ItemPainting::rowState(option, view_, index, hovered);
    ItemPainting::paintRow(painter, tile, state, 0, 0, false);

    // Thumbnail: a rounded square with the type icon at half its size.
    const QRect thumbRect(tile.left() + (tile.width() - thumb) / 2, tile.top() + kPad, thumb, thumb);
    const int radius = theme.radius(QStringLiteral("medium"));
    painter->setPen(Qt::NoPen);
    painter->setBrush(theme.color(QStringLiteral("surface-container-high")));
    painter->drawRoundedRect(thumbRect, radius, radius);
    const int glyphInset = thumb / 4;
    const QRect glyphRect = thumbRect.adjusted(glyphInset, glyphInset, -glyphInset, -glyphInset);
    if (source_.isCut && source_.isCut(index))
        painter->setOpacity(theme.opacity(QStringLiteral("cutIconOpacity")));
    Theme::icon(FileRowDelegate::iconName(info)).paint(painter, glyphRect);
    painter->setOpacity(1.0);

    // Name and detail, centred and elided to the tile's inner width.
    const int textWidth = tile.width() - 2 * kPad;
    const QFont label = theme.font(QStringLiteral("Label"));
    const QFont caption = theme.font(QStringLiteral("Caption"));
    const QRect nameRect(tile.left() + kPad, thumbRect.bottom() + 1 + theme.space(8), textWidth,
                         QFontMetrics(label).height());
    const QRect detailRect(tile.left() + kPad, nameRect.bottom() + 1 + theme.space(8), textWidth,
                           QFontMetrics(caption).height());
    painter->setFont(label);
    painter->setPen(theme.color(QStringLiteral("on-surface")));
    painter->drawText(nameRect, Qt::AlignHCenter | Qt::AlignVCenter,
                      QFontMetrics(label).elidedText(index.data(Qt::DisplayRole).toString(),
                                                     Qt::ElideMiddle, textWidth));
    // Folders show "Folder" until their count arrives from a worker thread.
    const int items = info.isDir() && itemCount_ ? itemCount_(index) : -1;
    const QString detail = !info.isDir() ? FileFormat::size(info.size())
                           : items >= 0  ? FileFormat::itemSummary(items, 0, 0)
                                         : FileFormat::kind(info);
    painter->setFont(caption);
    painter->setPen(theme.color(QStringLiteral("on-surface-variant")));
    painter->drawText(detailRect, Qt::AlignHCenter | Qt::AlignVCenter,
                      QFontMetrics(caption).elidedText(detail, Qt::ElideRight, textWidth));

    // Selection never relies on colour alone: a check badge in the corner.
    if (state.selected) {
        const QRect badge(tile.right() + 1 - 8 - kBadge, tile.top() + 8, kBadge, kBadge);
        painter->setPen(Qt::NoPen);
        painter->setBrush(theme.color(QStringLiteral("primary")));
        painter->drawEllipse(badge);
        const int inset = (kBadge - kBadgeIcon) / 2;
        Theme::icon(QStringLiteral("check"), QStringLiteral("on-primary"))
            .paint(painter, badge.adjusted(inset, inset, -inset, -inset));
    }
    painter->restore();
}
