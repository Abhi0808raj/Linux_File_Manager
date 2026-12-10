#pragma once

#include <QHeaderView>

/**
 * Column headers for the file list, as in the Figma workspace: caption
 * text in capitals (NAME, KIND, MODIFIED, SIZE), no background, the
 * sort direction shown as an arrow after the sorted column's label, and
 * the Name label aligned with the file names below it.
 */
class FileHeaderView : public QHeaderView {
    Q_OBJECT

public:
    explicit FileHeaderView(QWidget* parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const override;
};
