#pragma once

#include <optional>
#include <string>
#include <vector>

#include "sis/student.hpp"

namespace sis {

enum class CommandType { Help, Version, Ping, Add, List, Get, Update, Delete };

// A fully parsed AND validated command. Only the fields that belong to the
// command type are filled in.
struct Command {
    CommandType type = CommandType::Help;
    Student student;                      // add
    StudentUpdate update;                 // update
    int id = 0;                           // get, delete
    std::optional<std::string> department_filter;  // list --dept
};

// Turns the arguments after the program name into a Command.
//   throws UsageError      - unknown command/option, missing value, ...
//   throws ValidationError - option present but its value is invalid
// Does not touch the database.
Command parse_command(const std::vector<std::string>& args);

// Text printed by `sis help`.
std::string usage_text();

}  // namespace sis
