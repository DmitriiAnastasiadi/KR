#include "Fakes.hpp"

namespace deferred_delete::test {

void MemoryLogger::Log(LogLevel level, const std::string& message) {
    std::lock_guard lock(mutex_);
    messages_.push_back(std::to_string(static_cast<int>(level)) + ":" + message);
}

std::vector<std::string> MemoryLogger::Messages() const {
    std::lock_guard lock(mutex_);
    return messages_;
}

} // namespace deferred_delete::test
