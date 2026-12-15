// tests/unit/test_folder_counts.cpp
// Which subfolders the grid counts, and which counts it keeps (Qt-free).

#include <gtest/gtest.h>

#include "core/folder_counts.hpp"

using namespace folder_counts;

namespace {

std::vector<std::string> list(std::initializer_list<const char*> paths)
{
    return {paths.begin(), paths.end()};
}

} // namespace

TEST(FolderCounts, UnknownFolderIsQueuedOnceAndCachedAfter)
{
    Tracker t;
    t.setFolder("/home/me");
    EXPECT_EQ(t.request("/home/me/a"), kUnknown);
    EXPECT_EQ(t.request("/home/me/a"), kUnknown);  // painted again: not queued twice
    EXPECT_EQ(t.take(0), list({"/home/me/a"}));
    EXPECT_EQ(t.request("/home/me/a"), kUnknown);  // running: not queued again
    EXPECT_TRUE(t.take(0).empty());
    EXPECT_TRUE(t.finish("/home/me/a", 12));
    EXPECT_EQ(t.request("/home/me/a"), 12);
    EXPECT_TRUE(t.take(0).empty());
}

TEST(FolderCounts, UnreadableIsCachedToo)
{
    Tracker t;
    t.setFolder("/srv");
    t.request("/srv/locked");
    t.take(0);
    EXPECT_TRUE(t.finish("/srv/locked", kUnreadable));
    EXPECT_EQ(t.request("/srv/locked"), kUnreadable);
    EXPECT_FALSE(t.waiting());
}

TEST(FolderCounts, OnlyTheShownFolderIsCounted)
{
    Tracker t;
    EXPECT_EQ(t.request("/a/b"), kUnknown);  // no folder yet
    t.setFolder("/a/");                      // trailing slash is the same folder
    EXPECT_EQ(t.request("/elsewhere/x"), kUnknown);
    EXPECT_EQ(t.request("/a/b/deeper"), kUnknown);
    EXPECT_FALSE(t.waiting());
    t.request("/a/b");
    EXPECT_TRUE(t.waiting());
}

TEST(FolderCounts, RootChildrenAreCounted)
{
    Tracker t;
    t.setFolder("/");
    t.request("/usr");
    EXPECT_EQ(t.take(0), list({"/usr"}));
}

TEST(FolderCounts, LeavingDropsQueueCacheAndRunningResults)
{
    Tracker t;
    t.setFolder("/a");
    t.request("/a/done");
    t.request("/a/running");
    t.take(0);
    EXPECT_TRUE(t.finish("/a/done", 1));
    t.request("/a/queued");  // queued, not started yet
    t.setFolder("/b");
    EXPECT_FALSE(t.waiting());
    EXPECT_FALSE(t.finish("/a/running", 3));
    t.setFolder("/a");
    EXPECT_EQ(t.request("/a/done"), kUnknown);  // counted again on return
}

TEST(FolderCounts, SettingTheSameFolderKeepsCounts)
{
    Tracker t;
    t.setFolder("/a");
    t.request("/a/x");
    t.take(0);
    t.finish("/a/x", 4);
    t.setFolder("/a");
    EXPECT_EQ(t.request("/a/x"), 4);
}

TEST(FolderCounts, RunsAtMostTwoWhileAllAreQuick)
{
    Tracker t;
    t.setFolder("/a");
    for (const char* p : {"/a/1", "/a/2", "/a/3"})
        t.request(p);
    EXPECT_EQ(t.take(0), list({"/a/1", "/a/2"}));
    EXPECT_TRUE(t.take(kSlowMs - 1).empty());
    t.finish("/a/1", 0);
    EXPECT_EQ(t.take(kSlowMs - 1), list({"/a/3"}));
}

TEST(FolderCounts, HungCountsStopHoldingSlotsUpToTheCap)
{
    Tracker t;
    t.setFolder("/net");
    for (int i = 0; i < kMaxRunning + 2; ++i)
        t.request("/net/" + std::to_string(i));
    std::int64_t now = 0;
    size_t started = 0;
    for (int round = 0; round < kMaxRunning; ++round, now += kSlowMs)
        started += t.take(now).size();
    EXPECT_EQ(started, size_t(kMaxRunning));  // none ever finished: the cap holds
    EXPECT_TRUE(t.waiting());
    t.finish("/net/0", 5);
    EXPECT_EQ(t.take(now).size(), 1u);
}

TEST(FolderCounts, InvalidatedCountIsCountedAgain)
{
    Tracker t;
    t.setFolder("/a");
    t.request("/a/x");
    t.take(0);
    t.finish("/a/x", 4);
    t.invalidate("/a/x");
    EXPECT_EQ(t.request("/a/x"), kUnknown);
    EXPECT_EQ(t.take(0), list({"/a/x"}));
}

TEST(FolderCounts, ChangeWhileRunningDropsTheResultAndRecounts)
{
    Tracker t;
    t.setFolder("/a");
    t.request("/a/x");
    t.take(0);
    t.invalidate("/a/x");
    EXPECT_FALSE(t.finish("/a/x", 4));
    EXPECT_EQ(t.request("/a/x"), kUnknown);
    EXPECT_EQ(t.take(0), list({"/a/x"}));
    EXPECT_TRUE(t.finish("/a/x", 5));
    EXPECT_EQ(t.request("/a/x"), 5);
}

TEST(FolderCounts, ClearForgetsEverything)
{
    Tracker t;
    t.setFolder("/a");
    t.request("/a/x");
    t.request("/a/y");
    t.take(0);
    t.finish("/a/x", 4);
    t.clear();
    EXPECT_EQ(t.request("/a/x"), kUnknown);
    EXPECT_FALSE(t.finish("/a/y", 9));  // counted with the old filter
}

TEST(FolderCounts, UnknownFinishIsIgnored)
{
    Tracker t;
    t.setFolder("/a");
    EXPECT_FALSE(t.finish("/a/never", 1));
    EXPECT_EQ(t.request("/a/never"), kUnknown);
}
