#include <gtest/gtest.h>

#include "controllers/file_order.hpp"

// Name order in the file list: numbers by value, case ignored.
TEST(FileOrder, NumbersCompareByValue) {
    const FileOrder order;
    EXPECT_LT(order.compareNames(QStringLiteral("file2"), QStringLiteral("file10")), 0);
    EXPECT_GT(order.compareNames(QStringLiteral("file10"), QStringLiteral("file2")), 0);
}

TEST(FileOrder, CaseIsIgnored) {
    const FileOrder order;
    EXPECT_EQ(order.compareNames(QStringLiteral("Readme"), QStringLiteral("readme")), 0);
    EXPECT_LT(order.compareNames(QStringLiteral("apple"), QStringLiteral("Banana")), 0);
}
