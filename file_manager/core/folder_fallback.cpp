#include "folder_fallback.hpp"

fs::path parentFolder(const fs::path& path)
{
    fs::path p = path.lexically_normal();
    if (!p.has_relative_path())
        return {};
    if (!p.has_filename())  // "/a/b/": drop the trailing slash first
        p = p.parent_path();
    return p.parent_path();
}

fs::path folderToShow(const fs::path& path, const std::function<bool(const fs::path&)>& exists)
{
    if (path.empty())
        return {};
    if (exists(path))
        return path;
    const fs::path parent = parentFolder(path);
    return !parent.empty() && exists(parent) ? parent : fs::path();
}
