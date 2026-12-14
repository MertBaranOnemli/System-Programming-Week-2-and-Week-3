#pragma once

#include <optional>
#include <string>
#include <vector>

#include <pqxx/pqxx>

#include "sis/student.hpp"

namespace sis {

// All SQL for the `students` table lives here.
//
// Transaction management:
//   * every write (add / update / remove) runs inside ONE pqxx::work;
//   * it is committed with tx.commit() only when every step succeeded;
//   * if anything throws before commit, the pqxx::work destructor rolls the
//     transaction back automatically (RAII) - the database never ends up
//     half-changed.
// All values are sent as query PARAMETERS ($1, $2, ...), never pasted into
// the SQL text, so SQL injection is impossible.
class StudentRepository {
public:
    explicit StudentRepository(pqxx::connection& conn);

    // throws ConflictError if the id or the e-mail is already used
    void add(const Student& student);

    // ordered by id; optional exact department filter
    std::vector<Student> list(const std::optional<std::string>& department = std::nullopt);

    std::optional<Student> find(int id);

    // returns the updated record
    // throws NotFoundError / ConflictError (nothing is changed in that case)
    Student update(const StudentUpdate& changes);

    // throws NotFoundError
    void remove(int id);

    long count();

private:
    pqxx::connection& conn_;
};

}  // namespace sis
