#pragma once

#include "deferred_delete/Config.hpp"

#include <pqxx/connection.hxx>

#include <memory>

namespace deferred_delete {

class PostgresConnectionFactory final {
public:
    explicit PostgresConnectionFactory(PostgreSqlConfig config);
    std::unique_ptr<pqxx::connection> Create() const;
    const RetryConfig& Retry() const noexcept;

private:
    PostgreSqlConfig config_;
};

} // namespace deferred_delete
