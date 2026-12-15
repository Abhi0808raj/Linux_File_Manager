#pragma once

#include <QFileInfo>
#include <QImage>
#include <QWidget>

#include "controllers/preview_loader.hpp"

class QBoxLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;

/**
 * The preview pane beside the file list (Settings > Appearance > "Show
 * preview pane"), drawn as the Figma "FM / Preview" card: the file name,
 * then a picture or the start of a text file with its details and actions.
 * Nothing selected, several items, no preview and a failed decode use the
 * matching "FM / States" card.
 *
 * The picture/text area is the host preview surface (design-system
 * "Workspace and plugin rules"), so plugin previews can be shown there later.
 * PreviewLoader reads and decodes off the GUI thread. The buttons act on the
 * selection the pane shows; MainWindow connects them to the file actions.
 */
class PreviewPane : public QWidget {
    Q_OBJECT

public:
    explicit PreviewPane(QWidget* parent = nullptr);

    /// Shows items. An empty list stops any preview being read.
    void setSelection(const QFileInfoList& items);

signals:
    void openRequested();
    void openWithRequested();
    void propertiesRequested();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void showState(const QString& title, const QString& description);
    void showContent(const PreviewContent& content);
    void showImage();

    PreviewLoader*  loader_     = nullptr;
    QBoxLayout*     layout_     = nullptr;  // the card, then a stretch below it
    QLabel*         title_      = nullptr;  // Subtitle: file name or state
    QLabel*         badge_      = nullptr;  // "Markdown · 24 KB"
    QLabel*         image_      = nullptr;
    QPlainTextEdit* text_       = nullptr;
    QLabel*         body_       = nullptr;  // a state's description
    QLabel*         caption_    = nullptr;  // pixel size, kind, size, modified
    QPushButton*    open_       = nullptr;
    QPushButton*    properties_ = nullptr;
    QPushButton*    openWith_   = nullptr;
    QFileInfo       info_;                  // the one item shown, if any
    QImage          picture_;               // decoded, rescaled to the card on resize
};
