#include "gui/preview_pane.hpp"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMimeDatabase>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QtMath>

#include "core/preview_rules.hpp"
#include "gui/file_format.hpp"
#include "gui/settings/settings_ui.hpp"
#include "gui/theme.hpp"

namespace {

constexpr int kImageHeight = 240;  // the picture's height in the design
constexpr int kMinimumWidth = 200;

QLabel* makeLabel(const QString& style, QWidget* parent)
{
    auto* label = new QLabel(parent);
    label->setProperty("textStyle", style);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setWordWrap(true);
    return label;
}

// Whether the loader should have shown a picture or text for info, so an
// icon answer means the decode failed rather than "this type has no preview".
// Mime by extension only: no disk access on the GUI thread.
bool expectsPreview(const QFileInfo& info)
{
    static const QMimeDatabase db;
    const QMimeType type = db.mimeTypeForFile(info.fileName(), QMimeDatabase::MatchExtension);
    const QByteArray mime = type.name().toUtf8();
    preview::Item item;
    item.regularFile = info.isFile();
    item.mime = std::string_view(mime.constData(), size_t(mime.size()));
    item.textLike = type.inherits(QStringLiteral("text/plain"));
    item.size = quint64(qMax<qint64>(info.size(), 0));
    return preview::plan(item).kind != preview::Kind::Icon;
}

} // namespace

PreviewPane::PreviewPane(QWidget* parent)
    : QWidget(parent), loader_(new PreviewLoader(this))
{
    setObjectName(QStringLiteral("previewPane"));
    setMinimumWidth(kMinimumWidth);
    const Theme& theme = Theme::instance();

    layout_ = new QVBoxLayout(this);
    layout_->setContentsMargins(theme.space(16), 0, 0, 0);
    layout_->setSpacing(0);

    // FM / Preview card: surface-container, radius large, 20 px padding, 12 px between items.
    auto* card = new QFrame(this);
    card->setProperty("role", QStringLiteral("card"));
    auto* inner = new QVBoxLayout(card);
    inner->setContentsMargins(theme.space(20), theme.space(20), theme.space(20), theme.space(20));
    inner->setSpacing(theme.space(12));

    title_ = makeLabel(QStringLiteral("subtitle"), card);
    inner->addWidget(title_);
    badge_ = SettingsUi::makeBadge(QString(), card);
    inner->addWidget(badge_, 0, Qt::AlignLeft);

    // The host preview surface: a picture or the start of a text file.
    image_ = new QLabel(card);
    image_->setObjectName(QStringLiteral("previewSurface"));
    image_->setAlignment(Qt::AlignCenter);
    image_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);  // the pixmap never widens the pane
    image_->installEventFilter(this);  // rescale the picture when the pane is resized
    inner->addWidget(image_);
    text_ = new QPlainTextEdit(card);
    text_->setObjectName(QStringLiteral("previewText"));
    text_->setReadOnly(true);
    text_->setFrameShape(QFrame::NoFrame);
    text_->document()->setDocumentMargin(0);
    inner->addWidget(text_, 1);

    body_ = makeLabel(QStringLiteral("body"), card);
    inner->addWidget(body_);
    caption_ = makeLabel(QStringLiteral("caption"), card);
    inner->addWidget(caption_);

    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(theme.space(8));
    open_ = SettingsUi::makeButton(QString(), QStringLiteral("outlined"), card);
    properties_ = SettingsUi::makeButton(tr("Properties"), QStringLiteral("outlined"), card);
    openWith_ = SettingsUi::makeButton(tr("Open With…"), QStringLiteral("text"), card);
    for (QPushButton* button : {open_, properties_, openWith_})
        buttons->addWidget(button);
    buttons->addStretch(1);
    inner->addLayout(buttons);

    layout_->addWidget(card);
    layout_->addStretch(1);

    connect(open_, &QPushButton::clicked, this, &PreviewPane::openRequested);
    connect(properties_, &QPushButton::clicked, this, &PreviewPane::propertiesRequested);
    connect(openWith_, &QPushButton::clicked, this, &PreviewPane::openWithRequested);
    connect(loader_, &PreviewLoader::loaded, this, &PreviewPane::showContent);
    setSelection({});
}

