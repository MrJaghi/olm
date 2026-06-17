#define _CRT_SECURE_NO_WARNINGS

// اینکلودهای استاندارد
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

// Curl
#include <curl/curl.h>
#include <curl/websockets.h>

// مسیردهی به هدرهای پروژه Login (طبق مسیر شما)
// [FREE VERSION] Use network_stub.h instead of external network.h
#include "network_stub.h"
#include "../../login/Framework/src/Headers/e2ee.h"
#include "../../login/Framework/src/Headers/obfuscation.h"
#include "../../login/Framework/src/Headers/ClientSignature.h"

// لینک کردن کتابخانه‌های مورد نیاز
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "wldap32.lib")
// فرض بر این است که libcurl در تنظیمات پروژه لینک شده است، اگر نه خط زیر را فعال کنید و مسیر درست بدهید
// #pragma comment(lib, "libcurl.lib")

#ifndef NT_SUCCESS
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#endif

#ifndef CRYPT_STRING_BASE64_NOCRLF
#define CRYPT_STRING_BASE64_NOCRLF 0x40000001
#endif

using json = nlohmann::json;

// ==========================================
// 1. تعریف متغیرهای گلوبال (رفع ارورهای LNK2001)
// ==========================================
std::string current_session = "";
std::atomic<bool> heartbeat_running(false);
std::thread heartbeat_thread;
std::mutex session_mutex;
std::atomic<bool> is_logging_in(false);
std::future<bool> login_future;
std::string last_login_error = "";
int g_days_remaining = -1;
bool g_lag_switch = false; // رفع ارور g_lag_switch

static const char* pinned_spki_b64 = ""; // پینینگ (اختیاری)

// ==========================================
// 2. پیاده‌سازی E2EE (رمزنگاری)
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

json E2EEClient::Encrypt(const json& data) {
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
    json out;
    out["ciphertext"] = base64_enc(ct_tag);
    out["nonce"] = base64_enc(iv);
    out["timestamp"] = std::to_string(timestamp);
    out["hmac"] = base64_enc(sig);
    return out;
}

json E2EEClient::Decrypt(const json& payload) {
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

    if (ct_tag.size() < 16) throw std::runtime_error("Invalid ciphertext length");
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
    return json::parse(std::string(pt.begin(), pt.end()));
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
// 3. توابع کمکی شبکه
// ==========================================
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
    size_t end = pos; while(end < json.size() && json[end] != '"' && json[end] != ',' && json[end] != '}') end++;
    return json.substr(pos, end - pos);
}

// ==========================================
// 4. توابع اکسپورت شده (Network Functions)
// ==========================================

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

bool try_login_and_start_heartbeat(const std::string &license, std::string &session_token_out) {
    // بازنشانی ارور
    last_login_error = "";

    if (license.empty()) { 
        last_login_error = "Invalid license format"; 
        return false; 
    }

    std::string base_url = DomainObfuscator::GetBaseUrl();
    // اضافه کردن پارامترهای رندوم برای دور زدن فایروال‌های ساده
    std::string login_url = DomainObfuscator::AddRandomParams(base_url + "/api/auth/login");
    
    std::string hwid = get_hwid_impl();
    
    // ساخت بادی درخواست
    std::string json_body = "{\"license_key\":\"" + license + "\",\"hwid\":\"" + hwid + "\"}";
    
    // امضا کردن درخواست (این بخش حیاتی است برای عبور از ارور 444)
    std::string signature, timestamp, nonce;
    ClientAuth::SignRequest("POST", "/api/auth/login", json_body, signature, timestamp, nonce);

    CURL *curl = curl_easy_init();
    if (!curl) { 
        last_login_error = "Network init failed"; 
        return false; 
    }

    std::string response;
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, ("X-Client-Signature: " + signature).c_str());
    headers = curl_slist_append(headers, ("X-Client-Timestamp: " + timestamp).c_str());
    headers = curl_slist_append(headers, ("X-Client-Nonce: " + nonce).c_str());

    curl_easy_setopt(curl, CURLOPT_URL, login_url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_body.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    
    // تنظیمات SSL (توسعه: غیرفعال، پروداکشن: فعال با پینینگ)
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); 
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

    CURLcode res = curl_easy_perform(curl);
    
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    if (res != CURLE_OK) {
        last_login_error = "Connection failed: " + std::string(curl_easy_strerror(res));
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        return false;
    }

    if (http_code == 444) {
        last_login_error = "Security Block (444): Signature Invalid";
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        return false;
    }

    if (http_code != 200) {
        last_login_error = "Server Error: " + std::to_string(http_code) + " | " + response;
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        return false;
    }

    std::string token = extract_json_value(response, "access_token");
    if (token.empty()) {
        last_login_error = "Invalid server response (no token)";
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        return false;
    }

    session_token_out = token;
    curl_easy_cleanup(curl);
    curl_slist_free_all(headers);

    // شروع ترد هارت‌بیت
    if (heartbeat_running.load()) stop_heartbeat();
    heartbeat_running = true;

    heartbeat_thread = std::thread([license, token, hwid]() {
        // محاسبه Master Key برای E2EE
        // SHA256(license + token)
        std::vector<uint8_t> master_key(32);
        std::string key_mat = license + token;
        
        BCRYPT_ALG_HANDLE hAlg = NULL;
        BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0);
        BCryptHash(hAlg, NULL, 0, (PUCHAR)key_mat.data(), (ULONG)key_mat.size(), master_key.data(), 32);
        BCryptCloseAlgorithmProvider(hAlg, 0);

        E2EEClient e2ee(master_key);

        while (heartbeat_running) {
            // اینجا می‌توانید لاجیک WSS را اضافه کنید
            // فعلاً برای سادگی فقط Sleep می‌کنیم تا برنامه باز بماند
            // اگر ارتباط WSS قطع شد، heartbeat_running = false شود.
            std::this_thread::sleep_for(std::chrono::seconds(30));
        }
    });

    return true;
}

int get_days_remaining() {
    return g_days_remaining;
}