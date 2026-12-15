#include "gui/file_row_delegate.hpp"

#include <QEvent>
#include <QHeaderView>
#include <QMimeDatabase>
#include <QMouseEvent>
#include <QPainter>
#include <QTableView>

#include "gui/file_format.hpp"
#include "gui/item_painting.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

enum Column { Name = 0, Size = 1, Kind = 2, Modified = 3 };

// Row geometry from FM / File row: the row container has 8 px side padding,
// the inner row 12 px, then a 24 px icon and an 8 px gap before the name.
int rowInset()   { return Theme::instance().space(8); }
int innerPad()   { return Theme::instance().space(12); }
int columnGap()  { return Theme::instance().space(8); }

} // namespace

QString FileRowDelegate::iconName(const QFileInfo& info)
{
    if (info.isDir()) return QStringLiteral("folder");
    static const QMimeDatabase db;
    const QString mime = db.mimeTypeForFile(info.fileName(), QMimeDatabase::MatchExtension).name();
    if (mime.startsWith(QStringLiteral("image/"))) return QStringLiteral("pictures");
    return QStringLiteral("document");
}

FileRowDelegate::FileRowDelegate(QTableView* view, Source source)
    : QStyledItemDelegate(view), view_(view), source_(std::move(source))
{
    view_->setMouseTracking(true);
    view_->viewport()->installEventFilter(this);
}

int FileRowDelegate::nameTextInset()
{
    return rowInset() + innerPad() + WorkspaceLayout::kNavIconSize + columnGap();
}

int FileRowDelegate::sizeTextInset()
{
    return rowInset() + innerPad();
}

int FileRowDelegate::columnWidth(int logicalColumn)
{
    using namespace WorkspaceLayout;
    switch (logicalColumn) {
    case Name:     return nameTextInset() + kNameTextWidth + columnGap();
    case Kind:     return kKindTextWidth + columnGap();
    case Modified: return kModifiedTextWidth + columnGap();
    case Size:     return kSizeTextWidth + sizeTextInset();
    default:       return kSizeTextWidth;
    }
}

QString FileRowDelegate::kindText(const QFileInfo& info) const
{
    const QString key = info.isDir() ? QStringLiteral("/") : info.fileName().toLower();
    auto it = kindCache_.constFind(key);
    if (it != kindCache_.constEnd()) return *it;
    if (kindCache_.size() > 4096) kindCache_.clear();
    const QString text = FileFormat::kind(info);
    kindCache_.insert(key, text);
    return text;
}

void FileRowDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                            const QModelIndex& index) const
{
    const Theme& theme = Theme::instance();
    const QFileInfo info = source_.fileInfo ? source_.fileInfo(index) : QFileInfo();

    painter->save();
    painter->setClipRect(option.rect);

    // One rounded row across every column: each cell paints its slice.
    const QRect row(0, option.rect.top(), view_->viewport()->width(), option.rect.height());
    const ItemPainting::RowState state =
        ItemPainting::rowState(option, view_, index, hoveredRow_);
    const qreal inset = theme.space(8) + theme.space(2);  // bar is inset 10 px in a 48 px row
    ItemPainting::paintRow(painter, row, state, rowInset(), inset);

    QRect text = option.rect.adjusted(0, 0, -columnGap(), 0);
    Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter;
    QString value;
    QFont font = theme.font(QStringLiteral("Caption"));
    QColor color = theme.color(QStringLiteral("on-surface-variant"));

    switch (index.column()) {
    case Name: {
        const int iconSize = WorkspaceLayout::kNavIconSize;
        const QRect iconRect(option.rect.left() + rowInset() + innerPad(),
                             option.rect.top() + (option.rect.height() - iconSize) / 2,
                             iconSize, iconSize);
        if (source_.isCut && source_.isCut(index))
            painter->setOpacity(theme.opacity(QStringLiteral("cutIconOpacity")));
        Theme::icon(iconName(info)).paint(painter, iconRect);
        painter->setOpacity(1.0);
        text.setLeft(option.rect.left() + nameTextInset());
        value = index.data(Qt::DisplayRole).toString();
        font = theme.font(QStringLiteral("Body"));
        color = theme.color(QStringLiteral("on-surface"));
        break;
    }
    case Kind:
        value = kindText(info);
        break;
    case Modified:
        value = FileFormat::modified(info.lastModified());
        break;
    case Size:
        value = info.isDir() ? QStringLiteral("—") : FileFormat::size(info.size());
        font = theme.font(QStringLiteral("Body"));
        text = option.rect.adjusted(0, 0, -sizeTextInset(), 0);
        align = Qt::AlignRight | Qt::AlignVCenter;
        break;
    default:
        value = index.data(Qt::DisplayRole).toString();
        break;
    }

    painter->setFont(font);
    painter->setPen(color);
    const QString elided = QFontMetrics(font).elidedText(value, Qt::ElideRight, text.width());
    painter->drawText(text, align, elided);
    painter->restore();
}

QSize FileRowDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    return QSize(QStyledItemDelegate::sizeHint(option, index).width(),
                 Theme::instance().metrics().rowHeight);
}

bool FileRowDelegate::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == view_->viewport()) {
        int row = hoveredRow_;
        if (event->type() == QEvent::MouseMove) {
            const auto* me = static_cast<QMouseEvent*>(event);
            row = view_->rowAt(me->position().toPoint().y());
        } else if (event->type() == QEvent::Leave) {
            row = -1;
        }
        if (row != hoveredRow_) {
            hoveredRow_ = row;
            view_->viewport()->update();
        }
    }
    return QStyledItemDelegate::eventFilter(watched, event);
}
