#pragma once

#include <string>
#include <vector>

// Rules for paths typed in the location field and for the breadcrumb.
// Pure string work: no disk, no Qt. Paths use '/'.
namespace path_input {

// A leading '~' stands for home ("~/Music" -> "<home>/Music").
std::string expandHome(const std::string& typed, const std::string& home);

// No ".", ".." ("/.." is "/"), doubled or trailing '/'; empty stays empty, "a/.." is ".".
std::string cleanPath(const std::string& path);

// Breadcrumb targets for a folder: home (when the folder is in it) or "/"
// first, then each folder below it down to the folder itself.
std::vector<std::string> crumbPaths(const std::string& path, const std::string& home);

} // namespace path_input
