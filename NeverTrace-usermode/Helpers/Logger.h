#pragma once
#include <string>
#include <iostream>
#include <Windows.h>
#include <fstream>

namespace Log 
{
    const HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    const std::string LogFile = "UsermodeLogs.txt";
    const bool fullOutput = true;
    const bool consoleOutput = false;

    inline HANDLE& GetPipeHandle() {
        static HANDLE hPipe = INVALID_HANDLE_VALUE;
        return hPipe;
    }

    inline void SendToPipe(const std::string& msg) {
        HANDLE& h = GetPipeHandle();
        if (h == INVALID_HANDLE_VALUE) {
             h = CreateFileA("\\\\.\\pipe\\NeverTracePipe", GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        }

        if (h != INVALID_HANDLE_VALUE) {
            DWORD written;
            std::string fullMsg = msg;
            if (!WriteFile(h, fullMsg.c_str(), (DWORD)fullMsg.length() + 1, &written, NULL)) {
                CloseHandle(h);
                h = INVALID_HANDLE_VALUE;
            }
        }
    }

	inline bool WriteLog(std::string ctx)
	{
		std::ofstream file(LogFile, std::ios::app);
		if (!file.is_open())
			return false;

		file << ctx;
		file.close();

		return true;

	}

    inline void Info(std::string ctx) 
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 11);
            std::cout << "[i]";
            SetConsoleTextAttribute(hConsole, 7);
            std::cout << ctx << '\n';
        }
        WriteLog(std::string("[i]") + ctx + '\n');
        SendToPipe("INFO:" + ctx);
    }

    inline void Warning(std::string ctx)
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 14);
            std::cout << "[!]";
            SetConsoleTextAttribute(hConsole, 7);
            std::cout << ctx << '\n';
        }
        WriteLog(std::string("[!") + "]" + ctx + '\n');
        SendToPipe("WARN:" + ctx);
    }

    inline void Error(std::string ctx, bool fatal = true)
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 12);
            std::cout << "[X]";
            SetConsoleTextAttribute(hConsole, 7);
            std::cout << ctx << '\n';
        }
        WriteLog(std::string("[X]") + ctx + '\n');
        SendToPipe("ERROR:" + ctx);

        if (fatal)
            exit(-1);
    }

    inline void Fine(std::string ctx, bool = false)
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 2);
            std::cout << "[+]";
            SetConsoleTextAttribute(hConsole, 7);
            std::cout << ctx << '\n';
        }
        WriteLog(std::string("[+") + "]" + ctx + '\n');
        
        if (ctx == "Enjoy!") {
            SendToPipe("SUCCESS");
        } else {
            SendToPipe("INFO:" + ctx);
        }
    }

    inline void Debug(std::string ctx, bool write = false)
    {
#ifdef DBDEBUG
        std::string line = "[Debug]" + ctx + '\n';
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 9);
            std::cout << line;
        }

        if (write)
            WriteLog(line);
#endif
    }

    inline void Custom(std::string ctx, int color)
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, color);
            std::cout << ctx << '\n';
        }
        WriteLog(ctx + '\n');
    }

	inline void PreviousLine()
	{
		if (fullOutput)
			return;

		HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
		CONSOLE_SCREEN_BUFFER_INFO csbi;

		if (GetConsoleScreenBufferInfo(hConsole, &csbi)) {
			csbi.dwCursorPosition.Y--;
			SetConsoleCursorPosition(hConsole, csbi.dwCursorPosition);

			DWORD written;
			FillConsoleOutputCharacter(hConsole, ' ', 80, csbi.dwCursorPosition, &written);
			SetConsoleCursorPosition(hConsole, csbi.dwCursorPosition);
		}
	}
}