#include "deferred_delete/core/DeferredDeletionOrchestrator.hpp"

#include "deferred_delete/Exceptions.hpp"
#include "deferred_delete/util/Uuid.hpp"

#include <sstream>

namespace deferred_delete {

DeferredDeletionOrchestrator::DeferredDeletionOrchestrator(
    ModuleConfig config,
    std::shared_ptr<IDeletedFileRepository> repository,
    std::shared_ptr<IFileSystem> fileSystem,
    std::shared_ptr<ILogger> logger,
    std::shared_ptr<IPathValidator> validator,
    std::shared_ptr<IRetentionPolicy> retentionPolicy)
    : config_(std::move(config)),
      repository_(std::move(repository)),
      fileSystem_(std::move(fileSystem)),
      logger_(std::move(logger)),
      validator_(std::move(validator)),
      retentionPolicy_(std::move(retentionPolicy)) {
    ValidateDependencies();
    fileSystem_->EnsureDirectory(config_.storageRoot);
}

FileId DeferredDeletionOrchestrator::SoftDelete(const std::filesystem::path& filePath) {
    std::lock_guard lock(operationMutex_);
    const auto normalized = validator_->NormalizeAndValidate(filePath);

    if (!fileSystem_->Exists(normalized)) {
        throw NotFoundException("File does not exist: " + normalized.string());
    }
    if (!fileSystem_->IsRegularFile(normalized)) {
        throw ValidationException("Path is not a regular file: " + normalized.string());
    }
    if (!fileSystem_->IsReadable(normalized)) {
        throw FileSystemException("File is not readable: " + normalized.string());
    }

    const auto id = GenerateUuidV4();
    const auto deletedAt = Clock::now();
    const auto metadata = DeletedFileMetadata{
        id,
        normalized,
        BuildStoragePath(id, normalized),
        deletedAt,
        retentionPolicy_->CalculateExpiration(deletedAt),
        false,
        fileSystem_->FileSize(normalized)
    };

    fileSystem_->MoveFile(metadata.originalPath, metadata.storagePath);
    try {
        repository_->Save(metadata);
    } catch (...) {
        try {
            fileSystem_->MoveFile(metadata.storagePath, metadata.originalPath);
        } catch (const std::exception& rollbackError) {
            logger_->Log(LogLevel::Error, "Rollback failed after repository save error: " + std::string(rollbackError.what()));
        }
        throw;
    }

    logger_->Log(LogLevel::Info, "Soft deleted file id=" + metadata.id + " original=" + metadata.originalPath.string());
    return metadata.id;
}

void DeferredDeletionOrchestrator::RestoreFile(const FileId& fileId) {
    std::lock_guard lock(operationMutex_);
    const auto metadata = repository_->FindById(fileId);
    if (!metadata.has_value()) {
        throw NotFoundException("Deleted file metadata not found: " + fileId);
    }
    if (metadata->restored) {
        throw ConflictException("File has already been restored: " + fileId);
    }
    if (!fileSystem_->Exists(metadata->storagePath)) {
        throw FileSystemException("Protected storage file is missing: " + metadata->storagePath.string());
    }

    const auto validatedOriginal = validator_->NormalizeAndValidate(metadata->originalPath);
    if (fileSystem_->Exists(validatedOriginal)) {
        throw ConflictException("Cannot restore because original path already exists: " + validatedOriginal.string());
    }

    fileSystem_->MoveFile(metadata->storagePath, validatedOriginal);
    try {
        repository_->MarkRestored(fileId);
    } catch (...) {
        try {
            fileSystem_->MoveFile(validatedOriginal, metadata->storagePath);
        } catch (const std::exception& rollbackError) {
            logger_->Log(LogLevel::Error, "Restore rollback failed: " + std::string(rollbackError.what()));
        }
        throw;
    }

    logger_->Log(LogLevel::Info, "Restored file id=" + fileId + " path=" + validatedOriginal.string());
}

std::size_t DeferredDeletionOrchestrator::PurgeExpiredFiles() {
    std::lock_guard lock(operationMutex_);
    const auto expired = repository_->FindExpired(Clock::now());
    std::size_t purged = 0;

    for (const auto& metadata : expired) {
        try {
            if (fileSystem_->Exists(metadata.storagePath)) {
                fileSystem_->RemoveFile(metadata.storagePath);
            }
            repository_->DeleteById(metadata.id);
            ++purged;
            logger_->Log(LogLevel::Info, "Purged expired file id=" + metadata.id);
        } catch (const std::exception& error) {
            logger_->Log(LogLevel::Error, "Failed to purge file id=" + metadata.id + ": " + error.what());
        }
    }

    return purged;
}

std::vector<DeletedFileMetadata> DeferredDeletionOrchestrator::GetDeletedFiles() {
    return repository_->FindActive();
}

std::filesystem::path DeferredDeletionOrchestrator::BuildStoragePath(const FileId& id,
                                                                     const std::filesystem::path& originalPath) const {
    auto filename = id;
    if (originalPath.has_extension()) {
        filename += originalPath.extension().string();
    }
    return std::filesystem::absolute(config_.storageRoot / filename).lexically_normal();
}

void DeferredDeletionOrchestrator::ValidateDependencies() const {
    if (!repository_ || !fileSystem_ || !logger_ || !validator_ || !retentionPolicy_) {
        throw DeferredDeletionException("Module dependencies must not be null");
    }
    if (config_.storageRoot.empty()) {
        throw ValidationException("Storage root cannot be empty");
    }
}

} // namespace deferred_delete
