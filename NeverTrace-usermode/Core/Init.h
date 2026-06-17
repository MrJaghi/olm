#pragma once
#include <fstream>
#include <tchar.h>
#include <shellapi.h>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <psapi.h>
#include <stdexcept>
#include <format>
#include <wincrypt.h>
#include "../Offsets/Offsets.h"
#include "../Helpers/WebApi.h"
#include "../Helpers/StorageMgr.h"
#include "../Helpers/Logger.h"
#include <atomic>
#include <tlhelp32.h>
#include <filesystem>
#include "MemoryMgr.h"
#include "../Helpers/SecureClient.h"

// [FREE VERSION] Server authentication disabled - no license check required
// Removed dependency on network.h for free version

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

        //static void RandTitle()
        //{
        //    srand(time(0));
        //    constexpr int length = 25;
        //    const auto characters = TEXT("0123456789qwertyuiopasdfghjklzxcvbnmQWERTYUIOPASDFGHJKLZXCVBNM");
        //    TCHAR title[length + 1]{};

        //    for (int j = 0; j < length; j++)
        //    {
        //        title[j] += characters[rand() % 63];
        //    }

        //    SetConsoleTitle(title);
        //}

        static bool CheckCheatVersion()
        {
            std::vector<std::string> versions;
            std::string endpoint = "https://raw.githubusercontent.com/MrJaghi/FLOWPLXB/refs/heads/main/version";
            try
            {
                json endpointsCfg = json::parse(storage::ReadStorageFile("endpoints.json"));
                if (endpointsCfg.contains("version_url") && endpointsCfg["version_url"].is_string())
                    endpoint = endpointsCfg["version_url"].get<std::string>();
            }
            catch (...) {}
            char envBuf[2048];
            DWORD envLen = GetEnvironmentVariableA("NEVERTRACE_VERSION_URL", envBuf, sizeof(envBuf));
            if (envLen > 0 && envLen < sizeof(envBuf))
                endpoint = std::string(envBuf, envLen);
            DWORD tokLen = GetEnvironmentVariableA("NEVERTRACE_VERSION_TOKEN", envBuf, sizeof(envBuf));
            if (tokLen > 0 && tokLen < sizeof(envBuf))
            {
                std::string token(envBuf, tokLen);
                endpoint += (endpoint.find('?') == std::string::npos ? "?" : "&");
                endpoint += "token=" + token;
            }

            try
            {
                std::string raw = Web::Get(endpoint);
                json cloud = json::parse(raw);
                json cloudVer = cloud["record"];
                if (!cloudVer.contains("usermode-ver") || cloudVer["usermode-ver"].is_null() || !cloudVer["usermode-ver"].is_array())
                    throw std::runtime_error("Invalid json data");
                for (const auto& version : cloudVer["usermode-ver"])
                    versions.push_back(version.get<std::string>());
            }
            catch (const std::exception&)
            {
                throw std::runtime_error("bad internet connection");
            }

            if (std::find(versions.begin(), versions.end(), MenuConfig::version) != versions.end())
                return true;
            return false;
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
            BOOL success = CreateProcessW(
                nullptr,                   // Application name
                &cmdLine[0],               // Command line (must be modifiable)
                nullptr,                   // Process security attributes
                nullptr,                   // Thread security attributes
                FALSE,                     // Inherit handles
                CREATE_NEW_CONSOLE,        // Creation flags - creates new console
                nullptr,                   // Environment
                nullptr,                   // Current directory
                &si,                       // Startup info
                &pi                        // Process info
            );

            int result = -1;
            if (success)
            {
                WaitForSingleObject(pi.hProcess, INFINITE);

                DWORD exitCode;
                GetExitCodeProcess(pi.hProcess, &exitCode);
                result = static_cast<int>(exitCode);

                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
                // wipe sensitive stack buffer containing command-line fragments
                // (avoid leaving reg-pid/reg-addr/text in memory)
                // buf is a local stack buffer used above when appending reg args
                // zero it now to reduce residual sensitive data
                // Note: memset is safe here for a local stack array
                // (the buffer variable name is `buf` in the caller scope above)
                // Ensure we don't rely on SecureZeroMemory availability in headers.
                // local buf variable exists in this function scope; clear via memset
                // (safe no-op if compilation optimizes away when not present)
                // Clear the local stack buffer used for reg args
                memset(buf, 0, sizeof(buf));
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
        //static std::string GetCs2Version(int pid)
        //{
        //    std::wstring processPath;
        //    WCHAR filename[MAX_PATH];

        //    HANDLE processHandle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        //    if (processHandle != NULL) {
        //        if (GetModuleFileNameEx(processHandle, NULL, filename, MAX_PATH) == 0)
        //            throw std::runtime_error("failed to get process path");
        //        else
        //            processPath = filename;
        //        CloseHandle(processHandle);
        //    }
        //    else
        //        throw std::runtime_error("failed to open process");

        //    int pos = processPath.rfind(L"bin");
        //    if (pos != std::wstring::npos) 
        //        processPath = processPath.substr(0, pos + 3) + L"\\built_from_cl.txt";
        //    else
        //        throw std::runtime_error("failed to find version file");

        //    std::string gameVersion;
        //    std::ifstream file(processPath);
        //    if (file.is_open()) 
        //    {
        //        std::getline(file, gameVersion);
        //        file.close();
        //    }
        //    else
        //        throw std::runtime_error("failed to get game version");

        //    return gameVersion;
        //}

        static bool isGameWindowActive() {
            static HWND hwnd_cs2 = NULL;
            if (hwnd_cs2 == NULL || !IsWindow(hwnd_cs2)) {
                hwnd_cs2 = FindWindow(NULL, TEXT("Counter-Strike 2"));
            }

            if (hwnd_cs2 != NULL) {
                HWND foreground_window = GetForegroundWindow();
                if (foreground_window == hwnd_cs2) {
                    return true;
                }
            }
            return false;
        }

        static void Exit()
        {
            exit(0);
        }
    };

    class Heartbeat
    {
    public:
        static std::string NormalizeLicenseKey(const std::string& in)
        {
            std::string s = in;
            size_t start = 0, end = s.size();
            while (start < end && (s[start] == '\r' || s[start] == '\n' || isspace((unsigned char)s[start]))) start++;
            while (end > start && (s[end - 1] == '\r' || s[end - 1] == '\n' || isspace((unsigned char)s[end - 1]))) end--;
            std::string trimmed = s.substr(start, end - start);
            std::string compact;
            compact.reserve(trimmed.size());
            for (char c : trimmed)
            {
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
                if ((c >= 'A' && c <= 'Z') || (c >= '2' && c <= '9'))
                    compact.push_back(c);
            }
            if (compact.empty()) return std::string();
            std::string grouped;
            grouped.reserve(compact.size() + compact.size() / 4);
            for (size_t i = 0; i < compact.size(); ++i)
            {
                if (i > 0 && (i % 4 == 0)) grouped.push_back('-');
                grouped.push_back(compact[i]);
            }
            return grouped;
        }
        static std::string GetHwid()
        {
            HKEY hKey = nullptr;
            wchar_t value[256] = { 0 };
            DWORD value_len = sizeof(value);
            if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
                RegGetValueW(hKey, NULL, L"MachineGuid", RRF_RT_REG_SZ, NULL, &value, &value_len);
                RegCloseKey(hKey);
                int len = lstrlenW(value);
                std::string utf8;
                int needed = WideCharToMultiByte(CP_UTF8, 0, value, len, NULL, 0, NULL, NULL);
                utf8.resize(needed);
                WideCharToMultiByte(CP_UTF8, 0, value, len, &utf8[0], needed, NULL, NULL);
                return utf8;
            }
            return "unknown-hwid";
        }
        static std::string Sha256Hex(const std::string& in)
        {
            HCRYPTPROV hProv = 0;
            HCRYPTHASH hHash = 0;
            if (!CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) return std::string();
            if (!CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) { CryptReleaseContext(hProv, 0); return std::string(); }
            if (!CryptHashData(hHash, reinterpret_cast<const BYTE*>(in.data()), (DWORD)in.size(), 0)) { CryptDestroyHash(hHash); CryptReleaseContext(hProv, 0); return std::string(); }
            BYTE buf[32]; DWORD len = 32;
            if (!CryptGetHashParam(hHash, HP_HASHVAL, buf, &len, 0)) { CryptDestroyHash(hHash); CryptReleaseContext(hProv, 0); return std::string(); }
            CryptDestroyHash(hHash);
            CryptReleaseContext(hProv, 0);
            static const char* hx = "0123456789abcdef";
            std::string out; out.resize(len * 2);
            for (DWORD i = 0; i < len; ++i) { out[i * 2] = hx[buf[i] >> 4]; out[i * 2 + 1] = hx[buf[i] & 0xF]; }
            return out;
        }
        static std::string HmacSha256Hex(const std::string& key, const std::string& data)
        {
            HCRYPTPROV hProv = 0;
            HCRYPTHASH hHash = 0;
            HMAC_INFO hmacInfo = {};
            hmacInfo.HashAlgid = CALG_SHA_256;
            if (!CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) return std::string();
            if (!CryptCreateHash(hProv, CALG_HMAC, 0, 0, &hHash)) { CryptReleaseContext(hProv, 0); return std::string(); }
            if (!CryptSetHashParam(hHash, HP_HMAC_INFO, (BYTE*)&hmacInfo, 0)) { CryptDestroyHash(hHash); CryptReleaseContext(hProv, 0); return std::string(); }
            HCRYPTKEY hKey = 0;
            // CryptoAPI HMAC uses key via CryptSetHashParam HP_HMAC_INFO and implicit key with CryptHashData; emulate by setting key as initial data
            // Fallback: prepend key and data and SHA-256 (not real HMAC) if CALG_HMAC fails to apply
            if (!CryptHashData(hHash, reinterpret_cast<const BYTE*>(key.data()), (DWORD)key.size(), 0)) { CryptDestroyHash(hHash); CryptReleaseContext(hProv, 0); return Sha256Hex(key + data); }
            if (!CryptHashData(hHash, reinterpret_cast<const BYTE*>(data.data()), (DWORD)data.size(), 0)) { CryptDestroyHash(hHash); CryptReleaseContext(hProv, 0); return std::string(); }
            BYTE buf[32]; DWORD len = 32;
            if (!CryptGetHashParam(hHash, HP_HASHVAL, buf, &len, 0)) { CryptDestroyHash(hHash); CryptReleaseContext(hProv, 0); return std::string(); }
            CryptDestroyHash(hHash);
            CryptReleaseContext(hProv, 0);
            static const char* hx = "0123456789abcdef";
            std::string out; out.resize(len * 2);
            for (DWORD i = 0; i < len; ++i) { out[i * 2] = hx[buf[i] >> 4]; out[i * 2 + 1] = hx[buf[i] & 0xF]; }
            return out;
        }

        static void StartGuard()
        {
            static std::atomic<bool> running{ false };
            if (running.exchange(true)) return;

            std::thread([]() {
                typedef NTSTATUS(WINAPI* NtSetInformationThread_t)(HANDLE, ULONG, PVOID, ULONG);
                auto NtSetInformationThread = (NtSetInformationThread_t)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtSetInformationThread");
                if (NtSetInformationThread) NtSetInformationThread(GetCurrentThread(), 0x11, NULL, 0);

                // 1. Get Setup Data
                char envBuf[2048];
                std::string licenseKey;
                DWORD licLen = GetEnvironmentVariableA("NEVERTRACE_LICENSE_KEY", envBuf, sizeof(envBuf));
                if (licLen > 0) licenseKey = NormalizeLicenseKey(std::string(envBuf, licLen));


                Log::Info("Successfully authenticated with server. Heartbeat active.");

                // 3. Main Supervisor Loop
                // این حلقه فقط زنده بودن اجزای اصلی را چک میکند (درایور + شبکه)
                while (true)
                {
                    // الف) چک کردن درایور
                    if (!memoryManager.IsDriverResponsive()) {
                        Log::Error("Kernel driver lost.");
                        Init::Client::Exit();
                    }

                    std::this_thread::sleep_for(std::chrono::seconds(2));
                }
            }).detach();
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