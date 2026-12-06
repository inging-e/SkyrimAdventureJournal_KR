// ============================================================================
// SkyrimAdventureJournal - src/main.cpp (v2.2.3) [Part 1 / 10]
// ============================================================================
#include "PCH.h"
#include "Paths.h"
#include "PrismaUI_API.h"

namespace
{
    constexpr std::uint32_t kSerializationUniqueID = 0x53414A4CU; // SAJL
    constexpr std::uint32_t kSerializationVersion = 1;
    constexpr std::uint32_t kRecordChronicle = 0x4348524EU;        // CHRN
    constexpr std::uint32_t kRecordSeenQuests = 0x53515354U;       // SQST
    constexpr std::uint32_t kRecordSeenLocations = 0x534C4F43U;    // SLOC
    constexpr std::uint32_t kRecordLastLocation = 0x4C4C4F43U;     // LLOC
    constexpr std::uint32_t kRecordAcceptedQuests = 0x41515354U;   // AQST (v2.1)
    constexpr std::uint32_t kRecordTrackedStats = 0x54535441U;     // TSTA (v2.1)
    constexpr std::uint32_t kRecordExtraCounters = 0x45434E54U;    // ECNT (v2.1)
    constexpr std::uint32_t kRecordEbonyBlade = 0x45424C44U;       // EBLD (v2.2.3+)
    constexpr std::uint32_t kRecordFallenCompanions = 0x46434D50U; // FCMP (v2.2.3+)
    constexpr std::uint32_t kRecordRealDay = 0x52444159U;          // RDAY (v2.2.3+: 오전 5시 기준 실날짜·하루 묶음)

    // 장기 회차(100~300시간) 코세이브 비대화 및 PrismaUI Invoke 프리징 방지 상한
    constexpr std::size_t kMaxChronicleEntries = 2000;
    constexpr std::int64_t kToggleDebounceMs = 220;
    constexpr std::int64_t kMenuSyncCooldownMs = 300;
    constexpr int kBusinessDayCutoffHour = 5; // 오전 05:00 기준 하루 전환
    constexpr RE::FormID kEbonyBladeFormID = 0x0004A38F; // Skyrim.esm DA08EbonyBlade

    struct SkillEntry
    {
        RE::ActorValue av;
        const char* krName;
        const char* uncapperKey;
        const char* altUncapperKey;
    };

    constexpr std::array<SkillEntry, 18> kSkills = {{
        { RE::ActorValue::kOneHanded,   "한손 무기",   "onehanded",   "" },
        { RE::ActorValue::kTwoHanded,   "양손 무기",   "twohanded",   "" },
        { RE::ActorValue::kArchery,     "궁술",        "marksman",    "archery" },
        { RE::ActorValue::kBlock,       "방어",        "block",       "" },
        { RE::ActorValue::kSmithing,    "제련",        "smithing",    "" },
        { RE::ActorValue::kHeavyArmor,  "중갑",        "heavyarmor",  "" },
        { RE::ActorValue::kLightArmor,  "경갑",        "lightarmor",  "" },
        { RE::ActorValue::kPickpocket,  "소매치기",    "pickpocket",  "" },
        { RE::ActorValue::kLockpicking, "자물쇠 따기", "lockpicking", "" },
        { RE::ActorValue::kSneak,       "은신",        "sneak",       "" },
        { RE::ActorValue::kAlchemy,     "연금술",      "alchemy",     "" },
        { RE::ActorValue::kSpeech,      "화술",        "speechcraft", "speech" },
        { RE::ActorValue::kAlteration,  "변화 마법",   "alteration",  "" },
        { RE::ActorValue::kConjuration, "소환 마법",   "conjuration", "" },
        { RE::ActorValue::kDestruction, "파괴 마법",   "destruction", "" },
        { RE::ActorValue::kIllusion,    "환영 마법",   "illusion",    "" },
        { RE::ActorValue::kRestoration, "회복 마법",   "restoration", "" },
        { RE::ActorValue::kEnchanting,  "마법 부여",   "enchanting",  "" }
    }};

    constexpr std::array<const char*, 12> kTamrielMonths = {{
        "1월 아침별의 달",
        "2월 여명의 달",
        "3월 첫 파종의 달",
        "4월 비의 손길 달",
        "5월 두 번째 파종의 달",
        "6월 한해의 중간 달",
        "7월 태양의 정점 달",
        "8월 마지막 파종의 달",
        "9월 난로불의 달",
        "10월 서리내림의 달",
        "11월 황혼의 달",
        "12월 저녁별의 달"
    }};

    struct CCHouseDef
    {
        const char* key;
        const char* plugin;
    };

    constexpr std::array<CCHouseDef, 8> kCCHouses = {{
        { "cc_tundra",      "ccEEJSSE001-Hstead.esm" },
        { "cc_myrwatch",    "ccEEJSSE002-Tower.esl" },
        { "cc_shadowfoot",  "ccEEJSSE003-Hollow.esl" },
        { "cc_hendraheim",  "ccEEJSSE004-Hall.esl" },
        { "cc_bloodchill",  "ccEEJSSE005-Cave.esm" },
        { "cc_goldenhills", "ccVSVSSE004-BeAFarmer.esl" },
        { "cc_gallows",     "ccRMSSSE001-NecroHouse.esl" },
        { "cc_nchuanthumz", "ccCBHSSE001-Gaunt.esl" }
    }};

    constexpr std::array<RE::FormID, 9> kHoldCrimeFactionIDs = {{
        0x000267E3, // Eastmarch
        0x00028170, // Falkreath
        0x00029DB0, // Haafingar
        0x0002816D, // Hjaalmarch
        0x0002816E, // Pale
        0x0002816C, // Reach
        0x0002816B, // Rift
        0x000267EA, // Whiterun
        0x0002816F  // Winterhold
    }};

    struct DaedricInfo
    {
        const char* edid;
        const char* hintKr;
    };

    constexpr std::array<DaedricInfo, 15> kDaedricQuests = {{
        { "da01", "윈터홀드 남쪽 아주라의 성소" },
        { "da02", "윈드헬름 동쪽 보에시아의 성소" },
        { "da03", "팔크리스 성문 앞 길목의 개 소문" },
        { "da04", "윈터홀드 북쪽 빙하 속 셉티무스의 전초기지" },
        { "da05", "팔크리스 감옥에 갇힌 신딩의 이야기" },
        { "da06", "리프튼 서쪽 라가슈부르 오크 요새" },
        { "da07", "던스타의 신화 여명회 박물관" },
        { "da08", "화이트런 여관의 영주 자녀 소문" },
        { "da09", "솔리튜드 서쪽 킬크리쓰 산 성소" },
        { "da10", "마르카스의 버려진 저택" },
        { "da11", "마르카스 언더스톤 요새의 망자의 전당" },
        { "da13", "마르카스 북동쪽 페리아이트의 성소" },
        { "da14", "선술집에서 술 내기를 거는 낯선 남자 샘" },
        { "da15", "솔리튜드 거리를 헤매는 광인 데르베닌" },
        { "da16", "던스타 여관의 끝없는 악몽 소문" }
    }};

    enum class AdventureCategory
    {
        Main,
        Daedric,
        Side,
        Misc
    };

    struct QuestSummary
    {
        std::string name;
        std::string sourceMod;
        std::vector<std::string> activeObjectives;
        std::vector<std::string> completedObjectives;
    };

    struct ChronicleEntry
    {
        std::string kind;      // "location", "adventure", "milestone"
        std::string gameDate;  // "4E 201년 8월 마지막 파종의 달 27일"
        std::string title;     // "화이트런" or "목소리의 길"
        std::string detail;    // "첫 발견" or "주요 모험 완료" or "리버우드 (루칸 발레리우스)"
        std::string tag;       // terrain tag, category, "accepted", "ebony_kill", "companion_death"
    };

    struct LastLocationInfo
    {
        std::string name;
        std::string terrainType = "wilds";
        std::string terrainKr = "스카이림의 야외";
        std::string gameDate;
    };

    struct CompanionDeathRecord
    {
        std::string name;
        std::string location;
        std::string gameDate;
    };

    struct PendingQuestContext
    {
        std::string location;
        std::string source;
        std::string gameDate;
        std::int64_t timestampMs = 0;
    };

    struct SkillCapConfig
    {
        bool uncapperDetected = false;
        int defaultCap = 100;
        std::array<int, 18> perSkillCap = {
            100, 100, 100, 100, 100, 100,
            100, 100, 100, 100, 100, 100,
            100, 100, 100, 100, 100, 100
        };
    };

    struct AchStateExport
    {
        bool done = false;
        bool failed = false;
        int current = 0;
        bool untracked = false;
    };

    struct CollectedFaction
    {
        std::string name;
        int rank = 0;
        std::string rankTitle;
        std::string sourceMod;
    };

    struct ActiveEffectsSummary
    {
        std::string standingStone;
        std::string shrineBlessing;
        std::string wintersunDeity;
    };

    struct LocalizedNamesResult
    {
        std::map<std::string, std::string> entries;
        RE::BGSLocation* hallOfVigilantLoc = nullptr;
        RE::BGSLocation* bloatedGrottoLoc = nullptr;
        RE::TESWorldSpace* solstheimWorld = nullptr;
    };

    struct MapMarkerVisitResult
    {
        bool hallVisited = false;
        bool bloatedVisited = false;
        int solstheimDiscoveredCount = 0;
    };

    struct ShoutMasteryResult
    {
        int shoutsLearned = 0;
        int shoutsMastered = 0;
        bool soulTearMastered = false;
    };

    struct SnapshotResult
    {
        bool ok = false;
        std::string playerName;
        std::string safePlayerName;
        std::string txtContent;
        std::string jsonContent;
    };

    // 메뉴 열림/닫힘 시점 캐시 (메인 스레드 전용 — 퀘스트 수주 출처 정확도 향상)
    struct InteractionCache
    {
        std::string lastSpeaker;
        std::int64_t lastSpeakerMs = 0;
        std::string lastBookTitle;
        std::int64_t lastBookMs = 0;
        std::int64_t lastContainerMs = 0;
    };

    struct JournalState
    {
        std::mutex mtx;
        bool sessionInitialized = false;
        bool loadedFromCosave = false;
        bool realDayLoadedFromCosave = false;
        std::string sessionStamp;

        // Per-business-day diff tracking (오전 5시 기준 하루 단위로 RDAY 코세이브에 보존)
        std::string firstRealDayKey;  // 첫 시작 영업일 ("YYYY-MM-DD")
        std::string activeRealDayKey; // 현재 누적 중인 영업일 ("YYYY-MM-DD")
        std::unordered_set<RE::FormID> sessionStartVisibleQuests;
        std::unordered_set<RE::FormID> sessionStartCompletedQuests;
        std::vector<std::string> sessionDiscoveredLocations;
        std::unordered_set<std::string> sessionDiscoveredSet;
        std::uint32_t sessionRadiantMiscCompletions = 0;
        std::unordered_map<RE::FormID, PendingQuestContext> pendingQuestContexts;
        std::unordered_set<RE::FormID> knownCompanionRefs;
        std::unordered_set<RE::FormID> recordedDeadCompanionRefs;

        // Persistent per-save data (saved into SKSE Cosave)
        std::vector<ChronicleEntry> chronicle;
        std::unordered_set<RE::FormID> recordedCompletedQuests;
        std::unordered_set<RE::FormID> recordedAcceptedQuests;
        std::unordered_set<std::string> recordedLocations;
        LastLocationInfo lastLocation;
        std::map<std::string, std::int32_t> trackedStats;
        std::uint32_t radiantMiscExtraCompletions = 0;
        std::uint32_t dragonsSlainFallback = 0;
        std::unordered_set<RE::FormID> killedDragonRefs;
        std::uint32_t ebonyBladeKills = 0;
        std::vector<CompanionDeathRecord> ebonyBladeVictims;
        std::vector<CompanionDeathRecord> fallenCompanions;
    };

    JournalState g_state;
    InteractionCache g_interact; // 메인 스레드에서만 접근
    std::mutex g_skillCapMtx;
    SkillCapConfig g_skillCapCfg{};

    // Prisma UI & Hotkey state
    PRISMA_UI_API::IVPrismaUI1* g_prismaUI = nullptr;
    PrismaView g_journalView = 0;
    std::atomic<bool> g_prismaDomReady{ false };
    std::atomic<bool> g_journalOpen{ false };
    std::atomic<bool> g_pendingOpen{ false };
    std::atomic<std::int64_t> g_lastToggleMs{ 0 };
    std::atomic<std::int64_t> g_lastMenuSyncMs{ 0 };
    std::mutex g_hotkeyMtx;
    JournalPaths::HotkeyConfig g_hotkeyCfg{};

    // 활성 세이브 파일명 추적 (OnSerializationRevert 영향 밖에서 독립 유지)
    struct SaveTrackingState
    {
        std::string pendingLoadSaveName;
        std::string activeSaveName;
        bool isUnsavedNewGame = false;
    };
    std::mutex g_saveTrackMtx;
    SaveTrackingState g_saveTrack{};
// ==================== [END OF PART 1 / 10] ====================
// ==================== [START OF PART 2 / 10] ====================
    // --------------------------------------------------------
    // Utility helpers (시간 · 오전 5시 기준 영업일 · 문자열 · 필터)
    // --------------------------------------------------------
    std::int64_t GetSteadyNowMs()
    {
        using namespace std::chrono;
        return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }

template <class SettingT>
    const char* ReadStringSettingCompileSafe(SettingT* a_setting)
    {
        if (!a_setting) {
            return nullptr;
        }
        if constexpr (requires { a_setting->GetType(); a_setting->GetString(); }) {
            if (a_setting->GetType() == RE::Setting::Type::kString) {
                return a_setting->GetString();
            }
            return nullptr;
        } else if constexpr (requires { a_setting->data.s; }) {
            return a_setting->data.s;
        } else {
            return nullptr;
        }
    }

    __declspec(noinline) void QueryEngineLocalSavePathImpl(std::string* a_out)
    {
        if (!a_out) {
            return;
        }
        if (auto* ini = RE::INISettingCollection::GetSingleton()) {
            if (auto* setting = ini->GetSetting("sLocalSavePath:General")) {
                if (const char* val = ReadStringSettingCompileSafe(setting); val && val[0] != '\0') {
                    *a_out = val;
                }
            }
        }
    }

    bool SafeQueryEngineLocalSavePathSEH(std::string* a_out)
    {
        if (!a_out) {
            return false;
        }
        __try {
            QueryEngineLocalSavePathImpl(a_out);
            return true;
        } __except (1) {
            return false;
        }
    }

    std::string GetEngineLocalSavePathSafe()
    {
        std::string out;
        if (!SafeQueryEngineLocalSavePathSEH(&out)) {
            out.clear();
        }
        return out;
    }

    std::string ExtractSKSEMessageString(const SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg || !a_msg->data) {
            return "";
        }
        const char* raw = static_cast<const char*>(a_msg->data);
        const std::size_t maxLen = (a_msg->dataLen > 0) ? static_cast<std::size_t>(a_msg->dataLen) : 4096u;
        std::size_t actualLen = 0;
        while (actualLen < maxLen && raw[actualLen] != '\0') {
            ++actualLen;
        }
        return std::string(raw, actualLen);
    }

    std::filesystem::path GetOutputDirectorySafe()
    {
        const std::string localSavePath = GetEngineLocalSavePathSafe();
        try {
            if (auto logDir = SKSE::log::log_directory(); logDir.has_value()) {
                return JournalPaths::GetOutputDirectory(*logDir, localSavePath);
            }
        } catch (...) {
        }
        return JournalPaths::GetOutputDirectory({}, localSavePath);
    }

    std::filesystem::path GetSavesDirectorySafe()
    {
        const std::string localSavePath = GetEngineLocalSavePathSafe();
        try {
            if (auto logDir = SKSE::log::log_directory(); logDir.has_value()) {
                return JournalPaths::GetSavesDirectory(*logDir, localSavePath);
            }
        } catch (...) {
        }
        return JournalPaths::GetSavesDirectory({}, localSavePath);
    }

    std::string GetCurrentRealTimestamp(const char* fmt)
    {
        auto now = std::chrono::system_clock::now();
        std::time_t tt = std::chrono::system_clock::to_time_t(now);
        std::tm localTm{};
        localtime_s(&localTm, &tt);
        std::ostringstream oss;
        oss << std::put_time(&localTm, fmt);
        return oss.str();
    }

    // 오전 05:00 기준 영업일 키 ("YYYY-MM-DD") 반환 (새벽 00:00~04:59는 전날로 묶음)
    std::string GetBusinessDayKey()
    {
        auto shifted = std::chrono::system_clock::now() - std::chrono::hours(kBusinessDayCutoffHour);
        std::time_t tt = std::chrono::system_clock::to_time_t(shifted);
        std::tm localTm{};
        localtime_s(&localTm, &tt);
        std::ostringstream oss;
        oss << std::put_time(&localTm, "%Y-%m-%d");
        return oss.str();
    }

    // "YYYY-MM-DD" -> "YY/MM/DD"
    std::string FormatShortDateYYMMDD(const std::string& ymd)
    {
        if (ymd.size() >= 10 && ymd[4] == '-' && ymd[7] == '-') {
            return ymd.substr(2, 2) + "/" + ymd.substr(5, 2) + "/" + ymd.substr(8, 2);
        }
        return "";
    }

    // 그레고리력 "YYYY-MM-DD" -> 절대 일수 (윤년·월말·서머타임 오차 0)
    bool ParseDateKeyToDays(const std::string& ymd, std::int64_t& outDays)
    {
        if (ymd.size() < 10 || ymd[4] != '-' || ymd[7] != '-') {
            return false;
        }
        try {
            std::int64_t y = std::stoll(ymd.substr(0, 4));
            unsigned m = static_cast<unsigned>(std::stoul(ymd.substr(5, 2)));
            unsigned d = static_cast<unsigned>(std::stoul(ymd.substr(8, 2)));
            if (m < 1 || m > 12 || d < 1 || d > 31) {
                return false;
            }
            y -= (m <= 2) ? 1 : 0;
            const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
            const unsigned yoe = static_cast<unsigned>(y - era * 400);
            const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
            const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
            outDays = era * 146097 + static_cast<std::int64_t>(doe) - 719468;
            return true;
        } catch (...) {
            return false;
        }
    }

    // 첫 시작 영업일 대비 달력 경과일 (1일차부터 시작, 시계 역행 시 최소 1 방어)
    int ComputeRealDayNumber(const std::string& firstDayKey, const std::string& currentDayKey)
    {
        std::int64_t firstD = 0;
        std::int64_t curD = 0;
        if (!ParseDateKeyToDays(firstDayKey, firstD) || !ParseDateKeyToDays(currentDayKey, curD)) {
            return 1;
        }
        std::int64_t diff = curD - firstD;
        return (diff >= 0) ? static_cast<int>(diff + 1) : 1;
    }

    std::string GetInGameDateString(int* outDaysPassed = nullptr, std::uint32_t* outYear = nullptr)
    {
        if (auto* cal = RE::Calendar::GetSingleton()) {
            std::uint32_t year = cal->GetYear();
            std::uint32_t month = cal->GetMonth();
            std::uint32_t day = cal->GetDay();
            int daysPassed = static_cast<int>(std::floor(cal->GetDaysPassed())) + 1;
            if (outDaysPassed) {
                *outDaysPassed = daysPassed;
            }
            if (outYear) {
                *outYear = year;
            }
            const char* monthStr = (month < kTamrielMonths.size()) ? kTamrielMonths[month] : "알 수 없는 달";
            std::ostringstream dss;
            dss << "4E " << year << "년 " << monthStr << " " << day << "일";
            return dss.str();
        }
        if (outDaysPassed) {
            *outDaysPassed = 1;
        }
        if (outYear) {
            *outYear = 201;
        }
        return "4E 201년 8월 마지막 파종의 달 17일";
    }

    std::string ToLowerAscii(std::string s)
    {
        for (char& ch : s) {
            if (ch >= 'A' && ch <= 'Z') {
                ch = static_cast<char>(ch - 'A' + 'a');
            }
        }
        return s;
    }

    std::string TrimAscii(std::string s)
    {
        std::size_t start = 0;
        while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
            ++start;
        }
        std::size_t end = s.size();
        while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
            --end;
        }
        return s.substr(start, end - start);
    }

    bool ContainsAny(const std::string& lowerText, const std::vector<const char*>& patterns)
    {
        for (const char* pat : patterns) {
            if (lowerText.find(pat) != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    std::string EscapeJson(const std::string& input)
    {
        std::string out;
        out.reserve(input.size() + 16);
        for (unsigned char c : input) {
            switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8]{};
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
            }
        }
        return out;
    }

    std::string EscapeJsString(const std::string& input)
    {
        std::string out;
        out.reserve(input.size() + 64);
        for (unsigned char c : input) {
            switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\'': out += "\\'"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '<':  out += "\\u003c"; break;
            case '>':  out += "\\u003e"; break;
            default:
                if (c < 0x20) {
                    char buf[8]{};
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
            }
        }
        return out;
    }

    // <Alias=...> / <Alias.ShortName=...> / <Global=...> 미치환 태그 한글 치환 (v2.2.1 보강)
    std::string SanitizeObjectiveText(const std::string& input)
    {
        if (input.find('<') == std::string::npos) {
            return input;
        }
        std::string out;
        out.reserve(input.size());
        std::size_t pos = 0;

        while (pos < input.size()) {
            std::size_t open = input.find('<', pos);
            if (open == std::string::npos) {
                out.append(input, pos, std::string::npos);
                break;
            }
            out.append(input, pos, open - pos);

            std::size_t close = input.find('>', open + 1);
            if (close == std::string::npos) {
                out.append(input, open, std::string::npos);
                break;
            }

            std::string tag = input.substr(open + 1, close - open - 1);
            std::string tagLow = ToLowerAscii(tag);

            bool isAliasTag = (tagLow.rfind("alias=", 0) == 0) || (tagLow.rfind("alias.", 0) == 0);
            bool isGlobalTag = (tagLow.rfind("global=", 0) == 0) || (tagLow.rfind("global.", 0) == 0);

            if (isAliasTag) {
                auto eqPos = tagLow.find('=');
                std::string aliasLow = (eqPos != std::string::npos) ? tagLow.substr(eqPos + 1) : tagLow.substr(6);
                if (ContainsAny(aliasLow, {
                        "location", "loc", "hold", "dungeon", "cave", "fort", "city",
                        "town", "place", "camp", "ruin", "mine", "shrine", "sanctuary",
                        "keep", "barrow", "tower", "inn", "farm", "house", "hall", "lair",
                        "outpost", "settlement", "village", "region", "area", "site", "store", "shop" })) {
                    out += "해당 지역";
                } else if (ContainsAny(aliasLow, {
                        "letter", "note", "book", "journal", "scroll", "missive",
                        "bounty", "contract", "document", "map", "tome", "page", "diary" })) {
                    out += "쪽지";
                } else if (ContainsAny(aliasLow, {
                        "item", "weapon", "armor", "sword", "axe", "bow", "shield",
                        "ring", "amulet", "gem", "artifact", "relic", "key", "gold",
                        "potion", "chest", "treasure", "loot", "gemstone", "staff", "dagger" })) {
                    out += "해당 물건";
                } else {
                    out += "해당 대상";
                }
            } else if (isGlobalTag) {
                out += "지정 수량";
            } else {
                out.append(input, open, close - open + 1);
            }

            pos = close + 1;
        }
        return out;
    }

    std::string SanitizeFilename(const std::string& input)
    {
        std::string out;
        out.reserve(input.size());
        for (unsigned char c : input) {
            if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*') {
                out.push_back('_');
            } else if (c < 0x20) {
                continue;
            } else {
                out.push_back(static_cast<char>(c));
            }
        }
        if (out.empty()) {
            out = "Dovahkiin";
        }
        return out;
    }

    std::string GetSourceFileName(RE::TESForm* form)
    {
        if (!form) {
            return "Unknown";
        }
        if (auto* file = form->GetFile(0)) {
            return std::string(file->GetFilename());
        }
        return "Dynamic";
    }

    bool IsPluginLoaded(RE::TESDataHandler* dh, std::string_view pluginName)
    {
        if (!dh) {
            return false;
        }
        return dh->LookupLoadedModByName(pluginName) != nullptr ||
               dh->LookupLoadedLightModByName(pluginName) != nullptr;
    }

    bool IsAnyPluginMatchingLoaded(RE::TESDataHandler* dh, const std::vector<const char*>& patterns)
    {
        if (!dh) {
            return false;
        }
        for (auto* file : dh->files) {
            if (!file || file->compileIndex == 0xFF) {
                continue;
            }
            std::string low = ToLowerAscii(std::string(file->GetFilename()));
            if (ContainsAny(low, patterns)) {
                return true;
            }
        }
        return false;
    }

    bool IsTwoHandedWeapon(RE::TESForm* a_form)
    {
        if (!a_form) {
            return false;
        }
        if (auto* weap = a_form->As<RE::TESObjectWEAP>()) {
            switch (weap->GetWeaponType()) {
            case RE::WEAPON_TYPE::kTwoHandSword:
            case RE::WEAPON_TYPE::kTwoHandAxe:
            case RE::WEAPON_TYPE::kBow:
            case RE::WEAPON_TYPE::kCrossbow:
                return true;
            default:
                return false;
            }
        }
        return false;
    }

    std::string GetCurrentPlayerLocationName()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            return "스카이림 야외";
        }
        if (auto* loc = player->GetCurrentLocation(); loc && loc->GetName() && loc->GetName()[0] != '\0') {
            return loc->GetName();
        }
        if (auto* cell = player->GetParentCell(); cell && cell->GetName() && cell->GetName()[0] != '\0') {
            return cell->GetName();
        }
        return "스카이림 야외";
    }

    bool IsProtectedChronicleEntry(const ChronicleEntry& entry)
    {
        if (entry.kind == "milestone" && entry.tag == "start") {
            return true;
        }
        return entry.tag == "companion_death" || entry.tag == "ebony_kill";
    }

    void AppendChronicleLocked(ChronicleEntry entry)
    {
        g_state.chronicle.push_back(std::move(entry));
        if (g_state.chronicle.size() > kMaxChronicleEntries) {
            std::size_t toRemove = g_state.chronicle.size() - kMaxChronicleEntries;
            std::vector<ChronicleEntry> kept;
            kept.reserve(g_state.chronicle.size());
            for (auto& item : g_state.chronicle) {
                if (toRemove > 0 && !IsProtectedChronicleEntry(item)) {
                    --toRemove;
                    continue;
                }
                kept.push_back(std::move(item));
            }
            g_state.chronicle = std::move(kept);
        }
    }

    std::pair<std::string, std::string> ClassifyMarkerType(std::uint16_t rawType)
    {
        switch (rawType) {
        case 1:
        case 35: case 36: case 37: case 38: case 39: case 40:
        case 41: case 42: case 43: case 44: case 45: case 46:
        case 47: case 48: case 49: case 50: case 51: case 52:
            return { "city", "웅장한 대도시와 성채" };
        case 2: case 3: case 13: case 14: case 19: case 21: case 30: case 33:
            return { "town", "평화로운 마을과 정착지" };
        case 8:
            return { "dwemer", "신비로운 드워프 유적" };
        case 7: case 31: case 32:
            return { "nordic", "고대 노드의 무덤과 유적" };
        case 4: case 15:
            return { "cave", "어둠이 감도는 동굴과 광산" };
        case 6: case 22: case 28:
            return { "fort", "낡은 요새와 성채" };
        case 12:
            return { "dragon", "고대 용의 둥지" };
        case 5: case 16: case 17: case 29:
            return { "camp", "야영지와 거점" };
        case 18: case 25: case 34:
            return { "shrine", "고대 선돌과 성소" };
        case 9: case 27:
            return { "coast", "차가운 해안과 난파선" };
        case 10: case 23:
            return { "forest", "깊은 숲과 신성한 숲터" };
        case 24: case 26: case 11:
            return { "mountain", "험준한 설산과 고개" };
        default:
            return { "wilds", "미지의 스카이림 대지" };
        }
    }

    const char* CategoryToTag(AdventureCategory cat)
    {
        switch (cat) {
        case AdventureCategory::Main:    return "main";
        case AdventureCategory::Daedric: return "daedric";
        case AdventureCategory::Side:    return "side";
        case AdventureCategory::Misc:    return "misc";
        }
        return "misc";
    }

    const char* CategoryToKrDetail(AdventureCategory cat)
    {
        switch (cat) {
        case AdventureCategory::Main:    return "주요 모험 완료";
        case AdventureCategory::Daedric: return "데이드릭 모험 완료";
        case AdventureCategory::Side:    return "모험 완료";
        case AdventureCategory::Misc:    return "소소한 의뢰 완료";
        }
        return "모험 완료";
    }

    bool IsBlockedQuestName(const std::string& name)
    {
        std::string low = ToLowerAscii(TrimAscii(name));
        if (low == "bypass" || low == "sunhelm") {
            return true;
        }
        static const std::vector<const char*> kBadQuestPatterns = {
            "creaturedialogue", "dialogue", "scene", "handler", "fills ",
            "debug", "dummy", "manager", "controller",
            "ostim", "sexlab", "amorous", "schlong", "beeing female", "ocum",
            "sunhelm"
        };
        return ContainsAny(low, kBadQuestPatterns);
    }

