#pragma once

#include "GameState.h"
#include "TimeSystem.h"
#include "DevConsole.h"
#include "Logger.h"
#include "ECS/WorldManager.h"

#include <SDL3/SDL.h>
#include <memory>

namespace Core
{
    class Engine
    {
    public:
        Engine();
        ~Engine();

        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;
        Engine(Engine&&) = delete;
        Engine& operator=(Engine&&) = delete;

        int Run();

    private:
        bool InitializeSDL();
        bool InitializeImGui();
        void ShutdownImGui();
        void ProcessEvents();
        void Update();
        void Render();

        SDL_Window* m_window;
        SDL_Renderer* m_renderer;

        DevConsole m_devConsole;

        bool m_isRunning;

        static constexpr int WINDOW_WIDTH = 1280;
        static constexpr int WINDOW_HEIGHT = 720;
        static constexpr const char* WINDOW_TITLE = "RimWorld Engine";
    };
}
