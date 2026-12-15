#include "core/display_rules.hpp"
#include "core/path_input.hpp"

#include <cstdio>
#include <cstring>

namespace display {

namespace {

fs::path clean(const fs::path& path)
{
    return path_input::cleanPath(path.string());
}

bool isRoot(const fs::path& cleaned)
{
    return cleaned.has_root_directory() && !cleaned.has_relative_path();
}

} // namespace

SizeParts sizeParts(std::int64_t bytes)
{
    if (bytes < 0) bytes = 0;
    if (bytes < 1000) return {-1, static_cast<double>(bytes), 0};

    double value = static_cast<double>(bytes);
    int unit = -1;
    while (value >= 1000.0 && unit < 4) {
        value /= 1000.0;
        ++unit;
    }
    // 999.96 KB rounds to "1000 KB"; show it as "1.0 MB" instead.
    if (value >= 999.5 && unit < 4) {
        value /= 1000.0;
        ++unit;
    }
    if (value >= 9.95) return {unit, value, 0};

    // Round the way the text will be printed, so "2.0" is caught exactly.
    char text[32];
    std::snprintf(text, sizeof text, "%.1f", value);
    const bool wholeNumber = text[std::strlen(text) - 1] == '0';
    return {unit, value, wholeNumber ? 0 : 1};
}

FolderLabel folderLabel(const fs::path& folder, const fs::path& home)
{
    const fs::path cleaned = clean(folder);
    if (cleaned == clean(home)) return {FolderKind::Home, {}};
    if (isRoot(cleaned)) return {FolderKind::Root, {}};
    const fs::path name = cleaned.filename();
    return {FolderKind::Named, name.empty() ? cleaned : name};
}

fs::path placeParent(const fs::path& folder, const fs::path& home)
{
    const fs::path cleaned = clean(folder);
    if (cleaned == clean(home) || isRoot(cleaned)) return {};
    return cleaned.parent_path();
}

bool sortsBefore(bool leftIsDir, bool rightIsDir, int columnOrder, int nameOrder,
                 bool descending, bool foldersFirst)
{
    if (foldersFirst && leftIsDir != rightIsDir)
        return leftIsDir != descending;
    if (columnOrder != 0)
        return columnOrder < 0;
    return nameOrder < 0;
}

std::int64_t sizeSortKey(bool isDir, std::int64_t bytes)
{
    return isDir ? -1 : bytes;
}

} // namespace display
