#include "gui/preview_pane.hpp"

#include <QEvent>
#include <QFontDatabase>
#include <QFormLayout>
#include <QLabel>
#include <QMimeDatabase>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <utility>

#include "gui/file_format.hpp"
#include "gui/icon_widget.hpp"
#include "gui/theme.hpp"

namespace {

constexpr int kIconSize = 64;      // the large icon when there is no picture or text
constexpr int kMinimumWidth = 200;

// Same rule as the file list's row icons (FileRowDelegate).
QString iconName(const QFileInfo& info)
{
    if (info.isDir()) return QStringLiteral("folder");
    static const QMimeDatabase db;
    const QString mime = db.mimeTypeForFile(info.fileName(), QMimeDatabase::MatchExtension).name();
    return mime.startsWith(QStringLiteral("image/")) ? QStringLiteral("pictures")
                                                     : QStringLiteral("document");
}

QLabel* makeLabel(const QString& style, QWidget* parent)
{
    auto* label = new QLabel(parent);
    label->setProperty("textStyle", style);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

} // namespace

PreviewPane::PreviewPane(QWidget* parent)
    : QWidget(parent), loader_(new PreviewLoader(this))
{
    setObjectName(QStringLiteral("previewPane"));
    setMinimumWidth(kMinimumWidth);
    const Theme& theme = Theme::instance();

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(theme.space(16), 0, 0, 0);
    layout->setSpacing(theme.space(12));

    surface_ = new QStackedWidget(this);
    surface_->setObjectName(QStringLiteral("previewSurface"));
    auto* iconPage = new QWidget(surface_);
    auto* iconLayout = new QVBoxLayout(iconPage);
    icon_ = new IconWidget(QIcon(), kIconSize, iconPage);
    iconLayout->addWidget(icon_, 0, Qt::AlignCenter);
    image_ = new QLabel(surface_);
    image_->setAlignment(Qt::AlignCenter);
    image_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);  // the pixmap never widens the pane
    image_->installEventFilter(this);  // rescale the picture when the pane is resized
    text_ = new QPlainTextEdit(surface_);
    text_->setReadOnly(true);
    text_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    surface_->addWidget(iconPage);
    surface_->addWidget(image_);
    surface_->addWidget(text_);
    layout->addWidget(surface_, 1);

    title_ = makeLabel(QStringLiteral("subtitle"), this);
    title_->setWordWrap(true);
    layout->addWidget(title_);

    details_ = new QWidget(this);
    auto* form = new QFormLayout(details_);
    form->setContentsMargins(0, 0, 0, 0);
    kind_ = makeLabel(QStringLiteral("body"), details_);
    size_ = makeLabel(QStringLiteral("body"), details_);
    modified_ = makeLabel(QStringLiteral("body"), details_);
    for (auto [name, value] : {std::pair{tr("Kind"), kind_}, {tr("Size"), size_},
                               {tr("Modified"), modified_}}) {
        QLabel* label = makeLabel(QStringLiteral("caption"), details_);
        label->setText(name);
        form->addRow(label, value);
    }
    layout->addWidget(details_);

    connect(loader_, &PreviewLoader::loaded, this, &PreviewPane::showContent);
    setSelection({});
}

void PreviewPane::setSelection(const QFileInfoList& items)
{
    picture_ = QImage();
    image_->clear();
    text_->clear();
    surface_->setCurrentIndex(0);
    if (items.size() != 1) {
        loader_->cancel();
        icon_->setVisible(false);
        details_->setVisible(false);
        if (items.isEmpty()) {
            title_->setText(tr("Select an item to preview it."));
        } else {
            qint64 bytes = 0;
            for (const QFileInfo& info : items)
                if (!info.isDir()) bytes += info.size();
            title_->setText(bytes > 0 ? tr("%n items selected · %1", "", int(items.size()))
                                            .arg(FileFormat::size(bytes))
                                      : tr("%n items selected", "", int(items.size())));
        }
        return;
    }

    // QFileInfo from the file list's model is already filled in: no disk access here.
    const QFileInfo& info = items.first();
    icon_->setIcon(Theme::icon(iconName(info)));
    icon_->setVisible(true);
    title_->setText(info.fileName().isEmpty() ? info.filePath() : info.fileName());
    kind_->setText(FileFormat::kind(info));
    size_->setText(info.isDir() ? QStringLiteral("—") : FileFormat::size(info.size()));
    modified_->setText(FileFormat::modified(info.lastModified()));
    details_->setVisible(true);
    loader_->load(info.filePath());
}

void PreviewPane::showContent(const PreviewContent& content)
{
    switch (content.kind) {
    case preview::Kind::Icon:
        break;
    case preview::Kind::Image:
        picture_ = content.image;
        showImage();
        surface_->setCurrentWidget(image_);
        break;
    case preview::Kind::Text:
        text_->setPlainText(content.text);
        surface_->setCurrentWidget(text_);
        break;
    }
}

void PreviewPane::showImage()
{
    if (picture_.isNull()) return;
    const qreal ratio = devicePixelRatioF();
    QSize target = image_->size() * ratio;
    // Never enlarge a small picture past its own pixels.
    target = target.boundedTo(picture_.size());
    QPixmap pixmap = QPixmap::fromImage(picture_.scaled(target, Qt::KeepAspectRatio,
                                                        Qt::SmoothTransformation));
    pixmap.setDevicePixelRatio(ratio);
    image_->setPixmap(pixmap);
}

bool PreviewPane::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == image_ && event->type() == QEvent::Resize)
        showImage();
    return QWidget::eventFilter(watched, event);
}
