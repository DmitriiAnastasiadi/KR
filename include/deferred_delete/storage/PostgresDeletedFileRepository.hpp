#pragma once

#include "deferred_delete/core/Interfaces.hpp"
#include "deferred_delete/storage/PostgresConnectionFactory.hpp"

#include <memory>

namespace deferred_delete {

class PostgresDeletedFileRepository final : public IDeletedFileRepository {
public:
    explicit PostgresDeletedFileRepository(std::shared_ptr<PostgresConnectionFactory> connectionFactory);

    void Save(const DeletedFileMetadata& metadata) override;
    std::optional<DeletedFileMetadata> FindById(const FileId& id) override;
    std::vector<DeletedFileMetadata> FindActive() override;
    std::vector<DeletedFileMetadata> FindExpired(Clock::time_point now) override;
    void MarkRestored(const FileId& id) override;
    void DeleteById(const FileId& id) override;

private:
    std::shared_ptr<PostgresConnectionFactory> connectionFactory_;
};

} // namespace deferred_delete
