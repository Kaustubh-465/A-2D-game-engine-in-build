#include "Pathfinding.h"
#include "TileMap.h"
#include "Logger.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Core
{
    int Pathfinding::Heuristic(int ax, int ay, int bx, int by)
    {
        int dx = std::abs(ax - bx);
        int dy = std::abs(ay - by);
        return (dx + dy) * 10 + std::min(dx, dy) * 4;
    }

    std::vector<SDL_Point> Pathfinding::FindPath(const TileMap& tileMap,
                                                  int startX, int startY,
                                                  int targetX, int targetY)
    {
        int w = tileMap.GetWidth();
        int h = tileMap.GetHeight();

        if (w <= 0 || h <= 0)
            return {};

        startX = std::clamp(startX, 0, w - 1);
        startY = std::clamp(startY, 0, h - 1);
        targetX = std::clamp(targetX, 0, w - 1);
        targetY = std::clamp(targetY, 0, h - 1);

        if (!tileMap.IsWalkable(startX, startY) || !tileMap.IsWalkable(targetX, targetY))
            return {};

        if (startX == targetX && startY == targetY)
            return { SDL_Point{ startX, startY } };

        static const int dx[8] = { 0, 1, 0, -1, -1, 1, 1, -1 };
        static const int dy[8] = { -1, 0, 1, 0, -1, -1, 1, 1 };
        static const int moveCost[8] = { 10, 10, 10, 10, 14, 14, 14, 14 };

        const int totalCells = w * h;
        std::vector<int> gCosts(totalCells, INT32_MAX);
        std::vector<int> parents(totalCells, -1);
        std::vector<bool> closed(totalCells, false);

        struct OpenEntry { int x, y, f; };
        std::vector<OpenEntry> openList;
        openList.reserve(totalCells / 2);

        int startIdx = startY * w + startX;
        gCosts[startIdx] = 0;
        openList.push_back({ startX, startY, Heuristic(startX, startY, targetX, targetY) });

        std::vector<SDL_Point> result;

        while (!openList.empty())
        {
            int bestIdx = 0;
            for (int i = 1; i < static_cast<int>(openList.size()); i++)
            {
                if (openList[i].f < openList[bestIdx].f)
                    bestIdx = i;
            }

            int cx = openList[bestIdx].x;
            int cy = openList[bestIdx].y;
            int cIdx = cy * w + cx;

            openList[bestIdx] = openList.back();
            openList.pop_back();

            if (closed[cIdx])
                continue;
            closed[cIdx] = true;

            if (cx == targetX && cy == targetY)
            {
                std::vector<SDL_Point> path;
                int cur = cIdx;
                while (cur != -1)
                {
                    path.push_back({ cur % w, cur / w });
                    cur = parents[cur];
                }
                std::reverse(path.begin(), path.end());
                return path;
            }

            for (int dir = 0; dir < 8; dir++)
            {
                int nx = cx + dx[dir];
                int ny = cy + dy[dir];

                if (nx < 0 || nx >= w || ny < 0 || ny >= h)
                    continue;

                if (!tileMap.IsWalkable(nx, ny))
                    continue;

                int nIdx = ny * w + nx;
                if (closed[nIdx])
                    continue;

                if (dir >= 4)
                {
                    int ax1 = cx + dx[dir], ay1 = cy;
                    int ax2 = cx, ay2 = cy + dy[dir];
                    if (ax1 < 0 || ax1 >= w || ay1 < 0 || ay1 >= h) continue;
                    if (ax2 < 0 || ax2 >= w || ay2 < 0 || ay2 >= h) continue;
                    if (!tileMap.IsWalkable(ax1, ay1) || !tileMap.IsWalkable(ax2, ay2))
                        continue;
                }

                int tentativeG = gCosts[cIdx] + moveCost[dir];
                if (tentativeG < gCosts[nIdx])
                {
                    gCosts[nIdx] = tentativeG;
                    parents[nIdx] = cIdx;
                    openList.push_back({ nx, ny, tentativeG + Heuristic(nx, ny, targetX, targetY) });
                }
            }
        }

        return {};
    }
}
