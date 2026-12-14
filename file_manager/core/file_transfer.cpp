#include "core/file_transfer.hpp"

#include <algorithm>
#include <cerrno>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <sys/clonefile.h>
#endif
#if defined(__linux__)
#include <sys/syscall.h>
#endif

namespace transfer {

// --- Errors ----------------------------------------------------------------

namespace {

class Category : public std::error_category {
public:
    const char* name() const noexcept override { return "transfer"; }
    std::string message(int value) const override
    {
        switch (static_cast<Error>(value)) {
        case Error::IntoItself:            return "cannot transfer a folder into itself";
        case Error::TrashFailed:           return "could not move the existing item to Trash";
        case Error::ReplaceContainsSource: return "the item to replace contains the source";
        case Error::NotSupported:          return "special files cannot be copied";
        case Error::Cancelled:             return "cancelled";
        case Error::SourceChanged:         return "the file changed during the move, so it was kept";
        }
        return "unknown transfer error";
    }
};

} // namespace

const std::error_category& category()
{
    static const Category instance;
    return instance;
}

std::error_code make_error_code(Error e)
{
    return {static_cast<int>(e), category()};
}

// --- Control ---------------------------------------------------------------

void Control::pause()
{
    std::lock_guard<std::mutex> lock(mutex_);
    paused_ = true;
}

void Control::resume()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        paused_ = false;
    }
    wake_.notify_all();
}

void Control::cancel()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        cancelled_ = true;
        paused_ = false;
    }
    wake_.notify_all();
}

bool Control::isPaused() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return paused_;
}

bool Control::isCancelled() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return cancelled_;
}

bool Control::checkpoint()
{
    std::unique_lock<std::mutex> lock(mutex_);
    wake_.wait(lock, [this] { return !paused_ || cancelled_; });
    return !cancelled_;
}

std::optional<ConflictAnswer> Control::waitForAnswer()
{
    std::unique_lock<std::mutex> lock(mutex_);
    wake_.wait(lock, [this] { return answer_.has_value() || cancelled_; });
    if (cancelled_)
        return std::nullopt;
    std::optional<ConflictAnswer> result = answer_;
    answer_.reset();
    return result;
}

void Control::answer(ConflictAnswer answer)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        answer_ = answer;
    }
    wake_.notify_all();
}

// --- Helpers ---------------------------------------------------------------

namespace {

std::error_code lastError()
{
    return {errno, std::generic_category()};
}

class Fd {
public:
    explicit Fd(int fd) : fd_(fd) {}
    ~Fd() { if (fd_ >= 0) ::close(fd_); }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    int get() const { return fd_; }
    bool valid() const { return fd_ >= 0; }
    // Closes now so a failed close (delayed write error) is reported.
    std::error_code close()
    {
        const int fd = fd_;
        fd_ = -1;
        return (fd >= 0 && ::close(fd) != 0) ? lastError() : std::error_code();
    }

private:
    int fd_;
};

bool pathExists(const fs::path& path)
{
    std::error_code ec;
    return fs::symlink_status(path, ec).type() != fs::file_type::not_found && !ec;
}

fs::path normalized(const fs::path& path)
{
    std::error_code ec;
    fs::path result = fs::weakly_canonical(path, ec);
    return ec ? path.lexically_normal() : result;
}

// True if inner is outer or lies below it.
bool isWithin(const fs::path& inner, const fs::path& outer)
{
    const fs::path a = normalized(inner);
    const fs::path b = normalized(outer);
    auto ai = a.begin();
    for (auto bi = b.begin(); bi != b.end(); ++bi, ++ai) {
        if (bi->empty())
            continue;  // trailing separator
        if (ai == a.end() || *ai != *bi)
            return false;
    }
    return true;
}

bool samePath(const fs::path& a, const fs::path& b)
{
    std::error_code ec;
    if (fs::equivalent(a, b, ec))
        return true;
    return normalized(a) == normalized(b);
}

void removePartial(const fs::path& path)
{
    std::error_code ignored;
    fs::remove(path, ignored);
}

} // namespace

// --- Public helpers --------------------------------------------------------

std::vector<Item> itemsFor(const std::vector<fs::path>& sources)
{
    std::vector<Item> items;
    items.reserve(sources.size());
    for (const fs::path& source : sources) {
        fs::path name = source.filename();
        if (name.empty())
            name = source.parent_path().filename();  // "dir/" -> "dir"
        items.push_back({source, name});
    }
    return items;
}

