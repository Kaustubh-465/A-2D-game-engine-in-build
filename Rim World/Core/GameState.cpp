#include "GameState.h"
#include "Logger.h"
#include "TimeSystem.h"
#include "Camera2D.h"
#include "TileMap.h"
#include "AssetManager.h"
#include "SaveSystem.h"
#include "Pathfinding.h"
#include "DayNightSystem.h"
#include "../ECS/Components.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <memory>
#include <cmath>
#include <algorithm>

namespace Core
{
    enum class BuildTool
    {
        Select,
        BuildWall,
        BuildFloor
    };

    static float SnapToGrid(float value, float gridSize = 64.0f)
    {
        return std::round(value / gridSize) * gridSize;
    }

    class MainMenuState : public GameState
    {
    public:
        GameStateType GetType() const override { return GameStateType::MainMenu; }

        void Enter() override
        {
            Logger::Get().Info("Entered Main Menu");
        }

        void Update(float deltaTime) override
        {
            (void)deltaTime;
        }

        void Render(SDL_Renderer* renderer) override
        {
            (void)renderer;

            ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar
                | ImGuiWindowFlags_NoResize
                | ImGuiWindowFlags_NoMove
                | ImGuiWindowFlags_NoCollapse
                | ImGuiWindowFlags_NoScrollbar;

            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImGui::GetMainViewport()->Size);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.08f, 0.10f, 1.0f));

            ImGui::Begin("MainMenu", nullptr, flags);

            float contentWidth = ImGui::GetContentRegionAvail().x;
            float titleWidth = ImGui::CalcTextSize("RIMWORLD ENGINE").x;
            ImGui::SetCursorPosX((contentWidth - titleWidth) * 0.5f);
            ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.3f, 1.0f), "RIMWORLD ENGINE");

            ImGui::Dummy(ImVec2(0, 8));
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 40));

            float buttonWidth = 200.0f;
            ImGui::SetCursorPosX((contentWidth - buttonWidth) * 0.5f);
            if (ImGui::Button("New Game", ImVec2(buttonWidth, 40)))
            {
                GameStateManager::Get().OnNewGame();
            }

            ImGui::SetCursorPosX((contentWidth - buttonWidth) * 0.5f);
            if (ImGui::Button("Load Game", ImVec2(buttonWidth, 40)))
            {
                GameStateManager::Get().OnLoadGame();
            }

            ImGui::SetCursorPosX((contentWidth - buttonWidth) * 0.5f);
            if (ImGui::Button("Quit", ImVec2(buttonWidth, 40)))
            {
                GameStateManager::Get().OnQuit();
            }

            ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 30);
            ImGui::TextDisabled("Press ~ for Dev Console");

            ImGui::End();
            ImGui::PopStyleColor();
        }
    };

    class PlayingState : public GameState
    {
    public:
        GameStateType GetType() const override { return GameStateType::Playing; }

        void Enter() override
        {
            Logger::Get().Info("Entered Playing State");

            m_camera = std::make_unique<Camera2D>();
            m_tileMap = std::make_unique<TileMap>();
            m_tileMap->Generate();

            float mapW = static_cast<float>(m_tileMap->GetWidth() * TileMap::TILE_SIZE);
            float mapH = static_cast<float>(m_tileMap->GetHeight() * TileMap::TILE_SIZE);
            float mapCenterX = mapW * 0.5f;
            float mapCenterY = mapH * 0.5f;
            m_camera->SetPosition(mapCenterX, mapCenterY);
            m_camera->SetBounds(0.0f, 0.0f, mapW, mapH, 1280.0f, 720.0f);

            m_movableObjects.clear();

            ECS::MovableObject block;
            block.x = SnapToGrid(mapCenterX - 128.0f);
            block.y = SnapToGrid(mapCenterY - 128.0f);
            block.width = 64.0f;
            block.height = 64.0f;
            block.isSelected = true;
            m_movableObjects.push_back(block);
            m_selectedIndex = 0;

            ECS::MovableObject block2;
            block2.x = SnapToGrid(mapCenterX + 64.0f);
            block2.y = SnapToGrid(mapCenterY + 64.0f);
            block2.width = 64.0f;
            block2.height = 64.0f;
            m_movableObjects.push_back(block2);

            // Preload sprite assets
            AssetManager::Get().LoadTexture("tex_colonist", "assets/sprites/colonist.png", nullptr);
            AssetManager::Get().LoadTexture("tex_resources", "assets/sprites/resources.png", nullptr);

            m_texturesLoaded = false;
            m_isDragging = false;
            m_rightDragActive = false;
            m_lastRightDragX = 0;
            m_lastRightDragY = 0;
            m_currentTool = BuildTool::Select;
            m_hoverTileX = -1;
            m_hoverTileY = -1;
        }

        void Exit() override
        {
            m_camera.reset();
            m_tileMap.reset();
            m_movableObjects.clear();
            m_texturesLoaded = false;
        }

        void Update(float deltaTime) override
        {
            if (!m_camera || !m_tileMap)
                return;

            if (m_lastWinW <= 0 || m_lastWinH <= 0)
                return;

            m_camera->Update(deltaTime, static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));

            if (m_rightDragActive)
            {
                float dx = m_lastMouseX - m_lastRightDragX;
                float dy = m_lastMouseY - m_lastRightDragY;

                if (std::abs(dx) > 0.5f || std::abs(dy) > 0.5f)
                {
                    float zoom = m_camera->GetZoom();
                    if (zoom > 0.01f)
                    {
                        m_camera->SetPosition(
                            m_camera->GetX() - dx / zoom,
                            m_camera->GetY() - dy / zoom
                        );
                        m_camera->ClampToBounds(static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));
                    }
                }

                m_lastRightDragX = m_lastMouseX;
                m_lastRightDragY = m_lastMouseY;
            }

            UpdatePawnMovement(deltaTime);
            
            // Update collision system
            ECS::CollisionSystem::Update(ECS::WorldManager::Get(), deltaTime);

            const bool* keys = SDL_GetKeyboardState(nullptr);
            float moveSpeed = 200.0f * deltaTime;

            if (m_currentTool == BuildTool::Select)
            {
                for (auto& obj : m_movableObjects)
                {
                    if (obj.isSelected)
                    {
                        bool moved = false;
                        if (keys[SDL_SCANCODE_LEFT])  { obj.x -= moveSpeed; moved = true; }
                        if (keys[SDL_SCANCODE_RIGHT]) { obj.x += moveSpeed; moved = true; }
                        if (keys[SDL_SCANCODE_UP])    { obj.y -= moveSpeed; moved = true; }
                        if (keys[SDL_SCANCODE_DOWN])  { obj.y += moveSpeed; moved = true; }

                        if (moved)
                        {
                            m_camera->SetPosition(obj.x + obj.width * 0.5f, obj.y + obj.height * 0.5f);
                            m_camera->ClampToBounds(static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));
                        }

                        obj.x = std::max(0.0f, std::min(obj.x, static_cast<float>(m_tileMap->GetWidth() * TileMap::TILE_SIZE - obj.width)));
                        obj.y = std::max(0.0f, std::min(obj.y, static_cast<float>(m_tileMap->GetHeight() * TileMap::TILE_SIZE - obj.height)));
                    }
                }
            }
            else
            {
                if (keys[SDL_SCANCODE_LEFT])  m_camera->SetPosition(m_camera->GetX() - moveSpeed, m_camera->GetY());
                if (keys[SDL_SCANCODE_RIGHT]) m_camera->SetPosition(m_camera->GetX() + moveSpeed, m_camera->GetY());
                if (keys[SDL_SCANCODE_UP])    m_camera->SetPosition(m_camera->GetX(), m_camera->GetY() - moveSpeed);
                if (keys[SDL_SCANCODE_DOWN])  m_camera->SetPosition(m_camera->GetX(), m_camera->GetY() + moveSpeed);
                m_camera->ClampToBounds(static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));
            }

            if (m_isDragging && m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_movableObjects.size()))
            {
                float mx, my;
                SDL_GetMouseState(&mx, &my);

                SDL_FPoint worldPos = m_camera->ScreenToWorld(mx, my,
                                                               static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));

                auto& obj = m_movableObjects[m_selectedIndex];
                obj.x = worldPos.x - obj.width * 0.5f;
                obj.y = worldPos.y - obj.height * 0.5f;

                obj.x = std::max(0.0f, std::min(obj.x, static_cast<float>(m_tileMap->GetWidth() * TileMap::TILE_SIZE - obj.width)));
                obj.y = std::max(0.0f, std::min(obj.y, static_cast<float>(m_tileMap->GetHeight() * TileMap::TILE_SIZE - obj.height)));
            }
        }

        void Render(SDL_Renderer* renderer) override
        {
            if (renderer && !m_texturesLoaded)
            {
                AssetManager::Get().LoadTexture("tile_grass", "assets/grass.png", renderer, 64, 180, 64);
                AssetManager::Get().LoadTexture("tile_dirt", "assets/dirt.png", renderer, 180, 140, 80);
                AssetManager::Get().LoadTexture("tile_stone", "assets/stone.png", renderer, 140, 140, 140);
                AssetManager::Get().LoadTexture("tile_wall", "assets/wall.png", renderer, 100, 100, 100);
                AssetManager::Get().LoadTexture("tile_water", "assets/water.png", renderer, 60, 100, 200);
                AssetManager::Get().LoadTexture("pawn", "assets/pawn.png", renderer, 220, 60, 60);
                m_texturesLoaded = true;
            }

            int winW = 1280, winH = 720;
            if (renderer)
            {
                SDL_GetCurrentRenderOutputSize(renderer, &winW, &winH);
            }
            float fWinW = static_cast<float>(winW);
            float fWinH = static_cast<float>(winH);

            m_lastWinW = winW;
            m_lastWinH = winH;

            if (renderer && m_tileMap && m_camera)
            {
                m_tileMap->Render(renderer, *m_camera, AssetManager::Get(), fWinW, fWinH);

                if (m_hoverTileX >= 0 && m_hoverTileY >= 0 &&
                    m_hoverTileX < m_tileMap->GetWidth() && m_hoverTileY < m_tileMap->GetHeight() &&
                    m_currentTool != BuildTool::Select)
                {
                    SDL_FRect hoverWorld{ static_cast<float>(m_hoverTileX * TileMap::TILE_SIZE),
                                          static_cast<float>(m_hoverTileY * TileMap::TILE_SIZE),
                                          static_cast<float>(TileMap::TILE_SIZE),
                                          static_cast<float>(TileMap::TILE_SIZE) };
                    SDL_FRect hoverScreen = m_camera->WorldToScreen(hoverWorld, fWinW, fWinH);

                    bool walkable = m_tileMap->IsWalkable(m_hoverTileX, m_hoverTileY);
                    SDL_SetRenderDrawColor(renderer, walkable ? 0 : 255, walkable ? 255 : 0, 0, 128);
                    SDL_RenderFillRect(renderer, &hoverScreen);
                    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                    SDL_RenderRect(renderer, &hoverScreen);
                }

                for (int i = 0; i < static_cast<int>(m_movableObjects.size()); i++)
                {
                    auto& obj = m_movableObjects[i];
                    SDL_FRect worldRect{ obj.x, obj.y, obj.width, obj.height };
                    SDL_FRect screenRect = m_camera->WorldToScreen(worldRect, fWinW, fWinH);

                    SDL_Texture* pawnTex = AssetManager::Get().GetTexture("pawn");
                    if (pawnTex)
                    {
                        SDL_RenderTexture(renderer, pawnTex, nullptr, &screenRect);
                    }
                    else
                    {
                        SDL_SetRenderDrawColor(renderer, 220, 60, 60, 255);
                        SDL_RenderFillRect(renderer, &screenRect);
                    }

                    if (obj.isSelected)
                    {
                        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                        SDL_RenderRect(renderer, &screenRect);

                        SDL_FRect highlight = screenRect;
                        highlight.x -= 2.0f;
                        highlight.y -= 2.0f;
                        highlight.w += 4.0f;
                        highlight.h += 4.0f;
                        SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
                        SDL_RenderRect(renderer, &highlight);
                    }
                    else
                    {
                        SDL_SetRenderDrawColor(renderer, 180, 40, 40, 255);
                        SDL_RenderRect(renderer, &screenRect);
                    }
                }

                RenderPathPreview(renderer, fWinW, fWinH);
            }

            if (renderer)
            {
                RenderDayNightOverlay(renderer, fWinW, fWinH);
            }

            auto& time = TimeSystem::Get();
            float hudScale = fWinW / 1280.0f;

            ImGui::SetNextWindowPos(ImVec2(10 * hudScale, 10 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(220 * hudScale, 80 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::Begin("World Clock", nullptr, ImGuiWindowFlags_NoCollapse);
            ImGui::Text("Time: %s", time.GetFormattedTime().c_str());
            ImGui::Text("Speed: %.1fx", time.GetTimeScale());
            ImGui::End();

            RenderBuildMenu(hudScale);
            RenderMinimap(hudScale);

            ImGui::SetNextWindowPos(ImVec2(10 * hudScale, 200 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(240 * hudScale, 120 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::Begin("Camera & Objects", nullptr, ImGuiWindowFlags_NoCollapse);
            if (m_camera)
            {
                ImGui::Text("Camera: (%.0f, %.0f) Zoom: %.2fx", m_camera->GetX(), m_camera->GetY(), m_camera->GetZoom());
            }
            else
            {
                ImGui::Text("Camera: N/A");
            }
            ImGui::Separator();
            ImGui::Text("Objects: %zu", m_movableObjects.size());
            if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_movableObjects.size()))
            {
                auto& obj = m_movableObjects[m_selectedIndex];
                ImGui::Text("Selected #%d: (%.0f, %.0f)", m_selectedIndex, obj.x, obj.y);
            }
            ImGui::Separator();
            ImGui::Text("Left-click: select/drag/build");
            ImGui::Text("Right-click: pan camera / set path");
            ImGui::Text("Arrow keys: move selected / pan camera");
            ImGui::End();
        }

        void HandleMouseDown(int button, float screenX, float screenY) override
        {
            if (!m_camera || !m_tileMap)
                return;

            if (button == SDL_BUTTON_RIGHT)
            {
                if (m_currentTool == BuildTool::Select)
                {
                    SetPawnPath(screenX, screenY);
                }

                m_rightDragActive = true;
                m_lastRightDragX = screenX;
                m_lastRightDragY = screenY;
                return;
            }

            if (button != SDL_BUTTON_LEFT)
                return;

            if (m_currentTool == BuildTool::BuildWall || m_currentTool == BuildTool::BuildFloor)
            {
                if (m_hoverTileX >= 0 && m_hoverTileY >= 0)
                {
                    int tileType = (m_currentTool == BuildTool::BuildWall) ? TileMap::TILE_WALL : TileMap::TILE_DIRT;
                    m_tileMap->SetTile(m_hoverTileX, m_hoverTileY, tileType);
                    Logger::Get().Info(std::string("Built tile at (") +
                                       std::to_string(m_hoverTileX) + ", " +
                                       std::to_string(m_hoverTileY) + ") type=" +
                                       std::to_string(tileType));
                }
                return;
            }

            if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_movableObjects.size()))
            {
                m_movableObjects[m_selectedIndex].isSelected = false;
            }

            m_selectedIndex = -1;
            m_isDragging = false;

            float fWinW = static_cast<float>(m_lastWinW);
            float fWinH = static_cast<float>(m_lastWinH);

            SDL_FPoint worldPos = m_camera->ScreenToWorld(screenX, screenY, fWinW, fWinH);

            for (int i = 0; i < static_cast<int>(m_movableObjects.size()); i++)
            {
                auto& obj = m_movableObjects[i];
                if (worldPos.x >= obj.x && worldPos.x <= obj.x + obj.width &&
                    worldPos.y >= obj.y && worldPos.y <= obj.y + obj.height)
                {
                    m_selectedIndex = i;
                    obj.isSelected = true;
                    m_isDragging = true;
                    break;
                }
            }
        }

        void HandleMouseUp(int button) override
        {
            if (button == SDL_BUTTON_RIGHT)
            {
                m_rightDragActive = false;
                return;
            }

            if (button == SDL_BUTTON_LEFT && m_isDragging && m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_movableObjects.size()))
            {
                auto& obj = m_movableObjects[m_selectedIndex];
                obj.x = SnapToGrid(obj.x);
                obj.y = SnapToGrid(obj.y);
            }

            m_isDragging = false;
        }

        void HandleMouseMove(float screenX, float screenY) override
        {
            if (!m_camera || !m_tileMap)
                return;

            if (screenX < 0 || screenY < 0 || m_lastWinW <= 0 || m_lastWinH <= 0)
                return;

            m_lastMouseX = screenX;
            m_lastMouseY = screenY;

            float fWinW = static_cast<float>(m_lastWinW);
            float fWinH = static_cast<float>(m_lastWinH);

            SDL_FPoint worldPos = m_camera->ScreenToWorld(screenX, screenY, fWinW, fWinH);
            m_hoverTileX = static_cast<int>(worldPos.x / TileMap::TILE_SIZE);
            m_hoverTileY = static_cast<int>(worldPos.y / TileMap::TILE_SIZE);

            if (m_hoverTileX < -1 || m_hoverTileX > m_tileMap->GetWidth() ||
                m_hoverTileY < -1 || m_hoverTileY > m_tileMap->GetHeight())
            {
                m_hoverTileX = -1;
                m_hoverTileY = -1;
            }
        }

        SaveData BuildSaveData() const override
        {
            SaveData data;
            if (m_camera)
            {
                data.camera.x = m_camera->GetX();
                data.camera.y = m_camera->GetY();
                data.camera.zoom = m_camera->GetZoom();
            }

            auto& ts = TimeSystem::Get();
            data.time.days = ts.GetDays();
            data.time.hours = ts.GetHours();
            data.time.ticks = ts.GetTicks();

            if (m_tileMap)
            {
                data.tilemap.width = m_tileMap->GetWidth();
                data.tilemap.height = m_tileMap->GetHeight();
                data.tilemap.tiles.resize(m_tileMap->GetWidth() * m_tileMap->GetHeight());
                for (int y = 0; y < m_tileMap->GetHeight(); y++)
                {
                    for (int x = 0; x < m_tileMap->GetWidth(); x++)
                    {
                        data.tilemap.tiles[y * m_tileMap->GetWidth() + x] = m_tileMap->GetTile(x, y);
                    }
                }
            }

            for (const auto& obj : m_movableObjects)
            {
                SaveData::ObjectState os;
                os.x = obj.x;
                os.y = obj.y;
                os.width = obj.width;
                os.height = obj.height;
                data.objects.push_back(os);
            }

            return data;
        }

        void LoadSaveData(const SaveData& data) override
        {
            if (m_camera)
            {
                m_camera->SetPosition(data.camera.x, data.camera.y);
                m_camera->SetZoom(data.camera.zoom);
                if (m_tileMap)
                {
                    m_camera->SetBounds(0.0f, 0.0f,
                        static_cast<float>(m_tileMap->GetWidth() * TileMap::TILE_SIZE),
                        static_cast<float>(m_tileMap->GetHeight() * TileMap::TILE_SIZE),
                        static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));
                }
            }

            m_movableObjects.clear();
            for (const auto& os : data.objects)
            {
                ECS::MovableObject obj;
                obj.x = os.x;
                obj.y = os.y;
                obj.width = os.width;
                obj.height = os.height;
                m_movableObjects.push_back(obj);
            }

            if (m_tileMap && !data.tilemap.tiles.empty() &&
                data.tilemap.width == m_tileMap->GetWidth() &&
                data.tilemap.height == m_tileMap->GetHeight())
            {
                for (int i = 0; i < data.tilemap.width * data.tilemap.height; i++)
                {
                    int x = i % m_tileMap->GetWidth();
                    int y = i / m_tileMap->GetWidth();
                    m_tileMap->SetTile(x, y, data.tilemap.tiles[i]);
                }
            }
        }

    private:
        struct PawnState
        {
            int objectIndex = -1;
            std::vector<SDL_Point> waypoints;
            int currentWaypointIndex = 0;
            float currentX = 0;
            float currentY = 0;
            float targetX = 0;
            float targetY = 0;
            float speed = 200.0f;
            bool isActive = false;
        };

        void UpdatePawnMovement(float deltaTime)
        {
            for (auto& pawn : m_pawns)
            {
                if (!pawn.isActive || pawn.waypoints.empty())
                {
                    continue;
                }

                // Check if next waypoint is blocked (dynamic obstacle)
                if (pawn.currentWaypointIndex < static_cast<int>(pawn.waypoints.size()))
                {
                    SDL_Point nextWaypoint = pawn.waypoints[pawn.currentWaypointIndex];
                    
                    // Check if the tile is walkable
                    if (m_tileMap && !m_tileMap->IsWalkable(nextWaypoint.x, nextWaypoint.y))
                    {
                        // Path is blocked, clear and replan
                        Logger::Get().Warn("Path blocked at (" + std::to_string(nextWaypoint.x) + ", " + 
                                          std::to_string(nextWaypoint.y) + ") - replanning");
                        
                        // Keep the final destination (last waypoint in original path)
                        SDL_Point finalDestination = pawn.waypoints.back();
                        
                        // Clear current path
                        pawn.waypoints.clear();
                        pawn.currentWaypointIndex = 0;
                        
                        // If we have a valid object index, replan from current position
                        if (pawn.objectIndex >= 0 && pawn.objectIndex < static_cast<int>(m_movableObjects.size()))
                        {
                            auto& obj = m_movableObjects[pawn.objectIndex];
                            
                            // Convert world position to tile coordinates
                            int startTileX = static_cast<int>((obj.x + obj.width * 0.5f) / TileMap::TILE_SIZE);
                            int startTileY = static_cast<int>((obj.y + obj.height * 0.5f) / TileMap::TILE_SIZE);
                            
                            // Clamp to valid tile coordinates
                            startTileX = std::clamp(startTileX, 0, m_tileMap->GetWidth() - 1);
                            startTileY = std::clamp(startTileY, 0, m_tileMap->GetHeight() - 1);
                            
                            // Find new path to original destination
                            auto newPath = Pathfinding::FindPath(*m_tileMap, startTileX, startTileY, 
                                                                finalDestination.x, finalDestination.y);
                                                                
                            if (!newPath.empty())
                            {
                                pawn.waypoints = std::move(newPath);
                                pawn.currentWaypointIndex = 0;
                                pawn.currentX = obj.x + obj.width * 0.5f;
                                pawn.currentY = obj.y + obj.height * 0.5f;
                                Logger::Get().Info("Replanned path with " + 
                                                  std::to_string(pawn.waypoints.size()) + " waypoints");
                            }
                            else
                            {
                                // No path found, deactivate pawn
                                pawn.isActive = false;
                                Logger::Get().Warn("No path found to destination");
                            }
                        }
                        else
                        {
                            // No valid object, deactivate
                            pawn.isActive = false;
                        }
                        
                        // Skip movement this frame since we're replanning
                        continue;
                    }
                }

                while (pawn.currentWaypointIndex < static_cast<int>(pawn.waypoints.size()))
                {
                    SDL_Point target = pawn.waypoints[pawn.currentWaypointIndex];
                    float targetWorldX = target.x * TileMap::TILE_SIZE + TileMap::TILE_SIZE * 0.5f;
                    float targetWorldY = target.y * TileMap::TILE_SIZE + TileMap::TILE_SIZE * 0.5f;

                    float dx = targetWorldX - pawn.currentX;
                    float dy = targetWorldY - pawn.currentY;
                    float dist = std::sqrt(dx * dx + dy * dy);

                    if (dist < 1.0f)
                    {
                        pawn.currentX = targetWorldX;
                        pawn.currentY = targetWorldY;
                        pawn.currentWaypointIndex++;
                        continue;
                    }

                    float moveAmount = pawn.speed * deltaTime;
                    if (moveAmount >= dist)
                    {
                        pawn.currentX = targetWorldX;
                        pawn.currentY = targetWorldY;
                        pawn.currentWaypointIndex++;
                        continue;
                    }

                    pawn.currentX += (dx / dist) * moveAmount;
                    pawn.currentY += (dy / dist) * moveAmount;
                    break;
                }

                if (pawn.currentWaypointIndex >= static_cast<int>(pawn.waypoints.size()))
                {
                    pawn.isActive = false;
                }

                if (pawn.objectIndex >= 0 && pawn.objectIndex < static_cast<int>(m_movableObjects.size()))
                {
                    auto& obj = m_movableObjects[pawn.objectIndex];
                    obj.x = pawn.currentX - obj.width * 0.5f;
                    obj.y = pawn.currentY - obj.height * 0.5f;
                }
            }
        }

                    float moveAmount = pawn.speed * deltaTime;
                    if (moveAmount >= dist)
                    {
                        pawn.currentX = targetWorldX;
                        pawn.currentY = targetWorldY;
                        pawn.currentWaypointIndex++;
                        continue;
                    }

                    pawn.currentX += (dx / dist) * moveAmount;
                    pawn.currentY += (dy / dist) * moveAmount;
                    break;
                }

                if (pawn.currentWaypointIndex >= static_cast<int>(pawn.waypoints.size()))
                {
                    pawn.isActive = false;
                }

                if (pawn.objectIndex >= 0 && pawn.objectIndex < static_cast<int>(m_movableObjects.size()))
                {
                    auto& obj = m_movableObjects[pawn.objectIndex];
                    obj.x = pawn.currentX - obj.width * 0.5f;
                    obj.y = pawn.currentY - obj.height * 0.5f;
                }
            }
        }

        void SetPawnPath(float screenX, float screenY)
        {
            Logger::Get().Info(std::string("SetPawnPath: screen(") + std::to_string(screenX) + "," + std::to_string(screenY) + ")");

            if (!m_camera || !m_tileMap)
            {
                Logger::Get().Error("SetPawnPath: null camera or tilemap");
                return;
            }

            if (screenX < 0 || screenY < 0 || m_lastWinW <= 0 || m_lastWinH <= 0)
            {
                Logger::Get().Error("SetPawnPath: invalid screen coords");
                return;
            }

            float fWinW = static_cast<float>(m_lastWinW);
            float fWinH = static_cast<float>(m_lastWinH);

            SDL_FPoint worldPos = m_camera->ScreenToWorld(screenX, screenY, fWinW, fWinH);
            
            if (std::isnan(worldPos.x) || std::isnan(worldPos.y) ||
                std::isinf(worldPos.x) || std::isinf(worldPos.y))
            {
                Logger::Get().Error("SetPawnPath: NaN/Inf world pos");
                return;
            }

            Logger::Get().Info(std::string("SetPawnPath: world(") + std::to_string(worldPos.x) + "," + std::to_string(worldPos.y) + ")");

            int targetTileX = static_cast<int>(worldPos.x / TileMap::TILE_SIZE);
            int targetTileY = static_cast<int>(worldPos.y / TileMap::TILE_SIZE);

            targetTileX = std::clamp(targetTileX, 0, m_tileMap->GetWidth() - 1);
            targetTileY = std::clamp(targetTileY, 0, m_tileMap->GetHeight() - 1);

            Logger::Get().Info(std::string("SetPawnPath: targetTile(") + std::to_string(targetTileX) + "," + std::to_string(targetTileY) + ")");
            Logger::Get().Info(std::string("SetPawnPath: targetWalkable=") + (m_tileMap->IsWalkable(targetTileX, targetTileY) ? "true" : "false"));

            if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(m_movableObjects.size()))
            {
                Logger::Get().Warn("No object selected");
                return;
            }

            auto& obj = m_movableObjects[m_selectedIndex];
            int startTileX = static_cast<int>((obj.x + obj.width * 0.5f) / TileMap::TILE_SIZE);
            int startTileY = static_cast<int>((obj.y + obj.height * 0.5f) / TileMap::TILE_SIZE);

            startTileX = std::clamp(startTileX, 0, m_tileMap->GetWidth() - 1);
            startTileY = std::clamp(startTileY, 0, m_tileMap->GetHeight() - 1);

            Logger::Get().Info(std::string("SetPawnPath: startTile(") + std::to_string(startTileX) + "," + std::to_string(startTileY) + ")");
            Logger::Get().Info(std::string("SetPawnPath: startWalkable=") + (m_tileMap->IsWalkable(startTileX, startTileY) ? "true" : "false"));

            auto path = Pathfinding::FindPath(*m_tileMap, startTileX, startTileY, targetTileX, targetTileY);
            Logger::Get().Info(std::string("SetPawnPath: path size=") + std::to_string(path.size()));

            if (path.empty())
            {
                Logger::Get().Warn("No path found");
                return;
            }

            for (auto it = m_pawns.begin(); it != m_pawns.end(); )
            {
                if (it->objectIndex == m_selectedIndex)
                {
                    it = m_pawns.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            PawnState pawn;
            pawn.objectIndex = m_selectedIndex;
            pawn.waypoints = std::move(path);
            pawn.currentWaypointIndex = 0;
            pawn.currentX = obj.x + obj.width * 0.5f;
            pawn.currentY = obj.y + obj.height * 0.5f;
            pawn.speed = 200.0f;
            pawn.isActive = true;

            m_pawns.push_back(std::move(pawn));
            Logger::Get().Info(std::string("Path set: ") + std::to_string(m_pawns.back().waypoints.size()) + " waypoints");
        }

        void RenderPathPreview(SDL_Renderer* renderer, float fWinW, float fWinH)
        {
            for (const auto& pawn : m_pawns)
            {
                if (!pawn.isActive || pawn.waypoints.empty())
                    continue;

                SDL_SetRenderDrawColor(renderer, 255, 255, 0, 180);

                for (size_t i = pawn.currentWaypointIndex; i < pawn.waypoints.size(); i++)
                {
                    SDL_FRect tileWorld{
                        static_cast<float>(pawn.waypoints[i].x * TileMap::TILE_SIZE),
                        static_cast<float>(pawn.waypoints[i].y * TileMap::TILE_SIZE),
                        static_cast<float>(TileMap::TILE_SIZE),
                        static_cast<float>(TileMap::TILE_SIZE)
                    };
                    SDL_FRect tileScreen = m_camera->WorldToScreen(tileWorld, fWinW, fWinH);
                    SDL_RenderRect(renderer, &tileScreen);
                }
            }
        }

        void RenderBuildMenu(float hudScale)
        {
            ImGui::SetNextWindowPos(ImVec2(10 * hudScale, 340 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(200 * hudScale, 160 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::Begin("Build Menu", nullptr, ImGuiWindowFlags_NoCollapse);

            ImGui::Text("Current Tool:");

            const char* toolNames[] = { "Select (Q)", "Build Wall (W)", "Build Floor (E)" };
            BuildTool tools[] = { BuildTool::Select, BuildTool::BuildWall, BuildTool::BuildFloor };

            for (int i = 0; i < 3; i++)
            {
                bool isSelected = (m_currentTool == tools[i]);
                if (ImGui::RadioButton(toolNames[i], &isSelected))
                {
                    m_currentTool = tools[i];
                }
            }

            ImGui::Separator();
            ImGui::TextDisabled("Q/W/E to switch tools");
            ImGui::TextDisabled("Left-click to build");
            ImGui::TextDisabled("Right-click to set path");

            ImGui::End();
        }

        void RenderDayNightOverlay(SDL_Renderer* renderer, float fWinW, float fWinH)
        {
            auto& ts = TimeSystem::Get();
            float fraction = ts.GetTimeOfDayFraction();
            SDL_Color color = DayNightSystem::Get().GetOverlayColor(fraction, ts.GetCurrentSeason());

            if (color.a > 0)
            {
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

                SDL_FRect fullScreen{ 0, 0, fWinW, fWinH };
                SDL_RenderFillRect(renderer, &fullScreen);

                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
            }
        }

        void RenderMinimap(float hudScale)
        {
            if (!m_tileMap || !m_camera)
                return;

            int mapW = m_tileMap->GetWidth();
            int mapH = m_tileMap->GetHeight();
            int pixelSize = 3;

            int windowW = mapW * pixelSize + 10;
            int windowH = mapH * pixelSize + 30;

            ImGui::SetNextWindowPos(ImVec2(10 * hudScale, 420 * hudScale), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(static_cast<float>(windowW) * hudScale, static_cast<float>(windowH) * hudScale), ImGuiCond_FirstUseEver);
            ImGui::Begin("Minimap", nullptr, ImGuiWindowFlags_NoCollapse);

            ImVec2 canvasPos = ImGui::GetCursorScreenPos();
            ImDrawList* drawList = ImGui::GetWindowDrawList();

            for (int y = 0; y < mapH; y++)
            {
                for (int x = 0; x < mapW; x++)
                {
                    int tile = m_tileMap->GetTile(x, y);
                    ImU32 color = IM_COL32(64, 180, 64, 255);

                    switch (tile)
                    {
                    case TileMap::TILE_GRASS: color = IM_COL32(64, 180, 64, 255); break;
                    case TileMap::TILE_DIRT:  color = IM_COL32(180, 140, 80, 255); break;
                    case TileMap::TILE_STONE: color = IM_COL32(140, 140, 140, 255); break;
                    case TileMap::TILE_WALL:  color = IM_COL32(100, 100, 100, 255); break;
                    case TileMap::TILE_WATER: color = IM_COL32(60, 100, 200, 255); break;
                    }

                    ImVec2 p0(canvasPos.x + x * pixelSize, canvasPos.y + y * pixelSize);
                    ImVec2 p1(p0.x + pixelSize, p0.y + pixelSize);
                    drawList->AddRectFilled(p0, p1, color);
                }
            }

            float camMinX, camMinY, camMaxX, camMaxY;
            m_camera->GetVisibleBounds(camMinX, camMinY, camMaxX, camMaxY,
                                        static_cast<float>(m_lastWinW), static_cast<float>(m_lastWinH));

            float vpX = (camMinX / TileMap::TILE_SIZE) * pixelSize;
            float vpY = (camMinY / TileMap::TILE_SIZE) * pixelSize;
            float vpW = ((camMaxX - camMinX) / TileMap::TILE_SIZE) * pixelSize;
            float vpH = ((camMaxY - camMinY) / TileMap::TILE_SIZE) * pixelSize;

            ImVec2 vp0(canvasPos.x + vpX, canvasPos.y + vpY);
            ImVec2 vp1(vp0.x + vpW, vp0.y + vpH);
            drawList->AddRect(vp0, vp1, IM_COL32(255, 255, 255, 255), 0.0f, 0, 1.5f);

            ImGui::Dummy(ImVec2(static_cast<float>(mapW * pixelSize), static_cast<float>(mapH * pixelSize)));
            ImGui::End();
        }

        std::unique_ptr<Camera2D> m_camera;
        std::unique_ptr<TileMap> m_tileMap;
        std::vector<ECS::MovableObject> m_movableObjects;
        std::vector<PawnState> m_pawns;
        bool m_texturesLoaded = false;
        bool m_isDragging = false;
        int m_selectedIndex = -1;
        int m_lastWinW = 1280;
        int m_lastWinH = 720;
        bool m_rightDragActive = false;
        float m_lastRightDragX = 0;
        float m_lastRightDragY = 0;
        float m_lastMouseX = 0;
        float m_lastMouseY = 0;
        BuildTool m_currentTool = BuildTool::Select;
        int m_hoverTileX = -1;
        int m_hoverTileY = -1;
    };

    class PausedState : public GameState
    {
    public:
        GameStateType GetType() const override { return GameStateType::Paused; }

        void Enter() override
        {
            Logger::Get().Info("Game Paused");
        }

        void Exit() override
        {
            Logger::Get().Info("Game Resumed");
        }

        void Update(float deltaTime) override
        {
            (void)deltaTime;
        }

        void Render(SDL_Renderer* renderer) override
        {
            (void)renderer;

            ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar
                | ImGuiWindowFlags_NoResize
                | ImGuiWindowFlags_NoMove
                | ImGuiWindowFlags_NoCollapse;

            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImGui::GetMainViewport()->Size);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.6f));

            ImGui::Begin("PauseOverlay", nullptr, flags);

            float contentWidth = ImGui::GetContentRegionAvail().x;
            float windowHeight = ImGui::GetWindowHeight();
            float titleWidth = ImGui::CalcTextSize("PAUSED").x;
            ImGui::SetCursorPosX((contentWidth - titleWidth) * 0.5f);
            ImGui::SetCursorPosY(windowHeight * 0.3f);
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.9f), "PAUSED");

            float buttonWidth = 200.0f;
            ImGui::SetCursorPosX((contentWidth - buttonWidth) * 0.5f);
            ImGui::SetCursorPosY(windowHeight * 0.3f + 50);
            if (ImGui::Button("Resume", ImVec2(buttonWidth, 40)))
            {
                GameStateManager::Get().Pop();
            }

            ImGui::SetCursorPosX((contentWidth - buttonWidth) * 0.5f);
            if (ImGui::Button("Main Menu", ImVec2(buttonWidth, 40)))
            {
                GameStateManager::Get().Clear();
                GameStateManager::Get().Push(GameStateType::MainMenu);
            }

            ImGui::End();
            ImGui::PopStyleColor();
        }
    };

    GameStateManager& GameStateManager::Get()
    {
        static GameStateManager instance;
        return instance;
    }

    void GameStateManager::Push(GameStateType type)
    {
        auto newState = CreateState(type);
        if (!newState)
        {
            Logger::Get().Error("Failed to create game state");
            return;
        }

        if (!m_stack.empty())
        {
            m_stack.back()->Exit();
        }

        m_stack.push_back(std::move(newState));
        m_stack.back()->Enter();

        Logger::Get().Info("Pushed state to stack");
    }

    void GameStateManager::Pop()
    {
        if (m_stack.empty())
            return;

        m_stack.back()->Exit();
        m_stack.pop_back();

        if (!m_stack.empty())
        {
            m_stack.back()->Enter();
        }

        Logger::Get().Info("Popped state from stack");
    }

    void GameStateManager::Clear()
    {
        while (!m_stack.empty())
        {
            m_stack.back()->Exit();
            m_stack.pop_back();
        }
    }

    GameState* GameStateManager::CurrentState()
    {
        if (m_stack.empty())
            return nullptr;
        return m_stack.back().get();
    }

    bool GameStateManager::IsEmpty() const
    {
        return m_stack.empty();
    }

    bool GameStateManager::IsStateActive(GameStateType type) const
    {
        if (m_stack.empty())
            return false;

        return m_stack.back()->GetType() == type;
    }

    void GameStateManager::Update(float deltaTime)
    {
        if (!m_stack.empty())
        {
            m_stack.back()->Update(deltaTime);
        }
    }

    void GameStateManager::Render(SDL_Renderer* renderer)
    {
        if (!m_stack.empty())
        {
            m_stack.back()->Render(renderer);
        }
    }

    void GameStateManager::OnNewGame()
    {
        Logger::Get().Info("[MainMenu] New Game requested - placeholder");
        Clear();
        Push(GameStateType::Playing);
    }

    void GameStateManager::OnLoadGame()
    {
        Logger::Get().Info("[MainMenu] Load Game requested - placeholder");
    }

    void GameStateManager::OnQuit()
    {
        Logger::Get().Info("[MainMenu] Quit requested - placeholder");
        SDL_Event quitEvent;
        quitEvent.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quitEvent);
    }

    std::unique_ptr<GameState> GameStateManager::CreateState(GameStateType type)
    {
        switch (type)
        {
        case GameStateType::MainMenu:
            return std::make_unique<MainMenuState>();
        case GameStateType::Playing:
            return std::make_unique<PlayingState>();
        case GameStateType::Paused:
            return std::make_unique<PausedState>();
        default:
            Logger::Get().Error("Unknown GameStateType");
            return nullptr;
        }
    }

    SaveData GameState::BuildSaveData() const
    {
        return SaveData();
    }
}
