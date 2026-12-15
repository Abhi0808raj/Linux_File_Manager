#include "gui/file_header_view.hpp"

#include <QPainter>

#include "gui/file_row_delegate.hpp"
#include "gui/theme.hpp"

FileHeaderView::FileHeaderView(QWidget* parent)
    : QHeaderView(Qt::Horizontal, parent)
{
    setObjectName(QStringLiteral("fileHeader"));
    setSectionsClickable(true);
    // Settings promises drag-to-reorder. Name stays first: unlike a tree's, a
    // table's first column is movable unless told otherwise.
    setSectionsMovable(true);
    setFirstSectionMovable(false);
    setHighlightSections(false);
    setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}

QSize FileHeaderView::sizeHint() const
{
    // Caption line plus the 16 px gap the design leaves above the first row.
    const Theme& theme = Theme::instance();
    return QSize(QHeaderView::sizeHint().width(),
                 theme.resolveLength(QStringLiteral("type.Caption.lineHeight")) + theme.space(16));
}

void FileHeaderView::paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const
{
    const Theme& theme = Theme::instance();

    QString label;
    switch (logicalIndex) {
    case 0: label = tr("Name"); break;
    case 1: label = tr("Size"); break;
    case 2: label = tr("Kind"); break;
    case 3: label = tr("Modified"); break;
    default:
        label = model() ? model()->headerData(logicalIndex, orientation()).toString() : QString();
        break;
    }
    label = label.toUpper();
    if (isSortIndicatorShown() && sortIndicatorSection() == logicalIndex)
        label += sortIndicatorOrder() == Qt::AscendingOrder ? QStringLiteral(" ↑")
                                                            : QStringLiteral(" ↓");

    QRect textRect = rect.adjusted(0, 0, -theme.space(8), 0);
    Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter;
    if (logicalIndex == 0) textRect.setLeft(rect.left() + FileRowDelegate::nameTextInset());
    if (logicalIndex == 1) {  // Size: right-aligned, like its values
        textRect = rect.adjusted(0, 0, -FileRowDelegate::sizeTextInset(), 0);
        align = Qt::AlignRight | Qt::AlignVCenter;
    }

    const QFont font = theme.font(QStringLiteral("Caption"));
    painter->save();
    painter->setFont(font);
    painter->setPen(theme.color(QStringLiteral("on-surface-variant")));
    painter->drawText(textRect, align,
                      QFontMetrics(font).elidedText(label, Qt::ElideRight, textRect.width()));
    painter->restore();
}
