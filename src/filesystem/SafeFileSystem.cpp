#include "deferred_delete/filesystem/SafeFileSystem.hpp"

#include "deferred_delete/Exceptions.hpp"
#include "deferred_delete/util/Retry.hpp"

#include <fstream>

namespace deferred_delete {

SafeFileSystem::SafeFileSystem(RetryConfig retryConfig)
    : retryConfig_(retryConfig) {}

bool SafeFileSystem::Exists(const std::filesystem::path& path) const {
    return std::filesystem::exists(path);
}

bool SafeFileSystem::IsRegularFile(const std::filesystem::path& path) const {
    return std::filesystem::is_regular_file(path);
}

bool SafeFileSystem::IsReadable(const std::filesystem::path& path) const {
    std::ifstream stream(path, std::ios::binary);
    return stream.good();
}

std::uintmax_t SafeFileSystem::FileSize(const std::filesystem::path& path) const {
    return std::filesystem::file_size(path);
}

void SafeFileSystem::EnsureDirectory(const std::filesystem::path& path) {
    WithRetry(retryConfig_, [&] {
        std::filesystem::create_directories(path);
    });
}

void SafeFileSystem::MoveFile(const std::filesystem::path& from, const std::filesystem::path& to) {
    WithRetry(retryConfig_, [&] {
        if (to.has_parent_path()) {
            std::filesystem::create_directories(to.parent_path());
        }

        std::error_code renameError;
        std::filesystem::rename(from, to, renameError);
        if (!renameError) {
            return;
        }

        std::error_code copyError;
        std::filesystem::copy_file(from, to, std::filesystem::copy_options::overwrite_existing, copyError);
        if (copyError) {
            throw FileSystemException("Cannot copy file from " + from.string() + " to " + to.string()
                                      + ": " + copyError.message());
        }

        std::error_code removeError;
        std::filesystem::remove(from, removeError);
        if (removeError) {
            std::filesystem::remove(to);
            throw FileSystemException("Cannot remove original file after copy fallback: " + removeError.message());
        }
    });
}

void SafeFileSystem::RemoveFile(const std::filesystem::path& path) {
    WithRetry(retryConfig_, [&] {
        std::error_code error;
        const bool removed = std::filesystem::remove(path, error);
        if (error) {
            throw FileSystemException("Cannot remove file " + path.string() + ": " + error.message());
        }
        if (!removed) {
            throw FileSystemException("File was not removed: " + path.string());
        }
    });
}

} // namespace deferred_delete
