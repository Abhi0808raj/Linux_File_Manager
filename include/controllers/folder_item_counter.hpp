#pragma once

#include <QDir>
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

#include "core/folder_counts.hpp"

class QThreadPool;

// Counts the entries of the shown folder's subfolders on worker threads, for
// the grid's "12 items" line, so a slow disk or network share never freezes
// the window. Only folders asked for are counted (the tiles being painted);
// the rules for queueing, caching and dropping are folder_counts::Tracker's.
class FolderItemCounter : public QObject {
    Q_OBJECT

public:
    explicit FolderItemCounter(QObject* parent = nullptr);
    // Waits briefly for running counts; a hung one is left behind so exit is not blocked.
    ~FolderItemCounter() override;

    // The entries path holds, as the list would show them; -1 until known or if
    // it cannot be read. Never touches the disk: an unknown count is queued.
    int count(const QString& path);

    // The folder the user now sees: counts for other folders are dropped.
    void setFolder(const QString& folder);
    // The list's filter (hidden files shown or not); a change recounts everything.
    void setFilters(QDir::Filters filters);
    // path changed on disk: count it again when next asked.
    void invalidate(const QString& path);
    // Forget every count (e.g. Refresh).
    void clear();

signals:
    // path's count is known now; repaint its tile.
    void counted(const QString& path);

private:
    void startQueued();

    folder_counts::Tracker tracker_;
    QThreadPool* pool_;  // not a child: left running at exit if a count hangs
    QDir::Filters filters_ = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden;
    QElapsedTimer clock_;
    QTimer retry_;  // starts queued counts once a slow one stops holding a slot
};
