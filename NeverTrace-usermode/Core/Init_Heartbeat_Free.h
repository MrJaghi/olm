#pragma once
#define _CRT_SECURE_NO_WARNINGS

// [FREE VERSION] Simplified Init Header - No server authentication required
// Only uses offsets from GitHub, no license key or auth needed

#include <windows.h>
#include <thread>
#include <atomic>
#include <fstream>
#include <tchar.h>
#include <shellapi.h>
#include <cstdlib>
#include <chrono>
#include <psapi.h>
#include <stdexcept>
#include <wincrypt.h>
#include <tlhelp32.h>
#include <filesystem>
#include "../Helpers/Logger.h"
#include "MemoryMgr.h"
#include "network_stub.h"

namespace Init
{
    using namespace std;

    class Verify
    {
    public:
        // Check if the Windows version is higher than 7
        static bool CheckWindowVersion() {
            OSVERSIONINFOEX osvi;
            ZeroMemory(&osvi, sizeof(OSVERSIONINFOEX));
            osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEX);
            osvi.dwMajorVersion = 6;
            osvi.dwMinorVersion = 1;

            ULONGLONG conditionMask = VerSetConditionMask(0, VER_MAJORVERSION, VER_GREATER_EQUAL);
            conditionMask = VerSetConditionMask(conditionMask, VER_MINORVERSION, VER_GREATER_EQUAL);

            if (VerifyVersionInfo(&osvi, VER_MAJORVERSION | VER_MINORVERSION, conditionMask))
            {
                return true;
            }
            return false;
        }

        static bool CheckCheatVersion()
        {
            // [FREE VERSION] Version check disabled - use offsets from GitHub only
            return true;
        }

        static int ExecuteMapper(bool secureMode, bool legacyImg, bool forceprefs, DWORD regPid = 0, uintptr_t regAddr = 0)
        {
            STARTUPINFOW si = { sizeof(STARTUPINFOW) };
            PROCESS_INFORMATION pi = {};

            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_SHOW;

            std::wstring cmdLine = L"NeverTrace-kernel.exe" 
                + std::wstring(secureMode ? L" --securemode" : L"")
                + std::wstring(legacyImg ? L" --legacyimg" : L"")
                + std::wstring(forceprefs ? L" --forceprefs" : L"");
            wchar_t buf[96] = {0};
            if (regPid != 0 && regAddr != 0) {
                swprintf_s(buf, L" --reg-pid %u --reg-addr 0x%llX", regPid, (unsigned long long)regAddr);
                cmdLine += buf;
            }
            
            // --- بخش اصلاح شده ---
            BOOL success = CreateProcessW(
                nullptr,            // lpApplicationName
                &cmdLine[0],        // lpCommandLine
                nullptr,            // lpProcessAttributes
                nullptr,            // lpThreadAttributes
                FALSE,              // bInheritHandles
                CREATE_NEW_CONSOLE, // dwCreationFlags
                nullptr,            // lpEnvironment
                nullptr,            // lpCurrentDirectory (این مورد جا افتاده بود)
                &si,                // lpStartupInfo
                &pi                 // lpProcessInformation
            );
            // ---------------------

            int result = -1;
            if (success)
            {
                WaitForSingleObject(pi.hProcess, INFINITE);

                DWORD exitCode;
                GetExitCodeProcess(pi.hProcess, &exitCode);
                result = static_cast<int>(exitCode);

                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }

            return result;
        }
        static bool IsProcessRunning(const wchar_t* name)
        {
            HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snap == INVALID_HANDLE_VALUE) return false;
            PROCESSENTRY32W pe = {}; pe.dwSize = sizeof(pe);
            bool found = false;
            if (Process32FirstW(snap, &pe)) {
                do {
                    if (_wcsicmp(pe.szExeFile, name) == 0) { found = true; break; }
                } while (Process32NextW(snap, &pe));
            }
            CloseHandle(snap);
            return found;
        }
        static bool CheckAntiCheatClosed()
        {
            std::vector<std::wstring> names = {
                L"FaceitClient.exe",
                L"FACEIT.exe",
                L"EasyAntiCheat.exe",
                L"EAAntiCheat.exe",
                L"EAAntiCheatLauncher.exe",
                L"BEService.exe",
                L"RiotClientServices.exe",
                L"vgk.exe"
            };
            std::vector<std::string> active;
            for (auto& n : names) if (IsProcessRunning(n.c_str())) active.push_back(std::string(n.begin(), n.end()));
            if (!active.empty())
            {
                std::string msg = "Anti-cheat detected: ";
                for (size_t i = 0; i < active.size(); ++i) { if (i) msg += ", "; msg += active[i]; }
                msg += "\nClose them before running.";
                MessageBoxA(NULL, msg.c_str(), "NeverTrace", MB_OK | MB_ICONWARNING);
                return false;
            }
            return true;
        }
    };

    class Client
    {
    public:
        static void Exit()
        {
            exit(0);
        }
    };

    class Heartbeat
    {
    public:
        // [FREE VERSION] No license check, no heartbeat to server
        // Just a simple notification that free version is active
        static void StartGuard()
        {
            Log::Info("[FREE VERSION] Server authentication disabled");
            Log::Info("Enjoy your free NeverTrace experience!");
            
            // Driver watchdog is started separately in main.cpp
        }
    };

    class DriverWatchdog
    {
    public:
        static void Start()
        {
            static std::atomic<bool> running{ false };
            if (running.exchange(true)) return;
            std::thread([&]() {
                typedef NTSTATUS(WINAPI* NtSetInformationThread_t)(HANDLE, ULONG, PVOID, ULONG);
                auto NtSetInformationThread = (NtSetInformationThread_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtSetInformationThread");
                if (NtSetInformationThread) NtSetInformationThread(GetCurrentThread(), 0x11, NULL, 0);
                for (;;)
                {
                    if (!memoryManager.IsDriverResponsive())
                    {
                        Log::Error("Kernel driver not responsive");
                        Init::Client::Exit();
                    }
                    Sleep(2000);
                }
            }).detach();
        }
    };
}
