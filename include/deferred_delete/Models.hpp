#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>

namespace deferred_delete {

using Clock = std::chrono::system_clock;
using FileId = std::string;

struct DeletedFileMetadata {
    FileId id;
    std::filesystem::path originalPath;
    std::filesystem::path storagePath;
    Clock::time_point deletedAt;
    Clock::time_point expiresAt;
    bool restored{false};
    std::uintmax_t fileSize{0};
};

} // namespace deferred_delete
