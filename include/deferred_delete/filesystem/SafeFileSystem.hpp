#pragma once

#include "deferred_delete/Config.hpp"
#include "deferred_delete/core/Interfaces.hpp"

namespace deferred_delete {

class SafeFileSystem final : public IFileSystem {
public:
    explicit SafeFileSystem(RetryConfig retryConfig);

    bool Exists(const std::filesystem::path& path) const override;
    bool IsRegularFile(const std::filesystem::path& path) const override;
    bool IsReadable(const std::filesystem::path& path) const override;
    std::uintmax_t FileSize(const std::filesystem::path& path) const override;
    void EnsureDirectory(const std::filesystem::path& path) override;
    void MoveFile(const std::filesystem::path& from, const std::filesystem::path& to) override;
    void RemoveFile(const std::filesystem::path& path) override;

private:
    RetryConfig retryConfig_;
};

} // namespace deferred_delete