bool IsBlockedQuestSource(RE::TESQuest* quest)
    {
        std::string src = ToLowerAscii(GetSourceFileName(quest));
        static const std::vector<const char*> kBadSources = {
            "ostim", "ocum", "oinflation", "ovirginity", "osmp", "osound", "osa.esm",
            "sexlab", "amorousadventures", "aa_ostim", "moreadventuresforostim",
            "beeingfemale", "slavetats", "slal", "schlong", "sos", "vsuframework",
            "nwsfollowerframework", "traits autopop",
            "smartharvest", "dress up lovers", "skyrimoutfitsystem",
            "sunhelm"
        };
        return ContainsAny(src, kBadSources);
    }

    bool HasDisplayedObjective(RE::TESQuest* quest)
    {
        if (!quest) {
            return false;
        }
        for (auto* obj : quest->objectives) {
            if (!obj) {
                continue;
            }
            const char* text = obj->displayText.c_str();
            if (!text || text[0] == '\0') {
                continue;
            }
            auto st = obj->state.get();
            if (st == RE::QUEST_OBJECTIVE_STATE::kDisplayed ||
                st == RE::QUEST_OBJECTIVE_STATE::kCompletedDisplayed) {
                return true;
            }
        }
        return false;
    }

    bool HasActiveDisplayedObjective(RE::TESQuest* quest)
    {
        if (!quest) {
            return false;
        }
        for (auto* obj : quest->objectives) {
            if (!obj) {
                continue;
            }
            if (obj->state.get() != RE::QUEST_OBJECTIVE_STATE::kDisplayed) {
                continue;
            }
            const char* text = obj->displayText.c_str();
            if (text && text[0] != '\0' && !IsBlockedQuestName(text)) {
                return true;
            }
        }
        return false;
    }

    std::string GetQuestDisplayTitle(RE::TESQuest* quest)
    {
        if (!quest) {
            return "";
        }
        const char* name = quest->GetName();
        if (name && name[0] != '\0') {
            return SanitizeObjectiveText(name);
        }
        for (auto* obj : quest->objectives) {
            if (!obj) {
                continue;
            }
            if (obj->state.get() != RE::QUEST_OBJECTIVE_STATE::kDisplayed) {
                continue;
            }
            const char* text = obj->displayText.c_str();
            if (text && text[0] != '\0' && !IsBlockedQuestName(text)) {
                return SanitizeObjectiveText(text);
            }
        }
        return "";
    }

    bool IsJournalVisibleActive(RE::TESQuest* quest)
    {
        if (!quest || !quest->IsRunning() || quest->IsCompleted()) {
            return false;
        }
        if (IsBlockedQuestSource(quest)) {
            return false;
        }
        const char* name = quest->GetName();
        if (!name || name[0] == '\0') {
            auto qType = quest->GetType();
            if (qType == RE::QUEST_DATA::Type::kMiscellaneous ||
                qType == RE::QUEST_DATA::Type::kNone) {
                return HasActiveDisplayedObjective(quest);
            }
            return false;
        }
        if (IsBlockedQuestName(name)) {
            return false;
        }
        return HasDisplayedObjective(quest);
    }

    bool IsRealCompletedQuest(RE::TESQuest* quest)
    {
        if (!quest || !quest->IsCompleted()) {
            return false;
        }
        const char* name = quest->GetName();
        if (!name || name[0] == '\0') {
            return false;
        }
        if (IsBlockedQuestSource(quest) || IsBlockedQuestName(name)) {
            return false;
        }
        if (quest->GetType() == RE::QUEST_DATA::Type::kNone && quest->objectives.empty()) {
            return false;
        }
        return true;
    }

    AdventureCategory ClassifyQuest(RE::TESQuest* quest)
    {
        using QType = RE::QUEST_DATA::Type;
        switch (quest->GetType()) {
        case QType::kMainQuest:
        case QType::kDLC01_Vampire:
        case QType::kDLC02_Dragonborn:
            return AdventureCategory::Main;
        case QType::kDaedric:
            return AdventureCategory::Daedric;
        case QType::kMiscellaneous:
        case QType::kNone:
            return AdventureCategory::Misc;
        default:
            return AdventureCategory::Side;
        }
    }
// ==================== [END OF PART 2 / 10] ====================
// ==================== [START OF PART 3 / 10] ====================
    bool IsOfficialEsmSource(const std::string& srcLow)
    {
        return srcLow == "skyrim.esm" ||
               srcLow == "update.esm" ||
               srcLow == "dawnguard.esm" ||
               srcLow == "hearthfires.esm" ||
               srcLow == "dragonborn.esm";
    }

    // 공백 없는 영문 카멜케이스 개발자용 내부 팩션명 차단 (예: WEPrisonerFreedCombatCaptorFaction)
    bool IsDevCamelCaseFactionName(const std::string& rawName)
    {
        if (rawName.size() <= 7) {
            return false;
        }
        if (rawName.compare(rawName.size() - 7, 7, "Faction") != 0) {
            return false;
        }
        bool hasPrefixUpper = false;
        bool hasPrefixLower = false;
        for (std::size_t i = 0; i < rawName.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(rawName[i]);
            if (c >= 0x80 || c == ' ' || c == '\t') {
                return false;
            }
            if (i < rawName.size() - 7) {
                if (c >= 'A' && c <= 'Z') hasPrefixUpper = true;
                if (c >= 'a' && c <= 'z') hasPrefixLower = true;
            }
        }
        return hasPrefixUpper || hasPrefixLower;
    }

    // 공식 ESM 출처 팩션은 실제 가입 가능한 공식 길드/세력 화이트리스트만 통과 (AI·인카운터 제어용 팩션 원천 차단)
    bool IsOfficialJoinableFaction(RE::TESFaction* fac, const std::string& rawName, const std::string& edidLow)
    {
        if (!fac) {
            return false;
        }

        // 1) 검증된 공식 바닐라 길드 FormID
        RE::FormID fid = fac->GetFormID();
        switch (fid) {
        case 0x00048362: // CompanionsFaction
        case 0x00029DA9: // ThievesGuildFaction
        case 0x0001F259: // CollegeofWinterholdFaction
        case 0x0001BDB3: // DarkBrotherhoodFaction
        case 0x0002BF9A: // CWImperialFaction
        case 0x0002BF9B: // CWSonsFaction
            return true;
        default:
            break;
        }

        // 2) 공식 길드/세력 EditorID 화이트리스트
        static const std::unordered_set<std::string> kOfficialGuildEdids = {
            "companionsfaction",
            "thievesguildfaction",
            "collegeofwinterholdfaction",
            "darkbrotherhoodfaction",
            "bardscollegefaction",
            "dlc1hunterfaction",
            "dlc1vampirefaction",
            "cwimperialfaction",
            "cwsonsfaction",
            "greybeardfaction",
            "bladesfaction"
        };
        if (!edidLow.empty()) {
            return kOfficialGuildEdids.contains(edidLow);
        }

        // 3) po3_Tweaks 미설치 환경(EDID 빈 문자열) 대비 공식 세력 표시명 엄격 매칭
        std::string rawLow = ToLowerAscii(rawName);
        if (IsDevCamelCaseFactionName(rawName)) {
            return false;
        }
        static const std::vector<const char*> kOfficialNoise = {
            "makes enemy", "enemy", "captor", "combat", "weprisoner", "prisoner",
            "crime", "guard", "dialogue", "dialog", "faction", "potential",
            "current", "dismissed", "citizen", "bandit", "job", "dummy", "debug", "test"
        };
        if (ContainsAny(rawLow, kOfficialNoise)) {
            return false;
        }
        static const std::vector<const char*> kOfficialNames = {
            "컴패니언즈", "컴패니언", "동료단", "companions",
            "도둑 길드", "도둑길드", "thieves guild",
            "윈터홀드 마법대학", "윈터홀드 대학", "마법대학", "college of winterhold",
            "다크 브라더후드", "다크브라더후드", "암흑 형제단", "dark brotherhood",
            "바드 대학", "바드대학", "음유시인 대학", "bards college",
            "던가드", "여명수비대", "새벽수비대", "dawnguard",
            "볼키하르", "volkihar",
            "제국군", "제국 군단", "imperial legion",
            "스톰클록", "폭풍망토", "stormcloak",
            "그레이비어드", "회색수염", "greybeard",
            "블레이드", "칼날단", "blades"
        };
        return ContainsAny(rawLow, kOfficialNames);
    }

    bool IsBlockedFaction(RE::TESFaction* fac, const std::string& rawName, const std::string& displayName, const std::string& edid)
    {
        if (!fac) {
            return true;
        }
        std::string srcLow = ToLowerAscii(GetSourceFileName(fac));
        std::string edidLow = ToLowerAscii(edid);

        // 공식 ESM 5종: 실제 가입 가능한 공식 길드/세력 화이트리스트만 허용
        if (IsOfficialEsmSource(srcLow)) {
            return !IsOfficialJoinableFaction(fac, rawName, edidLow);
        }

        // 알려진 주요 서드파티 길드(드래곤본 박물관 / 모험가 길드) 우선 허용
        if (edidLow == "dbm_explorersguildfaction" ||
            edidLow == "dbm_museumfaction" ||
            edidLow.find("hsorank") != std::string::npos) {
            return false;
        }

        // 서드파티 유틸리티·프레임워크·성인/동료 내부 팩션 출처 차단
        static const std::vector<const char*> kBadSources = {
            "schlong", "sos", "ostim", "ocum", "oinflation", "ovirginity", "osmp", "osound",
            "osa.esm", "sexlab", "amorousadventures", "aa_ostim", "moreadventuresforostim",
            "beeingfemale", "slavetats", "slal", "vsuframework", "nwsfollowerframework",
            "inigo", "lucien", "kaidan", "auri", "xelzaz", "thogra", "recorder",
            "racemenu", "obody", "xpmse", "cbbe", "3bbb", "fnis", "precision",
            "valhalla", "ordinator", "experience", "sunhelm", "biggie traits",
            "traits autopop", "the book of origins", "faction ranks", "smartharvest",
            "dress up lovers", "skyrimoutfitsystem", "sacrosanct", "growl",
            "xxsutility", "utility", "framework", "system", "script",
            "helper", "tracker", "storage", "config", "mcm"
        };
        if (ContainsAny(srcLow, kBadSources)) {
            return true;
        }

        // 공백 없는 영문 카멜케이스 개발자용 내부명 차단
        if (IsDevCamelCaseFactionName(rawName)) {
            return true;
        }

        std::string rawLow = ToLowerAscii(rawName);
        std::string nameLow = ToLowerAscii(displayName);
        static const std::vector<const char*> kBadNames = {
            "charm faction", "allegiance faction", "player faction", "potential follower",
            "current follower", "dismissed follower", "shares horse", "version",
            "dialog setup", "stagefaction", "lovers count", "futanari", "schlong",
            "virgin", "pregnant", "slave", "erotic", "ostim", "sexlab", "debug",
            "dummy", "test", "프레임워크", "동료 팩션", "부모 팩션",
            "utility", "framework", "system", "script", "makes enemy", "captor",
            "combat", "weprisoner", "helper", "tracker", "storage", "config", "mcm"
        };
        if (ContainsAny(rawLow, kBadNames) || ContainsAny(nameLow, kBadNames) || ContainsAny(edidLow, kBadNames)) {
            return true;
        }
        return false;
    }

    // 공식 팩션은 EditorID 기준으로 먼저 정규화 -> 한글패치·통팩 번역 차이에 따른 중복 카드 원천 차단
    std::string ResolveFriendlyFactionName(RE::TESFaction* fac)
    {
        const char* rawName = fac->GetName();
        const char* edidRaw = fac->GetFormEditorID();
        std::string nameStr = (rawName && rawName[0] != '\0') ? std::string(rawName) : "";
        std::string edidStr = (edidRaw && edidRaw[0] != '\0') ? std::string(edidRaw) : "";
        std::string nameLow = ToLowerAscii(nameStr);
        std::string edidLow = ToLowerAscii(edidStr);

        // 1순위: 공식 바닐라/주요 모드 EditorID 정규화 (번역 표기 차이 통합)
        static const std::map<std::string, const char*> kKnownGuilds = {
            { "companionsfaction",          "컴패니언즈" },
            { "thievesguildfaction",        "도둑 길드" },
            { "collegeofwinterholdfaction", "윈터홀드 마법대학" },
            { "darkbrotherhoodfaction",     "다크 브라더후드" },
            { "bardscollegefaction",        "바드 대학" },
            { "dlc1hunterfaction",          "던가드" },
            { "dlc1vampirefaction",         "볼키하르 뱀파이어" },
            { "cwimperialfaction",          "제국군" },
            { "cwsonsfaction",              "스톰클록" },
            { "greybeardfaction",           "그레이비어드" },
            { "bladesfaction",              "블레이드" },
            { "dbm_explorersguildfaction",  "드래곤본 박물관" },
            { "dbm_museumfaction",          "드래곤본 박물관" },
            { "hsorank",                    "모험가 길드" }
        };

        if (!edidLow.empty()) {
            if (auto it = kKnownGuilds.find(edidLow); it != kKnownGuilds.end()) {
                return it->second;
            }
            if (edidLow.find("hsorank") != std::string::npos) {
                return "모험가 길드";
            }
        }

        // 2순위: HoneyPopcorn / Adventurer's Guild 내부 랭크 팩션 및 번역 변형 통합
        if (nameLow == "hsorank" ||
            nameLow == "the adventurer's guild" ||
            nameLow == "adventurer's guild" ||
            nameLow == "adventurers guild") {
            return "모험가 길드";
        }
        if (nameStr == "동료단" || nameStr == "컴패니언") {
            return "컴패니언즈";
        }
        if (nameStr == "도둑길드") {
            return "도둑 길드";
        }
        if (nameStr == "윈터홀드 대학" || nameStr == "마법대학") {
            return "윈터홀드 마법대학";
        }
        if (nameStr == "음유시인 대학" || nameStr == "바드대학") {
            return "바드 대학";
        }
        if (nameStr == "암흑 형제단" || nameStr == "다크브라더후드") {
            return "다크 브라더후드";
        }
        if (nameStr == "회색수염") {
            return "그레이비어드";
        }
        if (nameStr == "칼날단") {
            return "블레이드";
        }

        return nameStr;
    }

    // --------------------------------------------------------
    // Compile-safe & SEH-protected helpers (SE 1.5.97 + AE safe)
    // 주의: __try 함수 내부에는 C++ 소멸자 객체를 두지 않고 noinline 헬퍼로 분리 (MSVC C2712 방지)
    // --------------------------------------------------------
    template <class PlayerT, class FactionT>
    int QueryFactionBounty(PlayerT* a_player, FactionT* a_fac, bool& a_supported)
    {
        if constexpr (requires { a_player->GetCrimeGoldValue(a_fac); }) {
            a_supported = true;
            return static_cast<int>(a_player->GetCrimeGoldValue(a_fac));
        } else if constexpr (requires { a_fac->GetCrimeGold(); }) {
            a_supported = true;
            return static_cast<int>(a_fac->GetCrimeGold());
        } else {
            a_supported = false;
            return 0;
        }
    }

    int SafeQueryCrimeGoldByFormIDSEH(RE::PlayerCharacter* a_player, RE::FormID a_facId, bool* a_supported)
    {
        if (!a_player || !a_supported) {
            if (a_supported) *a_supported = false;
            return 0;
        }
        __try {
            auto* rawForm = RE::TESForm::LookupByID(a_facId);
            if (!rawForm || rawForm->GetFormType() != RE::FormType::Faction) {
                *a_supported = false;
                return 0;
            }
            auto* fac = static_cast<RE::TESFaction*>(rawForm);
            return QueryFactionBounty(a_player, fac, *a_supported);
        } __except (1) {
            *a_supported = false;
            return 0;
        }
    }

    __declspec(noinline) void QueryInventoryKeysAndGoldImpl(RE::PlayerCharacter* a_player, bool* a_outHouses5, int* a_outGold)
    {
        auto invMap = a_player->GetInventoryCounts([](RE::TESBoundObject& a_obj) {
            return a_obj.GetFormID() == 0x0000000F || a_obj.Is(RE::FormType::KeyMaster);
        });
        for (const auto& [obj, cnt] : invMap) {
            if (!obj || cnt <= 0) {
                continue;
            }
            RE::FormID fid = obj->GetFormID();
            if (fid == 0x0000000F) {
                *a_outGold = std::max(0, static_cast<int>(cnt));
                continue;
            }
            // Vanilla 5 house key FormIDs (Skyrim.esm)
            if (fid == 0x00093B08) { a_outHouses5[0] = true; continue; } // Whiterun Breezehome
            if (fid == 0x000A7B36) { a_outHouses5[1] = true; continue; } // Riften Honeyside
            if (fid == 0x00094391) { a_outHouses5[2] = true; continue; } // Markarth Vlindrel Hall
            if (fid == 0x00021679) { a_outHouses5[3] = true; continue; } // Windhelm Hjerim
            if (fid == 0x000A7B37) { a_outHouses5[4] = true; continue; } // Solitude Proudspire Manor

            if (const char* nm = obj->GetName(); nm && nm[0] != '\0') {
                std::string kLow = ToLowerAscii(nm);
                if (ContainsAny(kLow, { "breezehome", "브리즈홈", "산들바람" })) a_outHouses5[0] = true;
                else if (ContainsAny(kLow, { "honeyside", "허니사이드", "꿀내음", "벌꿀" })) a_outHouses5[1] = true;
                else if (ContainsAny(kLow, { "vlindrel", "블린드렐", "블린드릴" })) a_outHouses5[2] = true;
                else if (ContainsAny(kLow, { "hjerim", "흐예림", "히에림", "흐제림" })) a_outHouses5[3] = true;
                else if (ContainsAny(kLow, { "proudspire", "프라우드스파이어", "자랑스러운 첨탑", "당당한 첨탑" })) a_outHouses5[4] = true;
            }
        }
    }

    bool SafeQueryInventorySEH(RE::PlayerCharacter* a_player, bool* a_outHouses5, int* a_outGold)
    {
        if (!a_player || !a_outHouses5 || !a_outGold) {
            return false;
        }
        __try {
            QueryInventoryKeysAndGoldImpl(a_player, a_outHouses5, a_outGold);
            return true;
        } __except (1) {
            return false;
        }
    }

    __declspec(noinline) void QueryActiveEffectsImpl(RE::PlayerCharacter* a_player, bool a_modWintersun, ActiveEffectsSummary* a_out)
    {
        auto* magicTarget = a_player->AsMagicTarget();
        if (!magicTarget) {
            return;
        }
        auto* effects = magicTarget->GetActiveEffectList();
        if (!effects) {
            return;
        }
        for (auto* ae : *effects) {
            if (!ae || ae->flags.any(RE::ActiveEffect::Flag::kInactive) || !ae->spell) {
                continue;
            }
            const char* spNameRaw = ae->spell->GetName();
            std::string spName = (spNameRaw && spNameRaw[0] != '\0') ? std::string(spNameRaw) : "";
            if (spName.empty()) {
                continue;
            }
            std::string spSrcLow = ToLowerAscii(GetSourceFileName(ae->spell));
            std::string spNameLow = ToLowerAscii(spName);
            auto* mgef = (ae->effect) ? ae->effect->baseEffect : nullptr;
            const char* mgefEdidRaw = mgef ? mgef->GetFormEditorID() : nullptr;
            std::string mgefEdidLow = mgefEdidRaw ? ToLowerAscii(mgefEdidRaw) : "";

            if (a_modWintersun && spSrcLow.find("wintersun") != std::string::npos) {
                if (a_out->wintersunDeity.empty() &&
                    (ContainsAny(spNameLow, { "follower", "devotee", "추종자", "신봉자", "광신도", "신도" }) ||
                     ContainsAny(mgefEdidLow, { "follower", "devotee", "wsn_boon" }))) {
                    a_out->wintersunDeity = spName;
                }
            }

            if (a_out->standingStone.empty() &&
                (ContainsAny(spNameLow, { "선돌", "석비", "stone" }) ||
                 ContainsAny(mgefEdidLow, { "doom", "standingstone", "mundus" }))) {
                if (spNameLow.find("blessing") == std::string::npos && spNameLow.find("축복") == std::string::npos) {
                    a_out->standingStone = spName;
                }
            }

            bool isBlessingKw = mgef && mgef->HasKeywordID(0x000FB988);
            if (a_out->shrineBlessing.empty() &&
                (isBlessingKw || ContainsAny(spNameLow, { "의 축복", "blessing of" }))) {
                if (spSrcLow.find("wintersun") == std::string::npos) {
                    a_out->shrineBlessing = spName;
                }
            }
        }
    }

    bool SafeQueryActiveEffectsSEH(RE::PlayerCharacter* a_player, bool a_modWintersun, ActiveEffectsSummary* a_out)
    {
        if (!a_player || !a_out) {
            return false;
        }
        __try {
            QueryActiveEffectsImpl(a_player, a_modWintersun, a_out);
            return true;
        } __except (1) {
            return false;
        }
    }

    __declspec(noinline) void VisitFactionsImpl(RE::PlayerCharacter* a_player, bool a_isFemale, std::vector<CollectedFaction>* a_out)
    {
        std::map<RE::FormID, std::pair<RE::TESFaction*, std::int8_t>> activeFactions;
        a_player->VisitFactions([&](RE::TESFaction* a_faction, std::int8_t a_rank) -> bool {
            if (!a_faction) {
                return false;
            }
            RE::FormID id = a_faction->GetFormID();
            if (a_rank < 0) {
                activeFactions.erase(id);
            } else {
                activeFactions[id] = { a_faction, a_rank };
            }
            return false;
        });

        std::unordered_map<std::string, std::size_t> factionIndexByName;
        for (const auto& [id, pair] : activeFactions) {
            auto* fac = pair.first;
            std::int8_t rank = pair.second;
            const char* rawNamePtr = fac->GetName();
            std::string rawName = (rawNamePtr && rawNamePtr[0] != '\0') ? std::string(rawNamePtr) : "";
            std::string facName = ResolveFriendlyFactionName(fac);
            if (facName.empty()) {
                continue;
            }
            const char* edidRaw = fac->GetFormEditorID();
            std::string edid = (edidRaw && edidRaw[0] != '\0') ? std::string(edidRaw) : "";
            if (IsBlockedFaction(fac, rawName, facName, edid)) {
                continue;
            }

            std::string rankTitle;
            int idx = 0;
            for (auto* rData : fac->rankData) {
                if (idx == static_cast<int>(rank) && rData) {
                    if (a_isFemale && !rData->femaleRankTitle.empty()) {
                        rankTitle = rData->femaleRankTitle.c_str();
                    } else if (!rData->maleRankTitle.empty()) {
                        rankTitle = rData->maleRankTitle.c_str();
                    } else if (!rData->femaleRankTitle.empty()) {
                        rankTitle = rData->femaleRankTitle.c_str();
                    }
                    break;
                }
                ++idx;
            }

            int rankInt = static_cast<int>(rank);
            auto dupIt = factionIndexByName.find(facName);
            if (dupIt != factionIndexByName.end()) {
                auto& existing = (*a_out)[dupIt->second];
                if (rankInt > existing.rank || (existing.rankTitle.empty() && !rankTitle.empty())) {
                    existing.rank = std::max(existing.rank, rankInt);
                    if (!rankTitle.empty()) {
                        existing.rankTitle = rankTitle;
                    }
                }
            } else {
                factionIndexByName[facName] = a_out->size();
                a_out->push_back({ facName, rankInt, rankTitle, GetSourceFileName(fac) });
            }
        }
    }

    bool SafeVisitFactionsSEH(RE::PlayerCharacter* a_player, bool a_isFemale, std::vector<CollectedFaction>* a_out)
    {
        if (!a_player || !a_out) {
            return false;
        }
        __try {
            VisitFactionsImpl(a_player, a_isFemale, a_out);
            return true;
        } __except (1) {
            return false;
        }
    }

    bool SafeCheckActorDeadSEH(RE::FormID a_actorRefId, bool* a_outIsDead)
    {
        if (!a_outIsDead) {
            return false;
        }
        __try {
            auto* rawForm = RE::TESForm::LookupByID(a_actorRefId);
            if (!rawForm || rawForm->GetFormType() != RE::FormType::ActorCharacter) {
                return false;
            }
            auto* actor = static_cast<RE::Actor*>(rawForm);
            *a_outIsDead = actor->IsDead();
            return true;
        } __except (1) {
            return false;
        }
    }

    // 닐신 섀터쉴드 실제 생사 판정 (RefID 0x0001B139 우선 검증 + 윈드헬름 NPC 블록 이름 검증 폴백 + 1회 캐시)
    __declspec(noinline) void CheckNilsineDeadImpl(bool* a_outIsDead)
    {
        *a_outIsDead = false;

        static RE::FormID s_cachedNilsineRefId = 0;
        static bool s_nilsineScanDone = false;

        auto isNilsineActor = [](RE::Actor* a_actor) -> bool {
            if (!a_actor) {
                return false;
            }
            const char* nm = a_actor->GetName();
            if (!nm || nm[0] == '\0') {
                return false;
            }
            std::string nmStr(nm);
            std::string nmLow = ToLowerAscii(nmStr);
            return nmLow.find("nilsine") != std::string::npos ||
                   nmStr.find("닐신") != std::string::npos ||
                   nmStr.find("닐시네") != std::string::npos ||
                   nmStr.find("닐사인") != std::string::npos;
        };

        const RE::FormID fastCandidates[2] = { s_cachedNilsineRefId, 0x0001B139 };
        for (RE::FormID cid : fastCandidates) {
            if (cid == 0) {
                continue;
            }
            auto* rawForm = RE::TESForm::LookupByID(cid);
            if (rawForm && rawForm->GetFormType() == RE::FormType::ActorCharacter) {
                auto* actor = static_cast<RE::Actor*>(rawForm);
                if (isNilsineActor(actor)) {
                    s_cachedNilsineRefId = cid;
                    *a_outIsDead = actor->IsDead();
                    return;
                }
            }
        }

        if (s_nilsineScanDone) {
            return;
        }
        s_nilsineScanDone = true;

        for (RE::FormID id = 0x0001B080; id <= 0x0001B27F; ++id) {
            if (id == 0x0001B139) {
                continue;
            }
            auto* rawForm = RE::TESForm::LookupByID(id);
            if (!rawForm || rawForm->GetFormType() != RE::FormType::ActorCharacter) {
                continue;
            }
            auto* actor = static_cast<RE::Actor*>(rawForm);
            if (isNilsineActor(actor)) {
                s_cachedNilsineRefId = id;
                *a_outIsDead = actor->IsDead();
                return;
            }
        }
    }

    bool SafeCheckNilsineDeadSEH(bool* a_outIsDead)
    {
        if (!a_outIsDead) {
            return false;
        }
        __try {
            CheckNilsineDeadImpl(a_outIsDead);
            return true;
        } __except (1) {
            *a_outIsDead = false;
            return false;
        }
    }