void PreviewPane::setSelection(const QFileInfoList& items)
{
    picture_ = QImage();
    image_->clear();
    text_->clear();
    for (QWidget* widget : std::initializer_list<QWidget*>{badge_, image_, text_, body_, caption_,
                                                          open_, properties_, openWith_})
        widget->hide();
    // Text fills the pane's height; everything else sits at the top.
    layout_->setStretch(0, 0);
    layout_->setStretch(1, 1);
    info_ = items.size() == 1 ? items.first() : QFileInfo();

    if (items.size() != 1) {
        loader_->cancel();
        if (items.isEmpty()) {
            showState(tr("Nothing selected"), tr("Select a file to see its preview and details."));
            return;
        }
        int files = 0;
        int folders = 0;
        qint64 bytes = 0;
        for (const QFileInfo& info : items) {
            if (info.isDir()) {
                ++folders;
            } else {
                ++files;
                bytes += info.size();
            }
        }
        // shortcut: no Properties button, FileActions::onProperties handles one item only.
        showState(tr("%n items selected", "", int(items.size())),
                  tr("%1. Individual previews are hidden.")
                      .arg(FileFormat::selectionSummary(files, folders, bytes)));
        return;
    }

    // QFileInfo from the file list's model is already filled in: no disk access here.
    title_->setText(info_.fileName().isEmpty() ? info_.filePath() : info_.fileName());
    badge_->setText(info_.isDir() ? FileFormat::kind(info_)
                                  : FileFormat::kind(info_) + QStringLiteral(" · ")
                                        + FileFormat::size(info_.size()));
    badge_->show();
    caption_->setText(tr("Modified %1").arg(FileFormat::modified(info_.lastModified())));
    caption_->show();
    if (info_.isDir()) {
        loader_->cancel();
        return;
    }
    loader_->load(info_.filePath());
}

void PreviewPane::showState(const QString& title, const QString& description)
{
    title_->setText(title);
    body_->setText(description);
    body_->show();
}

void PreviewPane::showContent(const PreviewContent& content)
{
    if (content.path != info_.filePath()) return;
    const QString details = FileFormat::kind(info_) + QStringLiteral(" · ")
                            + FileFormat::size(info_.size());
    const QString modified = tr("Modified %1").arg(FileFormat::modified(info_.lastModified()));

    if (content.kind == preview::Kind::Text) {
        text_->setPlainText(content.text);
        text_->show();
        layout_->setStretch(0, 1);
        layout_->setStretch(1, 0);
        open_->setText(tr("Open"));
        open_->show();
        return;
    }

    if (content.kind == preview::Kind::Image && !content.image.isNull()) {
        picture_ = content.image;
        badge_->hide();
        // shortcut: the decoded size, which the loader caps at preview::kImageSide;
        // show the file's own size once PreviewContent carries it.
        caption_->setText(tr("%1 × %2 · %3").arg(picture_.width()).arg(picture_.height()).arg(details)
                          + QLatin1Char('\n') + modified);
        image_->setFixedHeight(kImageHeight);
        image_->show();
        showImage();
        open_->setText(tr("Open image"));
        open_->show();
        properties_->show();
        return;
    }

    // An icon answer: no preview for this type, or the picture or text could not be read.
    const QString name = title_->text();
    if (content.kind == preview::Kind::Image || expectsPreview(info_))
        showState(tr("Preview failed"),
                  tr("The file could not be decoded. You can still open it in another app."));
    else
        showState(tr("No preview available"), tr("This file type cannot be previewed."));
    badge_->hide();
    caption_->setText(name + QStringLiteral(" · ") + details + QLatin1Char('\n') + modified);
    openWith_->show();
}

void PreviewPane::showImage()
{
    if (picture_.isNull() || image_->width() <= 0) return;
    const qreal ratio = devicePixelRatioF();
    // Fit the card's width and the design's height; never enlarge a small picture.
    const QSize target = picture_.size()
                             .scaled(QSize(image_->width(), kImageHeight) * ratio, Qt::KeepAspectRatio)
                             .boundedTo(picture_.size());
    QPixmap pixmap = QPixmap::fromImage(picture_.scaled(target, Qt::KeepAspectRatio,
                                                        Qt::SmoothTransformation));
    pixmap.setDevicePixelRatio(ratio);
    image_->setPixmap(pixmap);
    image_->setFixedHeight(qCeil(target.height() / ratio));
}

bool PreviewPane::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == image_ && event->type() == QEvent::Resize)
        showImage();
    return QWidget::eventFilter(watched, event);
}
