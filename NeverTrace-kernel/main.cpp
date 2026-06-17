#include <Windows.h>
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <sstream>
#include <TlHelp32.h>
#include <vector>
#include <sstream>
#include <Aclapi.h>
#include <sddl.h>
#include <intrin.h>
#include <random>
#include <cstdlib>

#include "vmaware.hpp"
#include "kdmapper.h"
#include "utils.h"
#include "intel_driver.h"
#include "cfg.h"
#include "logger.h"
#include "anti_debug.h"
#include "shared_defs.h"
#include "service.h"

bool IsDriverRunning(const LPCWSTR name);
LONG WINAPI SimplestCrashHandler(EXCEPTION_POINTERS* ExceptionInfo);
bool CheckArg(const int argc, wchar_t** argv, const wchar_t* arg);
DWORD getParentProcess();
bool callbackExample(ULONG64* param1, ULONG64* param2, ULONG64 allocationPtr, ULONG64 allocationSize);
bool CheckWindowsKernelPrefs();
bool EnsureBlocklistState(bool enable);
bool SetRegistryBlocklistValue(const char* subKey, DWORD value);
bool IsProcessAdmin();
bool RebootSystem();
void LogManualInstructions(bool targetEnable);
void ShowDetachedInfoMessage();
static bool GetArgValue(const int argc, wchar_t** argv, const wchar_t* arg, DWORD* outVal);
static bool GetArgValueU64(const int argc, wchar_t** argv, const wchar_t* arg, UINT64* outVal);
static bool WriteSharedMemoryRegistry(DWORD pid, UINT64 addr);
static bool ReadRegDword(HKEY root, const char* subKey, const char* name, DWORD* out);
static bool IsSecureBootEnabled();
static bool IsVbsEnabled();
static bool IsHvciEnabled();
static bool IsDriverBlocklistEnabled();
static bool IsHypervisorPresent();
static std::string GetHvVendor();
static void LogSystemDiagnostics();
static bool IsProcessRunning(const wchar_t* name);
static void LogAnticheatHints();
static void LogRemediation();

static bool SaveDeviceNameToSharedMemory(const std::wstring& devicePath) {
    bool ok = false;
    const wchar_t* names[] = { L"Global\\DrvCfg_8A7F9E2B", L"DrvCfg_8A7F9E2B" };
    for (auto n : names) {
        HANDLE hMap = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 4096, n);
        if (!hMap) continue;
        void* view = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 4096);
        if (view) {
            memcpy(view, devicePath.c_str(), (devicePath.size() + 1) * sizeof(wchar_t));
            UnmapViewOfFile(view);
            ok = true;
        }
        CloseHandle(hMap);
    }
    return ok;
}
static std::wstring LoadDeviceNameFromSharedMemory() {
    HANDLE hMap = OpenFileMappingW(FILE_MAP_READ, FALSE, L"Global\\DrvCfg_8A7F9E2B");
    if (!hMap) return L"";
    void* view = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 4096);
    if (!view) {
        CloseHandle(hMap);
        return L"";
    }
    wchar_t buf[256] = {0};
    wcsncpy_s(buf, (wchar_t*)view, _TRUNCATE);
    UnmapViewOfFile(view);
    CloseHandle(hMap);
    return std::wstring(buf);
}
static std::wstring BuildDosPathFromDevice(const std::wstring& devicePath) {
    if (devicePath.size() >= 8 && devicePath.find(L"\\Device\\") == 0) {
        std::wstring name = devicePath.substr(8);
        return L"\\\\.\\" + name;
    }
    return L"";
}

static bool ReadRegDword(HKEY root, const char* subKey, const char* name, DWORD* out)
{
    HKEY hKey;
    LSTATUS st = RegOpenKeyExA(root, subKey, 0, KEY_QUERY_VALUE, &hKey);
    if (st != ERROR_SUCCESS) return false;
    DWORD type = 0, size = sizeof(DWORD), val = 0;
    st = RegQueryValueExA(hKey, name, nullptr, &type, reinterpret_cast<LPBYTE>(&val), &size);
    RegCloseKey(hKey);
    if (st != ERROR_SUCCESS || type != REG_DWORD) return false;
    if (out) *out = val;
    return true;
}

