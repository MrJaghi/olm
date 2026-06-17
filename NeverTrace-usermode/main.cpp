#include "Core/Cheats.h"
#include "Offsets/Offsets.h"
#include "Resources/Language.h"
#include "Core/Init_Heartbeat_Free.h"
#include "Config/ConfigSaver.h"
// #include <initguid.h> // Must be before headers that define GUIDs
#include "Helpers/Logger.h"
#include "Helpers/UIAccess.h"
#include "vmaware.hpp"
#include "Helpers/AntiDebug.h"
#include <filesystem>
#include <KnownFolders.h>
#include <ShlObj.h>

#define _CRT_SECURE_NO_WARNINGS

using namespace std;

namespace fs = filesystem;
string fileName;
bool secureMode, legacyImg, forceprefs;

void Cheat();
bool CheckArg(const int&, char**, const std::string&);

int main(int argc, char* argv[])
{
    try {
        if (VM::detect()) {
            while (true) {}
        }
        secureMode = CheckArg(argc, argv, "securemode");
        legacyImg = CheckArg(argc, argv, "legacyimg");
        forceprefs = CheckArg(argc, argv, "forceprefs");

        // Enable high-resolution timer for accurate sleep
        timeBeginPeriod(1);

        HANDLE hMutex = CreateMutexA(NULL, TRUE, "NeverTrace-Usermode-Singleton");

        DWORD err = PrepareForUIAccess();
        if (err != ERROR_SUCCESS)
        {
            Log::Error("Failed to elevate to UIAccess.");
            return -1;
        }
        if (!Init::Verify::CheckAntiCheatClosed())
        {
            Log::Error("Anti-cheat detected");
            return -1;
        }

        Cheat();
        
        // Restore timer resolution
        timeEndPeriod(1);
    }
    catch (const std::exception& e) {
        std::string err = std::string("CRITICAL EXCEPTION: ") + e.what();
        Log::Error(err);
        MessageBoxA(NULL, err.c_str(), "Cheat Error", MB_ICONERROR);
        return -1;
    }
    catch (...) {
        Log::Error("CRITICAL UNKNOWN EXCEPTION (0xE06D7363)");
        MessageBoxA(NULL, "Unknown Exception Occurred", "Cheat Error", MB_ICONERROR);
        return -1;
    }
	return 0;
}

bool CheckArg(const int& argc, char** argv, const std::string& value)
{
    if (!argv) return false;
	for (size_t i = 0; i < argc; i++)
	{
        if (!argv[i]) continue;
		std::string arg = argv[i];
		if (arg == "--" + value || arg == "/" + value)
			return true;
	}
	return false;
}

void Cheat()
{
    ShowWindow(GetConsoleWindow(), SW_HIDE);
    int tryCount = 0;
	//Init::Verify::RandTitle();

	Log::Custom(R"LOGO()LOGO", 13);
    Log::Info(MenuConfig::name + " v" + MenuConfig::version + " by " + MenuConfig::author);

    if (!Init::Verify::CheckWindowVersion())
        Log::Warning("Your os is unsupported, bugs may occurred");

	char documentsPath[MAX_PATH];
	if (SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, 0, documentsPath) != S_OK)
		Log::Error("Failed to get the Documents folder path");

	MenuConfig::docPath = documentsPath;
	MenuConfig::path = MenuConfig::docPath + "\\NeverTrace";
	try
	{
		if (fs::exists(MenuConfig::docPath + "\\Adobe Software Data"))
			fs::rename(MenuConfig::docPath + "\\Adobe Software Data", MenuConfig::path);

		try
		{
			fs::create_directories(MenuConfig::path + "\\Data");
			Log::Fine("Config folder connected: " + MenuConfig::path);
		}
		catch (std::exception error)
		{
			Log::Error(error.what());
		}

		if (fs::exists(MenuConfig::path + "\\default.cfg"))
			MenuConfig::defaultConfig = true;

		Misc::Layout = Misc::DetectKeyboardLayout();
	}
	catch (const std::exception& error)
	{
		Log::Error(error.what());
	}

#ifndef DBDEBUG
	tryCount = 0;
