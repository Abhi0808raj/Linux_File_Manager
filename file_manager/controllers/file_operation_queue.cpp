#include "controllers/file_operation_queue.hpp"

#include <QFile>
#include <QMetaMethod>
#include <QThread>

#include <chrono>
#include <cmath>

namespace {

std::filesystem::path toPath(const QString& path)
{
    return std::filesystem::path(QFile::encodeName(path).toStdString());
}

QString fromPath(const std::filesystem::path& path)
{
    return QFile::decodeName(QByteArray::fromStdString(path.string()));
}

} // namespace

// --- FileOperation ----------------------------------------------------------

FileOperation::FileOperation(Kind kind, std::vector<transfer::Item> items,
                             const QString& destination, QObject* parent)
    : QObject(parent), kind_(kind), items_(std::move(items)), destination_(destination)
{
}

FileOperation::~FileOperation()
{
    control_->cancel();
    if (thread_)
        thread_->wait();
}

QStringList FileOperation::sources() const
{
    QStringList list;
    for (const transfer::Item& item : items_)
        list << fromPath(item.source);
    return list;
}

bool FileOperation::isFinished() const
{
    return state_ == State::Completed || state_ == State::Failed || state_ == State::Cancelled;
}

bool FileOperation::isActive() const
{
    return state_ == State::Preparing || state_ == State::Running || state_ == State::Paused;
}

int FileOperation::percent() const
{
    if (state_ == State::Preparing || state_ == State::Queued)
        return -1;
    if (bytesTotal_ <= 0)
        return isFinished() ? 100 : (itemCount() ? 100 * itemsDone_ / itemCount() : 0);
    return int(qBound(qint64(0), bytesDone_ * 100 / bytesTotal_, qint64(100)));
}

std::optional<qint64> FileOperation::secondsLeft() const
{
    if (state_ != State::Running || speed_ <= 0)
        return std::nullopt;
    return qint64(std::ceil(double(bytesTotal_ - bytesDone_) / speed_));
}

QString FileOperation::reasonText(const std::error_code& error)
{
    using transfer::Error;
    if (error.category() == transfer::category()) {
        switch (static_cast<Error>(error.value())) {
        case Error::IntoItself:            return tr("can't be copied into itself");
        case Error::TrashFailed:           return tr("the existing item couldn't be moved to Trash");
        case Error::ReplaceContainsSource: return tr("it's inside the item it would replace");
        case Error::NotSupported:          return tr("special files can't be copied");
        case Error::Cancelled:             return tr("cancelled");
        case Error::SourceChanged:         return tr("it changed during the move, so it was kept");
        }
    }
    if (error == std::errc::read_only_file_system)       return tr("destination is read-only");
    if (error == std::errc::permission_denied
        || error == std::errc::operation_not_permitted)  return tr("permission denied");
    if (error == std::errc::no_space_on_device)          return tr("not enough space");
    if (error == std::errc::no_such_file_or_directory)   return tr("no longer exists");
    if (error == std::errc::filename_too_long)           return tr("name is too long");
    if (error == std::errc::file_exists)                 return tr("already exists");
    if (error == std::errc::io_error)                    return tr("read or write error");
    QString text = QString::fromStdString(error.message());
    if (!text.isEmpty())
        text[0] = text[0].toLower();
    return text;
}

void FileOperation::pause()
{
    if (state_ != State::Preparing && state_ != State::Running)
        return;
    control_->pause();
    setState(State::Paused);
}

void FileOperation::resume()
{
    if (state_ != State::Paused)
        return;
    control_->resume();
    lastSampleMs_ = clock_.elapsed();
    lastSampleBytes_ = bytesDone_;
    setState(State::Running);
}

void FileOperation::cancel()
{
    if (state_ == State::Queued) {
        setState(State::Cancelled);
        emit finished();
        return;
    }
    if (isActive())
        control_->cancel();  // the worker stops at its next chunk and reports
}

void FileOperation::answerConflict(transfer::Resolution resolution, bool applyToAll)
{
    control_->answer({resolution, applyToAll});
}

void FileOperation::start(const TrashFunction& trash, bool askConflicts)
{
    setState(State::Preparing);
    clock_.start();

    const transfer::Operation op =
        kind_ == Kind::Move ? transfer::Operation::Move : transfer::Operation::Copy;
    const std::filesystem::path destination = toPath(destination_);
    std::shared_ptr<transfer::Control> control = control_;
    std::vector<transfer::Item> items = items_;
    FileOperation* self = this;  // outlives the thread: ~FileOperation waits

    thread_ = QThread::create([=] {
        using Clock = std::chrono::steady_clock;
        Clock::time_point lastReport{};
        transfer::Progress last;
        bool first = true;

        transfer::Hooks hooks;
        hooks.progress = [&](const transfer::Progress& p) {
            const Clock::time_point now = Clock::now();
            // Step changes always go through; byte counts ten times a second.
            const bool step = first || p.preparing != last.preparing || p.itemsDone != last.itemsDone
                              || p.currentName != last.currentName;
            if (!step && now - lastReport < std::chrono::milliseconds(100))
                return;
            first = false;
            last = p;
            lastReport = now;
            QMetaObject::invokeMethod(self, [self, p] { self->applyProgress(p); },
                                      Qt::QueuedConnection);
        };
        if (askConflicts) {
            hooks.conflict = [self, control](const transfer::ConflictInfo& info) {
                const Conflict conflict{fromPath(info.source), fromPath(info.destination),
                                        int(info.remaining)};
                QMetaObject::invokeMethod(self, [self, conflict] {
                    emit self->conflictRequested(conflict);
                }, Qt::QueuedConnection);
                return control->waitForAnswer().value_or(
                    transfer::ConflictAnswer{transfer::Resolution::Cancel, false});
            };
        }
        if (trash) {
            hooks.trash = [trash](const std::filesystem::path& path, std::error_code& ec) {
                const bool ok = trash(fromPath(path));
                if (!ok)
                    ec = transfer::Error::TrashFailed;
                return ok;
            };
        }

        const transfer::Result result = transfer::run(op, items, destination, *control, hooks);
        QMetaObject::invokeMethod(self, [self, last, result] {
            self->applyProgress(last);
            self->applyResult(result);
        }, Qt::QueuedConnection);
    });
    thread_->setObjectName(QStringLiteral("FileOperation"));
    thread_->start();
}

