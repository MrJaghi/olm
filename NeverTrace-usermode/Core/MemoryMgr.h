#pragma once
#include <iostream>
#include <Windows.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <TlHelp32.h>

#include "DriverComm.hpp"

// Driver names for SharedMemorySpectre (sys64x.sys, gdrv.sys - bootstrap removes traces)
#define DRIVER_NAMES { L"sys64x.sys", L"gdrv.sys" }

class MemoryMgr
{
public:
    MemoryMgr();
    ~MemoryMgr();
    
    // Setup connection via Registry + Shared Memory (driver: sys64x.sys / gdrv.sys)
    bool ConnectDriver(const LPCWSTR name);  // name ignored for new protocol
    bool ConnectDriverAuto();
    bool DisconnectDriver();
    
    bool Attach(const DWORD pid);
    DWORD64 GetModuleBase(const wchar_t* moduleName) const;
    DWORD GetProcessID(const wchar_t* processName) const;
    bool BatchReadMemory(const std::vector<std::pair<DWORD64, SIZE_T>>& requests, void* output_buffer) const;
    bool IsDriverResponsive() const;

    // For SharedMemorySpectre: kernel writes registry; usermode passes these when launching kernel
    DWORD GetSharedMemoryPid() const { return req ? GetCurrentProcessId() : 0; }
    uintptr_t GetSharedMemoryAddr() const { return req ? reinterpret_cast<uintptr_t>(req) : 0; }

    // Legacy: returns empty for new driver (no device path)
    static std::wstring GetDynamicDosPath();

    template <typename ReadType>
    bool ReadMemory(DWORD64 address, ReadType& value, SIZE_T size = sizeof(ReadType))
    {
        if (!req || ProcessID == 0)
            return false;

        if (address == 0 || address >= 0x7FFFFFFFFFFF || size == 0 || size > 0x1000)
            return false;

        if (address + size < address)
            return false;

        return SendRequest(op_r, ProcessID, reinterpret_cast<PVOID>(address), size, &value, nullptr);
    }

    template <typename WriteType>
    bool WriteMemory(DWORD64 address, const WriteType& value, SIZE_T size = sizeof(WriteType))
    {
        if (!req || ProcessID == 0)
            return false;

        if (address == 0 || address >= 0x7FFFFFFFFFFF || size == 0 || size > 0x1000)
            return false;

        WriteType copy = value;
        return SendRequest(op_w, ProcessID, reinterpret_cast<PVOID>(address), size, &copy, nullptr);
    }

    template<typename T>
    bool BatchReadStructured(const std::vector<DWORD64>& addresses, std::vector<T>& results) {
        if (addresses.empty()) return false;

        std::vector<std::pair<DWORD64, SIZE_T>> requests;
        requests.reserve(addresses.size());
        for (DWORD64 addr : addresses)
            requests.emplace_back(addr, sizeof(T));

        results.resize(addresses.size());
        return BatchReadMemory(requests, results.data());
    }

    // Mouse - new driver may not support; stub for API compatibility
    struct MouseRequest {
        long x, y;
        unsigned short button_flags;
        unsigned char mode, reserved;
    };
    bool MouseEvent(long x, long y, unsigned short button_flags) const;

private:
    DWORD ProcessID;
    Requests* req;

    bool WriteRegistry(DWORD pid, uintptr_t addr) const;
    bool SendRequest(req_op op, int g_pid, PVOID target, ULONG size, PVOID buffer, uint64_t* outBase) const;
};

inline MemoryMgr memoryManager;
