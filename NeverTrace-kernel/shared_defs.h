#pragma once
#include <windows.h>
#include <cstdint>

// ============================================================================
// Operation Codes (must match usermode DriverComm.hpp and driver Ustruct.h)
// ============================================================================
typedef enum _req_op {
    op_idle   = 0,
    op_r      = 1,   // Read memory
    op_w      = 2,   // Write memory
    op_a      = 3,   // Handshake (returns 212)
    op_cr3    = 4,   // Get CR3
    op_peb    = 31,  // Get PEB
    op_base   = 51,  // Get main process base address
    op_module = 52,  // Get module base by name (req->buffer = module name ASCII)
    op_exit   = 420, // Exit / unload
    op_test   = 999  // Test connection (new - returns 1 if driver is online)
} req_op;

#pragma pack(push, 8)
typedef struct _req_Obj {
    volatile LONG Ready;       // usermode = 1 to send command
    volatile LONG uready;      // kernel = 1 when response ready
    volatile LONG InUse;       // 0=free, 1=processing, 2=done
    volatile LONG InitDone;    // kernel = 1 when driver init complete (registry read, CR3 ready)
    int          g_pid;        // target process PID
    req_op       Op;           // operation
    uint64_t     baseaddress;  // result for op_base
    uint64_t     Result;       // result for op_test and other operations
    PVOID        TargetAddress;
    ULONG        Size;
    PVOID        buffer;       // read result / write input
    LONG         Status;       // NTSTATUS
} Requests, *PreqEntry;
#pragma pack(pop)
