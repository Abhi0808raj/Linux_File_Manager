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
