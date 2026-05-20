#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace Core
{
    struct SaveData
    {
        int version = 1;

        struct CameraState
        {
            float x = 0.0f;
            float y = 0.0f;
            float zoom = 1.0f;
        };

        struct ObjectState
        {
            float x = 0.0f;
            float y = 0.0f;
            float width = 64.0f;
            float height = 64.0f;
        };

        struct TimeState
        {
            int days = 1;
            int hours = 6;
            int ticks = 0;
        };

        struct TileMapState
        {
            int width = 50;
            int height = 50;
            std::vector<int> tiles;
        };

        CameraState camera;
        TimeState time;
        TileMapState tilemap;
        std::vector<ObjectState> objects;
    };

    class SaveSystem
    {
    public:
        static SaveSystem& Get();

        bool Save(const SaveData& data, std::string_view filename);
        bool Load(std::string_view filename, SaveData& outData);
        std::vector<std::string> ListSaves() const;
        bool SaveExists(std::string_view filename) const;

    private:
        SaveSystem() = default;

        std::string GetSavePath(std::string_view filename) const;
        std::string GetSavesDirectory() const;
    };
}
