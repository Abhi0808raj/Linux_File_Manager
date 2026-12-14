#include "navigation_history.hpp"

void NavigationHistory::push(const fs::path& path)
{
    entries_.resize(static_cast<std::size_t>(index_ + 1));  // drop forward entries
    entries_.push_back(path);
    ++index_;
}

bool NavigationHistory::back()
{
    if (!canGoBack())
        return false;
    --index_;
    return true;
}

bool NavigationHistory::forward()
{
    if (!canGoForward())
        return false;
    ++index_;
    return true;
}

fs::path NavigationHistory::current() const
{
    return index_ < 0 ? fs::path() : entries_[static_cast<std::size_t>(index_)];
}

bool NavigationHistory::canGoBack() const
{
    return index_ > 0;
}

bool NavigationHistory::canGoForward() const
{
    return index_ + 1 < static_cast<int>(entries_.size());
}

bool NavigationHistory::canGoUp() const
{
    // A root such as "/" is all root, no relative part; empty has neither.
    return current().has_relative_path();
}
