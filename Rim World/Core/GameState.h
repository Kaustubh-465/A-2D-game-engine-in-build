#pragma once

#include "SaveSystem.h"
#include <memory>
#include <string_view>
#include <vector>

struct SDL_Renderer;

namespace Core
{

    enum class GameStateType
    {
        MainMenu,
        Playing,
        Paused
    };

    class GameState
    {
    public:
        virtual ~GameState() = default;

        virtual GameStateType GetType() const = 0;

        virtual void Enter() {}
        virtual void Exit() {}
        virtual void Update(float deltaTime) = 0;
        virtual void Render(SDL_Renderer* renderer) = 0;
        virtual void HandleMouseDown(int button, float screenX, float screenY) { (void)button; (void)screenX; (void)screenY; }
        virtual void HandleMouseUp(int button) { (void)button; }
        virtual void HandleMouseMove(float screenX, float screenY) { (void)screenX; (void)screenY; }

        virtual SaveData BuildSaveData() const;
        virtual void LoadSaveData(const SaveData& data) { (void)data; }
    };

    class GameStateManager
    {
    public:
        static GameStateManager& Get();

        void Push(GameStateType type);
        void Pop();
        void Clear();

        GameState* CurrentState();
        bool IsEmpty() const;
        bool IsStateActive(GameStateType type) const;

        void Update(float deltaTime);
        void Render(SDL_Renderer* renderer);

        void OnNewGame();
        void OnLoadGame();
        void OnQuit();

    private:
        GameStateManager() = default;

        std::unique_ptr<GameState> CreateState(GameStateType type);

        std::vector<std::unique_ptr<GameState>> m_stack;
    };
}