// ==================== [END OF PART 3 / 10] ====================
// ==================== [START OF PART 4 / 10] ====================
    template <class WordT>
    bool IsWordKnownCompileSafe(WordT* a_word)
    {
        if (!a_word) {
            return false;
        }
        if constexpr (requires { a_word->GetKnown(); }) {
            return a_word->GetKnown();
        } else {
            return (a_word->formFlags & (1u << 6)) != 0; // TESForm::RecordFlags::kKnown
        }
    }

    __declspec(noinline) void CheckShoutAllWordsKnownImpl(RE::TESDataHandler* a_dh, RE::FormID a_localId, const char* a_plugin, bool* a_outAllKnown)
    {
        *a_outAllKnown = false;
        auto* shout = a_dh->LookupForm<RE::TESShout>(a_localId, a_plugin);
        if (!shout) {
            return;
        }
        if constexpr (requires { shout->variations[0].word; }) {
            int knownCount = 0;
            for (int i = 0; i < 3; ++i) {
                if (IsWordKnownCompileSafe(shout->variations[i].word)) {
                    ++knownCount;
                }
            }
            *a_outAllKnown = (knownCount >= 3);
        }
    }

    bool SafeCheckShoutAllWordsKnownSEH(RE::TESDataHandler* a_dh, RE::FormID a_localId, const char* a_plugin, bool* a_outAllKnown)
    {
        if (!a_dh || !a_plugin || !a_outAllKnown) {
            return false;
        }
        __try {
            CheckShoutAllWordsKnownImpl(a_dh, a_localId, a_plugin, a_outAllKnown);
            return true;
        } __except (1) {
            *a_outAllKnown = false;
            return false;
        }
    }

    // 전체 용언 습득·3단어 완성 수 및 던가드 '영혼 찢기' 3단어 실제 습득 판별 (추측 FormID 배제)
    __declspec(noinline) void CollectShoutMasteryImpl(RE::TESDataHandler* a_dh, bool a_dlcDawnguard, ShoutMasteryResult* a_out)
    {
        *a_out = {};
        if (!a_dh) {
            return;
        }
        for (auto* shout : a_dh->GetFormArray<RE::TESShout>()) {
            if (!shout) {
                continue;
            }
            if constexpr (requires { shout->variations[0].word; }) {
                int knownCount = 0;
                for (int i = 0; i < 3; ++i) {
                    if (IsWordKnownCompileSafe(shout->variations[i].word)) {
                        ++knownCount;
                    }
                }
                if (knownCount >= 1) {
                    a_out->shoutsLearned++;
                }
                if (knownCount >= 3) {
                    a_out->shoutsMastered++;
                    if (a_dlcDawnguard && !a_out->soulTearMastered) {
                        std::string srcLow = ToLowerAscii(GetSourceFileName(shout));
                        if (srcLow == "dawnguard.esm") {
                            const char* edidRaw = shout->GetFormEditorID();
                            std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";
                            const char* nmRaw = shout->GetName();
                            std::string nmStr = (nmRaw && nmRaw[0] != '\0') ? std::string(nmRaw) : "";
                            std::string nmLow = ToLowerAscii(nmStr);
                            if (edidLow.find("soultear") != std::string::npos ||
                                nmLow.find("soul tear") != std::string::npos ||
                                nmStr.find("영혼 찢") != std::string::npos ||
                                nmStr.find("소울 티어") != std::string::npos) {
                                a_out->soulTearMastered = true;
                            }
                        }
                    }
                }
            }
        }
    }

    bool SafeCollectShoutMasterySEH(RE::TESDataHandler* a_dh, bool a_dlcDawnguard, ShoutMasteryResult* a_out)
    {
        if (!a_dh || !a_out) {
            return false;
        }
        __try {
            CollectShoutMasteryImpl(a_dh, a_dlcDawnguard, a_out);
            return true;
        } __except (1) {
            *a_out = {};
            return false;
        }
    }

    template <class BookT>
    bool IsBookReadCompileSafe(BookT* a_book)
    {
        if (!a_book) {
            return false;
        }
        if constexpr (requires { a_book->IsRead(); }) {
            return a_book->IsRead();
        } else if constexpr (requires { a_book->data.flags; }) {
            return (static_cast<std::uint32_t>(a_book->data.flags.underlying()) & 0x08u) != 0;
        } else {
            return false;
        }
    }

    // 드래곤본 DLC 검은 서적 실제 읽음 권수 집계 (IsRead 플래그 직접 조회, 제목 기준 중복 제거)
    __declspec(noinline) void CountReadBlackBooksImpl(RE::TESDataHandler* a_dh, int* a_outCount)
    {
        *a_outCount = 0;
        if (!a_dh) {
            return;
        }
        std::unordered_set<std::string> seenTitles;
        for (auto* book : a_dh->GetFormArray<RE::TESObjectBOOK>()) {
            if (!book || !IsBookReadCompileSafe(book)) {
                continue;
            }
            std::string srcLow = ToLowerAscii(GetSourceFileName(book));
            if (srcLow != "dragonborn.esm") {
                continue;
            }
            const char* edidRaw = book->GetFormEditorID();
            std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";
            const char* nmRaw = book->GetName();
            std::string nmStr = (nmRaw && nmRaw[0] != '\0') ? std::string(nmRaw) : "";
            std::string nmLow = ToLowerAscii(nmStr);

            bool isBlackBook =
                (edidLow.find("dlc2blackbook") != std::string::npos) ||
                (nmLow.find("black book") != std::string::npos) ||
                (nmStr.find("검은 서적") != std::string::npos) ||
                (nmStr.find("검은 책") != std::string::npos) ||
                (nmStr.find("블랙 북") != std::string::npos);
            if (!isBlackBook) {
                continue;
            }

            std::string dedupKey = !nmLow.empty() ? nmLow : (!edidLow.empty() ? edidLow : std::to_string(book->GetFormID()));
            if (seenTitles.insert(std::move(dedupKey)).second) {
                (*a_outCount)++;
            }
        }
    }

    bool SafeCountReadBlackBooksSEH(RE::TESDataHandler* a_dh, int* a_outCount)
    {
        if (!a_dh || !a_outCount) {
            return false;
        }
        __try {
            CountReadBlackBooksImpl(a_dh, a_outCount);
            return true;
        } __except (1) {
            *a_outCount = 0;
            return false;
        }
    }

    __declspec(noinline) void GetCurrentSpeakerNameImpl(std::string* a_outName)
    {
        if (auto* topicMgr = RE::MenuTopicManager::GetSingleton()) {
            if (auto speakerRef = topicMgr->speaker.get()) {
                const char* nm = speakerRef->GetName();
                if (nm && nm[0] != '\0') {
                    *a_outName = nm;
                }
            }
        }
    }

    bool SafeGetCurrentSpeakerNameSEH(std::string* a_outName)
    {
        if (!a_outName) {
            return false;
        }
        __try {
            GetCurrentSpeakerNameImpl(a_outName);
            return true;
        } __except (1) {
            return false;
        }
    }

    __declspec(noinline) void GetOpenBookTitleImpl(std::string* a_outTitle)
    {
        if constexpr (requires { RE::BookMenu::GetTargetForm(); }) {
            if (auto* book = RE::BookMenu::GetTargetForm()) {
                const char* nm = book->GetName();
                if (nm && nm[0] != '\0') {
                    *a_outTitle = nm;
                    return;
                }
            }
        }
        if constexpr (requires { RE::BookMenu::GetTargetReference(); }) {
            if (auto ref = RE::BookMenu::GetTargetReference()) {
                const char* nm = ref->GetName();
                if (nm && nm[0] != '\0') {
                    *a_outTitle = nm;
                }
            }
        }
    }

    bool SafeGetOpenBookTitleSEH(std::string* a_outTitle)
    {
        if (!a_outTitle) {
            return false;
        }
        __try {
            GetOpenBookTitleImpl(a_outTitle);
            return true;
        } __except (1) {
            return false;
        }
    }

    template <class ControlMapT>
    bool IsTextEntryActiveCompileSafe(ControlMapT* a_cm)
    {
        if (!a_cm) {
            return false;
        }
        if constexpr (requires { a_cm->textEntryCount; }) {
            return a_cm->textEntryCount > 0;
        } else {
            return false;
        }
    }

    // --------------------------------------------------------
    // 동료 캐시 & 에보니 블레이드/동료 사망 SEH 안전 판정
    // --------------------------------------------------------
    template <class ActorT>
    bool IsCommandedActorCompileSafe(ActorT* a_actor)
    {
        if (!a_actor) {
            return false;
        }
        if constexpr (requires { a_actor->IsCommandedActor(); }) {
            return a_actor->IsCommandedActor();
        } else {
            return false;
        }
    }

    bool IsEbonyBladeWeapon(RE::TESForm* a_form)
    {
        if (!a_form) {
            return false;
        }
        if (a_form->GetFormID() == kEbonyBladeFormID) {
            return true;
        }
        if (const char* edidRaw = a_form->GetFormEditorID(); edidRaw && edidRaw[0] != '\0') {
            std::string edidLow = ToLowerAscii(edidRaw);
            if (edidLow.find("ebonyblade") != std::string::npos) {
                return true;
            }
        }
        if (const char* nm = a_form->GetName(); nm && nm[0] != '\0') {
            std::string nmStr(nm);
            std::string nmLow = ToLowerAscii(nmStr);
            if (nmLow.find("ebony blade") != std::string::npos ||
                nmStr.find("에보니 블레이드") != std::string::npos ||
                nmStr.find("에보니블레이드") != std::string::npos ||
                nmStr.find("흑단 검") != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    struct CompanionDeathEval
    {
        bool isCompanion = false;
        bool isEbonyBladeKill = false;
        std::string victimName;
        std::string locationName;
    };

    __declspec(noinline) void RefreshKnownCompanionsImpl(std::vector<RE::FormID>* a_outIds)
    {
        if (!a_outIds) {
            return;
        }
        auto* procLists = RE::ProcessLists::GetSingleton();
        if (!procLists) {
            return;
        }
        for (const auto& handle : procLists->highActorHandles) {
            auto actorPtr = handle.get();
            if (!actorPtr || actorPtr->IsPlayerRef() || actorPtr->IsDead() || actorPtr->IsDisabled()) {
                continue;
            }
            if (IsCommandedActorCompileSafe(actorPtr.get())) {
                continue;
            }
            if (actorPtr->IsPlayerTeammate()) {
                a_outIds->push_back(actorPtr->GetFormID());
            }
        }
    }

    bool SafeRefreshKnownCompanionsSEH(std::vector<RE::FormID>* a_outIds)
    {
        if (!a_outIds) {
            return false;
        }
        __try {
            RefreshKnownCompanionsImpl(a_outIds);
            return true;
        } __except (1) {
            return false;
        }
    }

    void RefreshKnownCompanionsOnMainThread()
    {
        std::vector<RE::FormID> foundIds;
        if (!SafeRefreshKnownCompanionsSEH(&foundIds) || foundIds.empty()) {
            return;
        }
        std::lock_guard<std::mutex> lock(g_state.mtx);
        for (RE::FormID fid : foundIds) {
            g_state.knownCompanionRefs.insert(fid);
        }
    }

    __declspec(noinline) void EvaluateCompanionDeathImpl(
        RE::FormID a_victimId,
        RE::FormID a_killerId,
        bool a_wasKnownCompanion,
        CompanionDeathEval* a_out)
    {
        if (!a_out || a_victimId == 0) {
            return;
        }
        auto* rawForm = RE::TESForm::LookupByID(a_victimId);
        if (!rawForm || rawForm->GetFormType() != RE::FormType::ActorCharacter) {
            return;
        }
        auto* victim = static_cast<RE::Actor*>(rawForm);
        if (victim->IsPlayerRef() || IsCommandedActorCompileSafe(victim)) {
            return;
        }

        bool isCompanion = a_wasKnownCompanion || victim->IsPlayerTeammate();
        if (!isCompanion) {
            return;
        }

        const char* nm = victim->GetName();
        if (!nm || nm[0] == '\0') {
            return;
        }

        a_out->isCompanion = true;
        a_out->victimName = nm;
        a_out->locationName = GetCurrentPlayerLocationName();

        auto* player = RE::PlayerCharacter::GetSingleton();
        bool killedByPlayer = (a_killerId == 0x00000014) || (player && a_killerId == player->GetFormID());
        if (killedByPlayer && player) {
            if (IsEbonyBladeWeapon(player->GetEquippedObject(false)) ||
                IsEbonyBladeWeapon(player->GetEquippedObject(true))) {
                a_out->isEbonyBladeKill = true;
            }
        }
    }

    bool SafeEvaluateCompanionDeathSEH(
        RE::FormID a_victimId,
        RE::FormID a_killerId,
        bool a_wasKnownCompanion,
        CompanionDeathEval* a_out)
    {
        if (!a_out) {
            return false;
        }
        __try {
            EvaluateCompanionDeathImpl(a_victimId, a_killerId, a_wasKnownCompanion, a_out);
            return true;
        } __except (1) {
            a_out->isCompanion = false;
            a_out->isEbonyBladeKill = false;
            return false;
        }
    }
// ==================== [END OF PART 4 / 10] ====================
// ==================== [START OF PART 5 / 10] ====================
    // --------------------------------------------------------
    // Skyrim Skill Uncapper INI 읽기 전용 파싱 (스킬캡 유동 감지, 미설치 시 바닐라 100 폴백)
    // --------------------------------------------------------
    void ReloadSkillCapConfig()
    {
        SkillCapConfig cfg{};
        try {
            const std::filesystem::path pluginDir = std::filesystem::path("Data") / "SKSE" / "Plugins";
            static constexpr std::array<const char*, 4> kUncapperFiles = {{
                "SkyrimUncapper.ini",
                "SkyrimSkillUncapper.ini",
                "SkyrimUncapper_AE.ini",
                "SkyrimUncapper_SE.ini"
            }};

            for (const char* fname : kUncapperFiles) {
                std::filesystem::path iniPath = pluginDir / fname;
                std::error_code ec;
                if (!std::filesystem::exists(iniPath, ec) || ec) {
                    continue;
                }
                std::ifstream ifs(iniPath);
                if (!ifs.is_open()) {
                    continue;
                }

                std::string section;
                bool useSkillCaps = true;
                bool anyCapParsed = false;
                std::array<int, 18> parsedCaps = cfg.perSkillCap;

                std::string line;
                while (std::getline(ifs, line)) {
                    if (auto semi = line.find(';'); semi != std::string::npos) line.resize(semi);
                    if (auto hash = line.find('#'); hash != std::string::npos) line.resize(hash);
                    line = TrimAscii(line);
                    if (line.empty()) {
                        continue;
                    }
                    if (line.front() == '[' && line.back() == ']') {
                        section = ToLowerAscii(TrimAscii(line.substr(1, line.size() - 2)));
                        continue;
                    }
                    auto eq = line.find('=');
                    if (eq == std::string::npos) {
                        continue;
                    }
                    std::string keyLow = ToLowerAscii(TrimAscii(line.substr(0, eq)));
                    std::string valStr = ToLowerAscii(TrimAscii(line.substr(eq + 1)));

                    if (section == "general" && keyLow == "buseskillcaps") {
                        useSkillCaps = (valStr == "1" || valStr == "true");
                    } else if (section == "skillcaps") {
                        int capVal = 0;
                        try {
                            capVal = static_cast<int>(std::lround(std::stod(valStr)));
                        } catch (...) {
                            continue;
                        }
                        if (capVal < 1 || capVal > 10000) {
                            continue;
                        }
                        for (std::size_t i = 0; i < kSkills.size(); ++i) {
                            std::string k1(kSkills[i].uncapperKey);
                            std::string k2(kSkills[i].altUncapperKey);
                            bool matched = (keyLow == k1 || keyLow == ("i" + k1));
                            if (!matched && !k2.empty()) {
                                matched = (keyLow == k2 || keyLow == ("i" + k2));
                            }
                            if (matched) {
                                parsedCaps[i] = capVal;
                                anyCapParsed = true;
                                break;
                            }
                        }
                    }
                }

                if (useSkillCaps && anyCapParsed) {
                    cfg.perSkillCap = parsedCaps;
                    std::map<int, int> freq;
                    int maxCap = 100;
                    for (int c : parsedCaps) {
                        freq[c]++;
                        if (c > maxCap) maxCap = c;
                    }
                    int bestCap = maxCap;
                    int bestCount = 0;
                    for (const auto& [capVal, cnt] : freq) {
                        if (cnt > bestCount || (cnt == bestCount && capVal > bestCap)) {
                            bestCap = capVal;
                            bestCount = cnt;
                        }
                    }
                    cfg.defaultCap = bestCap;
                    cfg.uncapperDetected = (maxCap != 100);
                    SKSE::log::info("SkillCap loaded from {}: defaultCap={}, maxCap={}, uncapperActive={}",
                        fname, cfg.defaultCap, maxCap, cfg.uncapperDetected);
                    break;
                }
            }
        } catch (...) {
            cfg = SkillCapConfig{};
        }

        {
            std::lock_guard<std::mutex> lock(g_skillCapMtx);
            g_skillCapCfg = cfg;
        }
    }

    // --------------------------------------------------------
    // 인게임 한패 단어 자동 추출 (localizedNames 57키 — SEH 보호, 추측 FormID 배제)
    // --------------------------------------------------------
    __declspec(noinline) void CollectLocalizedNamesImpl(
        RE::TESDataHandler* a_dh,
        bool a_dlcDawnguard,
        bool a_dlcHearthfire,
        bool a_dlcDragonborn,
        bool a_modLotd,
        bool a_modVigilant,
        const std::unordered_map<std::string, std::string>* a_ccPluginToKey,
        LocalizedNamesResult* a_out)
    {
        if (!a_dh || !a_out) {
            return;
        }

        auto trySet = [&](const char* key, const char* rawName) {
            if (!key || !rawName || rawName[0] == '\0') {
                return;
            }
            if (a_out->entries.find(key) == a_out->entries.end()) {
                a_out->entries[key] = rawName;
            }
        };

        // 1) 이미 검증된 RefID 기반 NPC 우선 조회 (po3_Tweaks 미설치 환경에서도 100% 동작)
        if (auto* barbas = RE::TESForm::LookupByID(0x00052536);
            barbas && barbas->GetFormType() == RE::FormType::ActorCharacter) {
            trySet("npc_barbas", barbas->GetName());
        }
        if (auto* silus = RE::TESForm::LookupByID(0x000240CE);
            silus && silus->GetFormType() == RE::FormType::ActorCharacter) {
            trySet("npc_silus", silus->GetName());
        }

        // 2) TESNPC 단일 패스 스캔 (바닐라/DLC EDID 매칭 + LOTD/Vigilant 플러그인·이름 매칭)
        static const std::unordered_map<std::string, const char*> kNpcEdidMap = {
            { "vilkas",               "npc_vilkas" },
            { "tolfdir",              "npc_tolfdir" },
            { "brynjolf",             "npc_brynjolf" },
            { "viarmo",               "npc_viarmo" },
            { "nazir",                "npc_nazir" },
            { "dlc1isran",            "npc_isran" },
            { "legaterikke",          "npc_rikke" },
            { "galmar",               "npc_galmar" },
            { "farengarsecretfire",   "npc_farengar" },
            { "cicero",               "npc_cicero" },
            { "narfi",                "npc_narfi" },
            { "evettesan",            "npc_evette" },
            { "malborn",              "npc_malborn" },
            { "da03barbas",           "npc_barbas" },
            { "da07silusvesuius",     "npc_silus" },
            { "brotherverulus",       "npc_verulus" },
            { "da16erandur",          "npc_erandur" },
            { "astrid",               "npc_astrid" }
        };

        for (auto* npc : a_dh->GetFormArray<RE::TESNPC>()) {
            if (!npc) {
                continue;
            }
            const char* nm = npc->GetName();
            if (!nm || nm[0] == '\0') {
                continue;
            }
            std::string srcLow = ToLowerAscii(GetSourceFileName(npc));
            const char* edidRaw = npc->GetFormEditorID();
            std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";

            if (srcLow == "skyrim.esm" || (a_dlcDawnguard && srcLow == "dawnguard.esm")) {
                if (!edidLow.empty()) {
                    if (auto it = kNpcEdidMap.find(edidLow); it != kNpcEdidMap.end()) {
                        trySet(it->second, nm);
                    } else if (srcLow == "skyrim.esm" && edidLow.find("nahkriin") != std::string::npos) {
                        trySet("npc_nahkriin", nm);
                    }
                }
            } else if (a_modLotd && srcLow == "legacyofthedragonborn.esm") {
                if (a_out->entries.find("npc_auryen") == a_out->entries.end()) {
                    std::string nmStr(nm);
                    std::string nmLow = ToLowerAscii(nmStr);
                    if ((!edidLow.empty() && edidLow.find("auryen") != std::string::npos) ||
                        nmLow.find("auryen") != std::string::npos ||
                        nmStr.find("오리엔") != std::string::npos ||
                        nmStr.find("아우리엔") != std::string::npos) {
                        trySet("npc_auryen", nm);
                    }
                }
            } else if (a_modVigilant && srcLow == "vigilant.esm") {
                if (a_out->entries.find("npc_altano") == a_out->entries.end()) {
                    std::string nmStr(nm);
                    std::string nmLow = ToLowerAscii(nmStr);
                    if ((!edidLow.empty() && edidLow.find("altano") != std::string::npos) ||
                        nmLow.find("altano") != std::string::npos ||
                        nmStr.find("알타노") != std::string::npos) {
                        trySet("npc_altano", nm);
                    }
                }
            }
        }

        // 3) TESWorldSpace 스캔 (솔스트하임 월드스페이스 포인터 포함 추출)
        for (auto* ws : a_dh->GetFormArray<RE::TESWorldSpace>()) {
            if (!ws) {
                continue;
            }
            const char* nm = ws->GetName();
            if (!nm || nm[0] == '\0') {
                continue;
            }
            const char* edidRaw = ws->GetFormEditorID();
            std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";
            if (a_dlcDragonborn) {
                std::string srcLow = ToLowerAscii(GetSourceFileName(ws));
                std::string nmStr(nm);
                std::string nmLow = ToLowerAscii(nmStr);
                if (edidLow == "dlc2solstheimworld" ||
                    (srcLow == "dragonborn.esm" &&
                     (nmLow.find("solstheim") != std::string::npos ||
                      nmStr.find("솔스트하임") != std::string::npos ||
                      nmStr.find("솔츠하임") != std::string::npos))) {
                    trySet("loc_solstheim", nm);
                    if (!a_out->solstheimWorld) {
                        a_out->solstheimWorld = ws;
                    }
                }
            }
            if (edidLow == "skuldafnworld") {
                trySet("loc_skuldafn", nm);
            }
        }

        // 4) BGSLocation 단일 패스 스캔 (지역/도시 19 + 바닐라/DLC 주택 9 + CC 주택 8)
        static const std::unordered_map<std::string, const char*> kLocEdidMap = {
            { "hallofthevigilantlocation",      "loc_hall_of_vigilant" },
            { "dlc1hallofthevigilantlocation",  "loc_hall_of_vigilant" },
            { "helgenlocation",                 "loc_helgen" },
            { "whiterundragonsreachlocation",   "loc_dragonsreach" },
            { "bloatedmansgrottolocation",      "loc_bloated_grotto" },
            { "loreiusfarmlocation",            "loc_loreius_farm" },
            { "ivarsteadlocation",              "loc_ivarstead" },
            { "thalmorembassylocation",         "loc_thalmor_embassy" },
            { "skuldafnlocation",               "loc_skuldafn" },
            { "highhrothgarlocation",           "loc_high_hrothgar" },
            { "whiterunlocation",               "loc_whiterun" },
            { "solitudelocation",               "loc_solitude" },
            { "windhelmlocation",               "loc_windhelm" },
            { "riftenlocation",                 "loc_riften" },
            { "markarthlocation",               "loc_markarth" },
            { "falkreathlocation",              "loc_falkreath" },
            { "morthallocation",                "loc_morthal" },
            { "dawnstarlocation",               "loc_dawnstar" },
            { "winterholdlocation",             "loc_winterhold" },
            { "dlc2solstheimlocation",          "loc_solstheim" },
            { "whiterunbreezehomelocation",     "house_whiterun" },
            { "riftenhoneysidelocation",        "house_riften" },
            { "markarthvlindrelhalllocation",   "house_markarth" },
            { "windhelmhjerimlocation",         "house_windhelm" },
            { "solitudeproudspiremanorlocation","house_solitude" },
            { "byohhouse1location",             "house_falkreath" },
            { "byohhouse2location",             "house_morthal" },
            { "byohhouse3location",             "house_dawnstar" },
            { "dlc2rrseverinmanorlocation",     "house_solstheim" }
        };

        std::unordered_map<std::string, std::string> ccFallbackLocName;

        for (auto* loc : a_dh->GetFormArray<RE::BGSLocation>()) {
            if (!loc) {
                continue;
            }
            const char* nm = loc->GetName();
            if (!nm || nm[0] == '\0') {
                continue;
            }
            std::string srcLow = ToLowerAscii(GetSourceFileName(loc));
            const char* edidRaw = loc->GetFormEditorID();
            std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";

            if (IsOfficialEsmSource(srcLow)) {
                if (!edidLow.empty()) {
                    if (auto it = kLocEdidMap.find(edidLow); it != kLocEdidMap.end()) {
                        const char* key = it->second;
                        bool allowed = true;
                        if (srcLow == "hearthfires.esm" && !a_dlcHearthfire) allowed = false;
                        if (srcLow == "dragonborn.esm" && !a_dlcDragonborn) allowed = false;
                        if (allowed) {
                            trySet(key, nm);
                            if (std::strcmp(key, "loc_hall_of_vigilant") == 0 && !a_out->hallOfVigilantLoc) {
                                a_out->hallOfVigilantLoc = loc;
                            } else if (std::strcmp(key, "loc_bloated_grotto") == 0 && !a_out->bloatedGrottoLoc) {
                                a_out->bloatedGrottoLoc = loc;
                            }
                        }
                    }
                } else {
                    // po3_Tweaks 미설치 환경 대비 핵심 소문 지명 2곳 이름 폴백
                    std::string nmStr(nm);
                    std::string nmLow = ToLowerAscii(nmStr);
                    if (!a_out->hallOfVigilantLoc &&
                        (srcLow == "skyrim.esm" || srcLow == "dawnguard.esm") &&
                        (nmLow.find("hall of the vigilant") != std::string::npos ||
                         nmStr.find("경계병의 회관") != std::string::npos ||
                         nmStr.find("경계자의 회관") != std::string::npos)) {
                        a_out->hallOfVigilantLoc = loc;
                        trySet("loc_hall_of_vigilant", nm);
                    } else if (!a_out->bloatedGrottoLoc &&
                               srcLow == "skyrim.esm" &&
                               (nmLow.find("bloated man") != std::string::npos ||
                                nmStr.find("부풀어 오른") != std::string::npos ||
                                nmStr.find("부푼 자") != std::string::npos ||
                                nmStr.find("부풀은") != std::string::npos)) {
                        a_out->bloatedGrottoLoc = loc;
                        trySet("loc_bloated_grotto", nm);
                    }
                }
            } else if (a_ccPluginToKey) {
                if (auto ccIt = a_ccPluginToKey->find(srcLow); ccIt != a_ccPluginToKey->end()) {
                    std::string houseKey = "house_" + ccIt->second;
                    if (loc->HasKeywordString("LocTypePlayerHouse")) {
                        a_out->entries[houseKey] = nm;
                    } else if (ccFallbackLocName.find(houseKey) == ccFallbackLocName.end()) {
                        ccFallbackLocName[houseKey] = nm;
                    }
                }
            }
        }

        for (const auto& [houseKey, fallbackNm] : ccFallbackLocName) {
            if (a_out->entries.find(houseKey) == a_out->entries.end()) {
                a_out->entries[houseKey] = fallbackNm;
            }
        }
    }

    bool SafeCollectLocalizedNamesSEH(
        RE::TESDataHandler* a_dh,
        bool a_dlcDawnguard,
        bool a_dlcHearthfire,
        bool a_dlcDragonborn,
        bool a_modLotd,
        bool a_modVigilant,
        const std::unordered_map<std::string, std::string>* a_ccPluginToKey,
        LocalizedNamesResult* a_out)
    {
        if (!a_dh || !a_out) {
            return false;
        }
        __try {
            CollectLocalizedNamesImpl(
                a_dh, a_dlcDawnguard, a_dlcHearthfire, a_dlcDragonborn,
                a_modLotd, a_modVigilant, a_ccPluginToKey, a_out);
            return true;
        } __except (1) {
            return false;
        }
    }

    // --------------------------------------------------------
    // ExtraMapMarker 기반 실제 방문(발견) 여부 + 솔스트하임 발견 지점 수 SEH 판정
    // --------------------------------------------------------
    template <class PlayerT, class Fn>
    void ForEachPlayerMapMarkerCompileSafe(PlayerT* a_player, Fn&& a_fn)
    {
        if constexpr (requires { a_player->currentMapMarkers; }) {
            for (const auto& handle : a_player->currentMapMarkers) {
                a_fn(handle);
            }
        } else if constexpr (requires { a_player->GetPlayerRuntimeData().currentMapMarkers; }) {
            for (const auto& handle : a_player->GetPlayerRuntimeData().currentMapMarkers) {
                a_fn(handle);
            }
        }
    }

    template <class MarkerDataT>
    bool IsMapMarkerDiscoveredCompileSafe(MarkerDataT* a_data)
    {
        if (!a_data) {
            return false;
        }
        if constexpr (requires { a_data->flags.any(RE::MapMarkerData::Flag::kCanTravelTo); }) {
            return a_data->flags.any(RE::MapMarkerData::Flag::kCanTravelTo);
        } else {
            return (a_data->flags.underlying() & 0x02) != 0;
        }
    }

    template <class RefT>
    RE::TESWorldSpace* GetRefWorldspaceCompileSafe(RefT* a_ref)
    {
        if (!a_ref) {
            return nullptr;
        }
        if constexpr (requires { a_ref->GetWorldspace(); }) {
            return a_ref->GetWorldspace();
        } else {
            return nullptr;
        }
    }

    __declspec(noinline) void CheckMapMarkerVisitsImpl(
        RE::PlayerCharacter* a_player,
        const LocalizedNamesResult* a_locRes,
        MapMarkerVisitResult* a_out)
    {
        if (!a_player || !a_locRes || !a_out) {
            return;
        }

        std::string hallLocNameLow;
        std::string bloatedLocNameLow;
        if (auto it = a_locRes->entries.find("loc_hall_of_vigilant"); it != a_locRes->entries.end()) {
            hallLocNameLow = ToLowerAscii(it->second);
        }
        if (auto it = a_locRes->entries.find("loc_bloated_grotto"); it != a_locRes->entries.end()) {
            bloatedLocNameLow = ToLowerAscii(it->second);
        }

        std::unordered_set<RE::FormID> seenSolstheimMarkers;

        ForEachPlayerMapMarkerCompileSafe(a_player, [&](const RE::ObjectRefHandle& a_handle) {
            if (!a_locRes->solstheimWorld && a_out->hallVisited && a_out->bloatedVisited) {
                return;
            }
            auto refPtr = a_handle.get();
            if (!refPtr) {
                return;
            }
            auto* extraMarker = refPtr->extraList.GetByType<RE::ExtraMapMarker>();
            if (!extraMarker || !extraMarker->mapData) {
                return;
            }
            if (!IsMapMarkerDiscoveredCompileSafe(extraMarker->mapData)) {
                return;
            }

            if (a_locRes->solstheimWorld) {
                if (GetRefWorldspaceCompileSafe(refPtr.get()) == a_locRes->solstheimWorld) {
                    if (seenSolstheimMarkers.insert(refPtr->GetFormID()).second) {
                        a_out->solstheimDiscoveredCount++;
                    }
                }
            }

            RE::BGSLocation* curLoc = refPtr->GetCurrentLocation();
            const char* rawMarkerName = extraMarker->mapData->locationName.GetFullName();
            std::string markerLow = (rawMarkerName && rawMarkerName[0] != '\0') ? ToLowerAscii(rawMarkerName) : "";

            if (!a_out->hallVisited) {
                bool byLocPtr = (a_locRes->hallOfVigilantLoc && curLoc == a_locRes->hallOfVigilantLoc);
                bool byLocName = (!hallLocNameLow.empty() && !markerLow.empty() && markerLow.find(hallLocNameLow) != std::string::npos);
                bool byFallback = (!markerLow.empty() && ContainsAny(markerLow, { "경계병의 회관", "경계자의 회관", "hall of the vigilant" }));
                if (byLocPtr || byLocName || byFallback) {
                    a_out->hallVisited = true;
                }
            }

            if (!a_out->bloatedVisited) {
                bool byLocPtr = (a_locRes->bloatedGrottoLoc && curLoc == a_locRes->bloatedGrottoLoc);
                bool byLocName = (!bloatedLocNameLow.empty() && !markerLow.empty() && markerLow.find(bloatedLocNameLow) != std::string::npos);
                bool byFallback = (!markerLow.empty() && ContainsAny(markerLow, { "부풀어 오른 자의 동굴", "부푼 자의 동굴", "부풀은", "bloated man" }));
                if (byLocPtr || byLocName || byFallback) {
                    a_out->bloatedVisited = true;
                }
            }
        });
    }

    bool SafeCheckMapMarkerVisitsSEH(
        RE::PlayerCharacter* a_player,
        const LocalizedNamesResult* a_locRes,
        MapMarkerVisitResult* a_out)
    {
        if (!a_player || !a_locRes || !a_out) {
            return false;
        }
        __try {
            CheckMapMarkerVisitsImpl(a_player, a_locRes, a_out);
            return true;
        } __except (1) {
            return false;
        }
    }

    std::string DetectQuestAcceptanceSourceMainThread()
    {
        std::int64_t nowMs = GetSteadyNowMs();

        // 1) 현재 대화 중이거나 최근 6초 이내 대화 종료
        std::string liveSpeaker;
        SafeGetCurrentSpeakerNameSEH(&liveSpeaker);
        if (!liveSpeaker.empty()) {
            g_interact.lastSpeaker = liveSpeaker;
            g_interact.lastSpeakerMs = nowMs;
            return liveSpeaker;
        }
        if (!g_interact.lastSpeaker.empty() && (nowMs - g_interact.lastSpeakerMs) <= 6000) {
            return g_interact.lastSpeaker;
        }

        // 2) 현재 독서 중이거나 최근 6초 이내 책/쪽지 읽음
        if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::BookMenu::MENU_NAME)) {
            std::string bookTitle;
            SafeGetOpenBookTitleSEH(&bookTitle);
            if (!bookTitle.empty()) {
                g_interact.lastBookTitle = bookTitle;
                g_interact.lastBookMs = nowMs;
                return "독서: " + bookTitle;
            }
            return "독서";
        }
        if ((nowMs - g_interact.lastBookMs) <= 6000 && g_interact.lastBookMs > 0) {
            return g_interact.lastBookTitle.empty() ? "독서" : ("독서: " + g_interact.lastBookTitle);
        }

        // 3) 최근 4초 이내 상자/루팅 창 열람 (메리디아의 등불 등 아이템 트리거)
        if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::ContainerMenu::MENU_NAME)) {
            g_interact.lastContainerMs = nowMs;
            return "탐색 중 습득";
        }
        if ((nowMs - g_interact.lastContainerMs) <= 4000 && g_interact.lastContainerMs > 0) {
            return "탐색 중 습득";
        }

        return "현장·소문";
    }

    int GetTrackedStatFromMap(const std::map<std::string, std::int32_t>& statsMap, const std::string& statName)
    {
        if (auto it = statsMap.find(statName); it != statsMap.end()) {
            return it->second;
        }
        std::string targetLow = ToLowerAscii(statName);
        int best = 0;
        for (const auto& [k, v] : statsMap) {
            if (ToLowerAscii(k) == targetLow && v > best) {
                best = v;
            }
        }
        return best;
    }

    int ComputeAttackDamage(RE::PlayerCharacter* player, RE::ActorValueOwner* avOwner)
    {
        int dmg = 0;
        if (auto* rightObj = player->GetEquippedObject(false)) {
            if (auto* weap = rightObj->As<RE::TESObjectWEAP>()) {
                float baseDmg = static_cast<float>(weap->GetAttackDamage());
                float skill = 15.0f;
                if (avOwner) {
                    switch (weap->GetWeaponType()) {
                    case RE::WEAPON_TYPE::kTwoHandSword:
                    case RE::WEAPON_TYPE::kTwoHandAxe:
                        skill = avOwner->GetActorValue(RE::ActorValue::kTwoHanded);
                        break;
                    case RE::WEAPON_TYPE::kBow:
                    case RE::WEAPON_TYPE::kCrossbow:
                        skill = avOwner->GetActorValue(RE::ActorValue::kArchery);
                        break;
                    case RE::WEAPON_TYPE::kOneHandSword:
                    case RE::WEAPON_TYPE::kOneHandDagger:
                    case RE::WEAPON_TYPE::kOneHandAxe:
                    case RE::WEAPON_TYPE::kOneHandMace:
                        skill = avOwner->GetActorValue(RE::ActorValue::kOneHanded);
                        break;
                    default:
                        break;
                    }
                }
                float mult = 1.0f + (skill * 0.005f);
                float dmgMult = avOwner ? avOwner->GetActorValue(RE::ActorValue::kAttackDamageMult) : 1.0f;
                if (dmgMult > 0.01f) {
                    mult *= dmgMult;
                }
                dmg = static_cast<int>(std::lround(baseDmg * mult));
            }
        }
        if (dmg <= 0 && avOwner) {
            dmg = static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kUnarmedDamage)));
        }
        return std::max(0, dmg);
    }

    std::string GetEquippedSlotName(RE::PlayerCharacter* player, RE::BGSBipedObjectForm::BipedObjectSlot slot)
    {
        if (auto* armor = player->GetWornArmor(slot)) {
            const char* nm = armor->GetName();
            if (nm && nm[0] != '\0') {
                return std::string(nm);
            }
        }
        return "";
    }
