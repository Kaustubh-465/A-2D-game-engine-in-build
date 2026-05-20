#include "CrashHandler.h"
#include "Logger.h"

#include <windows.h>
#include <dbghelp.h>
#include <ctime>
#include <fstream>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "dbghelp.lib")

namespace Core
{
    static const char* CRASH_LOG_PATH = "crash_report.log";

    void CrashHandler::Initialize()
    {
        SetUnhandledExceptionFilter(ExceptionFilter);
    }

    void CrashHandler::Shutdown()
    {
        SetUnhandledExceptionFilter(nullptr);
    }

    std::string CrashHandler::GetTimestamp()
    {
        std::time_t now = std::time(nullptr);
        std::tm local;
        localtime_s(&local, &now);

        std::ostringstream oss;
        oss << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    std::string CrashHandler::ExceptionCodeToString(unsigned long code)
    {
        switch (code)
        {
        case EXCEPTION_ACCESS_VIOLATION:          return "ACCESS_VIOLATION (0xC0000005)";
        case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:     return "ARRAY_BOUNDS_EXCEEDED (0xC000008C)";
        case EXCEPTION_BREAKPOINT:                return "BREAKPOINT (0x80000003)";
        case EXCEPTION_DATATYPE_MISALIGNMENT:     return "DATATYPE_MISALIGNMENT (0x80000002)";
        case EXCEPTION_FLT_DENORMAL_OPERAND:      return "FLT_DENORMAL_OPERAND (0xC000008D)";
        case EXCEPTION_FLT_DIVIDE_BY_ZERO:        return "FLT_DIVIDE_BY_ZERO (0xC000008E)";
        case EXCEPTION_FLT_OVERFLOW:              return "FLT_OVERFLOW (0xC0000091)";
        case EXCEPTION_FLT_STACK_CHECK:           return "FLT_STACK_CHECK (0xC0000092)";
        case EXCEPTION_FLT_UNDERFLOW:             return "FLT_UNDERFLOW (0xC0000093)";
        case EXCEPTION_ILLEGAL_INSTRUCTION:       return "ILLEGAL_INSTRUCTION (0xC000001D)";
        case EXCEPTION_IN_PAGE_ERROR:             return "IN_PAGE_ERROR (0xC0000006)";
        case EXCEPTION_INT_DIVIDE_BY_ZERO:        return "INT_DIVIDE_BY_ZERO (0xC0000094)";
        case EXCEPTION_INT_OVERFLOW:              return "INT_OVERFLOW (0xC0000095)";
        case EXCEPTION_INVALID_DISPOSITION:       return "INVALID_DISPOSITION (0xC0000026)";
        case EXCEPTION_NONCONTINUABLE_EXCEPTION:  return "NONCONTINUABLE_EXCEPTION (0xC0000025)";
        case EXCEPTION_PRIV_INSTRUCTION:          return "PRIV_INSTRUCTION (0xC0000096)";
        case EXCEPTION_SINGLE_STEP:               return "SINGLE_STEP (0x80000004)";
        case EXCEPTION_STACK_OVERFLOW:            return "STACK_OVERFLOW (0xC00000FD)";
        default:
        {
            std::ostringstream oss;
            oss << "UNKNOWN (0x" << std::hex << std::uppercase << code << ")";
            return oss.str();
        }
        }
    }

    long __stdcall CrashHandler::ExceptionFilter(struct _EXCEPTION_POINTERS* exceptionInfo)
    {
        EXCEPTION_RECORD* record = exceptionInfo->ExceptionRecord;
        CONTEXT* context = exceptionInfo->ContextRecord;

        std::ostringstream report;
        report << "========================================\n";
        report << "CRASH REPORT - " << GetTimestamp() << "\n";
        report << "========================================\n\n";

        report << "Exception: " << ExceptionCodeToString(record->ExceptionCode) << "\n";
        report << "Address:   0x" << std::hex << std::uppercase << record->ExceptionAddress << std::dec << "\n\n";

        report << "--- Register State ---\n";
#ifdef _M_X64
        report << "RIP: 0x" << std::hex << std::uppercase << context->Rip << std::dec << "\n";
        report << "RAX: 0x" << std::hex << std::uppercase << context->Rax << std::dec << "\n";
        report << "RBX: 0x" << std::hex << std::uppercase << context->Rbx << std::dec << "\n";
        report << "RCX: 0x" << std::hex << std::uppercase << context->Rcx << std::dec << "\n";
        report << "RDX: 0x" << std::hex << std::uppercase << context->Rdx << std::dec << "\n";
        report << "RSP: 0x" << std::hex << std::uppercase << context->Rsp << std::dec << "\n";
        report << "RBP: 0x" << std::hex << std::uppercase << context->Rbp << std::dec << "\n";
        report << "RSI: 0x" << std::hex << std::uppercase << context->Rsi << std::dec << "\n";
        report << "RDI: 0x" << std::hex << std::uppercase << context->Rdi << std::dec << "\n";
#else
        report << "EIP: 0x" << std::hex << std::uppercase << context->Eip << std::dec << "\n";
        report << "EAX: 0x" << std::hex << std::uppercase << context->Eax << std::dec << "\n";
        report << "EBX: 0x" << std::hex << std::uppercase << context->Ebx << std::dec << "\n";
        report << "ECX: 0x" << std::hex << std::uppercase << context->Ecx << std::dec << "\n";
        report << "EDX: 0x" << std::hex << std::uppercase << context->Edx << std::dec << "\n";
        report << "ESP: 0x" << std::hex << std::uppercase << context->Esp << std::dec << "\n";
        report << "EBP: 0x" << std::hex << std::uppercase << context->Ebp << std::dec << "\n";
#endif
        report << "\n";

        if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
        {
            report << "--- Access Violation Details ---\n";
            report << "Operation: " << (record->ExceptionInformation[0] == 0 ? "READ" : "WRITE") << "\n";
            report << "Fault Address: 0x" << std::hex << std::uppercase << record->ExceptionInformation[1] << std::dec << "\n\n";
        }

        report << "--- Stack Trace ---\n";

        HANDLE process = GetCurrentProcess();
        HANDLE thread = GetCurrentThread();

        SymInitialize(process, nullptr, TRUE);
        SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);

        STACKFRAME64 stackFrame = {};
#ifdef _M_X64
        stackFrame.AddrPC.Offset = context->Rip;
        stackFrame.AddrPC.Mode = AddrModeFlat;
        stackFrame.AddrFrame.Offset = context->Rbp;
        stackFrame.AddrFrame.Mode = AddrModeFlat;
        stackFrame.AddrStack.Offset = context->Rsp;
        stackFrame.AddrStack.Mode = AddrModeFlat;
#else
        stackFrame.AddrPC.Offset = context->Eip;
        stackFrame.AddrPC.Mode = AddrModeFlat;
        stackFrame.AddrFrame.Offset = context->Ebp;
        stackFrame.AddrFrame.Mode = AddrModeFlat;
        stackFrame.AddrStack.Offset = context->Esp;
        stackFrame.AddrStack.Mode = AddrModeFlat;
#endif

        IMAGEHLP_SYMBOL64* symbol = (IMAGEHLP_SYMBOL64*)malloc(sizeof(IMAGEHLP_SYMBOL64) + 1024);
        symbol->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL64);
        symbol->MaxNameLength = 1024;

