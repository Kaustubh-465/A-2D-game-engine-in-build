#include "TileMap.h"
#include "Logger.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>

namespace Core
{
    TileMap::TileMap()
        : m_width(50)
        , m_height(50)
    {
    }

    void TileMap::Generate()
    {
        m_tiles.resize(m_width * m_height);
        m_walkable.resize(m_width * m_height);

        for (int y = 0; y < m_height; y++)
        {
            for (int x = 0; x < m_width; x++)
            {
                int idx = y * m_width + x;

                float noise = std::sin(x * 0.15f) * std::cos(y * 0.15f)
                            + std::sin(x * 0.08f + y * 0.12f) * 0.5f;

                if (noise > 0.6f)
                {
                    m_tiles[idx] = TILE_STONE;
                }
                else if (noise > 0.1f)
                {
                    m_tiles[idx] = TILE_DIRT;
                }
                else
                {
                    m_tiles[idx] = TILE_GRASS;
                }

                UpdateWalkability(x, y);
            }
        }

        Logger::Get().Info("TileMap generated: " + std::to_string(m_width) + "x" + std::to_string(m_height));
    }

    void TileMap::SetTile(int x, int y, int tileType)
    {
        if (x < 0 || x >= m_width || y < 0 || y >= m_height)
            return;

        int idx = y * m_width + x;
        m_tiles[idx] = tileType;
        UpdateWalkability(x, y);
    }

    void TileMap::UpdateWalkability(int x, int y)
    {
        if (x < 0 || x >= m_width || y < 0 || y >= m_height)
            return;

        int idx = y * m_width + x;
        int tile = m_tiles[idx];

        m_walkable[idx] = (tile == TILE_GRASS || tile == TILE_DIRT || tile == TILE_STONE);
    }

    void TileMap::Render(SDL_Renderer* renderer, const Camera2D& camera, AssetManager& assetManager,
                         float screenWidth, float screenHeight) const
    {
        float camMinX, camMinY, camMaxX, camMaxY;
        camera.GetVisibleBounds(camMinX, camMinY, camMaxX, camMaxY, screenWidth, screenHeight);

        int startTileX = static_cast<int>(std::floor(camMinX / TILE_SIZE));
        int startTileY = static_cast<int>(std::floor(camMinY / TILE_SIZE));
        int endTileX = static_cast<int>(std::ceil(camMaxX / TILE_SIZE));
        int endTileY = static_cast<int>(std::ceil(camMaxY / TILE_SIZE));

        startTileX = std::clamp(startTileX, 0, m_width - 1);
        startTileY = std::clamp(startTileY, 0, m_height - 1);
        endTileX = std::clamp(endTileX, 0, m_width);
        endTileY = std::clamp(endTileY, 0, m_height);

        SDL_FRect destRect;
        destRect.w = static_cast<float>(TILE_SIZE);
        destRect.h = static_cast<float>(TILE_SIZE);

        for (int y = startTileY; y < endTileY; y++)
        {
            for (int x = startTileX; x < endTileX; x++)
            {
                int tileId = m_tiles[y * m_width + x];
                std::string textureId = GetTextureIdForTile(tileId);

                SDL_Texture* texture = assetManager.GetTexture(textureId);
                if (!texture)
                {
                    continue;
                }

                destRect.x = static_cast<float>(x * TILE_SIZE);
                destRect.y = static_cast<float>(y * TILE_SIZE);

                SDL_FRect screenRect = camera.WorldToScreen(destRect, screenWidth, screenHeight);

                SDL_RenderTexture(renderer, texture, nullptr, &screenRect);
            }
        }
    }

    int TileMap::GetWidth() const
    {
        return m_width;
    }

    int TileMap::GetHeight() const
    {
        return m_height;
    }

    int TileMap::GetTile(int x, int y) const
    {
        if (x < 0 || x >= m_width || y < 0 || y >= m_height)
        {
            return -1;
        }
        return m_tiles[y * m_width + x];
    }

    bool TileMap::IsWalkable(int x, int y) const
    {
        if (x < 0 || x >= m_width || y < 0 || y >= m_height)
        {
            return false;
        }
        return m_walkable[y * m_width + x];
    }

    std::string TileMap::GetTextureIdForTile(int tileId) const
    {
        switch (tileId)
        {
        case TILE_GRASS: return "tile_grass";
        case TILE_DIRT:  return "tile_dirt";
        case TILE_STONE: return "tile_stone";
        case TILE_WALL:  return "tile_wall";
        case TILE_WATER: return "tile_water";
        default:         return "tile_grass";
        }
    }
}
