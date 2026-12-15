#include <gtest/gtest.h>
#include "core/file_system.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

class FileSystemTest : public ::testing::Test {
protected:
    fs::path testDir;

    void SetUp() override {
        testDir = fs::temp_directory_path() / "fm_unit_filesystem";
        fs::remove_all(testDir);
        fs::create_directories(testDir);
    }

    void TearDown() override {
        fs::remove_all(testDir);
    }

    fs::path tmp(const std::string& name) { return testDir / name; }

    void makeFile(const fs::path& p, const std::string& content = "data") {
        std::ofstream f(p, std::ios::binary);
        f.write(content.data(), static_cast<std::streamsize>(content.size()));
        f.close();
        ASSERT_TRUE(f.good()) << "makeFile failed to write: " << p;
    }
};

// --- exists / isDirectory / isFile ---

TEST_F(FileSystemTest, ExistsReturnsTrueForFile) {
    makeFile(tmp("a.txt"));
    EXPECT_TRUE(FileSystem::exists(tmp("a.txt")));
}

TEST_F(FileSystemTest, ExistsReturnsFalseForMissing) {
    EXPECT_FALSE(FileSystem::exists(tmp("ghost.txt")));
}

TEST_F(FileSystemTest, IsDirectoryReturnsTrueForDir) {
    EXPECT_TRUE(FileSystem::isDirectory(testDir));
}

TEST_F(FileSystemTest, IsFileReturnsTrueForRegularFile) {
    makeFile(tmp("reg.txt"));
    EXPECT_TRUE(FileSystem::isFile(tmp("reg.txt")));
}

TEST_F(FileSystemTest, IsFileReturnsFalseForDirectory) {
    EXPECT_FALSE(FileSystem::isFile(testDir));
}

TEST_F(FileSystemTest, IsDirectoryReturnsFalseForFile) {
    makeFile(tmp("notdir.txt"));
    EXPECT_FALSE(FileSystem::isDirectory(tmp("notdir.txt")));
}

// --- createDirectory ---

TEST_F(FileSystemTest, CreateDirectoryCreatesNestedPath) {
    auto nested = tmp("a") / "b" / "c";
    EXPECT_TRUE(FileSystem::createDirectory(nested));
    EXPECT_TRUE(fs::is_directory(nested));
}

TEST_F(FileSystemTest, CreateDirectoryReturnsFalseForExistingDir) {
    // create_directories returns 0 for an already-existing path — implementation returns false
    EXPECT_FALSE(FileSystem::createDirectory(testDir));
}

// --- copy ---

TEST_F(FileSystemTest, CopyCreatesDestinationWithSameContent) {
    makeFile(tmp("src.txt"), "hello copy");
    EXPECT_TRUE(FileSystem::copy(tmp("src.txt"), tmp("dst.txt")));
    EXPECT_TRUE(fs::exists(tmp("dst.txt")));
    auto content = FileSystem::readFile(tmp("dst.txt"));
    ASSERT_TRUE(content.has_value());
    EXPECT_EQ(*content, "hello copy");
}

TEST_F(FileSystemTest, CopyFailsWithoutOverwriteWhenDestExists) {
    makeFile(tmp("src.txt"), "new");
    makeFile(tmp("dst.txt"), "original");
    EXPECT_FALSE(FileSystem::copy(tmp("src.txt"), tmp("dst.txt"), false));
    // destination content must be unchanged
    auto content = FileSystem::readFile(tmp("dst.txt"));
    ASSERT_TRUE(content.has_value());
    EXPECT_EQ(*content, "original");
}

TEST_F(FileSystemTest, CopyOverwritesExistingWhenFlagSet) {
    makeFile(tmp("src.txt"), "updated");
    makeFile(tmp("dst.txt"), "stale");
    EXPECT_TRUE(FileSystem::copy(tmp("src.txt"), tmp("dst.txt"), true));
    auto content = FileSystem::readFile(tmp("dst.txt"));
    ASSERT_TRUE(content.has_value());
    EXPECT_EQ(*content, "updated");
}

// --- move ---

TEST_F(FileSystemTest, MoveRemovesSourceAndCreatesDestination) {
    makeFile(tmp("msrc.txt"), "moving");
    EXPECT_TRUE(FileSystem::move(tmp("msrc.txt"), tmp("mdst.txt")));
    EXPECT_FALSE(fs::exists(tmp("msrc.txt")));
    EXPECT_TRUE(fs::exists(tmp("mdst.txt")));
}

TEST_F(FileSystemTest, MoveOverwritesExistingWhenFlagSet) {
    makeFile(tmp("msrc2.txt"), "moved");
    makeFile(tmp("mdst2.txt"), "overwritten");
    EXPECT_TRUE(FileSystem::move(tmp("msrc2.txt"), tmp("mdst2.txt"), true));
    EXPECT_FALSE(fs::exists(tmp("msrc2.txt")));
    auto content = FileSystem::readFile(tmp("mdst2.txt"));
    ASSERT_TRUE(content.has_value());
    EXPECT_EQ(*content, "moved");
}

