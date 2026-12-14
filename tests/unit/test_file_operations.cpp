// tests/unit/test_file_operations.cpp
//
// FileOperations (core, Qt-free): removeAll and rename, each reporting
// what failed. Copy and move are transfer::run (test_file_transfer).

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "core/file_operations.hpp"

namespace fs = std::filesystem;

namespace {

class FileOperationsTest : public ::testing::Test {
protected:
    fs::path root;
    fs::path src;   // where the test files live

    void SetUp() override {
        std::random_device rd;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        root = fs::temp_directory_path()
            / ("fm_unit_file_operations_" + std::to_string(stamp) + "_" + std::to_string(rd()));
        src = root / "src";
        fs::create_directories(src);
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove_all(root, ec);
    }

    static void makeFile(const fs::path& path, const std::string& data = "data") {
        std::ofstream f(path, std::ios::binary);
        f.write(data.data(), static_cast<std::streamsize>(data.size()));
        f.close();
        ASSERT_TRUE(f.good()) << path;
    }

    static std::string readFile(const fs::path& path) {
        std::ifstream f(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }
};

} // namespace

// --- removeAll --------------------------------------------------------------

TEST_F(FileOperationsTest, RemoveAllRemovesFilesAndFoldersAndReportsMissingPaths) {
    makeFile(src / "a.txt");
    fs::create_directories(src / "folder" / "sub");
    makeFile(src / "folder" / "sub" / "inner.txt");

    const auto failures =
        FileOperations::removeAll({src / "a.txt", src / "folder", src / "ghost.txt"});

    ASSERT_EQ(failures.size(), 1u);
    EXPECT_EQ(failures[0], src / "ghost.txt");
    EXPECT_FALSE(fs::exists(src / "a.txt"));
    EXPECT_FALSE(fs::exists(src / "folder"));
}

TEST_F(FileOperationsTest, RemoveAllOfNothingFailsNothing) {
    EXPECT_TRUE(FileOperations::removeAll({}).empty());
}

// --- rename -----------------------------------------------------------------

TEST_F(FileOperationsTest, RenameRenamesInPlace) {
    makeFile(src / "old.txt", "content");

    EXPECT_TRUE(FileOperations::rename(src / "old.txt", "new.txt"));

    EXPECT_FALSE(fs::exists(src / "old.txt"));
    EXPECT_EQ(readFile(src / "new.txt"), "content");
}

TEST_F(FileOperationsTest, RenameToATakenFileNameFailsAndKeepsBothFiles) {
    makeFile(src / "a.txt", "a");
    makeFile(src / "b.txt", "b");

    EXPECT_FALSE(FileOperations::rename(src / "a.txt", "b.txt"));

    EXPECT_EQ(readFile(src / "a.txt"), "a");
    EXPECT_EQ(readFile(src / "b.txt"), "b");
}

TEST_F(FileOperationsTest, RenameToAnEmptyFolderNameFails) {
    makeFile(src / "a.txt", "a");
    fs::create_directories(src / "b");

    EXPECT_FALSE(FileOperations::rename(src / "a.txt", "b"));

    EXPECT_EQ(readFile(src / "a.txt"), "a");
    EXPECT_TRUE(fs::is_directory(src / "b"));
}

// On a case-insensitive disk (default macOS) "A.txt" already "exists": it is a.txt itself.
TEST_F(FileOperationsTest, RenameThatOnlyChangesCaseWorks) {
    makeFile(src / "a.txt", "content");

    EXPECT_TRUE(FileOperations::rename(src / "a.txt", "A.txt"));

    std::vector<std::string> names;
    for (const auto& e : fs::directory_iterator(src))
        names.push_back(e.path().filename().string());
    EXPECT_EQ(names, std::vector<std::string>{"A.txt"});
    EXPECT_EQ(readFile(src / "A.txt"), "content");
}

TEST_F(FileOperationsTest, RenameToANonEmptyFolderNameFails) {
    fs::create_directories(src / "a");
    makeFile(src / "a" / "keep.txt", "a");
    fs::create_directories(src / "b");
    makeFile(src / "b" / "keep.txt", "b");

    EXPECT_FALSE(FileOperations::rename(src / "a", "b"));

    EXPECT_EQ(readFile(src / "a" / "keep.txt"), "a");
    EXPECT_EQ(readFile(src / "b" / "keep.txt"), "b");
}

TEST_F(FileOperationsTest, RenameOfAMissingPathFails) {
    EXPECT_FALSE(FileOperations::rename(src / "ghost.txt", "new.txt"));
    EXPECT_FALSE(fs::exists(src / "new.txt"));
}

// A name with '/' must not move the file into another folder.
TEST_F(FileOperationsTest, RenameRefusesANameWithASlash) {
    makeFile(src / "old.txt", "content");
    fs::create_directories(src / "sub");

    EXPECT_FALSE(FileOperations::rename(src / "old.txt", "../a.txt"));
    EXPECT_FALSE(FileOperations::rename(src / "old.txt", "sub/a.txt"));

    EXPECT_EQ(readFile(src / "old.txt"), "content");
    EXPECT_FALSE(fs::exists(root / "a.txt"));
    EXPECT_FALSE(fs::exists(src / "sub" / "a.txt"));
}

TEST_F(FileOperationsTest, RenameRefusesEmptyDotAndDotDot) {
    makeFile(src / "old.txt", "content");

    EXPECT_FALSE(FileOperations::rename(src / "old.txt", ""));
    EXPECT_FALSE(FileOperations::rename(src / "old.txt", "."));
    EXPECT_FALSE(FileOperations::rename(src / "old.txt", ".."));

    EXPECT_EQ(readFile(src / "old.txt"), "content");
}
