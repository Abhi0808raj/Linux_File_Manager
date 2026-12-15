#pragma once

#include <QFrame>

class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
namespace sidebar_places { struct Place; }

/**
 * The "Places" panel from the Figma workspace:
 *   FAVORITES  Home, Documents, Downloads, Pictures, Trash (FM / Navigation item)
 *   DEVICES    Computer (/) and mounted volumes, then free space of the
 *              volume holding the current folder
 *   Settings   emits settingsRequested (Settings and About live there)
 * The item for the current folder is shown selected.
 */
class NavigationSidebar : public QFrame {
    Q_OBJECT

public:
    explicit NavigationSidebar(QWidget* parent = nullptr);

    /// Selects the place matching path (if any) and updates the free space line.
    void setCurrentPath(const QString& path);

    /// Path of a place, as stored on its item.
    static QString itemPath(const QListWidgetItem* item);

signals:
    void locationRequested(const QString& path);
    void settingsRequested();

private:
    QListWidget* makeList(const QString& objectName, bool plain);
    void addPlace(QListWidget* list, const QString& label, const sidebar_places::Place& place,
                  const QString& iconName);
    void populateDevices();
    void fitListHeights();
    void onItemClicked(QListWidgetItem* item);

    QListWidget* favorites_ = nullptr;
    QListWidget* devices_   = nullptr;
    QLabel*      freeSpace_ = nullptr;
    QPushButton* settings_  = nullptr;
};
