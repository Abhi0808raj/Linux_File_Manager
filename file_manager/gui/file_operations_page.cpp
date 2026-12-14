#include "gui/file_operations_page.hpp"

#include <QAction>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

#include "controllers/file_operation_queue.hpp"
#include "gui/operation_text.hpp"
#include "gui/progress_card.hpp"
#include "gui/theme.hpp"

namespace {

constexpr int kMaxFailureLines = 8;

QLabel* makeLabel(const char* name, const char* style, QWidget* parent)
{
    auto* label = new QLabel(parent);
    label->setObjectName(QLatin1String(name));
    label->setProperty("textStyle", QLatin1String(style));
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

QPushButton* makeButton(const QString& text, const char* variant, const char* name, QWidget* parent)
{
    auto* button = new QPushButton(text, parent);
    button->setObjectName(QLatin1String(name));
    button->setProperty("variant", QLatin1String(variant));
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

} // namespace

// One job on the File operations screen. Shows and hides its parts as the
// job moves through its states.
class OperationCard : public QFrame {
public:
    OperationCard(FileOperation* op, FileOperationQueue* queue,
                  const FileOperationsPage::FolderChooser* chooser, QWidget* parent)
        : QFrame(parent), op_(op)
    {
        setObjectName(QStringLiteral("operationCard"));
        const Theme& theme = Theme::instance();
        layout_ = new QVBoxLayout(this);
        layout_->setSpacing(theme.space(12));

        title_ = makeLabel("operationTitle", "subtitle", this);
        route_ = makeLabel("operationRoute", "body", this);
        progress_ = new ProgressCard(this);
        summary_ = makeLabel("operationSummary", "body", this);
        failures_ = makeLabel("operationFailures", "body", this);
        for (QWidget* w : {static_cast<QWidget*>(title_), static_cast<QWidget*>(route_),
                           static_cast<QWidget*>(progress_), static_cast<QWidget*>(summary_),
                           static_cast<QWidget*>(failures_)})
            layout_->addWidget(w);

        auto* actions = new QHBoxLayout;
        actions->setSpacing(theme.space(8));
        cancel_ = makeButton(FileOperationsPage::tr("Cancel transfer"), "outlined", "operationCancel", this);
        retry_ = makeButton(FileOperationsPage::tr("Retry failed"), "outlined", "operationRetry", this);
        choose_ = makeButton(FileOperationsPage::tr("Choose destination"), "outlined", "operationChooseDestination", this);
        dismiss_ = makeButton(FileOperationsPage::tr("Dismiss"), "text", "operationDismiss", this);
        for (QPushButton* b : {cancel_, retry_, choose_, dismiss_})
            actions->addWidget(b);
        actions->addStretch(1);
        layout_->addLayout(actions);
        note_ = makeLabel("operationNote", "caption", this);
        layout_->addWidget(note_);

        connect(progress_, &ProgressCard::pauseRequested, op, &FileOperation::pause);
        connect(progress_, &ProgressCard::resumeRequested, op, &FileOperation::resume);
        connect(progress_, &ProgressCard::cancelRequested, op, &FileOperation::cancel);
        connect(progress_, &ProgressCard::dismissRequested, this, [queue, op] { queue->dismiss(op); });
        connect(cancel_, &QPushButton::clicked, op, &FileOperation::cancel);
        connect(retry_, &QPushButton::clicked, this, [queue, op] { queue->retryFailed(op); });
        connect(choose_, &QPushButton::clicked, this, [this, queue, op, chooser] {
            const QString folder = (*chooser)(this, op->destination());
            if (!folder.isEmpty())
                queue->retryFailed(op, folder);
        });
        connect(dismiss_, &QPushButton::clicked, this, [queue, op] { queue->dismiss(op); });
        connect(op, &FileOperation::changed, this, &OperationCard::refresh);
        refresh();
    }

    void refresh()
    {
        using State = FileOperation::State;
        const State state = op_->state();
        const bool active = op_->isActive();
        const bool queued = state == State::Queued;
        const bool failed = state == State::Failed;
        const bool done = state == State::Completed || state == State::Cancelled;

        const char* look = failed ? "error" : done ? "done" : "default";
        if (property("state").toString() != QLatin1String(look)) {
            setProperty("state", QLatin1String(look));
            style()->unpolish(this);
            style()->polish(this);
            for (QLabel* label : findChildren<QLabel*>()) {
                label->style()->unpolish(label);
                label->style()->polish(label);
            }
            const int pad = done ? 0 : Theme::instance().space(20);
            layout_->setContentsMargins(pad, pad, pad, pad);
        }

        title_->setText(failed ? OperationText::failureTitle(*op_) : OperationText::heading(*op_));
        title_->setVisible(!done);
        route_->setText(OperationText::route(*op_));
        route_->setVisible(active || queued);

        progress_->setVisible(active || done);
        if (active || done) {
            progress_->setState(state == State::Preparing ? ProgressCard::State::Preparing
                                : state == State::Paused  ? ProgressCard::State::Paused
                                : done                    ? ProgressCard::State::Complete
                                                          : ProgressCard::State::Running);
            progress_->setTitle(OperationText::title(*op_));
            progress_->setDetail(OperationText::detail(*op_));
            progress_->setPercent(op_->percent());
        }

        summary_->setText(queued ? OperationText::detail(*op_) : OperationText::summary(*op_));
        summary_->setVisible(queued || state == State::Running || state == State::Paused);

        failures_->setVisible(failed);
        note_->setVisible(failed);
        if (failed) {
            QStringList lines;
            const auto& list = op_->failures();
            for (int i = 0; i < list.size() && i < kMaxFailureLines; ++i)
                lines << OperationText::failureLine(list[i].relative, list[i].reason);
            if (list.size() > kMaxFailureLines)
                lines << FileOperationsPage::tr("and %1 more").arg(list.size() - kMaxFailureLines);
            failures_->setText(lines.join(QLatin1Char('\n')));
            note_->setText(OperationText::failureNote(*op_));
        }

        cancel_->setVisible(active || queued);
        retry_->setVisible(failed);
        choose_->setVisible(failed);
        dismiss_->setVisible(failed);
    }

private:
    FileOperation* op_;
    QVBoxLayout* layout_;
    QLabel* title_;
    QLabel* route_;
    ProgressCard* progress_;
    QLabel* summary_;
    QLabel* failures_;
    QLabel* note_;
    QPushButton* cancel_;
    QPushButton* retry_;
    QPushButton* choose_;
    QPushButton* dismiss_;
};

FileOperationsPage::FileOperationsPage(FileOperationQueue* queue, QWidget* parent)
    : QWidget(parent), queue_(queue)
{
    setObjectName(QStringLiteral("fileOperationsPage"));
    const Theme& theme = Theme::instance();
    chooseFolder_ = [](QWidget* parent, const QString& start) {
        return QFileDialog::getExistingDirectory(parent, tr("Choose destination"), start);
    };

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(theme.space(16));

    auto* title = makeLabel("fileOperationsTitle", "title", this);
    title->setText(tr("File operations"));
    title->setTextInteractionFlags(Qt::NoTextInteraction);
    layout->addWidget(title);

    auto* scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("operationsScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("operationsList"));
    list_ = new QVBoxLayout(content);
    list_->setContentsMargins(0, 0, 0, 0);
    list_->setSpacing(theme.space(16));
    empty_ = makeLabel("operationsEmpty", "body", content);
    empty_->setText(tr("No file operations. Copies and moves you start appear here."));
    list_->addWidget(empty_);
    list_->addStretch(1);
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);

    for (FileOperation* op : queue_->operations())
        addCard(op);
    connect(queue_, &FileOperationQueue::operationAdded, this, &FileOperationsPage::addCard);
    connect(queue_, &FileOperationQueue::operationRemoved, this, &FileOperationsPage::removeCard);
    updateEmptyState();

    auto* escape = new QAction(this);
    escape->setShortcut(QKeySequence(Qt::Key_Escape));
    escape->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(escape, &QAction::triggered, this, &FileOperationsPage::backRequested);
    addAction(escape);
    setFocusPolicy(Qt::ClickFocus);
}

QWidget* FileOperationsPage::cardFor(FileOperation* operation) const
{
    return cards_.value(operation);
}

void FileOperationsPage::addCard(FileOperation* operation)
{
    auto* card = new OperationCard(operation, queue_, &chooseFolder_, list_->parentWidget());
    list_->insertWidget(list_->count() - 1, card);  // before the stretch
    cards_.insert(operation, card);
    updateEmptyState();
}

void FileOperationsPage::removeCard(FileOperation* operation)
{
    if (OperationCard* card = cards_.take(operation))
        card->deleteLater();
    updateEmptyState();
}

void FileOperationsPage::updateEmptyState()
{
    empty_->setVisible(cards_.isEmpty());
}
