#include "deferred_delete/cleanup/CleanupService.hpp"

#include <chrono>

namespace deferred_delete {

CleanupService::CleanupService(CleanupConfig config, PurgeCallback purgeCallback)
    : config_(config), purgeCallback_(std::move(purgeCallback)) {}

CleanupService::~CleanupService() {
    Stop();
}

void CleanupService::Start() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        return;
    }
    worker_ = std::thread(&CleanupService::Run, this);
}

void CleanupService::Stop() {
    bool expected = true;
    if (!running_.compare_exchange_strong(expected, false)) {
        return;
    }
    if (worker_.joinable()) {
        worker_.join();
    }
}

bool CleanupService::IsRunning() const noexcept {
    return running_.load();
}

void CleanupService::Run() {
    while (running_.load()) {
        if (purgeCallback_) {
            purgeCallback_();
        }

        const auto slice = std::chrono::milliseconds(100);
        auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(config_.interval);
        while (running_.load() && remaining.count() > 0) {
            const auto sleepFor = remaining < slice ? remaining : slice;
            std::this_thread::sleep_for(sleepFor);
            remaining -= sleepFor;
        }
    }
}

} // namespace deferred_delete
