#include "PCH.h"
#include "Paths.h"

#include <cstring>
#include <limits>
#include <type_traits>

namespace
{
    constexpr std::uint32_t kSerializationUniqueID = 0x53414A4CU; // SAJL
    constexpr std::uint32_t kSerializationVersion = 1;
    constexpr std::uint32_t kRecordChronicle = 0x4348524EU;       // CHRN
    constexpr std::uint32_t kRecordSeenQuests = 0x53515354U;      // SQST
    constexpr std::uint32_t kRecordSeenLocations = 0x534C4F43U;   // SLOC
    constexpr std::uint32_t kRecordLastLocation = 0x4C4C4F43U;    // LLOC
    constexpr std::uint32_t kRecordStartedQuests = 0x53545154U;   // STQT
    constexpr std::uint32_t kRecordJourneyStats = 0x4A535454U;    // JSTT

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

    struct DaedricQuestDef
    {
        const char* edid;
        const char* artifactName;
        const char* regionHint;
    };

    constexpr std::array<DaedricQuestDef, 15> kDaedricQuests = {{
        { "DA01", "아주라의 별",         "윈터홀드 남쪽 아주라의 성소" },
        { "DA02", "에보니 갑옷",         "윈드헬름 동쪽 보에시아의 성소" },
        { "DA03", "클라비쿠스 바일의 가면", "팔크리스 성문 앞 길목" },
        { "DA04", "오그마 인피니움",     "윈터홀드 북쪽 빙하 전초기지" },
        { "DA05", "허씬의 유물",         "팔크리스 병영 지하 감옥" },
        { "DA06", "볼렌드렁",           "리프튼 서남쪽 라가쉬버 오크 요새" },
        { "DA07", "메이룬스의 면도날",   "던스타 신화 여명회 박물관" },
        { "DA08", "에보니 블레이드",     "화이트런 여관의 은밀한 소문" },
        { "DA09", "새벽파괴자",         "솔리튜드 서쪽 킬크리쓰 산 성소" },
        { "DA10", "몰라그 발의 철퇴",    "마르카스의 버려진 저택" },
        { "DA11", "나미라의 반지",       "마르카스 언더스톤 망자의 전당" },
        { "DA13", "스펠브레이커",       "카스워스텐 북서쪽 페리아이트 성소" },
        { "DA14", "생귄의 장미",         "여관 구석 술내기 손님" },
        { "DA15", "와바잭",             "솔리튜드 블루 팰리스 펠라기우스 별관" },
        { "DA16", "부패의 해골",         "던스타 여관의 악몽 소문" }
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
        std::string detail;    // "첫 발견", "모험 완료", "모험 수주 · 리버우드 (루칸 발레리우스)"
        std::string tag;       // terrain tag or "accepted"/"completed"/"start"
    };

    struct LastLocationInfo
    {
        std::string name;
        std::string terrainType = "wilds";
        std::string terrainKr = "스카이림의 야외";
        std::string gameDate;
    };

    struct EquippedGearInfo
    {
        std::string rightHand;
        std::string leftHand;
        std::string head;
        std::string body;
        std::string hands;
        std::string feet;
        std::string amulet;
        std::string ring;
    };

    struct CombatStatsInfo
    {
        int attackDamage = 0;
        int armorRating = 0;
        int magicResist = 0;
        int fireResist = 0;
        int frostResist = 0;
        int shockResist = 0;
        int maxHealth = 100;
        int maxMagicka = 100;
        int maxStamina = 100;
    };

    struct BlessingsAndCompanionsInfo
    {
        std::vector<std::string> companions;
        std::string standingStone;
        std::string shrineBlessing;
        std::string wintersunDeity;
        int wintersunFavor = -1;
        bool wintersunInstalled = false;
    };

    struct InteractionContext
    {
        std::string speakerName;
        std::chrono::steady_clock::time_point speakerTime{};
        std::string bookName;
        std::chrono::steady_clock::time_point bookTime{};
        std::string activatedName;
        std::chrono::steady_clock::time_point activatedTime{};
    };

    struct JournalState
    {
        std::mutex mtx;
        bool sessionInitialized = false;
        bool loadedFromCosave = false;
        std::string sessionStamp;

        // Recent player interaction context (8-second safety window for quest acceptance source)
        InteractionContext interaction;

        // Per-session diff tracking
        std::unordered_set<RE::FormID> sessionStartVisibleQuests;
        std::unordered_set<RE::FormID> sessionStartCompletedQuests;
        std::vector<std::string> sessionDiscoveredLocations;
        std::unordered_set<std::string> sessionDiscoveredSet;

        // Persistent per-save chronicle & journey stats (saved into SKSE Cosave)
        std::vector<ChronicleEntry> chronicle;
        std::unordered_set<RE::FormID> recordedStartedQuests;
        std::unordered_set<RE::FormID> recordedCompletedQuests;
        std::unordered_set<std::string> recordedLocations;
        LastLocationInfo lastLocation;
        std::uint32_t dragonsSlainCount = 0;
        std::uint32_t booksReadCount = 0;
    };

    JournalState g_state;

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

    std::string TrimAscii(const std::string& s)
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

    std::string GetFormDisplayName(RE::TESForm* form)
    {
        if (!form) {
            return "";
        }
        if (auto* refr = form->As<RE::TESObjectREFR>()) {
            if (const char* disp = refr->GetDisplayFullName(); disp && disp[0] != '\0') {
                return std::string(disp);
            }
            if (const char* name = refr->GetName(); name && name[0] != '\0') {
                return std::string(name);
            }
            if (auto* base = refr->GetBaseObject()) {
                if (const char* bname = base->GetName(); bname && bname[0] != '\0') {
                    return std::string(bname);
                }
            }
        }
        if (const char* name = form->GetName(); name && name[0] != '\0') {
            return std::string(name);
        }
        return "";
    }

    std::string GetCurrentPlayerLocationName()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            return "스카이림 야외";
        }
        if (auto* loc = player->GetCurrentLocation(); loc && loc->GetName() && loc->GetName()[0] != '\0') {
            return std::string(loc->GetName());
        }
        if (auto* cell = player->GetParentCell(); cell && cell->GetName() && cell->GetName()[0] != '\0') {
            return std::string(cell->GetName());
        }
        return "스카이림 야외";
    }

    std::string GetEntryDisplayNameSafe(RE::InventoryEntryData* entry, RE::TESForm* fallbackForm)
    {
        if (entry) {
            std::string nm;
            [&](auto* e) {
                if constexpr (requires { e->GetDisplayName(); }) {
                    const char* dn = e->GetDisplayName();
                    if (dn && dn[0] != '\0') {
                        nm = dn;
                    }
                }
            }(entry);
            if (!nm.empty()) {
                return nm;
            }
        }
        return GetFormDisplayName(fallbackForm);
    }

    std::string BuildQuestAcceptanceDetailLocked()
    {
        std::string loc = GetCurrentPlayerLocationName();
        auto now = std::chrono::steady_clock::now();
        constexpr auto kWindow = std::chrono::seconds(8);

        // Live check: if DialogueMenu is currently open, refresh speaker right now
        if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME)) {
            if (auto* mtm = RE::MenuTopicManager::GetSingleton()) {
                [&](auto* m) {
                    if constexpr (requires { m->speaker; }) {
                        if (auto sp = m->speaker.get()) {
                            std::string nm = GetFormDisplayName(sp.get());
                            if (!nm.empty()) {
                                g_state.interaction.speakerName = nm;
                                g_state.interaction.speakerTime = now;
                            }
                        }
                    }
                }(mtm);
            }
        }

        // Choose most recent interaction within 8-second safety window
        std::string sourceTag;
        std::chrono::steady_clock::time_point bestTime{};
        bool found = false;

        auto consider = [&](const std::string& name, std::chrono::steady_clock::time_point tp, const char* prefix) {
            if (name.empty() || tp == std::chrono::steady_clock::time_point{}) {
                return;
            }
            if (now >= tp && (now - tp) <= kWindow) {
                if (!found || tp > bestTime) {
                    bestTime = tp;
                    found = true;
                    if (prefix && prefix[0] != '\0') {
                        sourceTag = std::string(prefix) + ": " + name;
                    } else {
                        sourceTag = name;
                    }
                }
            }
        };

        consider(g_state.interaction.speakerName, g_state.interaction.speakerTime, "");
        consider(g_state.interaction.bookName, g_state.interaction.bookTime, "독서");
        consider(g_state.interaction.activatedName, g_state.interaction.activatedTime, "");

        if (found && !sourceTag.empty()) {
            return "모험 수주 · " + loc + " (" + sourceTag + ")";
        }
        return "모험 수주 · " + loc;
    }

    int EstimateWeaponDamage(RE::PlayerCharacter* player, RE::TESObjectWEAP* weap)
    {
        if (!player || !weap) {
            return 0;
        }
        double baseDmg = static_cast<double>(weap->GetAttackDamage());
        if (baseDmg <= 0.0) {
            return 0;
        }

        auto* avOwner = player->AsActorValueOwner();
        double skillVal = 15.0;
        if (avOwner) {
            bool isBowOrCrossbow = false;
            bool isTwoHanded = false;
            [&](auto* w) {
                if constexpr (requires { w->IsBow(); w->IsCrossbow(); }) {
                    isBowOrCrossbow = w->IsBow() || w->IsCrossbow();
                }
                if constexpr (requires { w->IsTwoHandedAxe(); w->IsTwoHandedSword(); }) {
                    isTwoHanded = w->IsTwoHandedAxe() || w->IsTwoHandedSword();
                }
            }(weap);

            if (isBowOrCrossbow) {
                skillVal = avOwner->GetActorValue(RE::ActorValue::kArchery);
            } else if (isTwoHanded) {
                skillVal = avOwner->GetActorValue(RE::ActorValue::kTwoHanded);
            } else {
                skillVal = avOwner->GetActorValue(RE::ActorValue::kOneHanded);
            }
        }

        double scaled = baseDmg * (1.0 + std::max(0.0, skillVal) * 0.005);
        return static_cast<int>(std::lround(scaled));
    }

    void CollectEquipmentAndCombatStats(
        RE::PlayerCharacter* player,
        EquippedGearInfo& outGear,
        CombatStatsInfo& outStats)
    {
        if (!player) {
            return;
        }

        auto* avOwner = player->AsActorValueOwner();
        if (avOwner) {
            auto getMaxAV = [&](RE::ActorValue av) -> int {
                double val = avOwner->GetBaseActorValue(av);
                [&](auto* owner) {
                    if constexpr (requires { owner->GetPermanentActorValue(av); }) {
                        val = owner->GetPermanentActorValue(av);
                    }
                }(avOwner);
                double cur = avOwner->GetActorValue(av);
                if (cur > val) {
                    val = cur;
                }
                return static_cast<int>(std::lround(val));
            };

            outStats.maxHealth   = getMaxAV(RE::ActorValue::kHealth);
            outStats.maxMagicka  = getMaxAV(RE::ActorValue::kMagicka);
            outStats.maxStamina  = getMaxAV(RE::ActorValue::kStamina);
            outStats.armorRating = static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kDamageResist)));
            outStats.magicResist = static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistMagic)));
            outStats.fireResist  = static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistFire)));
            outStats.frostResist = static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistFrost)));
            outStats.shockResist = static_cast<int>(std::lround(avOwner->GetActorValue(RE::ActorValue::kResistShock)));
        }

        int rightDmg = 0;
        int leftDmg = 0;

        auto inspectHand = [&](bool isLeft, std::string& outName, int& outDmg) {
            RE::InventoryEntryData* entry = nullptr;
            [&](auto* p) {
                if constexpr (requires { p->GetEquippedEntryData(isLeft); }) {
                    entry = p->GetEquippedEntryData(isLeft);
                }
            }(player);

            RE::TESForm* eqObj = player->GetEquippedObject(isLeft);
            if (entry) {
                outName = GetEntryDisplayNameSafe(entry, eqObj);
                if (auto* bound = entry->GetObject()) {
                    if (auto* weap = bound->As<RE::TESObjectWEAP>()) {
                        outDmg = EstimateWeaponDamage(player, weap);
                    }
                }
            } else if (eqObj) {
                outName = GetFormDisplayName(eqObj);
                if (auto* weap = eqObj->As<RE::TESObjectWEAP>()) {
                    outDmg = EstimateWeaponDamage(player, weap);
                }
            }
        };

        inspectHand(false, outGear.rightHand, rightDmg);
        inspectHand(true, outGear.leftHand, leftDmg);
        outStats.attackDamage = (rightDmg > 0) ? rightDmg : leftDmg;

        [&](auto* p) {
            if constexpr (requires { p->GetInventory(); }) {
                auto inv = p->GetInventory();
                for (const auto& [obj, pair] : inv) {
                    const auto& entryPtr = pair.second;
                    if (!obj || !entryPtr) {
                        continue;
                    }
                    bool worn = false;
                    [&](auto* e) {
                        if constexpr (requires { e->IsWorn(); }) {
                            worn = e->IsWorn();
                        }
                    }(entryPtr.get());
                    if (!worn) {
                        continue;
                    }

                    auto* armor = obj->As<RE::TESObjectARMO>();
                    if (!armor) {
                        continue;
                    }

                    std::string dispName = GetEntryDisplayNameSafe(entryPtr.get(), armor);
                    if (dispName.empty()) {
                        continue;
                    }

                    using Slot = RE::BGSBipedObjectForm::BipedObjectSlot;
                    if (armor->HasPartOf(Slot::kBody) && outGear.body.empty()) {
                        outGear.body = dispName;
                    }
                    if ((armor->HasPartOf(Slot::kHead) || armor->HasPartOf(Slot::kHair) || armor->HasPartOf(Slot::kCirclet)) && outGear.head.empty()) {
                        outGear.head = dispName;
                    }
                    if (armor->HasPartOf(Slot::kHands) && outGear.hands.empty()) {
                        outGear.hands = dispName;
                    }
                    if (armor->HasPartOf(Slot::kFeet) && outGear.feet.empty()) {
                        outGear.feet = dispName;
                    }
                    if (armor->HasPartOf(Slot::kAmulet) && outGear.amulet.empty()) {
                        outGear.amulet = dispName;
                    }
                    if (armor->HasPartOf(Slot::kRing) && outGear.ring.empty()) {
                        outGear.ring = dispName;
                    }
                    if (armor->HasPartOf(Slot::kShield) && outGear.leftHand.empty()) {
                        outGear.leftHand = dispName;
                    }
                }
            }
        }(player);
    }

    void CollectBlessingsAndCompanions(
        RE::PlayerCharacter* player,
        RE::TESDataHandler* dataHandler,
        BlessingsAndCompanionsInfo& out)
    {
        if (!player) {
            return;
        }

        // 1. Active Companions (Player Teammates)
        std::unordered_set<std::string> seenComp;
        if (auto* procLists = RE::ProcessLists::GetSingleton()) {
            auto scanHandles = [&](const auto& handles) {
                for (const auto& handle : handles) {
                    if (out.companions.size() >= 6) {
                        break;
                    }
                    auto actorPtr = handle.get();
                    auto* actor = actorPtr.get();
                    if (!actor || actor == player) {
                        continue;
                    }
                    bool dead = false;
                    bool teammate = false;
                    [&](auto* a) {
                        if constexpr (requires { a->IsDead(); }) {
                            dead = a->IsDead();
                        }
                        if constexpr (requires { a->IsPlayerTeammate(); }) {
                            teammate = a->IsPlayerTeammate();
                        }
                    }(actor);
                    if (!dead && teammate) {
                        std::string nm = GetFormDisplayName(actor);
                        if (!nm.empty() && seenComp.insert(nm).second) {
                            out.companions.push_back(std::move(nm));
                        }
                    }
                }
            };

            [&](auto* pl) {
                if constexpr (requires { pl->highActorHandles; }) {
                    scanHandles(pl->highActorHandles);
                }
                if constexpr (requires { pl->middleHighActorHandles; }) {
                    scanHandles(pl->middleHighActorHandles);
                }
            }(procLists);
        }

        // 2. Check Wintersun mod installation & favor global
        if (dataHandler) {
            for (auto* glob : dataHandler->GetFormArray<RE::TESGlobal>()) {
                if (!glob) {
                    continue;
                }
                std::string srcLow = ToLowerAscii(GetSourceFileName(glob));
                if (srcLow.find("wintersun") == std::string::npos) {
                    continue;
                }
                out.wintersunInstalled = true;
                const char* edidRaw = glob->GetFormEditorID();
                if (!edidRaw || edidRaw[0] == '\0') {
                    continue;
                }
                std::string edidLow = ToLowerAscii(edidRaw);
                if (edidLow == "wsn_favor_global" ||
                    (edidLow.find("wsn_") == 0 && edidLow.find("favor") != std::string::npos &&
                     !ContainsAny(edidLow, { "cap", "mult", "rate", "drain", "gain", "max", "min", "threshold", "decay" }))) {
                    int fv = static_cast<int>(std::lround(glob->value));
                    if (fv >= 0 && fv <= 500) {
                        out.wintersunFavor = fv;
                    }
                }
            }
        }

        // 3. Active Magic Effects -> Standing Stone, Shrine Blessing, Wintersun Deity
        [&](auto* p) {
            if constexpr (requires { p->AsMagicTarget(); }) {
                auto* mt = p->AsMagicTarget();
                if (!mt) {
                    return;
                }
                if constexpr (requires { mt->GetActiveEffectList(); }) {
                    auto* effects = mt->GetActiveEffectList();
                    if (!effects) {
                        return;
                    }
                    for (auto* ae : *effects) {
                        if (!ae) {
                            continue;
                        }
                        bool inactive = false;
                        [&](auto* eff) {
                            if constexpr (requires { eff->flags.any(RE::ActiveEffect::Flag::kInactive); }) {
                                inactive = eff->flags.any(RE::ActiveEffect::Flag::kInactive);
                            }
                        }(ae);
                        if (inactive) {
                            continue;
                        }

                        RE::MagicItem* spell = ae->spell;
                        if (!spell) {
                            continue;
                        }
                        std::string spName = GetFormDisplayName(spell);
                        if (spName.empty()) {
                            continue;
                        }
                        std::string spNameLow = ToLowerAscii(spName);
                        std::string srcLow = ToLowerAscii(GetSourceFileName(spell));
                        const char* edidRaw = spell->GetFormEditorID();
                        std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";

                        // Wintersun Deity detection
                        if (srcLow.find("wintersun") != std::string::npos) {
                            out.wintersunInstalled = true;
                            if (out.wintersunDeity.empty() &&
                                (ContainsAny(edidLow, { "boon", "follower", "devotee", "tenet", "deity", "wsn_ab_" }) ||
                                 ContainsAny(spNameLow, { "follower of", "devotee of", "추종자", "신도", "신앙", "계율" }))) {
                                if (!ContainsAny(edidLow, { "shrine", "altar", "blessing", "pray" }) &&
                                    spNameLow.find("축복") == std::string::npos &&
                                    spNameLow.find("blessing") == std::string::npos) {
                                    out.wintersunDeity = spName;
                                }
                            }
                        }

                        // Standing Stone detection
                        if (out.standingStone.empty() && srcLow.find("wintersun") == std::string::npos) {
                            bool isStone = (edidLow.rfind("doom", 0) == 0 || edidLow.find("abdoom") != std::string::npos ||
                                            srcLow.find("andromeda") != std::string::npos ||
                                            srcLow.find("mundus") != std::string::npos ||
                                            srcLow.find("evenstar") != std::string::npos ||
                                            ContainsAny(spNameLow, { "선돌", "별자리", " standing stone", "stone" }));
                            if (isStone && !ContainsAny(edidLow, { "debuff", "cooldown", "tracker" })) {
                                out.standingStone = spName;
                            }
                        }

                        // Shrine Blessing detection
                        if (out.shrineBlessing.empty()) {
                            bool isBlessing = ContainsAny(edidLow, { "blessing", "altar", "shrine" }) ||
                                              ContainsAny(spNameLow, { "축복", "blessing of" });
                            if (isBlessing && spName != out.wintersunDeity) {
                                out.shrineBlessing = spName;
                            }
                        }
                    }
                }
            }
        }(player);
    }

    int GetPlayerGoldSafe(RE::PlayerCharacter* player)
    {
        if (!player) {
            return 0;
        }
        int gold = 0;
        [&](auto* p) {
            if constexpr (requires { p->GetGoldAmount(); }) {
                gold = p->GetGoldAmount();
            }
        }(player);
        return std::max(0, gold);
    }

    int CountDiscoveredMapMarkersSafe(RE::PlayerCharacter* player)
    {
        int count = 0;
        if (!player) {
            return 0;
        }
        [&](auto* p) {
            if constexpr (requires { p->currentMapMarkers; }) {
                for (const auto& handle : p->currentMapMarkers) {
                    if (auto refPtr = handle.get()) {
                        if (auto* extra = refPtr->extraList.GetByType<RE::ExtraMapMarker>()) {
                            if (extra->mapData) {
                                bool canTravel = false;
                                [&](auto* md) {
                                    if constexpr (requires { md->flags.any(RE::MapMarkerData::Flag::kCanTravelTo); }) {
                                        canTravel = md->flags.any(RE::MapMarkerData::Flag::kCanTravelTo);
                                    }
                                }(extra->mapData);
                                if (canTravel) {
                                    ++count;
                                }
                            }
                        }
                    }
                }
            }
        }(player);
        return count;
    }

    std::string ResolveAliasTagValue(RE::TESQuest* quest, const std::string& rawAliasName)
    {
        std::string aliasName = TrimAscii(rawAliasName);
        if (!quest || aliasName.empty()) {
            return "대상";
        }

        std::string targetLow = ToLowerAscii(aliasName);
        RE::BGSBaseAlias* matchedAlias = nullptr;
        std::uint32_t matchedAliasID = (std::numeric_limits<std::uint32_t>::max)();

        [&](auto* q) {
            if constexpr (requires { q->aliases; }) {
                for (auto* alias : q->aliases) {
                    if (!alias) {
                        continue;
                    }
                    const char* an = alias->aliasName.c_str();
                    if (an && an[0] != '\0' && ToLowerAscii(an) == targetLow) {
                        matchedAlias = alias;
                        matchedAliasID = alias->aliasID;
                        break;
                    }
                }
            }
        }(quest);

        std::string resolved;

        if (matchedAliasID != (std::numeric_limits<std::uint32_t>::max)()) {
            [&](auto* q) {
                if constexpr (requires { q->instanceData; }) {
                    auto tryInstance = [&](auto* inst) {
                        if (!inst || !resolved.empty()) {
                            return;
                        }
                        if constexpr (requires { inst->stringData; }) {
                            for (const auto& sd : inst->stringData) {
                                if constexpr (requires { sd.aliasID; sd.fullNameFormID; }) {
                                    if (sd.aliasID == matchedAliasID && sd.fullNameFormID != 0) {
                                        if (auto* form = RE::TESForm::LookupByID(sd.fullNameFormID)) {
                                            std::string nm = GetFormDisplayName(form);
                                            if (!nm.empty()) {
                                                resolved = std::move(nm);
                                                return;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    };

                    if constexpr (requires { q->currentInstanceID; }) {
                        for (std::size_t i = q->instanceData.size(); i-- > 0;) {
                            auto* inst = q->instanceData[i];
                            if (inst) {
                                if constexpr (requires { inst->id; }) {
                                    if (inst->id == q->currentInstanceID) {
                                        tryInstance(inst);
                                        if (!resolved.empty()) {
                                            return;
                                        }
                                    }
                                }
                            }
                        }
                    }

                    for (std::size_t i = q->instanceData.size(); i-- > 0;) {
                        tryInstance(q->instanceData[i]);
                        if (!resolved.empty()) {
                            return;
                        }
                    }
                }
            }(quest);
        }

        if (resolved.empty() && matchedAlias) {
            auto extractNameFromPtr = [](auto&& ptr) -> std::string {
                if (!ptr) {
                    return "";
                }
                if constexpr (std::is_pointer_v<std::decay_t<decltype(ptr)>>) {
                    return GetFormDisplayName(ptr);
                } else if constexpr (requires { ptr.get(); }) {
                    return GetFormDisplayName(ptr.get());
                } else {
                    return "";
                }
            };

            [&](auto* a) {
                if constexpr (requires { a->QType(); }) {
                    const char* qt = a->QType().c_str();
                    if (qt && std::strcmp(qt, "Ref") == 0) {
                        auto* refAlias = static_cast<RE::BGSRefAlias*>(a);
                        [&](auto* ra) {
                            if constexpr (requires { ra->GetReference(); }) {
                                resolved = extractNameFromPtr(ra->GetReference());
                            }
                        }(refAlias);
                    } else if (qt && std::strcmp(qt, "Loc") == 0) {
                        auto* locAlias = static_cast<RE::BGSLocAlias*>(a);
                        [&](auto* la) {
                            if constexpr (requires { la->GetLocation(); }) {
                                resolved = extractNameFromPtr(la->GetLocation());
                            }
                        }(locAlias);
                    }
                }
            }(matchedAlias);
        }

        if (resolved.empty() && matchedAliasID != (std::numeric_limits<std::uint32_t>::max)()) {
            [&](auto* q) {
                if constexpr (requires { q->refAliasMap.find(matchedAliasID); }) {
                    auto it = q->refAliasMap.find(matchedAliasID);
                    if (it != q->refAliasMap.end()) {
                        if constexpr (requires { it->second.get().get(); }) {
                            if (auto ptr = it->second.get()) {
                                resolved = GetFormDisplayName(ptr.get());
                            }
                        }
                    }
                }
            }(quest);
        }

        if (resolved.empty() && matchedAliasID != (std::numeric_limits<std::uint32_t>::max)()) {
            [&](auto* q) {
                if constexpr (requires { q->locAliasMap.find(matchedAliasID); }) {
                    auto it = q->locAliasMap.find(matchedAliasID);
                    if (it != q->locAliasMap.end() && it->second) {
                        resolved = GetFormDisplayName(it->second);
                    }
                }
            }(quest);
        }

        if (resolved.empty()) {
            if (auto* form = RE::TESForm::LookupByEditorID(aliasName)) {
                resolved = GetFormDisplayName(form);
            }
        }

        if (!resolved.empty()) {
            return resolved;
        }

        if (ContainsAny(targetLow, { "hold", "loc", "city", "town", "village", "dungeon", "cave", "ruin", "fort", "camp", "place", "inn", "tavern", "area", "region", "dest" })) {
            return "해당 지역";
        }
        if (ContainsAny(targetLow, { "item", "book", "note", "letter", "weapon", "armor", "artifact", "relic", "gem", "ring", "amulet", "key", "package", "delivery" })) {
            return "목표 물품";
        }
        return "대상";
    }

    std::string ResolveGlobalTagValue(RE::TESQuest* quest, const std::string& rawGlobalName)
    {
        std::string globName = TrimAscii(rawGlobalName);
        if (globName.empty()) {
            return "";
        }

        std::string globLow = ToLowerAscii(globName);
        bool found = false;
        float foundVal = 0.0f;

        if (quest) {
            [&](auto* q) {
                if constexpr (requires { q->instanceData; }) {
                    for (std::size_t i = q->instanceData.size(); i-- > 0;) {
                        auto* inst = q->instanceData[i];
                        if (!inst) {
                            continue;
                        }
                        if constexpr (requires { inst->valueData; }) {
                            for (const auto& vd : inst->valueData) {
                                if constexpr (requires { vd.global; vd.value; }) {
                                    if (vd.global) {
                                        const char* edid = vd.global->GetFormEditorID();
                                        if (edid && ToLowerAscii(edid) == globLow) {
                                            foundVal = vd.value;
                                            found = true;
                                            return;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }(quest);
        }

        if (!found) {
            if (auto* glob = RE::TESForm::LookupByEditorID<RE::TESGlobal>(globName)) {
                foundVal = glob->value;
                found = true;
            }
        }

        if (found) {
            return std::to_string(static_cast<long long>(std::lround(foundVal)));
        }
        return "";
    }

    std::string ResolveObjectiveText(RE::TESQuest* quest, const std::string& rawText)
    {
        if (rawText.find('<') == std::string::npos) {
            return rawText;
        }

        std::string out;
        out.reserve(rawText.size() + 32);

        std::size_t pos = 0;
        while (pos < rawText.size()) {
            std::size_t open = rawText.find('<', pos);
            if (open == std::string::npos) {
                out.append(rawText, pos, rawText.size() - pos);
                break;
            }

            out.append(rawText, pos, open - pos);
            std::size_t close = rawText.find('>', open + 1);
            if (close == std::string::npos) {
                out.append(rawText, open, rawText.size() - open);
                break;
            }

            std::string tag = rawText.substr(open + 1, close - open - 1);
            std::size_t eq = tag.find('=');
            bool replaced = false;

            if (eq != std::string::npos) {
                std::string prefixLow = ToLowerAscii(TrimAscii(tag.substr(0, eq)));
                std::string arg = TrimAscii(tag.substr(eq + 1));

                if (prefixLow == "alias" || prefixLow.rfind("alias.", 0) == 0) {
                    out += ResolveAliasTagValue(quest, arg);
                    replaced = true;
                } else if (prefixLow == "global" || prefixLow.rfind("global.", 0) == 0) {
                    out += ResolveGlobalTagValue(quest, arg);
                    replaced = true;
                }
            }

            if (!replaced) {
                std::string tagLow = ToLowerAscii(TrimAscii(tag));
                if (tagLow.rfind("font", 0) == 0 || tagLow == "/font" || tagLow == "br" || tagLow == "br/") {
                    out += " ";
                } else {
                    out.append(rawText, open, close - open + 1);
                }
            }

            pos = close + 1;
        }

        return TrimAscii(out);
    }

    std::pair<std::string, std::string> ClassifyMarkerType(std::uint16_t rawType)
    {
        switch (rawType) {
        case 1:  // City
        case 35: case 36: case 37: case 38: case 39: case 40:
        case 41: case 42: case 43: case 44: case 45: case 46:
        case 47: case 48: case 49: case 50: case 51: case 52:
            return { "city", "웅장한 대도시와 성채" };
        case 2:  // Town
        case 3:  // Settlement
        case 13: // Farm
        case 14: // WoodMill
        case 19: // WheatMill
        case 21: // Stable
        case 30: // Shack
        case 33: // Docks
            return { "town", "평화로운 마을과 정착지" };
        case 8:  // DwemerRuin
            return { "dwemer", "신비로운 드워프 유적" };
        case 7:  // NordicRuins
        case 31: // NordicTower
        case 32: // NordicDwelling
            return { "nordic", "고대 노드의 무덤과 유적" };
        case 4:  // Cave
        case 15: // Mine
            return { "cave", "어둠이 감도는 동굴과 광산" };
        case 6:  // Fort
        case 22: // ImperialTower
        case 28: // OrcStronghold
            return { "fort", "낡은 요새와 성채" };
        case 12: // DragonLair
            return { "dragon", "고대 용의 둥지" };
        case 5:  // Camp
        case 16: // ImperialCamp
        case 17: // StormcloakCamp
        case 29: // GiantCamp
            return { "camp", "야영지와 거점" };
        case 18: // Doomstone
        case 25: // Altar
        case 34: // Shrine
            return { "shrine", "고대 선돌과 성소" };
        case 9:  // Shipwreck
        case 27: // Lighthouse
            return { "coast", "차가운 해안과 난파선" };
        case 10: // Grove
        case 23: // Clearing
            return { "forest", "깊은 숲과 신성한 숲터" };
        case 24: // Pass
        case 26: // Rock
        case 11: // Landmark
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
        auto qtype = quest->GetType();
        if (qtype == QType::kMainQuest || qtype == QType::kDLC02_Dragonborn || qtype == QType::kDLC01_Vampire) {
            return AdventureCategory::Main;
        }
        if (qtype == QType::kDaedric) {
            return AdventureCategory::Daedric;
        }

        // Group Dawnguard / major expansion main-story mods under '운명의 서사' (Main)
        std::string srcLow = ToLowerAscii(GetSourceFileName(quest));
        if (srcLow == "dawnguard.esm" ||
            ContainsAny(srcLow, { "vigilant", "unslaad", "glenmoril", "beyondreach", "wyrmstooth", "falskaar", "sirenroot", "wheels of lull" })) {
            if (qtype != QType::kMiscellaneous && qtype != QType::kNone) {
                return AdventureCategory::Main;
            }
        }

        if (qtype == QType::kMiscellaneous || qtype == QType::kNone) {
            return AdventureCategory::Misc;
        }
        return AdventureCategory::Side;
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
        std::string rawStr = (rawName && rawName[0] != '\0') ? std::string(rawName) : "";
        std::string rawLow = ToLowerAscii(rawStr);

        const char* edidRaw = fac->GetFormEditorID();
        std::string edidLow = (edidRaw && edidRaw[0] != '\0') ? ToLowerAscii(edidRaw) : "";

        if (rawLow == "hsorank" || rawLow.find("hsorank") != std::string::npos ||
            edidLow == "hsorank" || edidLow.find("hsorank") != std::string::npos ||
            edidLow.find("hso_rank") != std::string::npos) {
            return "모험가 길드";
        }

        if (!rawStr.empty()) {
            return rawStr;
        }

        if (edidLow.empty()) {
            return "";
        }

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
        g_state.recordedStartedQuests.clear();
        g_state.recordedCompletedQuests.clear();
        g_state.recordedLocations.clear();
        g_state.lastLocation = {};
        g_state.dragonsSlainCount = 0;
        g_state.booksReadCount = 0;
        g_state.interaction = {};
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

        if (a_intfc->OpenRecord(kRecordStartedQuests, kSerializationVersion)) {
            std::uint32_t count = static_cast<std::uint32_t>(g_state.recordedStartedQuests.size());
            a_intfc->WriteRecordData(&count, sizeof(count));
            for (RE::FormID id : g_state.recordedStartedQuests) {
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

        if (a_intfc->OpenRecord(kRecordJourneyStats, kSerializationVersion)) {
            a_intfc->WriteRecordData(&g_state.dragonsSlainCount, sizeof(g_state.dragonsSlainCount));
            a_intfc->WriteRecordData(&g_state.booksReadCount, sizeof(g_state.booksReadCount));
        }

        SKSE::log::info("Cosave saved: chronicle={}, startedQ={}, completedQ={}, locs={}, dragons={}",
            g_state.chronicle.size(),
            g_state.recordedStartedQuests.size(),
            g_state.recordedCompletedQuests.size(),
            g_state.recordedLocations.size(),
            g_state.dragonsSlainCount);
    }

    void OnSerializationLoad(SKSE::SerializationInterface* a_intfc)
    {
        std::lock_guard<std::mutex> lock(g_state.mtx);

        g_state.chronicle.clear();
        g_state.recordedStartedQuests.clear();
        g_state.recordedCompletedQuests.clear();
        g_state.recordedLocations.clear();
        g_state.lastLocation = {};
        g_state.dragonsSlainCount = 0;
        g_state.booksReadCount = 0;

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
                        RE::FormID oldId = 0;
                        RE::FormID newId = 0;
                        if (a_intfc->ReadRecordData(&oldId, sizeof(oldId))) {
                            if (a_intfc->ResolveFormID(oldId, newId)) {
                                g_state.recordedCompletedQuests.insert(newId);
                            }
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordStartedQuests) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        RE::FormID oldId = 0;
                        RE::FormID newId = 0;
                        if (a_intfc->ReadRecordData(&oldId, sizeof(oldId))) {
                            if (a_intfc->ResolveFormID(oldId, newId)) {
                                g_state.recordedStartedQuests.insert(newId);
                            }
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordSeenLocations) {
                std::uint32_t count = 0;
                if (a_intfc->ReadRecordData(&count, sizeof(count)) && count < 100000) {
                    for (std::uint32_t i = 0; i < count; ++i) {
                        std::string loc;
                        if (ReadString(a_intfc, loc)) {
                            g_state.recordedLocations.insert(std::move(loc));
                        }
                    }
                    anyLoaded = true;
                }
            } else if (type == kRecordLastLocation) {
                ReadString(a_intfc, g_state.lastLocation.name);
                ReadString(a_intfc, g_state.lastLocation.terrainType);
                ReadString(a_intfc, g_state.lastLocation.terrainKr);
                ReadString(a_intfc, g_state.lastLocation.gameDate);
                anyLoaded = true;
            } else if (type == kRecordJourneyStats) {
                a_intfc->ReadRecordData(&g_state.dragonsSlainCount, sizeof(g_state.dragonsSlainCount));
                a_intfc->ReadRecordData(&g_state.booksReadCount, sizeof(g_state.booksReadCount));
                anyLoaded = true;
            }
        }

        g_state.loadedFromCosave = anyLoaded;
        SKSE::log::info("Cosave loaded: anyLoaded={}, chronicleEntries={}, dragons={}",
            anyLoaded, g_state.chronicle.size(), g_state.dragonsSlainCount);
    }

    // --------------------------------------------------------
    // Session init & real-time event listeners
    // --------------------------------------------------------
    void CaptureSessionStart(bool isNewGame)
    {
        std::lock_guard<std::mutex> lock(g_state.mtx);

        g_state.sessionInitialized = true;
        g_state.sessionStamp = GetCurrentRealTimestamp("%Y-%m-%d_%H%M");
        g_state.sessionStartVisibleQuests.clear();
        g_state.sessionStartCompletedQuests.clear();
        g_state.sessionDiscoveredLocations.clear();
        g_state.sessionDiscoveredSet.clear();
        g_state.interaction = {};

        auto* dataHandler = RE::TESDataHandler::GetSingleton();
        int preExistingCompleted = 0;

        if (dataHandler) {
            bool seedStarted = (!g_state.loadedFromCosave || g_state.recordedStartedQuests.empty());
            for (auto* quest : dataHandler->GetFormArray<RE::TESQuest>()) {
                if (!quest) {
                    continue;
                }
                bool visibleActive = IsJournalVisibleActive(quest);
                bool realCompleted = IsRealCompletedQuest(quest);
                if (visibleActive || realCompleted) {
                    g_state.sessionStartVisibleQuests.insert(quest->GetFormID());
                    if (seedStarted) {
                        g_state.recordedStartedQuests.insert(quest->GetFormID());
                    }
                }
                if (realCompleted) {
                    g_state.sessionStartCompletedQuests.insert(quest->GetFormID());
                    ++preExistingCompleted;
                    if (!g_state.loadedFromCosave) {
                        g_state.recordedCompletedQuests.insert(quest->GetFormID());
                    }
                }
            }
        }

        if (isNewGame || !g_state.loadedFromCosave) {
            if (g_state.chronicle.empty()) {
                std::string dateStr = GetInGameDateString();
                ChronicleEntry startEntry;
                startEntry.kind = "milestone";
                startEntry.gameDate = dateStr;
                if (isNewGame) {
                    startEntry.title = "스카이림 모험 일기장 첫 페이지";
                    startEntry.detail = "새로운 여정의 시작";
                } else {
                    startEntry.title = "모험 일기장 기록 시작";
                    startEntry.detail = "이전 완료 모험 " + std::to_string(preExistingCompleted) + "건 이후부터 기록";
                }
                startEntry.tag = "start";
                g_state.chronicle.push_back(std::move(startEntry));
            }
        }

        SKSE::log::info("Session start captured: newGame={}, cosaveLoaded={}, chronicle={}",
            isNewGame, g_state.loadedFromCosave, g_state.chronicle.size());
    }

    void SyncQuestChronicleLocked()
    {
        auto* dataHandler = RE::TESDataHandler::GetSingleton();
        if (!dataHandler) {
            return;
        }
        std::string dateStr = GetInGameDateString();
        std::string curLoc = GetCurrentPlayerLocationName();

        for (auto* quest : dataHandler->GetFormArray<RE::TESQuest>()) {
            if (!quest) {
                continue;
            }
            RE::FormID fid = quest->GetFormID();

            // Newly accepted visible quests missed by stage listener
            if (IsJournalVisibleActive(quest)) {
                if (g_state.recordedStartedQuests.insert(fid).second) {
                    ChronicleEntry entry;
                    entry.kind = "adventure";
                    entry.gameDate = dateStr;
                    entry.title = quest->GetName();
                    entry.detail = "모험 수주 · " + curLoc;
                    entry.tag = "accepted";
                    g_state.chronicle.push_back(std::move(entry));
                    SKSE::log::info("Chronicle synced accepted quest: {}", quest->GetName());
                }
            }

            // Newly completed quests missed by stage listener
            if (IsRealCompletedQuest(quest)) {
                g_state.recordedStartedQuests.insert(fid);
                if (g_state.recordedCompletedQuests.insert(fid).second) {
                    ChronicleEntry entry;
                    entry.kind = "adventure";
                    entry.gameDate = dateStr;
                    entry.title = quest->GetName();
                    entry.detail = "모험 완료";
                    entry.tag = "completed";
                    g_state.chronicle.push_back(std::move(entry));
                    SKSE::log::info("Chronicle synced completed quest: {}", quest->GetName());
                }
            }
        }
    }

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
                        g_state.chronicle.push_back(std::move(entry));
                        SKSE::log::info("Chronicle added location: {} (type={})", nameStr, terrainType);
                    }
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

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
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }
            auto* quest = RE::TESForm::LookupByID<RE::TESQuest>(a_event->formID);
            if (!quest) {
                return RE::BSEventNotifyControl::kContinue;
            }

            std::string dateStr = GetInGameDateString();
            std::lock_guard<std::mutex> lock(g_state.mtx);
            RE::FormID fid = quest->GetFormID();

            // 1. Newly accepted quest (with 8-second source attribution safety guard)
            if (IsJournalVisibleActive(quest)) {
                if (g_state.recordedStartedQuests.insert(fid).second) {
                    ChronicleEntry entry;
                    entry.kind = "adventure";
                    entry.gameDate = dateStr;
                    entry.title = quest->GetName();
                    entry.detail = BuildQuestAcceptanceDetailLocked();
                    entry.tag = "accepted";
                    g_state.chronicle.push_back(std::move(entry));
                    SKSE::log::info("QuestStageListener recorded acceptance: {} -> {}", quest->GetName(), g_state.chronicle.back().detail);
                }
            }

            // 2. Newly completed quest (unified '모험 완료')
            if (IsRealCompletedQuest(quest)) {
                g_state.recordedStartedQuests.insert(fid);
                if (g_state.recordedCompletedQuests.insert(fid).second) {
                    ChronicleEntry entry;
                    entry.kind = "adventure";
                    entry.gameDate = dateStr;
                    entry.title = quest->GetName();
                    entry.detail = "모험 완료";
                    entry.tag = "completed";
                    g_state.chronicle.push_back(std::move(entry));
                    SKSE::log::info("QuestStageListener recorded completion: {}", quest->GetName());
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class MenuContextListener : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
    {
    public:
        static MenuContextListener* GetSingleton()
        {
            static MenuContextListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* a_event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }
            auto now = std::chrono::steady_clock::now();

            if (a_event->menuName == RE::DialogueMenu::MENU_NAME) {
                if (auto* mtm = RE::MenuTopicManager::GetSingleton()) {
                    std::string nm;
                    [&](auto* m) {
                        if constexpr (requires { m->speaker; }) {
                            if (auto sp = m->speaker.get()) {
                                nm = GetFormDisplayName(sp.get());
                            }
                        }
                    }(mtm);
                    if (!nm.empty()) {
                        std::lock_guard<std::mutex> lock(g_state.mtx);
                        g_state.interaction.speakerName = std::move(nm);
                        g_state.interaction.speakerTime = now;
                    }
                }
            } else if (a_event->menuName == RE::BookMenu::MENU_NAME) {
                std::string bname;
                [&]() {
                    if constexpr (requires { RE::BookMenu::GetTargetForm(); }) {
                        if (auto* form = RE::BookMenu::GetTargetForm()) {
                            bname = GetFormDisplayName(form);
                        }
                    }
                }();
                if (!bname.empty()) {
                    std::lock_guard<std::mutex> lock(g_state.mtx);
                    g_state.interaction.bookName = std::move(bname);
                    g_state.interaction.bookTime = now;
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class ActivateContextListener : public RE::BSTEventSink<RE::TESActivateEvent>
    {
    public:
        static ActivateContextListener* GetSingleton()
        {
            static ActivateContextListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESActivateEvent* a_event,
            RE::BSTEventSource<RE::TESActivateEvent>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || a_event->actionRef.get() != player) {
                return RE::BSEventNotifyControl::kContinue;
            }
            if (auto* target = a_event->objectActivated.get()) {
                std::string nm = GetFormDisplayName(target);
                if (!nm.empty()) {
                    std::lock_guard<std::mutex> lock(g_state.mtx);
                    g_state.interaction.activatedName = std::move(nm);
                    g_state.interaction.activatedTime = std::chrono::steady_clock::now();
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class BooksReadListener : public RE::BSTEventSink<RE::BooksRead::Event>
    {
    public:
        static BooksReadListener* GetSingleton()
        {
            static BooksReadListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::BooksRead::Event* a_event,
            RE::BSTEventSource<RE::BooksRead::Event>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }
            std::string bname;
            [&](auto* ev) {
                if constexpr (requires { ev->book; }) {
                    if (ev->book) {
                        bname = GetFormDisplayName(ev->book);
                    }
                }
            }(a_event);

            std::lock_guard<std::mutex> lock(g_state.mtx);
            g_state.booksReadCount++;
            if (!bname.empty()) {
                g_state.interaction.bookName = std::move(bname);
                g_state.interaction.bookTime = std::chrono::steady_clock::now();
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class DragonSoulsListener : public RE::BSTEventSink<RE::DragonSoulsGained::Event>
    {
    public:
        static DragonSoulsListener* GetSingleton()
        {
            static DragonSoulsListener singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::DragonSoulsGained::Event* a_event,
            RE::BSTEventSource<RE::DragonSoulsGained::Event>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }
            std::uint32_t gained = 1;
            [&](auto* ev) {
                if constexpr (requires { ev->souls; }) {
                    if (ev->souls > 0.5f) {
                        gained = static_cast<std::uint32_t>(std::lround(ev->souls));
                    }
                }
            }(a_event);

            std::lock_guard<std::mutex> lock(g_state.mtx);
            g_state.dragonsSlainCount += gained;
            SKSE::log::info("Dragon soul gained (+{}), total tracked dragons={}", gained, g_state.dragonsSlainCount);
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    // --------------------------------------------------------
    // Prompt header & Snapshot Export (Both TXT and JSON)
    // --------------------------------------------------------
    void WriteJournalPromptHeader(std::ostringstream& out)
    {
        out << "====================================================================\n";
        out << "[AI 작성 지시사항 — 이 파일을 제미나이에 올리고 '작성해줘'라고 입력하세요]\n";
        out << "====================================================================\n";
        out << "아래의 [스카이림 모험 원본 데이터]를 읽고, 내 전용 HTML 모험 일기장에 불러올 JSON 데이터만 코드블록(```json ... ```)으로 작성해 줘.\n";
        out << "설명이나 인사말 없이 JSON 코드블록만 정확히 출력해.\n\n";
        out << "작성 규칙:\n";
        out << "1. 캐릭터 성격 및 문체: 발랄하고 호기심 많은 고고학자 성격이야! 고대 유적, 숨겨진 유물, 박물관 전시품, 미지의 장소를 보면 눈을 반짝이며 신나하는 밝고 경쾌한 어조로 작성해 줘.\n";
        out << "2. '퀘스트'라는 단어 대신 '모험' 또는 '의뢰'라는 표현을 사용해.\n";
        out << "3. character.title(이명)과 character.titleDesc(이명 해설): 가장 높은 상위 스킬 2개를 조합해 서정적이면서도 모험가·고고학자다운 멋스러운 이명(title)을 짓고, 그 이명이 뜻하는 바를 서정적인 1~2문장으로 풀어낸 해설(titleDesc)을 함께 적어줘.\n";
        out << "   - character.equipment, character.combatStats, character.blessings, journeyStats는 원본 데이터 값을 그대로 JSON에 유지해 줘.\n";
        out << "4. factions(세력 관계): 드래곤본 박물관, 망각의 전당, 모험가 길드, 도둑 길드, 컴패니언즈, 바드 대학, 윈터홀드 마법대학, 스텐다르의 경계자를 우선 반영하고, 원본 데이터에 가입된 추가 모드 세력도 빠짐없이 포함해 줘.\n";
        out << "   - 가입 기록이 없는 길드는 status를 '미가입'으로 표시하고, 미가입자에 어울리는 재치 있는 세평을 써줘.\n";
        out << "   - comment는 반드시 각 세력 NPC가 이 발랄한 고고학자를 바라보며 자기 성격대로 회자하는 말투로 쓰고, speaker에 '세력명 NPC이름'을 적어줘.\n";
        out << "   - 드래곤본 박물관과 망각의 전당의 전시품 수 데이터가 있으면 collection: { \"label\": \"전시 현황\", \"current\": 현재수, \"total\": 전체수 }를 정확히 넣어줘.\n";
        out << "5. location(새로 발견한 장소 & 탐험가 여정 일지):\n";
        out << "   - 이번 여정에서 새로 발걸음이 닿은 곳(sessionDiscovered) 목록을 유지해 줘.\n";
        out << "   - location.note(여정의 메모): 이번 여정에서 특히 인상 깊었던 장소에 대한 짧고 생생한 현장 메모(2문장 내외).\n";
        out << "   - location.diary(탐험가 여정 일지): 이번 여정에서 새로 발걸음이 닿은 곳들과 완료한 모험, 동행한 동료, 마주한 사건을 한데 엮어 3문단짜리 풍성하고 맛깔나는 탐험가 일지로 써줘.\n";
        out << "6. adventures(모험 일지): main(운명의 서사), daedric(오블리비언의 속삭임), side(스카이림의 이야기), misc(소소한 의뢰) 4가지로 정리하고, 원본 데이터의 sessionCompleted와 totalCompleted를 그대로 반영해 줘.\n";
        out << "7. achievements(전설의 도전 — 도전과제): 원본 데이터의 [도전과제 현황] 수치를 그대로 살리되, 각 도전과제의 hint(서정적 다음 행동 안내)를 고고학자 감성으로 맛깔나게 다듬어 줘.\n";
        out << "8. chronicle(여정의 발자취): 원본 데이터의 [누적 연대기] 항목들을 그대로 JSON의 chronicle 배열에 담아줘.\n\n";
        out << "====================================================================\n\n";
    }

    struct CollectedFaction
    {
        std::string name;
        int rank = 0;
        std::string rankTitle;
        std::string sourceMod;
    };

    void ExportJournalSnapshot(const char* triggerReason)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* dataHandler = RE::TESDataHandler::GetSingleton();
        if (!player || !dataHandler) {
            return;
        }

        if (!g_state.sessionInitialized) {
            CaptureSessionStart(false);
        }

        std::lock_guard<std::mutex> lock(g_state.mtx);

        // Sync any accepted/completed quests not yet recorded
        SyncQuestChronicleLocked();

        // 1. Basic info + Equipment + Combat Stats + Blessings/Companions + Gold
        std::string playerName = player->GetName() ? player->GetName() : "도바킨";
        std::string raceName = (player->GetRace() && player->GetRace()->GetName()) ? player->GetRace()->GetName() : "알 수 없음";
        std::uint16_t level = player->GetLevel();

        int daysPassed = 1;
        std::uint32_t gameYear = 201;
        std::string gameDateStr = GetInGameDateString(&daysPassed, &gameYear);
        std::string currentLoc = GetCurrentPlayerLocationName();

        EquippedGearInfo gear;
        CombatStatsInfo combat;
        CollectEquipmentAndCombatStats(player, gear, combat);

        BlessingsAndCompanionsInfo blessings;
        CollectBlessingsAndCompanions(player, dataHandler, blessings);

        int goldAmount = GetPlayerGoldSafe(player);
        int mapDiscovered = CountDiscoveredMapMarkersSafe(player);
        int totalLocationsDiscovered = std::max(mapDiscovered, static_cast<int>(g_state.recordedLocations.size()));

        // 2. 18 Skills
        struct SkillVal
        {
            const char* name;
            int baseVal;
            int effVal;
        };
        std::vector<SkillVal> skillVals;
        skillVals.reserve(kSkills.size());

        auto* avOwner = player->AsActorValueOwner();
        int maxSkillVal = 0;
        int skillsOver100 = 0;
        for (const auto& sk : kSkills) {
            int baseV = avOwner ? static_cast<int>(std::lround(avOwner->GetBaseActorValue(sk.av))) : 15;
            int effV = avOwner ? static_cast<int>(std::lround(avOwner->GetActorValue(sk.av))) : 15;
            if (baseV > maxSkillVal) maxSkillVal = baseV;
            if (baseV >= 100) ++skillsOver100;
            skillVals.push_back({ sk.krName, baseV, effV });
        }

        auto sortedSkills = skillVals;
        std::sort(sortedSkills.begin(), sortedSkills.end(), [](const SkillVal& a, const SkillVal& b) {
            if (a.baseVal != b.baseVal) return a.baseVal > b.baseVal;
            return a.effVal > b.effVal;
        });

        // 3. Factions (filtered & deduplicated by friendly name)
        std::map<RE::FormID, std::pair<RE::TESFaction*, std::int8_t>> activeFactions;
        player->VisitFactions([&](RE::TESFaction* a_faction, std::int8_t a_rank) -> bool {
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

        std::vector<CollectedFaction> cleanFactions;
        std::map<std::string, std::size_t> factionIndexByName;
        for (const auto& [id, pair] : activeFactions) {
            auto* fac = pair.first;
            std::int8_t rank = pair.second;
            std::string facName = ResolveFriendlyFactionName(fac);
            if (facName.empty()) {
                continue;
            }
            const char* edidRaw = fac->GetFormEditorID();
            std::string edid = (edidRaw && edidRaw[0] != '\0') ? std::string(edidRaw) : "";
            if (IsBlockedFaction(fac, facName, edid)) {
                continue;
            }

            std::string rankTitle;
            int idx = 0;
            for (auto* rData : fac->rankData) {
                if (idx == static_cast<int>(rank) && rData) {
                    if (!rData->femaleRankTitle.empty()) {
                        rankTitle = rData->femaleRankTitle.c_str();
                    } else if (!rData->maleRankTitle.empty()) {
                        rankTitle = rData->maleRankTitle.c_str();
                    }
                    break;
                }
                ++idx;
            }

            auto existingIt = factionIndexByName.find(facName);
            if (existingIt != factionIndexByName.end()) {
                auto& existing = cleanFactions[existingIt->second];
                if (static_cast<int>(rank) > existing.rank) {
                    existing.rank = static_cast<int>(rank);
                    if (!rankTitle.empty()) {
                        existing.rankTitle = rankTitle;
                    }
                } else if (existing.rankTitle.empty() && !rankTitle.empty()) {
                    existing.rankTitle = rankTitle;
                }
            } else {
                factionIndexByName[facName] = cleanFactions.size();
                cleanFactions.push_back({ facName, static_cast<int>(rank), rankTitle, GetSourceFileName(fac) });
            }
        }

        // 4. Museum / Hall of Forgotten / Adventurer's Guild counters
        int lotdCount = -1;
        int lotdMax = -1;
        int hofTccCount = 0;
        int hofTccTotal = 0;
        std::vector<std::string> lotdLines;
        std::vector<std::string> hofLines;
        std::vector<std::string> advGuildLines;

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

            if (srcLow == "legacyofthedragonborn.esm") {
                if (edidLow == "dbm_displaycount") {
                    lotdCount = valInt;
                } else if (edidLow == "dbm_displaymax") {
                    lotdMax = valInt;
                }
                if (edidLow == "dbm_displaycount" || edidLow == "dbm_displaymax" ||
                    edidLow == "dbm_adventuredisplay" ||
                    ContainsAny(edidLow, { "displaycount", "displaymax", "exhibit", "explorerguild" })) {
                    lotdLines.push_back("- [" + srcOrig + "] " + edid + " = " + std::to_string(valInt));
                }
            } else if (srcLow == "lotd_hub.esp" || srcLow.find("lotd_hub_") == 0) {
                if (!ContainsAny(edidLow, { "toggle", "debug", "version", "mcm", "config", "enable", "disable" }) &&
                    hofLines.size() < 25) {
                    hofLines.push_back("- [" + srcOrig + "] " + edid + " = " + std::to_string(valInt));
                }
            } else if (srcLow.find("adventurer") != std::string::npos ||
                       srcLow.find("adventureguild") != std::string::npos ||
                       srcLow.find("honeypopcorn") != std::string::npos) {
                if (!ContainsAny(edidLow, { "version", "debug" }) &&
                    ContainsAny(edidLow, { "rank", "fame", "point", "guild", "count", "total", "clear", "quest", "grade", "tier" })) {
                    if (advGuildLines.size() < 25) {
                        advGuildLines.push_back("- [" + srcOrig + "] " + edid + " = " + std::to_string(valInt));
                    }
                }
            } else if (srcLow.find("lotd_tcc_") == 0) {
                const std::string countPrefix = "_globalcount_";
                const std::string totalPrefix = "_globaltotal_";
                bool isHofMod = ContainsAny(srcLow, {
                    "vigilant", "unslaad", "glenmoril", "finh", "forart", "goaaio",
                    "goldenegg", "kemper", "crusader", "kozakowy", "ksa", "lunar",
                    "magnus", "mihailtoys", "colorful", "narrative", "onyx", "peacekeeper",
                    "puaio", "paladin", "titus", "twilight", "vindition", "yotp", "bbr",
                    "billyro", "demonslayer", "dragonling", "ebony", "elmlock"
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
        std::vector<std::string> collectedExhibits;
        for (const auto& [k, e] : tccMap) {
            tccSumCount += e.count;
            tccSumTotal += e.total;
            if (e.isHof) {
                hofTccCount += e.count;
                hofTccTotal += e.total;
            }
            if (e.count > 0) {
                collectedExhibits.push_back("  - " + e.label + ": " + std::to_string(e.count) + " / " + std::to_string(e.total));
            }
        }

        // 5. Quests (A안 명칭: 운명의 서사 / 오블리비언의 속삭임 / 스카이림의 이야기 / 소소한 의뢰)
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
        buckets[AdventureCategory::Main]    = { "운명의 서사 (메인 / DLC / 대형 여정)" };
        buckets[AdventureCategory::Daedric] = { "오블리비언의 속삭임 (데이드릭)" };
        buckets[AdventureCategory::Side]    = { "스카이림의 이야기 (길드 / 일반)" };
        buckets[AdventureCategory::Misc]    = { "소소한 의뢰 (기타)" };

        for (auto* quest : dataHandler->GetFormArray<RE::TESQuest>()) {
            if (!quest) {
                continue;
            }
            bool visibleActive = IsJournalVisibleActive(quest);
            bool realCompleted = IsRealCompletedQuest(quest);
            if (!visibleActive && !realCompleted) {
                continue;
            }

            auto cat = ClassifyQuest(quest);
            auto& bucket = buckets[cat];
            RE::FormID fid = quest->GetFormID();
            std::string nameStr(quest->GetName());

            bool wasVisible = g_state.sessionStartVisibleQuests.contains(fid);
            bool wasCompleted = g_state.sessionStartCompletedQuests.contains(fid);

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
                        qs.activeObjectives.emplace_back(ResolveObjectiveText(quest, text));
                    } else if (st == RE::QUEST_OBJECTIVE_STATE::kCompletedDisplayed) {
                        qs.completedObjectives.emplace_back(ResolveObjectiveText(quest, text));
                    }
                }
                bucket.activeQuests.push_back(std::move(qs));
            }
        }

        int grandSessionCompleted = 0;
        int grandTotalCompleted = 0;
        for (const auto& [cat, b] : buckets) {
            grandSessionCompleted += b.sessionCompleted;
            grandTotalCompleted += b.totalCompleted;
        }

        // 6. Achievement Telemetry (Daedric artifacts, Major Story/Guild milestones, Dragons, etc.)
        int daedricArtifactsDone = 0;
        std::vector<std::string> daedricRemainingHints;
        for (const auto& dq : kDaedricQuests) {
            auto* q = RE::TESForm::LookupByEditorID<RE::TESQuest>(dq.edid);
            if (q && q->IsCompleted()) {
                ++daedricArtifactsDone;
            } else if (daedricRemainingHints.size() < 4) {
                daedricRemainingHints.push_back(std::string(dq.regionHint));
            }
        }

        auto isQuestDoneByEdid = [](const char* edid) -> bool {
            if (auto* q = RE::TESForm::LookupByEditorID<RE::TESQuest>(edid)) {
                return q->IsCompleted();
            }
            return false;
        };

        int guildMastersDone = 0;
        if (isQuestDoneByEdid("C06"))  ++guildMastersDone; // Companions
        if (isQuestDoneByEdid("MG08")) ++guildMastersDone; // College of Winterhold
        if (isQuestDoneByEdid("TG09")) ++guildMastersDone; // Thieves Guild
        if (isQuestDoneByEdid("DB10")) ++guildMastersDone; // Dark Brotherhood

        int epicSagasDone = 0;
        if (isQuestDoneByEdid("MQ305"))    ++epicSagasDone; // Alduin
        if (isQuestDoneByEdid("DLC1VQ08")) ++epicSagasDone; // Harkon
        if (isQuestDoneByEdid("DLC2MQ06")) ++epicSagasDone; // Miraak

        // Also check unspent dragon souls as a lower bound if player loaded an existing save
        int currentDragonSouls = 0;
        if (avOwner) {
            [&](auto* owner) {
                if constexpr (requires { RE::ActorValue::kDragonSouls; }) {
                    currentDragonSouls = static_cast<int>(std::lround(owner->GetActorValue(RE::ActorValue::kDragonSouls)));
                }
            }(avOwner);
        }
        int dragonsSlainFinal = std::max(static_cast<int>(g_state.dragonsSlainCount), currentDragonSouls);

        std::string featuredLocName = !g_state.lastLocation.name.empty() ? g_state.lastLocation.name : currentLoc;
        std::string featuredTerrain = !g_state.lastLocation.name.empty() ? g_state.lastLocation.terrainType : "wilds";
        std::string featuredTerrainKr = !g_state.lastLocation.name.empty() ? g_state.lastLocation.terrainKr : "스카이림의 대지";

        auto dashIfEmpty = [](const std::string& s) -> std::string {
            return s.empty() ? "—" : s;
        };

        // --------------------------------------------------------
        // Build TXT output (Human + Gemini prompt ready)
        // --------------------------------------------------------
        std::ostringstream txt;
        WriteJournalPromptHeader(txt);

        txt << "====================================================================\n";
        txt << "[스카이림 모험 원본 데이터]\n";
        txt << "기록 시각: " << GetCurrentRealTimestamp("%Y-%m-%d %H:%M:%S") << " (" << triggerReason << ")\n";
        txt << "====================================================================\n\n";

        txt << "[기본 정보]\n";
        txt << "- 캐릭터 이름: " << playerName << "\n";
        txt << "- 종족: " << raceName << "\n";
        txt << "- 레벨: " << level << "\n";
        txt << "- 인게임 날짜: " << gameDateStr << " (제 " << daysPassed << "일차)\n";
        txt << "- 현재 위치: " << currentLoc << "\n";
        if (sortedSkills.size() >= 2) {
            txt << "- 가장 높은 스킬 2개: " << sortedSkills[0].name << "(" << sortedSkills[0].baseVal << ") + "
                << sortedSkills[1].name << "(" << sortedSkills[1].baseVal << ")\n";
        }
        txt << "\n";

        txt << "[전투 능력치 / 착용 장비 / 동행·축복 / 여정 지표]\n";
        txt << "- 공격력: " << combat.attackDamage << " | 방어력: " << combat.armorRating
            << " | 마법 저항: " << combat.magicResist << "%\n";
        txt << "- 체력: " << combat.maxHealth << " | 매지카: " << combat.maxMagicka
            << " | 지구력: " << combat.maxStamina << "\n";
        txt << "- 속성 저항: 화염 " << combat.fireResist << "% / 냉기 " << combat.frostResist << "% / 전격 " << combat.shockResist << "%\n";
        txt << "- 오른손: " << dashIfEmpty(gear.rightHand) << " | 왼손: " << dashIfEmpty(gear.leftHand) << "\n";
        txt << "- 투구: " << dashIfEmpty(gear.head) << " | 갑옷: " << dashIfEmpty(gear.body) << "\n";
        txt << "- 장갑: " << dashIfEmpty(gear.hands) << " | 신발: " << dashIfEmpty(gear.feet) << "\n";
        txt << "- 목걸이: " << dashIfEmpty(gear.amulet) << " | 반지: " << dashIfEmpty(gear.ring) << "\n";
        txt << "- 동행 동료: ";
        if (blessings.companions.empty()) {
            txt << "혼자 여행 중\n";
        } else {
            for (std::size_t i = 0; i < blessings.companions.size(); ++i) {
                if (i > 0) txt << ", ";
                txt << blessings.companions[i];
            }
            txt << "\n";
        }
        txt << "- 선돌: " << dashIfEmpty(blessings.standingStone)
            << " | 신단 축복: " << dashIfEmpty(blessings.shrineBlessing);
        if (blessings.wintersunInstalled) {
            txt << " | 윈터선 신앙: " << dashIfEmpty(blessings.wintersunDeity);
            if (blessings.wintersunFavor >= 0) {
                txt << " (" << blessings.wintersunFavor << "%)";
            }
        }
        txt << "\n";
        txt << "- 여정 지표: 발견한 곳 " << totalLocationsDiscovered << "곳 | 마친 모험 " << grandTotalCompleted
            << "건 | 처치한 용 " << dragonsSlainFinal << "마리 | 소지 골드 " << goldAmount << "G\n\n";

        txt << "[주요 능력치 - 18개 스킬 (기본값)]\n";
        for (const auto& sv : skillVals) {
            txt << "- " << sv.name << ": " << sv.baseVal;
            if (sv.effVal != sv.baseVal) {
                txt << " (현재 보정치: " << sv.effVal << ")";
            }
            txt << "\n";
        }
        txt << "\n";

        txt << "[세력 관계 - 현재 플레이어가 가입된 실제 세력 목록]\n";
        if (cleanFactions.empty()) {
            txt << "- (현재 가입된 주요 세력 없음 — 대부분 미가입 상태)\n";
        } else {
            for (const auto& cf : cleanFactions) {
                txt << "- " << cf.name << " | 랭크: " << cf.rank;
                if (!cf.rankTitle.empty()) {
                    txt << " (" << cf.rankTitle << ")";
                }
                txt << " | 출처: " << cf.sourceMod << "\n";
            }
        }
        txt << "\n";

        txt << "[박물관 / 망각의 전당 / 모험가 길드 전시 및 카운터 정보]\n";
        txt << "* 드래곤본 박물관:\n";
        if (lotdCount >= 0 && lotdMax > 0) {
            txt << "  - 현재 전시 수 / 전체 전시 가능 수: " << lotdCount << " / " << lotdMax << "\n";
        }
        for (const auto& s : lotdLines) {
            txt << "  " << s << "\n";
        }
        txt << "* 망각의 전당 (Hall of Forgotten):\n";
        if (hofTccTotal > 0) {
            txt << "  - 망각의 전당 관련 TCC 합산: " << hofTccCount << " / " << hofTccTotal << "\n";
        }
        for (const auto& s : hofLines) {
            txt << "  " << s << "\n";
        }
        if (tccSumTotal > 0) {
            txt << "* TCC 추가 전시관 전체 합산: " << tccSumCount << " / " << tccSumTotal << "\n";
            for (size_t i = 0; i < collectedExhibits.size() && i < 20; ++i) {
                txt << collectedExhibits[i] << "\n";
            }
        }
        txt << "* 모험가 길드 카운터:\n";
        if (advGuildLines.empty()) {
            txt << "  - (감지된 모험가 길드 카운터 없음)\n";
        } else {
            for (const auto& s : advGuildLines) {
                txt << "  " << s << "\n";
            }
        }
        txt << "\n";

        txt << "[이번 여정에서 새로 발걸음이 닿은 곳]\n";
        txt << "- 대표 장소: " << featuredLocName << " (" << featuredTerrainKr << ")\n";
        if (!g_state.sessionDiscoveredLocations.empty()) {
            txt << "- 신규 발견 장소 목록:\n";
            for (const auto& loc : g_state.sessionDiscoveredLocations) {
                txt << "  * " << loc << "\n";
            }
        }
        txt << "\n";

        txt << "[모험 일지 전체 요약]\n";
        txt << "- 이번 모험 완료: " << grandSessionCompleted << " / 전체 완료 모험: " << grandTotalCompleted << "\n\n";

        const std::array<AdventureCategory, 4> order = {
            AdventureCategory::Main,
            AdventureCategory::Daedric,
            AdventureCategory::Side,
            AdventureCategory::Misc
        };

        for (auto cat : order) {
            const auto& b = buckets[cat];
            txt << "### " << b.title << " (이번 모험 " << b.sessionCompleted << " / 전체 모험 " << b.totalCompleted << ")\n";
            txt << "  * 현재 진행 중인 모험:\n";
            if (b.activeQuests.empty()) {
                txt << "    - (없음)\n";
            } else {
                size_t limit = (cat == AdventureCategory::Main || cat == AdventureCategory::Daedric) ? 10 : 15;
                size_t count = 0;
                for (const auto& qs : b.activeQuests) {
                    txt << "    - " << qs.name << " [" << qs.sourceMod << "]\n";
                    for (const auto& obj : qs.activeObjectives) {
                        txt << "        [ ] " << obj << "\n";
                    }
                    for (const auto& obj : qs.completedObjectives) {
                        txt << "        [v] " << obj << "\n";
                    }
                    if (++count >= limit) {
                        if (b.activeQuests.size() > limit) {
                            txt << "    - ... 외 " << (b.activeQuests.size() - limit) << "건\n";
                        }
                        break;
                    }
                }
            }
            txt << "  * 이번 플레이에 새로 마주한 모험:\n";
            if (b.newlyReceived.empty()) {
                txt << "    - (없음)\n";
            } else {
                for (const auto& s : b.newlyReceived) {
                    txt << "    - " << s << "\n";
                }
            }
            txt << "  * 이번 플레이에 마친 모험:\n";
            if (b.completedThisSession.empty()) {
                txt << "    - (없음)\n";
            } else {
                for (const auto& s : b.completedThisSession) {
                    txt << "    - " << s << "\n";
                }
            }
            txt << "\n";
        }

        txt << "[도전과제 현황]\n";
        txt << "- 오블리비언의 보행자 (데이드릭 유물): " << daedricArtifactsDone << " / 15\n";
        if (!daedricRemainingHints.empty()) {
            txt << "  * 아직 미발견 데이드릭 단서: ";
            for (size_t i = 0; i < daedricRemainingHints.size(); ++i) {
                if (i > 0) txt << ", ";
                txt << daedricRemainingHints[i];
            }
            txt << "\n";
        }
        txt << "- 시대의 삼대 서사 (알두인/하콘/미락): " << epicSagasDone << " / 3\n";
        txt << "- 4대 길드의 정점: " << guildMastersDone << " / 4\n";
        txt << "- 탐리엘의 발자취 (발견 장소): " << totalLocationsDiscovered << " / 100\n";
        txt << "- 드래곤 사냥꾼 (처치한 용): " << dragonsSlainFinal << " / 20\n";
        txt << "- 황금의 손길 (소지 골드): " << goldAmount << " / 100000\n";
        txt << "- 기술의 정점 (최고 스킬): " << maxSkillVal << " / 100 (100 이상 " << skillsOver100 << "종)\n";
        if (lotdMax > 0) {
            txt << "- 박물관 수석 학예사 (LOTD 전시): " << std::max(0, lotdCount) << " / 1000\n";
        }
        txt << "\n";

        txt << "[누적 연대기 — 여정의 발자취 (총 " << g_state.chronicle.size() << "건)]\n";
        for (const auto& ce : g_state.chronicle) {
            txt << "- [" << ce.kind << "] " << ce.gameDate << " | " << ce.title << " — " << ce.detail << " (" << ce.tag << ")\n";
        }
        txt << "\n";

        // --------------------------------------------------------
        // Build structured JSON output (For HTML / Prisma UI book)
        // --------------------------------------------------------
        std::ostringstream js;
        js << "{\n";
        js << "  \"version\": \"2.0.4\",\n";
        js << "  \"exportedAt\": \"" << EscapeJson(GetCurrentRealTimestamp("%Y-%m-%d %H:%M:%S")) << "\",\n";
        js << "  \"trigger\": \"" << EscapeJson(triggerReason) << "\",\n";
        js << "  \"gameDate\": \"" << EscapeJson(gameDateStr) << "\",\n";
        js << "  \"dayLabel\": \"제 " << daysPassed << "일차\",\n";
        js << "  \"waxDate\": \"4E " << gameYear << "\",\n";
        js << "  \"character\": {\n";
        js << "    \"name\": \"" << EscapeJson(playerName) << "\",\n";
        js << "    \"race\": \"" << EscapeJson(raceName) << "\",\n";
        js << "    \"level\": " << level << ",\n";
        js << "    \"currentLocation\": \"" << EscapeJson(currentLoc) << "\",\n";
        js << "    \"topSkills\": [\"" << EscapeJson(sortedSkills[0].name) << "\", \"" << EscapeJson(sortedSkills[1].name) << "\"],\n";
        js << "    \"combatStats\": {\n";
        js << "      \"attackDamage\": " << combat.attackDamage << ",\n";
        js << "      \"armorRating\": " << combat.armorRating << ",\n";
        js << "      \"magicResist\": " << combat.magicResist << ",\n";
        js << "      \"fireResist\": " << combat.fireResist << ",\n";
        js << "      \"frostResist\": " << combat.frostResist << ",\n";
        js << "      \"shockResist\": " << combat.shockResist << ",\n";
        js << "      \"maxHealth\": " << combat.maxHealth << ",\n";
        js << "      \"maxMagicka\": " << combat.maxMagicka << ",\n";
        js << "      \"maxStamina\": " << combat.maxStamina << "\n";
        js << "    },\n";
        js << "    \"equipment\": {\n";
        js << "      \"rightHand\": \"" << EscapeJson(gear.rightHand) << "\",\n";
        js << "      \"leftHand\": \"" << EscapeJson(gear.leftHand) << "\",\n";
        js << "      \"head\": \"" << EscapeJson(gear.head) << "\",\n";
        js << "      \"body\": \"" << EscapeJson(gear.body) << "\",\n";
        js << "      \"hands\": \"" << EscapeJson(gear.hands) << "\",\n";
        js << "      \"feet\": \"" << EscapeJson(gear.feet) << "\",\n";
        js << "      \"amulet\": \"" << EscapeJson(gear.amulet) << "\",\n";
        js << "      \"ring\": \"" << EscapeJson(gear.ring) << "\"\n";
        js << "    },\n";
        js << "    \"blessings\": {\n";
        js << "      \"companions\": [";
        for (size_t i = 0; i < blessings.companions.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(blessings.companions[i]) << "\"";
        }
        js << "],\n";
        js << "      \"standingStone\": \"" << EscapeJson(blessings.standingStone) << "\",\n";
        js << "      \"shrineBlessing\": \"" << EscapeJson(blessings.shrineBlessing) << "\",\n";
        js << "      \"wintersunInstalled\": " << (blessings.wintersunInstalled ? "true" : "false") << ",\n";
        js << "      \"wintersunDeity\": \"" << EscapeJson(blessings.wintersunDeity) << "\",\n";
        js << "      \"wintersunFavor\": " << blessings.wintersunFavor << "\n";
        js << "    }\n";
        js << "  },\n";

        js << "  \"journeyStats\": {\n";
        js << "    \"locationsDiscovered\": " << totalLocationsDiscovered << ",\n";
        js << "    \"adventuresCompleted\": " << grandTotalCompleted << ",\n";
        js << "    \"dragonsSlain\": " << dragonsSlainFinal << ",\n";
        js << "    \"gold\": " << goldAmount << ",\n";
        js << "    \"booksRead\": " << g_state.booksReadCount << "\n";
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
        for (size_t i = 0; i < g_state.sessionDiscoveredLocations.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(g_state.sessionDiscoveredLocations[i]) << "\"";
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
            size_t limit = (cat == AdventureCategory::Main || cat == AdventureCategory::Daedric) ? 5 : 10;
            size_t shown = std::min(b.activeQuests.size(), limit);
            for (size_t i = 0; i < shown; ++i) {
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
                if (i + 1 < shown) js << ",";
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

        js << "  \"achievementProgress\": {\n";
        js << "    \"daedricDone\": " << daedricArtifactsDone << ",\n";
        js << "    \"daedricTotal\": 15,\n";
        js << "    \"daedricHints\": [";
        for (size_t i = 0; i < daedricRemainingHints.size(); ++i) {
            if (i > 0) js << ", ";
            js << "\"" << EscapeJson(daedricRemainingHints[i]) << "\"";
        }
        js << "],\n";
        js << "    \"epicSagasDone\": " << epicSagasDone << ",\n";
        js << "    \"guildMastersDone\": " << guildMastersDone << ",\n";
        js << "    \"maxSkill\": " << maxSkillVal << ",\n";
        js << "    \"skillsOver100\": " << skillsOver100 << "\n";
        js << "  },\n";

        js << "  \"chronicle\": [\n";
        for (size_t i = 0; i < g_state.chronicle.size(); ++i) {
            const auto& ce = g_state.chronicle[i];
            js << "    {\"kind\": \"" << EscapeJson(ce.kind)
               << "\", \"gameDate\": \"" << EscapeJson(ce.gameDate)
               << "\", \"title\": \"" << EscapeJson(ce.title)
               << "\", \"detail\": \"" << EscapeJson(ce.detail)
               << "\", \"tag\": \"" << EscapeJson(ce.tag) << "\"}";
            if (i + 1 < g_state.chronicle.size()) js << ",";
            js << "\n";
        }
        js << "  ]\n";
        js << "}\n";

        // Write both files into Profile Saves folder
        try {
            auto outDir = JournalPaths::GetOutputDirectory();
            std::filesystem::create_directories(outDir);

            std::string safeName = SanitizeFilename(playerName);
            std::string txtNameUtf8 = g_state.sessionStamp + "_" + safeName + "_여행기.txt";
            std::string jsonNameUtf8 = safeName + "_journal_data.json";

            auto txtFile = outDir / JournalPaths::Utf8ToPath(txtNameUtf8);
            auto jsonFile = outDir / JournalPaths::Utf8ToPath(jsonNameUtf8);

            {
                std::ofstream ofs(txtFile, std::ios::out | std::ios::binary | std::ios::trunc);
                if (ofs.is_open()) {
                    const std::string content = txt.str();
                    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
                    ofs.close();
                    SKSE::log::info("Exported TXT: {}", txtFile.string());
                }
            }
            {
                std::ofstream ofs(jsonFile, std::ios::out | std::ios::binary | std::ios::trunc);
                if (ofs.is_open()) {
                    const std::string content = js.str();
                    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
                    ofs.close();
                    SKSE::log::info("Exported JSON: {}", jsonFile.string());
                }
            }
        } catch (const std::exception& e) {
            SKSE::log::error("Exception while exporting journal: {}", e.what());
        }
    }

    void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) {
            return;
        }
        switch (a_msg->type) {
        case SKSE::MessagingInterface::kDataLoaded:
            if (auto* locSource = RE::LocationDiscovery::GetEventSource()) {
                locSource->AddEventSink(LocationDiscoveryListener::GetSingleton());
                SKSE::log::info("Registered LocationDiscovery event sink.");
            }
            if (auto* scriptHolder = RE::ScriptEventSourceHolder::GetSingleton()) {
                scriptHolder->AddEventSink<RE::TESQuestStageEvent>(QuestStageListener::GetSingleton());
                scriptHolder->AddEventSink<RE::TESActivateEvent>(ActivateContextListener::GetSingleton());
                SKSE::log::info("Registered QuestStage & Activate event sinks.");
            }
            if (auto* ui = RE::UI::GetSingleton()) {
                ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuContextListener::GetSingleton());
                SKSE::log::info("Registered MenuOpenCloseEvent sink.");
            }
            if (auto* booksSource = RE::BooksRead::GetEventSource()) {
                booksSource->AddEventSink(BooksReadListener::GetSingleton());
                SKSE::log::info("Registered BooksRead event sink.");
            }
            if (auto* dragonSource = RE::DragonSoulsGained::GetEventSource()) {
                dragonSource->AddEventSink(DragonSoulsListener::GetSingleton());
                SKSE::log::info("Registered DragonSoulsGained event sink.");
            }
            break;

        case SKSE::MessagingInterface::kNewGame:
            CaptureSessionStart(true);
            ExportJournalSnapshot("새 회차 시작");
            break;

        case SKSE::MessagingInterface::kPostLoadGame:
            CaptureSessionStart(false);
            ExportJournalSnapshot("세이브 불러오기");
            break;

        case SKSE::MessagingInterface::kSaveGame:
            ExportJournalSnapshot("게임 저장");
            break;

        default:
            break;
        }
    }

    void InitializeLogging()
    {
        auto path = SKSE::log::log_directory();
        if (!path) {
            return;
        }
        *path /= "SkyrimAdventureJournal.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
        log->set_level(spdlog::level::info);
        log->flush_on(spdlog::level::info);
        spdlog::set_default_logger(std::move(log));
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse);
    InitializeLogging();

    SKSE::log::info("SkyrimAdventureJournal v2.0.4 loaded!");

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
