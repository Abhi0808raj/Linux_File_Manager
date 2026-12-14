// tests/unit/test_file_operations.cpp
//
// FileOperations (core, Qt-free): paste (copy or move into a folder),
// removeAll and rename, each reporting what failed.

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

#include "core/file_operations.hpp"

namespace fs = std::filesystem;
using Mode = FileOperations::TransferMode;

namespace {

class FileOperationsTest : public ::testing::Test {
protected:
    fs::path root;
    fs::path src;   // where pasted items come from
    fs::path dest;  // where they are pasted

    void SetUp() override {
        std::random_device rd;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        root = fs::temp_directory_path()
            / ("fm_unit_file_operations_" + std::to_string(stamp) + "_" + std::to_string(rd()));
        src = root / "src";
        dest = root / "dest";
        fs::create_directories(src);
        fs::create_directories(dest);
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

// --- paste ------------------------------------------------------------------

TEST_F(FileOperationsTest, PasteCopyKeepsTheSources) {
    makeFile(src / "a.txt", "alpha");
    fs::create_directories(src / "folder");
    makeFile(src / "folder" / "inner.txt", "inner");

    const auto failures = FileOperations::paste({src / "a.txt", src / "folder"}, Mode::Copy, dest);

    EXPECT_TRUE(failures.empty());
    EXPECT_EQ(readFile(dest / "a.txt"), "alpha");
    EXPECT_EQ(readFile(dest / "folder" / "inner.txt"), "inner");
    EXPECT_TRUE(fs::exists(src / "a.txt"));
    EXPECT_TRUE(fs::exists(src / "folder" / "inner.txt"));
}

TEST_F(FileOperationsTest, PasteMoveRemovesTheSources) {
    makeFile(src / "a.txt", "alpha");
    fs::create_directories(src / "folder");
    makeFile(src / "folder" / "inner.txt", "inner");

    const auto failures = FileOperations::paste({src / "a.txt", src / "folder"}, Mode::Move, dest);

    EXPECT_TRUE(failures.empty());
    EXPECT_EQ(readFile(dest / "a.txt"), "alpha");
    EXPECT_EQ(readFile(dest / "folder" / "inner.txt"), "inner");
    EXPECT_FALSE(fs::exists(src / "a.txt"));
    EXPECT_FALSE(fs::exists(src / "folder"));
}

TEST_F(FileOperationsTest, PasteReportsAnExistingDestination) {
    makeFile(src / "a.txt", "new");
    makeFile(src / "b.txt", "bravo");
    makeFile(dest / "a.txt", "existing");

    const auto failures = FileOperations::paste({src / "a.txt", src / "b.txt"}, Mode::Copy, dest);

    ASSERT_EQ(failures.size(), 1u);
    EXPECT_EQ(failures[0].source, src / "a.txt");
    EXPECT_EQ(failures[0].destination, dest / "a.txt");
    EXPECT_EQ(readFile(dest / "a.txt"), "existing");  // not overwritten
    EXPECT_EQ(readFile(dest / "b.txt"), "bravo");     // the rest still pasted
}

TEST_F(FileOperationsTest, PasteReportsAMissingSource) {
    for (const Mode mode : {Mode::Copy, Mode::Move}) {
        const auto failures = FileOperations::paste({src / "ghost.txt"}, mode, dest);
        ASSERT_EQ(failures.size(), 1u);
        EXPECT_EQ(failures[0].source, src / "ghost.txt");
        EXPECT_EQ(failures[0].destination, dest / "ghost.txt");
    }
    EXPECT_TRUE(fs::is_empty(dest));
}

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

// FileSystem::move is rename(2), which replaces an existing *file* silently
// (unchanged behavior). It does fail when the name belongs to a non-empty
// folder, which is what this checks.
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