// ==================== [END OF PART 5 / 10] ====================
// ==================== [START OF PART 6 / 10] ====================
    // --------------------------------------------------------
    // Quest sync (메인 스레드에서 게임 데이터 수집 후 짧은 락으로 상태 반영)
    // a_allowCurrentLocation == false (세이브/스냅샷 시점): 캐시 없는 지연 감지 퀘스트에 현재 위치 덮어쓰기 방지
    // --------------------------------------------------------
    void SyncQuestChangesOnMainThread(bool a_allowCurrentLocation)
    {
        auto* dataHandler = RE::TESDataHandler::GetSingleton();
        if (!dataHandler) {
            return;
        }

        struct QuestSyncRow
        {
            RE::FormID fid;
            bool isActive;
            bool isCompleted;
            AdventureCategory cat;
            std::string cleanName;
        };

        std::vector<QuestSyncRow> rows;
        const auto& questArr = dataHandler->GetFormArray<RE::TESQuest>();
        rows.reserve(256);

for (auto* quest : questArr) {
            if (!quest) {
                continue;
            }
            bool act = IsJournalVisibleActive(quest);
            bool comp = IsRealCompletedQuest(quest);
            if (!act && !comp) {
                continue;
            }
            std::string cleanName = GetQuestDisplayTitle(quest);
            if (cleanName.empty()) {
                continue;
            }
            rows.push_back({
                quest->GetFormID(),
                act,
                comp,
                ClassifyQuest(quest),
                std::move(cleanName)
            });
        }

        std::string dateStr = GetInGameDateString();
        std::string locName;
        std::string liveSource;
        if (a_allowCurrentLocation) {
            locName = GetCurrentPlayerLocationName();
            liveSource = DetectQuestAcceptanceSourceMainThread();
        }
        std::int64_t nowMs = GetSteadyNowMs();

        std::lock_guard<std::mutex> lock(g_state.mtx);
        if (!g_state.sessionInitialized) {
            return;
        }

        // 오래된 임시 수주 컨텍스트 정리 (10분 초과)
        for (auto it = g_state.pendingQuestContexts.begin(); it != g_state.pendingQuestContexts.end(); ) {
            if ((nowMs - it->second.timestampMs) > 600000) {
                it = g_state.pendingQuestContexts.erase(it);
            } else {
                ++it;
            }
        }

        for (const auto& r : rows) {
            if (r.isActive) {
                if (r.cat == AdventureCategory::Misc && g_state.recordedCompletedQuests.erase(r.fid) > 0) {
                    g_state.radiantMiscExtraCompletions++;
                    g_state.sessionRadiantMiscCompletions++;
                    g_state.recordedAcceptedQuests.erase(r.fid);
                }
                if (g_state.recordedAcceptedQuests.insert(r.fid).second) {
                    ChronicleEntry entry;
                    entry.kind = "adventure";
                    entry.title = r.cleanName;
                    entry.tag = "accepted";

                    auto ctxIt = g_state.pendingQuestContexts.find(r.fid);
                    if (ctxIt != g_state.pendingQuestContexts.end()) {
                        const auto& ctx = ctxIt->second;
                        entry.gameDate = ctx.gameDate.empty() ? dateStr : ctx.gameDate;
                        entry.detail = ctx.source.empty() ? ctx.location : (ctx.location + " (" + ctx.source + ")");
                        g_state.pendingQuestContexts.erase(ctxIt);
                    } else if (a_allowCurrentLocation) {
                        entry.gameDate = dateStr;
                        entry.detail = liveSource.empty() ? locName : (locName + " (" + liveSource + ")");
                    } else {
                        entry.gameDate = dateStr;
                        entry.detail = "여정 중 수주";
                    }
                    AppendChronicleLocked(std::move(entry));
                }
            } else if (r.isCompleted) {
                g_state.pendingQuestContexts.erase(r.fid);
                if (g_state.recordedCompletedQuests.insert(r.fid).second) {
                    g_state.recordedAcceptedQuests.insert(r.fid);
                    ChronicleEntry entry;
                    entry.kind = "adventure";
                    entry.gameDate = dateStr;
                    entry.title = r.cleanName;
                    entry.detail = CategoryToKrDetail(r.cat);
                    entry.tag = CategoryToTag(r.cat);
                    AppendChronicleLocked(std::move(entry));
                }
            }
        }
    }

    // --------------------------------------------------------
    // SKSE Cosave Serialization helpers (기존 9종 유지 + 신규 RDAY 추가)
    // --------------------------------------------------------
    bool WriteString(SKSE::SerializationInterface* a_intfc, const std::string& str)
    {
        std::uint32_t len = static_cast<std::uint32_t>(str.size());
        if (!a_intfc->WriteRecordData(&len, sizeof(len))) {
            return false;
        }
        if (len > 0 && !a_intfc->WriteRecordData(str.data(), len)) {
            return false;
        }
        return true;
    }

    bool ReadString(SKSE::SerializationInterface* a_intfc, std::string& out)
    {
        std::uint32_t len = 0;
        if (!a_intfc->ReadRecordData(&len, sizeof(len))) {
            return false;
        }
        if (len > 1024 * 1024) {
            return false;
        }
        out.resize(len);
        if (len > 0 && !a_intfc->ReadRecordData(out.data(), len)) {
            return false;
        }
        return true;
    }

    void OnSerializationRevert(SKSE::SerializationInterface*)
    {
        g_interact = {};
        std::lock_guard<std::mutex> lock(g_state.mtx);
        g_state.sessionInitialized = false;
        g_state.loadedFromCosave = false;
        g_state.realDayLoadedFromCosave = false;
        g_state.sessionStamp.clear();
        g_state.firstRealDayKey.clear();
        g_state.activeRealDayKey.clear();
        g_state.sessionStartVisibleQuests.clear();
        g_state.sessionStartCompletedQuests.clear();
        g_state.sessionDiscoveredLocations.clear();
        g_state.sessionDiscoveredSet.clear();
        g_state.sessionRadiantMiscCompletions = 0;
        g_state.pendingQuestContexts.clear();
        g_state.knownCompanionRefs.clear();
        g_state.recordedDeadCompanionRefs.clear();
        g_state.chronicle.clear();
        g_state.recordedCompletedQuests.clear();
        g_state.recordedAcceptedQuests.clear();
        g_state.recordedLocations.clear();
        g_state.lastLocation = {};
        g_state.trackedStats.clear();
        g_state.radiantMiscExtraCompletions = 0;
        g_state.dragonsSlainFallback = 0;
        g_state.killedDragonRefs.clear();
        g_state.ebonyBladeKills = 0;
        g_state.ebonyBladeVictims.clear();
        g_state.fallenCompanions.clear();
        SKSE::log::info("Cosave reverted.");
    }

    void OnSerializationSave(SKSE::SerializationInterface* a_intfc)
    {
        // 코세이브 기록 직전 누락된 퀘스트 변화 먼저 동기화 (세이브 장소 오탐 방지 모드)
        if (g_state.sessionInitialized) {
            SyncQuestChangesOnMainThread(false);
        }

        std::lock_guard<std::mutex> lock(g_state.mtx);

        if (a_intfc->OpenRecord(kRecordChronicle, kSerializationVersion)) {
            std::uint32_t count = static_cast<std::uint32_t>(g_state.chronicle.size());
            a_intfc->WriteRecordData(&count, sizeof(count));
            for (const auto& entry : g_state.chronicle) {
                WriteString(a_intfc, entry.kind);
                WriteString(a_intfc, entry.gameDate);
                WriteString(a_intfc, entry.title);
                WriteString(a_intfc, entry.detail);
                WriteString(a_intfc, entry.tag);
            }
        }

        if (a_intfc->OpenRecord(kRecordSeenQuests, kSerializationVersion)) {
            std::uint32_t count = static_cast<std::uint32_t>(g_state.recordedCompletedQuests.size());
            a_intfc->WriteRecordData(&count, sizeof(count));
            for (RE::FormID id : g_state.recordedCompletedQuests) {
                a_intfc->WriteRecordData(&id, sizeof(id));
            }
        }

        if (a_intfc->OpenRecord(kRecordSeenLocations, kSerializationVersion)) {
            std::uint32_t count = static_cast<std::uint32_t>(g_state.recordedLocations.size());
            a_intfc->WriteRecordData(&count, sizeof(count));
            for (const auto& loc : g_state.recordedLocations) {
                WriteString(a_intfc, loc);
            }
        }

        if (a_intfc->OpenRecord(kRecordLastLocation, kSerializationVersion)) {
            WriteString(a_intfc, g_state.lastLocation.name);
            WriteString(a_intfc, g_state.lastLocation.terrainType);
            WriteString(a_intfc, g_state.lastLocation.terrainKr);
            WriteString(a_intfc, g_state.lastLocation.gameDate);
        }

        if (a_intfc->OpenRecord(kRecordAcceptedQuests, kSerializationVersion)) {
            std::uint32_t count = static_cast<std::uint32_t>(g_state.recordedAcceptedQuests.size());
            a_intfc->WriteRecordData(&count, sizeof(count));
            for (RE::FormID id : g_state.recordedAcceptedQuests) {
                a_intfc->WriteRecordData(&id, sizeof(id));
            }
        }

        if (a_intfc->OpenRecord(kRecordTrackedStats, kSerializationVersion)) {
            std::uint32_t count = static_cast<std::uint32_t>(g_state.trackedStats.size());
            a_intfc->WriteRecordData(&count, sizeof(count));
            for (const auto& [k, v] : g_state.trackedStats) {
                WriteString(a_intfc, k);
                a_intfc->WriteRecordData(&v, sizeof(v));
            }
        }

        if (a_intfc->OpenRecord(kRecordExtraCounters, kSerializationVersion)) {
            a_intfc->WriteRecordData(&g_state.radiantMiscExtraCompletions, sizeof(g_state.radiantMiscExtraCompletions));
            a_intfc->WriteRecordData(&g_state.dragonsSlainFallback, sizeof(g_state.dragonsSlainFallback));
        }

        if (a_intfc->OpenRecord(kRecordEbonyBlade, kSerializationVersion)) {
            a_intfc->WriteRecordData(&g_state.ebonyBladeKills, sizeof(g_state.ebonyBladeKills));
            std::uint32_t vCount = static_cast<std::uint32_t>(g_state.ebonyBladeVictims.size());
            a_intfc->WriteRecordData(&vCount, sizeof(vCount));
            for (const auto& v : g_state.ebonyBladeVictims) {
                WriteString(a_intfc, v.name);
                WriteString(a_intfc, v.location);
                WriteString(a_intfc, v.gameDate);
            }
        }

        if (a_intfc->OpenRecord(kRecordFallenCompanions, kSerializationVersion)) {
            std::uint32_t fCount = static_cast<std::uint32_t>(g_state.fallenCompanions.size());
            a_intfc->WriteRecordData(&fCount, sizeof(fCount));
            for (const auto& f : g_state.fallenCompanions) {
                WriteString(a_intfc, f.name);
                WriteString(a_intfc, f.location);
                WriteString(a_intfc, f.gameDate);
            }
        }

        if (a_intfc->OpenRecord(kRecordRealDay, kSerializationVersion)) {
            WriteString(a_intfc, g_state.firstRealDayKey);
            WriteString(a_intfc, g_state.activeRealDayKey);
            a_intfc->WriteRecordData(&g_state.sessionRadiantMiscCompletions, sizeof(g_state.sessionRadiantMiscCompletions));

            std::uint32_t visCount = static_cast<std::uint32_t>(g_state.sessionStartVisibleQuests.size());
            a_intfc->WriteRecordData(&visCount, sizeof(visCount));
            for (RE::FormID id : g_state.sessionStartVisibleQuests) {
                a_intfc->WriteRecordData(&id, sizeof(id));
            }

            std::uint32_t compCount = static_cast<std::uint32_t>(g_state.sessionStartCompletedQuests.size());
            a_intfc->WriteRecordData(&compCount, sizeof(compCount));
            for (RE::FormID id : g_state.sessionStartCompletedQuests) {
                a_intfc->WriteRecordData(&id, sizeof(id));
            }

            std::uint32_t locCount = static_cast<std::uint32_t>(g_state.sessionDiscoveredLocations.size());
            a_intfc->WriteRecordData(&locCount, sizeof(locCount));
            for (const auto& loc : g_state.sessionDiscoveredLocations) {
                WriteString(a_intfc, loc);
            }
        }

        SKSE::log::info("Cosave saved: chronicle={}, seenQuests={}, accepted={}, stats={}, ebony={}, fallen={}, realDay={}/{} (todayLocs={})",
            g_state.chronicle.size(),
            g_state.recordedCompletedQuests.size(),
            g_state.recordedAcceptedQuests.size(),
            g_state.trackedStats.size(),
            g_state.ebonyBladeKills,
            g_state.fallenCompanions.size(),
            g_state.firstRealDayKey,
            g_state.activeRealDayKey,
            g_state.sessionDiscoveredLocations.size());
    }

    void OnSerializationLoad(SKSE::SerializationInterface* a_intfc)
    {
        std::lock_guard<std::mutex> lock(g_state.mtx);

        g_state.realDayLoadedFromCosave = false;
        g_state.firstRealDayKey.clear();
        g_state.activeRealDayKey.clear();
        g_state.sessionStartVisibleQuests.clear();
        g_state.sessionStartCompletedQuests.clear();
        g_state.sessionDiscoveredLocations.clear();
        g_state.sessionDiscoveredSet.clear();
        g_state.sessionRadiantMiscCompletions = 0;

        g_state.chronicle.clear();
        g_state.recordedCompletedQuests.clear();
        g_state.recordedAcceptedQuests.clear();
        g_state.recordedLocations.clear();
        g_state.lastLocation = {};
        g_state.trackedStats.clear();
        g_state.radiantMiscExtraCompletions = 0;
        g_state.dragonsSlainFallback = 0;
        g_state.killedDragonRefs.clear();
        g_state.pendingQuestContexts.clear();
        g_state.knownCompanionRefs.clear();
        g_state.recordedDeadCompanionRefs.clear();
        g_state.ebonyBladeKills = 0;
        g_state.ebonyBladeVictims.clear();
        g_state.fallenCompanions.clear();

        std::uint32_t type = 0;
        std::uint32_t version = 0;
        std::uint32_t length = 0;
        bool anyLoaded = false;

        while (a_intfc->GetNextRecordInfo(type, version, length)) {
            if (version != kSerializationVersion) {
                continue;
            }
            if (type == kRecordChronicle) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    g_state.chronicle.reserve(std::min<std::size_t>(count, kMaxChronicleEntries));
                    for (std::uint32_t i = 0; i < count; ++i) {
                        ChronicleEntry e;
                        if (!ReadString(a_intfc, e.kind) ||
                            !ReadString(a_intfc, e.gameDate) ||
                            !ReadString(a_intfc, e.title) ||
                            !ReadString(a_intfc, e.detail) ||
                            !ReadString(a_intfc, e.tag)) {
                            SKSE::log::warn("Corrupted chronicle entry at index {}; stopping record read.", i);
                            break;
                        }
                        e.title = SanitizeObjectiveText(e.title);
                        AppendChronicleLocked(std::move(e));
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordSeenQuests) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        RE::FormID oldId = 0, newId = 0;
                        if (!a_intfc->ReadRecordData(&oldId, sizeof(oldId))) {
                            break;
                        }
                        if (a_intfc->ResolveFormID(oldId, newId)) {
                            g_state.recordedCompletedQuests.insert(newId);
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordAcceptedQuests) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        RE::FormID oldId = 0, newId = 0;
                        if (!a_intfc->ReadRecordData(&oldId, sizeof(oldId))) {
                            break;
                        }
                        if (a_intfc->ResolveFormID(oldId, newId)) {
                            g_state.recordedAcceptedQuests.insert(newId);
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordSeenLocations) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        std::string loc;
                        if (!ReadString(a_intfc, loc)) {
                            break;
                        }
                        g_state.recordedLocations.insert(std::move(loc));
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordLastLocation) {
                if (ReadString(a_intfc, g_state.lastLocation.name) &&
                    ReadString(a_intfc, g_state.lastLocation.terrainType) &&
                    ReadString(a_intfc, g_state.lastLocation.terrainKr) &&
                    ReadString(a_intfc, g_state.lastLocation.gameDate)) {
                    anyLoaded = true;
                }
            } else if (type == kRecordTrackedStats) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 5000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        std::string k;
                        std::int32_t v = 0;
                        if (!ReadString(a_intfc, k) || !a_intfc->ReadRecordData(&v, sizeof(v))) {
                            break;
                        }
                        g_state.trackedStats[std::move(k)] = v;
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordExtraCounters) {
                a_intfc->ReadRecordData(&g_state.radiantMiscExtraCompletions, sizeof(g_state.radiantMiscExtraCompletions));
                a_intfc->ReadRecordData(&g_state.dragonsSlainFallback, sizeof(g_state.dragonsSlainFallback));
                anyLoaded = true;
            } else if (type == kRecordEbonyBlade) {
                std::uint32_t kills = 0;
                std::uint32_t vCount = 0;
                if (a_intfc->ReadRecordData(&kills, sizeof(kills)) &&
                    a_intfc->ReadRecordData(&vCount, sizeof(vCount)) && vCount < 10000) {
                    g_state.ebonyBladeKills = kills;
                    g_state.ebonyBladeVictims.reserve(vCount);
                    for (std::uint32_t i = 0; i < vCount; ++i) {
                        CompanionDeathRecord rec;
                        if (!ReadString(a_intfc, rec.name) ||
                            !ReadString(a_intfc, rec.location) ||
                            !ReadString(a_intfc, rec.gameDate)) {
                            break;
                        }
                        g_state.ebonyBladeVictims.push_back(std::move(rec));
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordFallenCompanions) {
                std::uint32_t fCount = 0;
                if (a_intfc->ReadRecordData(&fCount, sizeof(fCount)) && fCount < 10000) {
                    g_state.fallenCompanions.reserve(fCount);
                    for (std::uint32_t i = 0; i < fCount; ++i) {
                        CompanionDeathRecord rec;
                        if (!ReadString(a_intfc, rec.name) ||
                            !ReadString(a_intfc, rec.location) ||
                            !ReadString(a_intfc, rec.gameDate)) {
                            break;
                        }
                        g_state.fallenCompanions.push_back(std::move(rec));
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordRealDay) {
                std::string firstKey;
                std::string activeKey;
                std::uint32_t sessMisc = 0;
                if (ReadString(a_intfc, firstKey) &&
                    ReadString(a_intfc, activeKey) &&
                    a_intfc->ReadRecordData(&sessMisc, sizeof(sessMisc))) {
                    g_state.firstRealDayKey = std::move(firstKey);
                    g_state.activeRealDayKey = std::move(activeKey);
                    g_state.sessionRadiantMiscCompletions = sessMisc;

                    std::uint32_t visCount = 0;
                    if (a_intfc->ReadRecordData(&visCount, sizeof(visCount)) && visCount < 100000) {
                        for (std::uint32_t i = 0; i < visCount; ++i) {
                            RE::FormID oldId = 0, newId = 0;
                            if (!a_intfc->ReadRecordData(&oldId, sizeof(oldId))) {
                                break;
                            }
                            if (a_intfc->ResolveFormID(oldId, newId)) {
                                g_state.sessionStartVisibleQuests.insert(newId);
                            }
                        }
                    }

                    std::uint32_t compCount = 0;
                    if (a_intfc->ReadRecordData(&compCount, sizeof(compCount)) && compCount < 100000) {
                        for (std::uint32_t i = 0; i < compCount; ++i) {
                            RE::FormID oldId = 0, newId = 0;
                            if (!a_intfc->ReadRecordData(&oldId, sizeof(oldId))) {
                                break;
                            }
                            if (a_intfc->ResolveFormID(oldId, newId)) {
                                g_state.sessionStartCompletedQuests.insert(newId);
                            }
                        }
                    }

                    std::uint32_t locCount = 0;
                    if (a_intfc->ReadRecordData(&locCount, sizeof(locCount)) && locCount < 100000) {
                        g_state.sessionDiscoveredLocations.reserve(locCount);
                        for (std::uint32_t i = 0; i < locCount; ++i) {
                            std::string loc;
                            if (!ReadString(a_intfc, loc)) {
                                break;
                            }
                            if (g_state.sessionDiscoveredSet.insert(loc).second) {
                                g_state.sessionDiscoveredLocations.push_back(std::move(loc));
                            }
                        }
                    }

                    g_state.realDayLoadedFromCosave = !g_state.activeRealDayKey.empty();
                    anyLoaded = true;
                }
            }
        }

        g_state.loadedFromCosave = anyLoaded;
        SKSE::log::info("Cosave loaded: anyLoaded={}, chronicle={}, stats={}, ebony={}, fallen={}, rday={} ({}/{})",
            anyLoaded, g_state.chronicle.size(), g_state.trackedStats.size(),
            g_state.ebonyBladeKills, g_state.fallenCompanions.size(),
            g_state.realDayLoadedFromCosave, g_state.firstRealDayKey, g_state.activeRealDayKey);
    }
// ==================== [END OF PART 6 / 10] ====================
// ==================== [START OF PART 7 / 10] ====================
    // --------------------------------------------------------
    // Session init & real-time event listeners (오전 5시 기준 하루 묶음 + 스레드 안전 설계)
    // --------------------------------------------------------
    void CaptureSessionStart(bool isNewGame)
    {
        auto* dataHandler = RE::TESDataHandler::GetSingleton();
        std::vector<RE::FormID> visibleIds;
        std::vector<RE::FormID> completedIds;

        if (dataHandler) {
            for (auto* quest : dataHandler->GetFormArray<RE::TESQuest>()) {
                if (!quest) {
                    continue;
                }
                bool active = IsJournalVisibleActive(quest);
                bool completed = IsRealCompletedQuest(quest);
                if (active || completed) {
                    visibleIds.push_back(quest->GetFormID());
                }
                if (completed) {
                    completedIds.push_back(quest->GetFormID());
                }
            }
        }

        std::string dateStr = GetInGameDateString();
        std::string todayKey = GetBusinessDayKey();
        bool resumedSameDay = false;
        std::string logFirstKey;
        std::size_t logTodayLocs = 0;

        {
            std::lock_guard<std::mutex> lock(g_state.mtx);
            g_state.sessionInitialized = true;
            g_state.sessionStamp = todayKey;
            g_state.pendingQuestContexts.clear();
            g_state.recordedDeadCompanionRefs.clear();

            if (isNewGame || g_state.firstRealDayKey.empty()) {
                g_state.firstRealDayKey = todayKey;
            }

            // 같은 영업일(오전 05:00 기준) 내 재접속·CTD 복구: 코세이브의 오늘 누적 기록 유지
            resumedSameDay = !isNewGame &&
                             g_state.realDayLoadedFromCosave &&
                             (g_state.activeRealDayKey == todayKey);

            if (!resumedSameDay) {
                g_state.activeRealDayKey = todayKey;
                g_state.sessionStartVisibleQuests.clear();
                g_state.sessionStartCompletedQuests.clear();
                g_state.sessionDiscoveredLocations.clear();
                g_state.sessionDiscoveredSet.clear();
                g_state.sessionRadiantMiscCompletions = 0;

                for (RE::FormID fid : visibleIds) {
                    g_state.sessionStartVisibleQuests.insert(fid);
                }
                for (RE::FormID fid : completedIds) {
                    g_state.sessionStartCompletedQuests.insert(fid);
                }
            }

            if (!g_state.loadedFromCosave) {
                for (RE::FormID fid : visibleIds) {
                    g_state.recordedAcceptedQuests.insert(fid);
                }
                for (RE::FormID fid : completedIds) {
                    g_state.recordedCompletedQuests.insert(fid);
                }
            }

            if (isNewGame || !g_state.loadedFromCosave) {
                if (g_state.chronicle.empty()) {
                    ChronicleEntry startEntry;
                    startEntry.kind = "milestone";
                    startEntry.gameDate = dateStr;
                    if (isNewGame) {
                        startEntry.title = "스카이림 모험 일기장 첫 페이지";
                        startEntry.detail = "새로운 여정의 시작";
                    } else {
                        startEntry.title = "모험 일기장 기록 시작";
                        startEntry.detail = "이전 완료 모험 " + std::to_string(completedIds.size()) + "건 이후부터 기록";
                    }
                    startEntry.tag = "start";
                    AppendChronicleLocked(std::move(startEntry));
                }
            }

            logFirstKey = g_state.firstRealDayKey;
            logTodayLocs = g_state.sessionDiscoveredLocations.size();
        }

        // 세이브 로드 직후 현재 동행 중인 동료 FormID 기억 (적대화 후 사망 추적용)
        RefreshKnownCompanionsOnMainThread();

        SKSE::log::info("Session start captured: newGame={}, cosaveLoaded={}, resumedSameDay={}, realDay={}/{} (todayLocs={}), chronicle={}",
            isNewGame, g_state.loadedFromCosave, resumedSameDay, logFirstKey, todayKey, logTodayLocs, g_state.chronicle.size());
    }

    void HandleQuestStageOnMainThread(RE::FormID a_formID)
    {
        auto* quest = RE::TESForm::LookupByID<RE::TESQuest>(a_formID);
        if (!quest) {
            return;
        }

        bool isCompleted = IsRealCompletedQuest(quest);
        bool isActive = !isCompleted && IsJournalVisibleActive(quest);

        // 단계 변경 직후 목표 문구가 아직 화면에 뜨기 전인 퀘스트는 그 시점의 위치·출처를 임시 보관
        if (!isCompleted && !isActive) {
            const char* rawName = quest->GetName();
            if (quest->IsRunning() && !quest->IsCompleted() && rawName && rawName[0] != '\0' &&
                !IsBlockedQuestSource(quest) && !IsBlockedQuestName(rawName)) {
                PendingQuestContext ctx;
                ctx.location = GetCurrentPlayerLocationName();
                ctx.source = DetectQuestAcceptanceSourceMainThread();
                ctx.gameDate = GetInGameDateString();
                ctx.timestampMs = GetSteadyNowMs();

                std::lock_guard<std::mutex> lock(g_state.mtx);
                if (g_state.sessionInitialized && !g_state.recordedAcceptedQuests.contains(a_formID)) {
                    auto it = g_state.pendingQuestContexts.find(a_formID);
                    if (it == g_state.pendingQuestContexts.end() || (ctx.timestampMs - it->second.timestampMs) > 60000) {
                        g_state.pendingQuestContexts[a_formID] = std::move(ctx);
                    }
                }
            }
            return;
        }

auto cat = ClassifyQuest(quest);
        std::string cleanName = GetQuestDisplayTitle(quest);
        if (cleanName.empty()) {
            return;
        }
        std::string dateStr = GetInGameDateString();
        std::string locName;
        std::string srcName;
        if (isActive) {
            locName = GetCurrentPlayerLocationName();
            srcName = DetectQuestAcceptanceSourceMainThread();
        }

        std::lock_guard<std::mutex> lock(g_state.mtx);
        if (!g_state.sessionInitialized) {
            return;
        }

        if (isCompleted) {
            g_state.pendingQuestContexts.erase(a_formID);
            if (g_state.recordedCompletedQuests.insert(a_formID).second) {
                g_state.recordedAcceptedQuests.insert(a_formID);
                ChronicleEntry entry;
                entry.kind = "adventure";
                entry.gameDate = std::move(dateStr);
                entry.title = std::move(cleanName);
                entry.detail = CategoryToKrDetail(cat);
                entry.tag = CategoryToTag(cat);
                AppendChronicleLocked(std::move(entry));
                SKSE::log::info("QuestStage recorded completion: {}", g_state.chronicle.back().title);
            }
        } else if (isActive) {
            if (cat == AdventureCategory::Misc && g_state.recordedCompletedQuests.erase(a_formID) > 0) {
                g_state.radiantMiscExtraCompletions++;
                g_state.sessionRadiantMiscCompletions++;
                g_state.recordedAcceptedQuests.erase(a_formID);
            }
            if (g_state.recordedAcceptedQuests.insert(a_formID).second) {
                std::string finalDate = std::move(dateStr);
                std::string detail;
                auto ctxIt = g_state.pendingQuestContexts.find(a_formID);
                if (ctxIt != g_state.pendingQuestContexts.end()) {
                    const auto& ctx = ctxIt->second;
                    if (!ctx.gameDate.empty()) finalDate = ctx.gameDate;
                    detail = ctx.source.empty() ? ctx.location : (ctx.location + " (" + ctx.source + ")");
                    g_state.pendingQuestContexts.erase(ctxIt);
                } else {
                    detail = srcName.empty() ? locName : (locName + " (" + srcName + ")");
                }

                ChronicleEntry entry;
                entry.kind = "adventure";
                entry.gameDate = std::move(finalDate);
                entry.title = std::move(cleanName);
                entry.detail = std::move(detail);
                entry.tag = "accepted";
                AppendChronicleLocked(std::move(entry));
                SKSE::log::info("QuestStage recorded acceptance: {}", g_state.chronicle.back().title);
            } else {
                g_state.pendingQuestContexts.erase(a_formID);
            }
        }
    }

    bool SafeCheckActorIsDragonSEH(RE::FormID a_actorId, bool* a_outIsDragon)
    {
        if (!a_outIsDragon) {
            return false;
        }
        *a_outIsDragon = false;
        __try {
            auto* rawForm = RE::TESForm::LookupByID(a_actorId);
            if (!rawForm || rawForm->GetFormType() != RE::FormType::ActorCharacter) {
                return false;
            }
            auto* actor = static_cast<RE::Actor*>(rawForm);
            if (actor->IsPlayerRef()) {
                return true;
            }
            if (auto* race = actor->GetRace(); race && race->HasKeywordID(0x00035D59)) {
                *a_outIsDragon = true;
            }
            return true;
        } __except (1) {
            *a_outIsDragon = false;
            return false;
        }
    }

    void HandleDeathOnMainThread(RE::FormID a_victimId, RE::FormID a_killerId)
    {
        if (a_victimId == 0) {
            return;
        }

        // 1) 용 처치 폴백 집계
        bool isDragon = false;
        if (SafeCheckActorIsDragonSEH(a_victimId, &isDragon) && isDragon) {
            std::lock_guard<std::mutex> lock(g_state.mtx);
            if (g_state.killedDragonRefs.insert(a_victimId).second) {
                g_state.dragonsSlainFallback++;
            }
        }

        // 2) 동료 사망 및 에보니 블레이드 처치 판정
        bool wasKnownCompanion = false;
        bool alreadyRecorded = false;
        {
            std::lock_guard<std::mutex> lock(g_state.mtx);
            if (!g_state.sessionInitialized) {
                return;
            }
            wasKnownCompanion = g_state.knownCompanionRefs.contains(a_victimId);
            alreadyRecorded = g_state.recordedDeadCompanionRefs.contains(a_victimId);
        }
        if (alreadyRecorded) {
            return;
        }

        CompanionDeathEval eval{};
        if (!SafeEvaluateCompanionDeathSEH(a_victimId, a_killerId, wasKnownCompanion, &eval) || !eval.isCompanion) {
            return;
        }

        std::string dateStr = GetInGameDateString();
        std::lock_guard<std::mutex> lock(g_state.mtx);
        if (!g_state.sessionInitialized || !g_state.recordedDeadCompanionRefs.insert(a_victimId).second) {
            return;
        }
        g_state.knownCompanionRefs.erase(a_victimId);

        CompanionDeathRecord rec;
        rec.name = eval.victimName;
        rec.location = eval.locationName;
        rec.gameDate = dateStr;

        if (eval.isEbonyBladeKill) {
            g_state.ebonyBladeKills++;
            g_state.ebonyBladeVictims.push_back(rec);

            ChronicleEntry entry;
            entry.kind = "milestone";
            entry.gameDate = std::move(dateStr);
            entry.title = eval.victimName;
            entry.detail = eval.locationName + " — 에보니 블레이드의 속삭임";
            entry.tag = "ebony_kill";
            AppendChronicleLocked(std::move(entry));
            SKSE::log::info("Recorded Ebony Blade betrayal: {} at {}", eval.victimName, eval.locationName);
        } else {
            g_state.fallenCompanions.push_back(rec);

            ChronicleEntry entry;
            entry.kind = "milestone";
            entry.gameDate = std::move(dateStr);
            entry.title = eval.victimName;
            entry.detail = eval.locationName + " — 여정 중 전사";
            entry.tag = "companion_death";
            AppendChronicleLocked(std::move(entry));
            SKSE::log::info("Recorded companion death: {} at {}", eval.victimName, eval.locationName);
        }
    }

    template <class DeathEventT>
    RE::FormID GetKillerFormIDCompileSafe(const DeathEventT* a_event)
    {
        if (!a_event) {
            return 0;
        }
        if constexpr (requires { a_event->actorKiller; }) {
            return a_event->actorKiller ? a_event->actorKiller->GetFormID() : 0;
        } else {
            return 0;
        }
    }

    class MenuInteractionListener : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
    {
    public:
        static MenuInteractionListener* GetSingleton()
        {
            static MenuInteractionListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* a_event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }
            std::int64_t nowMs = GetSteadyNowMs();
            bool shouldSyncQuests = false;
            bool shouldRefreshCompanions = false;

            if (a_event->menuName == RE::DialogueMenu::MENU_NAME) {
                std::string sp;
                SafeGetCurrentSpeakerNameSEH(&sp);
                if (!sp.empty()) {
                    g_interact.lastSpeaker = std::move(sp);
                    g_interact.lastSpeakerMs = nowMs;
                } else if (!a_event->opening && !g_interact.lastSpeaker.empty()) {
                    // 대화창 닫히는 시점 연장(0.5~5초 뒤 시작되는 퀘스트 출처 보존)
                    g_interact.lastSpeakerMs = nowMs;
                }
                if (!a_event->opening) {
                    shouldSyncQuests = true;
                    shouldRefreshCompanions = true;
                }
            } else if (a_event->menuName == RE::BookMenu::MENU_NAME) {
                if (a_event->opening) {
                    std::string title;
                    SafeGetOpenBookTitleSEH(&title);
                    g_interact.lastBookTitle = std::move(title);
                } else {
                    shouldSyncQuests = true;
                }
                g_interact.lastBookMs = nowMs;
            } else if (a_event->menuName == RE::ContainerMenu::MENU_NAME) {
                g_interact.lastContainerMs = nowMs;
                if (!a_event->opening) {
                    shouldSyncQuests = true;
                }
            } else if (a_event->menuName == RE::MessageBoxMenu::MENU_NAME) {
                if (!a_event->opening) {
                    shouldSyncQuests = true;
                }
            }

            if (shouldRefreshCompanions) {
                if (auto* task = SKSE::GetTaskInterface()) {
                    task->AddTask([]() {
                        RefreshKnownCompanionsOnMainThread();
                    });
                }
            }

            if (shouldSyncQuests) {
                std::int64_t prevMs = g_lastMenuSyncMs.load();
                if ((nowMs - prevMs) >= kMenuSyncCooldownMs && g_lastMenuSyncMs.compare_exchange_strong(prevMs, nowMs)) {
                    if (auto* task = SKSE::GetTaskInterface()) {
                        task->AddTask([]() {
                            SyncQuestChangesOnMainThread(true);
                        });
                    }
                }
            }

            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class LocationDiscoveryListener : public RE::BSTEventSink<RE::LocationDiscovery::Event>
    {
    public:
        static LocationDiscoveryListener* GetSingleton()
        {
            static LocationDiscoveryListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::LocationDiscovery::Event* a_event,
            RE::BSTEventSource<RE::LocationDiscovery::Event>*) override
        {
            if (a_event && a_event->mapMarkerData) {
                const char* locName = a_event->mapMarkerData->locationName.GetFullName();
                if (locName && locName[0] != '\0') {
                    std::uint16_t rawType = static_cast<std::uint16_t>(a_event->mapMarkerData->type.get());
                    auto [terrainType, terrainKr] = ClassifyMarkerType(rawType);
                    std::string dateStr = GetInGameDateString();
                    std::string nameStr(locName);

                    std::lock_guard<std::mutex> lock(g_state.mtx);

                    if (g_state.sessionDiscoveredSet.insert(nameStr).second) {
                        g_state.sessionDiscoveredLocations.push_back(nameStr);
                    }

                    g_state.lastLocation.name = nameStr;
                    g_state.lastLocation.terrainType = terrainType;
                    g_state.lastLocation.terrainKr = terrainKr;
                    g_state.lastLocation.gameDate = dateStr;

                    if (g_state.recordedLocations.insert(nameStr).second) {
                        ChronicleEntry entry;
                        entry.kind = "location";
                        entry.gameDate = dateStr;
                        entry.title = nameStr;
                        entry.detail = "첫 발견";
                        entry.tag = terrainType;
                        AppendChronicleLocked(std::move(entry));
                        SKSE::log::info("Chronicle added location: {} (type={})", nameStr, terrainType);
                    }
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    // Papyrus 백그라운드 스레드에서도 발동되므로 formID만 받아 메인 스레드로 안전 위임 (데드락/CTD 원천 차단)
    class QuestStageListener : public RE::BSTEventSink<RE::TESQuestStageEvent>
    {
    public:
        static QuestStageListener* GetSingleton()
        {
            static QuestStageListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESQuestStageEvent* a_event,
            RE::BSTEventSource<RE::TESQuestStageEvent>*) override
        {
            if (!a_event || a_event->formID == 0) {
                return RE::BSEventNotifyControl::kContinue;
            }
            RE::FormID fid = a_event->formID;
            if (auto* task = SKSE::GetTaskInterface()) {
                task->AddTask([fid]() {
                    HandleQuestStageOnMainThread(fid);
                });
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class TrackedStatsListener : public RE::BSTEventSink<RE::TESTrackedStatsEvent>
    {
    public:
        static TrackedStatsListener* GetSingleton()
        {
            static TrackedStatsListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESTrackedStatsEvent* a_event,
            RE::BSTEventSource<RE::TESTrackedStatsEvent>*) override
        {
            if (a_event && !a_event->stat.empty()) {
                std::lock_guard<std::mutex> lock(g_state.mtx);
                std::string statName(a_event->stat.c_str());
                auto& cur = g_state.trackedStats[statName];
                if (a_event->value > cur) {
                    cur = a_event->value;
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    // FormID만 추출해 메인 스레드 + SEH 헬퍼로 위임 (전투/백그라운드 스레드 CTD 원천 차단)
    class DeathListener : public RE::BSTEventSink<RE::TESDeathEvent>
    {
    public:
        static DeathListener* GetSingleton()
        {
            static DeathListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESDeathEvent* a_event,
            RE::BSTEventSource<RE::TESDeathEvent>*) override
        {
            if (!a_event || !a_event->dead || !a_event->actorDying) {
                return RE::BSEventNotifyControl::kContinue;
            }
            RE::FormID victimId = a_event->actorDying->GetFormID();
            RE::FormID killerId = GetKillerFormIDCompileSafe(a_event);
            if (victimId == 0) {
                return RE::BSEventNotifyControl::kContinue;
            }
            if (auto* task = SKSE::GetTaskInterface()) {
                task->AddTask([victimId, killerId]() {
                    HandleDeathOnMainThread(victimId, killerId);
                });
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    // --------------------------------------------------------
    // Prompt header & Snapshot Builder (Lock-free Main Thread Scan)
    // --------------------------------------------------------
    void WriteJournalPromptHeader(std::ostringstream& out, bool isFemale)
    {
        out << "====================================================================\n";
        out << "[AI 작성 지시사항 — 이 파일을 AI 채팅창에 올리고 '작성해줘'라고 입력하세요]\n";
        out << "====================================================================\n";
        out << "아래의 [스카이림 모험 원본 데이터]를 읽고, 내 전용 HTML 모험 일기장(v1.0)에 불러올 JSON 데이터만 코드블록(```json ... ```)으로 작성해 줘.\n";
        out << "설명이나 인사말 없이 JSON 코드블록만 정확히 출력해.\n\n";
        out << "작성 규칙:\n";
        out << "1. 캐릭터 콘셉트 및 문체: 스카이림 전역을 누비는 모험가 콘셉트로 통일해.\n";
        if (isFemale) {
            out << "   - 성별 어조(여성): 발랄하면서 살짝 깜찍한 애교가 묻어나는 밝고 생생한 모험가 어조로 작성해.\n";
        } else {
            out << "   - 성별 어조(남성): 진중하고 묵직한 베테랑 모험가 어조로 작성해.\n";
        }
        out << "2. 특정 통팩명은 절대 언급하지 말고 '스카이림'으로 통일해. '퀘스트' 대신 '모험' 또는 '의뢰' 표현을 사용해.\n";
        out << "3. character.title(이명)과 titleDesc(이명 해설): 가장 높은 상위 스킬 2개(또는 100/만렙 도달 스킬들)를 조합해 멋스러운 이명과 2~3문장 해설을 써줘.\n";
        out << "4. factions(세력 관계): 설치되어 감지된 세력만 반영하고(미설치 모드 세력은 넣지 마), 각 세력 NPC가 주인공을 평가하는 회자체로 comment(70자 이내)와 speaker를 작성해.\n";
        out << "5. location.note(여정의 메모) & location.diary(탐험가 여정 일지 3문단 배열): 이번 발견지·동행 동료·장비·완료/수주 모험을 자연스럽게 엮어 3개 문단으로 써줘.\n";
        out << "6. 원본 데이터의 realDate, realDay, installedDlc, installedMods, localizedNames, character(combatStats/equipment/blessings 포함), journeyStats, housing, skills, collections, adventures, rumorFlags, achievementProgress, achievementStates, ebonyBlade, fallenCompanions, chronicle 수치는 누락 없이 그대로 유지해.\n";
        out << "   (출력 폴더에 {캐릭터명}_ai.json 으로 저장해 두면 인게임 책자(F8)에도 AI 감성 문구가 자동 연동됩니다!)\n\n";
        out << "====================================================================\n\n";
    }
// ==================== [END OF PART 7 / 10] ====================
// ==================== [START OF PART 8 / 10] ====================
    SnapshotResult BuildJournalSnapshot(const char* triggerReason, bool buildTxt)
    {
        SnapshotResult res{};
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* dataHandler = RE::TESDataHandler::GetSingleton();
        if (!player || !dataHandler) {
            return res;
        }

        if (!g_state.sessionInitialized) {
            CaptureSessionStart(false);
        }

        // 누락 퀘스트 먼저 안전하게 동기화 (세이브·열람 시점 현재 위치 오탐 방지)
        SyncQuestChangesOnMainThread(false);

        // g_state에서 필요한 데이터만 짧은 락으로 스냅샷 복사 -> 이후 엔진 조회는 100% 락 프리
        std::string firstRealDayKeyCopy;
        std::string activeRealDayKeyCopy;
        std::unordered_set<RE::FormID> startVisibleQuests;
        std::unordered_set<RE::FormID> startCompletedQuests;
        std::vector<std::string> sessionDiscoveredLocs;
        std::vector<ChronicleEntry> chronicleCopy;
        std::unordered_set<std::string> recordedLocsCopy;
        LastLocationInfo lastLocCopy;
        std::map<std::string, std::int32_t> trackedStatsCopy;
        std::uint32_t radiantMiscExtra = 0;
        std::uint32_t sessionRadiantMisc = 0;
        std::uint32_t dragonsFallback = 0;
        std::uint32_t ebonyBladeKillsCopy = 0;
        std::vector<CompanionDeathRecord> ebonyBladeVictimsCopy;
        std::vector<CompanionDeathRecord> fallenCompanionsCopy;

        {
            std::lock_guard<std::mutex> lock(g_state.mtx);
            firstRealDayKeyCopy = g_state.firstRealDayKey;
            activeRealDayKeyCopy = g_state.activeRealDayKey;
            startVisibleQuests = g_state.sessionStartVisibleQuests;
            startCompletedQuests = g_state.sessionStartCompletedQuests;
            sessionDiscoveredLocs = g_state.sessionDiscoveredLocations;
            chronicleCopy = g_state.chronicle;
            recordedLocsCopy = g_state.recordedLocations;
            lastLocCopy = g_state.lastLocation;
            trackedStatsCopy = g_state.trackedStats;
            radiantMiscExtra = g_state.radiantMiscExtraCompletions;
            sessionRadiantMisc = g_state.sessionRadiantMiscCompletions;
            dragonsFallback = g_state.dragonsSlainFallback;
            ebonyBladeKillsCopy = g_state.ebonyBladeKills;
            ebonyBladeVictimsCopy = g_state.ebonyBladeVictims;
            fallenCompanionsCopy = g_state.fallenCompanions;
        }

        if (activeRealDayKeyCopy.empty()) {
            activeRealDayKeyCopy = GetBusinessDayKey();
        }
        if (firstRealDayKeyCopy.empty()) {
            firstRealDayKeyCopy = activeRealDayKeyCopy;
        }
        std::string realDateStr = FormatShortDateYYMMDD(activeRealDayKeyCopy);
        int realDayNum = ComputeRealDayNumber(firstRealDayKeyCopy, activeRealDayKeyCopy);

        SkillCapConfig skillCapCopy{};
        {
            std::lock_guard<std::mutex> lock(g_skillCapMtx);
            skillCapCopy = g_skillCapCfg;
        }

        // 1. Installed DLC & Mods detection
        bool dlcDawnguard = IsPluginLoaded(dataHandler, "Dawnguard.esm");
        bool dlcHearthfire = IsPluginLoaded(dataHandler, "HearthFires.esm");
        bool dlcDragonborn = IsPluginLoaded(dataHandler, "Dragonborn.esm");

        bool modLotd = IsPluginLoaded(dataHandler, "LegacyoftheDragonborn.esm");
        bool modHof = IsPluginLoaded(dataHandler, "LOTD_HUB.esp") ||
                      IsAnyPluginMatchingLoaded(dataHandler, { "lotd_hub", "halloftheforgotten" });
        bool modAdvGuild = IsAnyPluginMatchingLoaded(dataHandler, { "honeypopcorn", "adventureguild", "adventurersguild", "adventurer's guild" });
        bool modVigilant = IsPluginLoaded(dataHandler, "Vigilant.esm");
        bool modWintersun = IsPluginLoaded(dataHandler, "Wintersun - Faiths of Skyrim.esp") ||
                            IsAnyPluginMatchingLoaded(dataHandler, { "wintersun" });
        bool modAlternatePerspective = IsPluginLoaded(dataHandler, "AlternatePerspective.esp") ||
                                       IsAnyPluginMatchingLoaded(dataHandler, { "alternateperspective" });

        std::map<std::string, bool> ccModInstalled;
        std::unordered_map<std::string, std::string> ccPluginToKey;
        for (const auto& cc : kCCHouses) {
            bool loaded = IsPluginLoaded(dataHandler, cc.plugin);
            ccModInstalled[cc.key] = loaded;
            if (loaded) {
                ccPluginToKey[ToLowerAscii(cc.plugin)] = cc.key;
            }
        }

        // 1-2. SEH-protected In-game localizedNames extraction (57 keys + Solstheim WorldSpace)
        LocalizedNamesResult localizedRes{};
        if (!SafeCollectLocalizedNamesSEH(
                dataHandler,
                dlcDawnguard,
                dlcHearthfire,
                dlcDragonborn,
                modLotd,
                modVigilant,
                &ccPluginToKey,
                &localizedRes)) {
            SKSE::log::warn("SafeCollectLocalizedNamesSEH caught an exception; continuing with HTML fallback.");
        }

        // 2. Single-pass TESQuest scan (EditorID 맵 + 버킷 분류 + CC 주택 + 소문 플래그 일괄 수집)
        struct CategoryBucket
        {
            const char* title;
            int totalCompleted = 0;
            int sessionCompleted = 0;
            std::vector<QuestSummary> activeQuests;
            std::vector<std::string> newlyReceived;
            std::vector<std::string> completedThisSession;
        };

        std::map<AdventureCategory, CategoryBucket> buckets;
        buckets[AdventureCategory::Main] = { "운명의 서사 (메인 / DLC / 대형 여정)" };
        buckets[AdventureCategory::Daedric] = { "오블리비언의 속삭임 (데이드릭)" };
        buckets[AdventureCategory::Side] = { "스카이림의 이야기 (길드 / 일반)" };
        buckets[AdventureCategory::Misc] = { "소소한 의뢰 (기타)" };

        std::unordered_map<std::string, RE::TESQuest*> questByEdid;
        std::unordered_map<std::string, bool> ccNonMiscCompleted;
        std::unordered_map<std::string, bool> ccAnyCompleted;
        std::unordered_map<std::string, bool> ccHasNonMisc;

        bool vigilantStarted = false;
        bool ciceroNameDone = false;
        bool narfiNameDone = false;
        bool narfiContractNameDone = false;
        bool spicedWineNameDone = false;
        bool bloodOnIceNameDone = false;

        for (auto* quest : dataHandler->GetFormArray<RE::TESQuest>()) {
            if (!quest) {
                continue;
            }
            if (const char* edid = quest->GetFormEditorID(); edid && edid[0] != '\0') {
                questByEdid[ToLowerAscii(edid)] = quest;
            }

            std::string srcLow = ToLowerAscii(GetSourceFileName(quest));

            // Vigilant 진행 감지
            if (modVigilant && !vigilantStarted && srcLow == "vigilant.esm") {
                if (quest->IsCompleted() || (quest->IsRunning() && quest->GetCurrentStageID() >= 10)) {
                    vigilantStarted = true;
                }
            }

            // CC 주택 보유 여부 (단일 패스 집계: 안내 쪽지/기타 퀘스트 오탐 완화)
            if (auto ccIt = ccPluginToKey.find(srcLow); ccIt != ccPluginToKey.end()) {
                const std::string& ccKey = ccIt->second;
                bool isMiscType = (quest->GetType() == RE::QUEST_DATA::Type::kMiscellaneous ||
                                   quest->GetType() == RE::QUEST_DATA::Type::kNone);
                if (!isMiscType) {
                    ccHasNonMisc[ccKey] = true;
                }
                if (quest->IsCompleted()) {
                    ccAnyCompleted[ccKey] = true;
                    if (!isMiscType) {
                        ccNonMiscCompleted[ccKey] = true;
                    }
                }
            }

bool visibleActive = IsJournalVisibleActive(quest);
            bool realCompleted = IsRealCompletedQuest(quest);
            if (!visibleActive && !realCompleted) {
                continue;
            }

            auto cat = ClassifyQuest(quest);
            auto& bucket = buckets[cat];
            RE::FormID fid = quest->GetFormID();
            const char* rawQuestName = quest->GetName();
            bool hasQuestTitle = (rawQuestName && rawQuestName[0] != '\0');
            std::string nameStr = hasQuestTitle ? SanitizeObjectiveText(rawQuestName) : GetQuestDisplayTitle(quest);
            if (nameStr.empty()) {
                continue;
            }

            if (realCompleted) {
                std::string nmLow = ToLowerAscii(nameStr);
                if (!ciceroNameDone && ContainsAny(nmLow, { "지연된 장례", "미뤄진 장례", "늦어진 장례", "delayed burial" })) {
                    ciceroNameDone = true;
                }
                bool isNarfiMention = ContainsAny(nmLow, { "나르피", "narfi" });
                bool isKillContract = ContainsAny(nmLow, { "계약", "contract", "kill", "처치", "암살" });
                if (!narfiContractNameDone && isNarfiMention && isKillContract) {
                    narfiContractNameDone = true;
                } else if (!narfiNameDone &&
                           (ContainsAny(nmLow, { "마지막 지푸라기", "straw that broke" }) ||
                            (isNarfiMention && !isKillContract))) {
                    narfiNameDone = true;
                }
                if (!spicedWineNameDone && ContainsAny(nmLow, { "향신료 와인", "spiced wine" })) {
                    spicedWineNameDone = true;
                }
                if (!bloodOnIceNameDone && ContainsAny(nmLow, { "얼음 위의 피", "blood on the ice" })) {
                    bloodOnIceNameDone = true;
                }
            }

            bool wasVisible = startVisibleQuests.contains(fid);
            bool wasCompleted = startCompletedQuests.contains(fid);

            if (!wasVisible) {
                bucket.newlyReceived.push_back(nameStr);
            }
            if (realCompleted) {
                bucket.totalCompleted++;
                if (!wasCompleted) {
                    bucket.sessionCompleted++;
                    bucket.completedThisSession.push_back(nameStr);
                }
            }
            if (visibleActive) {
                if (!hasQuestTitle && cat == AdventureCategory::Misc) {
                    for (auto* obj : quest->objectives) {
                        if (!obj || obj->state.get() != RE::QUEST_OBJECTIVE_STATE::kDisplayed) {
                            continue;
                        }
                        const char* text = obj->displayText.c_str();
                        if (!text || text[0] == '\0' || IsBlockedQuestName(text)) {
                            continue;
                        }
                        std::string cleanObj = SanitizeObjectiveText(text);
                        bool dup = false;
                        for (const auto& existing : bucket.activeQuests) {
                            if (existing.name == cleanObj) {
                                dup = true;
                                break;
                            }
                        }
                        if (!dup) {
                            QuestSummary qs;
                            qs.name = std::move(cleanObj);
                            qs.sourceMod = GetSourceFileName(quest);
                            bucket.activeQuests.push_back(std::move(qs));
                        }
                    }
                } else {
                    QuestSummary qs;
                    qs.name = nameStr;
                    qs.sourceMod = GetSourceFileName(quest);
                    for (auto* obj : quest->objectives) {
                        if (!obj) {
                            continue;
                        }
                        const char* text = obj->displayText.c_str();
                        if (!text || text[0] == '\0') {
                            continue;
                        }
                        auto st = obj->state.get();
                        if (st == RE::QUEST_OBJECTIVE_STATE::kDisplayed) {
                            qs.activeObjectives.emplace_back(SanitizeObjectiveText(text));
                        } else if (st == RE::QUEST_OBJECTIVE_STATE::kCompletedDisplayed) {
                            qs.completedObjectives.emplace_back(SanitizeObjectiveText(text));
                        }
                    }
bucket.activeQuests.push_back(std::move(qs));
                }
            }
        }

        auto findQuest = [&](const char* edidLow) -> RE::TESQuest* {
            auto it = questByEdid.find(edidLow);
            return (it != questByEdid.end()) ? it->second : nullptr;
        };
        auto isQuestDone = [&](const char* edidLow) -> bool {
            auto* q = findQuest(edidLow);
            return q && q->IsCompleted();
        };
        auto isQuestStageAtLeast = [&](const char* edidLow, std::uint16_t minStage) -> bool {
            auto* q = findQuest(edidLow);
            return q && (q->IsCompleted() || q->GetCurrentStageID() >= minStage);
        };

        int trackedMiscObj = GetTrackedStatFromMap(trackedStatsCopy, "Misc Objectives Completed");
        int cosaveMiscTotal = buckets[AdventureCategory::Misc].totalCompleted +
                              static_cast<int>(radiantMiscExtra);
        buckets[AdventureCategory::Misc].totalCompleted = std::max(cosaveMiscTotal, trackedMiscObj);
        buckets[AdventureCategory::Misc].sessionCompleted += static_cast<int>(sessionRadiantMisc);

        int grandSessionCompleted = 0;
        int grandTotalCompleted = 0;
        for (const auto& [cat, b] : buckets) {
            grandSessionCompleted += b.sessionCompleted;
            grandTotalCompleted += b.totalCompleted;
        }

        // 3. Basic info & gender
        std::string playerName = player->GetName() ? player->GetName() : "도바킨";
        std::string safePlayerName = SanitizeFilename(playerName);
        auto* playerBase = player->GetActorBase();
        bool isFemale = playerBase ? playerBase->IsFemale() : true;
        std::string genderStr = isFemale ? "female" : "male";
        std::string raceName = (player->GetRace() && player->GetRace()->GetName()) ? player->GetRace()->GetName() : "노드";
        std::uint16_t level = player->GetLevel();

        int daysPassed = 1;
        std::uint32_t gameYear = 201;
        std::string gameDateStr = GetInGameDateString(&daysPassed, &gameYear);
        std::string currentLoc = GetCurrentPlayerLocationName();

// Optional auto-portrait (1순위: 사용자 지정 초상화 -> 2순위: 현재 캐릭터 최신 .ess 세이브 썸네일)
        std::string portraitDataUrl;
        std::string saveScreenshotDataUrl;
        bool enableAutoPortrait = true;
        {
            std::lock_guard<std::mutex> lock(g_hotkeyMtx);
            enableAutoPortrait = g_hotkeyCfg.enableAutoPortrait;
        }
        if (enableAutoPortrait) {
            bool portraitTooLarge = false;
            portraitDataUrl = JournalPaths::LoadPortraitDataUrl(GetOutputDirectorySafe(), safePlayerName, &portraitTooLarge);
            if (portraitTooLarge) {
                SKSE::log::warn("Portrait image exceeds 1.5MB limit; skipped to prevent UI hitch.");
            }
        if (portraitDataUrl.empty()) {
                std::string activeSaveCopy;
                bool isUnsavedNewGameCopy = false;
                {
                    std::lock_guard<std::mutex> lock(g_saveTrackMtx);
                    activeSaveCopy = g_saveTrack.activeSaveName;
                    isUnsavedNewGameCopy = g_saveTrack.isUnsavedNewGame;
                }
                auto savesDir = GetSavesDirectorySafe();
                bool shotTooLarge = false;
                std::string shotDiag;
                saveScreenshotDataUrl = JournalPaths::LoadLatestSaveScreenshotDataUrl(
                    savesDir,
                    playerName,
                    activeSaveCopy,
                    !isUnsavedNewGameCopy,
                    &shotTooLarge,
                    &shotDiag);
                if (shotTooLarge) {
                    SKSE::log::warn("Save screenshot exceeds 512KB limit; skipped to prevent UI hitch. ({})", shotDiag);
                } else if (!shotDiag.empty()) {
                    SKSE::log::info("Save screenshot resolve: {}", shotDiag);
                }
            }
        }

        // 4. 18 Skills, 유동 스킬캡 반영 & Combat Stats
        struct SkillVal
        {
            const char* name;
            int baseVal;
            int effVal;
            int capVal;
        };
        std::vector<SkillVal> skillVals;
        skillVals.reserve(kSkills.size());

        auto* avOwner = player->AsActorValueOwner();
        int maxSkillVal = 0;
        int skillsOver100 = 0;
        for (std::size_t i = 0; i < kSkills.size(); ++i) {
            const auto& sk = kSkills[i];
            int baseV = avOwner ? static_cast<int>(std::lround(avOwner->GetBaseActorValue(sk.av))) : 15;
            int effV = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(sk.av))) : 15;
            int capV = skillCapCopy.perSkillCap[i];
            if (baseV > maxSkillVal) maxSkillVal = baseV;
            if (baseV > 100) skillsOver100++;
            skillVals.push_back({ sk.krName, baseV, effV, capV });
        }

        auto sortedSkills = skillVals;
        std::sort(sortedSkills.begin(), sortedSkills.end(), [](const SkillVal& a, const SkillVal& b) {
            if (a.baseVal != b.baseVal) return a.baseVal > b.baseVal;
            return a.effVal > b.effVal;
        });

        std::vector<std::string> mastered100Skills;
        std::vector<std::string> cappedSkills;
        for (const auto& sv : sortedSkills) {
            if (sv.baseVal >= 100) {
                mastered100Skills.emplace_back(sv.name);
            }
            if (sv.baseVal >= sv.capVal) {
                cappedSkills.emplace_back(sv.name);
            }
        }

        int attackDamage = ComputeAttackDamage(player, avOwner);
        int armorRating = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kDamageResist))) : 0;
        int magicResist = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistMagic))) : 0;
        int fireResist = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistFire))) : 0;
        int frostResist = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistFrost))) : 0;
        int shockResist = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistShock))) : 0;
        int maxHealth = avOwner ? static_cast<int>(std::lround(avOwner->GetPermanentActorValue(RE::ActorValue::kHealth))) : 100;
        int maxMagicka = avOwner ? static_cast<int>(std::lround(avOwner->GetPermanentActorValue(RE::ActorValue::kMagicka))) : 100;
        int maxStamina = avOwner ? static_cast<int>(std::lround(avOwner->GetPermanentActorValue(RE::ActorValue::kStamina))) : 100;

        // 5. Equipment (8 slots — 양손 무기·활·석궁은 왼손 중복 표기 제거)
        auto* rightForm = player->GetEquippedObject(false);
        auto* leftForm = player->GetEquippedObject(true);

        auto formDisplayName = [](RE::TESForm* f) -> std::string {
            if (!f) return "";
            const char* nm = f->GetName();
            return (nm && nm[0] != '\0') ? std::string(nm) : "";
        };

        std::string eqRight = formDisplayName(rightForm);
        std::string eqLeft = IsTwoHandedWeapon(rightForm) ? "" : formDisplayName(leftForm);
        std::string eqHead = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kHead);
        if (eqHead.empty()) eqHead = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kCirclet);
        if (eqHead.empty()) eqHead = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kHair);
        std::string eqBody = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kBody);
        std::string eqHands = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kHands);
        std::string eqFeet = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kFeet);
        std::string eqAmulet = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kAmulet);
        std::string eqRing = GetEquippedSlotName(player, RE::BGSBipedObjectForm::BipedObjectSlot::kRing);

        // 6. Companions & SEH-protected Active Effects (Standing Stone, Shrine, Wintersun)
        std::vector<std::string> companions;
        std::unordered_set<std::string> companionSet;
        std::vector<RE::FormID> liveCompanionIds;
        if (auto* procLists = RE::ProcessLists::GetSingleton()) {
            for (const auto& handle : procLists->highActorHandles) {
                auto actorPtr = handle.get();
                if (!actorPtr || actorPtr->IsPlayerRef() || actorPtr->IsDead() || actorPtr->IsDisabled()) {
                    continue;
                }
                if (actorPtr->IsPlayerTeammate()) {
                    if (!IsCommandedActorCompileSafe(actorPtr.get())) {
                        liveCompanionIds.push_back(actorPtr->GetFormID());
                    }
                    const char* nm = actorPtr->GetName();
                    if (nm && nm[0] != '\0' && companionSet.insert(nm).second) {
                        companions.emplace_back(nm);
                    }
                }
            }
        }
        if (!liveCompanionIds.empty()) {
            std::lock_guard<std::mutex> lock(g_state.mtx);
            for (RE::FormID fid : liveCompanionIds) {
                g_state.knownCompanionRefs.insert(fid);
            }
        }

        ActiveEffectsSummary effectsOut{};
        if (!SafeQueryActiveEffectsSEH(player, modWintersun, &effectsOut)) {
            SKSE::log::warn("SafeQueryActiveEffectsSEH caught an exception; continuing safely.");
        }
        std::string standingStone = std::move(effectsOut.standingStone);
        std::string shrineBlessing = std::move(effectsOut.shrineBlessing);
        std::string wintersunDeity = std::move(effectsOut.wintersunDeity);
        int wintersunFavor = -1;

        // 7. SEH-protected Factions
        std::vector<CollectedFaction> cleanFactions;
        if (!SafeVisitFactionsSEH(player, isFemale, &cleanFactions)) {
            SKSE::log::warn("SafeVisitFactionsSEH caught an exception; continuing safely.");
        }

        // 8. Globals scan: Museum / HOF / Wintersun Favor (소수 비율 스케일 자동 보정)
        int lotdCount = -1;
        int lotdMax = -1;
        int hofTccCount = 0;
        int hofTccTotal = 0;

        struct TccEntry
        {
            std::string label;
            int count = 0;
            int total = 0;
            bool isHof = false;
        };
        std::map<std::string, TccEntry> tccMap;

        for (auto* glob : dataHandler->GetFormArray<RE::TESGlobal>()) {
            if (!glob) {
                continue;
            }
            std::string srcOrig = GetSourceFileName(glob);
            std::string srcLow = ToLowerAscii(srcOrig);

            const char* edidRaw = glob->GetFormEditorID();
            std::string edid = (edidRaw && edidRaw[0] != '\0') ? std::string(edidRaw) : "";
            std::string edidLow = ToLowerAscii(edid);
            if (edid.empty()) {
                continue;
            }

            int valInt = static_cast<int>(std::lround(glob->value));

            if (modWintersun && srcLow.find("wintersun") != std::string::npos) {
                if (edidLow == "wsn_favor_global" || edidLow == "wsn_playerfavor") {
                    float rawFavor = glob->value;
                    if (rawFavor > 0.0f && rawFavor <= 2.05f) {
                        wintersunFavor = std::max(0, static_cast<int>(std::lround(rawFavor * 100.0f)));
                    } else {
                        wintersunFavor = std::max(0, static_cast<int>(std::lround(rawFavor)));
                    }
                }
            }

            if (srcLow == "legacyofthedragonborn.esm") {
                if (edidLow == "dbm_displaycount") {
                    lotdCount = valInt;
                } else if (edidLow == "dbm_displaymax") {
                    lotdMax = valInt;
                }
            } else if (srcLow.find("lotd_tcc_") == 0) {
                const std::string countPrefix = "_globalcount_";
                const std::string totalPrefix = "_globaltotal_";
                bool isHofMod = ContainsAny(srcLow, {
                    "vigilant", "unslaad", "glenmoril", "finh", "forart", "goaaio",
                    "goldenegg", "kemper", "crusader", "kozakowy", "ksa", "lunar",
                    "magnus", "mihailtoys", "colorful", "narrative", "onyx", "peacekeeper",
                    "puaio", "paladin", "titus", "twilight", "vindition", "yotp", "bbr",
                    "billyro", "demonslayer", "dragonling", "ebony", "elmlock", "valenwoodranger"
                });
                if (edidLow.rfind(countPrefix, 0) == 0) {
                    std::string key = edid.substr(countPrefix.size());
                    auto& e = tccMap[srcOrig + "::" + key];
                    e.label = key + " (" + srcOrig + ")";
                    e.count = valInt;
                    e.isHof = isHofMod;
                } else if (edidLow.rfind(totalPrefix, 0) == 0) {
                    std::string key = edid.substr(totalPrefix.size());
                    auto& e = tccMap[srcOrig + "::" + key];
                    e.label = key + " (" + srcOrig + ")";
                    e.total = valInt;
                    e.isHof = isHofMod;
                }
            }
        }

        int tccSumCount = 0;
        int tccSumTotal = 0;
        for (const auto& [k, e] : tccMap) {
            tccSumCount += e.count;
            tccSumTotal += e.total;
            if (e.isHof) {
                hofTccCount += e.count;
                hofTccTotal += e.total;
            }
        }
