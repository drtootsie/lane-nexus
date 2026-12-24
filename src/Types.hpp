#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace ln {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }

    float lenSq() const { return x * x + y * y; }
    float len() const { return std::sqrt(lenSq()); }
    Vec2 normalized() const {
        float l = len();
        return l > 0.0001f ? Vec2{x / l, y / l} : Vec2{0.0f, 0.0f};
    }
};

inline float dist(Vec2 a, Vec2 b) { return (a - b).len(); }

/**
 * Applies a radial deadzone to a normalized [-1, 1] analog stick vector and
 * smoothly rescales the active range [deadzone, 1] back to [0, 1].
 */
inline Vec2 applyStickDeadzone(Vec2 raw, float deadzone = 0.15f) {
    float len = raw.len();
    if (len < deadzone || len <= 0.0001f) {
        return {0.0f, 0.0f};
    }
    float denom = 1.0f - deadzone;
    float scaled = denom > 0.0001f ? (len - deadzone) / denom : 1.0f;
    if (scaled > 1.0f) scaled = 1.0f;
    return raw * (scaled / len);
}

struct RumbleRequest {
    float lowFreq = 0.0f;
    float highFreq = 0.0f;
    uint32_t durationMs = 0;
};

enum class SoundEvent : uint8_t {
    UiMove = 0,
    UiConfirm,
    AutoAttack,
    HitImpact,
    AbilityQ,
    AbilityW,
    AbilityE,
    AbilityR,
    TowerShot,
    TowerDestroy,
    ChampKill,
    LevelUp,
    ShopBuy,
    Victory,
    Defeat
};

struct AudioSettings {
    int sfxVolumePct = 100; // 0, 50, 100
    int bgmVolumePct = 60;  // 0, 30, 60, 100
};

enum class Team : uint8_t { Blue = 0, Red = 1, Neutral = 2 };
enum class Lane : uint8_t { Top = 0, Mid = 1, Bot = 2 };
enum class ChampClass : uint8_t {
    Vanguard = 0,
    Arcanist = 1,
    Ranger = 2,
    Shadow = 3,
    Titan = 4,
    Frost = 5
};

struct Tower {
    int id = 0;
    Team team = Team::Blue;
    Lane lane = Lane::Mid;
    int tier = 1; // 1 = Outer, 2 = Inner, 3 = Inhibitor, 4 = Nexus
    Vec2 pos{};
    float radius = 34.0f;
    float range = 340.0f;
    float hp = 1400.0f;
    float maxHp = 1400.0f;
    float attackDamage = 95.0f;
    float attackCooldown = 0.0f;
    int currentTargetId = -1;
    float hitFlashTimer = 0.0f;
    bool alive = true;
};

struct Minion {
    int id = 0;
    Team team = Team::Blue;
    Lane lane = Lane::Mid;
    bool isCaster = false;
    bool isSuper = false;
    bool baronEmpowered = false;
    Vec2 pos{};
    float radius = 14.0f;
    float speed = 135.0f;
    float hp = 260.0f;
    float maxHp = 260.0f;
    float attackDamage = 22.0f;
    float attackRange = 55.0f;
    float attackCooldown = 0.0f;
    size_t waypointIdx = 0;
    float hitFlashTimer = 0.0f;
    bool alive = true;
};

struct JungleCamp {
    int id = 0;
    std::string name;
    Vec2 homePos{};
    Vec2 pos{};
    float radius = 24.0f;
    float hp = 650.0f;
    float maxHp = 650.0f;
    float attackDamage = 38.0f;
    float attackCooldown = 0.0f;
    float respawnTimer = 0.0f;
    float hitFlashTimer = 0.0f;
    bool alive = true;
};

enum class ItemId : uint8_t {
    None = 0,
    Boots = 1,       // +45 Move Speed (300G)
    Lifesteal = 2,   // +18 AD, +20% Lifesteal on AA (400G)
    Crit = 3,        // +22 AD, +25% Crit 1.75x AA (450G)
    BlinkDagger = 4, // Active: Blink 340u along aimDir, 14s CD (500G)
    Bkb = 5          // Active: 5s Spell Immunity (cleanses & blocks stun/slow, -60% spell dmg), 35s CD (600G)
};

