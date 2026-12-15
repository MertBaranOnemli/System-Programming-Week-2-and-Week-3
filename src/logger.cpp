#include "sis/logger.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace sis {
namespace {

struct LoggerState {
    LogLevel level = LogLevel::Info;
    std::string file_path;
    std::ofstream file;
};

LoggerState& state() {
    static LoggerState s;
    return s;
}

const char* level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "?";
}

std::string timestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
    localtime_r(&now, &tm);
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

}  // namespace

void Logger::init_from_env() {
    const char* raw_level = std::getenv("SIS_LOG_LEVEL");
    const std::string level = raw_level ? raw_level : "INFO";
    if (level == "DEBUG") {
        set_level(LogLevel::Debug);
    } else if (level == "WARN") {
        set_level(LogLevel::Warn);
    } else if (level == "ERROR") {
        set_level(LogLevel::Error);
    } else {
        set_level(LogLevel::Info);
    }

    const char* raw_file = std::getenv("SIS_LOG_FILE");
    set_file(raw_file ? raw_file : "");
}

void Logger::set_level(LogLevel level) { state().level = level; }

void Logger::set_file(const std::string& path) {
    LoggerState& s = state();
    if (s.file.is_open()) {
        s.file.close();
    }
    s.file_path = path;
    if (!path.empty()) {
        s.file.open(path, std::ios::app);
        if (!s.file) {
            std::cerr << timestamp() << " [WARN] cannot open log file " << path
                      << ", logging to stderr\n";
        }
    }
}

void Logger::debug(const std::string& msg) { write(LogLevel::Debug, msg); }
void Logger::info(const std::string& msg)  { write(LogLevel::Info, msg); }
void Logger::warn(const std::string& msg)  { write(LogLevel::Warn, msg); }
void Logger::error(const std::string& msg) { write(LogLevel::Error, msg); }

void Logger::write(LogLevel level, const std::string& msg) {
    LoggerState& s = state();
    if (static_cast<int>(level) < static_cast<int>(s.level)) {
        return;
    }
    const std::string line = timestamp() + " [" + level_name(level) + "] " + msg + "\n";
    if (s.file.is_open() && s.file) {
        s.file << line << std::flush;
    } else {
        std::cerr << line;
    }
}

}  // namespace sis
