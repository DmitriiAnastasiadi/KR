#pragma once

#include "deferred_delete/Config.hpp"
#include "deferred_delete/core/Interfaces.hpp"

#include <memory>
#include <mutex>

namespace deferred_delete {

class DeferredDeletionOrchestrator final {
public:
    DeferredDeletionOrchestrator(ModuleConfig config,
                                 std::shared_ptr<IDeletedFileRepository> repository,
                                 std::shared_ptr<IFileSystem> fileSystem,
                                 std::shared_ptr<ILogger> logger,
                                 std::shared_ptr<IPathValidator> validator,
                                 std::shared_ptr<IRetentionPolicy> retentionPolicy);

    FileId SoftDelete(const std::filesystem::path& filePath);
    void RestoreFile(const FileId& fileId);
    std::size_t PurgeExpiredFiles();
    std::vector<DeletedFileMetadata> GetDeletedFiles();

private:
    std::filesystem::path BuildStoragePath(const FileId& id, const std::filesystem::path& originalPath) const;
    void ValidateDependencies() const;

    ModuleConfig config_;
    std::shared_ptr<IDeletedFileRepository> repository_;
    std::shared_ptr<IFileSystem> fileSystem_;
    std::shared_ptr<ILogger> logger_;
    std::shared_ptr<IPathValidator> validator_;
    std::shared_ptr<IRetentionPolicy> retentionPolicy_;
    mutable std::mutex operationMutex_;
};

} // namespace deferred_delete
