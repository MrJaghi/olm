#!/usr/bin/env python3
"""
NeverTrace - Spectre Driver Embedding Helper

This script:
1. Reads the compiled SharedMemorySpectre kernel driver (.sys file)
2. Converts it to a C++ byte array format
3. Embeds it into NeverTrace-kernel/include/cfg.h
4. Prepares the build environment for NeverTrace

Usage:
    python embed_spectre_driver.py [path_to_kernel.sys]

If no path is provided, it will look for common locations.
"""

import os
import sys
import glob
import re
from pathlib import Path

# Configuration
WORKSPACE = Path(__file__).parent.absolute()
SPECTRE_DRIVER_PATHS = [
    WORKSPACE / "SharedMemorySpectre-main" / "x64" / "Release" / "KernelMode.sys",
    WORKSPACE / "SharedMemorySpectre-main" / "x64" / "Debug" / "KernelMode.sys",
    WORKSPACE / "SharedMemorySpectre-main" / "KernelMode.sys",
    WORKSPACE / "bin" / "KernelMode.sys",
]
CFG_HEADER_PATH = WORKSPACE / "NeverTrace-kernel" / "include" / "cfg.h"

def find_driver_binary():
    """Find the Spectre driver binary in common locations."""
    # Check if a path was provided as argument
    if len(sys.argv) > 1:
        provided_path = Path(sys.argv[1])
        if provided_path.exists() and provided_path.is_file():
            print(f"[+] Using provided driver path: {provided_path}")
            return provided_path
        else:
            print(f"[-] Provided path does not exist: {provided_path}")
    
    # Search in common locations
    for path in SPECTRE_DRIVER_PATHS:
        if path.exists():
            print(f"[+] Found driver at: {path}")
            return path
    
    # Try to find any .sys file in the SharedMemorySpectre directory
    spectre_dir = WORKSPACE / "SharedMemorySpectre-main"
    if spectre_dir.exists():
        sys_files = list(spectre_dir.rglob("*.sys"))
        if sys_files:
            print(f"[+] Found .sys files: {[str(f) for f in sys_files]}")
            return sys_files[0]
    
    print("[-] Could not find KernelMode.sys")
    print("[!] Please compile the SharedMemorySpectre driver first or provide the path:")
    print("    python embed_spectre_driver.py path/to/KernelMode.sys")
    return None

def read_binary_as_hex_array(binary_path: Path) -> str:
    """Read a binary file and convert it to a C++ hex array string."""
    with open(binary_path, 'rb') as f:
        data = f.read()
    
    # Format as hex array with 16 bytes per line
    lines = []
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_values = ', '.join(f'0x{b:02X}' for b in chunk)
        # Pad shorter lines
        if len(chunk) < 16:
            hex_values += ',' * ((16 - len(chunk)) * 4 - 1)
        lines.append(f'\t\t{hex_values},')
    
    return '\n'.join(lines)

def embed_in_cfg_header(hex_array: str, driver_path: Path):
    """Embed the hex array into cfg.h, replacing the existing image array."""
    if not CFG_HEADER_PATH.exists():
        print(f"[-] cfg.h not found at: {CFG_HEADER_PATH}")
        return False
    
    with open(CFG_HEADER_PATH, 'r', encoding='utf-8') as f:
        content = f.read()
    
    # Find and replace the image array
    # Pattern matches from "static std::vector<uint8_t> image = {" to the closing "};"
    pattern = r'(static std::vector<uint8_t> image\s*=\s*\{).*?(\};)'
    replacement = f'\\1\n{hex_array}\n\t\\2'
    
    new_content = re.sub(pattern, replacement, content, flags=re.DOTALL)
    
    if new_content == content:
        print("[-] Failed to find image array in cfg.h")
        return False
    
    with open(CFG_HEADER_PATH, 'w', encoding='utf-8') as f:
        f.write(new_content)
    
    print(f"[+] Successfully embedded {driver_path.name} ({len(hex_array.split())} bytes) into cfg.h")
    return True

