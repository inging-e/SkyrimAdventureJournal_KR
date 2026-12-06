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
    std::filesystem::path GetOutputDirectory(
        const std::filesystem::path& skseLogDir = {},
        const std::string& localSavePathOverride = {});
    std::filesystem::path GetSavesDirectory(
        const std::filesystem::path& skseLogDir = {},
        const std::string& localSavePathOverride = {});
    std::filesystem::path Utf8ToPath(const std::string& utf8);
    std::string PathToUtf8(const std::filesystem::path& path);

    HotkeyConfig GetHotkeyConfig();
    bool IsModifierStateMatched(const HotkeyConfig& cfg);
    std::uint32_t ParseKeyNameToScanCode(const std::string& keyName);

    // 새 게임·세이브 로드 시 이전 회차 스크린샷 캐시 초기화
    void ClearSaveScreenshotCache();

    // 인게임 초상화(data:image/...;base64,...) 및 AI 감성 JSON 자동 로드 (용량 제한 + 캐시)
    std::string LoadPortraitDataUrl(
        const std::filesystem::path& outDir,
        const std::string& safePlayerName,
        bool* outTooLarge = nullptr);

    // 초상화 미지정 시 현재 세이브(.ess) 썸네일을 JPEG Data URL로 자동 추출
    // (1순위: 방금 저장/로드한 세이브 직접 조회, 2순위: 허용 시 폴더 최신순 폴백 + 캐릭터명 교차 검증)
    std::string LoadLatestSaveScreenshotDataUrl(
        const std::filesystem::path& savesDir,
        const std::string& playerName,
        const std::string& preferredSaveName = {},
        bool allowFolderFallback = true,
        bool* outTooLarge = nullptr,
        std::string* outDiagnostic = nullptr);

    std::string LoadAiOverrideJson(
        const std::filesystem::path& outDir,
        const std::string& safePlayerName,
        bool* outTooLarge = nullptr);
}
