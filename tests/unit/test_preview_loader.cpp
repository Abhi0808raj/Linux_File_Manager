// tests/unit/test_preview_loader.cpp
//
// PreviewLoader under QCoreApplication: no window, no `ui` label.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QSemaphore>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <memory>

#include "controllers/preview_loader.hpp"

namespace {

class PreviewLoaderTest : public ::testing::Test {
protected:
    static void SetUpTestSuite()
    {
        if (!QCoreApplication::instance()) {
            static int argc = 0;
            static char* argv[] = {nullptr};
            new QCoreApplication(argc, argv);
        }
    }

    QString write(const QString& name, const QByteArray& bytes)
    {
        const QString path = dir_.filePath(name);
        QFile file(path);
        EXPECT_TRUE(file.open(QIODevice::WriteOnly));
        file.write(bytes);
        return path;
    }

    // Waits for one answer and returns it.
    PreviewContent loadOne(const QString& path)
    {
        PreviewLoader loader;
        QSignalSpy spy(&loader, &PreviewLoader::loaded);
        loader.load(path);
        EXPECT_TRUE(spy.wait(5000));
        return spy.isEmpty() ? PreviewContent{} : spy.first().first().value<PreviewContent>();
    }

    QTemporaryDir dir_;
};

// Reads whose path starts with "stuck" block until released, like a dead network share.
class StuckReads {
public:
    // Frees the shared pool's threads for later tests; they hold the gate, so it outlives this.
    ~StuckReads() { gate_->release(1000); }

    PreviewLoader::ReadFn fn() const
    {
        return [gate = gate_](const QString& path) {
            if (path.startsWith(QLatin1String("stuck")))
                gate->acquire();
            PreviewContent content;
            content.path = path;
            return content;
        };
    }
    void releaseOne() { gate_->release(); }

private:
    std::shared_ptr<QSemaphore> gate_ = std::make_shared<QSemaphore>();
};

QString answeredPath(const QSignalSpy& spy, int i)
{
    return spy.at(i).first().value<PreviewContent>().path;
}

} // namespace

TEST_F(PreviewLoaderTest, TextFileShowsItsStart)
{
    const QByteArray big(int(preview::kTextBytes) * 2, 'x');
    const PreviewContent content = loadOne(write(QStringLiteral("notes.txt"), big));
    EXPECT_EQ(content.kind, preview::Kind::Text);
    EXPECT_EQ(content.text.size(), qsizetype(preview::kTextBytes));
}

TEST_F(PreviewLoaderTest, BinaryNamedLikeTextGetsAnIcon)
{
    const PreviewContent content =
        loadOne(write(QStringLiteral("odd.txt"), QByteArray("ab\0cd", 5)));
    EXPECT_EQ(content.kind, preview::Kind::Icon);
}

TEST_F(PreviewLoaderTest, BigImageIsDecodedSmaller)
{
    QImage image(2 * preview::kImageSide, preview::kImageSide / 2, QImage::Format_RGB32);
    image.fill(Qt::red);
    const QString path = dir_.filePath(QStringLiteral("wide.png"));
    ASSERT_TRUE(image.save(path));
    const PreviewContent content = loadOne(path);
    EXPECT_EQ(content.kind, preview::Kind::Image);
    EXPECT_EQ(content.image.size(), QSize(preview::kImageSide, preview::kImageSide / 4));
}

TEST_F(PreviewLoaderTest, FolderGetsAnIcon)
{
    EXPECT_EQ(loadOne(dir_.path()).kind, preview::Kind::Icon);
}

TEST_F(PreviewLoaderTest, OnlyTheNewestRequestIsAnswered)
{
    const QString first = write(QStringLiteral("a.txt"), "first");
    const QString second = write(QStringLiteral("b.txt"), "second");
    const QString third = write(QStringLiteral("c.txt"), "third");
    PreviewLoader loader;
    QSignalSpy spy(&loader, &PreviewLoader::loaded);
    loader.load(first);
    loader.load(second);
    loader.load(third);
    ASSERT_TRUE(spy.wait(5000));
    EXPECT_FALSE(spy.wait(300));  // a stale answer would arrive here
    ASSERT_EQ(spy.size(), 1);
    EXPECT_EQ(spy.first().first().value<PreviewContent>().path, third);
}

TEST_F(PreviewLoaderTest, CancelDropsTheAnswer)
{
    PreviewLoader loader;
    QSignalSpy spy(&loader, &PreviewLoader::loaded);
    loader.load(write(QStringLiteral("a.txt"), "a"));
    loader.cancel();
    EXPECT_FALSE(spy.wait(300));
}

TEST_F(PreviewLoaderTest, NewerRequestAnswersWhileAnOlderReadIsStuck)
{
    StuckReads stuck;
    PreviewLoader loader(nullptr, stuck.fn());
    QSignalSpy spy(&loader, &PreviewLoader::loaded);
    loader.load(QStringLiteral("stuck"));
    loader.load(QStringLiteral("fine"));
    ASSERT_TRUE(spy.wait(5000));
    EXPECT_EQ(answeredPath(spy, 0), QStringLiteral("fine"));
    stuck.releaseOne();
    EXPECT_FALSE(spy.wait(300));  // the stuck read is stale once it ends
    EXPECT_EQ(spy.size(), 1);
}

TEST_F(PreviewLoaderTest, WhenEverySlotIsStuckTheNewestWaitsForOne)
{
    StuckReads stuck;
    PreviewLoader loader(nullptr, stuck.fn());
    QSignalSpy spy(&loader, &PreviewLoader::loaded);
    for (int i = 0; i < PreviewLoader::kMaxReads; ++i)
        loader.load(QStringLiteral("stuck%1").arg(i));
    loader.load(QStringLiteral("older"));
    loader.load(QStringLiteral("newest"));
    EXPECT_FALSE(spy.wait(300));  // no free slot yet
    stuck.releaseOne();
    ASSERT_TRUE(spy.wait(5000));
    EXPECT_FALSE(spy.wait(300));
    ASSERT_EQ(spy.size(), 1);
    EXPECT_EQ(answeredPath(spy, 0), QStringLiteral("newest"));
}

TEST_F(PreviewLoaderTest, CancelWhileStuckDropsTheWaitingRequest)
{
    StuckReads stuck;
    PreviewLoader loader(nullptr, stuck.fn());
    QSignalSpy spy(&loader, &PreviewLoader::loaded);
    for (int i = 0; i < PreviewLoader::kMaxReads; ++i)
        loader.load(QStringLiteral("stuck%1").arg(i));
    loader.load(QStringLiteral("waiting"));
    loader.cancel();
    stuck.releaseOne();
    EXPECT_FALSE(spy.wait(300));
}
