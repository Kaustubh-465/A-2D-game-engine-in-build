#pragma once

#include <SDL3/SDL.h>
#include <array>

namespace Core
{
    enum class Season;

    struct ColorKeyframe
    {
        float timeFraction;
        SDL_Color color;
    };

    struct LightingProfile
    {
        std::array<ColorKeyframe, 6> keyframes;
    };

    class DayNightSystem
    {
    public:
        static DayNightSystem& Get();

        SDL_Color GetOverlayColor(float timeOfDayFraction, Season season) const;

    private:
        DayNightSystem();

        static SDL_Color LerpColor(const SDL_Color& a, const SDL_Color& b, float t);

        LightingProfile m_summerProfile;
        LightingProfile m_monsoonProfile;
        LightingProfile m_winterProfile;
    };
}
