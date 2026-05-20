#pragma once

#include <chrono>
#include <string>

namespace Core
{
    enum class Season
    {
        Summer,
        Monsoon,
        Winter
    };

    class TimeSystem
    {
    public:
        static TimeSystem& Get();

        void Update();

        float GetDeltaTime() const;

        void SetTimeScale(float scale);
        float GetTimeScale() const;

        void SetRealSecondsPerDay(float seconds);
        float GetRealSecondsPerDay() const;

        Season GetCurrentSeason() const;
        void SetSeason(Season season);
        int GetSeasonDay() const;
        int GetDaysPerSeason() const;

        int GetTicks() const;
        int GetHours() const;
        int GetMinutes() const;
        int GetDays() const;
        int GetTotalTicks() const;

        float GetTimeOfDayFraction() const;

        void SetTickRate(int ticksPerSecond);
        int GetTickRate() const;

        void AdvanceWorldClock();

        std::string GetFormattedTime() const;

    private:
        TimeSystem();

        std::chrono::steady_clock::time_point m_lastFrame;

        float m_deltaTime;
        float m_timeScale;
        float m_realSecondsPerDay;

        Season m_currentSeason;
        int m_seasonDay;
        int m_days;
        int m_totalTicks;

        int m_ticks;
        int m_hours;
        int m_minutes;

        float m_tickAccumulator;
        int m_ticksPerSecond;

        static constexpr int MINUTES_PER_HOUR = 60;
        static constexpr int HOURS_PER_DAY = 24;
        static constexpr int MINUTES_PER_DAY = MINUTES_PER_HOUR * HOURS_PER_DAY;
        static constexpr int TICKS_PER_MINUTE = 4;
        static constexpr int TICKS_PER_DAY = MINUTES_PER_DAY * TICKS_PER_MINUTE;
        static constexpr int DAYS_PER_SEASON = 30;
    };
}
