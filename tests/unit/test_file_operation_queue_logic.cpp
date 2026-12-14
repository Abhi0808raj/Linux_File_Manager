// tests/unit/test_file_operation_queue_logic.cpp
//
// FileOperationQueue and FileOperation without any widgets: runs under
// QCoreApplication, so it needs no window and has no `ui` label. The widget
// and OperationText cases stay in test_file_operation_queue.cpp.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "controllers/file_operation_queue.hpp"

namespace {

class FileOperationsTest : public ::testing::Test {
protected:
    static void SetUpTestSuite()
    {
        if (!QCoreApplication::instance()) {
            static int argc = 0;
            static char* argv[] = {nullptr};
            new QCoreApplication(argc, argv);
        }
    }

    void SetUp() override
    {
        ASSERT_TRUE(dir_.isValid());
        QDir(dir_.path()).mkpath(QStringLiteral("src"));
        QDir(dir_.path()).mkpath(QStringLiteral("dst"));
        QDir(dir_.path()).mkpath(QStringLiteral("other"));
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
