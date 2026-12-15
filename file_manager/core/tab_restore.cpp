#include "tab_restore.hpp"

#include <algorithm>

RestoredTabs tabsToRestore(const std::vector<fs::path>& folders, int current,
                           const std::function<bool(const fs::path&)>& exists)
{
    RestoredTabs tabs;
    int keptBeforeCurrent = 0;
    for (int i = 0; i < int(folders.size()); ++i) {
        if (!exists(folders[i]))
            continue;
        tabs.folders.push_back(folders[i]);
        if (i < current)
            ++keptBeforeCurrent;
    }
    // Survivors before the saved tab = its new index, or its right neighbour's if it is gone.
    tabs.current = tabs.folders.empty() ? 0 : std::min(keptBeforeCurrent, int(tabs.folders.size()) - 1);
    return tabs;
}
