#include "deferred_delete/storage/PostgresConnectionFactory.hpp"

#include <pqxx/pqxx>

namespace deferred_delete {

PostgresConnectionFactory::PostgresConnectionFactory(PostgreSqlConfig config)
    : config_(std::move(config)) {}

std::unique_ptr<pqxx::connection> PostgresConnectionFactory::Create() const {
    return std::make_unique<pqxx::connection>(config_.connectionString);
}

const RetryConfig& PostgresConnectionFactory::Retry() const noexcept {
    return config_.retry;
}

} // namespace deferred_delete
