#include "sis/database.hpp"

#include <chrono>
#include <cstdlib>
#include <thread>

#include "sis/logger.hpp"

namespace sis {
namespace {

int connect_attempts() {
    const char* raw = std::getenv("DB_CONNECT_RETRIES");
    if (raw == nullptr) {
        return 3;
    }
    const int value = std::atoi(raw);
    return (value >= 1 && value <= 30) ? value : 3;
}

}  // namespace

Database::Database(const DbConfig& config) {
    const int attempts = connect_attempts();
    for (int attempt = 1;; ++attempt) {
        try {
            conn_ = std::make_unique<pqxx::connection>(config.connection_string());
            Logger::debug("connected to " + config.describe() + " (attempt " +
                          std::to_string(attempt) + ")");
            return;
        } catch (const pqxx::broken_connection& e) {
            if (attempt >= attempts) {
                throw;  // the caller logs the final error
            }
            Logger::warn("connection attempt " + std::to_string(attempt) + " to " +
                         config.describe() + " failed, retrying");
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
}

std::string Database::server_version() {
    pqxx::nontransaction tx(*conn_);
    return tx.exec("SELECT version()")[0][0].as<std::string>();
}

bool Database::schema_ready() {
    pqxx::nontransaction tx(*conn_);
    return tx.exec("SELECT to_regclass('students') IS NOT NULL")[0][0].as<bool>();
}

}  // namespace sis
