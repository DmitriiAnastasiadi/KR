#include "deferred_delete/logging/FileLogger.hpp"

#include "deferred_delete/Exceptions.hpp"

#include <chrono>
#include <iomanip>

namespace deferred_delete {

FileLogger::FileLogger(const std::filesystem::path& logFilePath) {
    if (logFilePath.has_parent_path()) {
        std::filesystem::create_directories(logFilePath.parent_path());
    }
    stream_.open(logFilePath, std::ios::app);
    if (!stream_) {
        throw FileSystemException("Cannot open log file: " + logFilePath.string());
    }
}

FileLogger::~FileLogger() {
    std::lock_guard lock(mutex_);
    if (stream_.is_open()) {
        stream_.flush();
    }
}

void FileLogger::Log(LogLevel level, const std::string& message) {
    std::lock_guard lock(mutex_);
    const auto now = Clock::now();
    const auto time = Clock::to_time_t(now);

    stream_ << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S")
            << " [" << ToString(level) << "] " << message << '\n';
    stream_.flush();
}

const char* FileLogger::ToString(LogLevel level) {
    switch (level) {
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warning:
            return "WARNING";
        case LogLevel::Error:
            return "ERROR";
    }
    return "UNKNOWN";
}

} // namespace deferred_delete
