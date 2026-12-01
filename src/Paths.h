#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace JournalPaths
{
    struct HotkeyConfig
    {
        bool enablePrismaUI = true;
        bool pauseGameOnOpen = true;
        std::uint32_t toggleScanCode = 0x42; // 기본값: F8 (DXScanCode 0x42)
bool requireCtrl = false;
        bool requireAlt = false;
        bool requireShift = false;
        std::string displayLabel = "F8";
    };

    std::filesystem::path GetPluginDirectory();
    std::filesystem::path GetOutputDirectory();
    std::filesystem::path Utf8ToPath(const std::string& utf8);

    HotkeyConfig GetHotkeyConfig();
    bool IsModifierStateMatched(const HotkeyConfig& cfg);
    std::uint32_t ParseKeyNameToScanCode(const std::string& keyName);
}
