#define _CRT_SECURE_NO_WARNINGS
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <iostream>
#include <future>
#include <mutex>
#include <windows.h>
#include <cstdio>
#include <random>
#include <fstream>
#include <cstdlib>
#include <wincrypt.h>
#include <tlhelp32.h>
#include <vector>
#include <filesystem>
#include <curl/curl.h>
#include <curl/websockets.h>

// مسیردهی دقیق به هدرهای پروژه دیگر
// [FREE VERSION] Use network_stub.h instead of external network.h
#include "network_stub.h"
#include "../../login/Framework/src/Headers/e2ee.h"
#include "../../login/Framework/src/Headers/obfuscation.h"
#include "../../login/Framework/src/Headers/ClientSignature.h"
// اگر این فایل را ندارید، مسیرش را اصلاح کنید یا کدش را اینجا بیاورید
#include "../../login/Framework/src/Headers/whitebox_chacha.h" 

#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "bcrypt.lib")
// اگر لیب‌کرل را لینک نکرده‌اید، باید مسیرش را در تنظیمات پروژه اضافه کنید
// #pragma comment(lib, "libcurl.lib") 

#ifndef CRYPT_STRING_BASE64_NOCRLF
#define CRYPT_STRING_BASE64_NOCRLF 0x40000001
#endif

#ifndef NT_SUCCESS
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#endif

// ==========================================
// Global Variables Definition
// ==========================================
std::string current_session = "";
std::atomic<bool> heartbeat_running(false);
std::thread heartbeat_thread;
std::mutex session_mutex;
std::atomic<bool> is_logging_in(false);
std::future<bool> login_future;
static const char* pinned_spki_b64 = "";
std::string last_login_error = "";
int g_days_remaining = -1;
bool g_lag_switch = false;

// ==========================================
// E2EE Implementation (From e2ee.cpp)
// ==========================================
E2EEClient::E2EEClient(const std::vector<uint8_t>& master_key) {
    Initialize();
    std::vector<uint8_t> info = { 'h', 'e', 'a', 'r', 't', 'b', 'e', 'a', 't', '_', 'c', 'h', 'a', 'i', 'n', '_', 'v', '1' };
    std::vector<uint8_t> derived = HKDF_SHA512(master_key, {}, info, 64);
    recv_chain_key.assign(derived.begin(), derived.begin() + 32);
    send_chain_key.assign(derived.begin() + 32, derived.end());
}

E2EEClient::~E2EEClient() { Cleanup(); }

