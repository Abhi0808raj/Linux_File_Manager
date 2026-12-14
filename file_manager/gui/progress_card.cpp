#include "gui/progress_card.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

ProgressCard::ProgressCard(QWidget* parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("progressCard"));
    setFixedWidth(WorkspaceLayout::kProgressCardWidth);
    const Theme& theme = Theme::instance();

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(theme.space(16), theme.space(12), theme.space(8), theme.space(16));
    layout->setSpacing(theme.space(8));

    auto* header = new QHBoxLayout;
    header->setSpacing(theme.space(4));
    title_ = new QLabel(this);
    title_->setObjectName(QStringLiteral("progressTitle"));
    title_->setProperty("textStyle", QStringLiteral("label"));
    title_->setWordWrap(true);
    header->addWidget(title_, 1);
    pause_ = makeButton(QStringLiteral("pause"), tr("Pause"));
    resume_ = makeButton(QStringLiteral("play"), tr("Resume"));
    cancel_ = makeButton(QStringLiteral("close"), tr("Cancel"));
    dismiss_ = makeButton(QStringLiteral("close"), tr("Dismiss"));
    for (QToolButton* b : {pause_, resume_, cancel_, dismiss_})
        header->addWidget(b);
    connect(pause_, &QToolButton::clicked, this, &ProgressCard::pauseRequested);
    connect(resume_, &QToolButton::clicked, this, &ProgressCard::resumeRequested);
    connect(cancel_, &QToolButton::clicked, this, &ProgressCard::cancelRequested);
    connect(dismiss_, &QToolButton::clicked, this, &ProgressCard::dismissRequested);
    layout->addLayout(header);

    // Body: track and detail, 8 px in from the right like the design.
    auto* body = new QVBoxLayout;
    body->setContentsMargins(0, 0, theme.space(8), 0);
    body->setSpacing(theme.space(8));
    track_ = new QProgressBar(this);
    track_->setObjectName(QStringLiteral("progressTrack"));
    track_->setTextVisible(false);
    track_->setFixedHeight(WorkspaceLayout::kProgressTrackHeight);
    body->addWidget(track_);
    detail_ = new QLabel(this);
    detail_->setObjectName(QStringLiteral("progressDetail"));
    detail_->setProperty("textStyle", QStringLiteral("caption"));
    detail_->setWordWrap(true);
    body->addWidget(detail_);
    layout->addLayout(body);

    setState(State::Preparing);
}

QToolButton* ProgressCard::makeButton(const QString& icon, const QString& name)
{
    auto* button = new QToolButton(this);
    button->setObjectName(QStringLiteral("progress") + name);
    button->setProperty("variant", QStringLiteral("icon"));
    button->setProperty("size", QStringLiteral("small"));
    button->setIcon(Theme::icon(icon));
    button->setIconSize(QSize(WorkspaceLayout::kNavIconSize, WorkspaceLayout::kNavIconSize));
    button->setFixedSize(Theme::instance().space(32), Theme::instance().space(32));
    button->setAutoRaise(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setToolTip(name);
    button->setAccessibleName(name);
    return button;
}

void ProgressCard::setState(State state)
{
    state_ = state;
    pause_->setVisible(state == State::Running);
    resume_->setVisible(state == State::Paused);
    cancel_->setVisible(state != State::Complete);
    dismiss_->setVisible(state == State::Complete);

    static const char* names[] = {"preparing", "running", "paused", "complete"};
    track_->setProperty("state", QString::fromLatin1(names[int(state)]));
    track_->style()->unpolish(track_);
    track_->style()->polish(track_);
    updateTrack();
}

void ProgressCard::setTitle(const QString& title)
{
    title_->setText(title);
    track_->setAccessibleName(title);
}

void ProgressCard::setDetail(const QString& detail)
{
    detail_->setText(detail);
    track_->setAccessibleDescription(detail);
}

void ProgressCard::setPercent(int percent)
{
    percent_ = qBound(0, percent, 100);
    updateTrack();
}

QString ProgressCard::title() const
{
    return title_->text();
}

QString ProgressCard::detail() const
{
    return detail_->text();
}

void ProgressCard::updateTrack()
{
    if (state_ == State::Preparing) {
        track_->setRange(0, 0);  // indeterminate
        return;
    }
    track_->setRange(0, 100);
    track_->setValue(state_ == State::Complete ? 100 : percent_);
}