static bool IsSecureBootEnabled()
{
    DWORD val = 0;
    if (ReadRegDword(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State", "UEFISecureBootEnabled", &val))
        return val != 0;
    return false;
}

static bool IsVbsEnabled()
{
    DWORD val = 0;
    if (ReadRegDword(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard", "EnableVirtualizationBasedSecurity", &val))
        return val != 0;
    return false;
}

static bool IsHvciEnabled()
{
    DWORD val = 0;
    if (ReadRegDword(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity", "Enabled", &val))
        return val != 0;
    if (ReadRegDword(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\DeviceGuard", "HypervisorEnforcedCodeIntegrity", &val))
        return val != 0;
    return false;
}

static bool IsDriverBlocklistEnabled()
{
    DWORD val = 0;
    if (ReadRegDword(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\CI\\Config", "VulnerableDriverBlocklistEnable", &val))
        return val != 0;
    return false;
}

static bool IsHypervisorPresent()
{
    int cpuInfo[4] = { 0 };
    __cpuid(cpuInfo, 1);
    return (cpuInfo[2] & (1 << 31)) != 0;
}

static std::string GetHvVendor()
{
    int hv[4] = { 0 };
    __cpuid(hv, 0x40000000);
    char vendor[13] = { 0 };
    *(int*)&vendor[0] = hv[1];
    *(int*)&vendor[4] = hv[2];
    *(int*)&vendor[8] = hv[3];
    return std::string(vendor);
}

static void LogSystemDiagnostics()
{
    bool admin = IsProcessAdmin();
    bool sb = IsSecureBootEnabled();
    bool vbs = IsVbsEnabled();
    bool hvci = IsHvciEnabled();
    bool blocklist = IsDriverBlocklistEnabled();
    bool hvPresent = IsHypervisorPresent();
    std::string hvVendor = hvPresent ? GetHvVendor() : "";

    if (!admin) Log::Warning(std::string("Admin: No"));
    if (sb) Log::Warning(std::string("SecureBoot: Enabled"));
    if (vbs) Log::Warning(std::string("VBS: Enabled"));
    if (hvci) Log::Warning(std::string("MemoryIntegrity(HVCI): Enabled"));
    if (blocklist) Log::Warning(std::string("VulnerableDriverBlocklist: Enabled"));
    if (hvPresent) Log::Warning(std::string("Hypervisor: Present (" + hvVendor + ")"));
}

static bool IsProcessRunning(const wchar_t* name)
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    bool found = false;
    if (Process32FirstW(hSnapshot, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, name) == 0) { found = true; break; }
        } while (Process32NextW(hSnapshot, &pe));
    }
    CloseHandle(hSnapshot);
    return found;
}

static void LogAnticheatHints()
{
    const wchar_t* acProcs[] = { L"vgc.exe", L"vgk.exe", L"faceit.exe", L"BEService.exe", L"BEDaisy.sys", L"BattleEye.exe" };
    bool any = false;
    for (auto p : acProcs) {
        if (IsProcessRunning(p)) { any = true; Log::Warning(std::string("Anti-cheat running: ") + std::string("detected process")); break; }
    }
    if (any) {
        Log::Info("Hint: Stop anti-cheat services before mapping:");
        Log::Info("Faceit: sc stop faceit");
        Log::Info("Vanguard: sc stop vgc ; sc stop vgk");
    }
}

static void LogRemediation()
{
    bool admin = IsProcessAdmin();
    bool sb = IsSecureBootEnabled();
    bool vbs = IsVbsEnabled();
    bool hvci = IsHvciEnabled();
    bool blocklist = IsDriverBlocklistEnabled();
    bool hvPresent = IsHypervisorPresent();

    if (!admin) Log::Warning("Run mapper as Administrator.");
    if (sb) Log::Warning("Disable Secure Boot in UEFI/BIOS for vulnerable mapping.");
    if (vbs || hvci) {
        Log::Warning("Disable Core Isolation / Memory Integrity.");
        Log::Info("Windows Security -> Device Security -> Core isolation -> Turn off Memory Integrity.");
        Log::Info("Or via registry (requires reboot):");
        Log::Info("reg add \"HKEY_LOCAL_MACHINE\\System\\CurrentControlSet\\Control\\DeviceGuard\" /v EnableVirtualizationBasedSecurity /t REG_DWORD /d 0 /f");
        Log::Info("reg add \"HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\DeviceGuard\\Scenarios\\HypervisorEnforcedCodeIntegrity\" /v Enabled /t REG_DWORD /d 0 /f");
    }
    if (blocklist) {
        Log::Info("Disable Microsoft vulnerable driver blocklist (requires reboot):");
        Log::Info("reg add \"HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\CI\\Config\" /v VulnerableDriverBlocklistEnable /t REG_DWORD /d 0 /f");
    }
    if (hvPresent) {
        Log::Info("Hypervisor present; consider: bcdedit /set hypervisorlaunchtype off (requires reboot).");
    }
    LogAnticheatHints();
}

static bool ProbeDriver()
{
    HANDLE h = CreateFileW(L"\\\\.\\RtkAudioMan", GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        Log::Error("Probe open device failed");
        return false;
    }
    const DWORD IOCTL_GET_PID = 0x80011154;
    struct PID_PACK {
        UINT32 pid;
        WCHAR name[1024];
    } pack{};
    wcscpy_s(pack.name, L"explorer.exe");
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_GET_PID, &pack, sizeof(pack), &pack, sizeof(pack), &bytes, nullptr);
    if (ok && bytes == sizeof(pack) && pack.pid > 0) {
        Log::Fine("Driver probe success");
    } else {
        Log::Warning("Driver probe failed");
    }
    CloseHandle(h);
    return ok == TRUE;
}
DWORD GetProcessIdByName(const wchar_t* name) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe = { sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snapshot, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, name) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &pe));
    }
    CloseHandle(snapshot);
    return pid;
}

int wmain(const int argc, wchar_t** argv) {
    SetUnhandledExceptionFilter(SimplestCrashHandler);

    // Parse existing command line options
    bool free = false;
    bool indPagesMode = CheckArg(argc, argv, L"securemode");
    bool legacyImg = CheckArg(argc, argv, L"legacyimg");
    bool forcePrefs = CheckArg(argc, argv, L"forceprefs");
    bool copyHeader = false;
    bool passAllocationPtr = false;
    bool cliDisableBlocklist = CheckArg(argc, argv, L"disableblocklist");
    bool cliEnableBlocklist = CheckArg(argc, argv, L"enableblocklist");

    Log::Custom(R"LOGO()LOGO", 13);
    Log::Info(cfg::name + " v" + cfg::umVersion + " & v" + cfg::kmVersion + " by " + cfg::author);

    // Anti‑debug / VM checks (keep as before)
    if (VM::detect()) {
        while (true) {}
    }
    if (!IsProcessAdmin()) {
        Log::Error("You must run this program as Administrator!");
        return -1;
    }
    LogSystemDiagnostics();
    LogRemediation();

    // --- New code: shared memory preparation ---
    // 1. Allocate the Requests structure
    Requests* pReq = (Requests*)VirtualAlloc(NULL, sizeof(Requests), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pReq) {
        Log::Error("Failed to allocate shared memory buffer");
        return -1;
    }
    SecureZeroMemory(pReq, sizeof(Requests));
    Log::Fine("Shared memory allocated");

    // 2. Get target process ID (example: cs2.exe)
    DWORD targetPid = GetProcessIdByName(L"cs2.exe");
    if (targetPid == 0) {
        Log::Warning("Target process not found, using current PID");
        targetPid = GetCurrentProcessId();
    }

    // 3. Write registry keys (adjust subkey to match your driver)
    HKEY hKey2;
    LSTATUS st2 = RegCreateKeyExW(HKEY_LOCAL_MACHINE,
                                 L"SYSTEM\\CurrentControlSet\\Services\\MyGameDriver\\Config",
                                 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey2, NULL);
    if (st2 != ERROR_SUCCESS) {
        Log::Error("Failed to create registry key");
        VirtualFree(pReq, 0, MEM_RELEASE);
        return -1;
    }
    st2 = RegSetValueExW(hKey2, L"oPid", 0, REG_DWORD, (BYTE*)&targetPid, sizeof(DWORD));
    if (st2 != ERROR_SUCCESS) Log::Warning("Failed to set oPid");
    ULONGLONG addr64 = (ULONGLONG)pReq;
    st2 = RegSetValueExW(hKey2, L"oAddr", 0, REG_QWORD, (BYTE*)&addr64, sizeof(ULONGLONG));
    if (st2 != ERROR_SUCCESS) Log::Warning("Failed to set oAddr");
    RegCloseKey(hKey2);
    Log::Fine("Registry keys written");

    // --- Existing blocklist handling ---
    if (cliDisableBlocklist || cliEnableBlocklist) {
        bool targetEnable = cliEnableBlocklist;
        Log::Info(std::string("Requested: ") + (targetEnable ? "Enable" : "Disable") + " Microsoft vulnerable driver blocklist");
        bool changed = EnsureBlocklistState(targetEnable);
        if (changed) {
            Log::Info("System will reboot to apply changes");
            if (!RebootSystem())
                Log::Warning("Failed to reboot automatically. Please reboot manually.");
            VirtualFree(pReq, 0, MEM_RELEASE);
            return 0;
        } else {
            Log::Warning("Automatic change not applied. See instructions below.");
            LogManualInstructions(targetEnable);
            VirtualFree(pReq, 0, MEM_RELEASE);
            return -1;
        }
    } else if (!forcePrefs && !CheckWindowsKernelPrefs()) {
        Log::Info("Microsoft vulnerable driver blocklist appears enabled. Trying to disable automatically.");
        bool changed = EnsureBlocklistState(false);
        if (changed) {
            Log::Info("Disabled vulnerable driver blocklist. System will reboot to apply changes.");
            if (!RebootSystem())
                Log::Warning("Failed to reboot automatically. Please reboot manually.");
            VirtualFree(pReq, 0, MEM_RELEASE);
            return 0;
        } else {
            Log::Warning("Could not change blocklist automatically.");
            LogManualInstructions(false);
        }
    }

    // --- Load the vulnerable Intel driver (for kdmapper) ---
    BYTE* img = nullptr;
    if (!legacyImg) {
        if (cfg::image.empty()) Log::Error("Driver image is empty");
        RollingVectorProcedure(cfg::image, cfg::key);
        img = cfg::image.data();
    } else {
        if (cfg::imageLegacy.empty()) Log::Error("Driver image is empty");
        RollingVectorProcedure(cfg::imageLegacy, cfg::key);
        img = cfg::imageLegacy.data();
    }

#if USE_SHAREDMEMORYSPECTRE_DRIVER
    // Using SharedMemorySpectre driver - no need for intel driver or kdmapper
    // The Spectre driver will be loaded via registry and MDL mapping
    Log::Info("Using SharedMemorySpectre driver mode (free version)");
    
    // Write registry keys for Spectre driver to read
    HKEY hKey3;
    LSTATUS st3 = RegCreateKeyExW(HKEY_LOCAL_MACHINE,
                                 L"SYSTEM\\CurrentControlSet\\Services\\Sys64x\\Config",
                                 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey3, NULL);
    if (st3 != ERROR_SUCCESS) {
        Log::Error("Failed to create registry key for Spectre driver");
        VirtualFree(pReq, 0, MEM_RELEASE);
        return -1;
    }
    st3 = RegSetValueExW(hKey3, L"oPid", 0, REG_DWORD, (BYTE*)&targetPid, sizeof(DWORD));
    if (st3 != ERROR_SUCCESS) Log::Warning("Failed to set oPid");
    ULONGLONG addr64_2 = (ULONGLONG)pReq;
    st3 = RegSetValueExW(hKey3, L"oAddr", 0, REG_QWORD, (BYTE*)&addr64_2, sizeof(ULONGLONG));
    if (st3 != ERROR_SUCCESS) Log::Warning("Failed to set oAddr");
    RegCloseKey(hKey3);
    Log::Fine("Registry keys written for Spectre driver");
    
    // Load the Spectre driver using Windows Service API
    std::wstring driverPath = kdmUtils::GetFullTempPath() + L"\\sys64x.sys";
    if (!kdmUtils::CreateFileFromMemory(driverPath.c_str(), 
                                        reinterpret_cast<const char*>(cfg::image.data()), 
                                        cfg::image.size())) {
        Log::Error("Failed to write Spectre driver to temp");
        Log::Info("Hint: Make sure cfg::image contains valid driver bytes (use embed_spectre_driver.py)");
        Log::Info("Hint: Check if SharedMemorySpectre-main/KernelMode.sys was compiled successfully");
        VirtualFree(pReq, 0, MEM_RELEASE);
        return -1;
    }
    
    // Register and start the driver service
    if (!service::RegisterAndStart(driverPath, L"Sys64x")) {
        Log::Error("Failed to register/start Spectre driver service");
        _wremove(driverPath.c_str());
        VirtualFree(pReq, 0, MEM_RELEASE);
        return -1;
    }
    Log::Fine("Spectre driver service started");
    
    // Wait for driver to initialize and map shared memory
    Log::Info("Waiting for driver initialization...");
    for (int i = 0; i < 50; i++) {
        int testBuf = 0;
        HANDLE hTest = CreateFileW(L"\\\\.\\\\Global\\\\DrvCfg_8A7F9E2B", GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hTest != INVALID_HANDLE_VALUE) {
            CloseHandle(hTest);
            Log::Fine("Driver initialization complete");
            break;
        }
        Sleep(100);
    }
    int timeout = 5000; // ms
    while (InterlockedCompareExchange(&pReq->InitDone, 0, 0) == 0 && timeout > 0) {
        Sleep(10);
        timeout -= 10;
    }
    if (timeout == 0)
        Log::Warning("Spectre driver did not signal initialization, continuing anyway");
    else
        Log::Fine("Spectre driver initialization confirmed");
#else
    // Legacy kdmapper mode with Intel driver
    if (!NT_SUCCESS(intel_driver::Load())) {
        Log::Error("Failed to load vulnerable Intel driver");
        VirtualFree(pReq, 0, MEM_RELEASE);
        return -1;
    }

    // --- Map the game driver ---
    kdmapper::AllocationMode mode = indPagesMode ? kdmapper::AllocationMode::AllocateIndependentPages
                                                 : kdmapper::AllocationMode::AllocatePool;
    NTSTATUS exitCode = 0;
    bool mappedOk = kdmapper::MapDriver(img, 0, 0, free, !copyHeader, mode, passAllocationPtr, callbackExample, &exitCode);
    if (!mappedOk) {
        Log::Error("Failed to map game driver");
        intel_driver::Unload();
        VirtualFree(pReq, 0, MEM_RELEASE);
        return -1;
    }

    // --- Wait for driver to signal initialisation (requires kernel modification) ---
    // If your driver sets InitDone = 1 after reading registry and preparing CR3, wait for it.
    // Otherwise, just sleep for a few seconds.
    int timeout2 = 5000; // ms
    while (InterlockedCompareExchange(&pReq->InitDone, 0, 0) == 0 && timeout2 > 0) {
        Sleep(10);
        timeout2 -= 10;
    }
    if (timeout2 == 0)
        Log::Warning("Driver did not set InitDone flag, continuing anyway");
    else
        Log::Fine("Driver initialisation confirmed");
#endif

    // --- Test communication: send a dummy op_a request ---
    pReq->g_pid = targetPid;
    pReq->Op = op_a;
    pReq->buffer = (PVOID)0xDEADBEEF;   // test value
    InterlockedExchange(&pReq->Ready, 1);
    while (InterlockedCompareExchange(&pReq->uready, 0, 0) == 0) {
        YieldProcessor();  // or _mm_pause()
    }
    if (NT_SUCCESS(pReq->Status)) {
        Log::Info("Shared memory communication verified");
    } else {
        char buf[64];
        sprintf_s(buf, "Communication test failed, Status=0x%08X", pReq->Status);
        Log::Warning(std::string(buf));
    }

    // --- Keep the mapper alive (optional) ---
    Log::Info("Game driver is ready. Press Enter to unload and exit...");
    std::cin.get();

    // --- Clean shutdown ---
    pReq->Op = op_exit;
    InterlockedExchange(&pReq->Ready, 1);
    Sleep(100);   // give driver time to unload

#if USE_SHAREDMEMORYSPECTRE_DRIVER
    // Stop and remove Spectre driver service
    service::StopAndRemove(L"Sys64x");
    // Remove temp driver file
    std::wstring driverPath2 = kdmUtils::GetFullTempPath() + L"\\sys64x.sys";
    _wremove(driverPath2.c_str());
#else
    intel_driver::Unload();
#endif
    VirtualFree(pReq, 0, MEM_RELEASE);
    Log::Info("Cleanup done.");
    return 0;
}

bool CheckWindowsKernelPrefs() 
{
	HKEY hKey;
	LONG openStatus = RegOpenKeyExA(
		HKEY_LOCAL_MACHINE,
		"SYSTEM\\CurrentControlSet\\Control\\CI\\Config",
		0,
		KEY_READ,
		&hKey
	);
	if (openStatus != ERROR_SUCCESS)
		return false;

	DWORD data = 0;
	DWORD dataSize = sizeof(data);
	DWORD type = 0;

	LONG queryStatus = RegQueryValueExA(
		hKey,
		"VulnerableDriverBlocklistEnable",
		nullptr,
		&type,
		(LPBYTE)&data,
		&dataSize
	);
	RegCloseKey(hKey);

	if (queryStatus == ERROR_SUCCESS)
	{
		if (type == REG_DWORD)
		{
			if (static_cast<int>(data) == 0)
				return true;
			else
				return false;
		}
	}

	return false;
}

bool EnsureBlocklistState(bool enable)
{
	if (!IsProcessAdmin())
	{
		Log::Warning("Administrator privileges required to change system policies.");
		return false;
	}

	DWORD desired = enable ? 1u : 0u;
	bool okConfig = SetRegistryBlocklistValue("SYSTEM\\CurrentControlSet\\Control\\CI\\Config", desired);
	bool okPolicy = SetRegistryBlocklistValue("SYSTEM\\CurrentControlSet\\Control\\CI\\Policy", desired);
	if (okConfig || okPolicy)
	{
		std::ostringstream ss;
		ss << "Registry updated: VulnerableDriverBlocklistEnable=" << desired;
		Log::Fine(ss.str());
		return true;
	}
	return false;
}

bool SetRegistryBlocklistValue(const char* subKey, DWORD value)
{
	HKEY hKey;
	LSTATUS st = RegCreateKeyExA(HKEY_LOCAL_MACHINE, subKey, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE | KEY_QUERY_VALUE, NULL, &hKey, NULL);
	if (st != ERROR_SUCCESS)
		return false;
	st = RegSetValueExA(hKey, "VulnerableDriverBlocklistEnable", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(DWORD));
	RegCloseKey(hKey);
	return st == ERROR_SUCCESS;
}

bool IsProcessAdmin()
{
	BOOL fRet = FALSE;
	HANDLE hToken = NULL;
	if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
		TOKEN_ELEVATION Elevation;
		DWORD cbSize = sizeof(TOKEN_ELEVATION);
		if (GetTokenInformation(hToken, TokenElevation, &Elevation, sizeof(Elevation), &cbSize)) {
			fRet = Elevation.TokenIsElevated;
		}
	}
	if (hToken) {
		CloseHandle(hToken);
	}
	return fRet == TRUE;
}

bool RebootSystem()
{
	HANDLE hToken;
	TOKEN_PRIVILEGES tp;
	LUID luid;
	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken))
		return false;
	if (!LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &luid))
	{
		CloseHandle(hToken);
		return false;
	}
	tp.PrivilegeCount = 1;
	tp.Privileges[0].Luid = luid;
	tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
	AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(TOKEN_PRIVILEGES), NULL, NULL);
	CloseHandle(hToken);
	if (GetLastError() != ERROR_SUCCESS)
		return false;
	return ExitWindowsEx(EWX_REBOOT | EWX_FORCEIFHUNG, 0) != 0;
}

