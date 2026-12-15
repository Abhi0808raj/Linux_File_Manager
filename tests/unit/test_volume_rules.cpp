#include <gtest/gtest.h>

#include "core/volume_rules.hpp"

using volume_rules::isExternalVolume;

TEST(VolumeRules, RemovableMediaFoldersAreExternal)
{
    EXPECT_TRUE(isExternalVolume("/Volumes/USB"));
    EXPECT_TRUE(isExternalVolume("/media/usb"));
    EXPECT_TRUE(isExternalVolume("/media/alice/My Disk"));
    EXPECT_TRUE(isExternalVolume("/run/media/alice/USB"));
    EXPECT_TRUE(isExternalVolume("/mnt/data"));
}

TEST(VolumeRules, SystemMountsAreNotExternal)
{
    EXPECT_FALSE(isExternalVolume("/"));
    EXPECT_FALSE(isExternalVolume("/home"));
    EXPECT_FALSE(isExternalVolume("/boot/efi"));
    EXPECT_FALSE(isExternalVolume("/System/Volumes/Data"));  // macOS data volume
    EXPECT_FALSE(isExternalVolume("/run/user/1000"));
}

// Only something mounted inside those folders counts, not the folder itself.
TEST(VolumeRules, MediaFolderItselfIsNotExternal)
{
    EXPECT_FALSE(isExternalVolume("/Volumes"));
    EXPECT_FALSE(isExternalVolume("/media"));
    EXPECT_FALSE(isExternalVolume("/run/media"));
    EXPECT_FALSE(isExternalVolume("/mnt"));
}

TEST(VolumeRules, PrefixMustMatchWholeFolderNameAndCase)
{
    EXPECT_FALSE(isExternalVolume("/mediafiles/x"));
    EXPECT_FALSE(isExternalVolume("/mntx/data"));
    EXPECT_FALSE(isExternalVolume("/volumes/USB"));
    EXPECT_FALSE(isExternalVolume("/home/alice/media/x"));
    EXPECT_FALSE(isExternalVolume("media/usb"));  // relative
    EXPECT_FALSE(isExternalVolume(""));
}
