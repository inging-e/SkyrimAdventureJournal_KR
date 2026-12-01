#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <ShlObj.h>

#include "Paths.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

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

        std::string ToLowerAscii(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return s;
        }

        std::string ToUpperAscii(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            return s;
        }

        std::vector<std::string> SplitPlus(const std::string& s)
        {
            std::vector<std::string> out;
            std::stringstream ss(s);
            std::string item;
            while (std::getline(ss, item, '+')) {
                std::string t = Trim(item);
                if (!t.empty()) {
                    out.push_back(std::move(t));
                }
            }
            return out;
        }

        bool ParseBoolValue(const std::string& val, bool defaultVal)
        {
            std::string low = ToLowerAscii(Trim(val));
            if (low == "true" || low == "1" || low == "yes" || low == "on") {
                return true;
            }
            if (low == "false" || low == "0" || low == "no" || low == "off") {
                return false;
            }
            return defaultVal;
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

        std::unordered_map<std::string, std::string> ReadIniKeyValues()
        {
            std::unordered_map<std::string, std::string> kv;
            std::filesystem::path iniPath = GetPluginDirectory() / L"SkyrimAdventureJournal.ini";
            std::ifstream ifs(iniPath);
            if (!ifs.is_open()) {
                return kv;
            }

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
                std::string key = ToLowerAscii(Trim(trimmed.substr(0, eq)));
                std::string val = Trim(trimmed.substr(eq + 1));
                if (!key.empty()) {
                    kv[std::move(key)] = std::move(val);
                }
            }
            return kv;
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
        auto kv = ReadIniKeyValues();
        auto it = kv.find("outputfolder");
        if (it != kv.end()) {
            const std::string& val = it->second;
            std::string lowerVal = ToLowerAscii(val);
            if (val.empty() || lowerVal == "profile" || lowerVal == "saves") {
                return GetProfileSavesJournalFolder();
            }
            if (lowerVal == "desktop") {
                return GetDesktopJournalFolder();
            }
            return Utf8ToPath(val);
        }
        return GetProfileSavesJournalFolder();
    }

    std::uint32_t ParseKeyNameToScanCode(const std::string& keyName)
    {
        std::string low = ToLowerAscii(Trim(keyName));
        if (low.empty() || low == "none" || low == "disabled" || low == "off") {
            return 0;
        }

        static const std::unordered_map<std::string, std::uint32_t> kMap = {
            // 숫자열
            { "1", 0x02 }, { "2", 0x03 }, { "3", 0x04 }, { "4", 0x05 }, { "5", 0x06 },
            { "6", 0x07 }, { "7", 0x08 }, { "8", 0x09 }, { "9", 0x0A }, { "0", 0x0B },
            { "-", 0x0C }, { "minus", 0x0C }, { "=", 0x0D }, { "equals", 0x0D },
            { "backspace", 0x0E }, { "tab", 0x0F },
            // 알파벳
            { "q", 0x10 }, { "w", 0x11 }, { "e", 0x12 }, { "r", 0x13 }, { "t", 0x14 },
            { "y", 0x15 }, { "u", 0x16 }, { "i", 0x17 }, { "o", 0x18 }, { "p", 0x19 },
            { "[", 0x1A }, { "lbracket", 0x1A }, { "]", 0x1B }, { "rbracket", 0x1B },
            { "enter", 0x1C },
            { "a", 0x1E }, { "s", 0x1F }, { "d", 0x20 }, { "f", 0x21 }, { "g", 0x22 },
            { "h", 0x23 }, { "j", 0x24 }, { "k", 0x25 }, { "l", 0x26 },
            { ";", 0x27 }, { "semicolon", 0x27 }, { "'", 0x28 }, { "apostrophe", 0x28 },
            { "`", 0x29 }, { "grave", 0x29 }, { "tilde", 0x29 }, { "\\", 0x2B }, { "backslash", 0x2B },
            { "z", 0x2C }, { "x", 0x2D }, { "c", 0x2E }, { "v", 0x2F }, { "b", 0x30 },
            { "n", 0x31 }, { "m", 0x32 },
            { ",", 0x33 }, { "comma", 0x33 }, { ".", 0x34 }, { "period", 0x34 },
            { "/", 0x35 }, { "slash", 0x35 },
            { "space", 0x39 }, { "capslock", 0x3A },
            // 펑션키
            { "f1", 0x3B }, { "f2", 0x3C }, { "f3", 0x3D }, { "f4", 0x3E },
            { "f5", 0x3F }, { "f6", 0x40 }, { "f7", 0x41 }, { "f8", 0x42 },
            { "f9", 0x43 }, { "f10", 0x44 }, { "f11", 0x57 }, { "f12", 0x58 },
            { "numlock", 0x45 }, { "scrolllock", 0x46 }, { "pause", 0xC5 },
            // 넘패드
            { "numpad7", 0x47 }, { "numpad8", 0x48 }, { "numpad9", 0x49 },
            { "numpadminus", 0x4A }, { "subtract", 0x4A },
            { "numpad4", 0x4B }, { "numpad5", 0x4C }, { "numpad6", 0x4D },
            { "numpadplus", 0x4E }, { "add", 0x4E },
            { "numpad1", 0x4F }, { "numpad2", 0x50 }, { "numpad3", 0x51 },
            { "numpad0", 0x52 }, { "numpaddecimal", 0x53 }, { "numpaddot", 0x53 },
            { "numpadmultiply", 0x37 }, { "multiply", 0x37 },
            { "numpaddivide", 0xB5 }, { "divide", 0xB5 },
            { "numpadenter", 0x9C },
            // 탐색키
            { "home", 0xC7 }, { "up", 0xC8 }, { "pageup", 0xC9 }, { "pgup", 0xC9 },
            { "left", 0xCB }, { "right", 0xCD }, { "end", 0xCF }, { "down", 0xD0 },
            { "pagedown", 0xD1 }, { "pgdn", 0xD1 },
            { "insert", 0xD2 }, { "ins", 0xD2 }, { "delete", 0xD3 }, { "del", 0xD3 }
        };

        auto it = kMap.find(low);
        if (it != kMap.end()) {
            return it->second;
        }

        // 숫자(10진수) 또는 0x로 시작하는 16진수 DXScanCode 직접 입력 지원
        try {
            std::size_t idx = 0;
            unsigned long parsed = std::stoul(low, &idx, 0);
            if (idx == low.size() && parsed <= 0xFF) {
                return static_cast<std::uint32_t>(parsed);
            }
        } catch (...) {
        }

        return 0;
    }

    HotkeyConfig GetHotkeyConfig()
    {
        HotkeyConfig cfg{};
        auto kv = ReadIniKeyValues();

        if (auto it = kv.find("enableprismaui"); it != kv.end()) {
            cfg.enablePrismaUI = ParseBoolValue(it->second, true);
        }
        if (auto it = kv.find("pausegameonopen"); it != kv.end()) {
            cfg.pauseGameOnOpen = ParseBoolValue(it->second, true);
        }

        // 1) ToggleModifier 먼저 해석
        if (auto it = kv.find("togglemodifier"); it != kv.end()) {
            std::string modLow = ToLowerAscii(Trim(it->second));
            cfg.requireCtrl = false;
            cfg.requireAlt = false;
            cfg.requireShift = false;
            if (!modLow.empty() && modLow != "none" && modLow != "0" && modLow != "off") {
                for (const auto& tok : SplitPlus(modLow)) {
                    if (tok == "ctrl" || tok == "control") cfg.requireCtrl = true;
                    else if (tok == "alt") cfg.requireAlt = true;
                    else if (tok == "shift") cfg.requireShift = true;
                }
            }
        }

        // 2) ToggleKey 해석 (한 줄 "Alt+F8" 조합 입력도 함께 지원)
        std::string keyDisplay = "F8";
        if (auto it = kv.find("togglekey"); it != kv.end()) {
            auto parts = SplitPlus(it->second);
            if (!parts.empty()) {
                bool hasInlineMod = false;
                bool inlineCtrl = false;
                bool inlineAlt = false;
                bool inlineShift = false;
                std::string mainKeyToken;

                for (const auto& part : parts) {
                    std::string pLow = ToLowerAscii(part);
                    if (pLow == "ctrl" || pLow == "control") {
                        hasInlineMod = true;
                        inlineCtrl = true;
                    } else if (pLow == "alt") {
                        hasInlineMod = true;
                        inlineAlt = true;
                    } else if (pLow == "shift") {
                        hasInlineMod = true;
                        inlineShift = true;
                    } else {
                        mainKeyToken = part;
                    }
                }

                if (hasInlineMod) {
                    cfg.requireCtrl = inlineCtrl;
                    cfg.requireAlt = inlineAlt;
                    cfg.requireShift = inlineShift;
                }

                std::string lowKey = ToLowerAscii(mainKeyToken);
                if (lowKey == "none" || lowKey == "0" || lowKey == "off" || lowKey == "disabled") {
                    cfg.toggleScanCode = 0;
                    keyDisplay = "Disabled";
                } else {
                    std::uint32_t code = ParseKeyNameToScanCode(mainKeyToken);
                    if (code != 0) {
                        cfg.toggleScanCode = code;
                        keyDisplay = ToUpperAscii(mainKeyToken);
                    }
                }
            }
        }

        if (cfg.toggleScanCode == 0) {
            cfg.displayLabel = "Disabled";
        } else {
            std::string label;
            if (cfg.requireCtrl) label += "Ctrl+";
            if (cfg.requireAlt) label += "Alt+";
            if (cfg.requireShift) label += "Shift+";
            label += keyDisplay;
            cfg.displayLabel = std::move(label);
        }

        return cfg;
    }

    bool IsModifierStateMatched(const HotkeyConfig& cfg)
    {
        bool ctrlDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        bool altDown = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
        bool shiftDown = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        return (ctrlDown == cfg.requireCtrl) &&
               (altDown == cfg.requireAlt) &&
               (shiftDown == cfg.requireShift);
    }
}
