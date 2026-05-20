#include "DayNightSystem.h"
#include "TimeSystem.h"
#include <algorithm>

namespace Core
{
    DayNightSystem& DayNightSystem::Get()
    {
        static DayNightSystem instance;
        return instance;
    }

    DayNightSystem::DayNightSystem()
        : m_summerProfile{ std::array<ColorKeyframe, 6>{
            ColorKeyframe{ 0.00f, { 15,  15,  60,  200 }},
            ColorKeyframe{ 0.167f,{ 15,  15,  60,  200 }},
            ColorKeyframe{ 0.22f, { 240, 160, 60,  70  }},
            ColorKeyframe{ 0.50f, { 255, 255, 230, 0   }},
            ColorKeyframe{ 0.80f, { 230, 80,  30,  90  }},
            ColorKeyframe{ 1.00f, { 15,  15,  60,  200 }}
        }},
        m_monsoonProfile{ std::array<ColorKeyframe, 6>{
            ColorKeyframe{ 0.00f, { 30,  30,  70,  220 }},
            ColorKeyframe{ 0.167f,{ 30,  30,  70,  220 }},
            ColorKeyframe{ 0.25f, { 180, 140, 160, 110 }},
            ColorKeyframe{ 0.50f, { 160, 170, 200, 60  }},
            ColorKeyframe{ 0.77f, { 100, 80,  120, 140 }},
            ColorKeyframe{ 1.00f, { 30,  30,  70,  220 }}
        }},
        m_winterProfile{ std::array<ColorKeyframe, 6>{
            ColorKeyframe{ 0.00f, { 10,  10,  50,  210 }},
            ColorKeyframe{ 0.167f,{ 10,  10,  50,  210 }},
            ColorKeyframe{ 0.28f, { 220, 210, 170, 90  }},
            ColorKeyframe{ 0.50f, { 255, 255, 255, 0   }},
            ColorKeyframe{ 0.73f, { 40,  60,  140, 130 }},
            ColorKeyframe{ 1.00f, { 10,  10,  50,  210 }}
        }}
    {
    }

    SDL_Color DayNightSystem::LerpColor(const SDL_Color& a, const SDL_Color& b, float t)
    {
        t = (t < 0.0f) ? 0.0f : (t > 1.0f) ? 1.0f : t;

        SDL_Color result;
        result.r = static_cast<Uint8>(a.r + (b.r - a.r) * t);
        result.g = static_cast<Uint8>(a.g + (b.g - a.g) * t);
        result.b = static_cast<Uint8>(a.b + (b.b - a.b) * t);
        result.a = static_cast<Uint8>(a.a + (b.a - a.a) * t);
        return result;
    }

    SDL_Color DayNightSystem::GetOverlayColor(float timeOfDayFraction, Season season) const
    {
        timeOfDayFraction = (timeOfDayFraction < 0.0f) ? 0.0f :
                            (timeOfDayFraction > 1.0f) ? 1.0f : timeOfDayFraction;

        const LightingProfile* profile = &m_summerProfile;
        switch (season)
        {
        case Season::Summer:  profile = &m_summerProfile;  break;
        case Season::Monsoon: profile = &m_monsoonProfile; break;
        case Season::Winter:  profile = &m_winterProfile;  break;
        }

        const auto& kf = profile->keyframes;

        size_t nextIdx = 0;
        for (size_t i = 0; i < kf.size(); i++)
        {
            if (kf[i].timeFraction >= timeOfDayFraction)
            {
                nextIdx = i;
                break;
            }
        }

        if (nextIdx == 0 && timeOfDayFraction > kf.back().timeFraction)
        {
            nextIdx = kf.size() - 1;
        }

        size_t prevIdx = (nextIdx == 0) ? kf.size() - 1 : nextIdx - 1;

        const auto& prev = kf[prevIdx];
        const auto& next = kf[nextIdx];

        float t;
        if (prevIdx < nextIdx)
        {
            float range = next.timeFraction - prev.timeFraction;
            t = (range > 0.0001f) ? (timeOfDayFraction - prev.timeFraction) / range : 0.0f;
        }
        else
        {
            float range = 1.0f - prev.timeFraction + next.timeFraction;
            t = (range > 0.0001f) ? (timeOfDayFraction - prev.timeFraction + 1.0f) / range : 0.0f;
        }

        return LerpColor(prev.color, next.color, t);
    }
}
