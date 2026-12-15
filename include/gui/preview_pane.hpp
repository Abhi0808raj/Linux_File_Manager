#pragma once

#include <QFileInfo>
#include <QImage>
#include <QWidget>

#include "controllers/preview_loader.hpp"

class IconWidget;
class QLabel;
class QPlainTextEdit;
class QStackedWidget;

/**
 * The preview pane beside the file list (Settings > Appearance > "Show
 * preview pane"). For one selected item it shows a picture, the start of a
 * text file or a large icon, then name, kind, size and modified; for none
 * or several, a short summary.
 *
 * The top area is the host preview surface (design-system "Workspace and
 * plugin rules"), so plugin previews can be shown there later.
 * PreviewLoader reads and decodes off the GUI thread.
 */
class PreviewPane : public QWidget {
    Q_OBJECT

public:
    explicit PreviewPane(QWidget* parent = nullptr);

    /// Shows items. An empty list stops any preview being read.
    void setSelection(const QFileInfoList& items);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void showContent(const PreviewContent& content);
    void showImage();

    PreviewLoader*  loader_   = nullptr;
    QStackedWidget* surface_  = nullptr;  // icon, image or text
    IconWidget*     icon_     = nullptr;
    QLabel*         image_    = nullptr;
    QPlainTextEdit* text_     = nullptr;
    QLabel*         title_    = nullptr;
    QWidget*        details_  = nullptr;  // kind, size, modified
    QLabel*         kind_     = nullptr;
    QLabel*         size_     = nullptr;
    QLabel*         modified_ = nullptr;
    QImage          picture_;             // decoded, rescaled to the pane on resize
};
