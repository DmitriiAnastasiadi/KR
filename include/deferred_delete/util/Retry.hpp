#pragma once

#include "deferred_delete/Config.hpp"

#include <chrono>
#include <exception>
#include <string>
#include <thread>
#include <utility>

namespace deferred_delete {

template <typename Func>
decltype(auto) WithRetry(const RetryConfig& config, Func&& func) {
    std::exception_ptr lastError;
    const int attempts = config.maxAttempts > 0 ? config.maxAttempts : 1;

    for (int attempt = 1; attempt <= attempts; ++attempt) {
        try {
            return std::forward<Func>(func)();
        } catch (...) {
            lastError = std::current_exception();
            if (attempt == attempts) {
                break;
            }
            std::this_thread::sleep_for(config.baseDelay * attempt);
        }
    }

    std::rethrow_exception(lastError);
}

} // namespace deferred_delete
