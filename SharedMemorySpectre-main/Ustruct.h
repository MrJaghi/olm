#include "driver.h"

struct commAddr {
    uintptr_t pFct; // int
    uintptr_t pPid; // int
    uintptr_t pAddr; // uintptr_t
    uintptr_t pSize; // size_t
    uintptr_t pValue; // ULONGLONG
    uintptr_t pKM; // response
    uintptr_t pEnd; // bool
};

struct respAddr {
    uintptr_t pBuff; // PVOID
    uintptr_t pStatus; // int
    uintptr_t pEnd; // bool
};

commAddr cAddr;
respAddr rAddr;


struct response {
    PVOID buffer;
    int status;
    bool end;
};

struct communication
{
    int fct; // 10 = Read process memory, 20 = Write process memory
    int pid;
    uintptr_t addr;
    SIZE_T size;
    ULONGLONG value;
    response KMresponse;
    bool end;
};

communication comm;

// ============================================================================
// Operation Codes (must match usermode DriverComm.hpp and kernel shared_defs.h)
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

//  req instance that will be use in the que 
typedef struct _req_Obj {
    volatile LONG Ready;       // 1 = request pending, 0 = request done
    volatile LONG uready;      // 1 = request pending, 0 = request done
    volatile LONG InUse;       // 0=free, 1=processing, 2=done
    volatile LONG InitDone;    // kernel = 1 when driver init complete (registry read, CR3 ready)
    int g_pid;
    req_op Op;
    uint64_t baseaddress;
    uint64_t Result;           // Result field for test and other operations
    PVOID TargetAddress;
    ULONG Size;
    PVOID buffer;
    NTSTATUS Status;
} Requests, * PreqEntry;

typedef struct _HolyQue {
    volatile LONG producer; // basically the usermode
    volatile LONG consumer; //kernel 
} holyque, * Pholyque;

typedef struct _HolyQue holyque;
