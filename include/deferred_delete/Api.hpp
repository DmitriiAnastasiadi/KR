#pragma once

#include "deferred_delete/Config.hpp"
#include "deferred_delete/Models.hpp"

#include <memory>
#include <vector>

namespace deferred_delete {

class CleanupService;
class IDeletedFileRepository;
class IFileSystem;
class ILogger;
class IPathValidator;
class IRetentionPolicy;

class IDeferredDeletionModule {
public:
    virtual ~IDeferredDeletionModule() = default;

    virtual FileId SoftDelete(const std::filesystem::path& filePath) = 0;
    virtual void RestoreFile(const FileId& fileId) = 0;
    virtual std::size_t PurgeExpiredFiles() = 0;
    virtual std::vector<DeletedFileMetadata> GetDeletedFiles() = 0;
};

struct ModuleDependencies {
    std::shared_ptr<IDeletedFileRepository> repository;
    std::shared_ptr<IFileSystem> fileSystem;
    std::shared_ptr<ILogger> logger;
    std::shared_ptr<IPathValidator> validator;
    std::shared_ptr<IRetentionPolicy> retentionPolicy;
};

class DeferredDeletionModule final : public IDeferredDeletionModule {
public:
    DeferredDeletionModule(ModuleConfig config, ModuleDependencies dependencies);
    ~DeferredDeletionModule() override;

    DeferredDeletionModule(const DeferredDeletionModule&) = delete;
    DeferredDeletionModule& operator=(const DeferredDeletionModule&) = delete;

    FileId SoftDelete(const std::filesystem::path& filePath) override;
    void RestoreFile(const FileId& fileId) override;
    std::size_t PurgeExpiredFiles() override;
    std::vector<DeletedFileMetadata> GetDeletedFiles() override;

    void StartCleanupService();
    void StopCleanupService();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

std::unique_ptr<IDeferredDeletionModule> CreatePostgresBackedModule(const ModuleConfig& config);

} // namespace deferred_delete
