#include "deferred_delete/storage/PostgresDeletedFileRepository.hpp"

#include "deferred_delete/Exceptions.hpp"
#include "deferred_delete/util/Retry.hpp"

#include <pqxx/pqxx>

namespace deferred_delete {

namespace {

long long ToEpochMillis(Clock::time_point value) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(value.time_since_epoch()).count();
}

Clock::time_point FromEpochMillis(long long value) {
    return Clock::time_point{std::chrono::milliseconds{value}};
}

DeletedFileMetadata MapRow(const pqxx::row& row) {
    return DeletedFileMetadata{
        row["id"].as<std::string>(),
        row["original_path"].as<std::string>(),
        row["storage_path"].as<std::string>(),
        FromEpochMillis(row["deleted_at_ms"].as<long long>()),
        FromEpochMillis(row["expires_at_ms"].as<long long>()),
        row["restored"].as<bool>(),
        row["file_size"].as<std::uintmax_t>()
    };
}

const char* SelectColumnsSql() {
    return R"sql(
        id,
        original_path,
        storage_path,
        (EXTRACT(EPOCH FROM deleted_at) * 1000)::BIGINT AS deleted_at_ms,
        (EXTRACT(EPOCH FROM expires_at) * 1000)::BIGINT AS expires_at_ms,
        restored,
        file_size
    )sql";
}

} // namespace

PostgresDeletedFileRepository::PostgresDeletedFileRepository(
    std::shared_ptr<PostgresConnectionFactory> connectionFactory)
    : connectionFactory_(std::move(connectionFactory)) {
    if (!connectionFactory_) {
        throw StorageException("Postgres connection factory must not be null");
    }
}

void PostgresDeletedFileRepository::Save(const DeletedFileMetadata& metadata) {
    try {
        WithRetry(connectionFactory_->Retry(), [&] {
            auto connection = connectionFactory_->Create();
            pqxx::work transaction(*connection);
            transaction.exec_params(
                R"sql(
                    INSERT INTO deleted_files
                        (id, original_path, storage_path, deleted_at, expires_at, restored, file_size)
                    VALUES
                        ($1::uuid, $2, $3, to_timestamp($4::double precision / 1000.0),
                         to_timestamp($5::double precision / 1000.0), $6, $7)
                )sql",
                metadata.id,
                metadata.originalPath.string(),
                metadata.storagePath.string(),
                ToEpochMillis(metadata.deletedAt),
                ToEpochMillis(metadata.expiresAt),
                metadata.restored,
                metadata.fileSize);
            transaction.commit();
        });
    } catch (const std::exception& error) {
        throw StorageException("Failed to save deleted file metadata: " + std::string(error.what()));
    }
}

std::optional<DeletedFileMetadata> PostgresDeletedFileRepository::FindById(const FileId& id) {
    try {
        return WithRetry(connectionFactory_->Retry(), [&]() -> std::optional<DeletedFileMetadata> {
            auto connection = connectionFactory_->Create();
            pqxx::read_transaction transaction(*connection);
            auto result = transaction.exec_params(
                std::string("SELECT ") + SelectColumnsSql() + " FROM deleted_files WHERE id = $1::uuid",
                id);

            if (result.empty()) {
                return std::nullopt;
            }
            return MapRow(result.front());
        });
    } catch (const std::exception& error) {
        throw StorageException("Failed to find deleted file metadata: " + std::string(error.what()));
    }
}

std::vector<DeletedFileMetadata> PostgresDeletedFileRepository::FindActive() {
    try {
        return WithRetry(connectionFactory_->Retry(), [&] {
            auto connection = connectionFactory_->Create();
            pqxx::read_transaction transaction(*connection);
            auto result = transaction.exec(
                std::string("SELECT ") + SelectColumnsSql()
                + " FROM deleted_files WHERE restored = FALSE ORDER BY deleted_at DESC");

            std::vector<DeletedFileMetadata> files;
            files.reserve(result.size());
            for (const auto& row : result) {
                files.push_back(MapRow(row));
            }
            return files;
        });
    } catch (const std::exception& error) {
        throw StorageException("Failed to list deleted file metadata: " + std::string(error.what()));
    }
}

std::vector<DeletedFileMetadata> PostgresDeletedFileRepository::FindExpired(Clock::time_point now) {
    try {
        return WithRetry(connectionFactory_->Retry(), [&] {
            auto connection = connectionFactory_->Create();
            pqxx::read_transaction transaction(*connection);
            auto result = transaction.exec_params(
                std::string("SELECT ") + SelectColumnsSql()
                    + " FROM deleted_files WHERE restored = FALSE AND expires_at <= to_timestamp($1::double precision / 1000.0)",
                ToEpochMillis(now));

            std::vector<DeletedFileMetadata> files;
            files.reserve(result.size());
            for (const auto& row : result) {
                files.push_back(MapRow(row));
            }
            return files;
        });
    } catch (const std::exception& error) {
        throw StorageException("Failed to find expired deleted files: " + std::string(error.what()));
    }
}

void PostgresDeletedFileRepository::MarkRestored(const FileId& id) {
    try {
        WithRetry(connectionFactory_->Retry(), [&] {
            auto connection = connectionFactory_->Create();
            pqxx::work transaction(*connection);
            auto result = transaction.exec_params(
                "UPDATE deleted_files SET restored = TRUE WHERE id = $1::uuid AND restored = FALSE",
                id);
            if (result.affected_rows() != 1) {
                throw StorageException("Metadata row was not marked restored");
            }
            transaction.commit();
        });
    } catch (const std::exception& error) {
        throw StorageException("Failed to mark file restored: " + std::string(error.what()));
    }
}

void PostgresDeletedFileRepository::DeleteById(const FileId& id) {
    try {
        WithRetry(connectionFactory_->Retry(), [&] {
            auto connection = connectionFactory_->Create();
            pqxx::work transaction(*connection);
            transaction.exec_params("DELETE FROM deleted_files WHERE id = $1::uuid", id);
            transaction.commit();
        });
    } catch (const std::exception& error) {
        throw StorageException("Failed to delete metadata row: " + std::string(error.what()));
    }
}

} // namespace deferred_delete
