#pragma once
#include "driver.h"
#include "Ustruct.h"
#include "registry.hpp"
#include "memory.hpp"
#include "cr3bypass/cr3.h"
#include "cr3bypass/structs.h"

// OperationType enum is already defined in Ustruct.h as _req_op
// No need to redefine it here

#ifdef ALLOCATE_GLOBALS
    // Define variables - only in one .cpp file (driver.cpp)
    OBJECT_ATTRIBUTES objAttr; 
    OBJECT_ATTRIBUTES objAttr2; 
    HANDLE hakevent = NULL;
    PMDL mdl = NULL;
    PVOID kernelMappedAddress = NULL;
    PEPROCESS targetProcess = NULL;
    PreqEntry req = NULL;
#else
    // Declare variables as extern for other files
    extern OBJECT_ATTRIBUTES objAttr; 
    extern OBJECT_ATTRIBUTES objAttr2; 
    extern HANDLE hakevent;
    extern PMDL mdl;
    extern PVOID kernelMappedAddress;
    extern PEPROCESS targetProcess;
    extern PreqEntry req;
#endif


namespace usermode {
    NTSTATUS MdlBoss(
        PVOID UserBuffer,
        SIZE_T Size,
        PEPROCESS Process,
        PMDL* OutMdl,
        PVOID* KernelMappedAddress
    ) {
        PMDL mdl = NULL;
        PVOID kernelAddress = NULL;
        ULONG_PTR processCr3 = GetProcessCr3(Process);
        ULONG_PTR userVa = (ULONG_PTR)UserBuffer;
        ULONG pageCount = ADDRESS_AND_SIZE_TO_SPAN_PAGES(userVa, Size);

        if (!UserBuffer || !Size || !OutMdl || !KernelMappedAddress || !Process) {
            return STATUS_INVALID_PARAMETER;
        }
printfx("[+] MdlBoss: UserBuffer: %p, Size: %zu, Process: %p\n", UserBuffer, Size, Process);
        // Allocate MDL with space for the PFN array
        mdl = IoAllocateMdl(NULL, Size, FALSE, FALSE, NULL);
        if (!mdl) {
            return STATUS_INSUFFICIENT_RESOURCES;
        }
printfx("[+] MdlBoss: MDL allocated: %p\n", mdl);
        // Manually populate MDL fields
        mdl->StartVa = (PVOID)(userVa & ~(PAGE_SIZE - 1)); // Page-aligned VA
        mdl->ByteOffset = userVa & (PAGE_SIZE - 1);         // Offset within the first page
        mdl->ByteCount = Size;                               // Total buffer size
        mdl->MdlFlags |= MDL_PAGES_LOCKED;                   // Pretend pages are locked (RISKY)

printfx("[+] MdlBoss: MDL fields populated\n");
        // Get the PFN array from the MDL
        PPFN_NUMBER pfns = (PPFN_NUMBER)(mdl + 1);

        // Translate each page's VA to PA using the target process's CR3
printfx("[+] MdlBoss: Translating VA to PA\n");
        for (ULONG i = 0; i < pageCount; i++) {
            ULONG_PTR currentVa = userVa + (i * PAGE_SIZE);
            ULONG_PTR pa = TranslateLinearAddress2(processCr3, currentVa);

            if (!pa) {
                IoFreeMdl(mdl);
                return STATUS_UNSUCCESSFUL;
            }

            pfns[i] = (PFN_NUMBER)(pa >> PAGE_SHIFT); // Store PFN in the MDL
        }
       
        // Map the MDL to kernel address space
printfx("[+] MdlBoss: Mapping MDL to kernel address space\n");
        __try {
            kernelAddress = MmMapLockedPagesSpecifyCache(
                mdl,
                KernelMode,
                MmNonCached,
                NULL,
                FALSE,
                NormalPagePriority
            );
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
printfx("[-] Exception while mapping MDL: %x\n", GetExceptionCode());
            IoFreeMdl(mdl);
            return GetExceptionCode();
        }

        if (!kernelAddress) {
printfx("[-] Failed to map MDL to kernel address space\n");
            IoFreeMdl(mdl);
            return STATUS_INSUFFICIENT_RESOURCES;
        }
printfx("[+] MdlBoss: MDL mapped to kernel address space: %p\n", kernelAddress);

        *OutMdl = mdl;
        *KernelMappedAddress = kernelAddress;
        return STATUS_SUCCESS;
    }

