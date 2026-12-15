// tests/unit/test_icon_size.cpp
//
// Settings > Appearance > "Icon size": pixel sizes and saved names. Qt-free.

#include <gtest/gtest.h>

#include "core/icon_size.hpp"

using display::IconSize;

TEST(IconSize, PixelsPerChoice)
{
    EXPECT_EQ(display::iconPixels(IconSize::Small), 48);
    EXPECT_EQ(display::iconPixels(IconSize::Medium), 64);
    EXPECT_EQ(display::iconPixels(IconSize::Large), 96);
}

TEST(IconSize, NamesRoundTrip)
{
    for (IconSize size : {IconSize::Small, IconSize::Medium, IconSize::Large})
        EXPECT_EQ(display::parseIconSize(display::iconSizeName(size)), size);
    EXPECT_STREQ(display::iconSizeName(IconSize::Small), "small");
    EXPECT_STREQ(display::iconSizeName(IconSize::Medium), "medium");
    EXPECT_STREQ(display::iconSizeName(IconSize::Large), "large");
}

TEST(IconSize, EmptyOrUnknownNameIsMedium)
{
    EXPECT_EQ(display::parseIconSize(""), IconSize::Medium);
    EXPECT_EQ(display::parseIconSize("huge"), IconSize::Medium);
    EXPECT_EQ(display::parseIconSize("Large"), IconSize::Medium);  // names are case-sensitive
}
