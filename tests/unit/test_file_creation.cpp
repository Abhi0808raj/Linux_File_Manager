// tests/unit/test_file_creation.cpp
//
// FileCreation (core, Qt-free): unique names for the New menu, creating
// files (empty or from a template) without overwriting, and new folders.

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

#include "core/file_creation.hpp"

namespace fs = std::filesystem;

namespace {

class FileCreationTest : public ::testing::Test {
protected:
    fs::path dir;        // where files are created
    fs::path templates;  // where template files live

    void SetUp() override {
        std::random_device rd;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path root = fs::temp_directory_path()
            / ("fm_unit_file_creation_" + std::to_string(stamp) + "_" + std::to_string(rd()));
        dir = root / "dir";
        templates = root / "templates";
        fs::create_directories(dir);
        fs::create_directories(templates);
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove_all(dir.parent_path(), ec);
    }

    static bool writeFile(const fs::path& path, const std::string& data) {
        std::ofstream f(path, std::ios::binary);
        f.write(data.data(), static_cast<std::streamsize>(data.size()));
        f.close();
        return f.good();
    }

    static std::string readFile(const fs::path& path) {
        std::ifstream f(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }

    bool dirIsEmpty() const { return fs::is_empty(dir); }
};

} // namespace

// --- uniqueFileName ---------------------------------------------------------

TEST_F(FileCreationTest, UniqueFileNameKeepsAFreeName) {
    EXPECT_EQ(FileCreation::uniqueFileName(dir, "notes.txt"), "notes.txt");
}

TEST_F(FileCreationTest, UniqueFileNameNumbersBeforeTheExtension) {
    ASSERT_TRUE(writeFile(dir / "notes.txt", "a"));
    EXPECT_EQ(FileCreation::uniqueFileName(dir, "notes.txt"), "notes 2.txt");

    ASSERT_TRUE(writeFile(dir / "notes 2.txt", "b"));
    EXPECT_EQ(FileCreation::uniqueFileName(dir, "notes.txt"), "notes 3.txt");
}

TEST_F(FileCreationTest, UniqueFileNameWithoutExtensionOrWithLeadingDot) {
    ASSERT_TRUE(writeFile(dir / "README", ""));
    ASSERT_TRUE(writeFile(dir / ".env", ""));
    EXPECT_EQ(FileCreation::uniqueFileName(dir, "README"), "README 2");
    EXPECT_EQ(FileCreation::uniqueFileName(dir, ".env"), ".env 2");
}

TEST_F(FileCreationTest, UniqueFileNameTreatsFoldersAsTaken) {
    ASSERT_TRUE(fs::create_directory(dir / "Untitled"));
    EXPECT_EQ(FileCreation::uniqueFileName(dir, "Untitled"), "Untitled 2");
}

TEST_F(FileCreationTest, UniqueFileNameTreatsBrokenSymlinksAsTaken) {
    fs::create_symlink(dir / "nowhere", dir / "link.txt");
    ASSERT_FALSE(fs::exists(dir / "link.txt"));  // the link is broken
    EXPECT_EQ(FileCreation::uniqueFileName(dir, "link.txt"), "link 2.txt");
}

// --- createFile -------------------------------------------------------------

TEST_F(FileCreationTest, CreateFileMakesAnEmptyFile) {
    const std::error_code ec = FileCreation::createFile(dir, "New Text Document.txt");
    ASSERT_FALSE(ec) << ec.message();
    EXPECT_TRUE(fs::is_regular_file(dir / "New Text Document.txt"));
    EXPECT_EQ(fs::file_size(dir / "New Text Document.txt"), 0u);
}

TEST_F(FileCreationTest, CreateFileCopiesTheTemplate) {
    const std::string body("# Meeting notes\n\n- \n");
    const fs::path templatePath = templates / "Notes.md";
    ASSERT_TRUE(writeFile(templatePath, body));

    const std::error_code ec = FileCreation::createFile(dir, "Monday.md", templatePath);
    ASSERT_FALSE(ec) << ec.message();
    EXPECT_EQ(readFile(dir / "Monday.md"), body);
    EXPECT_EQ(readFile(templatePath), body);  // template untouched
}

TEST_F(FileCreationTest, CreateFileCopiesATemplateLargerThanOneChunk) {
    std::string body;
    for (int i = 0; body.size() < 200 * 1024; ++i)
        body += "line " + std::to_string(i) + "\n";
    const fs::path templatePath = templates / "big.txt";
    ASSERT_TRUE(writeFile(templatePath, body));

    ASSERT_FALSE(FileCreation::createFile(dir, "copy.txt", templatePath));
    EXPECT_EQ(readFile(dir / "copy.txt"), body);
}

TEST_F(FileCreationTest, CreateFileNeverOverwrites) {
    ASSERT_TRUE(writeFile(dir / "keep.txt", "original"));
    const std::error_code ec = FileCreation::createFile(dir, "keep.txt");
    EXPECT_TRUE(ec);
    EXPECT_FALSE(ec.message().empty());
    EXPECT_EQ(readFile(dir / "keep.txt"), "original");
}

TEST_F(FileCreationTest, CreateFileDoesNotFollowABrokenSymlink) {
    fs::create_symlink(dir / "target.txt", dir / "link.txt");
    EXPECT_TRUE(FileCreation::createFile(dir, "link.txt"));
    EXPECT_FALSE(fs::exists(dir / "target.txt"));
}

TEST_F(FileCreationTest, CreateFileRejectsInvalidNames) {
    for (const std::string name : {"", ".", "..", "a/b.txt"}) {
        const std::error_code ec = FileCreation::createFile(dir, name);
        EXPECT_TRUE(ec) << name;
        EXPECT_EQ(ec, std::errc::invalid_argument) << name;
    }
    EXPECT_TRUE(dirIsEmpty());
}

TEST_F(FileCreationTest, CreateFileWithMissingTemplateCreatesNothing) {
    EXPECT_TRUE(FileCreation::createFile(dir, "x.docx", dir / "missing.docx"));
    EXPECT_FALSE(fs::exists(dir / "x.docx"));
}

TEST_F(FileCreationTest, CreateFileWithFolderAsTemplateCreatesNothing) {
    EXPECT_TRUE(FileCreation::createFile(dir, "x.txt", templates));
    EXPECT_FALSE(fs::exists(dir / "x.txt"));
}

// --- createFolder -----------------------------------------------------------

TEST_F(FileCreationTest, CreateFolderMakesNestedFolders) {
    const std::error_code ec = FileCreation::createFolder(dir / "a" / "b");
    ASSERT_FALSE(ec) << ec.message();
    EXPECT_TRUE(fs::is_directory(dir / "a" / "b"));
}

TEST_F(FileCreationTest, CreateFolderFailsIfTheFolderExists) {
    ASSERT_TRUE(fs::create_directory(dir / "New Folder"));
    EXPECT_TRUE(FileCreation::createFolder(dir / "New Folder"));
}

TEST_F(FileCreationTest, CreateFolderFailsIfAFileHasTheName) {
    ASSERT_TRUE(writeFile(dir / "taken", "x"));
    EXPECT_TRUE(FileCreation::createFolder(dir / "taken"));
    EXPECT_TRUE(fs::is_regular_file(dir / "taken"));
}
