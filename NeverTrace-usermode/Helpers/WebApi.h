#pragma once
#define _CRT_SECURE_NO_WARNINGS
#include <string>
#include <Windows.h>
#include <array>
#include <memory>
#include <vector>
#include <regex>
#include <stdexcept>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <filesystem>
#include "../Helpers/StorageMgr.h"
#include "../Libs/json/json.hpp"

namespace Web
{
    inline std::string ReadLocalDataFile(const std::string& name)
    {
        std::string base;
        char* envDir = nullptr;
        size_t envSize = 0;
        _dupenv_s(&envDir, &envSize, "NEVERTRACE_DATA_DIR");
        if (envDir) {
            base = envDir;
            free(envDir);
        } else {
            base = ".\\Data";
        }
        std::string p = base + "\\" + name;
        std::ifstream f(p, std::ios::in | std::ios::binary);
        if (!f) throw std::runtime_error("failed to open local data file");
        std::ostringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    inline std::string Get(std::string url)
    {
        std::string response;
        std::array<char, 128> buffer;
        char* pinned = nullptr;
        size_t pinnedSize = 0;
        _dupenv_s(&pinned, &pinnedSize, "NEVERTRACE_PINNED_PUBKEY");
        std::string pinArg;
        if (pinned && *pinned) {
            pinArg = std::string(" --pinnedpubkey \"sha256//") + pinned + "\" ";
            free(pinned);
        } else {
            try {
                nlohmann::json endpointsCfg = nlohmann::json::parse(ReadLocalDataFile("endpoints.json"));
                if (endpointsCfg.contains("pinned_pubkey") && endpointsCfg["pinned_pubkey"].is_string()) {
                    std::string val = endpointsCfg["pinned_pubkey"].get<std::string>();
                    if (!val.empty()) pinArg = std::string(" --pinnedpubkey \"sha256//") + val + "\" ";
                }
            } catch (...) {}
        }

        std::string command =
            "curl -s -L --compressed "
            "-H \"Accept: application/json\" "
            "-H \"Accept-Language: en-US,en;q=0.9\" "
            "-H \"Referer: https://nevertrace.ir/\" "
            "-H \"User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                  "AppleWebKit/537.36 (KHTML, like Gecko) "
                  "Chrome/120.0.0.0 Safari/537.36\" "
            "--connect-timeout 5 --max-time 10 "
            + pinArg +
            "\"" + url + "\" 2>&1";

        FILE* pipePtr = _popen(command.c_str(), "r");

        if (!pipePtr)
            throw std::runtime_error("failed to create process");

        std::unique_ptr<FILE, decltype(&_pclose)> pipe(pipePtr, _pclose);

        while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr)
            response += buffer.data();

        int exitCode = _pclose(pipe.release());

        if (exitCode != 0 && !response.empty())
            throw std::runtime_error(response);

        if (response.empty())
            throw std::runtime_error("failed to connect to the remote host");

        auto starts_with = [&](char c) {
            for (char ch : response) {
                if (isspace(static_cast<unsigned char>(ch))) continue;
                return ch == c;
            }
            return false;
        };

        if (starts_with('<'))
            throw std::runtime_error("bad internet connection");

        return response;
    }

    inline std::string PostJson(std::string url, const std::string& jsonBody)
    {
        std::string response;
        std::array<char, 128> buffer;
        char* pinned = nullptr;
        size_t pinnedSize = 0;
        _dupenv_s(&pinned, &pinnedSize, "NEVERTRACE_PINNED_PUBKEY");
        std::string pinArg;
        if (pinned && *pinned) {
            pinArg = std::string(" --pinnedpubkey \"sha256//") + pinned + "\" ";
            free(pinned);
        } else {
            try {
                nlohmann::json endpointsCfg = nlohmann::json::parse(ReadLocalDataFile("endpoints.json"));
                if (endpointsCfg.contains("pinned_pubkey") && endpointsCfg["pinned_pubkey"].is_string()) {
                    std::string val = endpointsCfg["pinned_pubkey"].get<std::string>();
                    if (!val.empty()) pinArg = std::string(" --pinnedpubkey \"sha256//") + val + "\" ";
                }
            } catch (...) {}
        }

        // Escape double quotes for Windows shell
        std::string escapedBody;
        escapedBody.reserve(jsonBody.size() * 2);
        for (char c : jsonBody)
        {
            if (c == '\"') escapedBody += "\\\"";
            else escapedBody += c;
        }

        std::string command =
            "curl -s -L --compressed "
            "-X POST "
            "-H \"Content-Type: application/json\" "
            "-H \"Accept: application/json\" "
            "--connect-timeout 5 --max-time 10 "
            "-d \"" + escapedBody + "\" "
            + pinArg +
            "\"" + url + "\" 2>&1";

        FILE* pipePtr = _popen(command.c_str(), "r");
        if (!pipePtr)
            throw std::runtime_error("failed to create process");

        std::unique_ptr<FILE, decltype(&_pclose)> pipe(pipePtr, _pclose);
        while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr)
            response += buffer.data();

        int exitCode = _pclose(pipe.release());
        if (exitCode != 0 && !response.empty())
            throw std::runtime_error(response);
        if (response.empty())
            throw std::runtime_error("failed to connect to the remote host");

        auto starts_with = [&](char c) {
            for (char ch : response) {
                if (isspace(static_cast<unsigned char>(ch))) continue;
                return ch == c;
            }
            return false;
        };
        if (starts_with('<'))
            throw std::runtime_error("bad internet connection");

        return response;
    }
}
