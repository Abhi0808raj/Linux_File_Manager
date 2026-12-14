// tests/unit/test_file_operation_queue.cpp
//
// Background file operations: FileOperationQueue and FileOperation, the
// wording in OperationText, and the widgets that show them (FM / Progress,
// FM / Toast, FM / Dialog State=Conflict, the File operations screen).

#include <gtest/gtest.h>

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include "controllers/file_operation_queue.hpp"
#include "gui/conflict_dialog.hpp"
#include "gui/file_operations_page.hpp"
#include "gui/operation_text.hpp"
#include "gui/progress_card.hpp"
#include "gui/toast.hpp"

namespace {

class FileOperationsTest : public ::testing::Test {
protected:
    static void SetUpTestSuite()
    {
        if (!QCoreApplication::instance()) {
            static int argc = 0;
            static char* argv[] = {nullptr};
            new QApplication(argc, argv);
        }
    }

    void SetUp() override
    {
        ASSERT_TRUE(dir_.isValid());
        QDir(dir_.path()).mkpath(QStringLiteral("src"));
        QDir(dir_.path()).mkpath(QStringLiteral("dst"));
        QDir(dir_.path()).mkpath(QStringLiteral("other"));
    }

    void TearDown() override
    {
        QFile::setPermissions(dst(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

    QString src(const QString& name = {}) const { return path(QStringLiteral("src"), name); }
    QString dst(const QString& name = {}) const { return path(QStringLiteral("dst"), name); }
    QString other(const QString& name = {}) const { return path(QStringLiteral("other"), name); }
    QString path(const QString& folder, const QString& name) const
    {
        const QString base = QDir(dir_.path()).filePath(folder);
        return name.isEmpty() ? base : QDir(base).filePath(name);
    }

    static void write(const QString& path, const QByteArray& content)
    {
        QFile f(path);
        ASSERT_TRUE(f.open(QIODevice::WriteOnly));
        f.write(content);
    }
    static QByteArray read(const QString& path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

    static bool waitUntilFinished(FileOperation* op, int timeoutMs = 10000)
    {
        QElapsedTimer timer;
        timer.start();
        while (!op->isFinished() && timer.elapsed() < timeoutMs)
            QTest::qWait(10);
        return op->isFinished();
    }

    QTemporaryDir dir_;
};

} // namespace

// --- FileOperationQueue -----------------------------------------------------

// The point of the change: paste hands the work to a worker thread and
// returns, so the UI keeps drawing while a large file copies.
TEST_F(FileOperationsTest, EnqueueReturnsBeforeTheCopyFinishes) {
    write(src("a.txt"), "hello");
    FileOperationQueue queue;
    QSignalSpy added(&queue, &FileOperationQueue::operationAdded);
    QSignalSpy finished(&queue, &FileOperationQueue::operationFinished);

    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());

    ASSERT_NE(op, nullptr);
    EXPECT_EQ(added.count(), 1);
    EXPECT_EQ(op->state(), FileOperation::State::Preparing);
    EXPECT_EQ(finished.count(), 0) << "results arrive through the event loop, never inline";
    EXPECT_TRUE(queue.isBusy());

    ASSERT_TRUE(waitUntilFinished(op));
    EXPECT_EQ(op->state(), FileOperation::State::Completed);
    EXPECT_EQ(op->itemsCompleted(), 1);
    EXPECT_EQ(op->percent(), 100);
    EXPECT_EQ(finished.count(), 1);
    EXPECT_FALSE(queue.isBusy());
    EXPECT_EQ(read(dst("a.txt")), "hello");
    EXPECT_EQ(queue.operations().size(), 1) << "finished jobs stay listed until dismissed";
}

TEST_F(FileOperationsTest, JobsRunOneAtATimeInOrder) {
    write(src("a.txt"), "a");
    write(src("b.txt"), "b");
    FileOperationQueue queue;
    FileOperation* first = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    FileOperation* second = queue.enqueue(FileOperation::Kind::Copy, {src("b.txt")}, dst());

    EXPECT_TRUE(first->isActive());
    EXPECT_EQ(second->state(), FileOperation::State::Queued);
    EXPECT_EQ(queue.current(), first);

    ASSERT_TRUE(waitUntilFinished(second));
    EXPECT_EQ(first->state(), FileOperation::State::Completed);
    EXPECT_EQ(second->state(), FileOperation::State::Completed);
}

TEST_F(FileOperationsTest, CancellingAQueuedJobStopsItAtOnce) {
    write(src("a.txt"), "a");
    write(src("b.txt"), "b");
    FileOperationQueue queue;
    FileOperation* first = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    FileOperation* second = queue.enqueue(FileOperation::Kind::Copy, {src("b.txt")}, dst());

    second->cancel();

    EXPECT_EQ(second->state(), FileOperation::State::Cancelled);
    ASSERT_TRUE(waitUntilFinished(first));
    EXPECT_FALSE(QFile::exists(dst("b.txt")));
}

TEST_F(FileOperationsTest, MoveRemovesTheSource) {
    write(src("a.txt"), "a");
    FileOperationQueue queue;
    FileOperation* op = queue.enqueue(FileOperation::Kind::Move, {src("a.txt")}, dst());
    ASSERT_TRUE(waitUntilFinished(op));
    EXPECT_EQ(op->state(), FileOperation::State::Completed);
    EXPECT_FALSE(QFile::exists(src("a.txt")));
    EXPECT_EQ(read(dst("a.txt")), "a");
}

TEST_F(FileOperationsTest, ConflictIsAskedAndAnswered) {
    write(src("report.pdf"), "new");
    write(dst("report.pdf"), "old");
    FileOperationQueue queue;
    FileOperation::Conflict asked;
    QObject::connect(&queue, &FileOperationQueue::conflictRequested, &queue,
            [&asked](FileOperation* op, const FileOperation::Conflict& conflict) {
                asked = conflict;
                op->answerConflict(transfer::Resolution::KeepBoth, false);
            });

    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("report.pdf")}, dst());
    ASSERT_TRUE(waitUntilFinished(op));