void LogManualInstructions(bool targetEnable)
{
	std::string state = targetEnable ? "Enable" : "Disable";
}
LONG WINAPI SimplestCrashHandler(EXCEPTION_POINTERS* ExceptionInfo)
{
	if (ExceptionInfo && ExceptionInfo->ExceptionRecord)
	{
		std::ostringstream oss;
		oss << "Crash at addr 0x" << ExceptionInfo->ExceptionRecord->ExceptionAddress << L" by 0x" << std::hex << ExceptionInfo->ExceptionRecord->ExceptionCode;
		Log::Error(oss.str());
	}
	else
		Log::Error("Program crashed");

	if (intel_driver::hDevice)
		intel_driver::Unload();

	return EXCEPTION_EXECUTE_HANDLER;
}

bool callbackExample(ULONG64* param1, ULONG64* param2, ULONG64 allocationPtr, ULONG64 allocationSize)
{
	UNREFERENCED_PARAMETER(param1);
	UNREFERENCED_PARAMETER(param2);
	UNREFERENCED_PARAMETER(allocationPtr);
	UNREFERENCED_PARAMETER(allocationSize);
	Log::Fine("Driver callback called");

	/*
	This callback occurs before call driver entry and
	can be useful to pass more customized params in
	the last step of the mapping procedure since you
	know now the mapping address and other things
	*/
	return true;
}

