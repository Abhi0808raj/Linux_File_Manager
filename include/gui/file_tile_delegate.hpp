#pragma once

#include <QStyledItemDelegate>

#include "gui/file_row_delegate.hpp"

class QListView;

/**
 * Paints the grid as FM / File tiles (Figma 21:762): a rounded tile with a
 * thumbnail square holding the type icon, the name, and a detail line (size
 * for files, kind for folders). Selection, hover and focus follow
 * ItemPainting, with a check badge instead of the bar. Cut items dim only
 * their icon, as in the list.
 *
 * The thumbnail edge is the view's iconSize() (Settings > Appearance >
 * "Icon size"); the tile grows with it.
 */
class FileTileDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    FileTileDelegate(QListView* view, FileRowDelegate::Source source);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    QListView* view_;
    FileRowDelegate::Source source_;
};