    EXPECT_EQ(asked.source, src("report.pdf"));
    EXPECT_EQ(asked.existing, dst("report.pdf"));
    EXPECT_EQ(asked.remaining, 0);
    EXPECT_EQ(read(dst("report.pdf")), "old");
    EXPECT_EQ(read(dst("report (copy).pdf")), "new");
}

TEST_F(FileOperationsTest, ConflictWithNobodyToAskIsSkipped) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");
    FileOperationQueue queue;
    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    ASSERT_TRUE(waitUntilFinished(op));
    EXPECT_EQ(op->state(), FileOperation::State::Completed);
    EXPECT_EQ(op->itemsSkipped(), 1);
    EXPECT_EQ(read(dst("a.txt")), "old");
}

TEST_F(FileOperationsTest, ReplaceUsesTheTrashFunction) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");
    FileOperationQueue queue;
    QString trashed;
    queue.setTrashFunction([&trashed, this](const QString& path) {
        trashed = path;
        return QFile::rename(path, other(QStringLiteral("a.txt")));
    });
    QObject::connect(&queue, &FileOperationQueue::conflictRequested, &queue,
            [](FileOperation* op, const FileOperation::Conflict&) {
                op->answerConflict(transfer::Resolution::Replace, false);
            });

    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    ASSERT_TRUE(waitUntilFinished(op));

    EXPECT_EQ(trashed, dst("a.txt"));
    EXPECT_EQ(read(dst("a.txt")), "new");
    EXPECT_EQ(read(other("a.txt")), "old");
}