    NTSTATUS updateAddr() {
    
        NTSTATUS status = PsLookupProcessByProcessId((HANDLE)oPid, &targetProcess);

        if (!NT_SUCCESS(status)) {
            return status;
        }

        // Map user buffer using physical addresses from target process's CR3
        status = MdlBoss((PVOID)oAddr, sizeof(holyque), targetProcess, &mdl, &kernelMappedAddress);

        if (NT_SUCCESS(status)) {
            __try {
                req = (PreqEntry)kernelMappedAddress;




            }
            __except (EXCEPTION_EXECUTE_HANDLER) {
                status = GetExceptionCode();
            }

            // Cleanup
          
        }
        ObDereferenceObject(targetProcess);
        

        return status;
    }


    // read whole UM structure (otherwise you'll have 2/3 read usermode before executing the one for the game)
 
    template <typename T>
    T read(uintptr_t address) {
        SIZE_T WByte;
        T value;

        NTSTATUS status = ReadProcessMemory(
            reinterpret_cast<HANDLE>(oPid),
            reinterpret_cast<PVOID>(address),
            &value,
            sizeof(T),
            &WByte
        );
        if (!NT_SUCCESS(status)) { return NULL; }

        return value;
    }

  

 

    // Connection initlisation with usermode
    NTSTATUS InitializeCommunication() {
        NTSTATUS status = ReadRegistryADDR();
        if (!NT_SUCCESS(status)) {
            printfx("Failed to read Addr from registry\n");
            return status;
        }

        status = ReadRegistryPID();
        if (!NT_SUCCESS(status)) {
            printfx("Failed to read PID from registry\n");
            return status;
        }
        //remove traces
           
       

        status = usermode::updateAddr();
if (!NT_SUCCESS(status)) {
            printfx("Failed to update Addr\n");
return status;
}
printfx("[+] successfully Mapped\n");

        printfx("[+] req: %d\n", req->Op);
         
        return status;
    }
    void exit() {

         printfx("Goodbye ! \n");
 
         MmUnmapLockedPages(kernelMappedAddress, mdl);
         IoFreeMdl(mdl);

        
    }
}

// Minimal PEB/LDR for GetModuleBase by name (op_module)
typedef struct _PEB_LDR_DATA_MIN {
    ULONG Length;
    BOOLEAN Initialized;
    PVOID SsHandle;
    LIST_ENTRY InLoadOrderModuleList;
    LIST_ENTRY InMemoryOrderModuleList;
    LIST_ENTRY InInitializationOrderModuleList;
} PEB_LDR_DATA_MIN, * PPEB_LDR_DATA_MIN;

typedef struct _PEB_MIN {
    BOOLEAN InheritedAddressSpace;
    BOOLEAN ReadImageFileExecOptions;
    BOOLEAN BeingDebugged;
    BOOLEAN BitField;
    PVOID Mutant;
    PVOID ImageBaseAddress;
    PPEB_LDR_DATA_MIN Ldr;
} PEB_MIN, * PPEB_MIN;

