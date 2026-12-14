#include "file_operations.hpp"

#include "file_system.hpp"

std::vector<FileOperations::Failure> FileOperations::paste(
    const std::vector<fs::path>& sources, TransferMode mode, const fs::path& destDir)
{
    std::vector<Failure> failures;
    for (const fs::path& source : sources) {
        const fs::path destination = destDir / source.filename();
        const bool ok = mode == TransferMode::Copy
            ? FileSystem::copy(source, destination)
            : FileSystem::move(source, destination);
        if (!ok)
            failures.push_back({source, destination});
    }
    return failures;
}

std::vector<fs::path> FileOperations::removeAll(const std::vector<fs::path>& paths)
{
    std::vector<fs::path> failures;
    for (const fs::path& path : paths) {
        if (!FileSystem::remove(path))
            failures.push_back(path);
    }
    return failures;
}

bool FileOperations::rename(const fs::path& path, const std::string& newName)
{
    return FileSystem::move(path, path.parent_path() / newName);
}
