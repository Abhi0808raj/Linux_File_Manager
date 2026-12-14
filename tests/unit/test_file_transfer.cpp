// transfer::run and helpers: chunked copy with progress, pause and cancel,
// conflict answers, per-file failures. Qt-free, like fm_core.

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <future>
#include <random>
#include <thread>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "core/file_transfer.hpp"

namespace fs = std::filesystem;
using namespace transfer;

namespace {

class FileTransferTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        std::random_device rd;
        root_ = fs::temp_directory_path() / ("fm_transfer_" + std::to_string(rd()));
        fs::create_directories(root_ / "src");
        fs::create_directories(root_ / "dst");
        fs::create_directories(root_ / "trash");
    }
    void TearDown() override
    {
        std::error_code ec;
        // Undo chmod 000 so remove_all can enter.
        for (auto& p : fs::recursive_directory_iterator(root_, ec))
            fs::permissions(p.path(), fs::perms::owner_all, fs::perm_options::add, ec);
        fs::remove_all(root_, ec);
    }

    fs::path src(const std::string& name = {}) const { return name.empty() ? root_ / "src" : root_ / "src" / name; }
    fs::path dst(const std::string& name = {}) const { return name.empty() ? root_ / "dst" : root_ / "dst" / name; }

    static void write(const fs::path& path, const std::string& content)
    {
        fs::create_directories(path.parent_path());
        std::ofstream(path, std::ios::binary) << content;
    }
    static std::string read(const fs::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }
    static void writeBytes(const fs::path& path, std::size_t size)
    {
        std::ofstream out(path, std::ios::binary);
        std::string block(1 << 20, 'x');
        for (std::size_t done = 0; done < size; done += block.size())
            out.write(block.data(), static_cast<std::streamsize>(std::min(block.size(), size - done)));
    }

    Hooks trashingHooks(std::function<ConflictAnswer(const ConflictInfo&)> conflict)
    {
        Hooks hooks;
        hooks.conflict = std::move(conflict);
        hooks.trash = [this](const fs::path& path, std::error_code& ec) {
            fs::rename(path, root_ / "trash" / path.filename(), ec);
            return !ec;
        };
        return hooks;
    }

    fs::path root_;
};

} // namespace

TEST_F(FileTransferTest, CopiesAFileAndReportsBytes) {
    write(src("a.txt"), "hello");
    Control control;
    Progress last;
    bool sawPreparing = false;
    Hooks hooks;
    hooks.progress = [&](const Progress& p) {
        sawPreparing = sawPreparing || p.preparing;
        last = p;
    };

    const Result result = run(Operation::Copy, itemsFor({src("a.txt")}), dst(), control, hooks);

    EXPECT_EQ(read(dst("a.txt")), "hello");
    EXPECT_TRUE(fs::exists(src("a.txt")));
    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_TRUE(result.failures.empty());
    EXPECT_FALSE(result.cancelled);
    EXPECT_TRUE(sawPreparing);
    EXPECT_FALSE(last.preparing);
    EXPECT_EQ(last.bytesTotal, 5u);
    EXPECT_EQ(last.bytesDone, 5u);
    EXPECT_EQ(last.itemsDone, 1u);
}

TEST_F(FileTransferTest, CopiesAFolderTreeWithSymlinks) {
    write(src("Photos/a.jpg"), "aa");
    write(src("Photos/2024/b.jpg"), "bbb");
    fs::create_symlink("a.jpg", src("Photos/link.jpg"));
    Control control;

    const Result result = run(Operation::Copy, itemsFor({src("Photos")}), dst(), control);

    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_EQ(read(dst("Photos/a.jpg")), "aa");
    EXPECT_EQ(read(dst("Photos/2024/b.jpg")), "bbb");
    EXPECT_TRUE(fs::is_symlink(dst("Photos/link.jpg")));
    EXPECT_EQ(fs::read_symlink(dst("Photos/link.jpg")), fs::path("a.jpg"));
    EXPECT_EQ(treeSize(src("Photos")), 5u);
}

TEST_F(FileTransferTest, CopyFileNeverOverwrites) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");
    Control control;
    const std::error_code ec = copyFile(src("a.txt"), dst("a.txt"), control);
    EXPECT_TRUE(ec);
    EXPECT_EQ(read(dst("a.txt")), "old");
}

