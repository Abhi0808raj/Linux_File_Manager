#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Delete and rename over FileSystem, for the file view's actions. (Paste is
// transfer::run, in the background.) Plain C++17: no Qt. Each call reports
// what failed instead of stopping.
class FileOperations {
public:
    // Removes each path (folders recursively). Returns the paths that failed,
    // including ones that did not exist.
    static std::vector<fs::path> removeAll(const std::vector<fs::path>& paths);

    // Renames path to path.parent_path() / newName via FileSystem::move.
    // Fails, changing nothing, if newName is not FileCreation::isValidName.
    static bool rename(const fs::path& path, const std::string& newName);

private:
    FileOperations() = delete;
};
