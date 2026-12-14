#pragma once

#include <QTabBar>

/**
 * FM / Tab (Figma 7:572): open folders as tabs, shown in the app toolbar.
 * Each tab is 160 px wide with a folder icon, the folder name (ellipsis;
 * full path in the tooltip) and a 16 px close button. Active =
 * primary-container fill plus a 3 px primary bottom indicator. Height
 * follows density/controlHeight. Tabs are 4 px apart. Each tab stores its
 * folder path (tabPath).
 *
 * One tab may be the Settings tab (FM / App toolbar in the Settings
 * frames): settings icon, "Settings", no folder path.
 */
class FolderTabBar : public QTabBar {
    Q_OBJECT

public:
    explicit FolderTabBar(QWidget* parent = nullptr);

    int addFolderTab(const QString& path);
    void setTabPath(int index, const QString& path);
    /// Empty for the Settings tab.
    QString tabPath(int index) const;

    /// Adds the Settings tab, or returns it if it is already open.
    int addSettingsTab();
    bool isSettingsTab(int index) const;
    /// -1 if Settings is not open.
    int settingsTabIndex() const;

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
