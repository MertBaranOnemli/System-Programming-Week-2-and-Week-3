#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace sis {

// CLI exit codes (also listed in `sis help` and MANUAL.md)
constexpr int kExitOk = 0;
constexpr int kExitRuntimeError = 1;   // database unreachable, SQL error, ...
constexpr int kExitUsageError = 2;     // bad syntax or invalid input
constexpr int kExitNotFound = 4;       // student does not exist
constexpr int kExitConflict = 5;       // duplicate id or e-mail

// Runs one CLI command. `args` excludes the program name.
// Normal output goes to `out`, error messages to `err`.
// Input is parsed and validated BEFORE connecting to the database.
int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err);

}  // namespace sis
