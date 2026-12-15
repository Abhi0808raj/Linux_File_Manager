#include "core/path_input.hpp"


namespace path_input {

std::string expandHome(const std::string& typed, const std::string& home)
{
    // Any leading '~' is home, so "~bob" becomes "<home>bob": no other user's home is looked up.
    return !typed.empty() && typed.front() == '~' ? home + typed.substr(1) : typed;
}

std::string cleanPath(const std::string& path)
{
    if (path.empty()) return path;
    const bool absolute = path.front() == '/';
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (start <= path.size()) {
        std::size_t end = path.find('/', start);
        if (end == std::string::npos) end = path.size();
        const std::string part = path.substr(start, end - start);
        if (part == "..") {
            // Like QDir::cleanPath, a ".." that has nothing to cancel stays, even after "/".
            if (!parts.empty() && parts.back() != "..") parts.pop_back();
            else parts.push_back(part);
        } else if (!part.empty() && part != ".") {
            parts.push_back(part);
        }
        start = end + 1;
    }
    std::string clean = absolute ? "/" : "";
    for (const std::string& part : parts) {
        if (!clean.empty() && clean.back() != '/') clean += '/';
        clean += part;
    }
    return clean.empty() ? "." : clean;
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
