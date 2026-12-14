#include "file_operations.hpp"

#include "file_creation.hpp"
#include "file_system.hpp"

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
    // A name like "../a.txt" would move the item to another folder.
    if (!FileCreation::isValidName(newName))
        return false;
    return FileSystem::move(path, path.parent_path() / newName);
}
