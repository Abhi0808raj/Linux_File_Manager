#include "logger.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <system_error>

namespace {

std::mutex& logDirectoryMutex() {
    static std::mutex m;
    return m;
}

std::string& logDirectoryStorage() {
    static std::string dir;
    return dir;
}

} // namespace

void Logger::setLogDirectory(const std::string& directory) {
    std::lock_guard<std::mutex> lock(logDirectoryMutex());
    logDirectoryStorage() = directory;
}

std::string Logger::logDirectory() {
    std::lock_guard<std::mutex> lock(logDirectoryMutex());
    return logDirectoryStorage();
}

// Constructor that opens the log file
Logger::Logger(const std::string& filename)
{
    namespace fs = std::filesystem;

    fs::path path(filename);
    if (path.is_relative()) {
        const std::string dir = logDirectory();
        if (!dir.empty()) {
            path = fs::path(dir) / path;
        }
    }

    std::error_code ec;
    fs::path absolutePath = fs::absolute(path, ec);
    if (!ec) {
        path = absolutePath;
    }

    // Ensure the parent directory exists
    if (path.has_parent_path()) {
        fs::create_directories(path.parent_path(), ec);
    }

    const std::string resolvedPath = path.string();
    logFile.open(path, std::ios::app); // open file in append mode

    // fallback in case file fails to open
    if (!logFile.is_open()) {
        std::cerr << "Failed to open log file: " << resolvedPath << std::endl;
    }
}

// Destructor closes the file
Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

// Logs the message with time and severity
void Logger::log(ErrorSeverity severity, const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::ostringstream logStream;

    // get current time
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf{};
    #if defined(_WIN32)
        localtime_s(&tm_buf, &t);
    #else
        localtime_r(&t, &tm_buf);
    #endif
    logStream << "[" << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S") << "] ";


    // add severity label
    switch (severity) {
    case ErrorSeverity::INFO:
        logStream << "[INFO] ";
        break;
    case ErrorSeverity::WARNING:
        logStream << "[WARNING] ";
        break;
    case ErrorSeverity::ERROR:
        logStream << "[ERROR] ";
        break;
    case ErrorSeverity::CRITICAL:
        logStream << "[CRITICAL] ";
        break;
    }

    // add message and newline
    logStream << message << std::endl;

    // write to file or fallback to cerr
    if (logFile.is_open()) {
        logFile << logStream.str();
        logFile.flush();
    } else {
        std::cerr << logStream.str();
    }
}
