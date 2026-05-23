#include "deferred_delete/Api.hpp"
#include "deferred_delete/Exceptions.hpp"

#include <cstdlib>
#include <iostream>

int main() {
    using namespace deferred_delete;

    const char* connection = std::getenv("DMS_DEFERRED_DELETE_PG");
    if (connection == nullptr) {
        std::cerr << "Set DMS_DEFERRED_DELETE_PG, for example:\n"
                  << "postgresql://dms:dms@localhost:5432/dms\n";
        return 1;
    }

    ModuleConfig config;
    config.storageRoot = "/var/lib/dms/deferred-delete";
    config.logFilePath = "/var/log/dms/deferred-delete.log";
    config.allowedRoots = {"/srv/dms/documents"};
    config.retentionPeriod = std::chrono::hours{24 * 7};
    config.postgres.connectionString = connection;
    config.cleanup.autoStart = true;
    config.cleanup.interval = std::chrono::seconds{300};

    auto module = CreatePostgresBackedModule(config);

    try {
        const auto id = module->SoftDelete("/srv/dms/documents/contracts/demo.pdf");
        std::cout << "Document moved to protected storage, id=" << id << '\n';

        // Later, if a DMS user presses Restore:
        module->RestoreFile(id);
        std::cout << "Document restored\n";
    } catch (const DeferredDeletionException& error) {
        std::cerr << "Deferred deletion failed: " << error.what() << '\n';
        return 2;
    }

    return 0;
}
