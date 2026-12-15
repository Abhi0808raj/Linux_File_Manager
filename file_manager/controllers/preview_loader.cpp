#include "controllers/preview_loader.hpp"

#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImageReader>
#include <QMimeDatabase>
#include <QThreadPool>
#include <QtConcurrent/QtConcurrentRun>

#include <utility>

namespace {

// Never deleted, on purpose: ~QThreadPool waits for every read, so a read stuck
// on a dead share would hang quit. Trade-off: reads still running at exit are
// cut off by the OS (they only read, so nothing is lost), and the pool's few
// idle threads are not joined. Not the global pool, which QCoreApplication waits for.
QThreadPool* pool()
{
    static QThreadPool* const instance = [] {
        auto* p = new QThreadPool;
        p->setMaxThreadCount(PreviewLoader::kMaxReads);
        return p;
    }();
    return instance;
}

// Runs on a worker thread.
PreviewContent readFile(const QString& path)
{
    PreviewContent content;
    content.path = path;
    const QFileInfo info(path);
    preview::Item item;
    item.regularFile = info.isFile();
    // Mime detection may read the file, so it is skipped for pipes and devices.
    QByteArray mime;
    if (item.regularFile) {
        const QMimeType type = QMimeDatabase().mimeTypeForFile(info);
        mime = type.name().toUtf8();
        item.textLike = type.inherits(QStringLiteral("text/plain"));
    }
    item.mime = std::string_view(mime.constData(), size_t(mime.size()));
    item.size = quint64(qMax<qint64>(info.size(), 0));
    const preview::Plan plan = preview::plan(item);

    if (plan.kind == preview::Kind::Image) {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        const QSize size = reader.size();
        if (size.width() > preview::kImageSide || size.height() > preview::kImageSide)
            reader.setScaledSize(size.scaled(preview::kImageSide, preview::kImageSide,
                                             Qt::KeepAspectRatio));
        content.image = reader.read();
        if (!content.image.isNull())
            content.kind = preview::Kind::Image;
    } else if (plan.kind == preview::Kind::Text) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly)) {
            const QByteArray bytes = file.read(qint64(plan.readBytes));
            const std::string_view sample(bytes.constData(), size_t(bytes.size()));
            if (preview::looksLikeText(sample)) {
                content.text = QString::fromUtf8(bytes.constData(),
                                                 qsizetype(preview::utf8CompleteLength(sample)));
                content.kind = preview::Kind::Text;
            }
        }
    }
    return content;
}

} // namespace

PreviewLoader::PreviewLoader(QObject* parent, ReadFn read)
    : QObject(parent), read_(read ? std::move(read) : ReadFn(readFile))
{
}

void PreviewLoader::load(const QString& path)
{
    next_ = path;
    ++generation_;
    startNext();
}

void PreviewLoader::cancel()
{
    next_.clear();
    ++generation_;
}

void PreviewLoader::startNext()
{
    // Stuck reads keep their slot, so at most kMaxReads pile up; past that the newest request waits for a free slot.
    if (next_.isEmpty() || running_ >= kMaxReads)
        return;
    ++running_;
    auto* watcher = new QFutureWatcher<PreviewContent>(this);
    connect(watcher, &QFutureWatcher<PreviewContent>::finished, this,
            [this, watcher, generation = generation_] {
                --running_;
                if (generation == generation_)
                    emit loaded(watcher->result());
                watcher->deleteLater();
                startNext();
            });
    watcher->setFuture(QtConcurrent::run(pool(), read_, std::exchange(next_, QString())));
}
