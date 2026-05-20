#pragma once

#include <chrono>
#include <deque>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace Core
{
    enum class LogLevel
    {
        Info,
        Warning,
        Error
    };

    struct LogEntry
    {
        LogLevel Level;
        std::string Message;
        double Timestamp;
    };

    class Logger
    {
    public:
        static Logger& Get();

        void Info(std::string_view message);
        void Warn(std::string_view message);
        void Error(std::string_view message);

        std::vector<LogEntry> GetHistory() const;
        void ClearHistory();

    private:
        Logger() = default;

        void Log(LogLevel level, std::string_view message);

        mutable std::mutex m_mutex;
        std::deque<LogEntry> m_history;
        static constexpr size_t MAX_HISTORY = 1000;
    };
}
