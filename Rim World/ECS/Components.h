#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <vector>

namespace ECS
{
    struct Transform
    {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Sprite
    {
        std::string textureId;
        SDL_FRect srcRect{ 0.0f, 0.0f, 1.0f, 1.0f };
        float width = 64.0f;
        float height = 64.0f;
    };

    struct Tile
    {
        int tileId = 0;
    };

    struct MovableObject
    {
        float x = 0.0f;
        float y = 0.0f;
        float width = 64.0f;
        float height = 64.0f;
        bool isSelected = false;
    };

    struct Pawn
    {
        int pawnId = 0;
    };

    struct Speed
    {
        float value = 200.0f;
    };

    struct PathComponent
    {
        std::vector<SDL_Point> waypoints;
        int currentWaypointIndex = 0;
        bool isValid() const { return !waypoints.empty() && currentWaypointIndex < static_cast<int>(waypoints.size()); }
    };

    struct Animator
    {
        int currentFrame = 0;
        int numFrames = 1;
        float frameTime = 0.15f;
        float timeAccumulator = 0.0f;
        int frameWidth = 64;
        int frameHeight = 64;
        int currentRow = 0;
    };

    struct BoxCollider
    {
        float width = 1.0f;
        float height = 1.0f;
        bool isStatic = false;
    };
}
