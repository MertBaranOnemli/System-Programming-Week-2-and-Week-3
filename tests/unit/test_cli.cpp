// Unit tests for command line parsing, configuration and the exit codes
// of commands that fail BEFORE any database access.

#include <sstream>

#include "sis/cli.hpp"
#include "sis/commands.hpp"
#include "sis/config.hpp"
#include "sis/errors.hpp"
#include "test_framework.hpp"

using sis::CommandType;
using sis::UsageError;
using sis::ValidationError;
using Args = std::vector<std::string>;

TEST(cli_add_parses_and_normalises_all_fields) {
    const auto cmd = sis::parse_command(
        {"add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz", "--dept", "cse",
         "--email", "Ali@School.edu"});
    CHECK(cmd.type == CommandType::Add);
    CHECK_EQ(cmd.student.id, 1001);
    CHECK_EQ(cmd.student.name, std::string("Ali"));
    CHECK_EQ(cmd.student.department, std::string("CSE"));
    CHECK_EQ(cmd.student.email, std::string("ali@school.edu"));
}

TEST(cli_accepts_key_equals_value_syntax) {
    const auto cmd = sis::parse_command({"get", "--id=7"});
    CHECK(cmd.type == CommandType::Get);
    CHECK_EQ(cmd.id, 7);
}

TEST(cli_add_missing_option_is_usage_error) {
    CHECK_THROWS_AS(sis::parse_command({"add", "--id", "1", "--name", "Ali"}), UsageError);
}

TEST(cli_unknown_option_and_command_are_usage_errors) {
    CHECK_THROWS_AS(sis::parse_command({"list", "--color", "red"}), UsageError);
    CHECK_THROWS_AS(sis::parse_command({"fly"}), UsageError);
    CHECK_THROWS_AS(sis::parse_command(Args{}), UsageError);
}

TEST(cli_missing_value_duplicate_and_positional_are_usage_errors) {
    CHECK_THROWS_AS(sis::parse_command({"get", "--id"}), UsageError);
    CHECK_THROWS_AS(sis::parse_command({"get", "--id", "--name"}), UsageError);
    CHECK_THROWS_AS(sis::parse_command({"get", "--id", "1", "--id", "2"}), UsageError);
    CHECK_THROWS_AS(sis::parse_command({"delete", "1001"}), UsageError);
}

TEST(cli_invalid_value_is_validation_error) {
    CHECK_THROWS_AS(sis::parse_command({"delete", "--id", "abc"}), ValidationError);
    CHECK_THROWS_AS(sis::parse_command({"add", "--id", "1", "--name", "Ali", "--surname", "Y",
                                        "--dept", "CSE", "--email", "not-an-email"}),
                    ValidationError);
}

TEST(cli_update_needs_at_least_one_field) {
    CHECK_THROWS_AS(sis::parse_command({"update", "--id", "1"}), UsageError);
    const auto cmd = sis::parse_command({"update", "--id", "1", "--email", "x@y.edu"});
    CHECK(cmd.type == CommandType::Update);
    CHECK(cmd.update.email.has_value());
    CHECK(!cmd.update.name.has_value());
}

TEST(cli_list_with_department_filter) {
    const auto all = sis::parse_command({"list"});
    CHECK(!all.department_filter.has_value());
    const auto one = sis::parse_command({"list", "--dept", "ee"});
    CHECK_EQ(one.department_filter.value(), std::string("EE"));
}

TEST(run_help_and_version_exit_zero) {
    std::ostringstream out, err;
    CHECK_EQ(sis::run({"help"}, out, err), sis::kExitOk);
    CHECK(out.str().find("Usage: sis") != std::string::npos);
    std::ostringstream out2;
    CHECK_EQ(sis::run({"version"}, out2, err), sis::kExitOk);
}

TEST(run_rejects_bad_input_before_touching_database) {
    // DB_HOST points nowhere; exit code 2 proves validation ran first.
    std::ostringstream out, err;
    CHECK_EQ(sis::run({"add", "--id", "-1", "--name", "A", "--surname", "B", "--dept", "CSE",
                       "--email", "a@b.edu"},
                      out, err),
             sis::kExitUsageError);
    CHECK(err.str().find("Invalid input") != std::string::npos);
    CHECK_EQ(sis::run({"unknown"}, out, err), sis::kExitUsageError);
}

TEST(config_connection_string_escapes_quotes) {
    sis::DbConfig cfg;
    cfg.host = "sis-db";
    cfg.password = "it's\\secret";
    const std::string conn = cfg.connection_string();
    CHECK(conn.find("host='sis-db'") != std::string::npos);
    CHECK(conn.find("password='it\\'s\\\\secret'") != std::string::npos);
    CHECK(cfg.describe().find("secret") == std::string::npos);  // password never shown
}
