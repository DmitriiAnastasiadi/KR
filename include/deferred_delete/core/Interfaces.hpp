#pragma once

#include "deferred_delete/Models.hpp"

#include <filesystem>
#include <optional>
#include <vector>

namespace deferred_delete {

enum class LogLevel {
    Info,
    Warning,
    Error
};

class ILogger {
public:
    virtual ~ILogger() = default;
    virtual void Log(LogLevel level, const std::string& message) = 0;
};

class IRetentionPolicy {
public:
    virtual ~IRetentionPolicy() = default;
    virtual Clock::time_point CalculateExpiration(Clock::time_point deletedAt) const = 0;
};

class IPathValidator {
public:
    virtual ~IPathValidator() = default;
    virtual std::filesystem::path NormalizeAndValidate(const std::filesystem::path& path) const = 0;
};

class IFileSystem {
public:
    virtual ~IFileSystem() = default;
    virtual bool Exists(const std::filesystem::path& path) const = 0;
    virtual bool IsRegularFile(const std::filesystem::path& path) const = 0;
    virtual bool IsReadable(const std::filesystem::path& path) const = 0;
    virtual std::uintmax_t FileSize(const std::filesystem::path& path) const = 0;
    virtual void EnsureDirectory(const std::filesystem::path& path) = 0;
    virtual void MoveFile(const std::filesystem::path& from, const std::filesystem::path& to) = 0;
    virtual void RemoveFile(const std::filesystem::path& path) = 0;
};

class IDeletedFileRepository {
public:
    virtual ~IDeletedFileRepository() = default;
    virtual void Save(const DeletedFileMetadata& metadata) = 0;
    virtual std::optional<DeletedFileMetadata> FindById(const FileId& id) = 0;
    virtual std::vector<DeletedFileMetadata> FindActive() = 0;
    virtual std::vector<DeletedFileMetadata> FindExpired(Clock::time_point now) = 0;
    virtual void MarkRestored(const FileId& id) = 0;
    virtual void DeleteById(const FileId& id) = 0;
};

} // namespace deferred_delete
