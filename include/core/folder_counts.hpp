#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// Which folders of the shown folder to count, and which counts to keep, for
// the grid's "12 items" line. Plain C++17: no Qt, no disk, time passed in.
// The controller does the counting on worker threads.
namespace folder_counts {

inline constexpr int kUnknown = -2;     // not counted yet: the tile shows "Folder"
inline constexpr int kUnreadable = -1;  // could not be listed: the tile keeps "Folder"

// Counts running at once while every folder answers quickly.
inline constexpr int kParallel = 2;
// A count running this long (a hung network share) stops holding one of those slots...
inline constexpr std::int64_t kSlowMs = 2000;
// ...but never more than this many run at all, hung or not.
inline constexpr int kMaxRunning = 8;

class Tracker {
public:
    // The user now sees folder. Queued counts and cached counts for other
    // folders are dropped; results of counts still running there are ignored.
    void setFolder(const std::string& folder);

    // path's count, kUnreadable, or kUnknown. kUnknown queues path once,
    // if it is in the shown folder and not queued or running already.
    int request(const std::string& path);

    // Folders to start counting at time now (ms); they count as running.
    std::vector<std::string> take(std::int64_t now);
    // Whether something waits in the queue.
    bool waiting() const { return !queue_.empty(); }

    // A count ended (n, or kUnreadable). True when it was kept and the tile should repaint.
    bool finish(const std::string& path, int n);

    // path changed: forget its count; a count running for it is redone.
    void invalidate(const std::string& path);
    // Every count is wrong now (e.g. hidden files shown or hidden).
    void clear();

private:
    struct Running {
        std::int64_t start = 0;
        bool stale = false;  // invalidated while running: its result is not kept
    };
    bool inFolder(const std::string& path) const;
    bool queued(const std::string& path) const;

    std::string folder_;
    std::unordered_map<std::string, int> counts_;
    std::unordered_map<std::string, Running> running_;
    std::vector<std::string> queue_;  // oldest first
};

} // namespace folder_counts
