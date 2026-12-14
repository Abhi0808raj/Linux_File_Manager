#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Paste, delete and rename over FileSystem, for the file view's actions.
// Plain C++17: no Qt. Each call reports what failed instead of stopping.
class FileOperations {
public:
    enum class TransferMode { Copy, Move };

    struct Failure {
        fs::path source;
        fs::path destination;
    };

    // Copies or moves each source to destDir / source.filename(), without
    // overwrite (FileSystem::copy / FileSystem::move defaults). Returns the
    // items that failed, in order.
    static std::vector<Failure> paste(const std::vector<fs::path>& sources,
                                      TransferMode mode, const fs::path& destDir);

    // Removes each path (folders recursively). Returns the paths that failed,
    // including ones that did not exist.
    static std::vector<fs::path> removeAll(const std::vector<fs::path>& paths);

    // Renames path to path.parent_path() / newName via FileSystem::move.
    static bool rename(const fs::path& path, const std::string& newName);

private:
    FileOperations() = delete;
};