fs::path keepBothName(const fs::path& dir, const fs::path& name)
{
    std::error_code ec;
    const bool isDir = fs::is_directory(fs::symlink_status(dir / name, ec));
    // Folders keep the whole name; so do dotfiles (".bashrc" has no extension).
    std::string stem = name.string();
    std::string ext;
    if (!isDir && name.has_extension()) {
        stem = name.stem().string();
        ext = name.extension().string();
    }
    for (int n = 1;; ++n) {
        const std::string suffix = n == 1 ? " (copy)" : " (copy " + std::to_string(n) + ")";
        const fs::path candidate = dir / (stem + suffix + ext);
        if (!pathExists(candidate))
            return candidate;
    }
}

std::uint64_t treeSize(const fs::path& path, Control* control)
{
    std::error_code ec;
    const fs::file_status status = fs::symlink_status(path, ec);
    if (ec)
        return 0;
    if (fs::is_regular_file(status))
        return fs::file_size(path, ec);
    if (!fs::is_directory(status))
        return 0;

    std::uint64_t total = 0;
    std::size_t visited = 0;
    fs::recursive_directory_iterator it(path, fs::directory_options::skip_permission_denied, ec);
    for (; !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (control && (++visited % 256) == 0 && control->isCancelled())
            break;
        std::error_code entryEc;
        if (it->is_symlink(entryEc))
            continue;
        if (it->is_regular_file(entryEc)) {
            const std::uint64_t size = it->file_size(entryEc);
            if (!entryEc)
                total += size;
        }
    }
    return total;
}

// shortcut: a same-size change within the file system's time granularity is missed; compare contents if that matters.
bool changedSince(const struct stat& before, const struct stat& now)
{
#if defined(__APPLE__)
    const timespec &a = before.st_mtimespec, &b = now.st_mtimespec;
#else
    const timespec &a = before.st_mtim, &b = now.st_mtim;
#endif
    return before.st_size != now.st_size || a.tv_sec != b.tv_sec || a.tv_nsec != b.tv_nsec;
}

std::error_code copyFile(const fs::path& source, const fs::path& destination,
                         Control& control, const std::function<void(std::uint64_t)>& onBytes)
{
    if (!control.checkpoint())
        return Error::Cancelled;

    // O_NONBLOCK: opening a FIFO would otherwise wait for a writer forever; no effect on regular files.
    Fd in(::open(source.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK));
    if (!in.valid())
        return lastError();
    struct stat info {};
    if (::fstat(in.get(), &info) != 0)
        return lastError();
    if (!S_ISREG(info.st_mode))
        return Error::NotSupported;

#if defined(__APPLE__)
    // APFS: a clone shares the data blocks, so even a large file is copied
    // at once. Falls back to copying the bytes on other file systems.
    if (::clonefile(source.c_str(), destination.c_str(), CLONE_NOFOLLOW | CLONE_NOOWNERCOPY) == 0) {
        if (onBytes)
            onBytes(static_cast<std::uint64_t>(info.st_size));
        return {};
    }
    if (errno == EEXIST)
        return lastError();
#endif

    Fd out(::open(destination.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC,
                  info.st_mode & 07777));
    if (!out.valid())
        return lastError();

    auto fail = [&](std::error_code ec) {
        (void)out.close();
        removePartial(destination);
        return ec;
    };

    bool useCopyRange = false;
#if defined(__linux__) && defined(SYS_copy_file_range)
    useCopyRange = true;
#endif
    constexpr std::size_t kChunk = 4u << 20;  // 4 MiB: about 100 progress steps a second
    std::vector<char> buffer;

    for (;;) {
        if (!control.checkpoint())
            return fail(Error::Cancelled);

        ssize_t copied = -1;
#if defined(__linux__) && defined(SYS_copy_file_range)
        if (useCopyRange) {
            // In-kernel copy: no trip through user space, and reflinks on
            // file systems that support them.
            copied = ::syscall(SYS_copy_file_range, in.get(), nullptr, out.get(), nullptr,
                               kChunk, 0u);
            if (copied < 0 && (errno == EXDEV || errno == EINVAL || errno == ENOSYS
                               || errno == EOPNOTSUPP || errno == EPERM)) {
                useCopyRange = false;  // not here; use read/write from now on
                continue;
            }
        }
#endif
        if (!useCopyRange) {
            if (buffer.empty())
                buffer.resize(kChunk);
            copied = ::read(in.get(), buffer.data(), buffer.size());
            if (copied > 0) {
                ssize_t written = 0;
                while (written < copied) {
                    const ssize_t n = ::write(out.get(), buffer.data() + written,
                                              static_cast<std::size_t>(copied - written));
                    if (n < 0) {
                        if (errno == EINTR)
                            continue;
                        return fail(lastError());
                    }
                    written += n;
                }
            }
        }
        if (copied < 0) {
            if (errno == EINTR)
                continue;
            return fail(lastError());
        }
        if (copied == 0)
            break;
        if (onBytes)
            onBytes(static_cast<std::uint64_t>(copied));
    }

    if (std::error_code ec = out.close())
        return fail(ec);
    return {};
}