TEST_F(FileTransferTest, CancelRemovesThePartialFile) {
    writeBytes(src("big.bin"), 24u << 20);  // several chunks
    write(src("later.txt"), "x");
    Control control;
    Hooks hooks;
    hooks.progress = [&](const Progress& p) {
        if (!p.preparing && p.bytesDone > 0)
            control.cancel();
    };

    const Result result = run(Operation::Copy, itemsFor({src("big.bin"), src("later.txt")}),
                              dst(), control, hooks);

    EXPECT_TRUE(result.cancelled);
    EXPECT_TRUE(result.failures.empty()) << "a cancel is not a failure";
    EXPECT_FALSE(fs::exists(dst("later.txt")));
#if !defined(__APPLE__)
    // On APFS the file is cloned in one step, so there is no partial file.
    EXPECT_FALSE(fs::exists(dst("big.bin")));
#endif
    EXPECT_TRUE(fs::exists(src("big.bin")));
}

TEST_F(FileTransferTest, CheckpointWaitsWhilePaused) {
    Control control;
    control.pause();
    std::atomic<bool> passed{false};
    std::thread worker([&] { passed = control.checkpoint(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(passed.load());
    control.resume();
    worker.join();
    EXPECT_TRUE(passed.load());

    control.pause();
    bool result = true;
    std::thread second([&] { result = control.checkpoint(); });
    control.cancel();  // also releases a paused worker
    second.join();
    EXPECT_FALSE(result);
}

TEST_F(FileTransferTest, WaitForAnswerReturnsTheAnswerOrNothingOnCancel) {
    Control control;
    std::optional<ConflictAnswer> got;
    std::thread worker([&] { got = control.waitForAnswer(); });
    control.answer({Resolution::KeepBoth, true});
    worker.join();
    ASSERT_TRUE(got.has_value());
    EXPECT_EQ(got->resolution, Resolution::KeepBoth);
    EXPECT_TRUE(got->applyToAll);

    std::thread second([&] { got = control.waitForAnswer(); });
    control.cancel();
    second.join();
    EXPECT_FALSE(got.has_value());
}

TEST_F(FileTransferTest, ConflictWithoutAHookIsSkipped) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");
    Control control;
    const Result result = run(Operation::Copy, itemsFor({src("a.txt")}), dst(), control);
    EXPECT_EQ(result.itemsSkipped, 1u);
    EXPECT_EQ(read(dst("a.txt")), "old");
}

TEST_F(FileTransferTest, KeepBothSavesACopyName) {
    write(src("report.pdf"), "new");
    write(dst("report.pdf"), "old");
    Control control;
    ConflictInfo asked;
    Hooks hooks = trashingHooks([&](const ConflictInfo& info) {
        asked = info;
        return ConflictAnswer{Resolution::KeepBoth, false};
    });

    const Result result = run(Operation::Copy, itemsFor({src("report.pdf")}), dst(), control, hooks);

    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_EQ(asked.source, src("report.pdf"));
    EXPECT_EQ(asked.destination, dst("report.pdf"));
    EXPECT_EQ(asked.remaining, 0u);
    EXPECT_EQ(read(dst("report.pdf")), "old");
    EXPECT_EQ(read(dst("report (copy).pdf")), "new");
}

TEST_F(FileTransferTest, ReplaceMovesTheExistingItemToTrash) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");
    Control control;
    Hooks hooks = trashingHooks([](const ConflictInfo&) {
        return ConflictAnswer{Resolution::Replace, false};
    });

    const Result result = run(Operation::Copy, itemsFor({src("a.txt")}), dst(), control, hooks);

    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_EQ(read(dst("a.txt")), "new");
    EXPECT_EQ(read(root_ / "trash" / "a.txt"), "old");
}

TEST_F(FileTransferTest, ReplaceWithoutTrashFailsAndKeepsTheExistingItem) {
    write(src("a.txt"), "new");
    write(dst("a.txt"), "old");
    Control control;
    Hooks hooks;
    hooks.conflict = [](const ConflictInfo&) { return ConflictAnswer{Resolution::Replace, false}; };

    const Result result = run(Operation::Copy, itemsFor({src("a.txt")}), dst(), control, hooks);

    ASSERT_EQ(result.failures.size(), 1u);
    EXPECT_EQ(result.failures[0].error, make_error_code(Error::TrashFailed));
    EXPECT_EQ(read(dst("a.txt")), "old");
}

TEST_F(FileTransferTest, ApplyToAllAsksOnceAndCountsRemainingConflicts) {
    for (const char* name : {"a", "b", "c"}) {
        write(src(name), "new");
        write(dst(name), "old");
    }
    Control control;
    std::vector<std::size_t> remaining;
    Hooks hooks = trashingHooks([&](const ConflictInfo& info) {
        remaining.push_back(info.remaining);
        return ConflictAnswer{Resolution::Skip, remaining.size() == 2};
    });

    const Result result = run(Operation::Copy, itemsFor({src("a"), src("b"), src("c")}),
                              dst(), control, hooks);

    EXPECT_EQ(remaining, (std::vector<std::size_t>{2, 1}));
    EXPECT_EQ(result.itemsSkipped, 3u);
}

TEST_F(FileTransferTest, CancelFromTheConflictStopsTheJob) {
    write(src("a"), "new");
    write(dst("a"), "old");
    write(src("b"), "b");
    Control control;
    Hooks hooks = trashingHooks([](const ConflictInfo&) {
        return ConflictAnswer{Resolution::Cancel, false};
    });

    const Result result = run(Operation::Copy, itemsFor({src("a"), src("b")}), dst(), control, hooks);

    EXPECT_TRUE(result.cancelled);
    EXPECT_FALSE(fs::exists(dst("b")));
    EXPECT_EQ(read(dst("a")), "old");
}

TEST_F(FileTransferTest, CopyOntoItselfSavesACopyWithoutAsking) {
    write(src("a.txt"), "x");
    Control control;
    bool asked = false;
    Hooks hooks = trashingHooks([&](const ConflictInfo&) {
        asked = true;
        return ConflictAnswer{};
    });

    const Result result = run(Operation::Copy, itemsFor({src("a.txt")}), src(), control, hooks);

    EXPECT_FALSE(asked);
    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_EQ(read(src("a (copy).txt")), "x");
}

TEST_F(FileTransferTest, CopyAFolderOntoItselfSavesACopy) {
    write(src("Folder/a.txt"), "x");
    Control control;

    const Result result = run(Operation::Copy, itemsFor({src("Folder")}), src(), control);

    EXPECT_TRUE(result.failures.empty());
    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_EQ(read(src("Folder (copy)/a.txt")), "x");
}

TEST_F(FileTransferTest, MoveOntoItselfDoesNothing) {
    write(src("a.txt"), "x");
    Control control;
    const Result result = run(Operation::Move, itemsFor({src("a.txt")}), src(), control);
    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_TRUE(result.failures.empty());
    EXPECT_EQ(read(src("a.txt")), "x");
}

TEST_F(FileTransferTest, MovesFilesAndFolders) {
    write(src("a.txt"), "a");
    write(src("Folder/b.txt"), "b");
    Control control;

    const Result result = run(Operation::Move, itemsFor({src("a.txt"), src("Folder")}), dst(), control);

    EXPECT_EQ(result.itemsCompleted, 2u);
    EXPECT_FALSE(fs::exists(src("a.txt")));
    EXPECT_FALSE(fs::exists(src("Folder")));
    EXPECT_EQ(read(dst("a.txt")), "a");
    EXPECT_EQ(read(dst("Folder/b.txt")), "b");
}

TEST_F(FileTransferTest, RefusesToCopyAFolderIntoItself) {
    write(src("Folder/a.txt"), "a");
    Control control;

    const Result result = run(Operation::Copy, itemsFor({src("Folder")}), src("Folder"), control);

    ASSERT_EQ(result.failures.size(), 1u);
    EXPECT_EQ(result.failures[0].error, make_error_code(Error::IntoItself));
    EXPECT_FALSE(fs::exists(src("Folder/Folder")));
}

TEST_F(FileTransferTest, ReplaceDoesNotTrashAnythingWhenCopyingAFolderIntoItself) {
    write(src("proj/backup/proj/old.txt"), "old");
    Control control;
    bool trashed = false;
    Hooks hooks = trashingHooks([](const ConflictInfo&) {
        return ConflictAnswer{Resolution::Replace, false};
    });
    hooks.trash = [&](const fs::path&, std::error_code&) { return trashed = true; };

    const Result result =
        run(Operation::Copy, itemsFor({src("proj")}), src("proj/backup"), control, hooks);

    ASSERT_EQ(result.failures.size(), 1u);
    EXPECT_EQ(result.failures[0].error, make_error_code(Error::IntoItself));
    EXPECT_FALSE(trashed);
    EXPECT_EQ(read(src("proj/backup/proj/old.txt")), "old");
}

TEST_F(FileTransferTest, RecordsEachFailedFileAndCopiesTheRest) {
    if (::geteuid() == 0)
        GTEST_SKIP() << "root can read files without permission";
    write(src("Folder/ok.txt"), "ok");
    write(src("Folder/secret.txt"), "secret");
    fs::permissions(src("Folder/secret.txt"), fs::perms::none);
    Control control;

    const Result result = run(Operation::Copy, itemsFor({src("Folder")}), dst(), control);

    EXPECT_EQ(result.itemsCompleted, 0u) << "a folder with a failed file is not complete";
    ASSERT_EQ(result.failures.size(), 1u);
    EXPECT_EQ(result.failures[0].source, src("Folder/secret.txt"));
    EXPECT_EQ(result.failures[0].relative, fs::path("Folder/secret.txt"));
    EXPECT_EQ(result.failures[0].error, std::errc::permission_denied);
    EXPECT_EQ(read(dst("Folder/ok.txt")), "ok");
    EXPECT_FALSE(fs::exists(dst("Folder/secret.txt")));
}

TEST_F(FileTransferTest, RetryOfANestedFileRecreatesItsFolder) {
    write(src("Folder/a.txt"), "a");
    Control control;
    const Result result = run(Operation::Copy, {{src("Folder/a.txt"), "Folder/a.txt"}}, dst(), control);
    EXPECT_EQ(result.itemsCompleted, 1u);
    EXPECT_EQ(read(dst("Folder/a.txt")), "a");
}

TEST_F(FileTransferTest, NamedPipeIsRefusedWithoutHanging) {
    ASSERT_EQ(::mkfifo(src("pipe").c_str(), 0600), 0);
    Control control;

    auto job = std::async(std::launch::async, [&] {
        return run(Operation::Copy, itemsFor({src("pipe")}), dst(), control);
    });
    if (job.wait_for(std::chrono::seconds(5)) != std::future_status::ready) {
        // Give the blocked open() a writer so the test ends instead of hanging.
        ::close(::open(src("pipe").c_str(), O_WRONLY | O_NONBLOCK));
        FAIL() << "copying a FIFO blocked in open()";
    }
    const Result result = job.get();

    ASSERT_EQ(result.failures.size(), 1u);
    EXPECT_EQ(result.failures[0].error, make_error_code(Error::NotSupported));
    EXPECT_FALSE(fs::exists(fs::symlink_status(dst("pipe"))));
}

TEST_F(FileTransferTest, MissingSourceIsAFailure) {
    Control control;
    const Result result = run(Operation::Copy, itemsFor({src("gone.txt")}), dst(), control);
    ASSERT_EQ(result.failures.size(), 1u);
    EXPECT_EQ(result.failures[0].error, std::errc::no_such_file_or_directory);
}

TEST(FileTransfer, ChangedSinceComparesSizeAndNanosecondTime) {
    struct stat before {};
    before.st_size = 10;
#if defined(__APPLE__)
    before.st_mtimespec = {100, 5};
#else
    before.st_mtim = {100, 5};
#endif
    struct stat now = before;
    EXPECT_FALSE(changedSince(before, now));
    now.st_size = 11;
    EXPECT_TRUE(changedSince(before, now));
    now = before;
#if defined(__APPLE__)
    now.st_mtimespec.tv_nsec = 6;
#else
    now.st_mtim.tv_nsec = 6;
#endif
    EXPECT_TRUE(changedSince(before, now));  // same second, same size
}

TEST_F(FileTransferTest, KeepBothNames) {
    write(dst("report.pdf"), "");
    EXPECT_EQ(keepBothName(dst(), "report.pdf"), dst("report (copy).pdf"));
    write(dst("report (copy).pdf"), "");
    EXPECT_EQ(keepBothName(dst(), "report.pdf"), dst("report (copy 2).pdf"));

    write(dst(".bashrc"), "");
    EXPECT_EQ(keepBothName(dst(), ".bashrc"), dst(".bashrc (copy)"));

    fs::create_directories(dst("Photos.2024"));
    EXPECT_EQ(keepBothName(dst(), "Photos.2024"), dst("Photos.2024 (copy)"));
}
