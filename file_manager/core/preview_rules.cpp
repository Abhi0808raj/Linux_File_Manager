#include "core/preview_rules.hpp"

#include <algorithm>

namespace preview {

Plan plan(const Item& item)
{
    // Opening a pipe or device can block forever, so only regular files are read.
    if (!item.regularFile || item.size == 0)
        return {};
    if (item.mime.substr(0, 6) == "image/")
        return item.size <= kImageFileBytes ? Plan{Kind::Image, item.size} : Plan{};
    if (item.mime.substr(0, 5) == "text/" || item.textLike)
        return {Kind::Text, std::min(item.size, kTextBytes)};
    return {};
}

bool looksLikeText(std::string_view sample)
{
    return sample.find('\0') == std::string_view::npos;
}

std::size_t utf8CompleteLength(std::string_view sample)
{
    // Walk back over at most 3 continuation bytes (10xxxxxx) to the last lead byte.
    std::size_t lead = sample.size();
    for (int back = 0; back < 4 && lead > 0; ++back) {
        const auto byte = static_cast<unsigned char>(sample[--lead]);
        if ((byte & 0xC0) != 0x80) {
            const std::size_t length = byte >= 0xF0 ? 4 : byte >= 0xE0 ? 3 : byte >= 0xC0 ? 2 : 1;
            return lead + length <= sample.size() ? sample.size() : lead;
        }
    }
    return sample.size();  // only continuation bytes: not UTF-8, keep it all
}

} // namespace preview