namespace game {
ULONG_PTR cr3 = 0;
    void _cr3() {
        EXPORTS::ps_lookup_process_by_process_id((HANDLE)req->g_pid, &GLOBAL_UEX->TargetProcess);
        cr3 = dirbase_from_base_address((void*)(PsGetProcessSectionBaseAddress)(GLOBAL_UEX->TargetProcess));
        InterlockedExchange(&req->uready, 1);

    }
    void _baseAddress() {

       EXPORTS::ps_lookup_process_by_process_id((HANDLE)req->g_pid, &GLOBAL_UEX2->TargetProcess);
       req->baseaddress = (UINT64) EXPORTS::ps_get_process_section_base_address(GLOBAL_UEX2->TargetProcess);
 
        InterlockedExchange(&req->uready, 1);
 
    }
    void _peb() {
req->buffer = (void*)EXPORTS::ps_get_process_peb(GLOBAL_UEX->TargetProcess);
InterlockedExchange(&req->uready, 1);
    }
    void _moduleBase() {
        req->baseaddress = 0;
        PEPROCESS TargetProcess = nullptr;
        NTSTATUS status = EXPORTS::ps_lookup_process_by_process_id((HANDLE)req->g_pid, &TargetProcess);
        if (!NT_SUCCESS(status) || !TargetProcess || !req->buffer) {
            InterlockedExchange(&req->uready, 1);
            return;
        }
        PVOID PebPtr = EXPORTS::ps_get_process_peb(TargetProcess);
        if (!PebPtr) {
            ObDereferenceObject(TargetProcess);
            InterlockedExchange(&req->uready, 1);
            return;
        }
        PEB_MIN PebLocal = { 0 };
        SIZE_T bytes = 0;
        status = MmCopyVirtualMemory(TargetProcess, PebPtr, PsGetCurrentProcess(), &PebLocal, sizeof(PEB_MIN), KernelMode, &bytes);
        if (!NT_SUCCESS(status) || bytes != sizeof(PEB_MIN) || !PebLocal.Ldr) {
            ObDereferenceObject(TargetProcess);
            InterlockedExchange(&req->uready, 1);
            return;
        }
        PEB_LDR_DATA_MIN LdrLocal = { 0 };
        status = MmCopyVirtualMemory(TargetProcess, PebLocal.Ldr, PsGetCurrentProcess(), &LdrLocal, sizeof(PEB_LDR_DATA_MIN), KernelMode, &bytes);
        if (!NT_SUCCESS(status) || bytes != sizeof(PEB_LDR_DATA_MIN)) {
            ObDereferenceObject(TargetProcess);
            InterlockedExchange(&req->uready, 1);
            return;
        }
        PLIST_ENTRY Head = &LdrLocal.InLoadOrderModuleList;
        PLIST_ENTRY Cur = LdrLocal.InLoadOrderModuleList.Flink;
        const char* wantName = (const char*)req->buffer;
        for (ULONG i = 0; i < 512; i++) {
            if (Cur == Head || !Cur) break;
            LDR_DATA_TABLE_ENTRYs Entry = { 0 };
            PLDR_DATA_TABLE_ENTRYs EntryPtr = CONTAINING_RECORD(Cur, LDR_DATA_TABLE_ENTRYs, InLoadOrderModuleList);
            status = MmCopyVirtualMemory(TargetProcess, EntryPtr, PsGetCurrentProcess(), &Entry, sizeof(LDR_DATA_TABLE_ENTRYs), KernelMode, &bytes);
            if (!NT_SUCCESS(status) || bytes != sizeof(LDR_DATA_TABLE_ENTRYs)) {
                Cur = Entry.InLoadOrderModuleList.Flink;
                continue;
            }
            if (Entry.BaseDllName.Buffer && Entry.BaseDllName.Length > 0 && Entry.BaseDllName.Length <= 512) {
                WCHAR buf[264] = { 0 };
                SIZE_T copyLen = Entry.BaseDllName.Length;
                if (copyLen > sizeof(buf) - sizeof(WCHAR)) copyLen = sizeof(buf) - sizeof(WCHAR);
                status = MmCopyVirtualMemory(TargetProcess, Entry.BaseDllName.Buffer, PsGetCurrentProcess(), buf, copyLen, KernelMode, &bytes);
                if (NT_SUCCESS(status) && bytes > 0) {
                    buf[bytes / sizeof(WCHAR)] = L'\0';
                    char ansi[260] = { 0 };
                    for (USHORT j = 0; j < 259 && buf[j]; j++) ansi[j] = (char)buf[j];
                    if (_stricmp(ansi, wantName) == 0 && Entry.DllBase && Entry.SizeOfImage > 0) {
                        req->baseaddress = (UINT64)Entry.DllBase;
                        ObDereferenceObject(TargetProcess);
                        InterlockedExchange(&req->uready, 1);
                        return;
                    }
                }
            }
            Cur = Entry.InLoadOrderModuleList.Flink;
        }
        ObDereferenceObject(TargetProcess);
        InterlockedExchange(&req->uready, 1);
    }
    NTSTATUS read() {
        NTSTATUS status = STATUS_SUCCESS;

 
        
        SIZE_T WByte;
        PVOID value = 0;
req->buffer = 0;
          status = ReadProcessMemory(cr3,
            reinterpret_cast<HANDLE>(req->g_pid),
            reinterpret_cast<PVOID>(req->TargetAddress),
            &value,
            req->Size,
            &WByte
        );
 // printfx("[+] PID : %d\n", req->g_pid);
 // printfx("[+] Read value: %p\n", value);

 req->buffer = value;

         InterlockedExchange(&req->uready, 1);

        return status;
    }

    NTSTATUS write() {
        SIZE_T WByte;
        PVOID value = reinterpret_cast<PVOID>(comm.value);

        NTSTATUS status = WriteProcessMemory( cr3,
            reinterpret_cast<HANDLE>(req->g_pid),
            reinterpret_cast<PVOID>(req->TargetAddress),
            &value,
            req->Size,
            &WByte
        );
        if (!NT_SUCCESS(status)) { return status; }
 
        InterlockedExchange(&req->uready, 1);

        return status;
    };
}