TEST_F(FileOperationsTest, FailuresExplainWhyAndRetryGoesElsewhere) {
    write(src("a.txt"), "a");
    QFile::setPermissions(dst(), QFile::ReadOwner | QFile::ExeOwner);  // read-only folder
    if (QFileInfo(dst()).isWritable())
        GTEST_SKIP() << "running with permissions that ignore read-only folders";
    FileOperationQueue queue;

    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    ASSERT_TRUE(waitUntilFinished(op));

    ASSERT_EQ(op->state(), FileOperation::State::Failed);
    ASSERT_EQ(op->failures().size(), 1);
    EXPECT_EQ(op->failures()[0].relative, "a.txt");
    EXPECT_EQ(op->failures()[0].reason, "permission denied");
    EXPECT_EQ(OperationText::failureTitle(*op), "1 file could not be copied");
    EXPECT_EQ(OperationText::status(*op), "1 file could not be copied · Review");

    QSignalSpy removed(&queue, &FileOperationQueue::operationRemoved);
    FileOperation* retry = queue.retryFailed(op, other());
    ASSERT_NE(retry, nullptr);
    EXPECT_EQ(removed.count(), 1) << "the failed job makes way for its retry";
    ASSERT_TRUE(waitUntilFinished(retry));
    EXPECT_EQ(retry->state(), FileOperation::State::Completed);
    EXPECT_EQ(read(other("a.txt")), "a");
}

TEST_F(FileOperationsTest, DismissRemovesFinishedJobsOnly) {
    write(src("a.txt"), "a");
    FileOperationQueue queue;
    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    queue.dismiss(op);
    EXPECT_EQ(queue.operations().size(), 1) << "a running job cannot be dismissed";
    ASSERT_TRUE(waitUntilFinished(op));
    queue.dismiss(op);
    EXPECT_TRUE(queue.operations().isEmpty());
}

TEST_F(FileOperationsTest, DestroyingTheQueueMidCopyDoesNotHang) {
    QByteArray big(8 << 20, 'x');
    write(src("big.bin"), big);
    {
        FileOperationQueue queue;
        queue.enqueue(FileOperation::Kind::Copy, {src("big.bin")}, dst());
    }  // cancels and waits for the worker
    SUCCEED();
}

TEST_F(FileOperationsTest, ReasonTextIsPlainLanguage) {
    using std::errc;
    EXPECT_EQ(FileOperation::reasonText(std::make_error_code(errc::read_only_file_system)),
              "destination is read-only");
    EXPECT_EQ(FileOperation::reasonText(std::make_error_code(errc::permission_denied)),
              "permission denied");
    EXPECT_EQ(FileOperation::reasonText(std::make_error_code(errc::no_space_on_device)),
              "not enough space");
    EXPECT_EQ(FileOperation::reasonText(transfer::make_error_code(transfer::Error::IntoItself)),
              "can't be copied into itself");
}

// --- OperationText ----------------------------------------------------------

TEST_F(FileOperationsTest, TimeLeftRoundsToFriendlyUnits) {
    EXPECT_EQ(OperationText::timeLeft(0), "About 1 second");
    EXPECT_EQ(OperationText::timeLeft(8), "About 8 seconds");
    EXPECT_EQ(OperationText::timeLeft(61), "About 1 minute");
    EXPECT_EQ(OperationText::timeLeft(180), "About 3 minutes");
    EXPECT_EQ(OperationText::timeLeft(7200), "About 2 hours");
}

TEST_F(FileOperationsTest, CompletedJobWording) {
    write(src("a.txt"), "a");
    write(src("b.txt"), "b");
    FileOperationQueue queue;
    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt"), src("b.txt")}, dst());
    EXPECT_EQ(OperationText::heading(*op), "Copying 2 items");
    EXPECT_EQ(OperationText::title(*op), "Preparing to copy 2 items");
    EXPECT_EQ(OperationText::route(*op), "src → " + OperationText::place(dst()));
    ASSERT_TRUE(waitUntilFinished(op));
    EXPECT_EQ(OperationText::title(*op), "2 items copied");
    EXPECT_TRUE(OperationText::detail(*op).startsWith("Copied to "));
}

// --- FM / Progress ----------------------------------------------------------

