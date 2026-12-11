#include "sis/logger.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iostream>

namespace sis {
namespace {

std::string utcTimestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
    gmtime_r(&now, &tm);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

}  // namespace

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

LogLevel Logger::parseLevel(const std::string& text) {
    std::string t = text;
    std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return std::toupper(c); });
    if (t == "DEBUG") return LogLevel::Debug;
    if (t == "WARN" || t == "WARNING") return LogLevel::Warn;
    if (t == "ERROR") return LogLevel::Error;
    return LogLevel::Info;
}

const char* Logger::levelName(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info: return "INFO";
        case LogLevel::Warn: return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "INFO";
}

void Logger::configureFromEnv() {
    const char* level = std::getenv("SIS_LOG_LEVEL");
    const char* file = std::getenv("SIS_LOG_FILE");
    // Errors are shown to the user by main(); do not echo them a second time.
    configure(parseLevel(level ? level : "INFO"), file ? file : "", false);
}

void Logger::configure(LogLevel level, const std::string& filePath, bool echoToStderr) {
    std::lock_guard<std::mutex> lock(mutex_);
    level_ = level;
    echo_ = echoToStderr;
    if (file_.is_open()) file_.close();
    if (!filePath.empty()) {
        file_.open(filePath, std::ios::app);
        if (!file_) {
            std::cerr << "warning: cannot open log file '" << filePath << "', logging to stderr only\n";
        }
    }
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < level_) return;
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string line = utcTimestamp() + " [" + levelName(level) + "] " + message;
    if (file_.is_open()) {
        file_ << line << '\n';
        file_.flush();
    }
    if (echo_ && level >= LogLevel::Warn) std::cerr << line << '\n';
}

}  // namespace sis
