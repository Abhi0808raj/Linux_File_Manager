#include "core/volume_rules.hpp"

#include <string>

namespace volume_rules {

bool isExternalVolume(const std::filesystem::path& root)
{
    const std::string s = root.string();
    for (const char* prefix : {"/Volumes/", "/media/", "/run/media/", "/mnt/"})
        if (s.rfind(prefix, 0) == 0) return true;
    return false;
}

} // namespace volume_rules
