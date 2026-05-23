#include "Fakes.hpp"

namespace deferred_delete::test {

FakeFileSystem::FakeFileSystem(RetryConfig retryConfig)
    : delegate_(retryConfig) {}

bool FakeFileSystem::Exists(const std::filesystem::path& path) const {
    return delegate_.Exists(path);
}

bool FakeFileSystem::IsRegularFile(const std::filesystem::path& path) const {
    return delegate_.IsRegularFile(path);
}

bool FakeFileSystem::IsReadable(const std::filesystem::path& path) const {
    return delegate_.IsReadable(path);
}

std::uintmax_t FakeFileSystem::FileSize(const std::filesystem::path& path) const {
    return delegate_.FileSize(path);
}

void FakeFileSystem::EnsureDirectory(const std::filesystem::path& path) {
    delegate_.EnsureDirectory(path);
}

void FakeFileSystem::MoveFile(const std::filesystem::path& from, const std::filesystem::path& to) {
    delegate_.MoveFile(from, to);
}

void FakeFileSystem::RemoveFile(const std::filesystem::path& path) {
    delegate_.RemoveFile(path);
}

} // namespace deferred_delete::test
