#pragma once

#include <QTabBar>

/**
 * FM / Tab (Figma 7:572): open folders as tabs, shown in the app toolbar.
 * Each tab is 160 px wide with a folder icon, the folder name (ellipsis;
 * full path in the tooltip) and a 16 px close button. Active =
 * primary-container fill plus a 3 px primary bottom indicator. Height
 * follows density/controlHeight. Tabs are 4 px apart. Each tab stores its
 * folder path (tabPath).
 */
class FolderTabBar : public QTabBar {
    Q_OBJECT

public:
    explicit FolderTabBar(QWidget* parent = nullptr);

    int addFolderTab(const QString& path);
    void setTabPath(int index, const QString& path);
    QString tabPath(int index) const;

protected:
    QSize tabSizeHint(int index) const override;
    QSize minimumTabSizeHint(int index) const override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QRect tabBody(int index) const;   // tab rect without the gap after it
    QRect closeRect(int index) const;
    int hoveredTab_ = -1;
};
