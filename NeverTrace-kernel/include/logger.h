#pragma once
#include <string>
#include <iostream>
#include <Windows.h>
#include <fstream>

namespace Log
{
    const HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    const std::string LogFile = "MapperLogs.txt";
    const bool fullOutput = true;
    const bool consoleOutput = true;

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
    }

    inline void Warning(std::string ctx, bool pause = false)
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 14);
            std::cout << "[!]";
            SetConsoleTextAttribute(hConsole, 7);
            std::cout << ctx << '\n';
        }
        WriteLog(std::string("[!") + "]" + ctx + '\n');
        if (pause) {
        }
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
        if (fatal) {
            Sleep(3000); // Give user time to read
            exit(-1);
        }
            
    }

    inline void Fine(std::string ctx)
    {
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 2);
            std::cout << "[+]";
            SetConsoleTextAttribute(hConsole, 7);
            std::cout << ctx << '\n';
        }
        WriteLog(std::string("[+") + "]" + ctx + '\n');
    }

    inline void Debug(std::string ctx, bool write = false)
    {
#ifdef DBDEBUG
        std::string line = "[Debug]" + ctx + '\n';
        if (consoleOutput) {
            SetConsoleTextAttribute(hConsole, 9);
            std::cout << line;
        }

        if (write) WriteLog(line);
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
