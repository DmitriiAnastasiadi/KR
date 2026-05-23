#pragma once

#include "deferred_delete/Config.hpp"

#include <atomic>
#include <chrono>
#include <functional>
#include <thread>

namespace deferred_delete {

class CleanupService final {
public:
    using PurgeCallback = std::function<std::size_t()>;

    CleanupService(CleanupConfig config, PurgeCallback purgeCallback);
    ~CleanupService();

    CleanupService(const CleanupService&) = delete;
    CleanupService& operator=(const CleanupService&) = delete;

    void Start();
    void Stop();
    bool IsRunning() const noexcept;

private:
    void Run();

    CleanupConfig config_;
    PurgeCallback purgeCallback_;
    std::atomic_bool running_{false};
    std::thread worker_;
};

} // namespace deferred_delete