// --- run() -----------------------------------------------------------------

namespace {

class Runner {
public:
    Runner(Operation op, const fs::path& destinationDir, Control& control, const Hooks& hooks)
        : op_(op), destinationDir_(destinationDir), control_(control), hooks_(hooks) {}

    Result run(const std::vector<Item>& items)
    {
        prepare(items);
        if (control_.isCancelled()) {
            result_.cancelled = true;
            return result_;
        }
        progress_.preparing = false;
        report();

        for (std::size_t i = 0; i < items.size(); ++i) {
            if (control_.isCancelled())
                break;
            const std::uint64_t before = progress_.bytesDone;
            transferItem(items[i], sizes_[i]);
            // Whatever happened, the item's share of the total is now done.
            progress_.bytesDone = std::max(progress_.bytesDone, before + sizes_[i]);
            ++progress_.itemsDone;
            report();
        }
        result_.cancelled = control_.isCancelled();
        return result_;
    }

private:
    void prepare(const std::vector<Item>& items)
    {
        progress_ = {};
        progress_.preparing = true;
        progress_.itemsTotal = items.size();
        report();

        sizes_.clear();
        for (const Item& item : items) {
            if (control_.isCancelled())
                return;
            sizes_.push_back(treeSize(item.source, &control_));
            progress_.bytesTotal += sizes_.back();
            const fs::path target = destinationDir_ / item.relative;
            if (pathExists(target) && !samePath(item.source, target))
                ++conflictsLeft_;
        }
    }

    void report()
    {
        if (hooks_.progress)
            hooks_.progress(progress_);
    }

    void fail(const fs::path& source, const fs::path& relative, std::error_code ec)
    {
        if (ec == make_error_code(Error::Cancelled))
            return;
        result_.failures.push_back({source, relative, ec});
    }

    std::optional<Resolution> resolve(const fs::path& source, const fs::path& target)
    {
        if (conflictsLeft_ > 0)
            --conflictsLeft_;
        if (policy_)
            return policy_;
        if (!hooks_.conflict)
            return Resolution::Skip;
        const ConflictAnswer answer = hooks_.conflict({source, target, conflictsLeft_});
        if (answer.applyToAll)
            policy_ = answer.resolution;
        return answer.resolution;
    }

    void transferItem(const Item& item, std::uint64_t size)
    {
        fs::path target = destinationDir_ / item.relative;
        fs::path relative = item.relative;
        const std::size_t failuresBefore = result_.failures.size();

        if (!pathExists(item.source)) {
            fail(item.source, relative, std::make_error_code(std::errc::no_such_file_or_directory));
            return;
        }

        // Before the conflict, so Replace never trashes anything for a copy that is refused.
        // A folder duplicated in place (source == target) is not "into itself".
        {
            std::error_code ec;
            const fs::file_status status = fs::symlink_status(item.source, ec);
            if (fs::is_directory(status) && !samePath(item.source, target) && isWithin(target, item.source)) {
                fail(item.source, relative, Error::IntoItself);
                return;
            }
        }

        if (pathExists(target)) {
            if (samePath(item.source, target)) {
                if (op_ == Operation::Move) {  // already there
                    ++result_.itemsCompleted;
                    return;
                }
                target = keepBothName(target.parent_path(), target.filename());
                relative = relative.parent_path() / target.filename();
            } else {
                const std::optional<Resolution> choice = resolve(item.source, target);
                switch (choice.value_or(Resolution::Cancel)) {
                case Resolution::Cancel:
                    control_.cancel();
                    return;
                case Resolution::Skip:
                    ++result_.itemsSkipped;
                    return;
                case Resolution::KeepBoth:
                    target = keepBothName(target.parent_path(), target.filename());
                    relative = relative.parent_path() / target.filename();
                    break;
                case Resolution::Replace: {
                    if (isWithin(item.source, target)) {
                        fail(item.source, relative, Error::ReplaceContainsSource);
                        return;
                    }
                    std::error_code ec;
                    if (!hooks_.trash || !hooks_.trash(target, ec)) {
                        fail(item.source, relative, ec ? ec : make_error_code(Error::TrashFailed));
                        return;
                    }
                    break;
                }
                }
            }
        }

        std::error_code ec;

        // Parent folders exist for a fresh paste; a retry of a file inside a
        // folder may need them again.
        fs::create_directories(target.parent_path(), ec);

        if (op_ == Operation::Move) {
            if (::rename(item.source.c_str(), target.c_str()) == 0) {
                progress_.bytesDone += size;
                ++result_.itemsCompleted;
                return;
            }
            if (errno != EXDEV) {
                fail(item.source, relative, lastError());
                return;
            }
            // Another volume: copy, then remove the source if all of it arrived.
            copied_.clear();
            copyEntry(item.source, target, relative);
            if (result_.failures.size() == failuresBefore && !control_.isCancelled()) {
                // Remove only what was copied, children before folders: a file added
                // during the move keeps its folder, instead of being lost.
                std::error_code firstEc;
                for (auto it = copied_.rbegin(); it != copied_.rend(); ++it) {
                    // A file saved again after it was copied keeps its newer contents.
                    struct stat now {};
                    if (S_ISREG(it->info.st_mode) && ::lstat(it->path.c_str(), &now) == 0
                        && changedSince(it->info, now))
                        ec = Error::SourceChanged;
                    else
                        fs::remove(it->path, ec);
                    if (ec && !firstEc)
                        firstEc = ec;
                }
                if (firstEc) {
                    fail(item.source, relative, firstEc);
                    return;
                }
                ++result_.itemsCompleted;
            }
            return;
        }

        copyEntry(item.source, target, relative);
        if (result_.failures.size() == failuresBefore && !control_.isCancelled())
            ++result_.itemsCompleted;
    }

