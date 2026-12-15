#include "controllers/folder_item_counter.hpp"

#include <QDirIterator>
#include <QThreadPool>
#include <QtConcurrent/QtConcurrentRun>

namespace {

// How long closing waits for running counts before leaving a hung one behind.
constexpr int kExitWaitMs = 300;

// Runs on a worker thread.
int countEntries(const QString& path, QDir::Filters filters)
{
    if (!QDir(path).isReadable())
        return folder_counts::kUnreadable;
    int n = 0;
    for (QDirIterator it(path, filters | QDir::NoDotAndDotDot); it.hasNext(); it.next())
        ++n;
    return n;
}

} // namespace

FolderItemCounter::FolderItemCounter(QObject* parent)
    : QObject(parent), pool_(new QThreadPool)
{
    pool_->setMaxThreadCount(folder_counts::kMaxRunning);
    clock_.start();
    retry_.setSingleShot(true);
    retry_.setInterval(int(folder_counts::kSlowMs));
    connect(&retry_, &QTimer::timeout, this, &FolderItemCounter::startQueued);
}

FolderItemCounter::~FolderItemCounter()
{
    // A count stuck on a dead network share cannot be interrupted. Its thread
    // only touches its own copies, so the pool is leaked and exit ends it.
    if (pool_->waitForDone(kExitWaitMs))
        delete pool_;
}

int FolderItemCounter::count(const QString& path)
{
    const int n = tracker_.request(path.toStdString());
    startQueued();
    return n < 0 ? -1 : n;
}

void FolderItemCounter::setFolder(const QString& folder)
{
    tracker_.setFolder(folder.toStdString());
}

void FolderItemCounter::setFilters(QDir::Filters filters)
{
    if (filters == filters_)
        return;
    filters_ = filters;
    tracker_.clear();
}

void FolderItemCounter::invalidate(const QString& path)
{
    tracker_.invalidate(path.toStdString());
}

void FolderItemCounter::clear()
{
    tracker_.clear();
}

void FolderItemCounter::startQueued()
{
    for (const std::string& key : tracker_.take(clock_.elapsed())) {
        // The continuation runs on this object's thread, and not at all once it is gone.
        QtConcurrent::run(pool_, countEntries, QString::fromStdString(key), filters_)
            .then(this, [this, key](int n) {
                if (tracker_.finish(key, n))
                    emit counted(QString::fromStdString(key));
                startQueued();
            });
    }
    if (tracker_.waiting() && !retry_.isActive())
        retry_.start();
}
