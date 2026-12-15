#include "core/icon_size.hpp"

namespace display {

namespace {
// Indexed by IconSize.
const char* const kNames[] = {"small", "medium", "large"};
const int kPixels[] = {48, 64, 96};
} // namespace

int iconPixels(IconSize size)
{
    return kPixels[int(size)];
}

const char* iconSizeName(IconSize size)
{
    return kNames[int(size)];
}

IconSize parseIconSize(std::string_view name)
{
    for (int i = 0; i < 3; ++i)
        if (name == kNames[i])
            return static_cast<IconSize>(i);
    return IconSize::Medium;
}

} // namespace display
