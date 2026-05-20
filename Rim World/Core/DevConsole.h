#pragma once

#include <imgui.h>
#include <string>
#include <string_view>
#include <vector>

namespace Core
{
    class DevConsole
    {
    public:
        DevConsole();

        void Initialize();
        void Shutdown();

        bool Update();

        void Log(std::string_view message);

        bool IsOpen() const;
        void Toggle();

    private:
        void RenderDockSpace();
        void RenderCommandInput();
        void RenderLogWindow();
        void RenderStatsWindow();

        void ProcessCommand(std::string_view command);

        bool m_isOpen;
        char m_inputBuffer[256];

        struct ConsoleLogEntry
        {
            std::string Message;
        };

        std::vector<ConsoleLogEntry> m_logEntries;
        bool m_autoScroll;
        int m_fps;
        float m_fpsAccumulator;
        int m_frameCount;
    };
}
