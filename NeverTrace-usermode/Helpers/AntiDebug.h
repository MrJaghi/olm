#pragma once
#include <Windows.h>
#include <tlhelp32.h>
#include <thread>
#include <atomic>
#include <string>
#include <chrono>
#include <random>
#include <intrin.h>
#include <vector>
#include "../Helpers/Logger.h"
#include "../vmaware.hpp" 


namespace AntiDebug
{
    // --- Global State ---
    inline std::atomic<int> g_SecurityScore{ 0 };        // Accumulated suspicion
    inline std::atomic<bool> g_SilentCorruption{ false }; // Layer 2: Controlled Instability
    inline std::atomic<uint64_t> g_KernelHeartbeat{ 0 };  // Layer 3: Kernel Signal
    inline std::atomic<bool> g_EnableAntiDebug{ false };   // Global switch to enable/disable AntiDebug checks

    // --- Helpers ---

    // 1. Layer 1: Behavioral Analysis (Timing & Exception Patterns)
    // Instead of a hard check, we measure the *variance* in execution time.
    inline void CheckBehavior()
    {
        // DISABLED for performance
        return;
    }

    // 2. Layer 3: Kernel Observer (Time Dependency)
    // We expect the Kernel to update a shared value (simulated here or via IOCTL).
    // If the value is "stale", we assume the system is paused or tampered.
    inline void VerifyKernelHeartbeat()
    {
        // DISABLED for performance
        return;
    }

    inline void UpdateHeartbeat() {
        g_KernelHeartbeat = GetTickCount64();
    }

    // 3. Layer 4: Non-Linear Self-Integrity
    // Check random small chunks of code in random order.
    inline void CheckIntegrity()
    {
        // DISABLED for performance
        return;
    }

    // --- VM Detection Helper ---
    inline void CheckVM()
    {
        // DISABLED for performance
        return;
    }

    // --- Worker Thread ---
    inline void Worker()
    {
        // DISABLED FOR USER REQUEST - REMOVING ARTIFICIAL LAG/CORRUPTION
        while (true)
        {
            // Just sleep to keep thread alive but doing nothing heavy
            std::this_thread::sleep_for(std::chrono::seconds(60));
        }
    }

    inline void Start()
    {
        // std::thread(Worker).detach(); // Disabled thread entirely
    }

    // --- Public API for Game Loop ---
    
    // Returns true if we should mess up the aim/esp (Controlled Instability)
    inline bool ShouldCorrupt() {
        return false; // ALWAYS FALSE
    }

    // --- Lightweight Checks for Game Loop ---
    inline void RunLightweightChecks()
    {
        // Disabled
    }
}
