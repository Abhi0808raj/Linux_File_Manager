#include "gui/conflict_dialog.hpp"

#include <QCheckBox>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "gui/file_format.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

QString lowerFirst(QString text)
{
    if (!text.isEmpty())
        text[0] = text[0].toLower();
    return text;
}

// "Incoming file" / "Existing file" card: size, modified, folder.
QFrame* comparisonCard(const QString& heading, const QFileInfo& info, const QString& where,
                       QWidget* parent)
{
    const Theme& theme = Theme::instance();
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("comparisonCard"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(theme.space(16), theme.space(16), theme.space(16), theme.space(16));
    layout->setSpacing(theme.space(4));

    auto* title = new QLabel(heading, card);
    title->setProperty("textStyle", QStringLiteral("label"));
    layout->addWidget(title);

    const QString amount = info.isDir() ? FileFormat::kind(info) : FileFormat::size(info.size());
    const QString modified =
        ConflictDialog::tr("Modified %1").arg(lowerFirst(FileFormat::modified(info.lastModified())));
    auto* details = new QLabel(QStringList{amount, modified, where}.join(QLatin1Char('\n')), card);
    details->setProperty("textStyle", QStringLiteral("body"));
    details->setObjectName(heading);
    layout->addWidget(details);
    layout->addStretch(1);
    return card;
}

} // namespace

ConflictDialog::ConflictDialog(const QString& incoming, const QString& existing, int remaining,
                               QWidget* parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("conflictDialog"));
    setModal(true);
    const Theme& theme = Theme::instance();
    const QFileInfo in(incoming);
    const QFileInfo out(existing);
    const bool folder = out.isDir();
    const QString name = out.fileName();
    const QString folderName = FileFormat::folderName(out.absolutePath());

    setWindowTitle(folder ? tr("Folder already exists") : tr("File already exists"));
    setFixedWidth(WorkspaceLayout::kDialogWidth);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(theme.space(24), theme.space(24), theme.space(24), theme.space(24));
    layout->setSpacing(theme.space(16));

    // Heading
    auto* heading = new QVBoxLayout;
    heading->setSpacing(theme.space(8));
    auto* title = new QLabel(folder ? tr("A folder named %1 already exists").arg(name)
                                    : tr("A file named %1 already exists").arg(name), this);
    title->setObjectName(QStringLiteral("conflictTitle"));
    title->setProperty("textStyle", QStringLiteral("title"));
    title->setWordWrap(true);
    heading->addWidget(title);
    auto* body = new QLabel(folder ? tr("Choose which folder to keep in %1.").arg(folderName)
                                   : tr("Choose which file to keep in %1.").arg(folderName), this);
    body->setProperty("textStyle", QStringLiteral("body"));
    body->setWordWrap(true);
    heading->addWidget(body);
    layout->addLayout(heading);

    // Comparison
    auto* comparison = new QHBoxLayout;
    comparison->setSpacing(theme.space(12));
    comparison->addWidget(comparisonCard(folder ? tr("Incoming folder") : tr("Incoming file"), in,
                                         tr("From %1").arg(FileFormat::folderName(in.absolutePath())),
                                         this), 1);
    comparison->addWidget(comparisonCard(folder ? tr("Existing folder") : tr("Existing file"), out,
                                         tr("In %1").arg(folderName), this), 1);
    layout->addLayout(comparison);

    // Apply to the remaining conflicts
    applyAll_ = new QCheckBox(remaining == 1 ? tr("Apply to the remaining conflict")
                                             : tr("Apply to the remaining %1 conflicts").arg(remaining),
                              this);
    applyAll_->setObjectName(QStringLiteral("conflictApplyAll"));
    applyAll_->setVisible(remaining > 0);
    layout->addWidget(applyAll_);

    // Actions: right-aligned, confirming action last.
    auto* actions = new QHBoxLayout;
    actions->setSpacing(theme.space(8));
    actions->addStretch(1);
    auto makeButton = [this, actions](const QString& text, const char* variant, const char* id) {
        auto* button = new QPushButton(text, this);
        button->setObjectName(QLatin1String(id));
        if (variant)
            button->setProperty("variant", QLatin1String(variant));
        button->setAutoDefault(false);
        button->setCursor(Qt::PointingHandCursor);
        actions->addWidget(button);
        return button;
    };
    cancel_ = makeButton(tr("Cancel transfer"), "text", "conflictCancel");
    skip_ = makeButton(tr("Skip"), "outlined", "conflictSkip");
    keepBoth_ = makeButton(tr("Keep both"), "outlined", "conflictKeepBoth");
    replace_ = makeButton(tr("Replace"), nullptr, "conflictReplace");
    layout->addLayout(actions);

    connect(cancel_, &QPushButton::clicked, this, [this] { choose(transfer::Resolution::Cancel); });
    connect(skip_, &QPushButton::clicked, this, [this] { choose(transfer::Resolution::Skip); });
    connect(keepBoth_, &QPushButton::clicked, this, [this] { choose(transfer::Resolution::KeepBoth); });
    connect(replace_, &QPushButton::clicked, this, [this] { choose(transfer::Resolution::Replace); });

    // Consequences, never truncated.
    const QString copyName = QFile::decodeName(QByteArray::fromStdString(
        transfer::keepBothName(QFile::encodeName(out.absolutePath()).toStdString(),
                               QFile::encodeName(name).toStdString())
            .filename().string()));
    auto* note = new QLabel(
        folder ? tr("Keep both saves the incoming folder as %1. Replace moves the existing folder to Trash.")
                     .arg(copyName)
               : tr("Keep both saves the incoming file as %1. Replace moves the existing file to Trash.")
                     .arg(copyName),
        this);
    note->setObjectName(QStringLiteral("conflictNote"));
    note->setProperty("textStyle", QStringLiteral("caption"));
    note->setWordWrap(true);
    layout->addWidget(note);

    keepBoth_->setFocus(Qt::OtherFocusReason);
}

bool ConflictDialog::applyToAll() const
{
    return !applyAll_->isHidden() && applyAll_->isChecked();
}

void ConflictDialog::choose(transfer::Resolution resolution)
{
    resolution_ = resolution;
    if (resolution == transfer::Resolution::Cancel)
        reject();
    else
        accept();
}
