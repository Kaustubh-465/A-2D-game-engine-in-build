#include "AssetManager.h"
#include "Logger.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <filesystem>

namespace Core
{
    AssetManager& AssetManager::Get()
    {
        static AssetManager instance;
        return instance;
    }

    AssetManager::~AssetManager()
    {
        Clear();
    }

    bool AssetManager::LoadTexture(const std::string& id, const std::string& filepath, SDL_Renderer* renderer,
                                   Uint8 r, Uint8 g, Uint8 b)
    {
        if (m_textures.contains(id))
        {
            return true;
        }

        SDL_Texture* texture = nullptr;

        if (!filepath.empty() && std::filesystem::exists(filepath))
        {
            texture = IMG_LoadTexture(renderer, filepath.c_str());
            if (!texture)
            {
                Logger::Get().Warn(std::string("IMG_LoadTexture failed, using placeholder: ") + filepath);
            }
        }

        if (!texture)
        {
            texture = CreatePlaceholderTexture(renderer, r, g, b);
        }

        if (texture)
        {
            m_textures[id] = texture;
            Logger::Get().Info(std::string("Texture loaded: ") + id);
            return true;
        }

        Logger::Get().Error(std::string("Failed to create texture: ") + id);
        return false;
    }

    SDL_Texture* AssetManager::GetTexture(const std::string& id) const
    {
        auto it = m_textures.find(id);
        if (it != m_textures.end())
        {
            return it->second;
        }
        return nullptr;
    }

    void AssetManager::Clear()
    {
        for (auto& [id, texture] : m_textures)
        {
            SDL_DestroyTexture(texture);
        }
        m_textures.clear();
        Logger::Get().Info("AssetManager cleared");
    }

    static float Hash2D(int x, int y)
    {
        int n = x * 374761393 + y * 668265263;
        n = (n ^ (n >> 13)) * 1274126177;
        return static_cast<float>((n ^ (n >> 16)) & 0x7FFFFFFF) / static_cast<float>(0x7FFFFFFF);
    }

    static float SmoothNoise(int x, int y)
    {
        float corners = (Hash2D(x - 1, y - 1) + Hash2D(x + 1, y - 1) +
                         Hash2D(x - 1, y + 1) + Hash2D(x + 1, y + 1)) * 0.0625f;
        float sides = (Hash2D(x - 1, y) + Hash2D(x + 1, y) +
                       Hash2D(x, y - 1) + Hash2D(x, y + 1)) * 0.125f;
        float center = Hash2D(x, y) * 0.25f;
        return corners + sides + center;
    }

    static float InterpolatedNoise(float x, float y)
    {
        int ix = static_cast<int>(x);
        int iy = static_cast<int>(y);
        float fx = x - static_cast<float>(ix);
        float fy = y - static_cast<float>(iy);

        fx = fx * fx * (3.0f - 2.0f * fx);
        fy = fy * fy * (3.0f - 2.0f * fy);

        float v1 = SmoothNoise(ix, iy);
        float v2 = SmoothNoise(ix + 1, iy);
        float v3 = SmoothNoise(ix, iy + 1);
        float v4 = SmoothNoise(ix + 1, iy + 1);

        float i1 = v1 * (1.0f - fx) + v2 * fx;
        float i2 = v3 * (1.0f - fx) + v4 * fx;

        return i1 * (1.0f - fy) + i2 * fy;
    }

    static float FractalNoise(float x, float y, int octaves)
    {
        float total = 0.0f;
        float frequency = 1.0f;
        float amplitude = 1.0f;
        float maxValue = 0.0f;

        for (int i = 0; i < octaves; i++)
        {
            total += InterpolatedNoise(x * frequency, y * frequency) * amplitude;
            maxValue += amplitude;
            amplitude *= 0.5f;
            frequency *= 2.0f;
        }

        return total / maxValue;
    }

    SDL_Texture* AssetManager::CreatePlaceholderTexture(SDL_Renderer* renderer, Uint8 r, Uint8 g, Uint8 b) const
    {
        SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, 64, 64);
        if (!texture)
        {
            return nullptr;
        }

        const int w = 64;
        const int h = 64;
        const int pixelCount = w * h;
        Uint32* pixels = new Uint32[pixelCount];

        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                float nx = static_cast<float>(x) / 16.0f;
                float ny = static_cast<float>(y) / 16.0f;

                float n1 = FractalNoise(nx, ny, 4) * 0.6f;
                float n2 = FractalNoise(nx * 2.0f + 100.0f, ny * 2.0f + 100.0f, 3) * 0.3f;
                float n3 = Hash2D(x, y) * 0.1f;

                float noise = n1 + n2 + n3;
                noise = (noise < 0.0f) ? 0.0f : (noise > 1.0f) ? 1.0f : noise;

                float variation = 0.85f + noise * 0.3f;

                int pr = static_cast<int>(r * variation);
                int pg = static_cast<int>(g * variation);
                int pb = static_cast<int>(b * variation);

                pr = (pr < 0) ? 0 : (pr > 255) ? 255 : pr;
                pg = (pg < 0) ? 0 : (pg > 255) ? 255 : pg;
                pb = (pb < 0) ? 0 : (pb > 255) ? 255 : pb;

                pixels[y * w + x] = (0xFFu << 24) | (static_cast<Uint32>(pr) << 16) |
                                    (static_cast<Uint32>(pg) << 8) | static_cast<Uint32>(pb);
            }
        }

        SDL_UpdateTexture(texture, nullptr, pixels, w * sizeof(Uint32));
        delete[] pixels;

        return texture;
    }
}
