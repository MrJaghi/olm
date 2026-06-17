@echo off
REM ============================================================================
REM NeverTrace - Free Version Launcher (No Server/Heartbeat)
REM ============================================================================
REM This script:
REM 1. Runs the Spectre driver embedding Python script
REM 2. Builds the kernel mapper (NeverTrace-kernel)
REM 3. Builds the usermode cheat (NeverTrace-usermode)  
REM 4. Launches the usermode with proper arguments
REM ============================================================================

setlocal enabledelayedexpansion

echo ============================================================
echo NeverTrace - Free Version Build & Run Script
echo ============================================================
echo.

REM Check if running as Administrator
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [ERROR] This script must be run as Administrator!
    echo Please right-click and select "Run as Administrator"
    pause
    exit /b 1
)

echo [+] Running as Administrator...
echo.

REM Step 1: Embed Spectre Driver Binary
echo [*] Step 1: Embedding Spectre driver into cfg.h...
python embed_spectre_driver.py
if errorlevel 1 (
    echo [ERROR] Failed to embed Spectre driver
    echo Make sure you have compiled the SharedMemorySpectre driver first
    pause
    exit /b 1
)
echo.

REM Step 2: Build NeverTrace-kernel (Mapper)
echo [*] Step 2: Building NeverTrace-kernel...
if exist "NeverTrace.sln" (
    msbuild NeverTrace.sln /p:Configuration=Release /p:Platform=x64 /verbosity:minimal
    if errorlevel 1 (
        echo [ERROR] Failed to build NeverTrace-kernel
        pause
        exit /b 1
    )
) else if exist "NeverTrace-kernel\NeverTrace-kernel.vcxproj" (
    msbuild NeverTrace-kernel\NeverTrace-kernel.vcxproj /p:Configuration=Release /p:Platform=x64 /verbosity:minimal
    if errorlevel 1 (
        echo [ERROR] Failed to build NeverTrace-kernel
        pause
        exit /b 1
    )
) else (
    echo [WARNING] No solution or kernel project found, skipping kernel build
)
echo.

REM Step 3: Build NeverTrace-usermode
echo [*] Step 3: Building NeverTrace-usermode...
if exist "NeverTrace-usermode\NeverTrace-usermode.vcxproj" (
    msbuild NeverTrace-usermode\NeverTrace-usermode.vcxproj /p:Configuration=Release /p:Platform=x64 /verbosity:minimal
    if errorlevel 1 (
        echo [ERROR] Failed to build NeverTrace-usermode
        pause
        exit /b 1
    )
) else (
    echo [WARNING] No usermode project found, skipping usermode build
)
echo.

REM Step 4: Launch Usermode
echo [*] Step 4: Launching NeverTrace usermode...
echo.

if exist "NeverTrace-usermode\x64\Release\NeverTrace-usermode.exe" (
    echo [+] Starting NeverTrace...
    cd NeverTrace-usermode\x64\Release
    start NeverTrace-usermode.exe --securemode --legacyimg
    echo [+] NeverTrace launched successfully!
) else if exist "x64\Release\NeverTrace-usermode.exe" (
    echo [+] Starting NeverTrace...
    cd x64\Release
    start NeverTrace-usermode.exe --securemode --legacyimg
    echo [+] NeverTrace launched successfully!
) else (
    echo [WARNING] Could not find NeverTrace-usermode.exe
    echo Searching for executable...
    dir /s /b NeverTrace-usermode.exe 2>nul
)

echo.
echo ============================================================
echo Done! Check the game window for the cheat overlay.
echo ============================================================
pause
