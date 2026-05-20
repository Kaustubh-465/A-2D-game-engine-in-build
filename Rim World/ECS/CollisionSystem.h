#pragma once

#include "WorldManager.h"
#include "Components.h"

#include <entt/entt.hpp>

namespace ECS
{
    class CollisionSystem
    {
    public:
        static void Update(WorldManager& world, float deltaTime);
    };
}