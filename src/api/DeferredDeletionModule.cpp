#include "deferred_delete/Api.hpp"

#include "deferred_delete/Exceptions.hpp"
#include "deferred_delete/cleanup/CleanupService.hpp"
#include "deferred_delete/core/DefaultRetentionPolicy.hpp"
#include "deferred_delete/core/DeferredDeletionOrchestrator.hpp"
#include "deferred_delete/filesystem/SafeFileSystem.hpp"
#include "deferred_delete/logging/FileLogger.hpp"
#include "deferred_delete/validation/PathValidator.hpp"

#ifdef DEFERRED_DELETE_ENABLE_POSTGRES
#include "deferred_delete/storage/PostgresDeletedFileRepository.hpp"
#endif

namespace deferred_delete {

struct DeferredDeletionModule::Impl {
    Impl(ModuleConfig moduleConfig, ModuleDependencies deps)
        : config(std::move(moduleConfig)),
          orchestrator(config,
                       std::move(deps.repository),
                       std::move(deps.fileSystem),
                       std::move(deps.logger),
                       std::move(deps.validator),
                       std::move(deps.retentionPolicy)),
          cleanupService(config.cleanup, [this] { return orchestrator.PurgeExpiredFiles(); }) {}

    ModuleConfig config;
    DeferredDeletionOrchestrator orchestrator;
    CleanupService cleanupService;
};

DeferredDeletionModule::DeferredDeletionModule(ModuleConfig config, ModuleDependencies dependencies)
    : impl_(std::make_unique<Impl>(std::move(config), std::move(dependencies))) {
    if (impl_->config.cleanup.autoStart) {
        impl_->cleanupService.Start();
    }
}

DeferredDeletionModule::~DeferredDeletionModule() = default;

FileId DeferredDeletionModule::SoftDelete(const std::filesystem::path& filePath) {
    return impl_->orchestrator.SoftDelete(filePath);
}

void DeferredDeletionModule::RestoreFile(const FileId& fileId) {
    impl_->orchestrator.RestoreFile(fileId);
}

std::size_t DeferredDeletionModule::PurgeExpiredFiles() {
    return impl_->orchestrator.PurgeExpiredFiles();
}

std::vector<DeletedFileMetadata> DeferredDeletionModule::GetDeletedFiles() {
    return impl_->orchestrator.GetDeletedFiles();
}

void DeferredDeletionModule::StartCleanupService() {
    impl_->cleanupService.Start();
}

void DeferredDeletionModule::StopCleanupService() {
    impl_->cleanupService.Stop();
}

std::unique_ptr<IDeferredDeletionModule> CreatePostgresBackedModule(const ModuleConfig& config) {
#ifdef DEFERRED_DELETE_ENABLE_POSTGRES
    auto connectionFactory = std::make_shared<PostgresConnectionFactory>(config.postgres);
    ModuleDependencies dependencies{
        std::make_shared<PostgresDeletedFileRepository>(connectionFactory),
        std::make_shared<SafeFileSystem>(config.fileRetry),
        std::make_shared<FileLogger>(config.logFilePath),
        std::make_shared<PathValidator>(config.allowedRoots),
        std::make_shared<DefaultRetentionPolicy>(config.retentionPeriod)
    };
    return std::make_unique<DeferredDeletionModule>(config, std::move(dependencies));
#else
    (void)config;
    throw DeferredDeletionException("PostgreSQL adapter is disabled. Configure with DEFERRED_DELETE_ENABLE_POSTGRES=ON.");
#endif
}

} // namespace deferred_delete
