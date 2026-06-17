#include "MemoryMgr.h"
#include <cstring>

#pragma comment(lib, "ntdll.lib")

typedef unsigned __int64 QWORD;

extern "C" NTSTATUS NTAPI NtQuerySystemInformation(
    ULONG SystemInformationClass,
    PVOID SystemInformation,
    ULONG SystemInformationLength,
    PULONG ReturnLength
);

#define SystemModuleInformation 11

typedef struct _RTL_PROCESS_MODULE_INFORMATION {
    HANDLE Section;
    PVOID MappedBase;
    PVOID ImageBase;
    ULONG ImageSize;
    ULONG Flags;
    USHORT LoadOrderIndex;
    USHORT InitOrderIndex;
    USHORT LoadCount;
    USHORT OffsetToFileName;
    UCHAR FullPathName[256];
} RTL_PROCESS_MODULE_INFORMATION, * PRTL_PROCESS_MODULE_INFORMATION;

typedef struct _SYSTEM_MODULE_INFO {
    ULONG Count;
    RTL_PROCESS_MODULE_INFORMATION Module[1];
} SYSTEM_MODULE_INFO, * PSYSTEM_MODULE_INFO;

static bool IsDriverLoaded(const wchar_t* name)
{
    ULONG len = 0;
    NtQuerySystemInformation(SystemModuleInformation, nullptr, 0, &len);
    if (len == 0) return false;

    std::vector<BYTE> buf(len);
    if (NtQuerySystemInformation(SystemModuleInformation, buf.data(), len, &len) != 0)
        return false;

    auto* info = reinterpret_cast<PSYSTEM_MODULE_INFO>(buf.data());
    char search[32];
    int n = WideCharToMultiByte(CP_UTF8, 0, name, -1, search, sizeof(search), nullptr, nullptr);

    for (ULONG i = 0; i < info->Count; i++)
    {
        const char* path = reinterpret_cast<const char*>(info->Module[i].FullPathName + info->Module[i].OffsetToFileName);
        if (_stricmp(path, search) == 0)
            return true;
    }
    return false;
}

MemoryMgr::MemoryMgr()
{
    ProcessID = 0;
    req = nullptr;
}

MemoryMgr::~MemoryMgr()
{
    DisconnectDriver();
}

bool MemoryMgr::WriteRegistry(DWORD pid, uintptr_t addr) const
{
    HKEY hKey = nullptr;
    // Open registry key at HKLM\SYSTEM\CurrentControlSet\Services\Sys64x\Config
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, REGISTRY_SUBKEY, 0, KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        // Try to create the key if it doesn't exist
        if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, REGISTRY_SUBKEY, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE, NULL, &hKey, NULL) != ERROR_SUCCESS)
            return false;
    }

    bool ok = true;
    if (RegSetValueExW(hKey, REG_KEY_OPID, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&pid), sizeof(DWORD)) != ERROR_SUCCESS)
        ok = false;
    if (RegSetValueExW(hKey, REG_KEY_OADDR, 0, REG_QWORD, reinterpret_cast<const BYTE*>(&addr), sizeof(uintptr_t)) != ERROR_SUCCESS)
        ok = false;

    RegCloseKey(hKey);
    return ok;
}

bool MemoryMgr::SendRequest(req_op op, int g_pid, PVOID target, ULONG size, PVOID buffer, uint64_t* outBase) const
{
    if (!req) return false;

    req->Op = op;
    req->g_pid = g_pid;
    req->TargetAddress = target;
    req->Size = size;
    req->buffer = buffer;
    req->baseaddress = 0;

    InterlockedExchange(&req->uready, 0);
    InterlockedExchange(&req->Ready, 1);

    for (int i = 0; i < 5000; i++)
    {
        if (InterlockedCompareExchange(&req->uready, 0, 1) == 1)
        {
            if (outBase && (op == op_base || op == op_peb || op == op_module))
                *outBase = req->baseaddress;
            return true;
        }
        Sleep(1);
    }
    return false;
}

