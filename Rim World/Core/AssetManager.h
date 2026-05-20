#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <string_view>
#include <unordered_map>

namespace Core
{
    class AssetManager
    {
    public:
        static AssetManager& Get();

        bool LoadTexture(const std::string& id, const std::string& filepath, SDL_Renderer* renderer,
                         Uint8 r = 128, Uint8 g = 128, Uint8 b = 128);
        SDL_Texture* GetTexture(const std::string& id) const;

        void Clear();

    private:
        AssetManager() = default;
        ~AssetManager();

        SDL_Texture* CreatePlaceholderTexture(SDL_Renderer* renderer, Uint8 r, Uint8 g, Uint8 b) const;

        std::unordered_map<std::string, SDL_Texture*> m_textures;
    };
}
