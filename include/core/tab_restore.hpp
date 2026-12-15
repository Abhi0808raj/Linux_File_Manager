#pragma once

#include <filesystem>
#include <functional>
#include <vector>

namespace fs = std::filesystem;

struct RestoredTabs {
    std::vector<fs::path> folders;
    int current = 0;
};

// The saved tabs still worth opening: folders that no longer exist are dropped.
// The selected tab stays on the same folder if it survived; otherwise the tab
// that took its place (as when closing it), within range. Empty if none survive.
RestoredTabs tabsToRestore(const std::vector<fs::path>& folders, int current,
                           const std::function<bool(const fs::path&)>& exists);
