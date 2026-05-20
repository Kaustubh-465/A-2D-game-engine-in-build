#pragma once

#include "Components.h"

#include <entt/entt.hpp>

namespace ECS
{
    class AnimationSystem
    {
    public:
        static AnimationSystem& Get();

        void Update(entt::registry& registry, float deltaTime);

    private:
        AnimationSystem() = default;
    };
}
