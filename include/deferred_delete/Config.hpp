#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

namespace deferred_delete {

struct RetryConfig {
    int maxAttempts{3};
    std::chrono::milliseconds baseDelay{100};
};

struct PostgreSqlConfig {
    std::string connectionString;
    RetryConfig retry;
};

struct CleanupConfig {
    bool autoStart{false};
    std::chrono::seconds interval{60};
};

struct ModuleConfig {
    std::filesystem::path storageRoot;
    std::filesystem::path logFilePath{"deferred_delete.log"};
    std::vector<std::filesystem::path> allowedRoots;
    std::chrono::hours retentionPeriod{std::chrono::hours{24 * 7}};
    PostgreSqlConfig postgres;
    CleanupConfig cleanup;
    RetryConfig fileRetry;
};

} // namespace deferred_delete
