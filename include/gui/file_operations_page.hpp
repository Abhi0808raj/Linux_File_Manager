#pragma once

#include <QHash>
#include <QWidget>

#include <functional>

class FileOperation;
class FileOperationQueue;
class OperationCard;
class QLabel;
class QVBoxLayout;

/**
 * The File operations screen (Figma 24:2235), opened from the status
 * line's FM / Operation status. One card per job, oldest first:
 *   running   heading, route, FM / Progress, summary, Cancel transfer
 *   waiting   heading, route, "Waiting…", Cancel transfer
 *   failed    error card: each file and why, Retry failed, Choose
 *             destination, Dismiss, and what did succeed
 *   finished  FM / Progress Complete, dismissable
 * Escape returns to the files.
 */
class FileOperationsPage : public QWidget {
    Q_OBJECT

public:
    explicit FileOperationsPage(FileOperationQueue* queue, QWidget* parent = nullptr);

    /// Asks for the folder used by "Choose destination". Returns an empty
    /// string when cancelled. Defaults to a folder dialog; tests replace it.
    using FolderChooser = std::function<QString(QWidget* parent, const QString& start)>;
    void setFolderChooser(FolderChooser chooser) { chooseFolder_ = std::move(chooser); }

    /// The card showing operation, or nullptr.
    QWidget* cardFor(FileOperation* operation) const;

signals:
    void backRequested();

private:
    void addCard(FileOperation* operation);
    void removeCard(FileOperation* operation);
    void updateEmptyState();

    FileOperationQueue* queue_;
    FolderChooser chooseFolder_;
    QVBoxLayout* list_ = nullptr;
    QLabel* empty_ = nullptr;
    QHash<FileOperation*, OperationCard*> cards_;
};
