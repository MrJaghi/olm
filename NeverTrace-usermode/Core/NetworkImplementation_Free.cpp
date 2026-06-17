#define _CRT_SECURE_NO_WARNINGS

// [FREE VERSION] Network Implementation - All server communication disabled
// This file replaces NetworkImplementation.cpp for the free version

#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>
#include <windows.h>
#include <cstdio>

// Global variables for compatibility (no-op in free version)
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

static std::string get_hwid_impl() {
    HKEY hKey = nullptr;
    wchar_t value[256] = { 0 };
    DWORD value_len = sizeof(value);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegGetValueW(hKey, NULL, L"MachineGuid", RRF_RT_REG_SZ, NULL, &value, &value_len);
        RegCloseKey(hKey);
        int len = lstrlenW(value);
        std::string utf8;
        int needed = WideCharToMultiByte(CP_UTF8, 0, value, len, NULL, 0, NULL, NULL);
        utf8.resize(needed);
        WideCharToMultiByte(CP_UTF8, 0, value, len, &utf8[0], needed, NULL, NULL);
        return utf8;
    }
    return "unknown-hwid";
}

// [FREE VERSION] Always returns true - no authentication required
bool try_login_and_start_heartbeat(const std::string &license, std::string &session_token_out) {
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

class E2EEClient {
public:
    E2EEClient(const std::vector<uint8_t>& master_key) {}
    ~E2EEClient() {}
    json Encrypt(const json& data) { return data; }
    json Decrypt(const json& payload) { return payload; }
private:
    std::vector<uint8_t> HMAC_SHA512(const std::vector<uint8_t>& key, const std::vector<uint8_t>& data) { return {}; }
    std::vector<uint8_t> HKDF_SHA512(const std::vector<uint8_t>& ikm, const std::vector<uint8_t>& salt, 
                                      const std::vector<uint8_t>& info, size_t length) { return {}; }
};
