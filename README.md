# NeverTrace - Advanced Anti-Cheat Bypass

**Version:** 1.0.0.0  
**Author:** MrLoser (Ali)  
**License:** For educational purposes only

## ⚠️ Disclaimer

This project is for **educational and research purposes only**. The authors are not responsible for any misuse of this software. Always respect game terms of service and applicable laws.

## 📋 Features

- **Shared Memory Communication**: Ultra-fast kernel-user mode communication via MDL-mapped shared memory
- **Spectre Driver Mode**: Uses SharedMemorySpectre driver for memory operations (free version supported)
- **CR3 Bypass**: Advanced technique to bypass kernel protections
- **Registry-based Setup**: Secure configuration via Windows Registry
- **Auto-Mapper Integration**: Seamless driver loading with built-in mapper support
- **Driver Health Check**: Automatic testing of driver connectivity before operations
- **Hypervisor Detection**: Warns if Hyper-V or other hypervisors are interfering

## 📁 Project Structure

```
NeverTrace/
├── NeverTrace-kernel/          # Kernel-mode components and mapper
│   ├── shared_defs.h           # Shared definitions (MUST MATCH across all modules)
│   ├── intel_driver.cpp        # Intel driver exploitation
│   ├── kdmapper.cpp            # Kernel DMA mapper
│   └── ...
├── NeverTrace-usermode/        # User-mode client
│   ├── Core/
│   │   ├── DriverComm.hpp      # Driver communication (MUST MATCH kernel)
│   │   ├── MemoryMgr.cpp       # Memory management
│   │   └── ...
│   └── ...
├── SharedMemorySpectre-main/   # Spectre driver source
│   ├── Ustruct.h               # Driver structures (MUST MATCH kernel/usermode)
│   ├── driver.cpp              # Main driver logic
│   └── ...
├── run_nevertrace.bat          # Automated loader script
├── mapper.exe                  # Driver mapper binary (provide separately)
└── NeverTrace.sys              # Compiled driver (provide separately)
```

## 🔧 Requirements

- **OS:** Windows 10/11 (64-bit)
- **Admin Rights:** Required for driver loading
- **Test Signing Mode:** Must be enabled (`bcdedit /set testsigning on`)
- **Hyper-V:** Should be disabled for best results (`bcdedit /set hypervisorlaunchtype off`)
- **Visual Studio:** For building from source (VS 2019/2022 recommended)
- **WDK:** Windows Driver Kit for kernel compilation

## 🚀 Quick Start

### 1. Prepare Files

Place the following files in the main directory:
- `NeverTrace.sys` - Compiled driver
- `mapper.exe` - Driver mapper tool

### 2. Enable Test Signing Mode (Requires Reboot)

```cmd
bcdedit /set testsigning on
bcdedit /set hypervisorlaunchtype off  # Recommended for stability
```
**Reboot your system after running these commands.**

### 3. Run the Loader

Execute `run_nevertrace.bat` **as Administrator**:

```cmd
Right-click run_nevertrace.bat → Run as Administrator
```

The script will:
1. ✅ Verify all required files exist
2. ✅ Create config folder (`Documents\NeverTrace`)
3. ✅ Locate the driver file (searches current dir, `driver/`, `drivers/`)
4. ✅ Check if driver is already loaded
5. ✅ Execute mapper to load the driver
6. ✅ Wait for driver initialization
7. ✅ Launch NeverTrace client

### 4. Verify Driver Status

The loader includes automatic health checks:
- If driver is already running, it skips mapper execution
- Tests connection via `op_test` operation
- Reports detailed error messages on failure

## 🔨 Building from Source

### Kernel Driver

```bash
cd NeverTrace-kernel
# Open NeverTrace-kernel.sln in Visual Studio
# Build → Release | x64
```

### User-mode Client

```bash
cd NeverTrace-usermode
# Open NeverTrace-usermode.sln in Visual Studio
# Build → Release | x64
```

### Spectre Driver (Optional - if modifying)

```bash
cd SharedMemorySpectre-main
# Open project in Visual Studio with WDK
# Build → Release | x64
```

## 🛠️ Synchronization Guide

**CRITICAL:** The following files MUST have identical structure definitions:

| File | Purpose |
|------|---------|
| `NeverTrace-kernel/shared_defs.h` | Kernel-side definitions |
| `NeverTrace-usermode/Core/DriverComm.hpp` | User-mode definitions |
| `SharedMemorySpectre-main/Ustruct.h` | Driver definitions |

### Key Structures

#### Operation Codes (`req_op` enum)
```cpp
op_idle   = 0     // No operation
op_r      = 1     // Read memory
op_w      = 2     // Write memory
op_a      = 3     // Handshake (returns 212)
op_cr3    = 4     // Get CR3 value
op_peb    = 31    // Get PEB address
op_base   = 51    // Get module base address
op_module = 52    // Get module by name
op_test   = 999   // Test connection (NEW!)
op_exit   = 420   // Unload driver
```

#### Request Structure (`_req_Obj`)
```cpp
typedef struct _req_Obj {
    volatile LONG Ready;       // User sets to 1 to send command
    volatile LONG uready;      // Kernel sets to 1 when response ready
    volatile LONG InUse;       // Lock flag (0=free, 1=processing, 2=done)
    volatile LONG InitDone;    // Kernel sets to 1 when initialized
    int          g_pid;        // Target process ID
    req_op       Op;           // Operation code
    uint64_t     baseaddress;  // Result for op_base
    uint64_t     Result;       // Result for op_test and others
    PVOID        TargetAddress;// Target memory address
    ULONG        Size;         // Size for read/write
    PVOID        buffer;       // Data buffer
    LONG         Status;       // NTSTATUS result
} Requests;
```

## 🐛 Troubleshooting

### Common Issues

#### ❌ "Mapper failed (exit -1)"
**Causes:**
- Not running as Administrator
- Antivirus blocked the mapper/driver
- Invalid driver signature
- Hypervisor interference

**Solutions:**
1. Run `run_nevertrace.bat` as Administrator
2. Disable antivirus temporarily or add exclusions
3. Ensure test signing mode is enabled
4. Disable Hyper-V: `bcdedit /set hypervisorlaunchtype off` then reboot

#### ❌ "Failed to write Spectre driver to temp"
**Causes:**
- Missing `NeverTrace.sys` file
- Incorrect file path
- Permission issues

**Solutions:**
1. Place `NeverTrace.sys` in the same folder as `run_nevertrace.bat`
2. Or create a `driver/` subfolder and place it there
3. Check file permissions

#### ❌ "Hypervisor: Present"
**Impact:** May cause instability or detection

**Solution:**
```cmd
bcdedit /set hypervisorlaunchtype off
# Then reboot
```

#### ❌ Driver not responding / timeout
**Causes:**
- Mismatched structure definitions
- Driver failed to initialize
- Registry keys not written

**Solutions:**
1. Verify all three header files match exactly
2. Check Windows Event Viewer for driver errors
3. Manually verify registry keys exist at:
   `HKLM\SYSTEM\CurrentControlSet\Services\Sys64x\Config`

### Testing Driver Connection

The new `op_test` operation allows you to verify driver connectivity:

```cpp
// Example usage in user-mode
req.Op = op_test;
req.Ready = 1;
// Wait for kernel response
while (!req.uready) { YieldProcessor(); }
// If req.Result == 1, driver is online and responsive
```

## 📝 Registry Configuration

The driver uses the following registry keys for communication:

| Key | Type | Description |
|-----|------|-------------|
| `oPid` | DWORD | User-mode process PID |
| `oAddr` | QWORD | Address of shared memory buffer |

**Location:** `HKLM\SYSTEM\CurrentControlSet\Services\Sys64x\Config`

## 🔒 Security Notes

- All communication is via shared memory (no IOCTL overhead)
- Registry keys are cleaned up on exit
- Driver unloads cleanly via `op_exit` command
- No persistent files left after execution (except config)

## 📞 Support

For issues related to:
- **Build errors:** Check that WDK and VS are properly installed
- **Runtime errors:** Review troubleshooting section above
- **Sync issues:** Verify all header files match exactly

## 📄 License

Educational use only. Do not use in production or for cheating in online games.

---

**Made with ❤️ by MrLoser (Ali)**
