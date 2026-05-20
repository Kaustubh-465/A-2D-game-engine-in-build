#include "TimeSystem.h"
#include <cstdio>

namespace Core
{
    TimeSystem& TimeSystem::Get()
    {
        static TimeSystem instance;
        return instance;
    }

    TimeSystem::TimeSystem()
        : m_lastFrame(std::chrono::steady_clock::now())
        , m_deltaTime(0.0f)
        , m_timeScale(1.0f)
        , m_realSecondsPerDay(600.0f)
        , m_currentSeason(Season::Summer)
        , m_seasonDay(1)
        , m_days(1)
        , m_totalTicks(0)
        , m_ticks(0)
        , m_hours(6)
        , m_minutes(0)
        , m_tickAccumulator(0.0f)
        , m_ticksPerSecond(static_cast<int>(TICKS_PER_DAY / 600.0f))
    {
    }

    void TimeSystem::Update()
    {
        auto now = std::chrono::steady_clock::now();
        m_deltaTime = std::chrono::duration<float>(now - m_lastFrame).count();
        m_lastFrame = now;

        AdvanceWorldClock();
    }

    float TimeSystem::GetDeltaTime() const
    {
        return m_deltaTime;
    }

    void TimeSystem::SetTimeScale(float scale)
    {
        m_timeScale = (scale < 0.0f) ? 0.0f : scale;
    }

    float TimeSystem::GetTimeScale() const
    {
        return m_timeScale;
    }

    void TimeSystem::SetRealSecondsPerDay(float seconds)
    {
        if (seconds < 10.0f) seconds = 10.0f;
        if (seconds > 1200.0f) seconds = 1200.0f;
        m_realSecondsPerDay = seconds;
        m_ticksPerSecond = static_cast<int>(TICKS_PER_DAY / m_realSecondsPerDay);
    }

    float TimeSystem::GetRealSecondsPerDay() const
    {
        return m_realSecondsPerDay;
    }

    Season TimeSystem::GetCurrentSeason() const
    {
        return m_currentSeason;
    }

    void TimeSystem::SetSeason(Season season)
    {
        m_currentSeason = season;
        m_seasonDay = 1;
        m_days = static_cast<int>(season) * DAYS_PER_SEASON + 1;
    }

    int TimeSystem::GetSeasonDay() const
    {
        return m_seasonDay;
    }

    int TimeSystem::GetDaysPerSeason() const
    {
        return DAYS_PER_SEASON;
    }

    int TimeSystem::GetTicks() const
    {
        return m_ticks;
    }

    int TimeSystem::GetHours() const
    {
        return m_hours;
    }

    int TimeSystem::GetMinutes() const
    {
        return m_minutes;
    }

    int TimeSystem::GetDays() const
    {
        return m_days;
    }

    int TimeSystem::GetTotalTicks() const
    {
        return m_totalTicks;
    }

    float TimeSystem::GetTimeOfDayFraction() const
    {
        float totalMinutes = static_cast<float>(m_hours) * MINUTES_PER_HOUR + static_cast<float>(m_minutes);
        return totalMinutes / static_cast<float>(MINUTES_PER_DAY);
    }

    void TimeSystem::SetTickRate(int ticksPerSecond)
    {
        if (ticksPerSecond > 0)
        {
            m_ticksPerSecond = ticksPerSecond;
            m_realSecondsPerDay = static_cast<float>(TICKS_PER_DAY) / static_cast<float>(ticksPerSecond);
        }
    }

    int TimeSystem::GetTickRate() const
    {
        return m_ticksPerSecond;
    }

    void TimeSystem::AdvanceWorldClock()
    {
        if (m_timeScale <= 0.0f)
            return;

        float scaledDelta = m_deltaTime * m_timeScale;
        m_tickAccumulator += scaledDelta * static_cast<float>(m_ticksPerSecond);

        int wholeTicks = static_cast<int>(m_tickAccumulator);
        if (wholeTicks <= 0)
            return;

        m_tickAccumulator -= static_cast<float>(wholeTicks);
        m_totalTicks += wholeTicks;

        m_ticks += wholeTicks;

        while (m_ticks >= TICKS_PER_MINUTE)
        {
            m_ticks -= TICKS_PER_MINUTE;
            m_minutes++;

            if (m_minutes >= MINUTES_PER_HOUR)
            {
                m_minutes = 0;
                m_hours++;

                if (m_hours >= HOURS_PER_DAY)
                {
                    m_hours = 0;
                    m_days++;
                    m_seasonDay++;

                    if (m_seasonDay > DAYS_PER_SEASON)
                    {
                        m_seasonDay = 1;
                        int seasonIdx = static_cast<int>(m_currentSeason);
                        seasonIdx = (seasonIdx + 1) % 3;
                        m_currentSeason = static_cast<Season>(seasonIdx);
                    }
                }
            }
        }
    }

    std::string TimeSystem::GetFormattedTime() const
    {
        const char* seasonNames[] = { "Summer", "Monsoon", "Winter" };
        char buffer[96];
        std::snprintf(buffer, sizeof(buffer), "Day %d - %02d:%02d (%s, Day %d/%d)",
            m_days, m_hours, m_minutes,
            seasonNames[static_cast<int>(m_currentSeason)],
            m_seasonDay, DAYS_PER_SEASON);
        return std::string(buffer);
    }
}