        IMAGEHLP_LINE64 line = {};
        line.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

        for (int frame = 0; frame < 32; frame++)
        {
            if (!StackWalk64(
#ifdef _M_X64
                IMAGE_FILE_MACHINE_AMD64,
#else
                IMAGE_FILE_MACHINE_I386,
#endif
                process, thread, &stackFrame, context,
                nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr))
            {
                break;
            }

            if (stackFrame.AddrPC.Offset == 0)
                break;

            DWORD64 displacement = 0;
            if (SymGetSymFromAddr64(process, stackFrame.AddrPC.Offset, &displacement, symbol))
            {
                DWORD lineDisp = 0;
                if (SymGetLineFromAddr64(process, stackFrame.AddrPC.Offset, &lineDisp, &line))
                {
                    report << "  #" << frame << " " << symbol->Name
                           << " at " << line.FileName << ":" << line.LineNumber << "\n";
                }
                else
                {
                    report << "  #" << frame << " " << symbol->Name << "\n";
                }
            }
            else
            {
                report << "  #" << frame << " 0x" << std::hex << std::uppercase << stackFrame.AddrPC.Offset << std::dec << "\n";
            }
        }

        free(symbol);
        SymCleanup(process);

        report << "\n========================================\n";

        std::string reportStr = report.str();

        std::ofstream file(CRASH_LOG_PATH, std::ios::app);
        if (file.is_open())
        {
            file << reportStr;
            file.close();
        }

        Logger::Get().Error("CRASH: " + ExceptionCodeToString(record->ExceptionCode));
        Logger::Get().Error("See " + std::string(CRASH_LOG_PATH) + " for full report");

        MessageBoxA(nullptr,
            ("A crash occurred. See " + std::string(CRASH_LOG_PATH) + " for details.").c_str(),
            "Rimmed World - Crash Report",
            MB_OK | MB_ICONERROR);

        return EXCEPTION_EXECUTE_HANDLER;
    }
}
