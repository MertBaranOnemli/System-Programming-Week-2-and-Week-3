#include "sis/student_repository.hpp"

#include "sis/errors.hpp"
#include "sis/logger.hpp"

namespace sis {
namespace {

constexpr const char* kColumns = "id, name, surname, department, email";

Student to_student(const pqxx::row& row) {
    Student s;
    s.id = row["id"].as<int>();
    s.name = row["name"].as<std::string>();
    s.surname = row["surname"].as<std::string>();
    s.department = row["department"].as<std::string>();
    s.email = row["email"].as<std::string>();
    return s;
}

std::string id_text(int id) { return std::to_string(id); }

}  // namespace

StudentRepository::StudentRepository(pqxx::connection& conn) : conn_(conn) {}

void StudentRepository::add(const Student& s) {
    pqxx::work tx(conn_);

    // Friendly checks first (clear error messages) ...
    if (!tx.exec_params("SELECT 1 FROM students WHERE id = $1", s.id).empty()) {
        throw ConflictError("a student with id " + id_text(s.id) + " already exists");
    }
    if (!tx.exec_params("SELECT 1 FROM students WHERE email = $1", s.email).empty()) {
        throw ConflictError("e-mail " + s.email + " is already used by another student");
    }

    // ... the UNIQUE constraints still protect us if two clients race.
    try {
        tx.exec_params(
            "INSERT INTO students (id, name, surname, department, email) "
            "VALUES ($1, $2, $3, $4, $5)",
            s.id, s.name, s.surname, s.department, s.email);
    } catch (const pqxx::unique_violation&) {
        throw ConflictError("id " + id_text(s.id) + " or e-mail " + s.email +
                            " is already in use");
    }

    tx.commit();
    Logger::info("add: student " + id_text(s.id) + " committed");
}

std::vector<Student> StudentRepository::list(const std::optional<std::string>& department) {
    pqxx::read_transaction tx(conn_);
    const std::string base = std::string("SELECT ") + kColumns + " FROM students";
    const pqxx::result rows =
        department ? tx.exec_params(base + " WHERE department = $1 ORDER BY id", *department)
                   : tx.exec(base + " ORDER BY id");

    std::vector<Student> students;
    students.reserve(rows.size());
    for (const auto& row : rows) {
        students.push_back(to_student(row));
    }
    return students;
}

std::optional<Student> StudentRepository::find(int id) {
    pqxx::read_transaction tx(conn_);
    const pqxx::result rows = tx.exec_params(
        std::string("SELECT ") + kColumns + " FROM students WHERE id = $1", id);
    if (rows.empty()) {
        return std::nullopt;
    }
    return to_student(rows[0]);
}

Student StudentRepository::update(const StudentUpdate& u) {
    pqxx::work tx(conn_);

    // Lock the row so nobody else can change it until we commit.
    if (tx.exec_params("SELECT id FROM students WHERE id = $1 FOR UPDATE", u.id).empty()) {
        throw NotFoundError("no student with id " + id_text(u.id));
    }
    if (u.email && !tx.exec_params("SELECT 1 FROM students WHERE email = $1 AND id <> $2",
                                   *u.email, u.id)
                        .empty()) {
        throw ConflictError("e-mail " + *u.email + " is already used by another student");
    }

    // NULL parameters (fields not given) keep the old value via COALESCE.
    pqxx::result rows;
    try {
        rows = tx.exec_params(
            "UPDATE students SET "
            "  name       = COALESCE($2, name), "
            "  surname    = COALESCE($3, surname), "
            "  department = COALESCE($4, department), "
            "  email      = COALESCE($5, email), "
            "  updated_at = now() "
            "WHERE id = $1 RETURNING " + std::string(kColumns),
            u.id, u.name, u.surname, u.department, u.email);
    } catch (const pqxx::unique_violation&) {
        throw ConflictError("e-mail " + u.email.value_or("") + " is already in use");
    }

    tx.commit();
    Logger::info("update: student " + id_text(u.id) + " committed");
    return to_student(rows[0]);
}

void StudentRepository::remove(int id) {
    pqxx::work tx(conn_);
    if (tx.exec_params("DELETE FROM students WHERE id = $1 RETURNING id", id).empty()) {
        throw NotFoundError("no student with id " + id_text(id));
    }
    tx.commit();
    Logger::info("delete: student " + id_text(id) + " committed");
}

long StudentRepository::count() {
    pqxx::read_transaction tx(conn_);
    return tx.exec("SELECT count(*) FROM students")[0][0].as<long>();
}

}  // namespace sis
