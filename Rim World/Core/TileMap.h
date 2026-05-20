#pragma once

#include "Camera2D.h"
#include "AssetManager.h"

#include <SDL3/SDL.h>
#include <vector>

namespace Core
{
    class TileMap
    {
    public:
        TileMap();

        void Generate();
        void Render(SDL_Renderer* renderer, const Camera2D& camera, AssetManager& assetManager,
                    float screenWidth, float screenHeight) const;

        int GetWidth() const;
        int GetHeight() const;
        int GetTile(int x, int y) const;
        bool IsWalkable(int x, int y) const;

        void SetTile(int x, int y, int tileType);

        static constexpr int TILE_SIZE = 64;

        static constexpr int TILE_GRASS = 0;
        static constexpr int TILE_DIRT = 1;
        static constexpr int TILE_STONE = 2;
        static constexpr int TILE_WALL = 3;
        static constexpr int TILE_WATER = 4;

    private:
        void UpdateWalkability(int x, int y);

        int m_width;
        int m_height;
        std::vector<int> m_tiles;
        std::vector<bool> m_walkable;

        std::string GetTextureIdForTile(int tileId) const;
    };
}
