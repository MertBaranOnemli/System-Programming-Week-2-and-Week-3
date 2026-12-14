#pragma once

#include <memory>
#include <string>

#include <pqxx/pqxx>

#include "sis/config.hpp"

namespace sis {

// Owns the libpqxx connection.
// Connecting is retried a few times (DB_CONNECT_RETRIES, default 3, one
// second apart) so a short network hiccup or a database that is still
// starting does not immediately fail the command.
class Database {
public:
    // throws pqxx::broken_connection when every attempt failed
    explicit Database(const DbConfig& config);

    pqxx::connection& connection() { return *conn_; }

    // Full PostgreSQL version string, e.g. "PostgreSQL 18.1 on x86_64...".
    std::string server_version();

    // True if the `students` table (created by sql/init.sql) exists.
    bool schema_ready();

private:
    std::unique_ptr<pqxx::connection> conn_;
};

}  // namespace sis
