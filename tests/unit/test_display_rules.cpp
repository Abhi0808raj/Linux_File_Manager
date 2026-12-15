// tests/unit/test_display_rules.cpp
// Size units and folder names behind "2.4 MB", "Home" and "Backup / Documents".

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

#include "core/display_rules.hpp"

using display::FolderKind;

namespace {

void expectSize(std::int64_t bytes, int unit, double value, int decimals)
{
    const display::SizeParts parts = display::sizeParts(bytes);
    EXPECT_EQ(parts.unit, unit) << bytes;
    EXPECT_DOUBLE_EQ(parts.value, value) << bytes;
    EXPECT_EQ(parts.decimals, decimals) << bytes;
}

const fs::path kHome = "/home/user";

} // namespace

TEST(DisplayRulesSize, BytesBelowOneKilobyte) {
    expectSize(0, -1, 0, 0);
    expectSize(1, -1, 1, 0);
    expectSize(999, -1, 999, 0);
}

TEST(DisplayRulesSize, NegativeCountsAsZero) {
    expectSize(-1, -1, 0, 0);
    expectSize(std::numeric_limits<std::int64_t>::min(), -1, 0, 0);
}

TEST(DisplayRulesSize, WholeNumberDropsTheDecimal) {
    expectSize(1000, 0, 1.0, 0);
    expectSize(1040, 0, 1.04, 0);   // "1.0" shows as "1"
    expectSize(1050, 0, 1.05, 1);
    expectSize(2400000, 1, 2.4, 1);
}

TEST(DisplayRulesSize, OneDecimalBelowTen) {
    expectSize(9940, 0, 9.94, 1);
    expectSize(9949, 0, 9.949, 1);
    expectSize(9950, 0, 9.95, 0);   // would print "10.0"
    expectSize(24499, 0, 24.499, 0);
}

TEST(DisplayRulesSize, RoundingUpCrossesIntoNextUnit) {
    expectSize(999499, 0, 999.499, 0);  // "999 KB"
    expectSize(999500, 1, 0.9995, 0);   // not "1000 KB": "1 MB"
    expectSize(999999, 1, 0.999999, 0);
}

TEST(DisplayRulesSize, LargestUnitIsPetabytes) {
    expectSize(1000LL * 1000 * 1000 * 1000 * 1000, 4, 1.0, 0);
    expectSize(5000LL * 1000 * 1000 * 1000 * 1000 * 1000, 4, 5000.0, 0);
    // No unit above PB, so 999.5 PB stays in PB.
    expectSize(999500LL * 1000 * 1000 * 1000 * 1000, 4, 999.5, 0);
    expectSize(std::numeric_limits<std::int64_t>::max(), 4,
               double(std::numeric_limits<std::int64_t>::max()) / 1e15, 0);
}

TEST(DisplayRulesFolder, HomeRootAndOthers) {
    EXPECT_EQ(display::folderLabel(kHome, kHome).kind, FolderKind::Home);
    EXPECT_EQ(display::folderLabel("/", kHome).kind, FolderKind::Root);

    const display::FolderLabel docs = display::folderLabel("/home/user/Documents", kHome);
    EXPECT_EQ(docs.kind, FolderKind::Named);
    EXPECT_EQ(docs.name, "Documents");
}

TEST(DisplayRulesFolder, PathIsCleanedFirst) {
    EXPECT_EQ(display::folderLabel("/home/user/", kHome).kind, FolderKind::Home);
    EXPECT_EQ(display::folderLabel("/home/user/Documents/..", kHome).kind, FolderKind::Home);
    EXPECT_EQ(display::folderLabel("/home//user", "/home/user/").kind, FolderKind::Home);
    EXPECT_EQ(display::folderLabel("/home/..", kHome).kind, FolderKind::Root);
    EXPECT_EQ(display::folderLabel("/home/user/Documents/", kHome).name, "Documents");
}

TEST(DisplayRulesFolder, ParentOfHomeIsNotHome) {
    const display::FolderLabel label = display::folderLabel("/home", kHome);
    EXPECT_EQ(label.kind, FolderKind::Named);
    EXPECT_EQ(label.name, "home");
}

TEST(DisplayRulesFolder, EmptyPathKeepsEmptyName) {
    const display::FolderLabel label = display::folderLabel("", kHome);
    EXPECT_EQ(label.kind, FolderKind::Named);
    EXPECT_EQ(label.name, "");
}

TEST(DisplayRulesPlace, ParentShownExceptForHomeAndRoot) {
    EXPECT_EQ(display::placeParent("/home/user/Documents", kHome), "/home/user");
    EXPECT_EQ(display::placeParent("/home/user/Documents/", kHome), "/home/user");
    EXPECT_EQ(display::placeParent("/Volumes", kHome), "/");
    EXPECT_TRUE(display::placeParent(kHome, kHome).empty());
    EXPECT_TRUE(display::placeParent("/home/user/", kHome).empty());
    EXPECT_TRUE(display::placeParent("/", kHome).empty());
}

// sortsBefore: columnOrder/nameOrder are <0, 0, >0 for left vs right.
TEST(DisplayRulesSort, FolderBeatsFileAscending) {
    EXPECT_TRUE(display::sortsBefore(true, false, 1, 1, false, true));
    EXPECT_FALSE(display::sortsBefore(false, true, -1, -1, false, true));
}

TEST(DisplayRulesSort, FolderStaysOnTopDescending) {
    // A descending sort asks "does right go before left?" via lessThan(left,
    // right) reversed, so the file must compare as "less" to end up below.
    EXPECT_FALSE(display::sortsBefore(true, false, -1, -1, true, true));
    EXPECT_TRUE(display::sortsBefore(false, true, 1, 1, true, true));
}

TEST(DisplayRulesSort, OffMixesFoldersAndFiles) {
    EXPECT_TRUE(display::sortsBefore(false, true, -1, 0, false, false));
    EXPECT_FALSE(display::sortsBefore(true, false, 1, 0, false, false));
}

TEST(DisplayRulesSort, SameKindUsesTheColumnThenTheName) {
    EXPECT_TRUE(display::sortsBefore(true, true, -1, 1, false, true));
    EXPECT_FALSE(display::sortsBefore(false, false, 1, -1, false, true));
    EXPECT_TRUE(display::sortsBefore(false, false, 0, -1, false, true));
    EXPECT_FALSE(display::sortsBefore(false, false, 0, 0, false, true));
}

TEST(DisplayRulesSort, FoldersSortBelowEveryFileBySize) {
    EXPECT_EQ(display::sizeSortKey(true, 4096), -1);
    EXPECT_EQ(display::sizeSortKey(false, 0), 0);
    EXPECT_EQ(display::sizeSortKey(false, 12345), 12345);
    EXPECT_LT(display::sizeSortKey(true, 0), display::sizeSortKey(false, 0));
}
