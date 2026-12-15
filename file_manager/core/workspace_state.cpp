#include "core/workspace_state.hpp"

#include <algorithm>
#include <iterator>

namespace workspace {

const char* viewModeName(bool grid)
{
    return grid ? "grid" : "list";
}

bool parseGridView(std::string_view name)
{
    return name == "grid";
}

int clampPreviewWidth(int saved, int available)
{
    if (saved <= 0 || available <= 0)
        return 0;
    const int most = available / 2;
    return std::clamp(saved, std::min(200, most), most);
}

namespace {
// Indexed by SortBy.
const char* const kSortNames[] = {"name-asc",  "name-desc",  "size-asc",     "size-desc",
                                  "kind-asc",  "kind-desc",  "modified-asc", "modified-desc"};
} // namespace

int sortColumn(SortBy sort)
{
    return int(sort) / 2;
}

bool sortDescending(SortBy sort)
{
    return int(sort) % 2 == 1;
}

const char* sortByName(SortBy sort)
{
    return kSortNames[int(sort)];
}

SortBy parseSortBy(std::string_view name)
{
    for (size_t i = 0; i < std::size(kSortNames); ++i)
        if (name == kSortNames[i])
            return SortBy(i);
    return SortBy::NameAsc;
}

SortBy sortByFor(int column, bool descending)
{
    if (column < 0 || column > 3)
        column = 0;
    return SortBy(column * 2 + (descending ? 1 : 0));
}

namespace {
struct ParsedEntry {
    std::string_view folder;
    FolderView view;
};

std::optional<ParsedEntry> parseEntry(std::string_view entry)
{
    const size_t first = entry.find('|');
    if (first == std::string_view::npos)
        return std::nullopt;
    const size_t second = entry.find('|', first + 1);
    if (second == std::string_view::npos)
        return std::nullopt;
    const std::string_view mode = entry.substr(0, first);
    const std::string_view sort = entry.substr(first + 1, second - first - 1);
    if (mode != viewModeName(true) && mode != viewModeName(false))
        return std::nullopt;
    const SortBy parsed = parseSortBy(sort);
    if (sort != sortByName(parsed))
        return std::nullopt;
    return ParsedEntry{entry.substr(second + 1), FolderView{parseGridView(mode), parsed}};
}
} // namespace

std::string folderViewEntry(const std::string& folder, const FolderView& view)
{
    return std::string(viewModeName(view.grid)) + "|" + sortByName(view.sort) + "|" + folder;
}

std::optional<FolderView> findFolderView(const std::vector<std::string>& entries,
                                         const std::string& folder)
{
    for (const std::string& entry : entries)
        if (const auto parsed = parseEntry(entry); parsed && parsed->folder == folder)
            return parsed->view;
    return std::nullopt;
}

std::vector<std::string> rememberFolderView(std::vector<std::string> entries,
                                            const std::string& folder, const FolderView& view,
                                            size_t cap)
{
    entries.erase(std::remove_if(entries.begin(), entries.end(),
                                 [&](const std::string& entry) {
                                     const auto parsed = parseEntry(entry);
                                     return !parsed || parsed->folder == folder;
                                 }),
                  entries.end());
    entries.insert(entries.begin(), folderViewEntry(folder, view));
    if (entries.size() > cap)
        entries.resize(cap);
    return entries;
}

namespace {
// Indexed by logical column.
const char* const kColumnNames[] = {"name", "size", "kind", "modified"};
} // namespace

Columns parseVisibleColumns(std::string_view saved)
{
    if (saved.empty())
        return {true, true, true, true};
    Columns columns{};
    while (!saved.empty()) {
        const size_t comma = saved.find(',');
        const std::string_view name = saved.substr(0, comma);
        for (size_t i = 0; i < std::size(kColumnNames); ++i)
            if (name == kColumnNames[i])
                columns[i] = true;
        saved = comma == std::string_view::npos ? std::string_view() : saved.substr(comma + 1);
    }
    columns[0] = true;
    return columns;
}

std::string visibleColumnsText(const Columns& columns)
{
    std::string text = kColumnNames[0];  // always, so the text is never empty
    for (size_t i = 1; i < std::size(kColumnNames); ++i)
        if (columns[i])
            text += std::string(",") + kColumnNames[i];
    return text;
}

} // namespace workspace