struct ItemSlot {
    ItemId id = ItemId::None;
    float cooldown = 0.0f;
    float maxCooldown = 0.0f;
};

struct Champion {
    int id = 0;
    bool isPlayer = false;
    bool isJungler = false;
    Team team = Team::Blue;
    Lane assignedLane = Lane::Mid;
    ChampClass archetype = ChampClass::Vanguard;
    std::string name;

    Vec2 pos{};
    Vec2 aimDir{1.0f, -1.0f};
    float radius = 22.0f;

    // Stats
    int level = 1;
    float xp = 0.0f;
    float xpToNext = 100.0f;
    int gold = 500;
    int kills = 0;
    int deaths = 0;
    int assists = 0;
    int cs = 0;

    float hp = 680.0f;
    float maxHp = 680.0f;
    float mana = 350.0f;
    float maxMana = 350.0f;
    float moveSpeed = 235.0f;
    float attackDamage = 62.0f;
    float abilityPower = 20.0f;
    float attackRange = 95.0f;
    float attackSpeed = 1.0f; // attacks per second

    // Timers & state
    float aaCooldown = 0.0f;
    float cdQ = 0.0f, maxCdQ = 5.0f;
    float cdW = 0.0f, maxCdW = 8.0f;
    float cdE = 0.0f, maxCdE = 10.0f;
    float cdR = 0.0f, maxCdR = 24.0f;
    float cdFlash = 0.0f, maxCdFlash = 30.0f;
    float cdSummoner = 0.0f, maxCdSummoner = 25.0f;
    float cdWard = 0.0f, maxCdWard = 35.0f;

    float shield = 0.0f;
    float shieldTimer = 0.0f;
    float stunTimer = 0.0f;
    float slowTimer = 0.0f;
    float spinTimer = 0.0f;
    float recallTimer = 0.0f;
    float cdTp = 0.0f, maxCdTp = 45.0f;
    float tpTimer = 0.0f;
    bool tpSelecting = false;
    int tpTargetTowerId = -1;
    float respawnTimer = 0.0f;
    float hitFlashTimer = 0.0f;
    bool alive = true;
    bool inBrush = false;
    bool stealthed = false;

    // Timed jungle buffs
    float blueBuffTimer = 0.0f;   // Mana regen + CDR
    float redBuffTimer = 0.0f;    // Bonus AD + HP regen
    float drakeBuffTimer = 0.0f;  // Team AD/AP + move speed
    float heraldBuffTimer = 0.0f; // Bonus tower damage
    float baronBuffTimer = 0.0f;  // Empowers nearby allied minions
    float hasteTimer = 0.0f;      // Dota Haste rune (+95 move speed)
    float ddTimer = 0.0f;         // Dota Double Damage rune (2x AA)

    // Item upgrade counts
    int swordTier = 0;
    int tomeTier = 0;
    int armorTier = 0;

    // 6-slot inventory & active items
    std::array<ItemSlot, 6> items{};
    float bkbTimer = 0.0f;
    float cdBuyback = 0.0f;
    float maxCdBuyback = 90.0f;
    bool shopOpen = false;
    int shopCursor = 0;

    // Tower aggro & assist tracking
    float lastHitEnemyChampTime = -100.0f;
    std::vector<std::pair<int, float>> recentAttackers;

    // Hades-Style Level-Up Boons (Lvl 6 / 11 / 16)
    std::array<int, 3> boonRanks{}; // [0]=ChainLightningAA, [1]=VampiricAbilities, [2]=CooldownDash
    bool boonDraftOpen = false;
    int boonCursor = 0;
    int pendingBoonDrafts = 0;

    // Shadow of War Nemesis Rival
    bool isNemesis = false;
    int nemesisBounty = 0;
    int nemesisKillsOnPlayer = 0;

    // Multi-Kill streak tracking (10s window)
    int multiKillCount = 0;
    float multiKillTimer = 0.0f;
};

enum class BoonId : uint8_t {
    ChainLightningAA = 0,
    VampiricAbilities = 1,
    CooldownDash = 2
};

struct LightningArc {
    Vec2 from{};
    Vec2 to{};
    float timer = 0.22f;
};

