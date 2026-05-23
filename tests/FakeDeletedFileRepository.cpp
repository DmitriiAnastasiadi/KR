#include "Fakes.hpp"

#include "deferred_delete/Exceptions.hpp"

#include <algorithm>

namespace deferred_delete::test {

void FakeDeletedFileRepository::FailNextSave() {
    std::lock_guard lock(mutex_);
    failNextSave_ = true;
}

void FakeDeletedFileRepository::Save(const DeletedFileMetadata& metadata) {
    std::lock_guard lock(mutex_);
    if (failNextSave_) {
        failNextSave_ = false;
        throw StorageException("Simulated PostgreSQL failure");
    }
    rows_.emplace(metadata.id, metadata);
}

std::optional<DeletedFileMetadata> FakeDeletedFileRepository::FindById(const FileId& id) {
    std::lock_guard lock(mutex_);
    const auto it = rows_.find(id);
    if (it == rows_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<DeletedFileMetadata> FakeDeletedFileRepository::FindActive() {
    std::lock_guard lock(mutex_);
    std::vector<DeletedFileMetadata> result;
    for (const auto& [_, row] : rows_) {
        if (!row.restored) {
            result.push_back(row);
        }
    }
    return result;
}

std::vector<DeletedFileMetadata> FakeDeletedFileRepository::FindExpired(Clock::time_point now) {
    std::lock_guard lock(mutex_);
    std::vector<DeletedFileMetadata> result;
    for (const auto& [_, row] : rows_) {
        if (!row.restored && row.expiresAt <= now) {
            result.push_back(row);
        }
    }
    return result;
}

void FakeDeletedFileRepository::MarkRestored(const FileId& id) {
    std::lock_guard lock(mutex_);
    auto it = rows_.find(id);
    if (it == rows_.end() || it->second.restored) {
        throw StorageException("Cannot mark restored");
    }
    it->second.restored = true;
}

void FakeDeletedFileRepository::DeleteById(const FileId& id) {
    std::lock_guard lock(mutex_);
    rows_.erase(id);
}

std::size_t FakeDeletedFileRepository::Size() const {
    std::lock_guard lock(mutex_);
    return rows_.size();
}

} // namespace deferred_delete::test