    // Copies a file, symlink or folder tree. Failures are recorded per entry
    // and the rest of a folder carries on.
    void copyEntry(const fs::path& source, const fs::path& target, const fs::path& relative)
    {
        if (control_.isCancelled())
            return;
        std::error_code ec;
        const fs::file_status status = fs::symlink_status(source, ec);
        if (ec) {
            fail(source, relative, ec);
            return;
        }

        if (fs::is_symlink(status)) {
            fs::copy_symlink(source, target, ec);
            if (ec)
                fail(source, relative, ec);
            else
                copied_.push_back({source, {}});
            return;
        }

        if (fs::is_directory(status)) {
            if (!fs::create_directory(target, source, ec) || ec) {
                fail(source, relative, ec ? ec : std::make_error_code(std::errc::file_exists));
                return;
            }
            copied_.push_back({source, {}});
            std::vector<fs::path> children;
            for (fs::directory_iterator it(source, ec), end; !ec && it != end; it.increment(ec))
                children.push_back(it->path());
            if (ec) {
                fail(source, relative, ec);
                return;
            }
            std::sort(children.begin(), children.end());
            for (const fs::path& child : children) {
                if (control_.isCancelled())
                    return;
                copyEntry(child, target / child.filename(), relative / child.filename());
            }
            return;
        }

        progress_.currentName = source.filename().string();
        report();
        // Stat before copying: any later change shows up when the move deletes the source.
        struct stat info {};
        if (::lstat(source.c_str(), &info) != 0)
            info = {};
        const std::uint64_t before = progress_.bytesDone;
        ec = copyFile(source, target, control_, [this](std::uint64_t bytes) {
            progress_.bytesDone += bytes;
            report();
        });
        if (ec) {
            fail(source, relative, ec);
            // Count the failed file as done so the bar still reaches the end.
            std::error_code sizeEc;
            const std::uint64_t size = fs::file_size(source, sizeEc);
            if (!sizeEc)
                progress_.bytesDone = std::max(progress_.bytesDone, before + size);
        } else {
            copied_.push_back({source, info});
        }
    }

    Operation op_;
    fs::path destinationDir_;
    Control& control_;
    const Hooks& hooks_;
    Progress progress_;
    Result result_;
    std::vector<std::uint64_t> sizes_;
    std::size_t conflictsLeft_ = 0;
    std::optional<Resolution> policy_;
    struct Copied {
        fs::path path;
        struct stat info;  // as seen before copying; st_mode 0 for folders and links
    };
    std::vector<Copied> copied_;  // sources fully copied, in copy order
};

} // namespace

Result run(Operation op, const std::vector<Item>& items, const fs::path& destinationDir,
           Control& control, const Hooks& hooks)
{
    return Runner(op, destinationDir, control, hooks).run(items);
}

} // namespace transfer