// ==================== [END OF PART 8 / 10] ====================
// ==================== [START OF PART 9 / 10] ====================
        // 9. Housing 17종 (SEH-safe Inventory Keys + DLC/CC Quests)
        bool vanillaHouses5[5] = { false, false, false, false, false };
        int statGold = 0;
        if (!SafeQueryInventorySEH(player, vanillaHouses5, &statGold)) {
            SKSE::log::warn("SafeQueryInventorySEH caught an exception; continuing safely.");
        }

        std::map<std::string, std::optional<bool>> vanillaHouses = {
            { "whiterun",  vanillaHouses5[0] },
            { "riften",    vanillaHouses5[1] },
            { "markarth",  vanillaHouses5[2] },
            { "windhelm",  vanillaHouses5[3] },
            { "solitude",  vanillaHouses5[4] },
            { "falkreath", dlcHearthfire ? std::optional<bool>(isQuestStageAtLeast("byohhousefalkreath", 100)) : std::nullopt },
            { "morthal",   dlcHearthfire ? std::optional<bool>(isQuestStageAtLeast("byohhousehjaalmarch", 100)) : std::nullopt },
            { "dawnstar",  dlcHearthfire ? std::optional<bool>(isQuestStageAtLeast("byohhousepale", 100)) : std::nullopt },
            { "solstheim", dlcDragonborn ? std::optional<bool>(isQuestDone("dlc2rr02")) : std::nullopt }
        };

        std::map<std::string, std::optional<bool>> ccHouses;
        for (const auto& cc : kCCHouses) {
            if (!ccModInstalled[cc.key]) {
                ccHouses[cc.key] = std::nullopt;
                continue;
            }
            bool owned = ccHasNonMisc[cc.key] ? ccNonMiscCompleted[cc.key] : ccAnyCompleted[cc.key];
            ccHouses[cc.key] = owned;
        }

        // 10. Journey Stats, Bounty (9 Holds) & SEH MapMarker/Shout/BlackBook Direct Queries
        int totalBounty = 0;
        int holdsAt1000Plus = 0;
        bool bountyUnknown = false;
        int validHoldCount = 0;

        for (RE::FormID fid : kHoldCrimeFactionIDs) {
            bool supported = false;
            int holdBounty = SafeQueryCrimeGoldByFormIDSEH(player, fid, &supported);
            if (!supported) {
                bountyUnknown = true;
                break;
            }
            validHoldCount++;
            totalBounty += std::max(0, holdBounty);
            if (holdBounty >= 1000) {
                holdsAt1000Plus++;
            }
        }
        if (validHoldCount < 9) {
            bountyUnknown = true;
        }

        int statLocs = std::max(GetTrackedStatFromMap(trackedStatsCopy, "Locations Discovered"),
                                static_cast<int>(recordedLocsCopy.size()));
        int statDragons = std::max({ GetTrackedStatFromMap(trackedStatsCopy, "Dragons Killed"),
                                     GetTrackedStatFromMap(trackedStatsCopy, "Dragon Souls Collected"),
                                     static_cast<int>(dragonsFallback) });
        int statSkillBooks = GetTrackedStatFromMap(trackedStatsCopy, "Skill Books Read");
        int statAdopted = 0;
        bool adoptedUnknown = true;

        MapMarkerVisitResult markerVisits{};
        if (!SafeCheckMapMarkerVisitsSEH(player, &localizedRes, &markerVisits)) {
            SKSE::log::warn("SafeCheckMapMarkerVisitsSEH caught an exception; continuing with keyword check.");
        }

        ShoutMasteryResult shoutMastery{};
        if (!SafeCollectShoutMasterySEH(dataHandler, dlcDawnguard, &shoutMastery)) {
            SKSE::log::warn("SafeCollectShoutMasterySEH caught an exception; continuing with tracked stats.");
        }

        // 11. Daedric 15 & Failable Achievements
        int daedricDone = 0;
        std::vector<std::string> daedricMissed;
        std::vector<std::string> daedricHints;

        for (const auto& d : kDaedricQuests) {
            auto* q = findQuest(d.edid);
            if (!q || !q->IsCompleted()) {
                daedricHints.emplace_back(d.hintKr);
                continue;
            }
            bool missed = false;
            std::string ed(d.edid);
            if (ed == "da03") {
                bool isDead = false;
                if (SafeCheckActorDeadSEH(0x00052536, &isDead) && isDead) {
                    missed = true;
                }
            } else if (ed == "da07") {
                bool isDead = false;
                if (SafeCheckActorDeadSEH(0x000240CE, &isDead) && !isDead) {
                    missed = true;
                }
            } else if (ed == "da11") {
                if (q->GetCurrentStageID() >= 200) {
                    missed = true;
                }
            } else if (ed == "da16") {
                if (q->GetCurrentStageID() == 200) {
                    missed = true;
                }
            }

            if (missed) {
                std::string upperCode = ed;
                for (char& ch : upperCode) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                daedricMissed.push_back(std::move(upperCode));
            } else {
                daedricDone++;
            }
        }
        if (daedricMissed.empty()) {
            daedricDone = std::max(daedricDone, GetTrackedStatFromMap(trackedStatsCopy, "Daedric Quests Completed"));
        }

        bool dbDestroyed = isQuestDone("dbdestroy");
        bool rfCwFinaleDone = isQuestDone("cwfinale");
        bool rfTruceDone = isQuestDone("mq302");
        bool warHeroDone = rfCwFinaleDone && !rfTruceDone;
        bool warHeroUntracked = rfCwFinaleDone && rfTruceDone;
        bool warHeroMissed = false;

        // 12. Official 75 Achievements state map (엔진 실측 + 미지원 통계 untracked 분리)
        std::map<std::string, AchStateExport> achStates;
        auto setSingle = [&](const char* id, bool done, bool failed = false) {
            achStates[id] = { done, failed, done ? 1 : 0, false };
        };
        auto setCollect = [&](const char* id, int cur, int target, bool failed = false) {
            achStates[id] = { cur >= target && !failed, failed, std::min(cur, target), false };
        };
        auto setUntracked = [&](const char* id, int cur = 0) {
            achStates[id] = { false, false, cur, true };
        };

        // Main 8
        setSingle("unbound", isQuestDone("mq101"));
        setSingle("bleak_falls", isQuestDone("mq103"));
        setSingle("way_of_voice", isQuestDone("mq105"));
        setSingle("diplomatic_immunity", isQuestDone("mq201"));
        setSingle("ald_wall", isQuestDone("mq203"));
        setSingle("elder_knowledge", isQuestDone("mq205"));
        setSingle("the_fallen", isQuestDone("mq301"));
        setSingle("dragonslayer", isQuestDone("mq305"));

        // Guilds & Civil War 15
        setSingle("take_up_arms", isQuestDone("c00"));
        setSingle("blood_oath", isQuestDone("c03"));
        setSingle("glory_dead", isQuestDone("c06"));
        setSingle("gatekeeper", isQuestDone("mg01"));
        setSingle("revealing_unseen", isQuestDone("mg06"));
        setSingle("eye_magnus", isQuestDone("mg08"));
        setSingle("taking_care_business", isQuestDone("tg01"));
        setSingle("darkness_returns", isQuestDone("tg09"));
        setSingle("one_with_shadows", isQuestDone("tgleadership"));
        setSingle("with_friends", isQuestDone("db02"), dbDestroyed && !isQuestDone("db02"));
        setSingle("bound_until_death", isQuestDone("db07"), dbDestroyed && !isQuestDone("db07"));
        setSingle("hail_sithis", isQuestDone("db11"), dbDestroyed && !isQuestDone("db11"));
        setSingle("taking_sides", isQuestDone("cw01a") || isQuestDone("cw01b"));
        if (warHeroUntracked) {
            setUntracked("war_hero");
        } else {
            setSingle("war_hero", warHeroDone, false);
        }
        setSingle("hero_of_skyrim", rfCwFinaleDone);

        // Life / Exploration / Collection 27
        int sideDone = std::max(buckets[AdventureCategory::Side].totalCompleted,
                                GetTrackedStatFromMap(trackedStatsCopy, "Side Quests Completed"));
        setCollect("sideways", sideDone, 10);
        setCollect("hero_of_people", buckets[AdventureCategory::Misc].totalCompleted, 50);
        setUntracked("hard_worker");

        int thiefCnt = std::min(50, GetTrackedStatFromMap(trackedStatsCopy, "Locks Picked")) +
                       std::min(50, GetTrackedStatFromMap(trackedStatsCopy, "Pockets Picked"));
        setCollect("thief", thiefCnt, 100);

        int snakeCnt = (GetTrackedStatFromMap(trackedStatsCopy, "Persuasions") > 0 ? 1 : 0) +
                       (GetTrackedStatFromMap(trackedStatsCopy, "Bribes") > 0 ? 1 : 0) +
                       (GetTrackedStatFromMap(trackedStatsCopy, "Intimidations") > 0 ? 1 : 0);
        setCollect("snake_tongue", snakeCnt, 3);

        setSingle("blessed", !standingStone.empty() || GetTrackedStatFromMap(trackedStatsCopy, "Standing Stones Found") > 0);
        setCollect("standing_stones", GetTrackedStatFromMap(trackedStatsCopy, "Standing Stones Found"), 13);

        bool anyVanillaHouseOwned = false;
        for (const auto& [k, v] : vanillaHouses) {
            if (v.has_value() && *v) anyVanillaHouseOwned = true;
        }
        setSingle("citizen", anyVanillaHouseOwned || GetTrackedStatFromMap(trackedStatsCopy, "Houses Owned") > 0);
        setSingle("wanted", GetTrackedStatFromMap(trackedStatsCopy, "Jail Escapes") > 0);
        setSingle("married", isQuestStageAtLeast("relationshipmarriage", 100));

        int craftCnt = ((GetTrackedStatFromMap(trackedStatsCopy, "Weapons Improved") +
                         GetTrackedStatFromMap(trackedStatsCopy, "Armor Improved") +
                         GetTrackedStatFromMap(trackedStatsCopy, "Weapons Made") +
                         GetTrackedStatFromMap(trackedStatsCopy, "Armor Made")) > 0 ? 1 : 0) +
                       (GetTrackedStatFromMap(trackedStatsCopy, "Magic Items Made") > 0 ? 1 : 0) +
                       ((GetTrackedStatFromMap(trackedStatsCopy, "Potions Mixed") +
                         GetTrackedStatFromMap(trackedStatsCopy, "Poisons Mixed")) > 0 ? 1 : 0);
        setCollect("artificer", craftCnt, 3);

        setCollect("master_criminal", holdsAt1000Plus, 9);
        setCollect("golden_touch", statGold, 100000);
        setCollect("delver", GetTrackedStatFromMap(trackedStatsCopy, "Dungeons Cleared"), 50);
        setCollect("skill_master", maxSkillVal, 100);
        setCollect("explorer", statLocs, 100);
        setCollect("reader", statSkillBooks, 50);
        setSingle("daedric_influence", daedricDone >= 1);
        setCollect("oblivion_walker", daedricDone, 15, daedricDone < 15 && !daedricMissed.empty());
        setSingle("dragon_soul", statDragons >= 1);
        setCollect("dragon_hunter", statDragons, 20);

        int shoutsLearnedCount = std::max(GetTrackedStatFromMap(trackedStatsCopy, "Shouts Learned"),
                                          shoutMastery.shoutsLearned);
        int shoutsMasteredCount = std::max(GetTrackedStatFromMap(trackedStatsCopy, "Shouts Mastered"),
                                           shoutMastery.shoutsMastered);
        setSingle("words_of_power", shoutsMasteredCount >= 1);
        setCollect("thuum_master", shoutsLearnedCount, 20);

        setCollect("apprentice", level, 5);
        setCollect("adept", level, 10);
        setCollect("expert", level, 25);
        setCollect("master", level, 50);

        // Dawnguard 10
        if (dlcDawnguard) {
            setSingle("dg_awakening", isQuestDone("dlc1vq01"));
            setSingle("dg_beyond_death", isQuestDone("dlc1vq05"));
            setSingle("dg_kindred", isQuestDone("dlc1vq08"));
            setSingle("dg_lost_ages", isQuestDone("dlc1ld"));
            setSingle("dg_soul_tear", shoutMastery.soulTearMastered);
            setSingle("dg_auriel_bow", isQuestDone("dlc1vq07"));
            setUntracked("dg_werewolf_mastered");
            setUntracked("dg_vampire_mastered");
            setUntracked("dg_new_you");
            setSingle("dg_legend", false);
        }

        // Hearthfire 5
        if (dlcHearthfire) {
            int hfPlots = (vanillaHouses["falkreath"].value_or(false) ? 1 : 0) +
                          (vanillaHouses["morthal"].value_or(false) ? 1 : 0) +
                          (vanillaHouses["dawnstar"].value_or(false) ? 1 : 0);
            setUntracked("hf_proud_parent");
            setSingle("hf_landowner", hfPlots >= 1);
            setUntracked("hf_architect");
            setCollect("hf_land_baron", hfPlots, 3);
            setUntracked("hf_master_architect");
        }

        // Dragonborn 10 (검은 서적 IsRead 실측 + 솔스트하임 마커 실측 + 용의 위상 3단어 실측)
        if (dlcDragonborn) {
            int blackBooksRead = 0;
            SafeCountReadBlackBooksSEH(dataHandler, &blackBooksRead);

            bool dragonAspectAll3 = false;
            SafeCheckShoutAllWordsKnownSEH(dataHandler, 0x01DF93, "Dragonborn.esm", &dragonAspectAll3);

            setSingle("db_outlander", isQuestDone("dlc2mq01") || isQuestStageAtLeast("dlc2mq02", 10));
            setSingle("db_temple_miraak", isQuestDone("dlc2mq02"));
            setSingle("db_path_knowledge", isQuestDone("dlc2mq04"));
            setSingle("db_summit_apocrypha", isQuestDone("dlc2mq06"));
            setSingle("db_dragon_aspect", dragonAspectAll3);
            setUntracked("db_dragonrider");
            setSingle("db_raven_rock_owner", isQuestDone("dlc2rr02"));
            setCollect("db_solstheim_explorer", markerVisits.solstheimDiscoveredCount, 30);
            setUntracked("db_stalhrim_crafter");
            setCollect("db_hidden_knowledge", blackBooksRead, 5);
        }

        // 13. Rumor Flags ('들리는 소문' 탭 전용 — 한패 독립 방문 판정 + 실제 소멸/분기 플래그)
        auto hasDiscoveredLocAnyStr = [&](const std::vector<std::string>& kws) -> bool {
            for (const auto& loc : recordedLocsCopy) {
                std::string low = ToLowerAscii(loc);
                for (const auto& kw : kws) {
                    if (!kw.empty() && low.find(kw) != std::string::npos) {
                        return true;
                    }
                }
            }
            return false;
        };

        std::vector<std::string> hallVisitKws = { "경계병의 회관", "경계자의 회관", "hall of the vigilant" };
        if (auto it = localizedRes.entries.find("loc_hall_of_vigilant"); it != localizedRes.entries.end() && !it->second.empty()) {
            hallVisitKws.push_back(ToLowerAscii(it->second));
        }
        std::vector<std::string> bloatedVisitKws = { "부풀어 오른 자의 동굴", "부푼 자의 동굴", "부풀은", "bloated man" };
        if (auto it = localizedRes.entries.find("loc_bloated_grotto"); it != localizedRes.entries.end() && !it->second.empty()) {
            bloatedVisitKws.push_back(ToLowerAscii(it->second));
        }

        RE::BGSLocation* playerCurLocObj = player->GetCurrentLocation();

        bool rfMq101Done = isQuestDone("mq101");
        bool rfMq103Done = isQuestDone("mq103");
        bool rfMq105Done = isQuestDone("mq105");
        bool rfMq201Done = isQuestDone("mq201");
        bool rfMq201Active = !rfMq201Done && isQuestStageAtLeast("mq201", 10);
        bool rfMq301Started = isQuestStageAtLeast("mq301", 10);
        bool rfMq305Done = isQuestDone("mq305");
        bool rfDawnguardStarted = dlcDawnguard &&
            (isQuestStageAtLeast("dlc1vq01", 10) || isQuestStageAtLeast("dlc1vq01miscobjective", 10));
        bool rfHallVisited = markerVisits.hallVisited ||
            (localizedRes.hallOfVigilantLoc && playerCurLocObj == localizedRes.hallOfVigilantLoc) ||
            hasDiscoveredLocAnyStr(hallVisitKws);
        bool rfDb01Done = isQuestDone("db01");
        bool rfDbJoined = isQuestDone("db02") || isQuestStageAtLeast("db03", 5);
        bool rfDbWeddingDone = isQuestDone("db07");
        bool rfDbNilsineDead = false;
        SafeCheckNilsineDeadSEH(&rfDbNilsineDead);
        bool rfDa05Started = isQuestStageAtLeast("da05", 50);
        bool rfDa05Done = isQuestDone("da05");
        bool rfBloatedVisited = markerVisits.bloatedVisited ||
            (localizedRes.bloatedGrottoLoc && playerCurLocObj == localizedRes.bloatedGrottoLoc) ||
            hasDiscoveredLocAnyStr(bloatedVisitKws);
        bool rfCiceroDone = ciceroNameDone;
        bool rfNarfiDone = narfiNameDone || isQuestDone("freeformivarstead03");
        bool rfNarfiContractDone = narfiContractNameDone;
        bool rfSpicedWineDone = spicedWineNameDone || isQuestDone("solitudefreeform04");
        bool rfBloodOnIceDone = bloodOnIceNameDone || isQuestDone("ms11");

        // Featured location info
        std::string featuredLocName = !lastLocCopy.name.empty() ? lastLocCopy.name : currentLoc;
        std::string featuredTerrain = !lastLocCopy.name.empty() ? lastLocCopy.terrainType : "wilds";
        std::string featuredTerrainKr = !lastLocCopy.name.empty() ? lastLocCopy.terrainKr : "스카이림의 대지";

        const std::array<AdventureCategory, 4> order = {
            AdventureCategory::Main,
            AdventureCategory::Daedric,
            AdventureCategory::Side,
            AdventureCategory::Misc
        };

        // --------------------------------------------------------
        // Build TXT output (only when exporting to file)
        // --------------------------------------------------------
        if (buildTxt) {
            std::ostringstream txt;
            WriteJournalPromptHeader(txt, isFemale);

            txt << "====================================================================\n";
            txt << "[스카이림 모험 원본 데이터 v1.0]\n";
            txt << "기록 시각: " << GetCurrentRealTimestamp("%Y-%m-%d %H:%M:%S") << " (" << triggerReason << ")\n";
            txt << "====================================================================\n\n";

            txt << "[기본 정보]\n";
            txt << "- 캐릭터 이름: " << playerName << " (" << (isFemale ? "여" : "남") << ")\n";
            txt << "- 종족: " << raceName << "\n";
            txt << "- 레벨: " << level << "\n";
            txt << "- 날짜: " << gameDateStr;
            if (!realDateStr.empty()) txt << " (" << realDateStr << ")";
            txt << " (제 " << daysPassed << "일차 / 실 " << realDayNum << "일차)\n";
            txt << "- 현재 위치: " << currentLoc << "\n";
            if (sortedSkills.size() >= 2) {
                txt << "- 가장 높은 스킬 2개: " << sortedSkills[0].name << "(" << sortedSkills[0].baseVal << ") + "
                    << sortedSkills[1].name << "(" << sortedSkills[1].baseVal << ")\n";
            }
            txt << "- 감지된 스킬 상한(캡): " << skillCapCopy.defaultCap
                << (skillCapCopy.uncapperDetected ? " (언캐퍼 감지)" : " (바닐라 기준)") << "\n";
            if (!mastered100Skills.empty()) {
                txt << "- 100 이상 도달 스킬 (" << mastered100Skills.size() << "개): ";
                for (size_t i = 0; i < mastered100Skills.size(); ++i) {
                    if (i > 0) txt << ", ";
                    txt << mastered100Skills[i];
                }
                txt << "\n";
            }
            if (!cappedSkills.empty()) {
                txt << "- 상한(만렙) 도달 스킬 (" << cappedSkills.size() << "개): ";
                for (size_t i = 0; i < cappedSkills.size(); ++i) {
                    if (i > 0) txt << ", ";
                    txt << cappedSkills[i];
                }
                txt << "\n";
            }
            txt << "- 전투 능력치: 공격 " << attackDamage << " / 방어 " << armorRating << " / 마저 " << magicResist
                << "% (화염 " << fireResist << "%, 냉기 " << frostResist << "%, 전격 " << shockResist << "%)\n";
            txt << "- 체력/매지카/지구력: " << maxHealth << " / " << maxMagicka << " / " << maxStamina << "\n";
            txt << "- 착용 장비: 오른손=" << (eqRight.empty() ? "-" : eqRight)
                << ", 왼손=" << (eqLeft.empty() ? "-" : eqLeft)
                << ", 투구=" << (eqHead.empty() ? "-" : eqHead)
                << ", 갑옷=" << (eqBody.empty() ? "-" : eqBody)
                << ", 장갑=" << (eqHands.empty() ? "-" : eqHands)
                << ", 신발=" << (eqFeet.empty() ? "-" : eqFeet)
                << ", 목걸이=" << (eqAmulet.empty() ? "-" : eqAmulet)
                << ", 반지=" << (eqRing.empty() ? "-" : eqRing) << "\n";
            txt << "- 동행: ";
            if (companions.empty()) txt << "홀로 여행 중\n";
            else {
                for (size_t i = 0; i < companions.size(); ++i) {
                    if (i > 0) txt << ", ";
                    txt << companions[i];
                }
                txt << "\n";
            }
            txt << "- 선돌: " << (standingStone.empty() ? "-" : standingStone)
                << " | 축복: " << (shrineBlessing.empty() ? "-" : shrineBlessing);
            if (modWintersun) {
                txt << " | 윈터선 신앙: " << (wintersunDeity.empty() ? "없음" : wintersunDeity);
                if (wintersunFavor >= 0) txt << " (" << wintersunFavor << "%)";
            }
            txt << "\n";
            txt << "- 여정 지표: 발견 " << statLocs << "곳 / 마친 모험 " << grandTotalCompleted
                << "건 / 처치한 용 " << statDragons << "마리 / 골드 " << statGold << "G / 현상금 "
                << (bountyUnknown ? "확인불가" : (std::to_string(totalBounty) + "G"))
                << " / 입양 자녀 " << (adoptedUnknown ? "확인불가" : (std::to_string(statAdopted) + "명")) << "\n\n";

            if (ebonyBladeKillsCopy > 0 || !fallenCompanionsCopy.empty()) {
                txt << "[동료의 기억 (전사 및 에보니 블레이드)]\n";
                if (ebonyBladeKillsCopy > 0) {
                    txt << "- 에보니 블레이드 동료 처치 (" << ebonyBladeKillsCopy << "명):\n";
                    for (const auto& v : ebonyBladeVictimsCopy) {
                        txt << "  * " << v.name << " (" << v.location << ", " << v.gameDate << ")\n";
                    }
                }
                if (!fallenCompanionsCopy.empty()) {
                    txt << "- 여정 중 전사한 동료 (" << fallenCompanionsCopy.size() << "명):\n";
                    for (const auto& f : fallenCompanionsCopy) {
                        txt << "  * " << f.name << " (" << f.location << ", " << f.gameDate << ")\n";
                    }
                }
                txt << "\n";
            }

            txt << "[주요 능력치 - 18개 스킬 (기본값)]\n";
            for (const auto& sv : skillVals) {
                txt << "- " << sv.name << ": " << sv.baseVal;
                if (sv.effVal != sv.baseVal) txt << " (보정: " << sv.effVal << ")";
                if (sv.capVal != 100) txt << " [상한 " << sv.capVal << "]";
                txt << "\n";
            }
            txt << "\n";

            txt << "[세력 관계 - 가입된 실제 세력]\n";
            if (cleanFactions.empty()) {
                txt << "- (현재 가입된 주요 세력 없음)\n";
            } else {
                for (const auto& cf : cleanFactions) {
                    txt << "- " << cf.name << " | 랭크: " << cf.rank;
                    if (!cf.rankTitle.empty()) txt << " (" << cf.rankTitle << ")";
                    txt << " | 출처: " << cf.sourceMod << "\n";
                }
            }
            txt << "\n";

            txt << "[최근 발견 장소]\n";
            txt << "- 대표 장소: " << featuredLocName << " (" << featuredTerrain << " / " << featuredTerrainKr << ")\n";
            if (!sessionDiscoveredLocs.empty()) {
                txt << "- 이번 여정 신규 발견: ";
                for (size_t i = 0; i < sessionDiscoveredLocs.size(); ++i) {
                    if (i > 0) txt << ", ";
                    txt << sessionDiscoveredLocs[i];
                }
                txt << "\n";
            }
            txt << "\n";

            txt << "[모험 일지 요약] 이번 완료 " << grandSessionCompleted << " / 누적 완료 " << grandTotalCompleted << "\n";
            for (auto cat : order) {
                const auto& b = buckets[cat];
                txt << "### " << b.title << " (누적 완료 " << b.totalCompleted << " / 진행 중 " << b.activeQuests.size() << ")\n";
                for (const auto& qs : b.activeQuests) {
                    txt << "  - [진행] " << qs.name << "\n";
                    for (const auto& obj : qs.activeObjectives) txt << "      [ ] " << obj << "\n";
                    for (const auto& obj : qs.completedObjectives) txt << "      [v] " << obj << "\n";
                }
                if (!b.newlyReceived.empty()) {
                    txt << "  * 새로 마주한 모험: ";
                    for (size_t i = 0; i < b.newlyReceived.size(); ++i) {
                        if (i > 0) txt << ", ";
                        txt << b.newlyReceived[i];
                    }
                    txt << "\n";
                }
                if (!b.completedThisSession.empty()) {
                    txt << "  * 이번 여정 완료: ";
                    for (size_t i = 0; i < b.completedThisSession.size(); ++i) {
                        if (i > 0) txt << ", ";
                        txt << b.completedThisSession[i];
                    }
                    txt << "\n";
                }
            }
            txt << "\n[누적 연대기 (" << chronicleCopy.size() << "건)]\n";
            for (const auto& ce : chronicleCopy) {
                txt << "- [" << ce.kind << "] " << ce.gameDate << " | " << ce.title << " — " << ce.detail << " (" << ce.tag << ")\n";
            }

            res.txtContent = txt.str();
        }
