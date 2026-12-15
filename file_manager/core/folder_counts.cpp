#include "core/folder_counts.hpp"

#include <algorithm>

namespace folder_counts {

namespace {

std::string withoutTrailingSlash(std::string path)
{
    while (path.size() > 1 && path.back() == '/')
        path.pop_back();
    return path;
}

std::string parentOf(const std::string& path)
{
    const auto slash = path.find_last_of('/');
    if (slash == std::string::npos)
        return {};
    return slash == 0 ? std::string("/") : path.substr(0, slash);
}

} // namespace

void Tracker::setFolder(const std::string& folder)
{
    const std::string clean = withoutTrailingSlash(folder);
    if (clean == folder_)
        return;
    folder_ = clean;
    queue_.clear();
    counts_.clear();  // only the shown folder is watched, so older counts may be out of date
}

int Tracker::request(const std::string& path)
{
    if (const auto it = counts_.find(path); it != counts_.end())
        return it->second;
    if (inFolder(path) && !running_.count(path) && !queued(path))
        queue_.push_back(path);
    return kUnknown;
}

std::vector<std::string> Tracker::take(std::int64_t now)
{
    int quick = 0;
    for (const auto& [path, run] : running_)
        if (now - run.start < kSlowMs)
            ++quick;
    std::vector<std::string> started;
    while (!queue_.empty() && quick < kParallel && int(running_.size()) < kMaxRunning) {
        std::string path = queue_.front();
        queue_.erase(queue_.begin());
        running_[path] = Running{now, false};
        started.push_back(std::move(path));
        ++quick;
    }
    return started;
}

bool Tracker::finish(const std::string& path, int n)
{
    const auto it = running_.find(path);
    if (it == running_.end())
        return false;
    const bool stale = it->second.stale;
    running_.erase(it);
    if (!inFolder(path))
        return false;  // the user has left that folder
    if (stale) {
        queue_.insert(queue_.begin(), path);  // counted before a change: count again
        return false;
    }
    counts_[path] = n;
    return true;
}

void Tracker::invalidate(const std::string& path)
{
    counts_.erase(path);
    if (const auto it = running_.find(path); it != running_.end())
        it->second.stale = true;
}

void Tracker::clear()
{
    counts_.clear();
    for (auto& entry : running_)
        entry.second.stale = true;
}

bool Tracker::inFolder(const std::string& path) const
{
    return !folder_.empty() && parentOf(path) == folder_;
}

bool Tracker::queued(const std::string& path) const
{
    return std::find(queue_.begin(), queue_.end(), path) != queue_.end();
}

} // namespace folder_counts
