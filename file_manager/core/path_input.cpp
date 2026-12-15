#include "core/path_input.hpp"

#include <filesystem>

namespace path_input {

std::string expandHome(const std::string& typed, const std::string& home)
{
    // Any leading '~' is home, so "~bob" becomes "<home>bob": no other user's home is looked up.
    return !typed.empty() && typed.front() == '~' ? home + typed.substr(1) : typed;
}

std::string cleanPath(const std::string& path)
{
    if (path.empty()) return path;
    std::filesystem::path normal = std::filesystem::path(path).lexically_normal();
    // lexically_normal keeps a trailing slash ("/a/b/"); QDir::cleanPath drops it.
    if (normal.has_relative_path() && !normal.has_filename()) normal = normal.parent_path();
    return normal.empty() ? "." : normal.string();
}

std::vector<std::string> crumbPaths(const std::string& path, const std::string& home)
{
    const std::string clean = cleanPath(path);
    const std::string cleanHome = cleanPath(home);
    const bool inHome = clean == cleanHome || clean.rfind(cleanHome + '/', 0) == 0;
    const std::string base = inHome ? cleanHome : "/";

    std::vector<std::string> paths{base};
    std::string current = base;
    const std::string rest = clean.size() > base.size() ? clean.substr(base.size()) : std::string();
    std::size_t start = 0;
    while (start < rest.size()) {
        std::size_t end = rest.find('/', start);
        if (end == std::string::npos) end = rest.size();
        if (end > start) {
            current = cleanPath(current + '/' + rest.substr(start, end - start));
            paths.push_back(current);
        }
        start = end + 1;
    }
    return paths;
}

} // namespace path_input