DWORD getParentProcess()
{
	HANDLE hSnapshot;
	PROCESSENTRY32 pe32;
	DWORD ppid = 0, pid = GetCurrentProcessId();

	hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	__try {
		if (hSnapshot == INVALID_HANDLE_VALUE || hSnapshot == 0) __leave;

		ZeroMemory(&pe32, sizeof(pe32));
		pe32.dwSize = sizeof(pe32);
		if (!Process32First(hSnapshot, &pe32)) __leave;

		do {
			if (pe32.th32ProcessID == pid) {
				ppid = pe32.th32ParentProcessID;
				break;
			}
		} while (Process32Next(hSnapshot, &pe32));

	}
	__finally {
		if (hSnapshot != INVALID_HANDLE_VALUE && hSnapshot != 0) CloseHandle(hSnapshot);
	}
	return ppid;
}

bool CheckArg(const int argc, wchar_t** argv, const wchar_t* arg)
{
	size_t plen = wcslen(arg);

	for (int i = 1; i < argc; i++)
	{
		if (wcslen(argv[i]) == plen + 1ull && _wcsicmp(&argv[i][1], arg) == 0 && argv[i][0] == '/')
			return true;
		else if (wcslen(argv[i]) == plen + 2ull && _wcsicmp(&argv[i][2], arg) == 0 && argv[i][0] == '-' && argv[i][1] == '-')
			return true;
	}
	return false;
}

