#include "SaveSystem.h"
#include "Logger.h"

#include <nlohmann/json.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace Core
{
    SaveSystem& SaveSystem::Get()
    {
        static SaveSystem instance;
        return instance;
    }

    std::string SaveSystem::GetSavesDirectory() const
    {
        return "saves";
    }

    std::string SaveSystem::GetSavePath(std::string_view filename) const
    {
        std::string name(filename);
        if (name.size() < 5 || name.substr(name.size() - 5) != ".json")
        {
            name += ".json";
        }
        return GetSavesDirectory() + "/" + name;
    }

    bool SaveSystem::Save(const SaveData& data, std::string_view filename)
    {
        std::string path = GetSavePath(filename);

        std::filesystem::create_directories(GetSavesDirectory());

        nlohmann::json j;
        j["version"] = data.version;

        j["camera"]["x"] = data.camera.x;
        j["camera"]["y"] = data.camera.y;
        j["camera"]["zoom"] = data.camera.zoom;

        j["time"]["days"] = data.time.days;
        j["time"]["hours"] = data.time.hours;
        j["time"]["ticks"] = data.time.ticks;

        j["tilemap"]["width"] = data.tilemap.width;
        j["tilemap"]["height"] = data.tilemap.height;
        j["tilemap"]["tiles"] = data.tilemap.tiles;

        j["objects"] = nlohmann::json::array();
        for (const auto& obj : data.objects)
        {
            nlohmann::json oj;
            oj["x"] = obj.x;
            oj["y"] = obj.y;
            oj["width"] = obj.width;
            oj["height"] = obj.height;
            j["objects"].push_back(oj);
        }

        std::ofstream file(path);
        if (!file.is_open())
        {
            Logger::Get().Error(std::string("Failed to open save file: ") + path);
            return false;
        }

        file << j.dump(2);
        file.close();

        Logger::Get().Info(std::string("Game saved: ") + path);
        return true;
    }

    bool SaveSystem::Load(std::string_view filename, SaveData& outData)
    {
        std::string path = GetSavePath(filename);

        if (!std::filesystem::exists(path))
        {
            Logger::Get().Error(std::string("Save file not found: ") + path);
            return false;
        }

        std::ifstream file(path);
        if (!file.is_open())
        {
            Logger::Get().Error(std::string("Failed to open save file: ") + path);
            return false;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();

        try
        {
            nlohmann::json j = nlohmann::json::parse(buffer.str());

            outData.version = j.value("version", 1);

            if (j.contains("camera"))
            {
                outData.camera.x = j["camera"].value("x", 0.0f);
                outData.camera.y = j["camera"].value("y", 0.0f);
                outData.camera.zoom = j["camera"].value("zoom", 1.0f);
            }

            if (j.contains("time"))
            {
                outData.time.days = j["time"].value("days", 1);
                outData.time.hours = j["time"].value("hours", 6);
                outData.time.ticks = j["time"].value("ticks", 0);
            }

            if (j.contains("tilemap"))
            {
                outData.tilemap.width = j["tilemap"].value("width", 50);
                outData.tilemap.height = j["tilemap"].value("height", 50);
                if (j["tilemap"].contains("tiles"))
                {
                    outData.tilemap.tiles = j["tilemap"]["tiles"].get<std::vector<int>>();
                }
            }

            if (j.contains("objects"))
            {
                outData.objects.clear();
                for (const auto& oj : j["objects"])
                {
                    SaveData::ObjectState obj;
                    obj.x = oj.value("x", 0.0f);
                    obj.y = oj.value("y", 0.0f);
                    obj.width = oj.value("width", 64.0f);
                    obj.height = oj.value("height", 64.0f);
                    outData.objects.push_back(obj);
                }
            }

            Logger::Get().Info(std::string("Game loaded: ") + path);
            return true;
        }
        catch (const std::exception& e)
        {
            Logger::Get().Error(std::string("Failed to parse save file: ") + e.what());
            return false;
        }
    }

    std::vector<std::string> SaveSystem::ListSaves() const
    {
        std::vector<std::string> saves;
        std::string dir = GetSavesDirectory();

        if (!std::filesystem::exists(dir))
        {
            return saves;
        }

        for (const auto& entry : std::filesystem::directory_iterator(dir))
        {
            if (entry.is_regular_file() && entry.path().extension() == ".json")
            {
                saves.push_back(entry.path().stem().string());
            }
        }

        std::sort(saves.begin(), saves.end());
        return saves;
    }

    bool SaveSystem::SaveExists(std::string_view filename) const
    {
        return std::filesystem::exists(GetSavePath(filename));
    }
}
