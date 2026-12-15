#include "controllers/preview_loader.hpp"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QMimeDatabase>
#include <QtConcurrent/QtConcurrentRun>

#include <utility>

namespace {

// Runs on a worker thread.
PreviewContent read(const QString& path)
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

PreviewLoader::PreviewLoader(QObject* parent) : QObject(parent)
{
    connect(&watcher_, &QFutureWatcher<PreviewContent>::finished, this, [this] {
        running_ = false;
        if (runningWanted_)
            emit loaded(watcher_.result());
        startNext();
    });
}

void PreviewLoader::load(const QString& path)
{
    next_ = path;
    runningWanted_ = false;
    if (!running_)
        startNext();
}

void PreviewLoader::cancel()
{
    next_.clear();
    runningWanted_ = false;
}

void PreviewLoader::startNext()
{
    if (next_.isEmpty())
        return;
    running_ = true;
    runningWanted_ = true;
    watcher_.setFuture(QtConcurrent::run(read, std::exchange(next_, QString())));
}
