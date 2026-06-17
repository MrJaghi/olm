#define _CRT_SECURE_NO_WARNINGS

// [FREE VERSION] Network Stub Implementation - All server communication disabled
// This file provides implementations for network stub functions

#include "network_stub.h"
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>
#include <windows.h>
#include <cstdio>

// Global variables definitions (matching declarations in header)
std::string current_session = "";
std::atomic<bool> heartbeat_running(false);
std::thread heartbeat_thread;
std::mutex session_mutex;
std::atomic<bool> is_logging_in(false);
std::future<bool> login_future;
std::string last_login_error = "";
int g_days_remaining = -1;
bool g_lag_switch = false;

// [FREE VERSION] No-op functions - all return success immediately

void stop_heartbeat() {
    heartbeat_running = false;
    if (heartbeat_thread.joinable()) {
        heartbeat_thread.join();
    }
}

// [FREE VERSION] Always returns true - no authentication required
bool try_login_and_start_heartbeat(const std::string& license, std::string& session_token_out) {
    // Free version: no license check, just set session token to "FREE"
    session_token_out = "FREE_VERSION";
    heartbeat_running = true;
    return true;
}

int get_days_remaining() {
    return -1; // Unlimited for free version
}

// Stub classes for compatibility (no functionality in free version)
namespace DomainObfuscator {
    std::string GetBaseUrl() { return ""; }
    std::string AddRandomParams(const std::string& url) { return url; }
}

namespace ClientAuth {
    void SignRequest(const std::string& method, const std::string& path, 
                     const std::string& body, std::string& signature, 
                     std::string& timestamp, std::string& nonce) {
        signature = "";
        timestamp = "";
        nonce = "";
    }
}
