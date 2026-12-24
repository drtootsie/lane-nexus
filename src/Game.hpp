#pragma once

#include "Map.hpp"
#include "Types.hpp"
#include <string>
#include <vector>

namespace ln {

enum class GamePhase : uint8_t {
    Title = 0,
    ChampSelect = 1,
    Playing = 2,
    Victory = 3,
    Defeat = 4
};

enum class MatchMode : uint8_t {
    Mode3v3 = 0,
    Mode5v5 = 1,
    Mode4v4 = 2
};

enum class BotDifficulty : uint8_t {
    Casual = 0,
    Normal = 1,
    Hard = 2
};

class Game {
public:
    Game();

    void startMatch(ChampClass playerClass, Lane playerLane);
    void startMatch(ChampClass playerClass, Lane playerLane, MatchMode mode);
    void startMatch(ChampClass playerClass, Lane playerLane, MatchMode mode,
                    BotDifficulty diff, MapVariant mapVar);
    void returnToTitle();
    void update(float dt, const InputState& input);

    GamePhase phase() const { return phase_; }
    MatchMode matchMode() const { return matchMode_; }
    BotDifficulty botDifficulty() const { return botDifficulty_; }
    MapVariant mapVariant() const { return map_.variant(); }
    int titleCursor() const { return titleCursor_; }
    bool pauseOpen() const { return pauseOpen_; }
    int pauseCursor() const { return pauseCursor_; }
    int endCursor() const { return endCursor_; }
    const Map& map() const { return map_; }
    const std::vector<Champion>& champions() const { return champions_; }
    const std::vector<Minion>& minions() const { return minions_; }
    const std::vector<Tower>& towers() const { return towers_; }
    const std::vector<JungleCamp>& jungle() const { return jungle_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const std::vector<ZoneEffect>& zones() const { return zones_; }
    const std::vector<FloatingText>& popups() const { return popups_; }
    const std::vector<RiverRune>& runes() const { return runes_; }
    const std::vector<Ward>& wards() const { return wards_; }
    const std::vector<Achievement>& achievements() const { return achievements_; }
    const std::vector<AchievementToast>& toasts() const { return toasts_; }
    const std::vector<AnnouncerBanner>& banners() const { return banners_; }
    const std::vector<LightningArc>& lightningArcs() const { return lightningArcs_; }
    const CareerStats& career() const { return career_; }
    const MvpSummary& lastMatchMvp() const { return lastMatchMvp_; }
    bool scoreboardOpen() const { return scoreboardOpen_; }
    int lastMatchXpEarned() const { return lastMatchXpEarned_; }
    float shakeIntensity() const { return shakeIntensity_; }
    float shakeTimer() const { return shakeTimer_; }
    const RumbleRequest& pendingRumble() const { return pendingRumble_; }
    RumbleRequest consumeRumble();
    const AudioSettings& audioSettings() const { return audioSettings_; }
    const std::vector<SoundEvent>& pendingSounds() const { return pendingSounds_; }
    std::vector<SoundEvent> consumeSounds();
    int unlockedAchievementCount() const;
    void setSavePath(const std::string& path);
    bool isVisibleToTeam(Vec2 pos, Team team) const;

    const Champion* player() const;
    Champion* mutablePlayer();
    std::vector<Minion>& mutableMinions() { return minions_; }
    std::vector<Champion>& mutableChampions() { return champions_; }
    std::vector<JungleCamp>& mutableJungle() { return jungle_; }
    std::vector<Tower>& mutableTowers() { return towers_; }
    std::vector<int> aliveAlliedTowerIds(Team team) const;
    const Tower* findTowerById(int id) const;
    static std::string towerLabel(const Tower& t);
    static int buybackCost(int level);
    static int itemCost(ItemId id);
    static std::string itemShortName(ItemId id);
    static std::string itemName(ItemId id);
    static bool isActiveItem(ItemId id);
    static float lifestealRatio(const Champion& c);
    static int critChancePct(const Champion& c);
    static float spellVampRatio(const Champion& c);
    static std::string boonName(BoonId id);
    static std::string boonDesc(BoonId id);
    float matchTime() const { return matchTime_; }
    int blueKills() const { return blueKills_; }
    int redKills() const { return redKills_; }
    int blueTowersLeft() const;
    int redTowersLeft() const;

    // Champ select & title state
    ChampClass selectedClass = ChampClass::Vanguard;
    Lane selectedLane = Lane::Mid;
    MatchMode selectedMode = MatchMode::Mode3v3;
    BotDifficulty selectedDifficulty = BotDifficulty::Normal;
    MapVariant selectedMap = MapVariant::Classic;

private:
    void spawnChampion(bool isPlayer, Team team, Lane lane, ChampClass cls, bool isJungler = false);
    void applySummonerPerks(Champion& c) const;
    void spawnMinionWave();
    void updateChampion(Champion& c, float dt, const InputState* playerInput);
    void computeAiInput(const Champion& c, InputState& outInput);
    void performAutoAttack(Champion& c);
    void castQ(Champion& c);
    void castW(Champion& c);
    void castE(Champion& c);
    void castR(Champion& c);
    void castFlash(Champion& c);
    void castSummoner(Champion& c);
    void castWard(Champion& c);
    void tryBuyUpgrade(Champion& c, int slot);
    void tryBuyShopCursor(Champion& c);
    void tryBuyItem(Champion& c, ItemId id);
    void useActiveItem(Champion& c, int activeIndex);
    bool tryBuyback(Champion& c);

    void updateMinions(float dt);
    void updateTowers(float dt);
    void updateJungle(float dt);
    void updateProjectiles(float dt);
    void updateZones(float dt);
    void updateRunes(float dt);
    void updatePopups(float dt);

    void applyDamageToChampion(Champion& target, float dmg, int attackerChampId, Team attackerTeam, bool isAbility = false);
    void applyDamageToMinion(Minion& m, float dmg, int attackerChampId, bool isAbility = false);
    void applyDamageToTower(Tower& t, float dmg, int attackerChampId);
    void applyDamageToJungle(JungleCamp& j, float dmg, int attackerChampId, bool isAbility = false);
    void triggerChainLightning(Champion& caster, Vec2 impactPos, int primaryTargetId, float aaDmg);
    void triggerCooldownDash(Champion& caster);
    void triggerCameraShake(float intensity, float duration);
    void triggerRumble(float lowFreq, float highFreq, uint32_t durationMs);
    void pushSound(SoundEvent ev);
    void applyBoonChoice(Champion& c, BoonId id);
    void updateStealth();
    void awardXpNear(Vec2 pos, Team team, float amount);
    void addPopup(Vec2 pos, const std::string& text, uint32_t color);
    void initAchievements();
    void loadAchievements();
    void saveAchievements() const;
    void loadCareer();
    void saveCareer() const;
    MvpSummary computeMvp(Team winningTeam) const;
    void recordMatchEnd(bool victory);
    void unlockAchievement(const std::string& id);

    Champion* findChampById(int id);
    Vec2 findNearestEnemyTarget(Vec2 pos, Team myTeam, float range) const;

    Map map_;
    GamePhase phase_ = GamePhase::Title;
    MatchMode matchMode_ = MatchMode::Mode4v4;
    BotDifficulty botDifficulty_ = BotDifficulty::Normal;
    int titleCursor_ = 0;
    bool pauseOpen_ = false;
    int pauseCursor_ = 0;
    int endCursor_ = 0;
    float matchTime_ = 0.0f;
    float waveTimer_ = 2.5f;
    float runeTimer_ = 20.0f;
    float passiveGoldTimer_ = 0.0f;
    int nextEntityId_ = 1;
    int blueKills_ = 0;
    int redKills_ = 0;
    bool baronSpawned_ = false;
    bool firstBloodClaimed_ = false;
    bool matchRecorded_ = false;
    bool scoreboardOpen_ = false;
    int playerJungleClears_ = 0;
    int playerRunesCollected_ = 0;
    int matchEpicsSlain_ = 0;
    int matchRedTowersDown_ = 0;
    int lastMatchXpEarned_ = 0;
    float shakeIntensity_ = 0.0f;
    float shakeTimer_ = 0.0f;
    RumbleRequest pendingRumble_{};
    AudioSettings audioSettings_{};
    std::vector<SoundEvent> pendingSounds_;
    std::string savePath_;
    std::string careerPath_;
    CareerStats career_;
    MvpSummary lastMatchMvp_;

    std::vector<Champion> champions_;
    std::vector<Minion> minions_;
    std::vector<Tower> towers_;
    std::vector<JungleCamp> jungle_;
    std::vector<Projectile> projectiles_;
    std::vector<ZoneEffect> zones_;
    std::vector<FloatingText> popups_;
    std::vector<RiverRune> runes_;
    std::vector<Ward> wards_;
    std::vector<Achievement> achievements_;
    std::vector<AchievementToast> toasts_;
    std::vector<AnnouncerBanner> banners_;
    std::vector<LightningArc> lightningArcs_;
};

} // namespace ln