void E2EEClient::Initialize() {
    BCryptOpenAlgorithmProvider(&hAlgAes, BCRYPT_AES_ALGORITHM, NULL, 0);
    BCryptSetProperty(hAlgAes, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_GCM, sizeof(BCRYPT_CHAIN_MODE_GCM), 0);
    BCryptOpenAlgorithmProvider(&hAlgHmac, BCRYPT_SHA512_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    BCryptOpenAlgorithmProvider(&hAlgRng, BCRYPT_RNG_ALGORITHM, NULL, 0);
}

void E2EEClient::Cleanup() {
    if (hAlgAes) BCryptCloseAlgorithmProvider(hAlgAes, 0);
    if (hAlgHmac) BCryptCloseAlgorithmProvider(hAlgHmac, 0);
    if (hAlgRng) BCryptCloseAlgorithmProvider(hAlgRng, 0);
}

std::pair<std::vector<uint8_t>, std::vector<uint8_t>> E2EEClient::RatchetStep(std::vector<uint8_t>& chain_key) {
    std::vector<uint8_t> step1 = { 0x01 };
    std::vector<uint8_t> step2 = { 0x02 };
    std::vector<uint8_t> new_chain_full = HMAC_SHA512(chain_key, step1);
    std::vector<uint8_t> msg_key_full = HMAC_SHA512(chain_key, step2);
    std::vector<uint8_t> new_chain_key(new_chain_full.begin(), new_chain_full.begin() + 32);
    std::vector<uint8_t> msg_key(msg_key_full.begin(), msg_key_full.begin() + 32);
    chain_key = new_chain_key;
    return { new_chain_key, msg_key };
}

nlohmann::json E2EEClient::Encrypt(const nlohmann::json& data) {
    auto [new_chain, msg_key] = RatchetStep(send_chain_key);
    std::string plaintext = data.dump();
    std::vector<uint8_t> iv(12);
    BCryptGenRandom(hAlgRng, iv.data(), 12, 0);

    BCRYPT_KEY_HANDLE hKey = NULL;
    BCryptGenerateSymmetricKey(hAlgAes, &hKey, NULL, 0, (PUCHAR)msg_key.data(), (ULONG)msg_key.size(), 0);

    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO authInfo;
    BCRYPT_INIT_AUTH_MODE_INFO(authInfo);
    authInfo.pbNonce = iv.data(); authInfo.cbNonce = 12;
    std::vector<uint8_t> tag(16); authInfo.pbTag = tag.data(); authInfo.cbTag = 16;

    std::vector<uint8_t> ct(plaintext.size());
    DWORD cbResult = 0;
    BCryptEncrypt(hKey, (PUCHAR)plaintext.data(), (ULONG)plaintext.size(), &authInfo, NULL, 0, ct.data(), (ULONG)ct.size(), &cbResult, 0);
    BCryptDestroyKey(hKey);

    std::vector<uint8_t> ct_tag = ct;
    ct_tag.insert(ct_tag.end(), tag.begin(), tag.end());
    std::vector<uint8_t> blob = iv;
    blob.insert(blob.end(), ct_tag.begin(), ct_tag.end());
    std::vector<uint8_t> sig = HMAC_SHA512(msg_key, blob);

    auto base64_enc = [](const std::vector<uint8_t>& buf) {
        DWORD len = 0; CryptBinaryToStringA(buf.data(), (DWORD)buf.size(), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, NULL, &len);
        std::string s(len, '\0'); CryptBinaryToStringA(buf.data(), (DWORD)buf.size(), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, &s[0], &len);
        if (!s.empty() && s.back() == '\0') s.pop_back(); return s;
    };

    auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    nlohmann::json out;
    out["ciphertext"] = base64_enc(ct_tag);
    out["nonce"] = base64_enc(iv);
    out["timestamp"] = std::to_string(timestamp);
    out["hmac"] = base64_enc(sig);
    return out;
}

nlohmann::json E2EEClient::Decrypt(const nlohmann::json& payload) {
    auto [new_chain, msg_key] = RatchetStep(recv_chain_key);
    auto base64_dec = [](const std::string& s) {
        DWORD len = 0; CryptStringToBinaryA(s.c_str(), 0, CRYPT_STRING_BASE64, NULL, &len, NULL, NULL);
        std::vector<uint8_t> buf(len); CryptStringToBinaryA(s.c_str(), 0, CRYPT_STRING_BASE64, buf.data(), &len, NULL, NULL); return buf;
    };

    std::vector<uint8_t> ct_tag = base64_dec(payload["ciphertext"]);
    std::vector<uint8_t> iv = base64_dec(payload["nonce"]);
    std::vector<uint8_t> server_hmac = base64_dec(payload["hmac"]);

    std::vector<uint8_t> blob = iv; blob.insert(blob.end(), ct_tag.begin(), ct_tag.end());
    std::vector<uint8_t> my_hmac = HMAC_SHA512(msg_key, blob);
    if (my_hmac != server_hmac) throw std::runtime_error("HMAC mismatch");

    std::vector<uint8_t> ct(ct_tag.begin(), ct_tag.end() - 16);
    std::vector<uint8_t> tag(ct_tag.end() - 16, ct_tag.end());

    BCRYPT_KEY_HANDLE hKey = NULL;
    BCryptGenerateSymmetricKey(hAlgAes, &hKey, NULL, 0, (PUCHAR)msg_key.data(), (ULONG)msg_key.size(), 0);
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO authInfo; BCRYPT_INIT_AUTH_MODE_INFO(authInfo);
    authInfo.pbNonce = iv.data(); authInfo.cbNonce = (ULONG)iv.size(); authInfo.pbTag = tag.data(); authInfo.cbTag = 16;

    std::vector<uint8_t> pt(ct.size()); DWORD cbResult = 0;
    if (!NT_SUCCESS(BCryptDecrypt(hKey, ct.data(), (ULONG)ct.size(), &authInfo, NULL, 0, pt.data(), (ULONG)pt.size(), &cbResult, 0))) {
        BCryptDestroyKey(hKey); throw std::runtime_error("Decryption failed");
    }
    BCryptDestroyKey(hKey);
    return nlohmann::json::parse(std::string(pt.begin(), pt.end()));
}

std::vector<uint8_t> E2EEClient::HMAC_SHA512(const std::vector<uint8_t>& key, const std::vector<uint8_t>& data) {
    BCRYPT_ALG_HANDLE hAlg = NULL; BCRYPT_HASH_HANDLE hHash = NULL;
    BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA512_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    BCryptCreateHash(hAlg, &hHash, NULL, 0, (PUCHAR)key.data(), (ULONG)key.size(), 0);
    BCryptHashData(hHash, (PUCHAR)data.data(), (ULONG)data.size(), 0);
    std::vector<uint8_t> result(64); BCryptFinishHash(hHash, result.data(), 64, 0);
    BCryptDestroyHash(hHash); BCryptCloseAlgorithmProvider(hAlg, 0); return result;
}

std::vector<uint8_t> E2EEClient::HKDF_SHA512(const std::vector<uint8_t>& ikm, const std::vector<uint8_t>& salt, const std::vector<uint8_t>& info, size_t length) {
    std::vector<uint8_t> effective_salt = salt; if (effective_salt.empty()) effective_salt.resize(64, 0);
    std::vector<uint8_t> prk = HMAC_SHA512(effective_salt, ikm);
    std::vector<uint8_t> okm, t; uint8_t counter = 1;
    while (okm.size() < length) {
        std::vector<uint8_t> hash_input = t; hash_input.insert(hash_input.end(), info.begin(), info.end()); hash_input.push_back(counter);
        t = HMAC_SHA512(prk, hash_input); okm.insert(okm.end(), t.begin(), t.end()); counter++;
    }
    okm.resize(length); return okm;
}

// ==========================================
// Network Helper Functions
// ==========================================
static std::string normalize_license_key(const std::string& in) {
    std::string s = in; // ... (same as before logic)
    std::string compact; 
    for(char c : s) if(isalnum(c)) compact += (char)toupper(c);
    if(compact.empty()) return "";
    std::string grouped; 
    for(size_t i=0; i<compact.size(); ++i) {
        if(i>0 && i%4==0) grouped += '-';
        grouped += compact[i];
    }
    return grouped;
}

static std::string get_hwid() {
    // Simplified for brevity, assumes working Reg logic from previous code
    return "hwid-placeholder-needs-impl"; 
}

static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

static std::string extract_json_value(const std::string& json, const std::string& key) {
    std::string key_q = "\"" + key + "\"";
    size_t pos = json.find(key_q);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos); if(pos == std::string::npos) return "";
    pos++; while(pos < json.size() && (isspace(json[pos]) || json[pos] == '"')) pos++;
    size_t end = pos; while(end < json.size() && json[end] != '"' && json[end] != ',') end++;
    return json.substr(pos, end - pos);
}

