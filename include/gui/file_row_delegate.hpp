#pragma once

#include <QFileInfo>
#include <QHash>
#include <QStyledItemDelegate>

#include <functional>

class QTableView;

/**
 * Paints the file list as FM / File rows (Figma 7:778): one rounded row
 * across all columns with the shared selection, hover and focus rules
 * (see ItemPainting), a 24 px type icon, and the formatted columns
 * Name / Kind / Modified / Size. Cut items dim only their icon.
 *
 * Columns are the QFileSystemModel's logical columns:
 * 0 Name, 1 Size, 2 Type (shown as Kind), 3 Date Modified.
 */
class FileRowDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    struct Source {
        std::function<QFileInfo(const QModelIndex&)> fileInfo;
        std::function<bool(const QModelIndex&)> isCut;
    };

    FileRowDelegate(QTableView* view, Source source);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    /// Left inset of the name text inside column 0, so the header can
    /// align its label with it.
    static int nameTextInset();
    /// Right inset of the Size text (the last column, right-aligned): the
    /// row's side padding plus the inner row padding.
    static int sizeTextInset();
    /// Total column widths for the design's text widths plus padding.
    static int columnWidth(int logicalColumn);
    /// Theme icon for the entry: folder, pictures or document. The grid uses it too.
    static QString iconName(const QFileInfo& info);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QString kindText(const QFileInfo& info) const;

    QTableView* view_;
    Source source_;
    int hoveredRow_ = -1;
    mutable QHash<QString, QString> kindCache_;
};
