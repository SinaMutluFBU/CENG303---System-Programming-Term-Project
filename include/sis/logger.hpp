#pragma once

#include <fstream>
#include <mutex>
#include <string>

namespace sis {

enum class LogLevel { Debug = 0, Info = 1, Warn = 2, Error = 3 };

// Minimal thread-safe logger.
// Every message at or above the configured level is appended to a log file as
//   2026-12-10T14:03:22Z [INFO] add id=1001
// WARN and ERROR messages are also written to stderr.
class Logger {
public:
    static Logger& instance();

    // Configure from SIS_LOG_LEVEL (DEBUG/INFO/WARN/ERROR) and SIS_LOG_FILE.
    void configureFromEnv();
    void configure(LogLevel level, const std::string& filePath, bool echoToStderr = true);

    void log(LogLevel level, const std::string& message);
    void debug(const std::string& m) { log(LogLevel::Debug, m); }
    void info(const std::string& m) { log(LogLevel::Info, m); }
    void warn(const std::string& m) { log(LogLevel::Warn, m); }
    void error(const std::string& m) { log(LogLevel::Error, m); }

    static LogLevel parseLevel(const std::string& text);
    static const char* levelName(LogLevel level);

private:
    Logger() = default;
    std::mutex mutex_;
    LogLevel level_{LogLevel::Info};
    std::ofstream file_;
    bool echo_{true};
};

}  // namespace sis
