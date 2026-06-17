#pragma once
#include <Windows.h>
#include <tlhelp32.h>
#include <thread>
#include <atomic>
#include <string>
#include <chrono>
#include <random>
#include <vector>

namespace AntiDebug
{
    // Global flag for silent corruption (non-deterministic behavior)
    inline std::atomic<bool> g_SilentCorruption{ false };
    inline std::atomic<int> g_CorruptionScore{ 0 };

    // --- Internal Helpers ---

    inline uint64_t GetTimeDiff()
    {
        unsigned __int64 t1, t2;
        t1 = __rdtsc();
        // Small dummy workload
        volatile int x = 0; 
        for(int i=0; i<10; i++) x++;
        t2 = __rdtsc();
        return (t2 - t1);
    }

    inline bool TimingCheck()
    {
        // If the diff is exceptionally large, it's likely single-stepping or heavy instrumentation
        // Normal execution of the loop above is < 1000 cycles usually.
        // If it takes > 50000, something is wrong.
        uint64_t diff = GetTimeDiff();
        if (diff > 50000) {
            return true;
        }
        return false;
    }

    // Thread Desync: Check if background threads run too fast relative to main (indicating main is paused/stepped)
    inline bool ThreadDesyncCheck()
    {
        static std::atomic<uint64_t> bgCounter{ 0 };
        static bool started = false;
        
        if (!started)
        {
            std::thread([]() {
                while (true) {
                    bgCounter++;
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
            }).detach();
            started = true;
            return false;
        }

        static uint64_t lastCount = 0;
        auto current = bgCounter.load();
        auto diff = current - lastCount;
        lastCount = current;

        // If called every ~1s, diff should be ~1000.
        // If > 3000, main thread was likely paused.
        return diff > 3000; 
    }

    // Exception-based flow check
    // Returns true if debugger is likely present (anomaly detected)
    inline bool ExceptionCheck()
    {
        bool caught = false;
        __try
        {
            RaiseException(0x42424242, 0, 0, NULL);
        }
        __except(GetExceptionCode() == 0x42424242 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
        {
            caught = true;
        }
        
        // If we caught it, it's likely fine (return false = no debugger).
        // If we didn't catch it, debugger might have intercepted it (return true = debugger detected).
        return !caught;
    }

    inline void Worker()
    {
        // DISABLED - Removing Kernel/Driver Anti-Debug Worker
        while (true)
        {
             std::this_thread::sleep_for(std::chrono::seconds(60));
        }
    }

    inline void GuardStart()
    {
        // Start the silent watcher
        // std::thread(Worker).detach(); // DISABLED
    }
}