TEST_F(FileOperationsTest, ProgressCardButtonsFollowTheState) {
    ProgressCard card;
    auto visible = [&card](QToolButton* b) { return !b->isHidden(); };

    card.setState(ProgressCard::State::Preparing);
    EXPECT_EQ(card.track()->maximum(), 0) << "indeterminate while sizes are counted";
    EXPECT_TRUE(visible(card.cancelButton()));
    EXPECT_FALSE(visible(card.pauseButton()));

    card.setState(ProgressCard::State::Running);
    card.setPercent(64);
    EXPECT_EQ(card.track()->value(), 64);
    EXPECT_TRUE(visible(card.pauseButton()));
    EXPECT_TRUE(visible(card.cancelButton()));
    EXPECT_FALSE(visible(card.resumeButton()));

    card.setState(ProgressCard::State::Paused);
    EXPECT_TRUE(visible(card.resumeButton()));
    EXPECT_FALSE(visible(card.pauseButton()));
    EXPECT_EQ(card.track()->property("state").toString(), "paused");

    card.setState(ProgressCard::State::Complete);
    EXPECT_EQ(card.track()->value(), 100);
    EXPECT_TRUE(visible(card.dismissButton()));
    EXPECT_FALSE(visible(card.cancelButton()));
}

TEST_F(FileOperationsTest, ProgressCardButtonsEmitRequests) {
    ProgressCard card;
    card.setState(ProgressCard::State::Running);
    QSignalSpy pause(&card, &ProgressCard::pauseRequested);
    QSignalSpy cancel(&card, &ProgressCard::cancelRequested);
    card.pauseButton()->click();
    card.cancelButton()->click();
    EXPECT_EQ(pause.count(), 1);
    EXPECT_EQ(cancel.count(), 1);
    EXPECT_EQ(card.pauseButton()->accessibleName(), "Pause");
}

// --- FM / Toast -------------------------------------------------------------

TEST_F(FileOperationsTest, ToastShowsAndItsActionHidesIt) {
    QWidget host;
    host.resize(800, 600);
    Toast toast(&host);
    host.show();
    QSignalSpy action(&toast, &Toast::actionTriggered);

    toast.showMessage("12 items copied", "Dismiss");
    EXPECT_TRUE(toast.isVisible());
    EXPECT_EQ(toast.message(), "12 items copied");
    EXPECT_LE(std::abs(toast.geometry().center().x() - host.rect().center().x()), 1)
        << "centred at the bottom";
    EXPECT_LT(toast.geometry().bottom(), host.height());

    toast.actionButton()->click();
    EXPECT_EQ(action.count(), 1);
    EXPECT_FALSE(toast.isVisible());
}

TEST_F(FileOperationsTest, SuccessToastHidesItselfErrorToastStays) {
    QWidget host;
    host.resize(800, 600);
    // Like the window's file list: something else holds keyboard focus.
    auto* focus = new QPushButton(QStringLiteral("files"), &host);
    Toast toast(&host);
    host.show();
    focus->setFocus();
    QTest::qWait(50);

    toast.showMessage("1 item copied", "Dismiss");
    QTest::qWait(Toast::kTimeoutMs + 300);
    EXPECT_FALSE(toast.isVisible()) << "success hides after 6 s";

    toast.showMessage("2 files could not be copied", "Details", Toast::Kind::Error);
    QTest::qWait(Toast::kTimeoutMs + 300);
    EXPECT_TRUE(toast.isVisible()) << "errors stay until dismissed";
}

// --- FM / Dialog State=Conflict ---------------------------------------------

TEST_F(FileOperationsTest, ConflictDialogDescribesBothFiles) {
    write(src("report.pdf"), "new");
    write(dst("report.pdf"), "old");
    ConflictDialog dialog(src("report.pdf"), dst("report.pdf"), 4);

    auto* title = dialog.findChild<QLabel*>("conflictTitle");
    auto* note = dialog.findChild<QLabel*>("conflictNote");
    ASSERT_TRUE(title && note);
    EXPECT_EQ(title->text(), "A file named report.pdf already exists");
    EXPECT_TRUE(note->text().contains("report (copy).pdf"));
    EXPECT_TRUE(note->text().contains("Trash"));
    EXPECT_FALSE(dialog.applyToAllBox()->isHidden());
    EXPECT_EQ(dialog.applyToAllBox()->text(), "Apply to the remaining 4 conflicts");
}

