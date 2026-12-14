#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <sstream>

#include "error_handler.hpp" // for using ErrorSeverity enum

// Thread-safe Logger class
// Used to log error messages to file (and optionally to console)
class Logger {
public:
  // Constructor that opens the log file
  // The file is opened in append mode so previous logs are preserved.
  // An absolute path is used as is. A relative path is resolved against
  // logDirectory() when one is set, otherwise against the current directory.
  // Missing parent directories are created.
  Logger(const std::string& filename = "file_manager.log");

  // Directory that relative log filenames resolve against. The app sets it
  // at startup (to its per-user data dir) before anything logs; empty means
  // the current working directory.
  static void setLogDirectory(const std::string& directory);
  static std::string logDirectory();

  // Destructor that ensures file is properly closed
  ~Logger();

  // Logs the error message with given severity (WARNING, ERROR, CRITICAL)
  // Automatically prepends timestamp and severity label
  void log(ErrorSeverity severity, const std::string& message);

private:
  std::ofstream logFile;   // Output file stream to store logs
  std::mutex mutex_;       // Mutex for ensuring thread-safe logging
};
