#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

// What the preview pane shows for one item, and how much of it to read.
// Plain C++17: no Qt, no I/O. The preview controller reads and decodes.
namespace preview {

// The first bytes of a text file shown in the pane.
inline constexpr std::uint64_t kTextBytes = 16 * 1024;
// Bigger image files get an icon: decoding them would cost too much memory and time.
inline constexpr std::uint64_t kImageFileBytes = 32 * 1024 * 1024;
// Images are decoded no larger than this on their longer side.
inline constexpr int kImageSide = 1024;

enum class Kind { Icon, Image, Text };

struct Item {
    bool regularFile = false;  // false for folders, pipes, devices and sockets
    std::string_view mime;     // e.g. "image/png", "text/plain"
    bool textLike = false;     // the mime type is a kind of text/plain (JSON, scripts...)
    std::uint64_t size = 0;
};

struct Plan {
    Kind kind = Kind::Icon;
    std::uint64_t readBytes = 0;  // bytes to read for Image and Text; 0 for Icon
};

Plan plan(const Item& item);

// Text has no NUL bytes; anything with one is shown as an icon instead.
bool looksLikeText(std::string_view sample);

// Length of sample without a UTF-8 character cut off at its end by the byte cap.
std::size_t utf8CompleteLength(std::string_view sample);

} // namespace preview
