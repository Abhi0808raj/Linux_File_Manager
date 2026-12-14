#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <optional>

#include "core/file_transfer.hpp"

class QThread;

/**
 * One copy or move job (a paste). It runs transfer::run() on its own
 * worker thread; progress, conflicts and the result come back to the UI
 * thread as signals. FileOperationQueue creates and starts jobs.
 *
 * Figma: FM / Operation status (status line), FM / Progress and the
 * File operations screen (24:2235).
 */
class FileOperation : public QObject {
    Q_OBJECT

public:
    enum class Kind { Copy, Move };
    enum class State { Queued, Preparing, Running, Paused, Completed, Failed, Cancelled };

    struct Failure {
        QString source;
        QString relative;  // destination path below destination()
        QString reason;    // "permission denied", "destination is read-only"
    };

    struct Conflict {
        QString source;
        QString existing;
        int remaining = 0;  // conflicts still to come after this one
    };

    ~FileOperation() override;

    Kind kind() const { return kind_; }
    State state() const { return state_; }
    QStringList sources() const;
    QString destination() const { return destination_; }
    int itemCount() const { return int(items_.size()); }

    bool isFinished() const;
    bool isActive() const;  // Preparing, Running or Paused

    qint64 bytesDone() const { return bytesDone_; }
    qint64 bytesTotal() const { return bytesTotal_; }
    int itemsDone() const { return itemsDone_; }
    QString currentFile() const { return currentFile_; }
    /// 0..100, or -1 while preparing.
    int percent() const;
    /// Estimated seconds left; nullopt until the speed is known.
    std::optional<qint64> secondsLeft() const;

    int itemsCompleted() const { return itemsCompleted_; }
    int itemsSkipped() const { return itemsSkipped_; }
    const QList<Failure>& failures() const { return failures_; }

    /// Plain-language reason for an error, as shown after the file name.
    static QString reasonText(const std::error_code& error);

public slots:
    void pause();
    void resume();
    void cancel();
    /// Answers the conflict announced by conflictRequested().
    void answerConflict(transfer::Resolution resolution, bool applyToAll);

signals:
    /// State or progress changed (at most about ten times a second).
    void changed();
    /// The destination exists. The job waits until answerConflict().
    void conflictRequested(const FileOperation::Conflict& conflict);
    void finished();

private:
    friend class FileOperationQueue;
    using TrashFunction = std::function<bool(const QString& path)>;

    FileOperation(Kind kind, std::vector<transfer::Item> items, const QString& destination,
                  QObject* parent);
    void start(const TrashFunction& trash, bool askConflicts);
    void applyProgress(const transfer::Progress& progress);
    void applyResult(const transfer::Result& result);
    void setState(State state);

    Kind kind_;
    std::vector<transfer::Item> items_;
    QString destination_;
    State state_ = State::Queued;
    std::shared_ptr<transfer::Control> control_ = std::make_shared<transfer::Control>();
    QThread* thread_ = nullptr;

    qint64 bytesDone_ = 0;
    qint64 bytesTotal_ = 0;
    int itemsDone_ = 0;
    QString currentFile_;

    // Speed for the time estimate: bytes per second, smoothed.
    QElapsedTimer clock_;
    qint64 lastSampleMs_ = 0;
    qint64 lastSampleBytes_ = 0;
    double speed_ = 0;

    int itemsCompleted_ = 0;
    int itemsSkipped_ = 0;
    QList<Failure> failures_;
    std::vector<transfer::Item> failedItems_;  // for Retry failed
};

/**
 * Runs paste jobs one at a time, in order, off the UI thread. Finished jobs
 * stay listed (the File operations screen shows them) until dismissed.
 */
class FileOperationQueue : public QObject {
    Q_OBJECT

public:
    explicit FileOperationQueue(QObject* parent = nullptr);
    ~FileOperationQueue() override;

    /// Queues sources to be copied or moved into destination.
    FileOperation* enqueue(FileOperation::Kind kind, const QStringList& sources,
                           const QString& destination);
    /// Queues the failed files of a finished job again, into destination or
    /// (if empty) the original folder, and removes the finished job.
    FileOperation* retryFailed(FileOperation* failed, const QString& destination = QString());
    /// Removes a finished job from the list. Running jobs are not removed.
    void dismiss(FileOperation* operation);

    const QList<FileOperation*>& operations() const { return operations_; }
    /// The job running now, or nullptr.
    FileOperation* current() const;
    bool isBusy() const { return current() != nullptr; }

    /// Moves a path to Trash for Replace. Defaults to QFile::moveToTrash.
    /// Called on the worker thread.
    void setTrashFunction(std::function<bool(const QString& path)> trash);

signals:
    void operationAdded(FileOperation* operation);
    void operationRemoved(FileOperation* operation);
    void operationChanged(FileOperation* operation);
    void operationFinished(FileOperation* operation);
    void conflictRequested(FileOperation* operation, const FileOperation::Conflict& conflict);

private:
    FileOperation* add(FileOperation* operation);
    void startNext();

    QList<FileOperation*> operations_;
    std::function<bool(const QString& path)> trash_;
};

Q_DECLARE_METATYPE(FileOperation::Conflict)
