#include "deferred_delete/core/DefaultRetentionPolicy.hpp"

namespace deferred_delete {

DefaultRetentionPolicy::DefaultRetentionPolicy(std::chrono::hours retentionPeriod)
    : retentionPeriod_(retentionPeriod) {}

Clock::time_point DefaultRetentionPolicy::CalculateExpiration(Clock::time_point deletedAt) const {
    return deletedAt + retentionPeriod_;
}

} // namespace deferred_delete
