// tests/unit/test_file_format.cpp
// Text formats shown in the Figma workspace: "24 KB", "Today, 10:42",
// "6 items · 1 selected · 24 KB", "42 GB free of 256 GB".

#include <gtest/gtest.h>

#include <QDir>
#include <QTemporaryDir>

#include "gui/file_format.hpp"

namespace {
const QLocale kC(QLocale::C);
const QString kDot = QStringLiteral(" · ");
} // namespace

TEST(FileFormatSize, BytesBelowOneKilobyte) {
    EXPECT_EQ(FileFormat::size(0, kC), "0 bytes");
    EXPECT_EQ(FileFormat::size(1, kC), "1 byte");
    EXPECT_EQ(FileFormat::size(999, kC), "999 bytes");
}

TEST(FileFormatSize, OneDecimalBelowTenWholeNumbersAbove) {
    EXPECT_EQ(FileFormat::size(1000, kC), "1 KB");
    EXPECT_EQ(FileFormat::size(2400000, kC), "2.4 MB");
    EXPECT_EQ(FileFormat::size(24000, kC), "24 KB");
    EXPECT_EQ(FileFormat::size(24499, kC), "24 KB");
    EXPECT_EQ(FileFormat::size(42LL * 1000 * 1000 * 1000, kC), "42 GB");
}

TEST(FileFormatSize, RoundingUpCrossesIntoNextUnit) {
    EXPECT_EQ(FileFormat::size(999999, kC), "1 MB");
    EXPECT_EQ(FileFormat::size(9960, kC), "10 KB");
}

TEST(FileFormatModified, TodayYesterdayThisYearOlder) {
    const QDateTime now(QDate(2026, 12, 10), QTime(15, 0));
    EXPECT_EQ(FileFormat::modified(QDateTime(QDate(2026, 12, 10), QTime(10, 42)), now, kC),
              "Today, 10:42");
    EXPECT_EQ(FileFormat::modified(QDateTime(QDate(2026, 12, 9), QTime(9, 5)), now, kC),
              "Yesterday, 09:05");
    EXPECT_EQ(FileFormat::modified(QDateTime(QDate(2026, 2, 3), QTime(14, 5)), now, kC),
              "3 Feb, 14:05");
    EXPECT_EQ(FileFormat::modified(QDateTime(QDate(2024, 2, 3), QTime(14, 5)), now, kC),
              "3 Feb 2024");
    EXPECT_TRUE(FileFormat::modified(QDateTime(), now, kC).isEmpty());
}

TEST(FileFormatKind, FolderAndKnownTypes) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    EXPECT_EQ(FileFormat::kind(QFileInfo(dir.path())), "Folder");
    // Matched by extension; the file does not need to exist.
    EXPECT_EQ(FileFormat::kind(QFileInfo(dir.filePath("preview.png"))), "PNG image");
    EXPECT_EQ(FileFormat::kind(QFileInfo(dir.filePath("report.pdf"))), "PDF document");
    EXPECT_EQ(FileFormat::kind(QFileInfo(dir.filePath("roadmap.md"))), "Markdown");
}

TEST(FileFormatKind, UnknownTypes) {
    EXPECT_EQ(FileFormat::kind(QFileInfo("/nonexistent/data.zzqq")), "ZZQQ file");
    EXPECT_EQ(FileFormat::kind(QFileInfo("/nonexistent/NOEXTENSION")), "File");
}

TEST(FileFormatSummary, MatchesDesign) {
    EXPECT_EQ(FileFormat::itemSummary(6, 0, 0, kC), "6 items");
    EXPECT_EQ(FileFormat::itemSummary(1, 0, 0, kC), "1 item");
    EXPECT_EQ(FileFormat::itemSummary(6, 1, 24000, kC), "6 items" + kDot + "1 selected" + kDot + "24 KB");
    // Selecting only folders: no size part.
    EXPECT_EQ(FileFormat::itemSummary(6, 2, 0, kC), "6 items" + kDot + "2 selected");
}

TEST(FileFormatSelection, MatchesPreviewDesign) {
    EXPECT_EQ(FileFormat::selectionSummary(3, 0, 4200000, kC), "3 files" + kDot + "4.2 MB");
    EXPECT_EQ(FileFormat::selectionSummary(1, 1, 24000, kC), "1 file" + kDot + "1 folder" + kDot + "24 KB");
    // Only folders: no size part.
    EXPECT_EQ(FileFormat::selectionSummary(0, 2, 0, kC), "2 folders");
}

TEST(FileFormatSpace, FreeOfAndAvailable) {
    EXPECT_EQ(FileFormat::freeOf(42LL * 1000 * 1000 * 1000, 256LL * 1000 * 1000 * 1000, kC),
              "42 GB free of 256 GB");
    EXPECT_EQ(FileFormat::available(42LL * 1000 * 1000 * 1000, kC), "42 GB available");
}

TEST(FileFormatFolderName, HomeRootAndOthers) {
    EXPECT_EQ(FileFormat::folderName(QDir::homePath()), "Home");
    EXPECT_EQ(FileFormat::folderName(QDir::rootPath()), "Computer");
    EXPECT_EQ(FileFormat::folderName("/tmp/projects/Documents"), "Documents");
}
