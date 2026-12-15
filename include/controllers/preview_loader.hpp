#pragma once

#include <QFutureWatcher>
#include <QImage>
#include <QObject>
#include <QString>

#include "core/preview_rules.hpp"

// What the preview pane shows for one file. kind is Icon when the file is
// not an image or text, is too big, or could not be read.
struct PreviewContent {
    QString path;
    preview::Kind kind = preview::Kind::Icon;
    QImage image;  // Kind::Image, at most preview::kImageSide on its longer side
    QString text;  // Kind::Text, the first preview::kTextBytes
};

// Reads and decodes previews on a worker thread, so a slow disk or network
// share never freezes the window. Only the newest request is answered: one
// read runs at a time, and requests made meanwhile replace each other.
class PreviewLoader : public QObject {
    Q_OBJECT

public:
    explicit PreviewLoader(QObject* parent = nullptr);

    // Starts loading path; an older request that has not answered never will.
    void load(const QString& path);
    // Forgets every request: nothing is answered until the next load().
    void cancel();

signals:
    void loaded(const PreviewContent& content);

private:
    void startNext();

    QFutureWatcher<PreviewContent> watcher_;
    QString next_;               // waiting for the running read to end
    bool running_ = false;
    bool runningWanted_ = false; // false once a newer request or cancel() came in
};
