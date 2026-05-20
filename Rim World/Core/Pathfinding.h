#pragma once

#include <SDL3/SDL_rect.h>
#include <vector>

namespace Core
{
    class TileMap;

    class Pathfinding
    {
    public:
        static std::vector<SDL_Point> FindPath(const TileMap& tileMap,
                                               int startX, int startY,
                                               int targetX, int targetY);

    private:
        static int Heuristic(int ax, int ay, int bx, int by);
    };
}
