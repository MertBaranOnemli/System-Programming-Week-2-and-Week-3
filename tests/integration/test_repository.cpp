// Integration tests: run the real StudentRepository against PostgreSQL.
//
// Connection settings come from DB_HOST / DB_PORT / DB_NAME / DB_USER /
// DB_PASSWORD (scripts/test.sh passes them in). Tests run in a private
// schema `sis_test` with a copy of the real `students` table, so they
// never touch real student data. The schema is rebuilt before every test
// and dropped at the end.

#include <memory>

#include <pqxx/pqxx>

#include "sis/config.hpp"
#include "sis/errors.hpp"
#include "sis/student_repository.hpp"
#include "test_framework.hpp"

using sis::ConflictError;
using sis::NotFoundError;
using sis::Student;
using sis::StudentRepository;
using sis::StudentUpdate;

namespace {

std::unique_ptr<pqxx::connection>& connection() {
    static std::unique_ptr<pqxx::connection> conn;
    if (!conn) {
        conn = std::make_unique<pqxx::connection>(sis::DbConfig::from_env().connection_string());
    }
    return conn;
}

void reset_test_schema() {
    pqxx::connection& conn = *connection();
    pqxx::nontransaction tx(conn);
    tx.exec("DROP SCHEMA IF EXISTS sis_test CASCADE");
    tx.exec("CREATE SCHEMA sis_test");
    // Same columns, constraints and indexes as the real table
    tx.exec("CREATE TABLE sis_test.students (LIKE public.students INCLUDING ALL)");
    tx.exec("SET search_path TO sis_test");
}

void drop_test_schema() {
    if (connection()) {
        pqxx::nontransaction tx(*connection());
        tx.exec("DROP SCHEMA IF EXISTS sis_test CASCADE");
    }
}

Student make_student(int id, const std::string& email) {
    return Student{id, "Ali", "Yilmaz", "CSE", email};
}

StudentRepository repo() { return StudentRepository(*connection()); }

const bool hooks_installed = [] {
    sistest::before_each() = reset_test_schema;
    sistest::after_all() = drop_test_schema;
    return true;
}();

}  // namespace

TEST(db_add_then_find_returns_same_student) {
    auto r = repo();
    r.add(make_student(1001, "ali@school.edu"));
    const auto found = r.find(1001);
    CHECK(found.has_value());
    CHECK_EQ(found->name, std::string("Ali"));
    CHECK_EQ(found->email, std::string("ali@school.edu"));
    CHECK_EQ(r.count(), 1L);
}

TEST(db_list_is_sorted_and_filterable) {
    auto r = repo();
    r.add(Student{3, "Cem", "Kaya", "EE", "cem@school.edu"});
    r.add(Student{1, "Ali", "Yilmaz", "CSE", "ali@school.edu"});
    r.add(Student{2, "Ayse", "Demir", "CSE", "ayse@school.edu"});
    const auto all = r.list();
    CHECK_EQ(all.size(), 3u);
    CHECK_EQ(all[0].id, 1);
    CHECK_EQ(all[2].id, 3);
    CHECK_EQ(r.list(std::string("CSE")).size(), 2u);
    CHECK_EQ(r.list(std::string("ME")).size(), 0u);
}

TEST(db_duplicate_id_is_conflict) {
    auto r = repo();
    r.add(make_student(1001, "ali@school.edu"));
    CHECK_THROWS_AS(r.add(make_student(1001, "other@school.edu")), ConflictError);
    CHECK_EQ(r.count(), 1L);
}

TEST(db_duplicate_email_is_conflict) {
    auto r = repo();
    r.add(make_student(1001, "ali@school.edu"));
    CHECK_THROWS_AS(r.add(make_student(1002, "ali@school.edu")), ConflictError);
    CHECK(!r.find(1002).has_value());
}

TEST(db_update_changes_only_given_fields) {
    auto r = repo();
    r.add(make_student(1001, "ali@school.edu"));
    StudentUpdate u;
    u.id = 1001;
    u.email = "ali.yilmaz@school.edu";
    const Student updated = r.update(u);
    CHECK_EQ(updated.email, std::string("ali.yilmaz@school.edu"));
    CHECK_EQ(updated.name, std::string("Ali"));          // unchanged
    CHECK_EQ(updated.department, std::string("CSE"));    // unchanged
    const auto stored = r.find(1001);
    CHECK_EQ(stored->email, std::string("ali.yilmaz@school.edu"));
}

TEST(db_update_missing_student_is_not_found) {
    auto r = repo();
    StudentUpdate u;
    u.id = 4242;
    u.name = "Nobody";
    CHECK_THROWS_AS(r.update(u), NotFoundError);
}

TEST(db_failed_update_rolls_back_every_field) {
    // Transaction test: name AND a conflicting e-mail in one update.
    // The e-mail conflict must abort the whole transaction, so the name
    // must NOT change either.
    auto r = repo();
    r.add(Student{1, "Ali", "Yilmaz", "CSE", "ali@school.edu"});
    r.add(Student{2, "Ayse", "Demir", "CSE", "ayse@school.edu"});
    StudentUpdate u;
    u.id = 1;
    u.name = "Changed";
    u.email = "ayse@school.edu";
    CHECK_THROWS_AS(r.update(u), ConflictError);
    const auto after = r.find(1);
    CHECK_EQ(after->name, std::string("Ali"));
    CHECK_EQ(after->email, std::string("ali@school.edu"));
}

TEST(db_failed_add_leaves_table_unchanged) {
    auto r = repo();
    r.add(make_student(1, "a@school.edu"));
    r.add(make_student(2, "b@school.edu"));
    const long before = r.count();
    CHECK_THROWS_AS(r.add(make_student(3, "a@school.edu")), ConflictError);
    CHECK_EQ(r.count(), before);
    // the connection is still usable after the rollback
    r.add(make_student(3, "c@school.edu"));
    CHECK_EQ(r.count(), before + 1);
}

TEST(db_delete_removes_student) {
    auto r = repo();
    r.add(make_student(1001, "ali@school.edu"));
    r.remove(1001);
    CHECK(!r.find(1001).has_value());
    CHECK_EQ(r.count(), 0L);
}

TEST(db_delete_missing_student_is_not_found) {
    auto r = repo();
    CHECK_THROWS_AS(r.remove(9999), NotFoundError);
}

TEST(db_schema_rejects_invalid_rows_directly) {
    // Second line of defence: CHECK constraints in sql/init.sql
    pqxx::work tx(*connection());
    CHECK_THROWS_AS(tx.exec("INSERT INTO students (id, name, surname, department, email) "
                            "VALUES (-1, 'A', 'B', 'CSE', 'x@y.edu')"),
                    pqxx::check_violation);
}

TEST(db_sql_injection_is_stored_as_plain_text) {
    auto r = repo();
    // Bypass CLI validation on purpose: the repository must still be safe.
    r.add(Student{7, "Robert'); DROP TABLE students;--", "X", "CSE", "bobby@school.edu"});
    CHECK_EQ(r.count(), 1L);  // table still exists
    const auto stored = r.find(7);
    CHECK_EQ(stored->name, std::string("Robert'); DROP TABLE students;--"));
}

int main(int argc, char** argv) {
    try {
        connection();
    } catch (const std::exception& e) {
        std::cout << "cannot connect to test database (" << sis::DbConfig::from_env().describe()
                  << "): " << e.what() << '\n';
        return 1;
    }
    return sistest::run_main(argc, argv);
}