bool MemoryMgr::ConnectDriver(const LPCWSTR)
{
    if (req) return true;

    req = reinterpret_cast<Requests*>(VirtualAlloc(nullptr, sizeof(Requests),
        MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!req) return false;

    memset(req, 0, sizeof(Requests));

    // Registry is written by NeverTrace-kernel when launched with --reg-pid/--reg-addr
    return true;
}

bool MemoryMgr::ConnectDriverAuto()
{
    if (!ConnectDriver(nullptr))
        return false;

    // Check if supported driver is loaded (sys64x.sys or gdrv.sys)
    const wchar_t* names[] = { L"sys64x.sys", L"gdrv.sys" };
    bool driverFound = false;
    for (const auto* n : names)
    {
        if (IsDriverLoaded(n))
        {
            driverFound = true;
            break;
        }
    }

    // If driver not found by name, still try handshake (enumeration might be blocked)
    // Handshake (op_a returns 212 in buffer) - retry with timeout
    for (int attempt = 0; attempt < 50; attempt++)
    {
        int handshakeBuf = 0;
        if (SendRequest(op_a, 0, nullptr, 0, &handshakeBuf, nullptr) && handshakeBuf == DRIVER_HANDSHAKE_MAGIC)
        {
            Log::Fine("[DriverCheck] Driver is online and responsive (handshake success)");
            return true;
        }
        Sleep(100);
    }
    
    Log::Warning("[DriverCheck] Driver handshake failed after 50 attempts");
    if (!driverFound)
        Log::Warning("[DriverCheck] No supported driver found in kernel (sys64x.sys/gdrv.sys)");
    
    return false;
}

bool MemoryMgr::DisconnectDriver()
{
    if (req)
    {
        req->Op = op_exit;
        InterlockedExchange(&req->Ready, 1);
        Sleep(50);
        VirtualFree(req, 0, MEM_RELEASE);
        req = nullptr;
    }
    ProcessID = 0;
    return true;
}

std::wstring MemoryMgr::GetDynamicDosPath()
{
    return L"";
}

bool MemoryMgr::IsDriverResponsive() const
{
    if (!req) return false;

    int handshakeBuf = 0;
    if (!SendRequest(op_a, 0, nullptr, 0, &handshakeBuf, nullptr))
        return false;

    bool responsive = (handshakeBuf == DRIVER_HANDSHAKE_MAGIC);
    if (!responsive) {
        // Log only on failure to avoid spam
        // Note: Logging from const method requires mutable or external logger
    }
    return responsive;
}

bool MemoryMgr::Attach(const DWORD pid)
{
    if (pid == 0 || !req)
        return false;
    ProcessID = pid;
    return true;
}

DWORD MemoryMgr::GetProcessID(const wchar_t* processName) const
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe = {};
    pe.dwSize = sizeof(pe);
    DWORD found = 0;

    if (Process32FirstW(snap, &pe))
    {
        do
        {
            if (_wcsicmp(pe.szExeFile, processName) == 0)
            {
                found = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

DWORD64 MemoryMgr::GetModuleBase(const wchar_t* moduleName) const
{
    if (!req || ProcessID == 0) return 0;

    char modName[260] = {};
    WideCharToMultiByte(CP_UTF8, 0, moduleName, -1, modName, sizeof(modName) - 1, nullptr, nullptr);

    uint64_t base = 0;
    // Use op_module for SharedMemorySpectre (GetModuleBase by name); op_base = main exe only
    if (!SendRequest(op_module, static_cast<int>(ProcessID), nullptr, 0, modName, &base))
        return 0;

    return base;
}

bool MemoryMgr::BatchReadMemory(const std::vector<std::pair<DWORD64, SIZE_T>>& requests, void* output_buffer) const
{
    if (!req || ProcessID == 0 || requests.empty())
        return false;

    BYTE* out = static_cast<BYTE*>(output_buffer);
    for (const auto& r : requests)
    {
        if (!SendRequest(op_r, static_cast<int>(ProcessID),
            reinterpret_cast<PVOID>(r.first), static_cast<ULONG>(r.second),
            out, nullptr))
            return false;
        out += r.second;
    }
    return true;
}

bool MemoryMgr::MouseEvent(long, long, unsigned short) const
{
    return false;
}