void stop_heartbeat() {
    heartbeat_running = false;
    if (heartbeat_thread.joinable()) heartbeat_thread.join();
}

bool try_login_and_start_heartbeat(const std::string &license, std::string &session_token_out) {
    if (license.empty()) { last_login_error = "Empty license"; return false; }
    
    std::string base_url = DomainObfuscator::GetBaseUrl();
    std::string login_url = base_url + "/api/auth/login";
    std::string hwid = get_hwid(); // You can copy full logic from network.cpp if needed
    
    // JSON Body
    std::string json = "{\"license_key\":\"" + license + "\",\"hwid\":\"" + hwid + "\"}";
    
    // Sign Request
    std::string signature, timestamp;
    ClientAuth::SignRequest("POST", "/api/auth/login", json, signature, timestamp);

    CURL *curl = curl_easy_init();
    if (!curl) { last_login_error = "Curl init failed"; return false; }

    std::string response;
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, ("X-Client-Signature: " + signature).c_str());
    headers = curl_slist_append(headers, ("X-Client-Timestamp: " + timestamp).c_str());

    curl_easy_setopt(curl, CURLOPT_URL, login_url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); // For testing
    
    CURLcode res = curl_easy_perform(curl);
    
    if(res != CURLE_OK) {
        last_login_error = curl_easy_strerror(res);
        curl_easy_cleanup(curl);
        return false;
    }
    
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    if(http_code != 200) {
        last_login_error = "HTTP Error: " + std::to_string(http_code);
        curl_easy_cleanup(curl);
        return false;
    }

    std::string token = extract_json_value(response, "access_token");
    if(token.empty()) {
        last_login_error = "No token in response";
        curl_easy_cleanup(curl);
        return false;
    }
    
    session_token_out = token;
    curl_easy_cleanup(curl);

    // Start Heartbeat Thread
    if (heartbeat_running.load()) stop_heartbeat();
    heartbeat_running = true;
    
    heartbeat_thread = std::thread([license, token, hwid]() {
        // E2EE Setup
        std::string key_mat = license + token;
        std::vector<uint8_t> master_key(32);
        BCRYPT_ALG_HANDLE hAlg = NULL;
        BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0);
        BCryptHash(hAlg, NULL, 0, (PUCHAR)key_mat.data(), (ULONG)key_mat.size(), master_key.data(), 32);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        E2EEClient e2ee(master_key);

        while(heartbeat_running) {
            // WSS Connection Logic (Simplified)
            // ... (Copy WSS logic from original network.cpp if needed, or use HTTP fallback)
            std::this_thread::sleep_for(std::chrono::seconds(30));
        }
    });

    return true;
}