static bool GetArgValue(const int argc, wchar_t** argv, const wchar_t* arg, DWORD* outVal) {
	size_t plen = wcslen(arg);
	for (int i = 1; i + 1 < argc; i++) {
		if ((wcslen(argv[i]) == plen + 2 && _wcsicmp(&argv[i][2], arg) == 0 && argv[i][0] == '-' && argv[i][1] == '-') ||
		    (wcslen(argv[i]) == plen + 1 && _wcsicmp(&argv[i][1], arg) == 0 && argv[i][0] == '/')) {
			*outVal = (DWORD)wcstoul(argv[i + 1], nullptr, 0);
			return true;
		}
	}
	return false;
}
static bool GetArgValueU64(const int argc, wchar_t** argv, const wchar_t* arg, UINT64* outVal) {
	size_t plen = wcslen(arg);
	for (int i = 1; i + 1 < argc; i++) {
		if ((wcslen(argv[i]) == plen + 2 && _wcsicmp(&argv[i][2], arg) == 0 && argv[i][0] == '-' && argv[i][1] == '-') ||
		    (wcslen(argv[i]) == plen + 1 && _wcsicmp(&argv[i][1], arg) == 0 && argv[i][0] == '/')) {
            // Use MSVC-compatible conversion function
            #if defined(_MSC_VER)
                *outVal = (UINT64)_wcstoui64(argv[i + 1], nullptr, 0);
            #else
                *outVal = (UINT64)wcstoull(argv[i + 1], nullptr, 0);
            #endif
			return true;
		}
	}
	return false;
}
static bool WriteSharedMemoryRegistry(DWORD pid, UINT64 addr) {
	HKEY hKey = nullptr;
	if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"", 0, KEY_WRITE, &hKey) != ERROR_SUCCESS) return false;
	bool ok = (RegSetValueExW(hKey, L"oPid", 0, REG_DWORD, (BYTE*)&pid, sizeof(DWORD)) == ERROR_SUCCESS) &&
	          (RegSetValueExW(hKey, L"oAddr", 0, REG_QWORD, (BYTE*)&addr, sizeof(UINT64)) == ERROR_SUCCESS);
	RegCloseKey(hKey);
	return ok;
}

 

bool IsDriverRunning(const LPCWSTR name)
{
	HANDLE kernelDriver = CreateFile(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (kernelDriver == INVALID_HANDLE_VALUE) {
        // If access denied, the driver exists but we have no permission (likely not Admin)
        if (GetLastError() == ERROR_ACCESS_DENIED) return true;
		return false;
    }

	BOOL result = CloseHandle(kernelDriver);
	return true;
}

void ShowDetachedInfoMessage()
{
    const wchar_t* psPath = L"C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
    wchar_t cmd[1024];
    wcscpy_s(cmd, L" -NoProfile -WindowStyle Hidden -Command \"$ws = New-Object -ComObject WScript.Shell; $ws.Popup('Re open Cheat', 2, 'NeverTrace', 4160)\"");

    STARTUPINFOW si{}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(psPath, cmd, nullptr, nullptr, FALSE, DETACHED_PROCESS | CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
}
