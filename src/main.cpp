#include "PCH.h"
#include "Paths.h"

namespace
{
    constexpr std::uint32_t kSerializationUniqueID = 0x53414A4CU; // SAJL
    constexpr std::uint32_t kSerializationVersion = 1;
    constexpr std::uint32_t kRecordChronicle = 0x4348524EU;       // CHRN
    constexpr std::uint32_t kRecordSeenQuests = 0x53515354U;      // SQST
    constexpr std::uint32_t kRecordSeenLocations = 0x534C4F43U;   // SLOC
    constexpr std::uint32_t kRecordLastLocation = 0x4C4C4F43U;    // LLOC
    constexpr std::uint32_t kRecordAcceptedQuests = 0x41515354U;  // AQST (v2.1)
    constexpr std::uint32_t kRecordTrackedStats = 0x54535441U;    // TSTA (v2.1)
    constexpr std::uint32_t kRecordExtraCounters = 0x45434E54U;   // ECNT (v2.1)

    struct SkillEntry
    {
        RE::ActorValue av;
        const char* krName;
    };

    constexpr std::array<SkillEntry, 18> kSkills = {{
        { RE::ActorValue::kOneHanded,   "한손 무기" },
        { RE::ActorValue::kTwoHanded,   "양손 무기" },
        { RE::ActorValue::kArchery,     "궁술" },
        { RE::ActorValue::kBlock,       "방어" },
        { RE::ActorValue::kSmithing,    "제련" },
        { RE::ActorValue::kHeavyArmor,  "중갑" },
        { RE::ActorValue::kLightArmor,  "경갑" },
        { RE::ActorValue::kPickpocket,  "소매치기" },
        { RE::ActorValue::kLockpicking, "자물쇠 따기" },
        { RE::ActorValue::kSneak,       "은신" },
        { RE::ActorValue::kAlchemy,     "연금술" },
        { RE::ActorValue::kSpeech,      "화술" },
        { RE::ActorValue::kAlteration,  "변화 마법" },
        { RE::ActorValue::kConjuration, "소환 마법" },
        { RE::ActorValue::kDestruction, "파괴 마법" },
        { RE::ActorValue::kIllusion,    "환영 마법" },
        { RE::ActorValue::kRestoration, "회복 마법" },
        { RE::ActorValue::kEnchanting,  "마법 부여" }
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
        { "cc_shadowfoot",  "ccEEJSSE002-Tower.esl" },
        { "cc_myrwatch",    "ccEEJSSE003-Hollow.esl" },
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
        std::string tag;       // terrain tag ("city"...) or category ("main"...) or "accepted"
    };

    struct LastLocationInfo
    {
        std::string name;
        std::string terrainType = "wilds";
        std::string terrainKr = "스카이림의 야외";
        std::string gameDate;
    };

    struct AchStateExport
    {
        bool done = false;
        bool failed = false;
        int current = 0;
    };

    struct JournalState
    {
        std::mutex mtx;
        bool sessionInitialized = false;
        bool loadedFromCosave = false;
        std::string sessionStamp;

        // Per-session diff tracking
        std::unordered_set<RE::FormID> sessionStartVisibleQuests;
        std::unordered_set<RE::FormID> sessionStartCompletedQuests;
        std::vector<std::string> sessionDiscoveredLocations;
        std::unordered_set<std::string> sessionDiscoveredSet;
        std::uint32_t sessionRadiantMiscCompletions = 0;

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
    };

    JournalState g_state;

    // --------------------------------------------------------
    // Utility helpers
    // --------------------------------------------------------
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

    std::string DetectQuestAcceptanceSource()
    {
        if (auto* topicMgr = RE::MenuTopicManager::GetSingleton()) {
            if (auto speakerRef = topicMgr->speaker.get()) {
                const char* nm = speakerRef->GetName();
                if (nm && nm[0] != '\0') {
                    return std::string(nm);
                }
            }
        }
        if (auto* ui = RE::UI::GetSingleton()) {
            if (ui->IsMenuOpen(RE::BookMenu::MENU_NAME)) {
                return "독서";
            }
        }
        return "";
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
        std::string low = ToLowerAscii(name);
        static const std::vector<const char*> kBadQuestPatterns = {
            "creaturedialogue", "dialogue", "scene", "handler", "fills ",
            "<alias=", "debug", "dummy", "manager", "controller",
            "ostim", "sexlab", "amorous", "schlong", "beeing female", "ocum"
        };
        return ContainsAny(low, kBadQuestPatterns);
    }

    bool IsBlockedQuestSource(RE::TESQuest* quest)
    {
        std::string src = ToLowerAscii(GetSourceFileName(quest));
        static const std::vector<const char*> kBadSources = {
            "ostim", "ocum", "oinflation", "ovirginity", "osmp", "osound", "osa.esm",
            "sexlab", "amorousadventures", "beeingfemale", "slavetats", "slal",
            "schlong", "sos", "vsuframework", "nwsfollowerframework"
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

    bool IsJournalVisibleActive(RE::TESQuest* quest)
    {
        if (!quest || !quest->IsRunning() || quest->IsCompleted()) {
            return false;
        }
        const char* name = quest->GetName();
        if (!name || name[0] == '\0') {
            return false;
        }
        if (IsBlockedQuestSource(quest) || IsBlockedQuestName(name)) {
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

    bool IsBlockedFaction(RE::TESFaction* fac, const std::string& displayName, const std::string& edid)
    {
        std::string src = ToLowerAscii(GetSourceFileName(fac));
        static const std::vector<const char*> kBadSources = {
            "schlong", "sos", "ostim", "ocum", "oinflation", "ovirginity", "osmp", "osound",
            "osa.esm", "sexlab", "amorousadventures", "beeingfemale", "slavetats", "slal",
            "vsuframework", "nwsfollowerframework", "inigo", "lucien", "kaidan", "auri",
            "xelzaz", "racemenu", "obody", "xpmse", "cbbe", "3bbb", "fnis", "precision",
            "valhalla", "ordinator", "experience", "sunhelm", "biggie traits"
        };
        if (ContainsAny(src, kBadSources)) {
            return true;
        }

        std::string nameLow = ToLowerAscii(displayName);
        std::string edidLow = ToLowerAscii(edid);
        static const std::vector<const char*> kBadNames = {
            "charm faction", "allegiance faction", "player faction", "potential follower",
            "current follower", "dismissed follower", "shares horse", "version",
            "dialog setup", "stagefaction", "lovers count", "futanari", "schlong",
            "virgin", "pregnant", "slave", "erotic", "ostim", "sexlab", "debug",
            "dummy", "test", "프레임워크", "동료 팩션", "부모 팩션"
        };
        if (ContainsAny(nameLow, kBadNames) || ContainsAny(edidLow, kBadNames)) {
            return true;
        }
        return false;
    }

    std::string ResolveFriendlyFactionName(RE::TESFaction* fac)
    {
        const char* rawName = fac->GetName();
        if (rawName && rawName[0] != '\0') {
            return std::string(rawName);
        }

        const char* edidRaw = fac->GetFormEditorID();
        if (!edidRaw || edidRaw[0] == '\0') {
            return "";
        }
        std::string edidLow = ToLowerAscii(edidRaw);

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
            { "dbm_explorersguildfaction",  "드래곤본 박물관 탐험가 길드" },
            { "dbm_museumfaction",          "드래곤본 박물관" }
        };

        auto it = kKnownGuilds.find(edidLow);
        if (it != kKnownGuilds.end()) {
            return it->second;
        }
        return "";
    }

    // --------------------------------------------------------
    // Compile-safe & SEH-protected helpers (SE 1.5.97 + AE safe)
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

    void QueryInventoryKeysAndGoldImpl(RE::PlayerCharacter* a_player, bool* a_outHouses5, int* a_outGold)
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
            if (fid == 0x00093B06) { a_outHouses5[0] = true; continue; } // Whiterun Breezehome
            if (fid == 0x00093B08) { a_outHouses5[1] = true; continue; } // Riften Honeyside
            if (fid == 0x00093B07) { a_outHouses5[2] = true; continue; } // Markarth Vlindrel Hall
            if (fid == 0x00093B09) { a_outHouses5[3] = true; continue; } // Windhelm Hjerim
            if (fid == 0x00093B0A) { a_outHouses5[4] = true; continue; } // Solitude Proudspire Manor

            if (const char* nm = obj->GetName(); nm && nm[0] != '\0') {
                std::string kLow = ToLowerAscii(nm);
                if (ContainsAny(kLow, { "breezehome", "브리즈홈" })) a_outHouses5[0] = true;
                else if (ContainsAny(kLow, { "honeyside", "허니사이드" })) a_outHouses5[1] = true;
                else if (ContainsAny(kLow, { "vlindrel", "블린드렐" })) a_outHouses5[2] = true;
                else if (ContainsAny(kLow, { "hjerim", "흐예림" })) a_outHouses5[3] = true;
                else if (ContainsAny(kLow, { "proudspire", "프라우드스파이어" })) a_outHouses5[4] = true;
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

    int GetTrackedStatLocked(const std::string& statName)
    {
        auto it = g_state.trackedStats.find(statName);
        return (it != g_state.trackedStats.end()) ? it->second : 0;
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

    // --------------------------------------------------------
    // SKSE Cosave Serialization helpers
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
        std::lock_guard<std::mutex> lock(g_state.mtx);
        g_state.loadedFromCosave = false;
        g_state.chronicle.clear();
        g_state.recordedCompletedQuests.clear();
        g_state.recordedAcceptedQuests.clear();
        g_state.recordedLocations.clear();
        g_state.lastLocation = {};
        g_state.trackedStats.clear();
        g_state.radiantMiscExtraCompletions = 0;
        g_state.dragonsSlainFallback = 0;
        g_state.killedDragonRefs.clear();
        SKSE::log::info("Cosave reverted.");
    }

    void OnSerializationSave(SKSE::SerializationInterface* a_intfc)
    {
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

        SKSE::log::info("Cosave saved: chronicle={}, seenQuests={}, accepted={}, stats={}, radiantExtra={}",
            g_state.chronicle.size(),
            g_state.recordedCompletedQuests.size(),
            g_state.recordedAcceptedQuests.size(),
            g_state.trackedStats.size(),
            g_state.radiantMiscExtraCompletions);
    }

    void OnSerializationLoad(SKSE::SerializationInterface* a_intfc)
    {
        std::lock_guard<std::mutex> lock(g_state.mtx);

        g_state.chronicle.clear();
        g_state.recordedCompletedQuests.clear();
        g_state.recordedAcceptedQuests.clear();
        g_state.recordedLocations.clear();
        g_state.lastLocation = {};
        g_state.trackedStats.clear();
        g_state.radiantMiscExtraCompletions = 0;
        g_state.dragonsSlainFallback = 0;
        g_state.killedDragonRefs.clear();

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
                    g_state.chronicle.reserve(count);
                    for (std::uint32_t i = 0; i < count; ++i) {
                        ChronicleEntry e;
                        if (ReadString(a_intfc, e.kind) &&
                            ReadString(a_intfc, e.gameDate) &&
                            ReadString(a_intfc, e.title) &&
                            ReadString(a_intfc, e.detail) &&
                            ReadString(a_intfc, e.tag)) {
                            g_state.chronicle.push_back(std::move(e));
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordSeenQuests) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        RE::FormID oldId = 0, newId = 0;
                        if (a_intfc->ReadRecordData(&oldId, sizeof(oldId)) && a_intfc->ResolveFormID(oldId, newId)) {
                            g_state.recordedCompletedQuests.insert(newId);
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordAcceptedQuests
