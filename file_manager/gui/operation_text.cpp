#include "gui/operation_text.hpp"

#include <QCoreApplication>
#include <QFileInfo>

#include "gui/file_format.hpp"
#include "controllers/file_operation_queue.hpp"
#include "controllers/home_folder.hpp"
#include "controllers/path_conversion.hpp"
#include "core/display_rules.hpp"

namespace OperationText {

namespace {

QString tr(const char* text) { return QCoreApplication::translate("OperationText", text); }

const QString kDot = QStringLiteral(" · ");

bool isMove(const FileOperation& op)
{
    return op.kind() == FileOperation::Kind::Move;
}

QString items(int n)
{
    return n == 1 ? tr("1 item") : tr("%1 items").arg(n);
}

QString amount(const FileOperation& op)
{
    return tr("%1 of %2").arg(FileFormat::size(op.bytesDone()), FileFormat::size(op.bytesTotal()));
}

QString percent(const FileOperation& op)
{
    return tr("%1%").arg(qMax(0, op.percent()));
}

} // namespace

QString heading(const FileOperation& op)
{
    return (isMove(op) ? tr("Moving %1") : tr("Copying %1")).arg(items(op.itemCount()));
}

QString title(const FileOperation& op)
{
    using State = FileOperation::State;
    switch (op.state()) {
    case State::Queued:
        return heading(op);
    case State::Preparing:
        return (isMove(op) ? tr("Preparing to move %1") : tr("Preparing to copy %1"))
            .arg(items(op.itemCount()));
    case State::Running:
        return heading(op) + kDot + percent(op);
    case State::Paused:
        return tr("Paused") + kDot + percent(op);
    case State::Completed: {
        QString text = (isMove(op) ? tr("%1 moved") : tr("%1 copied")).arg(items(op.itemsCompleted()));
        if (op.itemsSkipped() > 0)
            text += kDot + tr("%1 skipped").arg(op.itemsSkipped());
        return text;
    }
    case State::Failed:
        return failureTitle(op);
    case State::Cancelled:
        return isMove(op) ? tr("Move cancelled") : tr("Copy cancelled");
    }
    return QString();
}

QString detail(const FileOperation& op)
{
    using State = FileOperation::State;
    const QString where = place(op.destination());
    switch (op.state()) {
    case State::Queued:
        return tr("Waiting for the current transfer to finish");
    case State::Preparing:
        return tr("Calculating size…");
    case State::Running: {
        QStringList parts;
        if (!op.currentFile().isEmpty())
            parts << op.currentFile();
        parts << amount(op);
        if (const auto left = op.secondsLeft())
            parts << tr("%1 left").arg(timeLeft(*left));
        return parts.join(kDot);
    }
    case State::Paused:
        return (isMove(op) ? tr("%1 moved to %2") : tr("%1 copied to %2"))
            .arg(amount(op), FileFormat::folderName(op.destination()));
    case State::Completed:
        return (isMove(op) ? tr("Moved to %1") : tr("Copied to %1")).arg(where);
    case State::Failed:
        return failureNote(op);
    case State::Cancelled:
        return (isMove(op) ? tr("%1 of %2 moved before cancelling")
                           : tr("%1 of %2 copied before cancelling"))
            .arg(op.itemsCompleted()).arg(items(op.itemCount()));
    }
    return QString();
}

QString summary(const FileOperation& op)
{
    QStringList parts{percent(op), amount(op)};
    if (const auto left = op.secondsLeft())
        parts << tr("%1 remaining").arg(timeLeft(*left));
    return parts.join(kDot);
}

QString route(const FileOperation& op)
{
    const QStringList sources = op.sources();
    const QString from = sources.isEmpty()
        ? QString()
        : FileFormat::folderName(QFileInfo(sources.first()).absolutePath());
    return tr("%1 → %2").arg(from, place(op.destination()));
}

QString status(const FileOperation& op)
{
    if (op.state() == FileOperation::State::Failed)
        return failureTitle(op) + kDot + tr("Review");
    return title(op);
}

QString failureTitle(const FileOperation& op)
{
    const int n = int(op.failures().size());
    if (isMove(op))
        return n == 1 ? tr("1 file could not be moved") : tr("%1 files could not be moved").arg(n);
    return n == 1 ? tr("1 file could not be copied") : tr("%1 files could not be copied").arg(n);
}

QString failureLine(const QString& relativePath, const QString& reason)
{
    return tr("%1 — %2").arg(relativePath, reason);
}

QString failureNote(const FileOperation& op)
{
    const int done = op.itemsCompleted();
    QString first;
    if (done > 0)
        first = (isMove(op) ? tr("%1 moved successfully.") : tr("%1 copied successfully."))
                    .arg(items(done)) + QLatin1Char(' ');
    return first + tr("Retrying affects only the failed files.");
}

QString timeLeft(qint64 seconds)
{
    if (seconds < 60) {
        const qint64 s = qMax<qint64>(1, seconds);
        return s == 1 ? tr("About 1 second") : tr("About %1 seconds").arg(s);
    }
    const qint64 minutes = (seconds + 30) / 60;
    if (minutes < 60)
        return minutes == 1 ? tr("About 1 minute") : tr("About %1 minutes").arg(minutes);
    const qint64 hours = (minutes + 30) / 60;
    return hours == 1 ? tr("About 1 hour") : tr("About %1 hours").arg(hours);
}

QString place(const QString& folder)
{
    const QString name = FileFormat::folderName(folder);
    const fs::path parent = display::placeParent(toPath(folder), toPath(homeFolder()));
    if (parent.empty())
        return name;
    return tr("%1 / %2").arg(FileFormat::folderName(toQString(parent)), name);
}

} // namespace OperationText
