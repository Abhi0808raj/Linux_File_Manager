// tests/unit/test_preview_rules.cpp
// What the preview pane shows for one item, and how much it reads.

#include <gtest/gtest.h>

#include <string>

#include "core/preview_rules.hpp"

using preview::Kind;

namespace {

preview::Plan planFor(std::string_view mime, std::uint64_t size, bool textLike = false,
                      bool regular = true)
{
    return preview::plan({regular, mime, textLike, size});
}

} // namespace

TEST(PreviewPlan, ImagesUpToTheCapAreDecoded) {
    const preview::Plan small = planFor("image/png", 2000);
    EXPECT_EQ(small.kind, Kind::Image);
    EXPECT_EQ(small.readBytes, 2000u);
    EXPECT_EQ(planFor("image/jpeg", preview::kImageFileBytes).kind, Kind::Image);
}

TEST(PreviewPlan, ImagesOverTheCapGetAnIcon) {
    const preview::Plan big = planFor("image/png", preview::kImageFileBytes + 1);
    EXPECT_EQ(big.kind, Kind::Icon);
    EXPECT_EQ(big.readBytes, 0u);
}

TEST(PreviewPlan, TextReadsOnlyTheFirstBytes) {
    EXPECT_EQ(planFor("text/plain", 100).readBytes, 100u);
    const preview::Plan big = planFor("text/x-c++src", 10 * preview::kTextBytes);
    EXPECT_EQ(big.kind, Kind::Text);
    EXPECT_EQ(big.readBytes, preview::kTextBytes);
}

TEST(PreviewPlan, TextLikeTypesAreText) {
    EXPECT_EQ(planFor("application/json", 50, true).kind, Kind::Text);
    EXPECT_EQ(planFor("application/json", 50, false).kind, Kind::Icon);
}

TEST(PreviewPlan, OtherFilesGetAnIcon) {
    EXPECT_EQ(planFor("application/pdf", 5000).kind, Kind::Icon);
    EXPECT_EQ(planFor("application/octet-stream", 5000).kind, Kind::Icon);
    EXPECT_EQ(planFor("", 5000).kind, Kind::Icon);
}

TEST(PreviewPlan, EmptyFilesAreNotRead) {
    EXPECT_EQ(planFor("text/plain", 0).kind, Kind::Icon);
    EXPECT_EQ(planFor("image/png", 0).kind, Kind::Icon);
}

TEST(PreviewPlan, NonRegularFilesAreNeverRead) {
    // A pipe named like text would block the reader forever.
    const preview::Plan pipe = planFor("text/plain", 10, true, false);
    EXPECT_EQ(pipe.kind, Kind::Icon);
    EXPECT_EQ(pipe.readBytes, 0u);
    EXPECT_EQ(planFor("inode/directory", 4096, false, false).kind, Kind::Icon);
}

TEST(PreviewText, NulByteMeansBinary) {
    EXPECT_TRUE(preview::looksLikeText("hello\nworld"));
    EXPECT_TRUE(preview::looksLikeText(""));
    EXPECT_FALSE(preview::looksLikeText(std::string("ab\0cd", 5)));
}

TEST(PreviewText, CompleteUtf8IsKept) {
    EXPECT_EQ(preview::utf8CompleteLength(""), 0u);
    EXPECT_EQ(preview::utf8CompleteLength("abc"), 3u);
    EXPECT_EQ(preview::utf8CompleteLength("a\xC3\xA9"), 3u);           // é
    EXPECT_EQ(preview::utf8CompleteLength("a\xE2\x82\xAC"), 4u);       // €
    EXPECT_EQ(preview::utf8CompleteLength("a\xF0\x9F\x98\x80"), 5u);   // emoji, 4 bytes
}

TEST(PreviewText, CharacterCutByTheCapIsDropped) {
    EXPECT_EQ(preview::utf8CompleteLength("a\xC3"), 1u);
    EXPECT_EQ(preview::utf8CompleteLength("a\xE2\x82"), 1u);
    EXPECT_EQ(preview::utf8CompleteLength("ab\xF0\x9F\x98"), 2u);
    EXPECT_EQ(preview::utf8CompleteLength("\xF0"), 0u);
}

TEST(PreviewText, StrayContinuationBytesAreKept) {
    EXPECT_EQ(preview::utf8CompleteLength("\x80\x80\x80\x80\x80"), 5u);
}
