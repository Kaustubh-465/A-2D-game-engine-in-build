#include "DevConsole.h"
#include "Logger.h"
#include "GameState.h"
#include "TimeSystem.h"
#include "SaveSystem.h"
#include "ECS/WorldManager.h"
#include "ECS/EntityFactory.h"

#include <imgui.h>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace Core
{
    DevConsole::DevConsole()
        : m_isOpen(false)
        , m_autoScroll(true)
        , m_fps(0)
        , m_fpsAccumulator(0.0f)
        , m_frameCount(0)
    {
        std::memset(m_inputBuffer, 0, sizeof(m_inputBuffer));
    }

    void DevConsole::Initialize()
    {
        ImGui::StyleColorsDark();
        Log("DevConsole initialized");
    }

    void DevConsole::Shutdown()
    {
        Log("DevConsole shutdown");
    }

    bool DevConsole::Update()
    {
        if (!m_isOpen)
            return false;

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImGui::GetMainViewport()->Size);

        ImGui::Begin("DevConsole Overlay", &m_isOpen,
            ImGuiWindowFlags_NoTitleBar
            | ImGuiWindowFlags_NoResize
            | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoCollapse
            | ImGuiWindowFlags_MenuBar);

        RenderDockSpace();

        ImGui::End();

        return true;
    }

    void DevConsole::Log(std::string_view message)
    {
        m_logEntries.push_back({ std::string(message) });
    }

    bool DevConsole::IsOpen() const
    {
        return m_isOpen;
    }

    void DevConsole::Toggle()
    {
        m_isOpen = !m_isOpen;
        if (m_isOpen)
        {
            Log("Console opened");
        }
    }

    void DevConsole::RenderDockSpace()
    {
        ImVec2 viewportSize = ImGui::GetMainViewport()->Size;
        float panelHeight = viewportSize.y * 0.35f;
        float panelWidth = viewportSize.x * 0.3f;

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(viewportSize.x, panelHeight));
        ImGui::SetNextWindowBgAlpha(0.9f);
        RenderCommandInput();

        ImGui::SetNextWindowPos(ImVec2(0, panelHeight));
        ImGui::SetNextWindowSize(ImVec2(viewportSize.x - panelWidth, viewportSize.y - panelHeight));
        ImGui::SetNextWindowBgAlpha(0.9f);
        RenderLogWindow();

        ImGui::SetNextWindowPos(ImVec2(viewportSize.x - panelWidth, panelHeight));
        ImGui::SetNextWindowSize(ImVec2(panelWidth, viewportSize.y - panelHeight));
        ImGui::SetNextWindowBgAlpha(0.9f);
        RenderStatsWindow();
    }

    void DevConsole::RenderCommandInput()
    {
        ImGui::Begin("Command Input");

        if (ImGui::InputText("##Command", m_inputBuffer, sizeof(m_inputBuffer),
            ImGuiInputTextFlags_EnterReturnsTrue))
        {
            std::string cmd(m_inputBuffer);
            if (!cmd.empty())
            {
                ProcessCommand(cmd);
                std::memset(m_inputBuffer, 0, sizeof(m_inputBuffer));
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Send"))
        {
            std::string cmd(m_inputBuffer);
            if (!cmd.empty())
            {
                ProcessCommand(cmd);
                std::memset(m_inputBuffer, 0, sizeof(m_inputBuffer));
            }
        }

        ImGui::TextDisabled("Type a command and press Enter");

        ImGui::End();
    }

    void DevConsole::RenderLogWindow()
    {
        ImGui::Begin("Engine Log");

        if (ImGui::Button("Clear"))
        {
            m_logEntries.clear();
        }

        ImGui::SameLine();

        if (ImGui::Checkbox("Auto-scroll", &m_autoScroll))
        {
        }

        ImGui::Separator();

        ImGui::BeginChild("LogScroll", ImVec2(0, 0), ImGuiChildFlags_Border);

        for (const auto& entry : m_logEntries)
        {
            ImGui::TextUnformatted(entry.Message.c_str());
        }

        if (m_autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        {
            ImGui::SetScrollHereY(1.0f);
        }

        ImGui::EndChild();
        ImGui::End();
    }

    void DevConsole::RenderStatsWindow()
    {
        ImGui::Begin("Debug Stats");

        m_frameCount++;
        m_fpsAccumulator += ImGui::GetIO().DeltaTime;
        if (m_fpsAccumulator >= 1.0f)
        {
            m_fps = static_cast<int>(static_cast<float>(m_frameCount) / m_fpsAccumulator);
            m_frameCount = 0;
            m_fpsAccumulator = 0.0f;
        }

        ImGui::Text("FPS: %d", m_fps);
        ImGui::Separator();

        auto& worldManager = ECS::WorldManager::Get();
        ImGui::Text("Active Entities: %zu", worldManager.GetActiveEntityCount());
        ImGui::Separator();

        auto& timeSystem = Core::TimeSystem::Get();
        ImGui::Text("World Time: %s", timeSystem.GetFormattedTime().c_str());
        ImGui::Text("Time Scale: %.1fx", timeSystem.GetTimeScale());
        ImGui::Text("Total Ticks: %d", timeSystem.GetTotalTicks());
        ImGui::Separator();

        float secondsPerDay = timeSystem.GetRealSecondsPerDay();
        ImGui::Text("Seconds Per Game Day: %.0f", secondsPerDay);
        if (ImGui::SliderFloat("##DayLength", &secondsPerDay, 10.0f, 1200.0f, "%.0f sec"))
        {
            timeSystem.SetRealSecondsPerDay(secondsPerDay);
        }
        ImGui::TextDisabled("Drag slider: 10s (fast) to 1200s (20 min)");
        ImGui::Separator();

        const char* seasonNames[] = { "Summer", "Monsoon", "Winter" };
        ImGui::Text("Current Season: %s (Day %d/%d)",
            seasonNames[static_cast<int>(timeSystem.GetCurrentSeason())],
            timeSystem.GetSeasonDay(),
            timeSystem.GetDaysPerSeason());

        if (ImGui::Button("Set Summer")) { timeSystem.SetSeason(Core::Season::Summer); }
        ImGui::SameLine();
        if (ImGui::Button("Set Monsoon")) { timeSystem.SetSeason(Core::Season::Monsoon); }
        ImGui::SameLine();
        if (ImGui::Button("Set Winter")) { timeSystem.SetSeason(Core::Season::Winter); }

        ImGui::End();
    }

    void DevConsole::ProcessCommand(std::string_view command)
    {
        Log(std::string("> ") + std::string(command));

        std::string cmdStr(command);
        std::istringstream stream(cmdStr);
        std::string action;
        stream >> action;

        if (action == "help")
        {
            Log("Available commands:");
            Log("  help                    - Show this help");
            Log("  spawn_item <name> [count] [x] [y] - Spawn item (colonist/tree/stone)");
            Log("  time_scale <value>      - Set simulation speed");
            Log("  clear                   - Clear log");
            Log("  state <menu|play|pause> - Switch game state");
            Log("  save <name>             - Save current game");
            Log("  load <name>             - Load a saved game");
            Log("  list_saves              - List all save files");
        }
        else if (action == "spawn_item")
        {
            std::string itemName;
            int count = 1;
            stream >> itemName >> count;

            if (itemName.empty())
            {
                Log("Usage: spawn_item <name> [count]");
            }
            else
            {
                // Get the world manager
                auto& worldManager = ECS::WorldManager::Get();
                
                // Parse coordinates if provided
                float x = 0.0f, y = 0.0f;
                if (stream >> x >> y)
                {
                    // Spawn with specified coordinates
                    for (int i = 0; i < count; i++)
                    {
                        if (itemName == "colonist")
                        {
                            ECS::EntityFactory::SpawnColonist(worldManager, x, y);
                        }
                        else if (itemName == "tree")
                        {
                            ECS::EntityFactory::SpawnResourceNode(worldManager, x, y, ECS::ResourceType::Tree);
                        }
                        else if (itemName == "stone")
                        {
                            ECS::EntityFactory::SpawnResourceNode(worldManager, x, y, ECS::ResourceType::StoneBoulder);
                        }
                        else
                        {
                            Log(std::string("Unknown item type: ") + itemName);
                            break;
                        }
                    }
                    
                    Log(std::string("Spawned ") + std::to_string(count) + " " + itemName + "(s) at (" + 
                        std::to_string(x) + ", " + std::to_string(y) + ")");
                }
                else
                {
                    // Spawn at default position (0,0) if no coordinates provided
                    for (int i = 0; i < count; i++)
                    {
                        if (itemName == "colonist")
                        {
                            ECS::EntityFactory::SpawnColonist(worldManager, 0.0f, 0.0f);
                        }
                        else if (itemName == "tree")
                        {
                            ECS::EntityFactory::SpawnResourceNode(worldManager, 0.0f, 0.0f, ECS::ResourceType::Tree);
                        }
                        else if (itemName == "stone")
                        {
                            ECS::EntityFactory::SpawnResourceNode(worldManager, 0.0f, 0.0f, ECS::ResourceType::StoneBoulder);
                        }
                        else
                        {
                            Log(std::string("Unknown item type: ") + itemName);
                            break;
                        }
                    }
                    
                    Log(std::string("Spawned ") + std::to_string(count) + " " + itemName + "(s) at (0, 0)");
                }
            }
        }
        else if (action == "time_scale")
        {
            float scale = 1.0f;
            if (stream >> scale)
            {
                Core::TimeSystem::Get().SetTimeScale(scale);
                Log(std::string("Time scale set to: ") + std::to_string(scale));
            }
            else
            {
                Log("Usage: time_scale <value>");
            }
        }
        else if (action == "clear")
        {
            m_logEntries.clear();
            Log("Log cleared");
        }
        else if (action == "state")
        {
            std::string stateName;
            stream >> stateName;

            if (stateName == "menu")
            {
                GameStateManager::Get().Clear();
                GameStateManager::Get().Push(GameStateType::MainMenu);
                Log("Switched to Main Menu");
            }
            else if (stateName == "play")
            {
                GameStateManager::Get().Clear();
                GameStateManager::Get().Push(GameStateType::Playing);
                Log("Switched to Playing");
            }
            else if (stateName == "pause")
            {
                GameStateManager::Get().Push(GameStateType::Paused);
                Log("Switched to Paused");
            }
            else
            {
                Log("Usage: state <menu|play|pause>");
            }
        }
        else if (action == "save")
        {
            std::string saveName;
            stream >> saveName;

            if (saveName.empty())
            {
                Log("Usage: save <name>");
            }
            else
            {
                GameState* state = GameStateManager::Get().CurrentState();
                if (state && state->GetType() == GameStateType::Playing)
                {
                    SaveData data = state->BuildSaveData();
                    if (SaveSystem::Get().Save(data, saveName))
                    {
                        Log(std::string("Saved: ") + saveName);
                    }
                    else
                    {
                        Log(std::string("Failed to save: ") + saveName);
                    }
                }
                else
                {
                    Log("Can only save during Playing state");
                }
            }
        }
        else if (action == "load")
        {
            std::string saveName;
            stream >> saveName;

            if (saveName.empty())
            {
                Log("Usage: load <name>");
            }
            else
            {
                GameState* state = GameStateManager::Get().CurrentState();
                if (state && state->GetType() == GameStateType::Playing)
                {
                    SaveData data;
                    if (SaveSystem::Get().Load(saveName, data))
                    {
                        state->LoadSaveData(data);
                        Log(std::string("Loaded: ") + saveName);
                    }
                    else
                    {
                        Log(std::string("Failed to load: ") + saveName);
                    }
                }
                else
                {
                    Log("Can only load during Playing state");
                }
            }
        }
        else if (action == "list_saves")
        {
            auto saves = SaveSystem::Get().ListSaves();
            if (saves.empty())
            {
                Log("No saves found");
            }
            else
            {
                Log(std::string("Saves (") + std::to_string(saves.size()) + "):");
                for (const auto& s : saves)
                {
                    Log(std::string("  - ") + s);
                }
            }
        }
        else
        {
            Log(std::string("Unknown command: ") + action + " (type 'help' for list)");
        }
    }
}
