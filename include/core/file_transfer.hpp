#pragma once

#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#include <sys/stat.h>

// Copy and move with progress, pause, cancel and conflict handling.
// Qt-free: the GUI runs transfer::run() on a worker thread and passes
// callbacks; nothing here touches the UI.
namespace transfer {

namespace fs = std::filesystem;

enum class Operation { Copy, Move };

/// What to do when the destination name is taken.
enum class Resolution { Replace, KeepBoth, Skip, Cancel };

/// Errors the operating system does not have a code for.
enum class Error {
    IntoItself = 1,     // copying or moving a folder into itself
    TrashFailed,        // Replace could not move the existing item to Trash
    ReplaceContainsSource, // Replace would trash the item being copied
    NotSupported,       // sockets, devices and other special files
    Cancelled,
    SourceChanged,      // a moved file changed after it was copied, so it was kept
};
const std::error_category& category();
std::error_code make_error_code(Error e);

/// One thing to transfer: source goes to <destination folder>/<relative>.
/// relative is normally the source's file name; a retry of a file inside a
/// folder keeps its path below the original destination ("Photos/a.jpg").
struct Item {
    fs::path source;
    fs::path relative;
};

struct Failure {
    fs::path source;
    fs::path relative;      // destination, relative to the job's folder
    std::error_code error;
};

struct Progress {
    bool preparing = false;       // sizes are still being counted
    std::uint64_t bytesDone = 0;
    std::uint64_t bytesTotal = 0;
    std::size_t itemsDone = 0;    // top-level items finished (any outcome)
    std::size_t itemsTotal = 0;
    std::string currentName;      // file being copied now
};

struct ConflictInfo {
    fs::path source;
    fs::path destination;         // the existing item
    std::size_t remaining = 0;    // conflicts still to come after this one
};

struct ConflictAnswer {
    Resolution resolution = Resolution::Skip;
    bool applyToAll = false;      // use it for the remaining conflicts too
};

struct Result {
    std::size_t itemsCompleted = 0;  // top-level items transferred in full
    std::size_t itemsSkipped = 0;
    std::vector<Failure> failures;   // one per file or folder that failed
    bool cancelled = false;
};

/// Shared between the worker and the UI. All members are thread-safe.
class Control {
public:
    void pause();
    void resume();
    void cancel();
    bool isPaused() const;
    bool isCancelled() const;

    /// Worker side: blocks while paused. Returns false once cancelled.
    bool checkpoint();

    /// Worker side: waits for answer(). nullopt if cancelled meanwhile.
    std::optional<ConflictAnswer> waitForAnswer();
    /// UI side: answers the conflict the worker is waiting on.
    void answer(ConflictAnswer answer);

private:
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    bool paused_ = false;
    bool cancelled_ = false;
    std::optional<ConflictAnswer> answer_;
};

struct Hooks {
    /// Called often from the worker thread; throttle on the receiving side.
    std::function<void(const Progress&)> progress;
    /// Asked for each destination that already exists. Without it, the
    /// item is skipped. Runs on the worker thread and may block.
    std::function<ConflictAnswer(const ConflictInfo&)> conflict;
    /// Moves path to Trash (Replace). Without it, Replace fails the item.
    std::function<bool(const fs::path& path, std::error_code& ec)> trash;
};

/// Transfers items into destinationDir. Blocks until done or cancelled.
/// Never overwrites without a Replace answer, and Replace moves the
/// existing item to Trash rather than deleting it. A file that fails or is
/// cancelled half-way is removed; everything that completed stays.
/// Copying an item onto itself saves a copy ("name (copy).ext") without
/// asking; moving an item onto itself does nothing.
Result run(Operation op, const std::vector<Item>& items, const fs::path& destinationDir,
           Control& control, const Hooks& hooks = {});

/// Items for sources pasted into a folder: relative = file name.
std::vector<Item> itemsFor(const std::vector<fs::path>& sources);

/// A free name for name in dir: "report (copy).pdf", then
/// "report (copy 2).pdf", ... Folders: "Photos (copy)".
fs::path keepBothName(const fs::path& dir, const fs::path& name);

/// Bytes in regular files below path (path itself if it is a file).
/// Symlinks are not followed. Stops early when control is cancelled.
std::uint64_t treeSize(const fs::path& path, Control* control = nullptr);

/// Copies one regular file in chunks, calling onBytes with each chunk's
/// size. Fails if destination exists. Removes the partial file on error or
/// cancel. Exposed for tests.
std::error_code copyFile(const fs::path& source, const fs::path& destination,
                         Control& control,
                         const std::function<void(std::uint64_t)>& onBytes = {});

/// True if a file's size or modified time (to the nanosecond) differs
/// between two stats. A move keeps a source file that changed after it was
/// copied. Exposed for tests.
bool changedSince(const struct stat& before, const struct stat& now);

} // namespace transfer

namespace std {
template <> struct is_error_code_enum<transfer::Error> : true_type {};
} // namespace std
