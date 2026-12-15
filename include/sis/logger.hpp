#pragma once

#include <string>

namespace sis {

enum class LogLevel { Debug = 0, Info = 1, Warn = 2, Error = 3 };

// Small logger: "<timestamp> [LEVEL] message".
//
//   SIS_LOG_LEVEL  DEBUG | INFO | WARN | ERROR   (default INFO)
//   SIS_LOG_FILE   path of a log file to append to. When set, log lines go
//                  only to the file so CLI output stays clean. When not
//                  set (or the file cannot be opened) they go to stderr.
//
// In the Docker image SIS_LOG_FILE=/var/log/sis/sis.log, which lives on the
// named volume `sis-logs`, so logs survive container re-creation.
class Logger {
public:
    static void init_from_env();
    static void set_level(LogLevel level);
    static void set_file(const std::string& path);  // "" = stderr

    static void debug(const std::string& msg);
    static void info(const std::string& msg);
    static void warn(const std::string& msg);
    static void error(const std::string& msg);

private:
    static void write(LogLevel level, const std::string& msg);
};

}  // namespace sis
