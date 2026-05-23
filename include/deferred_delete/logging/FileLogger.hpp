#pragma once

#include "deferred_delete/core/Interfaces.hpp"

#include <filesystem>
#include <fstream>
#include <mutex>

namespace deferred_delete {

class FileLogger final : public ILogger {
public:
    explicit FileLogger(const std::filesystem::path& logFilePath);
    ~FileLogger() override;

    void Log(LogLevel level, const std::string& message) override;

private:
    static const char* ToString(LogLevel level);

    std::mutex mutex_;
    std::ofstream stream_;
};

} // namespace deferred_delete
