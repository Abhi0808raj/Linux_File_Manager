#pragma once

#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

// Back/forward history of visited folders, for the file view. Plain C++17:
// no Qt, no I/O. Callers check that a folder exists before pushing it.
class NavigationHistory {
public:
    // Drops any forward entries, then appends path and makes it current.
    void push(const fs::path& path);

    // Move one entry back or forward. Return false (and do nothing) at the end.
    bool back();
    bool forward();

    // The current entry; empty before the first push.
    fs::path current() const;

    bool canGoBack() const;
    bool canGoForward() const;
    // True when there is a current entry and it is not a filesystem root ("/").
    bool canGoUp() const;

    // Every entry in order, and the index of the current one (-1 when empty).
    const std::vector<fs::path>& entries() const { return entries_; }
    int index() const { return index_; }

private:
    std::vector<fs::path> entries_;
    int index_ = -1;
};
