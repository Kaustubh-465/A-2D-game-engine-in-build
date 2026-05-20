#include "Logger.h"
#include <chrono>
#include <iostream>

namespace Core
{
    Logger& Logger::Get()
    {
        static Logger instance;
        return instance;
    }

    void Logger::Info(std::string_view message)
    {
        Log(LogLevel::Info, message);
    }

    void Logger::Warn(std::string_view message)
    {
        Log(LogLevel::Warning, message);
    }

    void Logger::Error(std::string_view message)
    {
        Log(LogLevel::Error, message);
    }

    std::vector<LogEntry> Logger::GetHistory() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return std::vector<LogEntry>(m_history.begin(), m_history.end());
    }

    void Logger::ClearHistory()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_history.clear();
    }

    void Logger::Log(LogLevel level, std::string_view message)
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto now = std::chrono::steady_clock::now();
        double timestamp = std::chrono::duration<double>(now.time_since_epoch()).count();

        LogEntry entry{ level, std::string(message), timestamp };
        m_history.push_back(std::move(entry));

        if (m_history.size() > MAX_HISTORY)
        {
            m_history.pop_front();
        }

        const char* levelStr = "";
        switch (level)
        {
        case LogLevel::Info:    levelStr = "[INFO]";    break;
        case LogLevel::Warning: levelStr = "[WARN]";    break;
        case LogLevel::Error:   levelStr = "[ERROR]";   break;
        }

        std::cout << levelStr << " " << message << std::endl;
    }
}
