#pragma once
// [FREE VERSION] Network Stub Header - No server communication required
// This file provides stub declarations for compatibility with existing code

#include <string>
#include <atomic>
#include <thread>
#include <mutex>
#include <future>

// Global variables (stub implementations)
extern std::string current_session;
extern std::atomic<bool> heartbeat_running;
extern std::thread heartbeat_thread;
extern std::mutex session_mutex;
extern std::atomic<bool> is_logging_in;
extern std::future<bool> login_future;
extern std::string last_login_error;
extern int g_days_remaining;
extern bool g_lag_switch;

// Function stubs
void stop_heartbeat();
bool try_login_and_start_heartbeat(const std::string& license, std::string& session_token_out);
int get_days_remaining();

// Stub namespaces for compatibility
namespace DomainObfuscator {
    std::string GetBaseUrl();
    std::string AddRandomParams(const std::string& url);
}

namespace ClientAuth {
    void SignRequest(const std::string& method, const std::string& path,
                     const std::string& body, std::string& signature,
                     std::string& timestamp, std::string& nonce);
}

// Include this header wherever network functions are needed
#ifndef NETWORK_STUB_INCLUDED
#define NETWORK_STUB_INCLUDED
#endif
