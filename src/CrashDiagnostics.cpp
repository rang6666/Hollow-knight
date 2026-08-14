#include "CrashDiagnostics.h"

#include <Windows.h>
#include <DbgHelp.h>

#include <atomic>
#include <cwchar>

#pragma comment(lib, "Dbghelp.lib")

namespace radiance
{
    namespace
    {
        std::atomic<int> currentPhase{ 0 };
        std::atomic<int> currentAttack{ -1 };

        LONG WINAPI WriteCrashReport(EXCEPTION_POINTERS* exception)
        {
            wchar_t report[1024]{};
            SYSTEMTIME time{};
            GetLocalTime(&time);
            const DWORD code = exception && exception->ExceptionRecord ?
                exception->ExceptionRecord->ExceptionCode : 0;
            const void* address = exception && exception->ExceptionRecord ?
                exception->ExceptionRecord->ExceptionAddress : nullptr;
            const int length = swprintf_s(report,
                L"RadianceBossDemo crash\r\n"
                L"time=%04u-%02u-%02u %02u:%02u:%02u\r\n"
                L"exception=0x%08lX\r\naddress=%p\r\n"
                L"phase=%d\r\nlast_attack=%d\r\nprocess=%lu\r\nthread=%lu\r\n",
                time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond,
                code, address, currentPhase.load(), currentAttack.load(),
                GetCurrentProcessId(), GetCurrentThreadId());
            HANDLE textFile = CreateFileW(L"RadianceBossDemo_crash.txt", GENERIC_WRITE,
                FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (textFile != INVALID_HANDLE_VALUE)
            {
                DWORD written = 0;
                WriteFile(textFile, report, static_cast<DWORD>(length * sizeof(wchar_t)), &written, nullptr);
                CloseHandle(textFile);
            }

            HANDLE dumpFile = CreateFileW(L"RadianceBossDemo_crash.dmp", GENERIC_WRITE,
                FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (dumpFile != INVALID_HANDLE_VALUE)
            {
                MINIDUMP_EXCEPTION_INFORMATION information{};
                information.ThreadId = GetCurrentThreadId();
                information.ExceptionPointers = exception;
                information.ClientPointers = FALSE;
                MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dumpFile,
                    MiniDumpNormal, exception ? &information : nullptr, nullptr, nullptr);
                CloseHandle(dumpFile);
            }
            return EXCEPTION_EXECUTE_HANDLER;
        }
    }

    void CrashDiagnostics::Install()
    {
        SetUnhandledExceptionFilter(WriteCrashReport);
    }

    void CrashDiagnostics::SetBattleContext(int phase, int attack)
    {
        currentPhase.store(phase);
        currentAttack.store(attack);
    }
}
