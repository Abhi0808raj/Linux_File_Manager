#pragma once

#include <filesystem>
#include <functional>

namespace fs = std::filesystem;

// The folder above path ("/a/b/" -> "/a"); empty for a root or an empty path.
fs::path parentFolder(const fs::path& path);

// The folder to show when reloading path, which may have been deleted since:
// path if it exists, else its parent if that exists, else empty (stay put).
// Only the parent is tried, as the QDir::cdUp loop this replaces did.
fs::path folderToShow(const fs::path& path, const std::function<bool(const fs::path&)>& exists);
