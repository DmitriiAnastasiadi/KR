#pragma once

#include "deferred_delete/core/Interfaces.hpp"

namespace deferred_delete {

class DefaultRetentionPolicy final : public IRetentionPolicy {
public:
    explicit DefaultRetentionPolicy(std::chrono::hours retentionPeriod);
    Clock::time_point CalculateExpiration(Clock::time_point deletedAt) const override;

private:
    std::chrono::hours retentionPeriod_;
};

} // namespace deferred_delete