TEST_F(FileSystemTest, MoveWithoutOverwriteRefusesAnExistingDestination) {
    makeFile(tmp("msrc3.txt"), "source");
    makeFile(tmp("mdst3.txt"), "keep me");
    EXPECT_FALSE(FileSystem::move(tmp("msrc3.txt"), tmp("mdst3.txt")));
    EXPECT_EQ(FileSystem::readFile(tmp("msrc3.txt")).value_or(""), "source");
    EXPECT_EQ(FileSystem::readFile(tmp("mdst3.txt")).value_or(""), "keep me");
}

// --- remove ---

TEST_F(FileSystemTest, RemoveDeletesFile) {
    makeFile(tmp("del.txt"));
    EXPECT_TRUE(FileSystem::remove(tmp("del.txt")));
    EXPECT_FALSE(fs::exists(tmp("del.txt")));
}

TEST_F(FileSystemTest, RemoveDeletesDirectoryRecursively) {
    auto dir = tmp("subdir");
    fs::create_directories(dir);
    makeFile(dir / "nested.txt");
    EXPECT_TRUE(FileSystem::remove(dir));
    EXPECT_FALSE(fs::exists(dir));
}

TEST_F(FileSystemTest, RemoveReturnsFalseForNonexistentPath) {
    EXPECT_FALSE(FileSystem::remove(tmp("never_existed.txt")));
}

// --- readFile / writeFile ---

TEST_F(FileSystemTest, ReadFileReturnsContent) {
    makeFile(tmp("read.txt"), "read me");
    auto content = FileSystem::readFile(tmp("read.txt"));
    ASSERT_TRUE(content.has_value());
    EXPECT_EQ(*content, "read me");
}

TEST_F(FileSystemTest, ReadFileReturnsNulloptForMissingFile) {
    EXPECT_FALSE(FileSystem::readFile(tmp("nosuchfile.txt")).has_value());
}

TEST_F(FileSystemTest, WriteFilePersistsContent) {
    EXPECT_TRUE(FileSystem::writeFile(tmp("written.txt"), "persist me"));
    auto content = FileSystem::readFile(tmp("written.txt"));
    ASSERT_TRUE(content.has_value());
    EXPECT_EQ(*content, "persist me");
}

// --- fileSize ---

TEST_F(FileSystemTest, FileSizeReturnsCorrectByteCount) {
    makeFile(tmp("size.txt"), "12345");
    auto size = FileSystem::fileSize(tmp("size.txt"));
    ASSERT_TRUE(size.has_value());
    EXPECT_EQ(*size, 5u);
}

TEST_F(FileSystemTest, FileSizeReturnsNulloptForMissingFile) {
    EXPECT_FALSE(FileSystem::fileSize(tmp("nofile.txt")).has_value());
}

// --- permissions ---

TEST_F(FileSystemTest, PermissionsReturnsTheModeBits) {
    makeFile(tmp("mode.txt"));
    fs::permissions(tmp("mode.txt"), fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read);
    EXPECT_EQ(FileSystem::permissions(tmp("mode.txt")), 0640u);
}

TEST_F(FileSystemTest, PermissionsKeepsSetuidSetgidAndSticky) {
    fs::create_directory(tmp("sticky"));
    fs::permissions(tmp("sticky"), fs::perms::owner_all | fs::perms::sticky_bit);
    EXPECT_EQ(FileSystem::permissions(tmp("sticky")), 01700u);
}

TEST_F(FileSystemTest, PermissionsReturnsNulloptForMissingPath) {
    EXPECT_EQ(FileSystem::permissions(tmp("ghost.txt")), std::nullopt);
}

// --- fileTimeToUnixMillis (pure) ---

TEST(FileTimeToUnixMillis, ZeroIsTheEpoch) {
    EXPECT_EQ(fileTimeToUnixMillis(fs::file_time_type{}), 0);
}

TEST(FileTimeToUnixMillis, ReadsTheFileClockCountAsUnixTime) {
    const fs::file_time_type t{std::chrono::seconds(1'700'000'000)};
    EXPECT_EQ(fileTimeToUnixMillis(t), 1'700'000'000'000);
}

TEST(FileTimeToUnixMillis, DropsSubMillisecondParts) {
    const fs::file_time_type t{std::chrono::microseconds(1'999)};
    EXPECT_EQ(fileTimeToUnixMillis(t), 1);
}

TEST(FileTimeToUnixMillis, TruncatesTowardZeroBeforeTheEpoch) {
    const fs::file_time_type t{std::chrono::microseconds(-1'999)};
    EXPECT_EQ(fileTimeToUnixMillis(t), -1);
}

#if defined(_LIBCPP_VERSION)
// libc++ file clock shares the Unix epoch; libstdc++'s does not (known bug on Linux).
TEST(FileTimeToUnixMillis, MatchesSystemClockOnLibcxx) {
    const auto sys = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now().time_since_epoch()).count();
    EXPECT_NEAR(static_cast<double>(fileTimeToUnixMillis(fs::file_time_type::clock::now())),
                static_cast<double>(sys), 5000.0);
}
#endif
