#include <gtest/gtest.h>
// <gtest/gtest.h> transitively includes <cassert>, which defines assert() as
// a C macro. That macro conflicts with the ErrorHandler::assert() static
// template method declared in error_handler.hpp (included via logger.hpp).
// Undefine it here so the header parses correctly.
#ifdef assert
#  undef assert
#endif
#include "utilities/logger.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

class LoggerTest : public ::testing::Test {
protected:
    fs::path logPath;

    void SetUp() override {
        logPath = fs::temp_directory_path() / "fm_unit_logger.log";
        fs::remove(logPath);
    }

    void TearDown() override {
        fs::remove(logPath);
    }

    std::string readLog() {
        std::ifstream f(logPath);
        return {std::istreambuf_iterator<char>(f), {}};
    }
};

// --- Severity labels ---

TEST_F(LoggerTest, InfoLabelAppearsInLog) {
    { Logger logger(logPath.string()); logger.log(ErrorSeverity::INFO, "info_msg"); }
    std::string content = readLog();
    EXPECT_NE(content.find("[INFO]"), std::string::npos);
    EXPECT_NE(content.find("info_msg"), std::string::npos);
}

TEST_F(LoggerTest, WarningLabelAppearsInLog) {
    { Logger logger(logPath.string()); logger.log(ErrorSeverity::WARNING, "warn_msg"); }
    std::string content = readLog();
    EXPECT_NE(content.find("[WARNING]"), std::string::npos);
    EXPECT_NE(content.find("warn_msg"), std::string::npos);
}

TEST_F(LoggerTest, ErrorLabelAppearsInLog) {
    { Logger logger(logPath.string()); logger.log(ErrorSeverity::ERROR, "err_msg"); }
    std::string content = readLog();
    EXPECT_NE(content.find("[ERROR]"), std::string::npos);
    EXPECT_NE(content.find("err_msg"), std::string::npos);
}

TEST_F(LoggerTest, CriticalLabelAppearsInLog) {
    { Logger logger(logPath.string()); logger.log(ErrorSeverity::CRITICAL, "crit_msg"); }
    std::string content = readLog();
    EXPECT_NE(content.find("[CRITICAL]"), std::string::npos);
    EXPECT_NE(content.find("crit_msg"), std::string::npos);
}

// --- Timestamp ---

TEST_F(LoggerTest, TimestampFormattedAsYYYYMMDD) {
    { Logger logger(logPath.string()); logger.log(ErrorSeverity::INFO, "ts_test"); }
    // Log format: [YYYY-MM-DD HH:MM:SS]
    EXPECT_NE(readLog().find("[20"), std::string::npos);
}

// --- Append mode ---

TEST_F(LoggerTest, SecondLoggerInstanceAppendsToExistingContent) {
    { Logger l1(logPath.string()); l1.log(ErrorSeverity::INFO, "first_write"); }
    { Logger l2(logPath.string()); l2.log(ErrorSeverity::INFO, "second_write"); }
    std::string content = readLog();
    EXPECT_NE(content.find("first_write"), std::string::npos);
    EXPECT_NE(content.find("second_write"), std::string::npos);
}

// --- Thread safety ---

TEST_F(LoggerTest, ConcurrentWritesAllMessagesReachLog) {
    const int kThreads = 10;
    const int kMsgsPerThread = 20;

    {
        Logger logger(logPath.string());
        std::vector<std::thread> threads;
        for (int i = 0; i < kThreads; ++i) {
            threads.emplace_back([&, i]() {
                for (int j = 0; j < kMsgsPerThread; ++j) {
                    logger.log(ErrorSeverity::INFO,
                        "t" + std::to_string(i) + "_m" + std::to_string(j));
                }
            });
        }
        for (auto& t : threads) t.join();
    }  // logger destroyed here — file closed before counting

    std::string content = readLog();
    int count = 0;
    size_t pos = 0;
    while ((pos = content.find("[INFO]", pos)) != std::string::npos) {
        ++count;
        ++pos;
    }
    EXPECT_EQ(count, kThreads * kMsgsPerThread);
}

// --- Log directory ---

// Logs into a fresh temp folder; TearDown always resets the log directory
// and removes the folder, even when an assertion fails.
class LoggerDirectoryTest : public LoggerTest {
protected:
    fs::path dir;

    void SetUp() override {
        std::random_device rd;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = fs::temp_directory_path()
            / ("fm_unit_logger_dir_" + std::to_string(stamp) + "_" + std::to_string(rd()));
        logPath = dir / "x.log";
    }

    void TearDown() override {
        Logger::setLogDirectory("");
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

TEST_F(LoggerDirectoryTest, RelativeFilenameIsWrittenInTheLogDirectory) {
    Logger::setLogDirectory(dir.string());
    { Logger logger("x.log"); logger.log(ErrorSeverity::INFO, "dir_msg"); }
    ASSERT_TRUE(fs::exists(logPath));
    EXPECT_NE(readLog().find("dir_msg"), std::string::npos);
}