// ==================== [END OF PART 9 / 10] ====================
// ==================== [START OF PART 10 / 10] ====================
        // --------------------------------------------------------
        // Build structured JSON output (100% aligned with HTML v2.4)
        // --------------------------------------------------------
        auto optBoolJson = [](const std::optional<bool>& v) -> const char* {
            if (!v.has_value()) return "null";
            return *v ? "true" : "false";
        };
        auto boolJson = [](bool b) -> const char* { return b ? "true" : "false"; };

        std::ostringstream js;
        js << "{\n";
        js << "  \"version\": \"1.0\",\n";
        js << "  \"exportedAt\": \"" << EscapeJson(GetCurrentRealTimestamp("%Y-%m-%d %H:%M:%S")) << "\",\n";
        js << "  \"trigger\": \"" << EscapeJson(triggerReason) << "\",\n";
        js << "  \"gameDate\": \"" << EscapeJson(gameDateStr) << "\",\n";
        js << "  \"realDate\": \"" << EscapeJson(realDateStr) << "\",\n";
        js << "  \"realDay\": " << realDayNum << ",\n";
        js << "  \"dayLabel\": \"제 " << daysPassed << "일차\",\n";
        js << "  \"waxDate\": \"4E " << gameYear << "\",\n";

        js << "  \"installedDlc\": {\n";
        js << "    \"dawnguard\": " << boolJson(dlcDawnguard) << ",\n";
        js << "    \"hearthfire\": " << boolJson(dlcHearthfire) << ",\n";
        js << "    \"dragonborn\": " << boolJson(dlcDragonborn) << "\n";
        js << "  },\n";

        js << "  \"installedMods\": {\n";
        js << "    \"lotd\": " << boolJson(modLotd) << ",\n";
        js << "    \"hof\": " << boolJson(modHof) << ",\n";
        js << "    \"advGuild\": " << boolJson(modAdvGuild) << ",\n";
        js << "    \"vigilant\": " << boolJson(modVigilant) << ",\n";
        js << "    \"alternatePerspective\": " << boolJson(modAlternatePerspective) << ",\n";
        for (size_t i = 0; i < kCCHouses.size(); ++i) {
            const auto& cc = kCCHouses[i];
            js << "    \"" << cc.key << "\": " << boolJson(ccModInstalled[cc.key]);
            if (i + 1 < kCCHouses.size()) js << ",";
            js << "\n";
        }
        js << "  },\n";

        js << "  \"localizedNames\": {\n";
        {
            size_t locIdx = 0;
            for (const auto& [k, v] : localizedRes.entries) {
                js << "    \"" << EscapeJson(k) << "\": \"" << EscapeJson(v) << "\"";
                if (++locIdx < localizedRes.entries.size()) js << ",";
                js << "\n";
            }
        }
        js << "  },\n";

        js << "  \"character\": {\n";
        js << "    \"name\": \"" << EscapeJson(playerName) << "\",\n";
        js << "    \"gender\": \"" << genderStr << "\",\n";
        js << "    \"race\": \"" << EscapeJson(raceName) << "\",\n";
        js << "    \"level\": " << level << ",\n";
        js << "    \"currentLocation\": \"" << EscapeJson(currentLoc) << "\",\n";
        js << "    \"topSkills\": [\"" << EscapeJson(sortedSkills[0].name) << "\", \"" << EscapeJson(sortedSkills[1].name) << "\"],\n";
        js << "    \"skillCap\": " << skillCapCopy.defaultCap << ",\n";
        js << "    \"uncapperDetected\": " << boolJson(skillCapCopy.uncapperDetected) << ",\n";
        js << "    \"mastered100Skills\": [";
        for (size_t i = 0; i < mastered100Skills.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(mastered100Skills[i]) << "\"";
        }
        js << "],\n";
        js << "    \"cappedSkills\": [";
        for (size_t i = 0; i < cappedSkills.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(cappedSkills[i]) << "\"";
        }
        js << "],\n";
