#pragma once

#include <QImage>
#include <QObject>
#include <QString>

#include <functional>

#include "core/preview_rules.hpp"

// What the preview pane shows for one file. kind is Icon when the file is
// not an image or text, is too big, or could not be read.
struct PreviewContent {
    QString path;
    preview::Kind kind = preview::Kind::Icon;
    QImage image;  // Kind::Image, at most preview::kImageSide on its longer side
    QString text;  // Kind::Text, the first preview::kTextBytes
};

// Reads and decodes previews on worker threads, so a slow disk or network
// share never freezes the window. Only the newest request is answered. Each
// request starts at once, beside older reads, so one read stuck on a dead
// share does not hold back the next selection.
class PreviewLoader : public QObject {
    Q_OBJECT

public:
    using ReadFn = std::function<PreviewContent(const QString& path)>;

    // Reads in flight per loader, stuck or not; also the shared pool's thread cap.
    static constexpr int kMaxReads = 4;

    // read replaces the real file read; tests use it to simulate a stuck read.
    explicit PreviewLoader(QObject* parent = nullptr, ReadFn read = {});

    // Starts loading path; an older request that has not answered never will.
    void load(const QString& path);
    // Forgets every request: nothing is answered until the next load().
    void cancel();

signals:
    void loaded(const PreviewContent& content);

private:
    void startNext();

    ReadFn read_;
    QString next_;          // waiting for a free slot: all kMaxReads reads are running
    int running_ = 0;
    quint64 generation_ = 0; // bumped by every load() and cancel(); older answers are dropped
};
