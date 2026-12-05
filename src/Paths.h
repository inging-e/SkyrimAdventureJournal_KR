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
        bool enableAutoPortrait = true;
        bool enableAiAutoOverlay = true;
        std::uint32_t toggleScanCode = 0x42; // 기본값: F8 (DXScanCode 0x42)
        bool requireCtrl = false;
        bool requireAlt = false;
        bool requireShift = false;
        std::string displayLabel = "F8";
    };

    std::filesystem::path GetPluginDirectory();
    std::filesystem::path GetOutputDirectory(const std::filesystem::path& skseLogDir = {});
    std::filesystem::path GetSavesDirectory(const std::filesystem::path& skseLogDir = {});
    std::filesystem::path Utf8ToPath(const std::string& utf8);
    std::string PathToUtf8(const std::filesystem::path& path);

    HotkeyConfig GetHotkeyConfig();
    bool IsModifierStateMatched(const HotkeyConfig& cfg);
    std::uint32_t ParseKeyNameToScanCode(const std::string& keyName);

    // 인게임 초상화(data:image/...;base64,...) 및 AI 감성 JSON 자동 로드 (용량 제한 + 캐시)
    std::string LoadPortraitDataUrl(
        const std::filesystem::path& outDir,
        const std::string& safePlayerName,
        bool* outTooLarge = nullptr);

    // 초상화 미지정 시 현재 캐릭터의 최신 .ess 세이브 썸네일을 JPEG Data URL로 자동 추출 (캐시 + 잠금/용량 방어)
    std::string LoadLatestSaveScreenshotDataUrl(
        const std::filesystem::path& savesDir,
        const std::string& playerName,
        bool* outTooLarge = nullptr);

    std::string LoadAiOverrideJson(
        const std::filesystem::path& outDir,
        const std::string& safePlayerName,
        bool* outTooLarge = nullptr);
}