if (!portraitDataUrl.empty()) {
            js << "    \"portraitBase64\": \"" << EscapeJson(portraitDataUrl) << "\",\n";
        }
        if (!saveScreenshotDataUrl.empty()) {
            js << "    \"saveScreenshotBase64\": \"" << EscapeJson(saveScreenshotDataUrl) << "\",\n";
        }
        js << "    \"combatStats\": {\n";
        js << "      \"attackDamage\": " << attackDamage << ",\n";
        js << "      \"armorRating\": " << armorRating << ",\n";
        js << "      \"magicResist\": " << magicResist << ",\n";
        js << "      \"fireResist\": " << fireResist << ",\n";
        js << "      \"frostResist\": " << frostResist << ",\n";
        js << "      \"shockResist\": " << shockResist << ",\n";
        js << "      \"maxHealth\": " << maxHealth << ",\n";
        js << "      \"maxMagicka\": " << maxMagicka << ",\n";
        js << "      \"maxStamina\": " << maxStamina << "\n";
        js << "    },\n";
        js << "    \"equipment\": {\n";
        js << "      \"rightHand\": \"" << EscapeJson(eqRight) << "\",\n";
        js << "      \"leftHand\": \"" << EscapeJson(eqLeft) << "\",\n";
        js << "      \"head\": \"" << EscapeJson(eqHead) << "\",\n";
        js << "      \"body\": \"" << EscapeJson(eqBody) << "\",\n";
        js << "      \"hands\": \"" << EscapeJson(eqHands) << "\",\n";
        js << "      \"feet\": \"" << EscapeJson(eqFeet) << "\",\n";
        js << "      \"amulet\": \"" << EscapeJson(eqAmulet) << "\",\n";
        js << "      \"ring\": \"" << EscapeJson(eqRing) << "\"\n";
        js << "    },\n";
        js << "    \"blessings\": {\n";
        js << "      \"companions\": [";
        for (size_t i = 0; i < companions.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(companions[i]) << "\"";
        }
        js << "],\n";
        js << "      \"standingStone\": \"" << EscapeJson(standingStone) << "\",\n";
        js << "      \"shrineBlessing\": \"" << EscapeJson(shrineBlessing) << "\",\n";
        js << "      \"wintersunInstalled\": " << boolJson(modWintersun) << ",\n";
        js << "      \"wintersunDeity\": \"" << EscapeJson(wintersunDeity) << "\",\n";
        js << "      \"wintersunFavor\": " << wintersunFavor << "\n";
        js << "    }\n";
        js << "  },\n";

        js << "  \"journeyStats\": {\n";
        js << "    \"locationsDiscovered\": " << statLocs << ",\n";
        js << "    \"adventuresCompleted\": " << grandTotalCompleted << ",\n";
        js << "    \"dragonsSlain\": " << statDragons << ",\n";
        js << "    \"gold\": " << statGold << ",\n";
        js << "    \"bounty\": " << totalBounty << ",\n";
        js << "    \"bountyUnknown\": " << boolJson(bountyUnknown) << ",\n";
        js << "    \"adoptedChildren\": " << statAdopted << ",\n";
        js << "    \"adoptedChildrenUnknown\": " << boolJson(adoptedUnknown) << ",\n";
        js << "    \"skillBooksRead\": " << statSkillBooks << "\n";
        js << "  },\n";

        js << "  \"housing\": {\n";
        js << "    \"vanilla\": {\n";
        js << "      \"whiterun\": " << optBoolJson(vanillaHouses["whiterun"]) << ",\n";
        js << "      \"riften\": " << optBoolJson(vanillaHouses["riften"]) << ",\n";
        js << "      \"markarth\": " << optBoolJson(vanillaHouses["markarth"]) << ",\n";
        js << "      \"windhelm\": " << optBoolJson(vanillaHouses["windhelm"]) << ",\n";
        js << "      \"solitude\": " << optBoolJson(vanillaHouses["solitude"]) << ",\n";
        js << "      \"falkreath\": " << optBoolJson(vanillaHouses["falkreath"]) << ",\n";
        js << "      \"morthal\": " << optBoolJson(vanillaHouses["morthal"]) << ",\n";
        js << "      \"dawnstar\": " << optBoolJson(vanillaHouses["dawnstar"]) << ",\n";
        js << "      \"solstheim\": " << optBoolJson(vanillaHouses["solstheim"]) << "\n";
        js << "    },\n";
        js << "    \"cc\": {\n";
        for (size_t i = 0; i < kCCHouses.size(); ++i) {
            const auto& cc = kCCHouses[i];
            js << "      \"" << cc.key << "\": " << optBoolJson(ccHouses[cc.key]);
            if (i + 1 < kCCHouses.size()) js << ",";
            js << "\n";
        }
        js << "    }\n";
        js << "  },\n";

        js << "  \"skills\": {\n";
        for (size_t i = 0; i < skillVals.size(); ++i) {
            js << "    \"" << EscapeJson(skillVals[i].name) << "\": " << skillVals[i].baseVal;
            if (i + 1 < skillVals.size()) js << ",";
            js << "\n";
        }
        js << "  },\n";

        js << "  \"joinedFactions\": [\n";
        for (size_t i = 0; i < cleanFactions.size(); ++i) {
            const auto& cf = cleanFactions[i];
            js << "    {\"name\": \"" << EscapeJson(cf.name) << "\", \"rank\": " << cf.rank
               << ", \"rankTitle\": \"" << EscapeJson(cf.rankTitle) << "\", \"source\": \"" << EscapeJson(cf.sourceMod) << "\"}";
            if (i + 1 < cleanFactions.size()) js << ",";
            js << "\n";
        }
        js << "  ],\n";

        js << "  \"collections\": {\n";
        js << "    \"lotd\": {\"current\": " << (lotdCount >= 0 ? lotdCount : 0) << ", \"total\": " << (lotdMax > 0 ? lotdMax : 0) << "},\n";
        js << "    \"hof\": {\"current\": " << hofTccCount << ", \"total\": " << hofTccTotal << "},\n";
        js << "    \"tccAll\": {\"current\": " << tccSumCount << ", \"total\": " << tccSumTotal << "}\n";
        js << "  },\n";

        js << "  \"location\": {\n";
        js << "    \"name\": \"" << EscapeJson(featuredLocName) << "\",\n";
        js << "    \"terrainType\": \"" << EscapeJson(featuredTerrain) << "\",\n";
        js << "    \"terrainKr\": \"" << EscapeJson(featuredTerrainKr) << "\",\n";
        js << "    \"sessionDiscovered\": [";
        for (size_t i = 0; i < sessionDiscoveredLocs.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(sessionDiscoveredLocs[i]) << "\"";
        }
        js << "]\n";
        js << "  },\n";

        js << "  \"adventures\": {\n";
        for (size_t cIdx = 0; cIdx < order.size(); ++cIdx) {
            auto cat = order[cIdx];
            const auto& b = buckets[cat];
            js << "    \"" << CategoryToTag(cat) << "\": {\n";
            js << "      \"sessionCompleted\": " << b.sessionCompleted << ",\n";
            js << "      \"totalCompleted\": " << b.totalCompleted << ",\n";
            js << "      \"active\": [\n";
            for (size_t i = 0; i < b.activeQuests.size(); ++i) {
                const auto& qs = b.activeQuests[i];
                js << "        {\"name\": \"" << EscapeJson(qs.name) << "\", \"objectives\": [";
                bool firstObj = true;
                for (const auto& o : qs.activeObjectives) {
                    if (!firstObj) js << ", ";
                    js << "{\"text\": \"" << EscapeJson(o) << "\", \"done\": false}";
                    firstObj = false;
                }
                for (const auto& o : qs.completedObjectives) {
                    if (!firstObj) js << ", ";
                    js << "{\"text\": \"" << EscapeJson(o) << "\", \"done\": true}";
                    firstObj = false;
                }
                js << "]}";
                if (i + 1 < b.activeQuests.size()) js << ",";
                js << "\n";
            }
            js << "      ],\n";
            js << "      \"newlyReceived\": [";
            for (size_t i = 0; i < b.newlyReceived.size(); ++i) {
                if (i > 0) js << ", ";
                js << "\"" << EscapeJson(b.newlyReceived[i]) << "\"";
            }
            js << "],\n";
            js << "      \"completedThisSession\": [";
            for (size_t i = 0; i < b.completedThisSession.size(); ++i) {
                if (i > 0) js << ", ";
                js << "\"" << EscapeJson(b.completedThisSession[i]) << "\"";
            }
            js << "]\n";
            js << "    }";
            if (cIdx + 1 < order.size()) js << ",";
            js << "\n";
        }
        js << "  },\n";

        js << "  \"rumorFlags\": {\n";
        js << "    \"mq101Done\": " << boolJson(rfMq101Done) << ",\n";
        js << "    \"mq103Done\": " << boolJson(rfMq103Done) << ",\n";
        js << "    \"mq105Done\": " << boolJson(rfMq105Done) << ",\n";
        js << "    \"mq201Done\": " << boolJson(rfMq201Done) << ",\n";
        js << "    \"mq201Active\": " << boolJson(rfMq201Active) << ",\n";
        js << "    \"mq301Started\": " << boolJson(rfMq301Started) << ",\n";
        js << "    \"mq305Done\": " << boolJson(rfMq305Done) << ",\n";
        js << "    \"dawnguardStarted\": " << boolJson(rfDawnguardStarted) << ",\n";
        js << "    \"hallOfVigilantVisited\": " << boolJson(rfHallVisited) << ",\n";
        js << "    \"db01Done\": " << boolJson(rfDb01Done) << ",\n";
        js << "    \"dbJoined\": " << boolJson(rfDbJoined) << ",\n";
        js << "    \"dbDestroyed\": " << boolJson(dbDestroyed) << ",\n";
        js << "    \"dbWeddingDone\": " << boolJson(rfDbWeddingDone) << ",\n";
        js << "    \"dbNilsineDead\": " << boolJson(rfDbNilsineDead) << ",\n";
        js << "    \"cwFinaleDone\": " << boolJson(rfCwFinaleDone) << ",\n";
        js << "    \"truceDone\": " << boolJson(rfTruceDone) << ",\n";
        js << "    \"da05Started\": " << boolJson(rfDa05Started) << ",\n";
        js << "    \"da05Done\": " << boolJson(rfDa05Done) << ",\n";
        js << "    \"bloatedGrottoVisited\": " << boolJson(rfBloatedVisited) << ",\n";
        js << "    \"ciceroCartDone\": " << boolJson(rfCiceroDone) << ",\n";
        js << "    \"narfiQuestDone\": " << boolJson(rfNarfiDone) << ",\n";
        js << "    \"narfiContractDone\": " << boolJson(rfNarfiContractDone) << ",\n";
        js << "    \"spicedWineDone\": " << boolJson(rfSpicedWineDone) << ",\n";
        js << "    \"bloodOnIceDone\": " << boolJson(rfBloodOnIceDone) << ",\n";
        js << "    \"vigilantStarted\": " << boolJson(vigilantStarted) << "\n";
        js << "  },\n";

        js << "  \"achievementProgress\": {\n";
        js << "    \"daedricDone\": " << daedricDone << ",\n";
        js << "    \"daedricTotal\": 15,\n";
        js << "    \"daedricMissed\": [";
        for (size_t i = 0; i < daedricMissed.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(daedricMissed[i]) << "\"";
        }
        js << "],\n";
        js << "    \"daedricHints\": [";
        for (size_t i = 0; i < daedricHints.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(daedricHints[i]) << "\"";
        }
        js << "],\n";
        js << "    \"darkBrotherhoodDestroyed\": " << boolJson(dbDestroyed) << ",\n";
        js << "    \"warHeroMissed\": " << boolJson(warHeroMissed) << ",\n";
        js << "    \"maxSkill\": " << maxSkillVal << ",\n";
        js << "    \"skillsOver100\": " << skillsOver100 << "\n";
        js << "  },\n";

        js << "  \"achievementStates\": {\n";
        size_t achIdx = 0;
        for (const auto& [id, st] : achStates) {
            js << "    \"" << EscapeJson(id) << "\": {\"done\": " << boolJson(st.done)
               << ", \"failed\": " << boolJson(st.failed)
               << ", \"current\": " << st.current
               << ", \"untracked\": " << boolJson(st.untracked) << "}";
            if (++achIdx < achStates.size()) js << ",";
            js << "\n";
        }
        js << "  },\n";

        js << "  \"ebonyBlade\": {\n";
        js << "    \"kills\": " << ebonyBladeKillsCopy << ",\n";
        js << "    \"victims\": [\n";
        for (size_t i = 0; i < ebonyBladeVictimsCopy.size(); ++i) {
            const auto& v = ebonyBladeVictimsCopy[i];
            js << "      {\"name\": \"" << EscapeJson(v.name)
               << "\", \"location\": \"" << EscapeJson(v.location)
               << "\", \"gameDate\": \"" << EscapeJson(v.gameDate) << "\"}";
            if (i + 1 < ebonyBladeVictimsCopy.size()) js << ",";
            js << "\n";
        }
        js << "    ]\n";
        js << "  },\n";

        js << "  \"fallenCompanions\": [\n";
        for (size_t i = 0; i < fallenCompanionsCopy.size(); ++i) {
            const auto& f = fallenCompanionsCopy[i];
            js << "    {\"name\": \"" << EscapeJson(f.name)
               << "\", \"location\": \"" << EscapeJson(f.location)
               << "\", \"gameDate\": \"" << EscapeJson(f.gameDate) << "\"}";
            if (i + 1 < fallenCompanionsCopy.size()) js << ",";
            js << "\n";
        }
        js << "  ],\n";

        js << "  \"chronicle\": [\n";
        for (size_t i = 0; i < chronicleCopy.size(); ++i) {
            const auto& ce = chronicleCopy[i];
            js << "    {\"kind\": \"" << EscapeJson(ce.kind)
               << "\", \"gameDate\": \"" << EscapeJson(ce.gameDate)
               << "\", \"title\": \"" << EscapeJson(ce.title)
               << "\", \"detail\": \"" << EscapeJson(ce.detail)
               << "\", \"tag\": \"" << EscapeJson(ce.tag) << "\"}";
            if (i + 1 < chronicleCopy.size()) js << ",";
            js << "\n";
        }
        js << "  ]\n";
        js << "}\n";

        res.ok = true;
        res.playerName = std::move(playerName);
        res.safePlayerName = std::move(safePlayerName);
        res.jsonContent = js.str();
        return res;
    }

    void ExportJournalSnapshot(const char* triggerReason)
    {
        SKSE::log::info("ExportJournalSnapshot start ({})", triggerReason);
        auto snap = BuildJournalSnapshot(triggerReason, true);
        if (!snap.ok) {
            return;
        }

        try {
            auto outDir = GetOutputDirectorySafe();
            std::filesystem::create_directories(outDir);

            std::string stamp;
            {
                std::lock_guard<std::mutex> lock(g_state.mtx);
                stamp = g_state.sessionStamp;
            }
            if (stamp.empty()) {
                stamp = GetBusinessDayKey();
            }
            std::string txtNameUtf8 = stamp + "_" + snap.safePlayerName + "_여행기.txt";
            std::string jsonNameUtf8 = snap.safePlayerName + "_journal_data.json";

            auto txtFile = outDir / JournalPaths::Utf8ToPath(txtNameUtf8);
            auto jsonFile = outDir / JournalPaths::Utf8ToPath(jsonNameUtf8);

            {
                std::ofstream ofs(txtFile, std::ios::out | std::ios::binary | std::ios::trunc);
                if (ofs.is_open()) {
                    ofs.write(snap.txtContent.data(), static_cast<std::streamsize>(snap.txtContent.size()));
                    ofs.close();
                    SKSE::log::info("Exported TXT: {}", JournalPaths::PathToUtf8(txtFile));
                }
            }
            {
                std::ofstream ofs(jsonFile, std::ios::out | std::ios::binary | std::ios::trunc);
                if (ofs.is_open()) {
                    ofs.write(snap.jsonContent.data(), static_cast<std::streamsize>(snap.jsonContent.size()));
                    ofs.close();
                    SKSE::log::info("Exported JSON: {}", JournalPaths::PathToUtf8(jsonFile));
                }
            }
        } catch (const std::exception& e) {
            SKSE::log::error("Exception while exporting journal: {}", e.what());
        } catch (...) {
            SKSE::log::error("Unknown exception while exporting journal.");
        }
    }

    // --------------------------------------------------------
    // Prisma UI Integration (연타 프리징 방어 · 타 메뉴 충돌 차단 · 미설치 안전 폴백)
    // --------------------------------------------------------
    void ReloadHotkeyConfig()
    {
        auto cfg = JournalPaths::GetHotkeyConfig();
        {
            std::lock_guard<std::mutex> lock(g_hotkeyMtx);
            g_hotkeyCfg = cfg;
        }
        SKSE::log::info("INI loaded: prismaUI={}, pause={}, autoPortrait={}, autoAi={}, key={} (scan=0x{:X})",
            cfg.enablePrismaUI, cfg.pauseGameOnOpen, cfg.enableAutoPortrait, cfg.enableAiAutoOverlay,
            cfg.displayLabel, cfg.toggleScanCode);
    }

    bool IsGameplayUiAvailable()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* ui = RE::UI::GetSingleton();
        if (!player || !ui) {
            return false;
        }
        // 텍스트 입력 중(RaceMenu 이름, 마법부여 이름, SkyUI 검색창 등) 단축키 차단
        if (IsTextEntryActiveCompileSafe(RE::ControlMap::GetSingleton())) {
            return false;
        }
        // 게임이 이미 일시정지된 상태(ESC 메뉴, MCM, 인벤토리, 맵, AddItemMenu 등) 차단
        if (ui->GameIsPaused()) {
            return false;
        }
        // 비일시정지(Skyrim Souls 등) 환경 대비 주요 모달 메뉴 명시적 차단
        static constexpr std::array<std::string_view, 21> kBlockingMenus = {{
            RE::MainMenu::MENU_NAME,
            RE::LoadingMenu::MENU_NAME,
            RE::Console::MENU_NAME,
            RE::FaderMenu::MENU_NAME,
            RE::JournalMenu::MENU_NAME,
            RE::RaceSexMenu::MENU_NAME,
            RE::DialogueMenu::MENU_NAME,
            RE::InventoryMenu::MENU_NAME,
            RE::MagicMenu::MENU_NAME,
            RE::MapMenu::MENU_NAME,
            RE::ContainerMenu::MENU_NAME,
            RE::BarterMenu::MENU_NAME,
            RE::CraftingMenu::MENU_NAME,
            RE::LockpickingMenu::MENU_NAME,
            RE::BookMenu::MENU_NAME,
            RE::MessageBoxMenu::MENU_NAME,
            RE::SleepWaitMenu::MENU_NAME,
            RE::LevelUpMenu::MENU_NAME,
            RE::StatsMenu::MENU_NAME,
            RE::TweenMenu::MENU_NAME,
            RE::GiftMenu::MENU_NAME
        }};
        for (const auto& menuName : kBlockingMenus) {
            if (ui->IsMenuOpen(menuName)) {
                return false;
            }
        }
        return true;
    }

    void CloseJournalUIMainThread()
    {
        g_pendingOpen.store(false);
        if (g_prismaUI && g_journalView != 0 && g_prismaUI->IsValid(g_journalView)) {
            if (g_prismaUI->HasFocus(g_journalView)) {
                g_prismaUI->Unfocus(g_journalView);
            }
            g_prismaUI->Hide(g_journalView);
        }
        g_journalOpen.store(false);
    }

    void OpenJournalUIMainThread()
    {
        // 이미 열려 있으면 중복 Focus(영구 일시정지 원인) 즉시 차단
        if (g_journalOpen.load()) {
            return;
        }
        if (!g_prismaUI || g_journalView == 0 || !g_prismaUI->IsValid(g_journalView)) {
            return;
        }
        if (!IsGameplayUiAvailable()) {
            return;
        }
        if (!g_prismaDomReady.load()) {
            g_pendingOpen.store(true);
            SKSE::log::info("PrismaUI DOM not ready yet; queued open request.");
            return;
        }
        if (g_prismaUI->HasAnyActiveFocus()) {
            return;
        }

        bool pauseGame = true;
        bool enableAi = true;
        {
            std::lock_guard<std::mutex> lock(g_hotkeyMtx);
            pauseGame = g_hotkeyCfg.pauseGameOnOpen;
            enableAi = g_hotkeyCfg.enableAiAutoOverlay;
        }

        auto snap = BuildJournalSnapshot("인게임 실시간 열람", false);
        if (!snap.ok) {
            return;
        }

        std::string aiJson;
        if (enableAi) {
            bool aiTooLarge = false;
            aiJson = JournalPaths::LoadAiOverrideJson(GetOutputDirectorySafe(), snap.safePlayerName, &aiTooLarge);
            if (aiTooLarge) {
                SKSE::log::warn("AI overlay JSON exceeds 512KB limit; skipped.");
            }
        }

        std::string js;
        js.reserve(snap.jsonContent.size() + aiJson.size() + 256);
        js += "try{if(window.SkyrimJournalBridge){window.SkyrimJournalBridge.setIngameMode(true);window.SkyrimJournalBridge.loadFromGameJson(\"";
        js += EscapeJsString(snap.jsonContent);
        js += "\",\"";
        if (!aiJson.empty()) {
            js += EscapeJsString(aiJson);
        }
        js += "\");}}catch(e){console.error(e);}";

        g_prismaUI->Invoke(g_journalView, js.c_str());
        g_prismaUI->Show(g_journalView);
        if (!g_prismaUI->HasFocus(g_journalView)) {
            g_prismaUI->Focus(g_journalView, pauseGame);
        }
        g_journalOpen.store(true);
    }

    void OnJSCloseRequested(const char*)
    {
        if (!g_journalOpen.load()) {
            return;
        }
        if (auto* task = SKSE::GetTaskInterface()) {
            task->AddTask([]() { CloseJournalUIMainThread(); });
        } else {
            CloseJournalUIMainThread();
        }
    }

    void OnJournalDomReady(PrismaView a_view)
    {
        SKSE::log::info("PrismaUI DOM ready (view={}).", a_view);
        g_prismaDomReady.store(true);
        if (g_prismaUI && g_prismaUI->IsValid(a_view)) {
            g_prismaUI->RegisterJSListener(a_view, "skyrimCloseJournal", OnJSCloseRequested);
            g_prismaUI->Invoke(a_view, "if(window.SkyrimJournalBridge){window.SkyrimJournalBridge.setIngameMode(true);}");
            if (g_pendingOpen.exchange(false)) {
                if (auto* task = SKSE::GetTaskInterface()) {
                    task->AddTask([]() { OpenJournalUIMainThread(); });
                }
            } else {
                g_prismaUI->Hide(a_view);
            }
        }
    }

    void InitializePrismaUI()
    {
        bool enableUI = true;
        {
            std::lock_guard<std::mutex> lock(g_hotkeyMtx);
            enableUI = g_hotkeyCfg.enablePrismaUI;
        }
        if (!enableUI) {
            SKSE::log::info("PrismaUI disabled via INI (EnablePrismaUI = false).");
            return;
        }

        g_prismaUI = static_cast<PRISMA_UI_API::IVPrismaUI1*>(
            PRISMA_UI_API::RequestPluginAPI(PRISMA_UI_API::InterfaceVersion::V1));
        if (!g_prismaUI) {
            SKSE::log::info("PrismaUI.dll not detected; running in file-export only mode.");
            return;
        }

        g_journalView = g_prismaUI->CreateView("SkyrimAdventureJournal/index.html", OnJournalDomReady);
        if (g_journalView != 0 && g_prismaUI->IsValid(g_journalView)) {
            g_prismaUI->Hide(g_journalView);
            SKSE::log::info("PrismaUI journal view created successfully (view={}).", g_journalView);
        } else {
            SKSE::log::warn("PrismaUI CreateView failed; check Data\\PrismaUI\\views\\SkyrimAdventureJournal\\index.html");
            g_journalView = 0;
        }
    }

    class JournalInputListener : public RE::BSTEventSink<RE::InputEvent*>
    {
    public:
        static JournalInputListener* GetSingleton()
        {
            static JournalInputListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            RE::InputEvent* const* a_event,
            RE::BSTEventSource<RE::InputEvent*>*) override
        {
            if (!a_event || !g_prismaUI || g_journalView == 0) {
                return RE::BSEventNotifyControl::kContinue;
            }

            JournalPaths::HotkeyConfig cfg;
            {
                std::lock_guard<std::mutex> lock(g_hotkeyMtx);
                cfg = g_hotkeyCfg;
            }
            if (!cfg.enablePrismaUI || cfg.toggleScanCode == 0) {
                return RE::BSEventNotifyControl::kContinue;
            }

            for (auto* ev = *a_event; ev; ev = ev->next) {
                if (ev->GetEventType() != RE::INPUT_EVENT_TYPE::kButton) {
                    continue;
                }
                auto* btn = ev->AsButtonEvent();
                if (!btn || !btn->IsDown() || btn->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
                    continue;
                }

                std::uint32_t scanCode = btn->GetIDCode();
                bool isOpen = g_journalOpen.load();

                if (isOpen && scanCode == 0x01) { // ESC
                    std::int64_t nowMs = GetSteadyNowMs();
                    std::int64_t prevMs = g_lastToggleMs.load();
                    if ((nowMs - prevMs) >= kToggleDebounceMs && g_lastToggleMs.compare_exchange_strong(prevMs, nowMs)) {
                        if (auto* task = SKSE::GetTaskInterface()) {
                            task->AddTask([]() { CloseJournalUIMainThread(); });
                        }
                    }
                    break;
                }

                if (scanCode == cfg.toggleScanCode && JournalPaths::IsModifierStateMatched(cfg)) {
                    std::int64_t nowMs = GetSteadyNowMs();
                    std::int64_t prevMs = g_lastToggleMs.load();
                    if ((nowMs - prevMs) < kToggleDebounceMs || !g_lastToggleMs.compare_exchange_strong(prevMs, nowMs)) {
                        break;
                    }

                    if (isOpen) {
                        if (auto* task = SKSE::GetTaskInterface()) {
                            task->AddTask([]() { CloseJournalUIMainThread(); });
                        }
                    } else if (IsGameplayUiAvailable()) {
                        if (auto* task = SKSE::GetTaskInterface()) {
                            task->AddTask([]() { OpenJournalUIMainThread(); });
                        }
                    }
                    break;
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) {
            return;
        }
        switch (a_msg->type) {
        case SKSE::MessagingInterface::kDataLoaded:
            ReloadHotkeyConfig();
            ReloadSkillCapConfig();
            if (auto* ui = RE::UI::GetSingleton()) {
                ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuInteractionListener::GetSingleton());
                SKSE::log::info("Registered MenuInteractionListener.");
            }
            if (auto* locSource = RE::LocationDiscovery::GetEventSource()) {
                locSource->AddEventSink(LocationDiscoveryListener::GetSingleton());
                SKSE::log::info("Registered LocationDiscovery event sink.");
            }
            if (auto* scriptHolder = RE::ScriptEventSourceHolder::GetSingleton()) {
                scriptHolder->AddEventSink<RE::TESQuestStageEvent>(QuestStageListener::GetSingleton());
                scriptHolder->AddEventSink<RE::TESTrackedStatsEvent>(TrackedStatsListener::GetSingleton());
                scriptHolder->AddEventSink<RE::TESDeathEvent>(DeathListener::GetSingleton());
                SKSE::log::info("Registered QuestStage, TrackedStats, and Death event sinks.");
            }
            if (auto* inputMgr = RE::BSInputDeviceManager::GetSingleton()) {
                inputMgr->AddEventSink(JournalInputListener::GetSingleton());
                SKSE::log::info("Registered JournalInputListener.");
            }
            InitializePrismaUI();
            break;

case SKSE::MessagingInterface::kPreLoadGame:
        {
            // 퀵로드·세이브 로드 진입 시 포커스·일시정지 즉시 해제 (로딩 프리징 방지)
            CloseJournalUIMainThread();
            std::string loadSaveName = ExtractSKSEMessageString(a_msg);
            {
                std::lock_guard<std::mutex> lock(g_saveTrackMtx);
                g_saveTrack.pendingLoadSaveName = std::move(loadSaveName);
            }
            JournalPaths::ClearSaveScreenshotCache();
            break;
        }

        case SKSE::MessagingInterface::kNewGame:
        {
            CloseJournalUIMainThread();
            {
                std::lock_guard<std::mutex> lock(g_saveTrackMtx);
                g_saveTrack.pendingLoadSaveName.clear();
                g_saveTrack.activeSaveName.clear();
                g_saveTrack.isUnsavedNewGame = true;
            }
            JournalPaths::ClearSaveScreenshotCache();
            ReloadHotkeyConfig();
            CaptureSessionStart(true);
            break;
        }

        case SKSE::MessagingInterface::kPostLoadGame:
        {
            CloseJournalUIMainThread();
            const bool loadSucceeded = (a_msg->data != nullptr);
            std::string loadedSave;
            {
                std::lock_guard<std::mutex> lock(g_saveTrackMtx);
                if (loadSucceeded) {
                    g_saveTrack.activeSaveName = std::move(g_saveTrack.pendingLoadSaveName);
                    g_saveTrack.pendingLoadSaveName.clear();
                    g_saveTrack.isUnsavedNewGame = false;
                    loadedSave = g_saveTrack.activeSaveName;
                } else {
                    g_saveTrack.pendingLoadSaveName.clear();
                }
            }
            if (loadSucceeded) {
                JournalPaths::ClearSaveScreenshotCache();
                SKSE::log::info("PostLoadGame active save='{}', savesDir='{}'",
                    loadedSave, JournalPaths::PathToUtf8(GetSavesDirectorySafe()));
                ReloadHotkeyConfig();
                CaptureSessionStart(false);
            }
            break;
        }

        case SKSE::MessagingInterface::kSaveGame:
        {
            std::string savedName = ExtractSKSEMessageString(a_msg);
            {
                std::lock_guard<std::mutex> lock(g_saveTrackMtx);
                if (!savedName.empty()) {
                    g_saveTrack.activeSaveName = savedName;
                }
                g_saveTrack.isUnsavedNewGame = false;
            }
            JournalPaths::ClearSaveScreenshotCache();
            SKSE::log::info("SaveGame received: save='{}', savesDir='{}'",
                savedName, JournalPaths::PathToUtf8(GetSavesDirectorySafe()));
            ReloadHotkeyConfig();
            // 엔진의 .ess 쓰기·리네임 완료 직후 다음 메인 스레드 틱에서 스냅샷 추출
            if (auto* task = SKSE::GetTaskInterface()) {
                task->AddTask([]() {
                    if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::MainMenu::MENU_NAME)) {
                        return;
                    }
                    ExportJournalSnapshot("게임 저장");
                });
            } else {
                ExportJournalSnapshot("게임 저장");
            }
            break;
        }

        case SKSE::MessagingInterface::kDeleteGame:
        {
            std::string deletedName = ExtractSKSEMessageString(a_msg);
            bool cleared = false;
            if (!deletedName.empty()) {
                std::lock_guard<std::mutex> lock(g_saveTrackMtx);
                if (!g_saveTrack.activeSaveName.empty() &&
                    ToLowerAscii(g_saveTrack.activeSaveName) == ToLowerAscii(deletedName)) {
                    g_saveTrack.activeSaveName.clear();
                    cleared = true;
                }
            }
            if (cleared) {
                JournalPaths::ClearSaveScreenshotCache();
            }
            break;
        }

        default:
            break;
        }
    }

    void InitializeLogging()
    {
        try {
            auto path = SKSE::log::log_directory();
            if (!path) {
                return;
            }
            *path /= L"SkyrimAdventureJournal.log";

            std::string sinkPath;
            try {
                sinkPath = path->string();
            } catch (...) {
                sinkPath = JournalPaths::PathToUtf8(*path);
            }
            if (sinkPath.empty()) {
                return;
            }

            auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(sinkPath, true);
            auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
            log->set_level(spdlog::level::info);
            log->flush_on(spdlog::level::info);
            spdlog::set_default_logger(std::move(log));
        } catch (...) {
            // 비ANSI 경로·권한 오류 시에도 실행 즉시 CTD 방지
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse);
    InitializeLogging();

    SKSE::log::info("SkyrimAdventureJournal v1.0 loaded!");

    if (auto* serialization = SKSE::GetSerializationInterface()) {
        serialization->SetUniqueID(kSerializationUniqueID);
        serialization->SetSaveCallback(OnSerializationSave);
        serialization->SetLoadCallback(OnSerializationLoad);
        serialization->SetRevertCallback(OnSerializationRevert);
        SKSE::log::info("Registered SKSE Cosave serialization callbacks.");
    }

    if (auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnSKSEMessage);
    }

    return true;
}
// ==================== [END OF PART 10 / 10] ====================
