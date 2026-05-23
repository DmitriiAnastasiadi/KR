#pragma once

#include "deferred_delete/core/Interfaces.hpp"

#include <vector>

namespace deferred_delete {

class PathValidator final : public IPathValidator {
public:
    explicit PathValidator(std::vector<std::filesystem::path> allowedRoots);

    std::filesystem::path NormalizeAndValidate(const std::filesystem::path& path) const override;

private:
    static bool IsInsideRoot(const std::filesystem::path& path, const std::filesystem::path& root);
    static bool IsSystemRoot(const std::filesystem::path& path);

    std::vector<std::filesystem::path> allowedRoots_;
};

} // namespace deferred_delete