struct Projectile {
    int id = 0;
    int ownerId = -1;
    Team team = Team::Blue;
    Vec2 pos{};
    Vec2 vel{};
    float radius = 9.0f;
    float damage = 60.0f;
    float life = 1.2f;
    float stunDuration = 0.0f;
    float slowDuration = 0.0f;
    bool piercing = false;
    bool isUlt = false;
    bool canDeny = false;
    bool isAutoAttack = false;
    bool isCrit = false;
    uint32_t color = 0x38BDF8FF;
    std::vector<int> hitIds;
};

struct ZoneEffect {
    int ownerId = -1;
    Team team = Team::Blue;
    Vec2 pos{};
    float radius = 110.0f;
    float timer = 1.5f;
    float tickTimer = 0.0f;
    float dps = 70.0f;
    uint32_t color = 0xA855F7FF;
};

struct FloatingText {
    Vec2 pos{};
    std::string text;
    float timer = 0.9f;
    uint32_t color = 0xFFFFFFFF;
};

enum class RuneType : uint8_t { DoubleDamage = 0, Haste = 1, Regen = 2 };

struct RiverRune {
    RuneType type = RuneType::DoubleDamage;
    Vec2 pos{};
    bool active = false;
};

struct Ward {
    int id = 0;
    Team team = Team::Blue;
    Vec2 pos{};
    float timer = 60.0f;
    float visionRadius = 380.0f;
};

struct Achievement {
    std::string id;
    std::string title;
    std::string desc;
    bool unlocked = false;
};

struct AchievementToast {
    std::string title;
    std::string desc;
    float timer = 4.0f;
    float maxTimer = 4.0f;
};

struct AnnouncerBanner {
    std::string headline;
    std::string subtext;
    uint32_t color = 0xFACC15FF;
    float timer = 3.2f;
    float maxTimer = 3.2f;
};

struct MvpSummary {
    int championId = -1;
    Team team = Team::Blue;
    std::string name;
    int kills = 0;
    int deaths = 0;
    int assists = 0;
    int cs = 0;
    int gold = 0;
    int score = 0;
    std::string statLine;
};

struct ChampMastery {
    int games = 0;
    int wins = 0;
    int kills = 0;
};

struct CareerStats {
    int summonerXp = 0;
    int matchesPlayed = 0;
    int wins = 0;
    int totalKills = 0;
    int totalDeaths = 0;
    int totalCs = 0;
    int totalTowers = 0;
    int totalEpics = 0;
    std::array<ChampMastery, 6> mastery{};

    int summonerLevel() const { return 1 + summonerXp / 250; }
    int xpIntoLevel() const { return summonerXp % 250; }
    int xpForNextLevel() const { return 250; }
    bool hasPerkLvl3() const { return summonerLevel() >= 3; }
    bool hasPerkLvl5() const { return summonerLevel() >= 5; }
    bool hasPerkLvl10() const { return summonerLevel() >= 10; }
    const ChampMastery& champMastery(ChampClass cls) const {
        return mastery[static_cast<size_t>(cls) % 6];
    }
    int champMasteryTier(ChampClass cls) const {
        const auto& m = champMastery(cls);
        int pts = m.wins * 3 + m.kills + m.games;
        if (pts >= 25) return 3;
        if (pts >= 10) return 2;
        if (pts >= 3) return 1;
        return 0;
    }
};

struct InputState {
    Vec2 move{0.0f, 0.0f};
    Vec2 aim{0.0f, 0.0f};
    bool hasAim = false;
    bool attack = false;
    bool q = false;
    bool w = false;
    bool e = false;
    bool r = false;
    bool flash = false;
    bool summoner = false;
    bool ward = false;
    bool recall = false;
    bool tp = false;
    int tpCycle = 0; // -1 prev tower, +1 next tower
    bool buy1 = false;
    bool buy2 = false;
    bool buy3 = false;
    bool shopToggle = false;
    int shopCycle = 0; // -1 prev item, +1 next item
    bool shopBuy = false;
    bool useItem1 = false;
    bool useItem2 = false;
    bool buyback = false;
    bool scoreboardToggle = false;
    int boonCycle = 0; // -1 prev boon, +1 next boon
    bool boonConfirm = false;
    bool pauseToggle = false;
    int menuCycle = 0; // -1 prev/up, +1 next/down
    bool menuConfirm = false;
    bool menuBack = false;
};

} // namespace ln
