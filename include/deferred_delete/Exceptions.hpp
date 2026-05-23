#pragma once

#include <stdexcept>
#include <string>

namespace deferred_delete {

class DeferredDeletionException : public std::runtime_error {
public:
    explicit DeferredDeletionException(const std::string& message)
        : std::runtime_error(message) {}
};

class ValidationException final : public DeferredDeletionException {
public:
    using DeferredDeletionException::DeferredDeletionException;
};

class FileSystemException final : public DeferredDeletionException {
public:
    using DeferredDeletionException::DeferredDeletionException;
};

class StorageException final : public DeferredDeletionException {
public:
    using DeferredDeletionException::DeferredDeletionException;
};

class NotFoundException final : public DeferredDeletionException {
public:
    using DeferredDeletionException::DeferredDeletionException;
};

class ConflictException final : public DeferredDeletionException {
public:
    using DeferredDeletionException::DeferredDeletionException;
};

} // namespace deferred_delete
