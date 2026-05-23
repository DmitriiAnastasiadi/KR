#include "deferred_delete/Api.hpp"
#include "deferred_delete/Exceptions.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {

void WriteFile(const std::filesystem::path& path, const std::string& content) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream << content;
}

void PrintFileState(const std::string& label, const std::filesystem::path& path) {
    std::cout << label << ": " << path << " exists=" << std::boolalpha
              << std::filesystem::exists(path) << '\n';
}

} // namespace

int main() {
    using namespace deferred_delete;

    const char* connection = std::getenv("DMS_DEFERRED_DELETE_PG");
    if (connection == nullptr) {
        std::cerr << "Set DMS_DEFERRED_DELETE_PG, for example:\n"
                  << "postgresql://dms_user:secret@localhost:5432/dms\n";
        return 1;
    }

    const auto root = std::filesystem::temp_directory_path() / "dms_deferred_delete_showcase";
    const auto docs = root / "documents";
    const auto storage = root / "protected-storage";
    const auto logFile = root / "deferred-delete.log";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(docs);
    std::filesystem::create_directories(storage);

    ModuleConfig config;
    config.storageRoot = storage;
    config.logFilePath = logFile;
    config.allowedRoots = {docs};
    config.retentionPeriod = std::chrono::hours{24 * 7};
    config.postgres.connectionString = connection;
    config.cleanup.autoStart = false;

    try {
        auto module = CreatePostgresBackedModule(config);

        const auto restorePath = docs / "contract_for_restore.txt";
        WriteFile(restorePath, "Important contract");

        std::cout << "=== Soft delete + restore scenario ===\n";
        PrintFileState("Before soft delete", restorePath);
        const auto restoredId = module->SoftDelete(restorePath);
        std::cout << "SoftDelete returned id=" << restoredId << '\n';
        PrintFileState("After soft delete original", restorePath);
        std::cout << "Active deleted files=" << module->GetDeletedFiles().size() << '\n';

        module->RestoreFile(restoredId);
        PrintFileState("After restore original", restorePath);

        std::cout << "\n=== Expired purge scenario ===\n";
        ModuleConfig expiredConfig = config;
        expiredConfig.retentionPeriod = std::chrono::hours{-1};
        auto expiredModule = CreatePostgresBackedModule(expiredConfig);

        const auto purgePath = docs / "expired_document.txt";
        WriteFile(purgePath, "Expired document");
        const auto expiredId = expiredModule->SoftDelete(purgePath);
        std::cout << "Expired SoftDelete returned id=" << expiredId << '\n';
        const auto purged = expiredModule->PurgeExpiredFiles();
        std::cout << "PurgeExpiredFiles purged=" << purged << '\n';
        PrintFileState("After purge original", purgePath);

        std::cout << "\nWorkspace: " << root << '\n';
        std::cout << "Log file: " << logFile << '\n';
    } catch (const DeferredDeletionException& error) {
        std::cerr << "Showcase failed: " << error.what() << '\n';
        return 2;
    }

    return 0;
}