TEST_F(FileOperationsTest, ConflictDialogButtonsChooseAndEscapeCancels) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");

    ConflictDialog last(src("a.txt"), dst("a.txt"), 0);
    EXPECT_TRUE(last.applyToAllBox()->isHidden()) << "no remaining conflicts to apply to";

    ConflictDialog keep(src("a.txt"), dst("a.txt"), 2);
    keep.applyToAllBox()->setChecked(true);
    keep.keepBothButton()->click();
    EXPECT_EQ(keep.result(), QDialog::Accepted);
    EXPECT_EQ(keep.resolution(), transfer::Resolution::KeepBoth);
    EXPECT_TRUE(keep.applyToAll());

    ConflictDialog replace(src("a.txt"), dst("a.txt"), 0);
    replace.replaceButton()->click();
    EXPECT_EQ(replace.resolution(), transfer::Resolution::Replace);

    ConflictDialog escape(src("a.txt"), dst("a.txt"), 0);
    escape.show();
    QTest::keyClick(&escape, Qt::Key_Escape);
    EXPECT_EQ(escape.result(), QDialog::Rejected);
    EXPECT_EQ(escape.resolution(), transfer::Resolution::Cancel) << "dismissing never replaces";
}

// --- File operations screen ---------------------------------------------------

TEST_F(FileOperationsTest, OperationsPageShowsACardPerJob) {
    write(src("a.txt"), "a");
    FileOperationQueue queue;
    FileOperationsPage page(&queue);
    auto* empty = page.findChild<QLabel*>("operationsEmpty");
    ASSERT_NE(empty, nullptr);
    EXPECT_FALSE(empty->isHidden());

    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    QWidget* card = page.cardFor(op);
    ASSERT_NE(card, nullptr);
    EXPECT_TRUE(empty->isHidden());
    auto* cancel = card->findChild<QPushButton*>("operationCancel");
    ASSERT_NE(cancel, nullptr);
    EXPECT_FALSE(cancel->isHidden()) << "a running job offers Cancel transfer";

    ASSERT_TRUE(waitUntilFinished(op));
    EXPECT_TRUE(cancel->isHidden());
    auto* progress = card->findChild<ProgressCard*>();
    ASSERT_NE(progress, nullptr);
    EXPECT_EQ(progress->state(), ProgressCard::State::Complete);
    EXPECT_EQ(progress->title(), "1 item copied");

    progress->dismissButton()->click();
    EXPECT_EQ(page.cardFor(op), nullptr);
    EXPECT_FALSE(empty->isHidden());
}

TEST_F(FileOperationsTest, OperationsPageErrorCardRetriesIntoAChosenFolder) {
    write(src("a.txt"), "a");
    QFile::setPermissions(dst(), QFile::ReadOwner | QFile::ExeOwner);
    if (QFileInfo(dst()).isWritable())
        GTEST_SKIP() << "running with permissions that ignore read-only folders";
    FileOperationQueue queue;
    FileOperationsPage page(&queue);
    page.setFolderChooser([this](QWidget*, const QString&) { return other(); });

    FileOperation* op = queue.enqueue(FileOperation::Kind::Copy, {src("a.txt")}, dst());
    ASSERT_TRUE(waitUntilFinished(op));
    QWidget* card = page.cardFor(op);
    ASSERT_NE(card, nullptr);
    EXPECT_EQ(card->property("state").toString(), "error");
    auto* failures = card->findChild<QLabel*>("operationFailures");
    ASSERT_NE(failures, nullptr);
    EXPECT_EQ(failures->text(), "a.txt — permission denied");

    QSignalSpy added(&queue, &FileOperationQueue::operationAdded);
    card->findChild<QPushButton*>("operationChooseDestination")->click();
    ASSERT_EQ(added.count(), 1);
    auto* retry = added.at(0).at(0).value<FileOperation*>();
    ASSERT_TRUE(waitUntilFinished(retry));
    EXPECT_EQ(read(other("a.txt")), "a");
}
