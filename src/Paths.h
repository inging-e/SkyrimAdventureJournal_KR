#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <ShlObj.h>

#include "Paths.h"

#include <algorithm>
#include <fstream>
#include <string>

namespace JournalPaths
{
    namespace
    {
        std::string Trim(std::string s)
        {
            auto isSpace = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
            while (!s.empty() && isSpace(static_cast<unsigned char>(s.front()))) {
                s.erase(s.begin());
            }
            while (!s.empty() && isSpace(static_cast<unsigned char>(s.back()))) {
                s.pop_back();
            }
            return s;
        }

        std::filesystem::path GetKnownFolder(REFKNOWNFOLDERID folderId)
        {
            PWSTR rawPath = nullptr;
            std::filesystem::path result;
            if (SUCCEEDED(SHGetKnownFolderPath(folderId, 0, nullptr, &rawPath)) && rawPath) {
                result = std::filesystem::path(rawPath);
                CoTaskMemFree(rawPath);
            }
            return result;
        }

        std::filesystem::path GetProfileSavesJournalFolder()
        {
            auto docs = GetKnownFolder(FOLDERID_Documents);
            if (!docs.empty()) {
                auto steamSaves = docs / L"My Games" / L"Skyrim Special Edition" / L"Saves";
                auto gogSaves = docs / L"My Games" / L"Skyrim Special Edition GOG" / L"Saves";

                std::error_code ec;
                if (!std::filesystem::exists(steamSaves, ec) && std::filesystem::exists(gogSaves, ec)) {
                    return gogSaves / L"SkyrimAdventureJournal";
                }
                return steamSaves / L"SkyrimAdventureJournal";
            }
            return std::filesystem::current_path() / L"SkyrimAdventureJournal";
        }

        std::filesystem::path GetDesktopJournalFolder()
        {
            auto desktop = GetKnownFolder(FOLDERID_Desktop);
            if (!desktop.empty()) {
                return desktop / L"스카이림_여행기";
            }
            return GetProfileSavesJournalFolder();
        }
    }

    std::filesystem::path Utf8ToPath(const std::string& utf8)
    {
        if (utf8.empty()) {
            return {};
        }
        int needed = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
        if (needed <= 0) {
            return std::filesystem::path(utf8);
        }
        std::wstring wide(static_cast<size_t>(needed), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), needed);
        return std::filesystem::path(wide);
    }

    std::filesystem::path GetPluginDirectory()
    {
        HMODULE hMod = nullptr;
        if (GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&GetPluginDirectory),
                &hMod) &&
            hMod) {
            wchar_t buffer[MAX_PATH * 4]{};
            DWORD len = GetModuleFileNameW(hMod, buffer, static_cast<DWORD>(std::size(buffer)));
            if (len > 0) {
                return std::filesystem::path(buffer).parent_path();
            }
        }
        return std::filesystem::current_path();
    }

    std::filesystem::path GetOutputDirectory()
    {
        std::filesystem::path iniPath = GetPluginDirectory() / L"SkyrimAdventureJournal.ini";
        std::ifstream ifs(iniPath);
        if (ifs.is_open()) {
            std::string line;
            while (std::getline(ifs, line)) {
                if (line.size() >= 3 &&
                    static_cast<unsigned char>(line[0]) == 0xEF &&
                    static_cast<unsigned char>(line[1]) == 0xBB &&
                    static_cast<unsigned char>(line[2]) == 0xBF) {
                    line.erase(0, 3);
                }
                std::string trimmed = Trim(line);
                if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#' || trimmed[0] == '[') {
                    continue;
                }
                auto eq = trimmed.find('=');
                if (eq == std::string::npos) {
                    continue;
                }
                std::string key = Trim(trimmed.substr(0, eq));
                std::string val = Trim(trimmed.substr(eq + 1));

                std::string lowerKey = key;
                std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });

                if (lowerKey == "outputfolder") {
                    std::string lowerVal = val;
                    std::transform(lowerVal.begin(), lowerVal.end(), lowerVal.begin(), [](unsigned char c) {
                        return static_cast<char>(std::tolower(c));
                    });
                    if (val.empty() || lowerVal == "profile" || lowerVal == "saves") {
                        return GetProfileSavesJournalFolder();
                    }
                    if (lowerVal == "desktop") {
                        return GetDesktopJournalFolder();
                    }
                    return Utf8ToPath(val);
                }
            }
        }
        return GetProfileSavesJournalFolder();
    }
}
