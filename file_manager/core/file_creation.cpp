#include "file_creation.hpp"

#include <cerrno>
#include <cstdio>
#include <vector>

namespace {

// Taken if anything has the name; symlink_status so a broken link counts.
bool taken(const fs::path& path)
{
    std::error_code ec;
    return fs::exists(fs::symlink_status(path, ec));
}

std::error_code lastError()
{
    return {errno != 0 ? errno : EIO, std::generic_category()};
}

// Closes a FILE* on scope exit.
struct FileCloser {
    std::FILE* file = nullptr;
    ~FileCloser() { if (file) std::fclose(file); }
};

} // namespace

bool FileCreation::isValidName(const std::string& name)
{
    return !name.empty() && name != "." && name != ".." && name.find('/') == std::string::npos;
}

std::string FileCreation::uniqueFileName(const fs::path& dir, const std::string& name)
{
    if (!taken(dir / name))
        return name;

    // "notes.txt" -> "notes 2.txt"; a leading dot (".env") is not an extension.
    const std::string::size_type dot = name.rfind('.');
    const bool hasExtension = dot != std::string::npos && dot > 0;
    const std::string base = hasExtension ? name.substr(0, dot) : name;
    const std::string extension = hasExtension ? name.substr(dot) : std::string();
    for (int n = 2;; ++n) {
        const std::string candidate = base + ' ' + std::to_string(n) + extension;
        if (!taken(dir / candidate))
            return candidate;
    }
}

std::error_code FileCreation::createFile(const fs::path& dir, const std::string& name,
                                         const fs::path& templatePath)
{
    if (!isValidName(name))
        return std::make_error_code(std::errc::invalid_argument);

    FileCloser source;
    if (!templatePath.empty()) {
        std::error_code ec;
        if (fs::is_directory(templatePath, ec))
            return std::make_error_code(std::errc::is_a_directory);
        errno = 0;
        source.file = std::fopen(templatePath.c_str(), "rb");
        if (!source.file)
            return lastError();
    }

    // "x": exclusive create, fails if anything already has the name.
    const fs::path targetPath = dir / name;
    errno = 0;
    std::FILE* target = std::fopen(targetPath.c_str(), "wbx");
    if (!target)
        return lastError();

    auto fail = [&targetPath](std::error_code error) {
        std::error_code ignored;
        fs::remove(targetPath, ignored);
        return error;
    };

    if (source.file) {
        std::vector<char> chunk(64 * 1024);
        for (;;) {
            errno = 0;
            const std::size_t read = std::fread(chunk.data(), 1, chunk.size(), source.file);
            if (read < chunk.size() && std::ferror(source.file)) {
                const std::error_code error = lastError();
                std::fclose(target);
                return fail(error);
            }
            errno = 0;
            if (read > 0 && std::fwrite(chunk.data(), 1, read, target) != read) {
                const std::error_code error = lastError();
                std::fclose(target);
                return fail(error);
            }
            if (read < chunk.size())
                break;  // end of file
        }
    }

    errno = 0;
    if (std::fflush(target) != 0) {
        const std::error_code error = lastError();
        std::fclose(target);
        return fail(error);
    }
    errno = 0;
    if (std::fclose(target) != 0)
        return fail(lastError());
    return {};
}
