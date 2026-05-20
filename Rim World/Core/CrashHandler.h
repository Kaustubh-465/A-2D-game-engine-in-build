#pragma once

#include <string>

namespace Core
{
    class CrashHandler
    {
    public:
        static void Initialize();
        static void Shutdown();

    private:
        static long __stdcall ExceptionFilter(struct _EXCEPTION_POINTERS* exceptionInfo);
        static std::string ExceptionCodeToString(unsigned long code);
        static std::string GetTimestamp();
    };
}
