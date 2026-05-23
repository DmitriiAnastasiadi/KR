#pragma once

#include "deferred_delete/core/Interfaces.hpp"
#include "deferred_delete/filesystem/SafeFileSystem.hpp"

#include <mutex>
#include <unordered_map>

namespace deferred_delete::test {

class FakeDeletedFileRepository final : public IDeletedFileRepository {
public:
    void FailNextSave();
    void Save(const DeletedFileMetadata& metadata) override;
    std::optional<DeletedFileMetadata> FindById(const FileId& id) override;
    std::vector<DeletedFileMetadata> FindActive() override;
    std::vector<DeletedFileMetadata> FindExpired(Clock::time_point now) override;
    void MarkRestored(const FileId& id) override;
    void DeleteById(const FileId& id) override;
    std::size_t Size() const;

private:
    mutable std::mutex mutex_;
    std::unordered_map<FileId, DeletedFileMetadata> rows_;
    bool failNextSave_{false};
};

class FakeFileSystem final : public IFileSystem {
public:
    explicit FakeFileSystem(RetryConfig retryConfig = {});

    bool Exists(const std::filesystem::path& path) const override;
    bool IsRegularFile(const std::filesystem::path& path) const override;
    bool IsReadable(const std::filesystem::path& path) const override;
    std::uintmax_t FileSize(const std::filesystem::path& path) const override;
    void EnsureDirectory(const std::filesystem::path& path) override;
    void MoveFile(const std::filesystem::path& from, const std::filesystem::path& to) override;
    void RemoveFile(const std::filesystem::path& path) override;

private:
    SafeFileSystem delegate_;
};

class MemoryLogger final : public ILogger {
public:
    void Log(LogLevel level, const std::string& message) override;
    std::vector<std::string> Messages() const;

private:
    mutable std::mutex mutex_;
    std::vector<std::string> messages_;
};

} // namespace deferred_delete::test
