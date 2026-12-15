#include "core/workspace_state.hpp"

#include <algorithm>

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

} // namespace workspace
