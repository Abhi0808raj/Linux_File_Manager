#pragma once

#include <filesystem>
#include <string>
#include <system_error>

namespace fs = std::filesystem;

// Creating new files and folders for the New menu and "New Folder".
// Plain C++17: no Qt. Names are UTF-8.
class FileCreation {
public:
    // name, or "name 2", "name 3"... before the extension, whichever is not
    // taken in dir yet: "notes.txt" -> "notes 2.txt". A leading dot (".env")
    // is not an extension. A name is taken if anything has it, including a
    // broken symlink.
    static std::string uniqueFileName(const fs::path& dir, const std::string& name);

    // Creates dir/name as an empty file, or as a copy of templatePath when it
    // is not empty. Never overwrites: fails if anything (even a symlink)
    // already has the name. Returns std::errc::invalid_argument for an empty
    // name, ".", ".." or a name containing '/'; otherwise an errno-based
    // code on failure. A partly written file is removed.
    static std::error_code createFile(const fs::path& dir, const std::string& name,
                                      const fs::path& templatePath = {});

    // Creates the folder at path, with any missing parent folders. Fails
    // (std::errc::file_exists) if the folder already exists.
    static std::error_code createFolder(const fs::path& path);

private:
    FileCreation() = delete;
};
