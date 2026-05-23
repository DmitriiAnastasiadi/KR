#include "deferred_delete/validation/PathValidator.hpp"

#include "deferred_delete/Exceptions.hpp"

#include <algorithm>

namespace deferred_delete {

PathValidator::PathValidator(std::vector<std::filesystem::path> allowedRoots) {
    if (allowedRoots.empty()) {
        throw ValidationException("Allowed roots whitelist cannot be empty");
    }

    allowedRoots_.reserve(allowedRoots.size());
    for (const auto& root : allowedRoots) {
        auto normalized = std::filesystem::absolute(root).lexically_normal();
        if (IsSystemRoot(normalized)) {
            throw ValidationException("System root cannot be whitelisted: " + normalized.string());
        }
        allowedRoots_.push_back(std::move(normalized));
    }
}

std::filesystem::path PathValidator::NormalizeAndValidate(const std::filesystem::path& path) const {
    if (path.empty()) {
        throw ValidationException("Path cannot be empty");
    }
    if (path.string().find('\0') != std::string::npos) {
        throw ValidationException("Path contains null byte");
    }

    const auto normalized = std::filesystem::absolute(path).lexically_normal();
    if (IsSystemRoot(normalized)) {
        throw ValidationException("System directory deletion is forbidden: " + normalized.string());
    }

    const auto allowed = std::any_of(allowedRoots_.begin(), allowedRoots_.end(), [&](const auto& root) {
        return IsInsideRoot(normalized, root);
    });
    if (!allowed) {
        throw ValidationException("Path is outside allowed roots: " + normalized.string());
    }

    return normalized;
}

bool PathValidator::IsInsideRoot(const std::filesystem::path& path, const std::filesystem::path& root) {
    auto pathIt = path.begin();
    auto rootIt = root.begin();
    for (; rootIt != root.end(); ++rootIt, ++pathIt) {
        if (pathIt == path.end() || *pathIt != *rootIt) {
            return false;
        }
    }
    return true;
}

bool PathValidator::IsSystemRoot(const std::filesystem::path& path) {
    const auto normalized = path.lexically_normal();
    return normalized == normalized.root_path()
        || normalized == "/bin"
        || normalized == "/boot"
        || normalized == "/dev"
        || normalized == "/etc"
        || normalized == "/lib"
        || normalized == "/proc"
        || normalized == "/root"
        || normalized == "/sbin"
        || normalized == "/sys"
        || normalized == "/usr"
        || normalized == "/var";
}

} // namespace deferred_delete
