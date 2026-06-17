@echo off
setlocal EnableDelayedExpansion

:: تنظیمات اولیه
set "APP_NAME=NeverTrace"
set "VERSION=1.0.0.0"
set "DRIVER_NAME=NeverTrace.sys"
set "MAPPER_NAME=mapper.exe"
set "CONFIG_DIR=%USERPROFILE%\Documents\NeverTrace"

:: رنگ‌ها برای خروجی زیباتر
set "GREEN=[+]"
set "RED=[X]"
set "YELLOW=[!]"
set "BLUE=[i]"

title %APP_NAME% Loader v%VERSION%

echo.
echo ==========================================
echo   %APP_NAME% v%VERSION% by MrLoser(Ali)
echo ==========================================
echo.

:: 1. بررسی وجود فایل‌های حیاتی
if not exist "%APP_NAME%.exe" (
    echo %RED% Critical Error: %APP_NAME%.exe not found in current directory!
    goto END
)

if not exist "%MAPPER_NAME%" (
    echo %RED% Critical Error: %MAPPER_NAME% not found! Please ensure the mapper is in the same folder.
    goto END
)

:: 2. ایجاد پوشه کانفیگ اگر وجود ندارد
if not exist "%CONFIG_DIR%" (
    echo %BLUE% Creating config folder: %CONFIG_DIR%
    mkdir "%CONFIG_DIR%"
)

:: 3. جستجو و آماده‌سازی درایور
echo %BLUE% Searching for driver (%DRIVER_NAME%)...

set "DRIVER_PATH="

:: اولویت 1: جستجو در پوشه جاری
if exist "%DRIVER_NAME%" (
    set "DRIVER_PATH=%CD%\%DRIVER_NAME%"
    echo %GREEN% Found driver in current directory.
    goto DRIVER_FOUND
)

:: اولویت 2: جستجو در پوشه 'driver' یا 'drivers'
if exist "driver\%DRIVER_NAME%" (
    set "DRIVER_PATH=%CD%\driver\%DRIVER_NAME%"
    echo %GREEN% Found driver in 'driver' subfolder.
    goto DRIVER_FOUND
)

if exist "drivers\%DRIVER_NAME%" (
    set "DRIVER_PATH=%CD%\drivers\%DRIVER_NAME%"
    echo %GREEN% Found driver in 'drivers' subfolder.
    goto DRIVER_FOUND
)

:: اگر درایور پیدا نشد
echo %RED% Error: Driver file (%DRIVER_NAME%) not found!
echo %YELLOW% Please place the compiled .sys file in the same folder as this script or in a 'driver' folder.
goto END

:DRIVER_FOUND
echo %GREEN% Driver path resolved: %DRIVER_PATH%

:: 4. بررسی وضعیت درایور (آیا قبلاً لود شده است؟)
echo %BLUE% Checking Driver Status...
sc query NeverTrace > nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo %YELLOW% Driver service 'NeverTrace' exists. Checking state...
    sc query NeverTrace | find "RUNNING" > nul
    if %ERRORLEVEL% EQU 0 (
        echo %GREEN% Driver is already RUNNING. Skipping mapper launch.
        echo %BLUE% Launching %APP_NAME% directly...
        goto LAUNCH_APP
    ) else (
        echo %YELLOW% Driver service exists but is stopped. Attempting to start via Mapper...
    )
) else (
    echo %BLUE% Driver service not found. Mapper will install and load it.
)

:: 5. اجرای مپر
echo %BLUE% Launching Mapper to load driver...
echo %YELLOW% Ensure you are running this script as Administrator!

:: اجرای مپر با مسیر کامل درایور
:: نکته: مپر شما باید بتواند آرگومان مسیر فایل را دریافت کند.
:: اگر مپر شما فقط نام فایل را می‌گیرد، خط زیر را به '%MAPPER_NAME% %DRIVER_NAME%' تغییر دهید.
start /wait "%MAPPER_NAME%" "%DRIVER_PATH%"

if %ERRORLEVEL% NEQ 0 (
    echo %RED% Mapper failed with exit code %ERRORLEVEL%.
    echo %YELLOW% Possible reasons:
    echo   - Running without Administrator privileges.
    echo   - Antivirus blocked the mapper/driver.
    echo   - Invalid driver signature or incompatible Windows version.
    echo   - Hypervisor interference (Check logs for 'Hypervisor: Present').
    goto END
)

echo %GREEN% Mapper executed successfully.

:: تأخیر کوتاه برای اطمینان از لود شدن کامل درایور قبل از اجرای کلاینت
timeout /t 2 /nobreak > nul

:LAUNCH_APP
echo %BLUE% Launching %APP_NAME%...
echo.

:: اجرای برنامه اصلی
start "" "%APP_NAME%.exe"

echo %GREEN% %APP_NAME% launched. Check the application window for status.
echo.

:END
echo ==========================================
echo Press any key to exit loader...
pause > nul
exit
