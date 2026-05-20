#include "ApiClientManager.h"
#include "Logger.h"

#include <cmath>
#include <random>

namespace Core
{
    ApiClientManager::ApiClientManager(const RateLimitConfig& config)
        : m_config(config)
        , m_startTime(std::chrono::steady_clock::now())
        , m_tokens(config.maxReqPerSec)
        , m_lastRefill(std::chrono::steady_clock::now())
    {
        Logger::Get().Info(std::string("ApiClientManager initialized: max=") +
                           std::to_string(config.maxReqPerSec) + " req/s, warmup=" +
                           std::to_string(config.warmUpDurationSec) + "s, maxRetries=" +
                           std::to_string(config.maxRetries));
    }

    void ApiClientManager::Shutdown()
    {
        m_running.store(false);
    }

    double ApiClientManager::GetCurrentRate() const
    {
        return GetCurrentMaxRate();
    }

    bool ApiClientManager::IsWarmedUp() const
    {
        auto elapsed = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - m_startTime).count();
        return elapsed >= m_config.warmUpDurationSec;
    }

    double ApiClientManager::GetWarmUpRate() const
    {
        auto elapsed = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - m_startTime).count();

        if (elapsed >= m_config.warmUpDurationSec)
        {
            return m_config.maxReqPerSec;
        }

        double progress = elapsed / m_config.warmUpDurationSec;
        double minRate = 1.0;
        return minRate + (m_config.maxReqPerSec - minRate) * progress;
    }

    double ApiClientManager::GetCurrentMaxRate() const
    {
        return GetWarmUpRate();
    }

    bool ApiClientManager::TryConsumeToken()
    {
        std::lock_guard<std::mutex> lock(m_bucketMutex);

        auto now = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration<double>(now - m_lastRefill).count();
        m_lastRefill = now;

        double rate = GetCurrentMaxRate();
        m_tokens += elapsed * rate;
        if (m_tokens > rate)
        {
            m_tokens = rate;
        }

        if (m_tokens >= 1.0)
        {
            m_tokens -= 1.0;
            return true;
        }

        return false;
    }

    void ApiClientManager::WaitForToken()
    {
        while (m_running.load())
        {
            if (TryConsumeToken())
            {
                return;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    double ApiClientManager::ComputeBackoff(int attempt) const
    {
        double exponential = m_config.baseBackoffSec * std::pow(2.0, attempt);
        double capped = std::min(exponential, m_config.maxBackoffSec);

        thread_local std::mt19937 rng(
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::uniform_real_distribution<double> dist(0.0, capped);

        return dist(rng);
    }

    ApiResponse ApiClientManager::Execute(const ApiRequestFn& request)
    {
        for (int attempt = 0; attempt <= m_config.maxRetries; attempt++)
        {
            if (attempt > 0)
            {
                double sleepTime = ComputeBackoff(attempt - 1);
                Logger::Get().Warn(std::string("Retry ") + std::to_string(attempt) +
                                   "/" + std::to_string(m_config.maxRetries) +
                                   ", backing off for " + std::to_string(sleepTime) + "s");

                std::this_thread::sleep_for(
                    std::chrono::milliseconds(static_cast<int>(sleepTime * 1000)));
            }

            WaitForToken();

            ApiResponse response;
            try
            {
                response = request();
            }
            catch (const std::exception& e)
            {
                Logger::Get().Error(std::string("Request exception: ") + e.what());
                continue;
            }

            if (response.statusCode == 429 || response.statusCode == 503)
            {
                Logger::Get().Warn(std::string("Rate limited (HTTP ") +
                                   std::to_string(response.statusCode) + ")");
                continue;
            }

            return response;
        }

        Logger::Get().Error("All retries exhausted");
        return ApiResponse{ 0, "", false };
    }
}
