#include "sis/cli.hpp"

#include <map>
#include <set>

#include "sis/errors.hpp"
#include "sis/validation.hpp"

#ifndef SIS_VERSION
#define SIS_VERSION "dev"
#endif

namespace sis {
namespace {

using Options = std::map<std::string, std::string>;

// Parses "--key value" and "--key=value" pairs. Rejects unknown keys,
// duplicates, missing values and stray positional arguments.
Options parse_options(const std::vector<std::string>& args, const std::string& command,
                      const std::set<std::string>& allowed) {
    Options options;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& token = args[i];
        if (token.rfind("--", 0) != 0 || token.size() <= 2) {
            throw UsageError("unexpected argument '" + token + "' for '" + command + "'");
        }

        std::string key = token.substr(2);
        std::string value;
        bool has_value = false;
        const auto eq = key.find('=');
        if (eq != std::string::npos) {
            value = key.substr(eq + 1);
            key = key.substr(0, eq);
            has_value = true;
        }

        if (allowed.count(key) == 0) {
            throw UsageError("unknown option '--" + key + "' for '" + command + "'");
        }
        if (options.count(key) != 0) {
            throw UsageError("option '--" + key + "' given more than once");
        }
        if (!has_value) {
            if (i + 1 >= args.size() || args[i + 1].rfind("--", 0) == 0) {
                throw UsageError("option '--" + key + "' needs a value");
            }
            value = args[++i];
        }
        options[key] = value;
    }
    return options;
}

const std::string& require(const Options& options, const std::string& key,
                           const std::string& command) {
    const auto it = options.find(key);
    if (it == options.end()) {
        throw UsageError("'" + command + "' requires --" + key);
    }
    return it->second;
}

std::optional<std::string> optional_value(const Options& options, const std::string& key) {
    const auto it = options.find(key);
    if (it == options.end()) {
        return std::nullopt;
    }
    return it->second;
}

}  // namespace

std::string usage_text() {
    return "Student Information System (sis) " SIS_VERSION "\n"
           "\n"
           "Usage: sis <command> [options]\n"
           "\n"
           "Commands:\n"
           "  add     --id N --name NAME --surname SURNAME --dept DEPT --email EMAIL\n"
           "  list    [--dept DEPT]          list students (optionally one department)\n"
           "  get     --id N                 show one student\n"
           "  update  --id N [--name ..] [--surname ..] [--dept ..] [--email ..]\n"
           "  delete  --id N                 delete a student\n"
           "  ping                           check the database connection\n"
           "  help | version\n"
           "\n"
           "Examples:\n"
           "  sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu\n"
           "  sis update --id 1001 --email ali.yilmaz@school.edu\n"
           "\n"
           "Exit codes: 0 ok, 1 database/runtime error, 2 usage or validation error,\n"
           "            4 student not found, 5 conflict (duplicate id or e-mail)\n"
           "\n"
           "Environment: DB_HOST DB_PORT DB_NAME DB_USER DB_PASSWORD\n"
           "             SIS_LOG_LEVEL SIS_LOG_FILE DB_CONNECT_RETRIES\n";
}

Command parse_command(const std::vector<std::string>& args) {
    if (args.empty()) {
        throw UsageError("no command given");
    }

    const std::string& name = args[0];
    Command cmd;

    if (name == "help" || name == "--help" || name == "-h") {
        cmd.type = CommandType::Help;
        return cmd;
    }
    if (name == "version" || name == "--version" || name == "-v") {
        cmd.type = CommandType::Version;
        return cmd;
    }
    if (name == "ping") {
        parse_options(args, name, {});
        cmd.type = CommandType::Ping;
        return cmd;
    }
    if (name == "add") {
        const Options o =
            parse_options(args, name, {"id", "name", "surname", "dept", "email"});
        cmd.type = CommandType::Add;
        cmd.student.id = parse_id(require(o, "id", name));
        cmd.student.name = validate_person_name(require(o, "name", name), "name");
        cmd.student.surname = validate_person_name(require(o, "surname", name), "surname");
        cmd.student.department = validate_department(require(o, "dept", name));
        cmd.student.email = validate_email(require(o, "email", name));
        return cmd;
    }
    if (name == "list") {
        const Options o = parse_options(args, name, {"dept"});
        cmd.type = CommandType::List;
        if (const auto dept = optional_value(o, "dept")) {
            cmd.department_filter = validate_department(*dept);
        }
        return cmd;
    }
    if (name == "get" || name == "delete") {
        const Options o = parse_options(args, name, {"id"});
        cmd.type = (name == "get") ? CommandType::Get : CommandType::Delete;
        cmd.id = parse_id(require(o, "id", name));
        return cmd;
    }
    if (name == "update") {
        const Options o =
            parse_options(args, name, {"id", "name", "surname", "dept", "email"});
        cmd.type = CommandType::Update;
        cmd.update.id = parse_id(require(o, "id", name));
        if (const auto v = optional_value(o, "name")) {
            cmd.update.name = validate_person_name(*v, "name");
        }
        if (const auto v = optional_value(o, "surname")) {
            cmd.update.surname = validate_person_name(*v, "surname");
        }
        if (const auto v = optional_value(o, "dept")) {
            cmd.update.department = validate_department(*v);
        }
        if (const auto v = optional_value(o, "email")) {
            cmd.update.email = validate_email(*v);
        }
        if (!cmd.update.has_changes()) {
            throw UsageError(
                "'update' needs at least one of --name, --surname, --dept, --email");
        }
        return cmd;
    }

    throw UsageError("unknown command '" + name + "'");
}

}  // namespace sis
