// tests/unit/test_preview_loader.cpp
//
// PreviewLoader under QCoreApplication: no window, no `ui` label.

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>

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