CHECK_VER://CHECK_VER
	Log::Info("Checking cheat version...");
	try 
	{
		bool result = Init::Verify::CheckCheatVersion();
		Log::PreviousLine();
        if (result)
            Log::Fine("Your cheat version is up to date and supported");
        else
        {
            Log::Error("Cheat Disabled Contact Us At `https://discord.gg/qGHSsRCGhF`");
            Init::Client::Exit();
        }
	}
	catch (const std::exception& error)
	{
		Log::PreviousLine();
		std::string errorMsg = error.what();
		if (errorMsg.find("bad internet connection") != std::string::npos && tryCount < 3)
		{
			Log::Error(errorMsg);
			Log::Info("Reconnecting...");
			tryCount++;
			goto CHECK_VER;//CHECK_VER
		}
        else
        {
            Log::Error(errorMsg);
            Init::Client::Exit();
        }
	}
#endif

	bool mapped = false;
CONNECT_KERNEL://CONNECT_KERNEL
    Log::Info("Checking Driver Healthy...");
	if (!memoryManager.ConnectDriverAuto())
	{
		Log::PreviousLine();
		Log::Info("Driver not loaded, launching mapper...");
		int mapperResult = Init::Verify::ExecuteMapper(secureMode, legacyImg, forceprefs,
			memoryManager.GetSharedMemoryPid(), memoryManager.GetSharedMemoryAddr());
		if (mapperResult != 0) {
			Log::Error("Mapper failed (exit " + std::to_string(mapperResult) + ")");
		}
		Sleep(1500);
		if (!memoryManager.ConnectDriverAuto()) {
			Log::Error("Failed to connect to kernel mode driver after mapper");
		}
	}
	else
	{
		Log::PreviousLine();
		Log::Fine("Driver Is Ok");
	}

	Log::Info("Waiting for CS2...");
    
    // Start Anti-Debug Watchdog (Layer 1-4)
    AntiDebug::Start();

	bool attached = false;
	do
	{
		if (!memoryManager.IsDriverResponsive()) {
			Log::Error("Driver disconnected unexpectedly.");
			Init::Client::Exit();
		}

		attached = false;
		DWORD pid = memoryManager.GetProcessID(L"cs2.exe");
		if (pid != 0)
		{
			Log::PreviousLine();
			attached = memoryManager.Attach(pid);
		}
		Sleep(1000);
	} while (!attached);

	Log::PreviousLine();

	tryCount = 0;
UPDATE_OFFSETS://UPDATE_OFFSETS
	try
	{
		Offset.UpdateOffsets();
		Log::PreviousLine();
		Log::Fine("Offsets updated");
	}
	catch (const std::exception& error)
	{
		Log::PreviousLine();
		std::string errorMsg = error.what();
		if (errorMsg.find("bad internet connection") != std::string::npos && tryCount < 3)
		{
			Log::Error(errorMsg);
			Log::Info("Reconnecting...");
			tryCount++;
			goto UPDATE_OFFSETS;//UPDATE_OFFSETS
		}
		else
			Log::Error(errorMsg);
	}

	bool inited = false;
	tryCount = 0;
	do
	{
		tryCount++;
		inited = gGame.InitAddress();
		Sleep(1000);
	} while (!inited && tryCount < 10);
	if (!inited)
	{
		Log::PreviousLine();
		Log::Error("Failed to Init Addresses");
	}

	g_globalVars = std::make_unique<globalvars>();
	if (!g_globalVars->UpdateGlobalvars())
	{
		Log::PreviousLine();
		Log::Error("Offsets are outdated, wait a few hours for offsets to update");
	}

	Log::PreviousLine();
    Log::Fine("Enjoy!");

    // Initial Security Checks - Moved to background thread
    // AntiDebug::PerformTimingCheck();
    
    // Check if we are already tainted
    // if (AntiDebug::g_FatalDetection) {
    //    AntiDebug::KillSwitch();
    // }
    
    Init::Heartbeat::StartGuard();
    Init::DriverWatchdog::Start();

    try
    {
        Gui.AttachAnotherWindow("Counter-Strike 2", "SDL_app", Cheats::Run);
    }
	catch (std::exception& error)
	{
		Log::Error(error.what());
	}
}
