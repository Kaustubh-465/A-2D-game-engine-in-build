#include "Engine.h"
#include "CrashHandler.h"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <SDL3_image/SDL_image.h>

namespace Core
{
    Engine::Engine()
        : m_window(nullptr)
        , m_renderer(nullptr)
        , m_isRunning(false)
    {
    }

    Engine::~Engine()
    {
        ShutdownImGui();
    }

    int Engine::Run()
    {
        CrashHandler::Initialize();

        if (!InitializeSDL())
        {
            Logger::Get().Error("SDL initialization failed");
            return -1;
        }

        if (!InitializeImGui())
        {
            Logger::Get().Error("ImGui initialization failed");
            ShutdownImGui();
            return -1;
        }

        Logger::Get().Info("Engine initialized successfully");

        GameStateManager::Get().Push(GameStateType::MainMenu);

        m_isRunning = true;

        while (m_isRunning)
        {
            ProcessEvents();
            Update();
            Render();
        }

        GameStateManager::Get().Clear();

        Logger::Get().Info("Engine shutting down");

        ShutdownImGui();
        CrashHandler::Shutdown();

        return 0;
    }

    bool Engine::InitializeSDL()
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            Logger::Get().Error(std::string("SDL_Init failed: ") + SDL_GetError());
            return false;
        }

        m_window = SDL_CreateWindow(WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
        if (!m_window)
        {
            Logger::Get().Error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
            return false;
        }

        m_renderer = SDL_CreateRenderer(m_window, nullptr);
        if (!m_renderer)
        {
            Logger::Get().Error(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
            return false;
        }

        Logger::Get().Info("SDL3 + SDL3_image initialized - Window: " +
            std::to_string(WINDOW_WIDTH) + "x" + std::to_string(WINDOW_HEIGHT));

        return true;
    }

    bool Engine::InitializeImGui()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        if (!ImGui_ImplSDL3_InitForSDLRenderer(m_window, m_renderer))
        {
            Logger::Get().Error("ImGui SDL3 backend init failed");
            return false;
        }

        if (!ImGui_ImplSDLRenderer3_Init(m_renderer))
        {
            Logger::Get().Error("ImGui SDLRenderer3 backend init failed");
            return false;
        }

        m_devConsole.Initialize();

        Logger::Get().Info("Dear ImGui initialized with SDL3 backends");

        return true;
    }

    void Engine::ShutdownImGui()
    {
        m_devConsole.Shutdown();

        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();

        if (m_renderer)
        {
            SDL_DestroyRenderer(m_renderer);
            m_renderer = nullptr;
        }

        if (m_window)
        {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }

        SDL_Quit();
    }

    void Engine::ProcessEvents()
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);

            if (event.type == SDL_EVENT_QUIT)
            {
                m_isRunning = false;
            }

            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(m_window))
            {
                m_isRunning = false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_GRAVE)
            {
                m_devConsole.Toggle();
            }

            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE)
            {
                if (m_devConsole.IsOpen())
                {
                    // Let ImGui handle escape when console is open
                }
                else if (GameStateManager::Get().IsStateActive(GameStateType::Paused))
                {
                    GameStateManager::Get().Pop();
                }
                else if (GameStateManager::Get().IsStateActive(GameStateType::Playing))
                {
                    GameStateManager::Get().Push(GameStateType::Paused);
                }
                else if (GameStateManager::Get().IsStateActive(GameStateType::MainMenu))
                {
                    GameStateManager::Get().OnQuit();
                }
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            {
                if (m_devConsole.IsOpen())
                    continue;

                auto* state = GameStateManager::Get().CurrentState();
                if (state)
                {
                    state->HandleMouseDown(
                        event.button.button,
                        static_cast<float>(event.button.x),
                        static_cast<float>(event.button.y));
                }
            }

            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP)
            {
                if (m_devConsole.IsOpen())
                    continue;

                auto* state = GameStateManager::Get().CurrentState();
                if (state)
                {
                    state->HandleMouseUp(event.button.button);
                }
            }

            if (event.type == SDL_EVENT_MOUSE_MOTION)
            {
                if (m_devConsole.IsOpen())
                    continue;

                auto* state = GameStateManager::Get().CurrentState();
                if (state)
                {
                    state->HandleMouseMove(
                        static_cast<float>(event.motion.x),
                        static_cast<float>(event.motion.y));
                }
            }
        }
    }

    void Engine::Update()
    {
        if (!m_devConsole.IsOpen())
        {
            TimeSystem::Get().Update();

            float dt = TimeSystem::Get().GetDeltaTime();

            GameStateManager::Get().Update(dt);
            ECS::WorldManager::Get().Update(dt);
        }
    }

    void Engine::Render()
    {
        SDL_SetRenderDrawColor(m_renderer, 25, 25, 30, 255);
        SDL_RenderClear(m_renderer);

        ImGui_ImplSDL3_NewFrame();
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui::NewFrame();

        GameStateManager::Get().Render(m_renderer);

        if (m_devConsole.IsOpen())
        {
            m_devConsole.Update();
        }

        ImGui::Render();
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), m_renderer);

        SDL_RenderPresent(m_renderer);
    }
}
