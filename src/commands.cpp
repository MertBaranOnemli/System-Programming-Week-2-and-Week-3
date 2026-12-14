#include "sis/commands.hpp"

#include <ostream>

#include <pqxx/pqxx>

#include "sis/cli.hpp"
#include "sis/config.hpp"
#include "sis/database.hpp"
#include "sis/errors.hpp"
#include "sis/logger.hpp"
#include "sis/student_repository.hpp"
#include "sis/validation.hpp"

#ifndef SIS_VERSION
#define SIS_VERSION "dev"
#endif

namespace sis {
namespace {

void print_student(std::ostream& out, const Student& s) {
    out << "  ID         : " << s.id << '\n'
        << "  Name       : " << s.name << '\n'
        << "  Surname    : " << s.surname << '\n'
        << "  Department : " << s.department << '\n'
        << "  Email      : " << s.email << '\n';
}

// Pads to a fixed number of *characters*. UTF-8 letters such as "ş" take two
// bytes, so std::setw would misalign names like "Ayşe"; we count code points.
std::string pad(const std::string& text, std::size_t width) {
    std::size_t chars = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {  // skip UTF-8 continuation bytes
            ++chars;
        }
    }
    return chars >= width ? text + " " : text + std::string(width - chars, ' ');
}

void print_table(std::ostream& out, const std::vector<Student>& students) {
    if (students.empty()) {
        out << "No students found.\n";
        return;
    }
    out << pad("ID", 10) << pad("NAME", 18) << pad("SURNAME", 18) << pad("DEPT", 8) << "EMAIL"
        << '\n';
    out << std::string(80, '-') << '\n';
    for (const Student& s : students) {
        out << pad(std::to_string(s.id), 10) << pad(s.name, 18) << pad(s.surname, 18)
            << pad(s.department, 8) << s.email << '\n';
    }
    out << std::string(80, '-') << '\n'
        << students.size() << " student(s)\n";
}

int execute(const Command& cmd, std::ostream& out) {
    const DbConfig config = DbConfig::from_env();
    Database db(config);

    if (cmd.type == CommandType::Ping) {
        out << "OK  connected to " << config.describe() << '\n'
            << "    server: " << db.server_version() << '\n'
            << "    schema: "
            << (db.schema_ready() ? "students table present"
                                  : "students table MISSING (run ./scripts/reset.sh?)")
            << '\n';
        return kExitOk;
    }

    StudentRepository repo(db.connection());
    switch (cmd.type) {
        case CommandType::Add:
            repo.add(cmd.student);
            out << "Student " << cmd.student.id << " added.\n";
            return kExitOk;

        case CommandType::List:
            print_table(out, repo.list(cmd.department_filter));
            return kExitOk;

        case CommandType::Get: {
            const auto student = repo.find(cmd.id);
            if (!student) {
                throw NotFoundError("no student with id " + std::to_string(cmd.id));
            }
            print_student(out, *student);
            return kExitOk;
        }

        case CommandType::Update: {
            const Student updated = repo.update(cmd.update);
            out << "Student " << updated.id << " updated.\n";
            print_student(out, updated);
            return kExitOk;
        }

        case CommandType::Delete:
            repo.remove(cmd.id);
            out << "Student " << cmd.id << " deleted.\n";
            return kExitOk;

        default:
            return kExitOk;  // Help / Version / Ping handled elsewhere
    }
}

}  // namespace

int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    const std::string command = args.empty() ? "" : args[0];

    // 1) Parse + validate (no database involved)
    Command cmd;
    try {
        cmd = parse_command(args);
    } catch (const UsageError& e) {
        Logger::warn("usage error: " + std::string(e.what()));
        err << "Error: " << e.what() << "\nRun 'sis help' for usage.\n";
        return kExitUsageError;
    } catch (const ValidationError& e) {
        Logger::warn("validation failed for '" + command + "': " + e.what());
        err << "Invalid input: " << e.what() << '\n';
        return kExitUsageError;
    }

    if (cmd.type == CommandType::Help) {
        out << usage_text();
        return kExitOk;
    }
    if (cmd.type == CommandType::Version) {
        out << "sis " << SIS_VERSION << '\n';
        return kExitOk;
    }

    // 2) Execute against the database
    try {
        Logger::debug("executing '" + command + "'");
        return execute(cmd, out);
    } catch (const NotFoundError& e) {
        Logger::warn(command + ": " + e.what());
        err << "Not found: " << e.what() << '\n';
        return kExitNotFound;
    } catch (const ConflictError& e) {
        Logger::warn(command + ": " + e.what() + " (transaction rolled back)");
        err << "Conflict: " << e.what() << '\n';
        return kExitConflict;
    } catch (const pqxx::broken_connection& e) {
        Logger::error(command + ": database unreachable: " + trim(e.what()));
        err << "Error: cannot connect to the database (" << DbConfig::from_env().describe()
            << "). Is it running? Try ./scripts/status.sh\n";
        return kExitRuntimeError;
    } catch (const pqxx::sql_error& e) {
        Logger::error(command + ": SQL error: " + trim(e.what()) + " | query: " + e.query());
        err << "Database error: " << e.what() << '\n';
        return kExitRuntimeError;
    } catch (const std::exception& e) {
        Logger::error(command + ": unexpected error: " + e.what());
        err << "Error: " << e.what() << '\n';
        return kExitRuntimeError;
    }
}

}  // namespace sis
