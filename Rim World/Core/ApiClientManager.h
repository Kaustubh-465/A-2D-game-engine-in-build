#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace Core
{
    struct ApiResponse
    {
        int statusCode = 0;
        std::string body;
        bool success() const { return statusCode >= 200 && statusCode < 300; }
    };

    using ApiRequestFn = std::function<ApiResponse()>;

    struct RateLimitConfig
    {
        double maxReqPerSec = 10.0;
        double warmUpDurationSec = 30.0;
        int maxRetries = 5;
        double baseBackoffSec = 1.0;
        double maxBackoffSec = 60.0;
    };

    class ApiClientManager
    {
    public:
        explicit ApiClientManager(const RateLimitConfig& config = {});

        ApiResponse Execute(const ApiRequestFn& request);

        void Shutdown();

        double GetCurrentRate() const;
        bool IsWarmedUp() const;

    private:
        double GetWarmUpRate() const;
        double GetCurrentMaxRate() const;
        bool TryConsumeToken();
        void WaitForToken();
        double ComputeBackoff(int attempt) const;

        RateLimitConfig m_config;

        std::chrono::steady_clock::time_point m_startTime;
        std::atomic<bool> m_running{ true };

        std::mutex m_bucketMutex;
        double m_tokens;
        std::chrono::steady_clock::time_point m_lastRefill;

        std::mutex m_logMutex;
    };
}