def update_shared_defs():
    """Ensure shared_defs.h has compatible definitions with Spectre driver."""
    shared_defs_path = WORKSPACE / "NeverTrace-kernel" / "shared_defs.h"
    
    if not shared_defs_path.exists():
        print(f"[-] shared_defs.h not found at: {shared_defs_path}")
        return False
    
    with open(shared_defs_path, 'r', encoding='utf-8') as f:
        content = f.read()
    
    # Check if we need to add missing operation codes
    required_ops = {
        'OP_R': '1',
        'OP_W': '2', 
        'OP_A': '3',
        'OP_CR3': '4',
        'OP_PEB': '31',
        'OP_BASE': '51',
        'OP_MODULE': '52',
        'OP_EXIT': '420'
    }
    
    missing_ops = []
    for op_name, op_value in required_ops.items():
        if f'#define {op_name}' not in content:
            missing_ops.append(f'#define {op_name}\t{op_value}')
    
    if missing_ops:
        # Add missing defines after the first #define
        insert_pos = content.find('#define')
        if insert_pos != -1:
            # Find end of line
            end_of_line = content.find('\n', insert_pos) + 1
            new_defines = '\n'.join(missing_ops) + '\n'
            content = content[:end_of_line] + new_defines + content[end_of_line:]
            
            with open(shared_defs_path, 'w', encoding='utf-8') as f:
                f.write(content)
            print(f"[+] Added missing operation codes to shared_defs.h")
    else:
        print("[+] shared_defs.h already has all required operation codes")
    
    return True

def check_spectre_compatibility():
    """Check if the Spectre driver structures match what NeverTrace expects."""
    print("\n[*] Checking Spectre driver compatibility...")
    
    # Check Ustruct.h for matching structures
    ustruct_path = WORKSPACE / "SharedMemorySpectre-main" / "Ustruct.h"
    if ustruct_path.exists():
        with open(ustruct_path, 'r', encoding='utf-8') as f:
            ustruct_content = f.read()
        
        # Verify key structures exist
        required_structs = ['Requests', 'req_op', 'holyque']
        found_structs = [s for s in required_structs if s in ustruct_content]
        
        if len(found_structs) == len(required_structs):
            print(f"[+] All required structures found in Ustruct.h")
        else:
            missing = set(required_structs) - set(found_structs)
            print(f"[!] Missing structures in Ustruct.h: {missing}")
    
    # Check communication.hpp for operation handlers
    comm_path = WORKSPACE / "SharedMemorySpectre-main" / "communication.hpp"
    if comm_path.exists():
        with open(comm_path, 'r', encoding='utf-8') as f:
            comm_content = f.read()
        
        # Verify operation handlers
        required_handlers = ['op_r', 'op_w', 'op_base', 'op_module', 'op_exit', 'op_cr3', 'op_peb']
        found_handlers = [h for h in required_handlers if h in comm_content]
        
        if len(found_handlers) == len(required_handlers):
            print(f"[+] All required operation handlers found in communication.hpp")
        else:
            missing = set(required_handlers) - set(found_handlers)
            print(f"[!] Missing handlers in communication.hpp: {missing}")
    
    print("[+] Compatibility check complete")

def main():
    print("=" * 60)
    print("NeverTrace - Spectre Driver Embedding Helper")
    print("=" * 60)
    print()
    
    # Find the driver binary
    driver_path = find_driver_binary()
    if not driver_path:
        sys.exit(1)
    
    # Read and convert to hex array
    print(f"\n[*] Reading driver binary: {driver_path}")
    try:
        hex_array = read_binary_as_hex_array(driver_path)
        print(f"[+] Read {len(hex_array.split()) // 2} bytes from driver")
    except Exception as e:
        print(f"[-] Error reading driver: {e}")
        sys.exit(1)
    
    # Embed in cfg.h
    print(f"\n[*] Embedding driver into cfg.h...")
    if not embed_in_cfg_header(hex_array, driver_path):
        sys.exit(1)
    
    # Update shared_defs.h if needed
    print(f"\n[*] Updating shared_defs.h...")
    update_shared_defs()
    
    # Check compatibility
    check_spectre_compatibility()
    
    print("\n" + "=" * 60)
    print("[+] Embedding complete!")
    print("=" * 60)
    print("\nNext steps:")
    print("1. Build NeverTrace-kernel project in Visual Studio")
    print("2. Ensure you have admin privileges when running the mapper")
    print("3. Make sure target process (cs2.exe) is running")
    print("\nNote: The embedded driver is specific to this build.")
    print("      If you recompile the Spectre driver, run this script again.")
    print()

if __name__ == "__main__":
    main()