void FileOperation::applyProgress(const transfer::Progress& p)
{
    if (isFinished())
        return;
    bytesDone_ = qint64(p.bytesDone);
    bytesTotal_ = qint64(p.bytesTotal);
    itemsDone_ = int(p.itemsDone);
    currentFile_ = QString::fromStdString(p.currentName);

    if (state_ != State::Paused) {
        if (p.preparing) {
            state_ = State::Preparing;
        } else {
            if (state_ == State::Preparing) {
                lastSampleMs_ = clock_.elapsed();
                lastSampleBytes_ = bytesDone_;
            }
            state_ = State::Running;
            const qint64 now = clock_.elapsed();
            const qint64 dt = now - lastSampleMs_;
            if (dt >= 500) {
                const double instant = double(bytesDone_ - lastSampleBytes_) * 1000.0 / double(dt);
                speed_ = speed_ <= 0 ? instant : 0.7 * speed_ + 0.3 * instant;
                lastSampleMs_ = now;
                lastSampleBytes_ = bytesDone_;
            }
        }
    }
    emit changed();
}

void FileOperation::applyResult(const transfer::Result& result)
{
    if (thread_) {
        thread_->wait();  // its last step was posting this call
        delete thread_;
        thread_ = nullptr;
    }

    itemsCompleted_ = int(result.itemsCompleted);
    itemsSkipped_ = int(result.itemsSkipped);
    failures_.clear();
    failedItems_.clear();
    for (const transfer::Failure& f : result.failures) {
        failures_.append({fromPath(f.source), fromPath(f.relative), reasonText(f.error)});
        failedItems_.push_back({f.source, f.relative});
    }

    if (result.cancelled)
        state_ = State::Cancelled;
    else if (!failures_.isEmpty())
        state_ = State::Failed;
    else
        state_ = State::Completed;
    emit changed();
    emit finished();
}

void FileOperation::setState(State state)
{
    if (state_ == state)
        return;
    state_ = state;
    emit changed();
}

// --- FileOperationQueue -----------------------------------------------------

FileOperationQueue::FileOperationQueue(QObject* parent)
    : QObject(parent),
      trash_([](const QString& path) { return QFile::moveToTrash(path); })
{
    qRegisterMetaType<FileOperation::Conflict>();
}

FileOperationQueue::~FileOperationQueue()
{
    // Stop everything first; each job then waits for its thread as it is
    // deleted with this object. A file being copied is removed, not left
    // half-written.
    for (FileOperation* op : std::as_const(operations_))
        op->control_->cancel();
}

FileOperation* FileOperationQueue::enqueue(FileOperation::Kind kind, const QStringList& sources,
                                           const QString& destination)
{
    std::vector<std::filesystem::path> paths;
    for (const QString& source : sources)
        paths.push_back(toPath(source));
    return add(new FileOperation(kind, transfer::itemsFor(paths), destination, this));
}

FileOperation* FileOperationQueue::retryFailed(FileOperation* failed, const QString& destination)
{
    if (!failed || !operations_.contains(failed) || !failed->isFinished()
        || failed->failedItems_.empty())
        return nullptr;
    auto* retry = new FileOperation(failed->kind(), failed->failedItems_,
                                    destination.isEmpty() ? failed->destination() : destination,
                                    this);
    dismiss(failed);
    return add(retry);
}

void FileOperationQueue::dismiss(FileOperation* operation)
{
    if (!operation || !operations_.contains(operation) || operation->isActive())
        return;
    if (operation->state() == FileOperation::State::Queued)
        operation->cancel();
    operations_.removeOne(operation);
    emit operationRemoved(operation);
    operation->deleteLater();
}

FileOperation* FileOperationQueue::current() const
{
    for (FileOperation* op : operations_)
        if (op->isActive())
            return op;
    return nullptr;
}

void FileOperationQueue::setTrashFunction(std::function<bool(const QString& path)> trash)
{
    trash_ = std::move(trash);
}

FileOperation* FileOperationQueue::add(FileOperation* operation)
{
    connect(operation, &FileOperation::changed, this,
            [this, operation] { emit operationChanged(operation); });
    connect(operation, &FileOperation::conflictRequested, this,
            [this, operation](const FileOperation::Conflict& conflict) {
                emit conflictRequested(operation, conflict);
            });
    connect(operation, &FileOperation::finished, this, [this, operation] {
        emit operationFinished(operation);
        startNext();
    });
    operations_.append(operation);
    emit operationAdded(operation);
    startNext();
    return operation;
}

void FileOperationQueue::startNext()
{
    if (isBusy())
        return;
    for (FileOperation* op : std::as_const(operations_)) {
        if (op->state() == FileOperation::State::Queued) {
            // Without anyone to answer, a conflict is skipped (never replaced).
            const bool ask = isSignalConnected(
                QMetaMethod::fromSignal(&FileOperationQueue::conflictRequested));
            op->start(trash_, ask);
            return;
        }
    }
}
