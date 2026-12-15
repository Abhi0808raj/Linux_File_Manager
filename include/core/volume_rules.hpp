#pragma once

#include <filesystem>

// Rules for the drives shown in the sidebar. Plain C++17: no Qt, no disk.
namespace volume_rules {

// True for a mount point under the usual removable-media folders
// (/Volumes/, /media/, /run/media/, /mnt/): drives the user plugged in or mounted.
bool isExternalVolume(const std::filesystem::path& root);

} // namespace volume_rules
