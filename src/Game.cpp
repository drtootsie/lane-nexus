#include "Game.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>

namespace ln {

Game::Game() {
    map_.createInitialTowers(towers_);
    map_.createInitialJungle(jungle_);
    initAchievements();
}

void Game::startMatch(ChampClass playerClass, Lane playerLane) {
    startMatch(playerClass, playerLane, MatchMode::Mode4v4, selectedDifficulty, selectedMap);
}

void Game::startMatch(ChampClass playerClass, Lane playerLane, MatchMode mode) {
    startMatch(playerClass, playerLane, mode, selectedDifficulty, selectedMap);
}

void Game::startMatch(ChampClass playerClass, Lane playerLane, MatchMode mode,
                      BotDifficulty diff, MapVariant mapVar) {
    selectedClass = playerClass;
    selectedLane = playerLane;
    matchMode_ = mode;
    botDifficulty_ = diff;
    selectedDifficulty = diff;
    selectedMap = mapVar;
    map_.setVariant(mapVar);
    phase_ = GamePhase::Playing;
    pauseOpen_ = false;
    pauseCursor_ = 0;
    endCursor_ = 0;
    matchTime_ = 0.0f;
    waveTimer_ = 2.0f;
    runeTimer_ = 20.0f;
    passiveGoldTimer_ = 0.0f;
    nextEntityId_ = 1;
    blueKills_ = 0;
    redKills_ = 0;
    baronSpawned_ = false;
    firstBloodClaimed_ = false;
    matchRecorded_ = false;
    scoreboardOpen_ = false;
    playerJungleClears_ = 0;
    playerRunesCollected_ = 0;
    matchEpicsSlain_ = 0;
    matchRedTowersDown_ = 0;
    lastMatchXpEarned_ = 0;
    shakeIntensity_ = 0.0f;
    shakeTimer_ = 0.0f;
    pendingRumble_ = {};
    lastMatchMvp_ = MvpSummary{};

    champions_.clear();
    minions_.clear();
    projectiles_.clear();
    zones_.clear();
    popups_.clear();
    runes_.clear();
    wards_.clear();
    banners_.clear();
    lightningArcs_.clear();
    map_.createInitialTowers(towers_);
    map_.createInitialJungle(jungle_);

    // Spawn Blue Team (Player + 2 AI allies in other lanes)
    spawnChampion(true, Team::Blue, playerLane, playerClass);
    int aiIdx = 0;
    for (int l = 0; l < 3; ++l) {
        Lane lane = static_cast<Lane>(l);
        if (lane == playerLane) continue;
        ChampClass cls = static_cast<ChampClass>((static_cast<int>(playerClass) + 1 + aiIdx) % 6);
        spawnChampion(false, Team::Blue, lane, cls);
        aiIdx++;
    }

    // Spawn Red Team (3 lane AI champions) + optional Jungler (4v4/5v5) + Support (5v5)
    if (mode != MatchMode::Mode3v3) {
        spawnChampion(false, Team::Blue, Lane::Mid,
                      static_cast<ChampClass>((static_cast<int>(playerClass) + 4) % 6), true);
    }
    if (mode == MatchMode::Mode5v5) {
        spawnChampion(false, Team::Blue, Lane::Bot,
                      static_cast<ChampClass>((static_cast<int>(playerClass) + 3) % 6));
    }
    spawnChampion(false, Team::Red, Lane::Top, ChampClass::Titan);
    spawnChampion(false, Team::Red, Lane::Mid, ChampClass::Arcanist);
    spawnChampion(false, Team::Red, Lane::Bot, ChampClass::Frost);
    if (mode != MatchMode::Mode3v3) {
        spawnChampion(false, Team::Red, Lane::Mid, ChampClass::Shadow, true);
    }
    if (mode == MatchMode::Mode5v5) {
        spawnChampion(false, Team::Red, Lane::Bot, ChampClass::Vanguard);
    }
    if (mapVar == MapVariant::Blitz) {
        for (auto& ch : champions_) {
            ch.gold += 200;
        }
    }
}

void Game::returnToTitle() {
    phase_ = GamePhase::Title;
    pauseOpen_ = false;
    pauseCursor_ = 0;
    scoreboardOpen_ = false;
}

void Game::spawnChampion(bool isPlayer, Team team, Lane lane, ChampClass cls, bool isJungler) {
    Champion c;
    c.id = nextEntityId_++;
    c.isPlayer = isPlayer;
    c.isJungler = isJungler;
    c.team = team;
    c.assignedLane = lane;
    c.archetype = cls;
    c.pos = (team == Team::Blue) ? map_.blueBase() : map_.redBase();
    // Slight offset in base so allies don't stack
    c.pos.x += (static_cast<int>(lane) - 1) * 45.0f;
    c.pos.y += (static_cast<int>(lane) - 1) * 45.0f;
    c.aimDir = (team == Team::Blue) ? Vec2{0.707f, -0.707f} : Vec2{-0.707f, 0.707f};

    if (cls == ChampClass::Vanguard) {
        c.name = isPlayer ? "Garen-X" : "Vanguard";
        c.maxHp = 780.0f; c.maxMana = 300.0f; c.moveSpeed = 245.0f;
        c.attackDamage = 68.0f; c.abilityPower = 15.0f; c.attackRange = 85.0f; c.attackSpeed = 1.05f;
        c.maxCdQ = 5.0f; c.maxCdW = 9.0f; c.maxCdE = 8.0f; c.maxCdR = 22.0f;
    } else if (cls == ChampClass::Arcanist) {
        c.name = isPlayer ? "Lux-X" : "Arcanist";
        c.maxHp = 580.0f; c.maxMana = 460.0f; c.moveSpeed = 230.0f;
        c.attackDamage = 48.0f; c.abilityPower = 45.0f; c.attackRange = 245.0f; c.attackSpeed = 0.95f;
        c.maxCdQ = 4.5f; c.maxCdW = 8.5f; c.maxCdE = 9.5f; c.maxCdR = 20.0f;
    } else if (cls == ChampClass::Ranger) {
        c.name = isPlayer ? "Ez-X" : "Ranger";
        c.maxHp = 610.0f; c.maxMana = 380.0f; c.moveSpeed = 250.0f;
        c.attackDamage = 64.0f; c.abilityPower = 20.0f; c.attackRange = 265.0f; c.attackSpeed = 1.25f;
        c.maxCdQ = 3.5f; c.maxCdW = 8.0f; c.maxCdE = 7.5f; c.maxCdR = 20.0f;
    } else if (cls == ChampClass::Shadow) {
        c.name = isPlayer ? "Zed-X" : "Shadow";
        c.maxHp = 620.0f; c.maxMana = 320.0f; c.moveSpeed = 275.0f;
        c.attackDamage = 76.0f; c.abilityPower = 10.0f; c.attackRange = 92.0f; c.attackSpeed = 1.20f;
        c.maxCdQ = 3.5f; c.maxCdW = 7.0f; c.maxCdE = 6.5f; c.maxCdR = 18.0f;
    } else if (cls == ChampClass::Titan) {
        c.name = isPlayer ? "Malph-X" : "Titan";
        c.maxHp = 940.0f; c.maxMana = 340.0f; c.moveSpeed = 225.0f;
        c.attackDamage = 58.0f; c.abilityPower = 35.0f; c.attackRange = 85.0f; c.attackSpeed = 0.90f;
        c.maxCdQ = 5.5f; c.maxCdW = 9.0f; c.maxCdE = 7.5f; c.maxCdR = 22.0f;
    } else { // Frost
        c.name = isPlayer ? "Ashe-X" : "Frost";
        c.maxHp = 590.0f; c.maxMana = 410.0f; c.moveSpeed = 242.0f;
        c.attackDamage = 60.0f; c.abilityPower = 30.0f; c.attackRange = 260.0f; c.attackSpeed = 1.18f;
        c.maxCdQ = 4.0f; c.maxCdW = 8.5f; c.maxCdE = 9.0f; c.maxCdR = 22.0f;
    }
    c.hp = c.maxHp;
    c.mana = c.maxMana;
    if (isPlayer) {
        applySummonerPerks(c);
    }
    champions_.push_back(c);
}

void Game::applySummonerPerks(Champion& c) const {
    if (career_.hasPerkLvl3()) {
        c.gold += 100;
    }
    if (career_.hasPerkLvl5()) {
        c.maxHp += 80.0f;
        c.hp = c.maxHp;
        c.attackDamage += 5.0f;
    }
    if (career_.hasPerkLvl10()) {
        c.moveSpeed += 15.0f;
        c.abilityPower += 8.0f;
    }
}

const Champion* Game::player() const {
    for (const auto& c : champions_) {
        if (c.isPlayer) return &c;
    }
    return nullptr;
}

Champion* Game::mutablePlayer() {
    for (auto& c : champions_) {
        if (c.isPlayer) return &c;
    }
    return nullptr;
}

std::vector<int> Game::aliveAlliedTowerIds(Team team) const {
    std::vector<int> ids;
    for (const auto& t : towers_) {
        if (t.alive && t.team == team) ids.push_back(t.id);
    }
    return ids;
}

const Tower* Game::findTowerById(int id) const {
    for (const auto& t : towers_) {
        if (t.id == id) return &t;
    }
    return nullptr;
}

std::string Game::towerLabel(const Tower& t) {
    if (t.tier == 4) return "NEXUS";
    const char* laneStr = (t.lane == Lane::Top) ? "TOP" : (t.lane == Lane::Mid ? "MID" : "BOT");
    if (t.tier == 3) return std::string(laneStr) + " INHIB";
    return std::string(laneStr) + " T" + std::to_string(t.tier);
}

int Game::blueTowersLeft() const {
    int count = 0;
    for (const auto& t : towers_) if (t.alive && t.team == Team::Blue) count++;
    return count;
}

int Game::redTowersLeft() const {
    int count = 0;
    for (const auto& t : towers_) if (t.alive && t.team == Team::Red) count++;
    return count;
}

void Game::update(float dt, const InputState& input) {
    if (phase_ == GamePhase::Title) {
        if (input.menuCycle != 0) {
            titleCursor_ = (titleCursor_ + (input.menuCycle % 3) + 3) % 3;
            pushSound(SoundEvent::UiMove);
        }
        if (input.menuConfirm) {
            pushSound(SoundEvent::UiConfirm);
            if (titleCursor_ == 0) {
                selectedMode = MatchMode::Mode3v3;
                startMatch(selectedClass, selectedLane, selectedMode);
            } else if (titleCursor_ == 1) {
                selectedMode = MatchMode::Mode5v5;
                startMatch(selectedClass, selectedLane, selectedMode);
            } else {
                phase_ = GamePhase::ChampSelect;
            }
        }
        return;
    }

    if (phase_ == GamePhase::ChampSelect) {
        if (input.menuBack) {
            returnToTitle();
        }
        return;
    }

    if (phase_ == GamePhase::Victory || phase_ == GamePhase::Defeat) {
        if (input.menuCycle != 0) {
            endCursor_ = (endCursor_ + (input.menuCycle % 3) + 3) % 3;
            pushSound(SoundEvent::UiMove);
        }
        if (input.menuConfirm) {
            pushSound(SoundEvent::UiConfirm);
            if (endCursor_ == 0) {
                startMatch(selectedClass, selectedLane, matchMode_, botDifficulty_, map_.variant());
            } else if (endCursor_ == 1) {
                phase_ = GamePhase::ChampSelect;
            } else {
                returnToTitle();
            }
        }
        return;
    }

    if (phase_ != GamePhase::Playing) return;

    if (pauseOpen_) {
        if (input.pauseToggle || input.menuBack) {
            pauseOpen_ = false;
            pushSound(SoundEvent::UiMove);
            return;
        }
        if (input.menuCycle != 0) {
            pauseCursor_ = (pauseCursor_ + (input.menuCycle % 5) + 5) % 5;
            pushSound(SoundEvent::UiMove);
        }
        if (input.menuConfirm) {
            pushSound(SoundEvent::UiConfirm);
            if (pauseCursor_ == 0) {
                pauseOpen_ = false;
            } else if (pauseCursor_ == 1) {
                pauseOpen_ = false;
                startMatch(selectedClass, selectedLane, matchMode_, botDifficulty_, map_.variant());
            } else if (pauseCursor_ == 2) {
                returnToTitle();
            } else if (pauseCursor_ == 3) {
                if (audioSettings_.sfxVolumePct >= 100) audioSettings_.sfxVolumePct = 0;
                else if (audioSettings_.sfxVolumePct == 0) audioSettings_.sfxVolumePct = 50;
                else audioSettings_.sfxVolumePct = 100;
            } else {
                if (audioSettings_.bgmVolumePct == 60) audioSettings_.bgmVolumePct = 100;
                else if (audioSettings_.bgmVolumePct >= 100) audioSettings_.bgmVolumePct = 0;
                else if (audioSettings_.bgmVolumePct == 0) audioSettings_.bgmVolumePct = 30;
                else audioSettings_.bgmVolumePct = 60;
            }
        }
        return;
    }

    if (input.pauseToggle) {
        pauseOpen_ = true;
        pauseCursor_ = 0;
        scoreboardOpen_ = false;
        if (Champion* p = mutablePlayer()) {
            p->shopOpen = false;
            p->tpSelecting = false;
        }
        return;
    }

    if (input.scoreboardToggle) {
        scoreboardOpen_ = !scoreboardOpen_;
        if (scoreboardOpen_) {
            if (Champion* p = mutablePlayer()) {
                p->shopOpen = false;
                p->tpSelecting = false;
            }
        }
    }

    matchTime_ += dt;
    waveTimer_ -= dt;
    if (waveTimer_ <= 0.0f) {
        spawnMinionWave();
        waveTimer_ = (map_.variant() == MapVariant::Blitz) ? 14.0f : 22.0f;
    }

    passiveGoldTimer_ += dt;
    if (passiveGoldTimer_ >= 1.0f) {
        passiveGoldTimer_ -= 1.0f;
        const int passiveGold = (map_.variant() == MapVariant::Blitz) ? 5 : 3;
        for (auto& c : champions_) c.gold += passiveGold;
    }

    updateStealth();

    for (auto& c : champions_) {
        if (c.isPlayer) {
            updateChampion(c, dt, &input);
        } else {
            InputState aiIn;
            computeAiInput(c, aiIn);
            updateChampion(c, dt, &aiIn);
        }
    }

    updateMinions(dt);
    updateTowers(dt);
    updateJungle(dt);
    updateProjectiles(dt);
    updateZones(dt);
    updateRunes(dt);
    updatePopups(dt);

    if (shakeTimer_ > 0.0f) {
        shakeTimer_ = std::max(0.0f, shakeTimer_ - dt);
        if (shakeTimer_ <= 0.0f) shakeIntensity_ = 0.0f;
    }

    for (auto& w : wards_) {
        w.timer -= dt;
    }
    for (auto& toast : toasts_) {
        toast.timer -= dt;
    }
    for (auto& banner : banners_) {
        banner.timer -= dt;
    }
    for (auto& arc : lightningArcs_) {
        arc.timer -= dt;
    }

    // Cleanup dead minions & expired projectiles/zones/popups
    minions_.erase(std::remove_if(minions_.begin(), minions_.end(),
        [](const Minion& m) { return !m.alive; }), minions_.end());
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile& p) { return p.life <= 0.0f; }), projectiles_.end());
    zones_.erase(std::remove_if(zones_.begin(), zones_.end(),
        [](const ZoneEffect& z) { return z.timer <= 0.0f; }), zones_.end());
    popups_.erase(std::remove_if(popups_.begin(), popups_.end(),
        [](const FloatingText& f) { return f.timer <= 0.0f; }), popups_.end());
    wards_.erase(std::remove_if(wards_.begin(), wards_.end(),
        [](const Ward& w) { return w.timer <= 0.0f; }), wards_.end());
    toasts_.erase(std::remove_if(toasts_.begin(), toasts_.end(),
        [](const AchievementToast& t) { return t.timer <= 0.0f; }), toasts_.end());
    banners_.erase(std::remove_if(banners_.begin(), banners_.end(),
        [](const AnnouncerBanner& b) { return b.timer <= 0.0f; }), banners_.end());
    lightningArcs_.erase(std::remove_if(lightningArcs_.begin(), lightningArcs_.end(),
        [](const LightningArc& a) { return a.timer <= 0.0f; }), lightningArcs_.end());

    // Check Nexus win/loss
    for (const auto& t : towers_) {
        if (t.tier == 4 && !t.alive) {
            phase_ = (t.team == Team::Red) ? GamePhase::Victory : GamePhase::Defeat;
            endCursor_ = 0;
            if (phase_ == GamePhase::Victory) {
                unlockAchievement("5v5_victor");
            }
            recordMatchEnd(phase_ == GamePhase::Victory);
            break;
        }
    }
}

void Game::spawnMinionWave() {
    auto enemyInhibDown = [&](Team myTeam, Lane lane) -> bool {
        for (const auto& t : towers_) {
            if (t.team != myTeam && t.lane == lane && t.tier == 3 && !t.alive) return true;
        }
        return false;
    };

    for (int t = 0; t < 2; ++t) {
        Team team = static_cast<Team>(t);
        Vec2 spawn = (team == Team::Blue) ? map_.blueBase() : map_.redBase();
        for (int l = 0; l < 3; ++l) {
            Lane lane = static_cast<Lane>(l);
            int count = enemyInhibDown(team, lane) ? 6 : 5;
            for (int i = 0; i < count; ++i) {
                Minion m;
                m.id = nextEntityId_++;
                m.team = team;
                m.lane = lane;
                m.isSuper = (i == 5);
                m.isCaster = (!m.isSuper && i >= 3);
                m.pos = spawn + Vec2{static_cast<float>((i - 2) * 26), static_cast<float>((l - 1) * 22)};
                if (m.isSuper) {
                    m.radius = 20.0f;
                    m.maxHp = 680.0f;
                    m.attackDamage = 48.0f;
                    m.attackRange = 65.0f;
                } else {
                    m.maxHp = m.isCaster ? 185.0f : 310.0f;
                    m.attackDamage = m.isCaster ? 28.0f : 19.0f;
                    m.attackRange = m.isCaster ? 185.0f : 55.0f;
                }
                m.hp = m.maxHp;
                m.speed = 135.0f;
                minions_.push_back(m);
            }
        }
    }
}

void Game::updateChampion(Champion& c, float dt, const InputState* in) {
    c.cdBuyback = std::max(0.0f, c.cdBuyback - dt);
    if (c.multiKillTimer > 0.0f) {
        c.multiKillTimer = std::max(0.0f, c.multiKillTimer - dt);
        if (c.multiKillTimer <= 0.0f) {
            c.multiKillCount = 0;
        }
    }
    for (auto& slot : c.items) {
        slot.cooldown = std::max(0.0f, slot.cooldown - dt);
    }

    if (!c.alive) {
        if (in && in->buyback) {
            tryBuyback(c);
            return;
        }
        c.respawnTimer -= dt;
        if (c.respawnTimer <= 0.0f) {
            c.alive = true;
            c.hp = c.maxHp;
            c.mana = c.maxMana;
            c.pos = (c.team == Team::Blue) ? map_.blueBase() : map_.redBase();
            c.stunTimer = 0.0f;
            c.slowTimer = 0.0f;
            c.bkbTimer = 0.0f;
            c.recallTimer = 0.0f;
            c.tpTimer = 0.0f;
            c.tpSelecting = false;
            c.tpTargetTowerId = -1;
            c.shopOpen = false;
        }
        return;
    }

    // Cooldowns, buffs & regen
    float cdrMult = (c.blueBuffTimer > 0.0f ? 1.35f : 1.0f) +
                    0.20f * static_cast<float>(c.boonRanks[static_cast<size_t>(BoonId::CooldownDash)]);
    c.aaCooldown = std::max(0.0f, c.aaCooldown - dt);
    c.cdQ = std::max(0.0f, c.cdQ - dt * cdrMult);
    c.cdW = std::max(0.0f, c.cdW - dt * cdrMult);
    c.cdE = std::max(0.0f, c.cdE - dt * cdrMult);
    c.cdR = std::max(0.0f, c.cdR - dt * cdrMult);
    c.cdFlash = std::max(0.0f, c.cdFlash - dt);
    c.cdSummoner = std::max(0.0f, c.cdSummoner - dt);
    c.cdWard = std::max(0.0f, c.cdWard - dt);
    c.cdTp = std::max(0.0f, c.cdTp - dt);
    c.stunTimer = std::max(0.0f, c.stunTimer - dt);
    c.slowTimer = std::max(0.0f, c.slowTimer - dt);
    c.blueBuffTimer = std::max(0.0f, c.blueBuffTimer - dt);
    c.redBuffTimer = std::max(0.0f, c.redBuffTimer - dt);
    c.drakeBuffTimer = std::max(0.0f, c.drakeBuffTimer - dt);
    c.heraldBuffTimer = std::max(0.0f, c.heraldBuffTimer - dt);
    c.baronBuffTimer = std::max(0.0f, c.baronBuffTimer - dt);
    c.hasteTimer = std::max(0.0f, c.hasteTimer - dt);
    c.ddTimer = std::max(0.0f, c.ddTimer - dt);
    c.hitFlashTimer = std::max(0.0f, c.hitFlashTimer - dt);
    c.bkbTimer = std::max(0.0f, c.bkbTimer - dt);

    float manaRegen = 6.5f + c.level * 0.6f + (c.blueBuffTimer > 0.0f ? 20.0f : 0.0f);
    c.mana = std::min(c.maxMana, c.mana + manaRegen * dt);

    if (c.shieldTimer > 0.0f) {
        c.shieldTimer -= dt;
        if (c.shieldTimer <= 0.0f) c.shield = 0.0f;
    }

    // Base fountain healing
    Vec2 base = (c.team == Team::Blue) ? map_.blueBase() : map_.redBase();
    if (dist(c.pos, base) < 220.0f) {
        c.hp = std::min(c.maxHp, c.hp + 95.0f * dt);
        c.mana = std::min(c.maxMana, c.mana + 95.0f * dt);
    } else {
        float hpRegen = 2.5f + c.armorTier * 2.5f + (c.redBuffTimer > 0.0f ? 12.0f : 0.0f);
        c.hp = std::min(c.maxHp, c.hp + hpRegen * dt);
    }

    // Whirlwind spin (Vanguard E)
    if (c.spinTimer > 0.0f) {
        float prevTick = std::floor(c.spinTimer * 4.0f);
        c.spinTimer -= dt;
        float nextTick = std::floor(c.spinTimer * 4.0f);
        if (nextTick < prevTick) {
            float spinDmg = 34.0f + c.attackDamage * 0.45f;
            for (auto& m : minions_) {
                if (m.alive && m.team != c.team && dist(c.pos, m.pos) < 125.0f) {
                    applyDamageToMinion(m, spinDmg, c.id, true);
                }
            }
            for (auto& e : champions_) {
                if (e.alive && e.team != c.team && dist(c.pos, e.pos) < 125.0f) {
                    applyDamageToChampion(e, spinDmg, c.id, c.team, true);
                }
            }
            for (auto& j : jungle_) {
                if (j.alive && dist(c.pos, j.pos) < 125.0f) {
                    applyDamageToJungle(j, spinDmg, c.id, true);
                }
            }
        }
    }

    if (!in || c.stunTimer > 0.0f) return;

    bool suppressAttack = false;
    bool suppressE = false;

    // Hades-Style Level-Up Boon Draft (1-of-3 gamepad augment modal)
    if (c.boonDraftOpen) {
        if (in->boonCycle != 0) {
            c.boonCursor = (c.boonCursor + in->boonCycle + 3) % 3;
        }
        if (in->boonConfirm) {
            applyBoonChoice(c, static_cast<BoonId>(c.boonCursor));
            c.pendingBoonDrafts = std::max(0, c.pendingBoonDrafts - 1);
            if (c.pendingBoonDrafts == 0) {
                c.boonDraftOpen = false;
            } else {
                c.boonCursor = 0;
            }
        }
        if (in->attack) {
            suppressAttack = true;
        }
    }

    // Town Portal Scroll (TP) target selection & channel
    if (c.tpSelecting) {
        std::vector<int> alliedIds = aliveAlliedTowerIds(c.team);
        if (alliedIds.empty()) {
            c.tpSelecting = false;
        } else {
            auto it = std::find(alliedIds.begin(), alliedIds.end(), c.tpTargetTowerId);
            if (it == alliedIds.end()) {
                c.tpTargetTowerId = alliedIds.front();
                it = alliedIds.begin();
            }
            if (in->tpCycle != 0) {
                size_t idx = static_cast<size_t>(std::distance(alliedIds.begin(), it));
                size_t n = alliedIds.size();
                idx = (in->tpCycle > 0) ? ((idx + 1) % n) : ((idx + n - 1) % n);
                c.tpTargetTowerId = alliedIds[idx];
            }
            if (in->e || in->move.lenSq() > 0.05f) {
                c.tpSelecting = false;
                if (in->e) suppressE = true;
            } else if (in->tp || in->attack) {
                c.tpSelecting = false;
                c.tpTimer = 2.5f;
                c.recallTimer = 0.0f;
                addPopup(c.pos, "TP CHANNEL...", 0x38BDF8FF);
                if (in->attack) suppressAttack = true;
            }
        }
    } else if (in->tp && c.tpTimer <= 0.0f) {
        if (c.cdTp <= 0.0f) {
            std::vector<int> alliedIds = aliveAlliedTowerIds(c.team);
            if (!alliedIds.empty()) {
                int bestId = alliedIds.front();
                int bestTier = 99;
                for (int id : alliedIds) {
                    if (const Tower* t = findTowerById(id)) {
                        if (t->lane == c.assignedLane && t->tier < bestTier) {
                            bestTier = t->tier;
                            bestId = id;
                        }
                    }
                }
                c.tpSelecting = true;
                c.tpTargetTowerId = bestId;
                if (c.isPlayer) scoreboardOpen_ = false;
            }
        } else {
            addPopup(c.pos, "TP ON CD", 0x94A3B8FF);
        }
    }

    // 6-Slot Shop toggle & navigation
    if (in->shopToggle) {
        c.shopOpen = !c.shopOpen;
        if (c.shopOpen) {
            c.tpSelecting = false;
            if (c.isPlayer) scoreboardOpen_ = false;
        }
    }
    if (c.shopOpen) {
        if (in->shopCycle != 0) {
            c.shopCursor = (c.shopCursor + in->shopCycle + 8) % 8;
        }
        if (in->shopBuy) {
            tryBuyShopCursor(c);
        }
        if (in->e) {
            c.shopOpen = false;
            suppressE = true;
        }
        if (in->attack) {
            suppressAttack = true;
        }
    }

    // Shop buys & active items (suppressed while cycling TP towers or browsing shop)
    if (!c.tpSelecting && !c.shopOpen) {
        if (in->buy1) tryBuyUpgrade(c, 1);
        if (in->buy2) tryBuyUpgrade(c, 2);
        if (in->buy3) tryBuyUpgrade(c, 3);
        if (in->useItem1) useActiveItem(c, 0);
        if (in->useItem2) useActiveItem(c, 1);
    }

    // Movement cancels recall and TP channel
    if (in->move.lenSq() > 0.05f) {
        c.recallTimer = 0.0f;
        if (c.tpTimer > 0.0f) {
            c.tpTimer = 0.0f;
            addPopup(c.pos, "TP CANCELLED", 0xF87171FF);
        }
        c.tpSelecting = false;
        Vec2 moveDir = in->move.normalized();
        float spd = (c.moveSpeed + (c.drakeBuffTimer > 0.0f ? 30.0f : 0.0f) +
                     (c.hasteTimer > 0.0f ? 95.0f : 0.0f)) *
                    (c.slowTimer > 0.0f ? 0.62f : 1.0f);
        c.pos += moveDir * (spd * dt);
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
        if (!in->hasAim) {
            c.aimDir = moveDir;
        }
    } else if (in->recall && c.recallTimer <= 0.0f && c.tpTimer <= 0.0f) {
        c.recallTimer = 2.5f;
        addPopup(c.pos, "RECALLING...", 0x38BDF8FF);
    }

    if (c.recallTimer > 0.0f) {
        c.recallTimer -= dt;
        if (c.recallTimer <= 0.0f) {
            c.pos = base;
            addPopup(c.pos, "BASE!", 0x38BDF8FF);
        }
    }

    if (c.tpTimer > 0.0f) {
        c.tpTimer -= dt;
        if (c.tpTimer <= 0.0f) {
            c.tpTimer = 0.0f;
            if (const Tower* dest = findTowerById(c.tpTargetTowerId);
                dest && dest->alive && dest->team == c.team) {
                Vec2 toBase = (base - dest->pos).normalized();
                if (toBase.lenSq() < 0.01f) toBase = {0.0f, 0.0f};
                c.pos = map_.resolveWallCollision(
                    dest->pos + toBase * (dest->radius + c.radius + 10.0f), c.radius);
                c.cdTp = c.maxCdTp;
                addPopup(c.pos, "TP!", 0x38BDF8FF);
            } else {
                addPopup(c.pos, "TP CANCELLED", 0xF87171FF);
            }
        }
    }

    if (in->hasAim && in->aim.lenSq() > 0.04f) {
        c.aimDir = in->aim.normalized();
    }

    if (!suppressAttack && in->attack && c.aaCooldown <= 0.0f) performAutoAttack(c);
    if (in->q && c.cdQ <= 0.0f) castQ(c);
    if (in->w && c.cdW <= 0.0f) castW(c);
    if (!suppressE && in->e && c.cdE <= 0.0f) castE(c);
    if (in->r && c.cdR <= 0.0f) castR(c);
    if (in->flash && c.cdFlash <= 0.0f) castFlash(c);
    if (in->summoner && c.cdSummoner <= 0.0f) castSummoner(c);
    if (in->ward && c.cdWard <= 0.0f) castWard(c);
}

void Game::computeAiInput(const Champion& c, InputState& out) {
    const int buyGold = (botDifficulty_ == BotDifficulty::Casual) ? 280
                        : (botDifficulty_ == BotDifficulty::Hard ? 200 : 220);
    // Auto-buy upgrades when AI has >= buyGold
    if (c.gold >= buyGold) {
        if (c.archetype == ChampClass::Arcanist) out.buy2 = true;
        else if (c.hp < c.maxHp * 0.6f) out.buy3 = true;
        else out.buy1 = true;
    }

    const float retreatRatio = (botDifficulty_ == BotDifficulty::Casual) ? 0.35f
                               : (botDifficulty_ == BotDifficulty::Hard ? 0.18f : 0.25f);
    // Low HP? Retreat toward base (use Heal/Flash if available)
    Vec2 base = (c.team == Team::Blue) ? map_.blueBase() : map_.redBase();
    if (c.hp < c.maxHp * retreatRatio) {
        out.move = (base - c.pos).normalized();
        out.aim = out.move;
        out.hasAim = true;
        if (c.cdSummoner <= 0.0f) out.summoner = true;
        else if (botDifficulty_ != BotDifficulty::Casual && c.cdFlash <= 0.0f && c.hp < c.maxHp * 0.16f) out.flash = true;
        return;
    }

    // Dedicated AI Jungler: gank overextended enemies or clear jungle camps with Smite
    if (c.isJungler) {
        float bestGankDist = 900.0f;
        Vec2 gankPos{};
        bool hasGank = false;
        for (const auto& e : champions_) {
            if (!e.alive || e.team == c.team || e.stealthed) continue;
            float dSelf = dist(c.pos, e.pos);
            float dOwnBase = dist(e.pos, base);
            if (dSelf < bestGankDist && (dSelf < 480.0f || dOwnBase < 1900.0f)) {
                bestGankDist = dSelf;
                gankPos = e.pos;
                hasGank = true;
            }
        }
        if (hasGank) {
            out.aim = (gankPos - c.pos).normalized();
            out.hasAim = true;
            out.move = (bestGankDist > c.attackRange * 0.85f) ? out.aim : Vec2{0.0f, 0.0f};
            if (bestGankDist <= c.attackRange + 25.0f) out.attack = true;
            if (bestGankDist < 340.0f && c.cdQ <= 0.0f) out.q = true;
            if (bestGankDist < 220.0f && c.cdE <= 0.0f) out.e = true;
            if (bestGankDist < 260.0f && c.cdW <= 0.0f) out.w = true;
            if (bestGankDist < 320.0f && c.cdR <= 0.0f) out.r = true;
            return;
        }

        const JungleCamp* bestCamp = nullptr;
        float bestCampDist = 1e9f;
        for (const auto& j : jungle_) {
            if (!j.alive) continue;
            if (j.name == "Baron" && c.level < 6) continue;
            float d = dist(c.pos, j.pos);
            if (d < bestCampDist) {
                bestCampDist = d;
                bestCamp = &j;
            }
        }
        if (bestCamp) {
            out.aim = (bestCamp->pos - c.pos).normalized();
            out.hasAim = true;
            if (bestCampDist > c.attackRange * 0.88f) out.move = out.aim;
            if (bestCampDist <= c.attackRange + bestCamp->radius + 15.0f) out.attack = true;
            if (bestCampDist < 240.0f && c.cdQ <= 0.0f) out.q = true;
            if (bestCampDist < 190.0f && c.cdE <= 0.0f) out.e = true;
            if (bestCampDist < 240.0f && bestCamp->hp <= 420.0f && c.cdSummoner <= 0.0f) {
                out.summoner = true;
            }
            return;
        }
    }

    // Find nearest enemy champion or minion or tower
    const auto& wps = map_.laneWaypoints(c.team, c.assignedLane);
    Vec2 targetPos = wps.back();
    float minWpDist = 1e9f;
    size_t bestIdx = 0;
    for (size_t i = 0; i < wps.size(); ++i) {
        float d = dist(c.pos, wps[i]);
        if (d < minWpDist) {
            minWpDist = d;
            bestIdx = i;
        }
    }
    if (bestIdx + 1 < wps.size()) targetPos = wps[bestIdx + 1];

    // Look for nearby enemy champion
    float bestEnemyDist = (botDifficulty_ == BotDifficulty::Casual) ? 340.0f
                          : (botDifficulty_ == BotDifficulty::Hard ? 520.0f : 420.0f);
    float lowestEnemyHp = 1e9f;
    Vec2 enemyPos{};
    bool hasEnemyChamp = false;
    for (const auto& e : champions_) {
        if (!e.alive || e.team == c.team || e.stealthed) continue;
        float d = dist(c.pos, e.pos);
        if (botDifficulty_ == BotDifficulty::Hard) {
            if (d <= 520.0f && (!hasEnemyChamp || e.hp < lowestEnemyHp)) {
                lowestEnemyHp = e.hp;
                bestEnemyDist = d;
                enemyPos = e.pos;
                hasEnemyChamp = true;
            }
        } else if (d < bestEnemyDist) {
            bestEnemyDist = d;
            enemyPos = e.pos;
            hasEnemyChamp = true;
        }
    }

    // Look for nearby enemy minion or tower
    float bestUnitDist = 360.0f;
    Vec2 unitPos{};
    bool hasEnemyUnit = false;
    for (const auto& m : minions_) {
        if (!m.alive || m.team == c.team) continue;
        float d = dist(c.pos, m.pos);
        if (d < bestUnitDist) {
            bestUnitDist = d;
            unitPos = m.pos;
            hasEnemyUnit = true;
        }
    }
    for (const auto& t : towers_) {
        if (!t.alive || t.team == c.team) continue;
        float d = dist(c.pos, t.pos);
        if (d < bestUnitDist) {
            bestUnitDist = d;
            unitPos = t.pos;
            hasEnemyUnit = true;
        }
    }

    if (hasEnemyChamp) {
        Vec2 toE = (enemyPos - c.pos);
        out.aim = toE.normalized();
        out.hasAim = true;
        float desired = c.attackRange * 0.85f;
        if (bestEnemyDist > desired) out.move = out.aim;
        else if (bestEnemyDist < desired * 0.55f) out.move = out.aim * -1.0f;

        if (bestEnemyDist <= c.attackRange + 25.0f) out.attack = true;
        if (bestEnemyDist < 340.0f && c.cdQ <= 0.0f) out.q = true;
        if (botDifficulty_ != BotDifficulty::Casual) {
            if (bestEnemyDist < 220.0f && c.cdE <= 0.0f) out.e = true;
            if (bestEnemyDist < 260.0f && c.cdW <= 0.0f) out.w = true;
            if (bestEnemyDist < 320.0f && c.cdR <= 0.0f) out.r = true;
        }
    } else if (hasEnemyUnit) {
        Vec2 toU = (unitPos - c.pos);
        out.aim = toU.normalized();
        out.hasAim = true;
        if (bestUnitDist > c.attackRange * 0.9f) out.move = out.aim;
        if (bestUnitDist <= c.attackRange + 20.0f) out.attack = true;
    } else {
        out.move = (targetPos - c.pos).normalized();
    }
}

void Game::performAutoAttack(Champion& c) {
    c.aaCooldown = 1.0f / std::max(0.4f, c.attackSpeed);
    if (c.isPlayer) pushSound(SoundEvent::AutoAttack);
    float aaDmg = (c.attackDamage * (c.drakeBuffTimer > 0.0f ? 1.15f : 1.0f) +
                   (c.redBuffTimer > 0.0f ? 22.0f : 0.0f)) *
                  (c.ddTimer > 0.0f ? 1.85f : 1.0f);
    int critPct = critChancePct(c);
    bool isCrit = (critPct > 0) && ((std::rand() % 100) < critPct);
    if (isCrit) {
        aaDmg *= 1.75f;
    }
    float ls = lifestealRatio(c);

    if (c.archetype == ChampClass::Vanguard ||
        c.archetype == ChampClass::Shadow ||
        c.archetype == ChampClass::Titan) {
        // Melee cleave in front arc
        bool hitAny = false;
        Vec2 hitPos = c.pos;
        int hitId = -1;
        bool chainEligible = false;
        for (auto& e : champions_) {
            if (e.alive && e.team != c.team && dist(c.pos, e.pos) <= c.attackRange + e.radius) {
                applyDamageToChampion(e, aaDmg, c.id, c.team);
                if (ls > 0.0f) c.hp = std::min(c.maxHp, c.hp + aaDmg * ls);
                hitAny = true;
                hitPos = e.pos;
                hitId = e.id;
                chainEligible = true;
                break;
            }
        }
        if (!hitAny) {
            for (auto& m : minions_) {
                if (m.alive && m.team != c.team && dist(c.pos, m.pos) <= c.attackRange + m.radius) {
                    applyDamageToMinion(m, aaDmg, c.id);
                    if (ls > 0.0f) c.hp = std::min(c.maxHp, c.hp + aaDmg * ls);
                    hitAny = true;
                    hitPos = m.pos;
                    hitId = m.id;
                    chainEligible = true;
                    break;
                }
            }
        }
        // Creep Deny: attack own <50% HP minion if no enemy champ/minion in range
        if (!hitAny) {
            for (auto& m : minions_) {
                if (m.alive && m.team == c.team && m.hp < m.maxHp * 0.5f &&
                    dist(c.pos, m.pos) <= c.attackRange + m.radius) {
                    applyDamageToMinion(m, aaDmg, c.id);
                    hitAny = true;
                    break;
                }
            }
        }
        if (!hitAny) {
            for (auto& t : towers_) {
                if (t.alive && t.team != c.team && dist(c.pos, t.pos) <= c.attackRange + t.radius) {
                    applyDamageToTower(t, aaDmg, c.id);
                    hitAny = true;
                    break;
                }
            }
        }
        if (!hitAny) {
            for (auto& j : jungle_) {
                if (j.alive && dist(c.pos, j.pos) <= c.attackRange + j.radius) {
                    applyDamageToJungle(j, aaDmg, c.id);
                    if (ls > 0.0f) c.hp = std::min(c.maxHp, c.hp + aaDmg * ls);
                    hitAny = true;
                    hitPos = j.pos;
                    hitId = j.id;
                    chainEligible = true;
                    break;
                }
            }
        }
        if (chainEligible) {
            triggerChainLightning(c, hitPos, hitId, aaDmg);
        }
        if (hitAny && isCrit) {
            addPopup(c.pos, "CRIT!", 0xFB923CFF);
            if (c.isPlayer) {
                triggerCameraShake(5.0f, 0.16f);
                triggerRumble(0.55f, 0.70f, 120);
            }
        }
    } else {
        // Ranged auto-attack projectile aimed along aimDir (with slight auto-assist)
        Vec2 dir = c.aimDir;
        Vec2 nearest = findNearestEnemyTarget(c.pos, c.team, c.attackRange + 35.0f);
        if (nearest.lenSq() > 0.1f) {
            dir = (nearest - c.pos).normalized();
        } else {
            float bestD = c.attackRange + 35.0f;
            for (const auto& m : minions_) {
                if (m.alive && m.team == c.team && m.hp < m.maxHp * 0.5f) {
                    float d = dist(c.pos, m.pos);
                    if (d <= bestD) {
                        bestD = d;
                        dir = (m.pos - c.pos).normalized();
                    }
                }
            }
        }
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + dir * 24.0f;
        p.vel = dir * 640.0f;
        p.radius = 7.0f;
        p.damage = aaDmg;
        p.life = (c.attackRange + 50.0f) / 640.0f;
        p.canDeny = true;
        p.isAutoAttack = true;
        p.isCrit = isCrit;
        p.color = isCrit ? 0xFB923CFF : ((c.team == Team::Blue) ? 0x60A5FAFF : 0xF87171FF);
        if (isCrit) addPopup(c.pos, "CRIT!", 0xFB923CFF);
        projectiles_.push_back(p);
    }
}

void Game::castQ(Champion& c) {
    if (c.mana < 40.0f) return;
    c.mana -= 40.0f;
    c.cdQ = c.maxCdQ;
    if (c.isPlayer) pushSound(SoundEvent::AbilityQ);

    if (c.archetype == ChampClass::Vanguard ||
        c.archetype == ChampClass::Shadow ||
        c.archetype == ChampClass::Titan) {
        // Dash Strike forward + burst damage
        c.pos += c.aimDir * 145.0f;
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
        float dmg = 85.0f + c.attackDamage * 0.9f;
        for (auto& e : champions_) {
            if (e.alive && e.team != c.team && dist(c.pos, e.pos) < 95.0f) {
                applyDamageToChampion(e, dmg, c.id, c.team, true);
            }
        }
        for (auto& m : minions_) {
            if (m.alive && m.team != c.team && dist(c.pos, m.pos) < 95.0f) {
                applyDamageToMinion(m, dmg, c.id, true);
            }
        }
        triggerCooldownDash(c);
        addPopup(c.pos, "STRIKE!", 0xFBBF24FF);
    } else if (c.archetype == ChampClass::Arcanist) {
        // Arcane Binding Orb (stuns 1.0s)
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 24.0f;
        p.vel = c.aimDir * 560.0f;
        p.radius = 12.0f;
        p.damage = 75.0f + c.abilityPower * 1.1f;
        p.stunDuration = 1.0f;
        p.life = 0.95f;
        p.color = 0xC084FCFF;
        projectiles_.push_back(p);
    } else if (c.archetype == ChampClass::Ranger) {
        // Ranger Piercing Bolt
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 24.0f;
        p.vel = c.aimDir * 780.0f;
        p.radius = 10.0f;
        p.damage = 80.0f + c.attackDamage * 1.15f;
        p.piercing = true;
        p.life = 0.75f;
        p.color = 0xFACC15FF;
        projectiles_.push_back(p);
    } else if (c.archetype == ChampClass::Shadow) {
        // Razor Shuriken (fast piercing)
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 22.0f;
        p.vel = c.aimDir * 840.0f;
        p.radius = 10.0f;
        p.damage = 88.0f + c.attackDamage * 1.25f;
        p.piercing = true;
        p.life = 0.68f;
        p.color = 0xEF4444FF;
        projectiles_.push_back(p);
    } else if (c.archetype == ChampClass::Titan) {
        // Seismic Shard (slows target)
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 24.0f;
        p.vel = c.aimDir * 600.0f;
        p.radius = 13.0f;
        p.damage = 75.0f + c.abilityPower * 1.0f;
        p.slowDuration = 2.0f;
        p.life = 0.85f;
        p.color = 0xD97706FF;
        projectiles_.push_back(p);
    } else { // Frost
        // Frost Arrow (slows target)
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 24.0f;
        p.vel = c.aimDir * 740.0f;
        p.radius = 10.0f;
        p.damage = 72.0f + c.attackDamage * 1.05f;
        p.slowDuration = 2.0f;
        p.life = 0.85f;
        p.color = 0x38BDF8FF;
        projectiles_.push_back(p);
    }
}

void Game::castW(Champion& c) {
    if (c.mana < 50.0f) return;
    c.mana -= 50.0f;
    c.cdW = c.maxCdW;
    if (c.isPlayer) pushSound(SoundEvent::AbilityW);

    if (c.archetype == ChampClass::Vanguard ||
        c.archetype == ChampClass::Shadow ||
        c.archetype == ChampClass::Titan) {
        c.shield = 160.0f + c.level * 18.0f;
        c.shieldTimer = 3.0f;
        addPopup(c.pos, "SHIELD!", 0x38BDF8FF);
    } else if (c.archetype == ChampClass::Arcanist) {
        c.shield = 135.0f + c.abilityPower * 0.9f;
        c.shieldTimer = 3.0f;
        addPopup(c.pos, "BARRIER!", 0xE879F9FF);
    } else if (c.archetype == ChampClass::Ranger) {
        // Ranger Blink Step
        c.pos += c.aimDir * 175.0f;
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
        triggerCooldownDash(c);
        addPopup(c.pos, "BLINK!", 0x34D399FF);
    } else if (c.archetype == ChampClass::Shadow) {
        // Shadow Step dash + stealth shield
        c.pos += c.aimDir * 195.0f;
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
        c.shield = 110.0f + c.level * 12.0f;
        c.shieldTimer = 2.0f;
        triggerCooldownDash(c);
        addPopup(c.pos, "SHADOW!", 0xF87171FF);
    } else if (c.archetype == ChampClass::Titan) {
        c.shield = 230.0f + c.level * 24.0f;
        c.shieldTimer = 3.5f;
        addPopup(c.pos, "GRANITE!", 0xF59E0BFF);
    } else { // Frost
        c.shield = 140.0f + c.abilityPower * 0.8f;
        c.shieldTimer = 2.8f;
        addPopup(c.pos, "ICE ARMOR!", 0x7DD3FCFF);
    }
}

void Game::castE(Champion& c) {
    if (c.mana < 55.0f) return;
    c.mana -= 55.0f;
    c.cdE = c.maxCdE;
    if (c.isPlayer) pushSound(SoundEvent::AbilityE);

    if (c.archetype == ChampClass::Vanguard ||
        c.archetype == ChampClass::Shadow ||
        c.archetype == ChampClass::Titan) {
        c.spinTimer = 2.0f;
        addPopup(c.pos, "WHIRLWIND!", 0xFB923CFF);
    } else if (c.archetype == ChampClass::Arcanist) {
        ZoneEffect z;
        z.ownerId = c.id;
        z.team = c.team;
        z.pos = c.pos + c.aimDir * 210.0f;
        z.radius = 120.0f;
        z.timer = 2.2f;
        z.dps = 85.0f + c.abilityPower * 0.9f;
        z.color = 0xA855F7FF;
        zones_.push_back(z);
    } else if (c.archetype == ChampClass::Ranger || c.archetype == ChampClass::Shadow) {
        // 3-shot Volley / Blade Fan
        uint32_t col = (c.archetype == ChampClass::Shadow) ? 0xFB7185FF : 0x4ADE80FF;
        for (int i = -1; i <= 1; ++i) {
            float angle = std::atan2(c.aimDir.y, c.aimDir.x) + i * 0.22f;
            Vec2 d{std::cos(angle), std::sin(angle)};
            Projectile p;
            p.id = nextEntityId_++;
            p.ownerId = c.id;
            p.team = c.team;
            p.pos = c.pos + d * 24.0f;
            p.vel = d * 680.0f;
            p.radius = 9.0f;
            p.damage = 58.0f + c.attackDamage * 0.80f;
            p.life = 0.65f;
            p.color = col;
            projectiles_.push_back(p);
        }
    } else if (c.archetype == ChampClass::Titan) {
        // Ground Slam AoE around self
        ZoneEffect z;
        z.ownerId = c.id;
        z.team = c.team;
        z.pos = c.pos;
        z.radius = 150.0f;
        z.timer = 0.45f;
        z.dps = (120.0f + c.maxHp * 0.08f) * 2.2f;
        z.color = 0xD97706FF;
        zones_.push_back(z);
        addPopup(c.pos, "SLAM!", 0xFBBF24FF);
    } else { // Frost
        // Glacial Storm AoE zone at aim point
        ZoneEffect z;
        z.ownerId = c.id;
        z.team = c.team;
        z.pos = c.pos + c.aimDir * 220.0f;
        z.radius = 135.0f;
        z.timer = 2.6f;
        z.dps = 75.0f + c.abilityPower * 0.85f;
        z.color = 0x38BDF8FF;
        zones_.push_back(z);
    }
}

void Game::castR(Champion& c) {
    if (c.mana < 80.0f) return;
    c.mana -= 80.0f;
    c.cdR = c.maxCdR;
    if (c.isPlayer) {
        pushSound(SoundEvent::AbilityR);
        triggerCameraShake(6.5f, 0.22f);
        triggerRumble(0.75f, 0.65f, 180);
    }

    if (c.archetype == ChampClass::Vanguard ||
        c.archetype == ChampClass::Shadow ||
        c.archetype == ChampClass::Titan) {
        // Judgment Slam AoE around self
        float dmg = 190.0f + c.attackDamage * 1.4f;
        ZoneEffect z;
        z.ownerId = c.id;
        z.team = c.team;
        z.pos = c.pos + c.aimDir * 55.0f;
        z.radius = 155.0f;
        z.timer = 0.45f;
        z.dps = dmg * 2.1f;
        z.color = 0xF59E0BFF;
        zones_.push_back(z);
        addPopup(c.pos, "DEMACIA!", 0xFBBF24FF);
    } else if (c.archetype == ChampClass::Shadow) {
        // Death Mark dash + burst AoE
        c.pos += c.aimDir * 230.0f;
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
        ZoneEffect z;
        z.ownerId = c.id;
        z.team = c.team;
        z.pos = c.pos;
        z.radius = 140.0f;
        z.timer = 0.45f;
        z.dps = (210.0f + c.attackDamage * 1.5f) * 2.2f;
        z.color = 0xEF4444FF;
        zones_.push_back(z);
        triggerCooldownDash(c);
        addPopup(c.pos, "DEATH MARK!", 0xF87171FF);
    } else if (c.archetype == ChampClass::Titan) {
        // Unstoppable Force charge + AoE stun
        c.pos += c.aimDir * 250.0f;
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
        float dmg = 175.0f + c.abilityPower * 1.2f;
        for (auto& e : champions_) {
            if (e.alive && e.team != c.team && dist(c.pos, e.pos) < 155.0f) {
                float effectiveDmg = (e.bkbTimer > 0.0f) ? (dmg * 0.4f) : dmg;
                applyDamageToChampion(e, effectiveDmg, c.id, c.team, true);
                if (e.bkbTimer <= 0.0f) {
                    e.stunTimer = std::max(e.stunTimer, 1.4f);
                } else {
                    addPopup(e.pos, "IMMUNE!", 0xFACC15FF);
                }
            }
        }
        triggerCooldownDash(c);
        addPopup(c.pos, "UNSTOPPABLE!", 0xF59E0BFF);
    } else if (c.archetype == ChampClass::Frost) {
        // Enchanted Crystal Arrow (long range + 1.6s stun)
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 28.0f;
        p.vel = c.aimDir * 820.0f;
        p.radius = 20.0f;
        p.damage = 200.0f + c.abilityPower * 1.3f;
        p.stunDuration = 1.6f;
        p.isUlt = true;
        p.life = 1.8f;
        p.color = 0x7DD3FCFF;
        projectiles_.push_back(p);
        addPopup(c.pos, "CRYSTAL ARROW!", 0x7DD3FCFF);
    } else {
        // Massive Ult Beam / Trueshot Barrage
        Projectile p;
        p.id = nextEntityId_++;
        p.ownerId = c.id;
        p.team = c.team;
        p.pos = c.pos + c.aimDir * 28.0f;
        p.vel = c.aimDir * 920.0f;
        p.radius = 22.0f;
        p.damage = 210.0f + c.abilityPower * 1.5f + c.attackDamage * 0.9f;
        p.piercing = true;
        p.isUlt = true;
        p.life = 1.4f;
        p.color = (c.archetype == ChampClass::Arcanist) ? 0xF472B6FF : 0x38BDF8FF;
        projectiles_.push_back(p);
        addPopup(c.pos, "ULTIMATE!", 0xF472B6FF);
    }
}

void Game::castFlash(Champion& c) {
    int dashRank = c.boonRanks[static_cast<size_t>(BoonId::CooldownDash)];
    float flashCdMult = std::max(0.4f, 1.0f - 0.25f * static_cast<float>(dashRank));
    c.cdFlash = c.maxCdFlash * flashCdMult;
    c.recallTimer = 0.0f;
    Vec2 dir = c.aimDir.lenSq() > 0.001f ? c.aimDir.normalized() : Vec2{1.0f, 0.0f};
    // Step blink in 4 increments so walls cannot be skipped over cleanly into dead space
    constexpr float FLASH_DIST = 240.0f;
    for (int step = 0; step < 4; ++step) {
        c.pos += dir * (FLASH_DIST * 0.25f);
        c.pos = map_.resolveWallCollision(c.pos, c.radius);
    }
    ZoneEffect z;
    z.ownerId = c.id;
    z.team = c.team;
    z.pos = c.pos;
    z.radius = 65.0f;
    z.timer = 0.35f;
    z.dps = 0.0f;
    z.color = 0xFACC15FF;
    zones_.push_back(z);
    triggerCooldownDash(c);
    addPopup(c.pos, "FLASH!", 0xFACC15FF);
}

void Game::castSummoner(Champion& c) {
    c.cdSummoner = c.maxCdSummoner;

    // Context-sensitive: Smite nearest alive jungle camp in range, otherwise Heal self + nearby allies
    JungleCamp* bestCamp = nullptr;
    float bestDist = 260.0f;
    for (auto& j : jungle_) {
        if (!j.alive) continue;
        float d = dist(c.pos, j.pos);
        if (d < bestDist) {
            bestDist = d;
            bestCamp = &j;
        }
    }

    if (bestCamp) {
        float smiteDmg = 320.0f + 25.0f * static_cast<float>(c.level);
        applyDamageToJungle(*bestCamp, smiteDmg, c.id);
        c.hp = std::min(c.maxHp, c.hp + c.maxHp * 0.12f);
        ZoneEffect z;
        z.ownerId = c.id;
        z.team = c.team;
        z.pos = bestCamp->pos;
        z.radius = 70.0f;
        z.timer = 0.35f;
        z.dps = 0.0f;
        z.color = 0xFB923CFF;
        zones_.push_back(z);
        addPopup(bestCamp->pos, "SMITE!", 0xFB923CFF);
        return;
    }

    float healAmt = 140.0f + 18.0f * static_cast<float>(c.level);
    for (auto& ally : champions_) {
        if (ally.alive && ally.team == c.team && dist(c.pos, ally.pos) <= 260.0f) {
            ally.hp = std::min(ally.maxHp, ally.hp + healAmt);
            ally.hasteTimer = std::max(ally.hasteTimer, 1.5f);
        }
    }
    ZoneEffect z;
    z.ownerId = c.id;
    z.team = c.team;
    z.pos = c.pos;
    z.radius = 120.0f;
    z.timer = 0.4f;
    z.dps = 0.0f;
    z.color = 0x4ADE80FF;
    zones_.push_back(z);
    addPopup(c.pos, "HEAL!", 0x4ADE80FF);
}

void Game::castWard(Champion& c) {
    c.cdWard = c.maxCdWard;
    Vec2 dir = c.aimDir.lenSq() > 0.001f ? c.aimDir.normalized() : Vec2{1.0f, 0.0f};
    Vec2 wardPos = map_.resolveWallCollision(c.pos + dir * 48.0f, 12.0f);

    // Cap at 3 active wards per team; expire oldest if exceeded
    int count = 0;
    size_t oldestIdx = wards_.size();
    for (size_t i = 0; i < wards_.size(); ++i) {
        if (wards_[i].team == c.team) {
            if (count == 0) oldestIdx = i;
            count++;
        }
    }
    if (count >= 3 && oldestIdx < wards_.size()) {
        wards_.erase(wards_.begin() + static_cast<std::ptrdiff_t>(oldestIdx));
    }

    Ward w;
    w.id = nextEntityId_++;
    w.team = c.team;
    w.pos = wardPos;
    w.timer = 60.0f;
    w.visionRadius = 380.0f;
    wards_.push_back(w);
    addPopup(wardPos, "WARD!", 0x4ADE80FF);
}

void Game::tryBuyUpgrade(Champion& c, int slot) {
    constexpr int COST = 200;
    if (c.gold < COST) return;
    c.gold -= COST;
    if (slot == 1) {
        c.swordTier++;
        c.attackDamage += 16.0f;
        c.attackSpeed += 0.12f;
        addPopup(c.pos, "+16 AD", 0xF87171FF);
    } else if (slot == 2) {
        c.tomeTier++;
        c.abilityPower += 24.0f;
        c.maxMana += 60.0f;
        c.mana = std::min(c.maxMana, c.mana + 60.0f);
        addPopup(c.pos, "+24 AP", 0xC084FCFF);
    } else if (slot == 3) {
        c.armorTier++;
        c.maxHp += 150.0f;
        c.hp += 150.0f;
        addPopup(c.pos, "+150 HP", 0x4ADE80FF);
    }
}

int Game::buybackCost(int level) {
    return 150 + level * 25;
}

int Game::itemCost(ItemId id) {
    switch (id) {
        case ItemId::Boots: return 300;
        case ItemId::Lifesteal: return 400;
        case ItemId::Crit: return 450;
        case ItemId::BlinkDagger: return 500;
        case ItemId::Bkb: return 600;
        default: return 0;
    }
}

std::string Game::itemShortName(ItemId id) {
    switch (id) {
        case ItemId::Boots: return "BTS";
        case ItemId::Lifesteal: return "LS";
        case ItemId::Crit: return "CRT";
        case ItemId::BlinkDagger: return "BLK";
        case ItemId::Bkb: return "BKB";
        default: return "";
    }
}

std::string Game::itemName(ItemId id) {
    switch (id) {
        case ItemId::Boots: return "BOOTS";
        case ItemId::Lifesteal: return "LIFESTEAL";
        case ItemId::Crit: return "CRIT EDGE";
        case ItemId::BlinkDagger: return "BLINK DAGGER";
        case ItemId::Bkb: return "BKB";
        default: return "NONE";
    }
}

bool Game::isActiveItem(ItemId id) {
    return id == ItemId::BlinkDagger || id == ItemId::Bkb;
}

float Game::lifestealRatio(const Champion& c) {
    int count = 0;
    for (const auto& s : c.items) {
        if (s.id == ItemId::Lifesteal) count++;
    }
    return std::min(0.60f, count * 0.20f);
}

int Game::critChancePct(const Champion& c) {
    int count = 0;
    for (const auto& s : c.items) {
        if (s.id == ItemId::Crit) count++;
    }
    return std::min(75, count * 25);
}

float Game::spellVampRatio(const Champion& c) {
    int r = c.boonRanks[static_cast<size_t>(BoonId::VampiricAbilities)];
    if (r <= 0) return 0.0f;
    return 0.25f + 0.10f * static_cast<float>(r - 1);
}

std::string Game::boonName(BoonId id) {
    switch (id) {
        case BoonId::ChainLightningAA: return "CHAIN LIGHTNING AA";
        case BoonId::VampiricAbilities: return "VAMPIRIC ABILITIES";
        case BoonId::CooldownDash: return "COOLDOWN DASH";
    }
    return "BOON";
}

std::string Game::boonDesc(BoonId id) {
    switch (id) {
        case BoonId::ChainLightningAA: return "AA ARCS TO 2 ENEMIES FOR 45 PCT DMG";
        case BoonId::VampiricAbilities: return "HEAL 25 PCT OF ABILITY DAMAGE DEALT";
        case BoonId::CooldownDash: return "DASH SHAVES 1.5S CD + FASTER FLASH";
    }
    return "";
}

void Game::tryBuyShopCursor(Champion& c) {
    int idx = (c.shopCursor % 8 + 8) % 8;
    if (idx < 3) {
        tryBuyUpgrade(c, idx + 1);
        return;
    }
    static constexpr ItemId kShopItems[5] = {
        ItemId::Boots, ItemId::Lifesteal, ItemId::Crit, ItemId::BlinkDagger, ItemId::Bkb
    };
    tryBuyItem(c, kShopItems[idx - 3]);
}

void Game::tryBuyItem(Champion& c, ItemId id) {
    if (id == ItemId::None) return;
    int cost = itemCost(id);
    if (c.gold < cost) {
        addPopup(c.pos, "NEED " + std::to_string(cost) + "G", 0x94A3B8FF);
        return;
    }
    if (id == ItemId::Boots || id == ItemId::BlinkDagger || id == ItemId::Bkb) {
        for (const auto& s : c.items) {
            if (s.id == id) {
                addPopup(c.pos, "ALREADY OWNED", 0x94A3B8FF);
                return;
            }
        }
    }
    ItemSlot* emptySlot = nullptr;
    for (auto& s : c.items) {
        if (s.id == ItemId::None) {
            emptySlot = &s;
            break;
        }
    }
    if (!emptySlot) {
        addPopup(c.pos, "INVENTORY FULL", 0xF87171FF);
        return;
    }
    c.gold -= cost;
    emptySlot->id = id;
    emptySlot->cooldown = 0.0f;
    if (id == ItemId::BlinkDagger) emptySlot->maxCooldown = 14.0f;
    else if (id == ItemId::Bkb) emptySlot->maxCooldown = 35.0f;
    else emptySlot->maxCooldown = 0.0f;

    if (id == ItemId::Boots) {
        c.moveSpeed += 45.0f;
    } else if (id == ItemId::Lifesteal) {
        c.attackDamage += 18.0f;
    } else if (id == ItemId::Crit) {
        c.attackDamage += 22.0f;
    }
    addPopup(c.pos, "+" + itemName(id), 0xFACC15FF);
    if (c.isPlayer) pushSound(SoundEvent::ShopBuy);
}

void Game::useActiveItem(Champion& c, int activeIndex) {
    int found = 0;
    ItemSlot* targetSlot = nullptr;
    for (auto& s : c.items) {
        if (isActiveItem(s.id)) {
            if (found == activeIndex) {
                targetSlot = &s;
                break;
            }
            found++;
        }
    }
    if (!targetSlot) return;
    if (targetSlot->cooldown > 0.0f) {
        addPopup(c.pos, itemShortName(targetSlot->id) + " ON CD", 0x94A3B8FF);
        return;
    }
    if (targetSlot->id == ItemId::BlinkDagger) {
        targetSlot->cooldown = targetSlot->maxCooldown;
        c.recallTimer = 0.0f;
        if (c.tpTimer > 0.0f) c.tpTimer = 0.0f;
        c.pos = map_.resolveWallCollision(c.pos + c.aimDir.normalized() * 340.0f, c.radius);
        triggerCooldownDash(c);
        addPopup(c.pos, "BLINK!", 0x38BDF8FF);
    } else if (targetSlot->id == ItemId::Bkb) {
        targetSlot->cooldown = targetSlot->maxCooldown;
        c.bkbTimer = 5.0f;
        c.stunTimer = 0.0f;
        c.slowTimer = 0.0f;
        addPopup(c.pos, "BKB IMMUNE!", 0xFACC15FF);
    }
}

bool Game::tryBuyback(Champion& c) {
    if (c.alive) return false;
    if (c.cdBuyback > 0.0f) {
        addPopup(c.pos, "BUYBACK ON CD", 0x94A3B8FF);
        return false;
    }
    int cost = buybackCost(c.level);
    if (c.gold < cost) {
        addPopup(c.pos, "NEED " + std::to_string(cost) + "G", 0x94A3B8FF);
        return false;
    }
    c.gold -= cost;
    c.cdBuyback = c.maxCdBuyback;
    c.alive = true;
    c.respawnTimer = 0.0f;
    c.hp = c.maxHp;
    c.mana = c.maxMana;
    c.pos = (c.team == Team::Blue) ? map_.blueBase() : map_.redBase();
    c.stunTimer = 0.0f;
    c.slowTimer = 0.0f;
    c.bkbTimer = 0.0f;
    c.recallTimer = 0.0f;
    c.tpTimer = 0.0f;
    c.tpSelecting = false;
    c.tpTargetTowerId = -1;
    c.shopOpen = false;
    addPopup(c.pos, "BUYBACK!", 0xFACC15FF);
    return true;
}

void Game::updateMinions(float dt) {
    for (auto& m : minions_) {
        if (!m.alive) continue;
        m.attackCooldown = std::max(0.0f, m.attackCooldown - dt);
        m.hitFlashTimer = std::max(0.0f, m.hitFlashTimer - dt);

        m.baronEmpowered = false;
        for (const auto& c : champions_) {
            if (c.alive && c.team == m.team && c.baronBuffTimer > 0.0f && dist(c.pos, m.pos) <= 420.0f) {
                m.baronEmpowered = true;
                break;
            }
        }
        float effectiveDmg = m.baronEmpowered ? m.attackDamage * 1.45f : m.attackDamage;
        float effectiveSpeed = m.baronEmpowered ? m.speed * 1.25f : m.speed;

        // Find nearest enemy target in aggro range
        float bestDist = 220.0f;
        Minion* targetM = nullptr;
        Champion* targetC = nullptr;
        Tower* targetT = nullptr;

        for (auto& em : minions_) {
            if (!em.alive || em.team == m.team) continue;
            float d = dist(m.pos, em.pos);
            if (d < bestDist) { bestDist = d; targetM = &em; }
        }
        if (!targetM) {
            for (auto& et : towers_) {
                if (!et.alive || et.team == m.team) continue;
                float d = dist(m.pos, et.pos);
                if (d < bestDist + et.radius) { bestDist = d; targetT = &et; }
            }
        }
        if (!targetM && !targetT) {
            for (auto& ec : champions_) {
                if (!ec.alive || ec.team == m.team) continue;
                float d = dist(m.pos, ec.pos);
                if (d < bestDist) { bestDist = d; targetC = &ec; }
            }
        }

        if (targetM) {
            if (bestDist <= m.attackRange + targetM->radius) {
                if (m.attackCooldown <= 0.0f) {
                    m.attackCooldown = 1.1f;
                    applyDamageToMinion(*targetM, effectiveDmg, -1);
                }
            } else {
                m.pos += (targetM->pos - m.pos).normalized() * (effectiveSpeed * dt);
            }
        } else if (targetT) {
            if (bestDist <= m.attackRange + targetT->radius) {
                if (m.attackCooldown <= 0.0f) {
                    m.attackCooldown = 1.1f;
                    applyDamageToTower(*targetT, effectiveDmg, -1);
                }
            } else {
                m.pos += (targetT->pos - m.pos).normalized() * (effectiveSpeed * dt);
            }
        } else if (targetC) {
            if (bestDist <= m.attackRange + targetC->radius) {
                if (m.attackCooldown <= 0.0f) {
                    m.attackCooldown = 1.1f;
                    applyDamageToChampion(*targetC, effectiveDmg, -1, m.team);
                }
            } else {
                m.pos += (targetC->pos - m.pos).normalized() * (effectiveSpeed * dt);
            }
        } else {
            const auto& wps = map_.laneWaypoints(m.team, m.lane);
            if (m.waypointIdx < wps.size()) {
                Vec2 wp = wps[m.waypointIdx];
                if (dist(m.pos, wp) < 35.0f && m.waypointIdx + 1 < wps.size()) {
                    m.waypointIdx++;
                }
                m.pos += (wps[m.waypointIdx] - m.pos).normalized() * (effectiveSpeed * dt);
            }
        }
    }
}

void Game::updateTowers(float dt) {
    for (auto& t : towers_) {
        if (!t.alive) continue;
        t.hitFlashTimer = std::max(0.0f, t.hitFlashTimer - dt);
        if (t.range <= 0.0f) continue;
        t.attackCooldown = std::max(0.0f, t.attackCooldown - dt);
        if (t.attackCooldown > 0.0f) continue;

        // 1. Check if any enemy champion recently attacked an allied champion
        Champion* aggroChamp = nullptr;
        for (auto& ec : champions_) {
            if (!ec.alive || ec.team == t.team) continue;
            if (dist(t.pos, ec.pos) <= t.range && (matchTime_ - ec.lastHitEnemyChampTime) < 3.0f) {
                aggroChamp = &ec;
                break;
            }
        }

        // 2. Otherwise prioritize nearest minion
        Minion* targetMinion = nullptr;
        if (!aggroChamp) {
            float bestD = t.range;
            for (auto& em : minions_) {
                if (!em.alive || em.team == t.team) continue;
                float d = dist(t.pos, em.pos);
                if (d <= bestD) { bestD = d; targetMinion = &em; }
            }
        }

        // 3. Otherwise nearest enemy champion in range
        if (!aggroChamp && !targetMinion) {
            float bestD = t.range;
            for (auto& ec : champions_) {
                if (!ec.alive || ec.team == t.team) continue;
                float d = dist(t.pos, ec.pos);
                if (d <= bestD) { bestD = d; aggroChamp = &ec; }
            }
        }

        if (targetMinion || aggroChamp) {
            t.attackCooldown = 1.15f;
            Vec2 targetPos = targetMinion ? targetMinion->pos : aggroChamp->pos;
            t.currentTargetId = targetMinion ? targetMinion->id : aggroChamp->id;
            Projectile p;
            p.id = nextEntityId_++;
            p.ownerId = -1;
            p.team = t.team;
            p.pos = t.pos;
            p.vel = (targetPos - t.pos).normalized() * 680.0f;
            p.radius = 11.0f;
            p.damage = t.attackDamage;
            p.life = 0.75f;
            p.color = (t.team == Team::Blue) ? 0x38BDF8FF : 0xEF4444FF;
            projectiles_.push_back(p);
        } else {
            t.currentTargetId = -1;
        }
    }
}

void Game::updateJungle(float dt) {
    if (matchTime_ >= 600.0f && !baronSpawned_) {
        baronSpawned_ = true;
        for (auto& j : jungle_) {
            if (j.name == "Herald") {
                j.name = "Baron";
                j.radius = 38.0f;
                j.maxHp = 2200.0f;
                j.hp = 2200.0f;
                j.attackDamage = 85.0f;
                j.alive = true;
                j.respawnTimer = 0.0f;
                j.pos = j.homePos;
                addPopup(j.pos, "BARON NASHOR SPAWNED!", 0xA855F7FF);
                break;
            }
        }
    }

    for (auto& j : jungle_) {
        j.hitFlashTimer = std::max(0.0f, j.hitFlashTimer - dt);
        if (!j.alive) {
            j.respawnTimer -= dt;
            if (j.respawnTimer <= 0.0f) {
                j.alive = true;
                j.hp = j.maxHp;
                j.pos = j.homePos;
            }
            continue;
        }
        j.attackCooldown = std::max(0.0f, j.attackCooldown - dt);
        if (j.hp < j.maxHp && j.attackCooldown <= 0.0f) {
            for (auto& c : champions_) {
                if (c.alive && dist(j.pos, c.pos) < 110.0f) {
                    j.attackCooldown = 1.2f;
                    applyDamageToChampion(c, j.attackDamage, -1, Team::Neutral);
                    break;
                }
            }
        }
    }
}

void Game::updateProjectiles(float dt) {
    for (auto& p : projectiles_) {
        if (p.life <= 0.0f) continue;
        p.pos += p.vel * dt;
        p.life -= dt;

        auto alreadyHit = [&](int id) {
            return std::find(p.hitIds.begin(), p.hitIds.end(), id) != p.hitIds.end();
        };

        for (auto& c : champions_) {
            if (!c.alive || c.team == p.team || alreadyHit(c.id)) continue;
            if (dist(p.pos, c.pos) <= p.radius + c.radius) {
                p.hitIds.push_back(c.id);
                float dmg = p.damage;
                if (!p.isAutoAttack && c.bkbTimer > 0.0f) {
                    dmg *= 0.4f;
                }
                applyDamageToChampion(c, dmg, p.ownerId, p.team, !p.isAutoAttack);
                if (p.isCrit || p.isUlt) {
                    const Champion* owner = findChampById(p.ownerId);
                    if ((owner && owner->isPlayer) || c.isPlayer) {
                        triggerCameraShake(p.isUlt ? 6.0f : 5.0f, p.isUlt ? 0.20f : 0.16f);
                        triggerRumble(p.isUlt ? 0.70f : 0.55f, 0.70f, p.isUlt ? 160 : 120);
                    }
                }
                if (p.isAutoAttack) {
                    if (auto* atk = findChampById(p.ownerId)) {
                        float ls = lifestealRatio(*atk);
                        if (ls > 0.0f) atk->hp = std::min(atk->maxHp, atk->hp + dmg * ls);
                        triggerChainLightning(*atk, c.pos, c.id, dmg);
                    }
                } else if (c.bkbTimer > 0.0f) {
                    if (p.stunDuration > 0.0f || p.slowDuration > 0.0f) {
                        addPopup(c.pos, "IMMUNE!", 0xFACC15FF);
                    }
                } else {
                    if (p.stunDuration > 0.0f) {
                        c.stunTimer = std::max(c.stunTimer, p.stunDuration);
                        addPopup(c.pos, "STUN!", 0xFACC15FF);
                    }
                    if (p.slowDuration > 0.0f) {
                        c.slowTimer = std::max(c.slowTimer, p.slowDuration);
                        addPopup(c.pos, "SLOW!", 0x38BDF8FF);
                    }
                }
                if (!p.piercing) { p.life = 0.0f; break; }
            }
        }
        if (p.life <= 0.0f) continue;

        for (auto& m : minions_) {
            if (!m.alive || alreadyHit(m.id)) continue;
            bool isEnemy = (m.team != p.team);
            bool isDeniableAlly = (p.canDeny && m.team == p.team && m.hp < m.maxHp * 0.5f);
            if (!isEnemy && !isDeniableAlly) continue;
            if (dist(p.pos, m.pos) <= p.radius + m.radius) {
                p.hitIds.push_back(m.id);
                applyDamageToMinion(m, p.damage, p.ownerId, !p.isAutoAttack);
                if (p.isAutoAttack && isEnemy) {
                    if (auto* atk = findChampById(p.ownerId)) {
                        float ls = lifestealRatio(*atk);
                        if (ls > 0.0f) atk->hp = std::min(atk->maxHp, atk->hp + p.damage * ls);
                        triggerChainLightning(*atk, m.pos, m.id, p.damage);
                    }
                }
                if (!p.piercing) { p.life = 0.0f; break; }
            }
        }
        if (p.life <= 0.0f) continue;

        for (auto& t : towers_) {
            if (!t.alive || t.team == p.team || alreadyHit(t.id)) continue;
            if (dist(p.pos, t.pos) <= p.radius + t.radius) {
                p.hitIds.push_back(t.id);
                applyDamageToTower(t, p.damage, p.ownerId);
                if (!p.piercing) { p.life = 0.0f; break; }
            }
        }
        if (p.life <= 0.0f) continue;

        for (auto& j : jungle_) {
            if (!j.alive || alreadyHit(j.id)) continue;
            if (dist(p.pos, j.pos) <= p.radius + j.radius) {
                p.hitIds.push_back(j.id);
                applyDamageToJungle(j, p.damage, p.ownerId, !p.isAutoAttack);
                if (p.isAutoAttack) {
                    if (auto* atk = findChampById(p.ownerId)) {
                        float ls = lifestealRatio(*atk);
                        if (ls > 0.0f) atk->hp = std::min(atk->maxHp, atk->hp + p.damage * ls);
                        triggerChainLightning(*atk, j.pos, j.id, p.damage);
                    }
                }
                if (!p.piercing) { p.life = 0.0f; break; }
            }
        }
    }
}

void Game::updateZones(float dt) {
    for (auto& z : zones_) {
        z.timer -= dt;
        z.tickTimer -= dt;
        if (z.tickTimer <= 0.0f) {
            z.tickTimer = 0.25f;
            float dmg = z.dps * 0.25f;
            for (auto& c : champions_) {
                if (c.alive && c.team != z.team && dist(z.pos, c.pos) <= z.radius) {
                    float effectiveDmg = (c.bkbTimer > 0.0f) ? (dmg * 0.4f) : dmg;
                    applyDamageToChampion(c, effectiveDmg, z.ownerId, z.team, true);
                }
            }
            for (auto& m : minions_) {
                if (m.alive && m.team != z.team && dist(z.pos, m.pos) <= z.radius) {
                    applyDamageToMinion(m, dmg, z.ownerId, true);
                }
            }
        }
    }
}

void Game::updateRunes(float dt) {
    runeTimer_ -= dt;
    if (runeTimer_ <= 0.0f) {
        runeTimer_ = 45.0f;
        runes_.clear();
        Vec2 spots[2] = {{1120.0f, 1120.0f}, {2480.0f, 2480.0f}};
        int spotIdx = static_cast<int>(matchTime_) % 2;
        RuneType rType = static_cast<RuneType>(static_cast<int>(matchTime_ / 13.0f) % 3);
        runes_.push_back({rType, spots[spotIdx], true});
    }

    for (auto& r : runes_) {
        if (!r.active) continue;
        for (auto& c : champions_) {
            if (!c.alive || dist(c.pos, r.pos) > c.radius + 24.0f) continue;
            r.active = false;
            if (r.type == RuneType::DoubleDamage) {
                c.ddTimer = 20.0f;
                addPopup(c.pos, "DOUBLE DMG RUNE!", 0x38BDF8FF);
            } else if (r.type == RuneType::Haste) {
                c.hasteTimer = 20.0f;
                addPopup(c.pos, "HASTE RUNE!", 0xEF4444FF);
            } else {
                c.hp = std::min(c.maxHp, c.hp + 280.0f);
                c.mana = std::min(c.maxMana, c.mana + 180.0f);
                addPopup(c.pos, "REGEN RUNE!", 0x4ADE80FF);
            }
            if (c.isPlayer) {
                playerRunesCollected_++;
                if (playerRunesCollected_ >= 2) {
                    unlockAchievement("rune_hunter");
                }
            }
            break;
        }
    }
}

void Game::updatePopups(float dt) {
    for (auto& f : popups_) {
        f.timer -= dt;
        f.pos.y -= 28.0f * dt;
    }
}

void Game::applyDamageToChampion(Champion& target, float dmg, int attackerChampId, Team attackerTeam, bool isAbility) {
    if (attackerChampId > 0) {
        if (auto* atk = findChampById(attackerChampId)) {
            atk->lastHitEnemyChampTime = matchTime_;
            if (isAbility && atk->alive && attackerTeam != target.team) {
                float sv = spellVampRatio(*atk);
                if (sv > 0.0f) {
                    atk->hp = std::min(atk->maxHp, atk->hp + dmg * sv);
                }
            }
        }
        if (attackerTeam != target.team) {
            bool updated = false;
            for (auto& entry : target.recentAttackers) {
                if (entry.first == attackerChampId) {
                    entry.second = matchTime_;
                    updated = true;
                    break;
                }
            }
            if (!updated) {
                target.recentAttackers.emplace_back(attackerChampId, matchTime_);
            }
        }
    }
    if (target.shield > 0.0f) {
        float absorbed = std::min(target.shield, dmg);
        target.shield -= absorbed;
        dmg -= absorbed;
    }
    if (dmg > 0.0f) {
        target.hitFlashTimer = 0.10f;
        if (target.isPlayer) {
            pushSound(SoundEvent::HitImpact);
            if (dmg >= 90.0f) triggerRumble(0.65f, 0.45f, 140);
        } else if (attackerChampId > 0) {
            if (const auto* atk = findChampById(attackerChampId); atk && atk->isPlayer) {
                pushSound(SoundEvent::HitImpact);
                if (isAbility && dmg >= 100.0f) triggerRumble(0.50f, 0.60f, 120);
            }
        }
    }
    target.hp -= dmg;
    if (target.hp <= 0.0f && target.alive) {
        target.alive = false;
        pushSound(SoundEvent::ChampKill);
        target.deaths++;
        target.multiKillCount = 0;
        target.multiKillTimer = 0.0f;
        target.respawnTimer = 6.0f + target.level * 1.2f;
        if (attackerTeam == Team::Blue) blueKills_++;
        else if (attackerTeam == Team::Red) redKills_++;

        bool playerAssisted = false;
        for (const auto& entry : target.recentAttackers) {
            if (entry.first != attackerChampId && (matchTime_ - entry.second) <= 10.0f) {
                if (auto* assister = findChampById(entry.first)) {
                    if (assister->team != target.team) {
                        assister->assists++;
                        if (assister->isPlayer) playerAssisted = true;
                    }
                }
            }
        }
        target.recentAttackers.clear();

        if (auto* atk = findChampById(attackerChampId)) {
            atk->kills++;
            atk->gold += 180;
            addPopup(target.pos, "+180g KILL!", 0xFBBF24FF);
            if (atk->team != target.team) {
                atk->multiKillCount = (atk->multiKillTimer > 0.0f) ? (atk->multiKillCount + 1) : 1;
                atk->multiKillTimer = 10.0f;
                if (atk->multiKillCount >= 2) {
                    std::string headline = "DOUBLE KILL!";
                    uint32_t bannerCol = 0x38BDF8FF;
                    if (atk->multiKillCount == 3) {
                        headline = "TRIPLE KILL!";
                        bannerCol = 0xFB923CFF;
                    } else if (atk->multiKillCount >= 4) {
                        headline = "RAMPAGE!";
                        bannerCol = 0xF43F5EFF;
                    }
                    addPopup(atk->pos, headline, bannerCol);
                    std::string teamTag = (atk->team == Team::Blue) ? "BLUE TEAM" : "RED TEAM";
                    banners_.push_back({headline, atk->name + " - " + teamTag, bannerCol, 3.2f, 3.2f});
                }
            }
            if (!firstBloodClaimed_) {
                firstBloodClaimed_ = true;
                if (atk->isPlayer) {
                    unlockAchievement("first_blood");
                }
            }

            // Shadow of War Nemesis Rival System
            if (target.isPlayer && !atk->isPlayer && atk->team != target.team) {
                if (!atk->isNemesis) {
                    for (auto& other : champions_) {
                        if (other.id != atk->id && other.isNemesis) {
                            other.isNemesis = false;
                            other.nemesisBounty = 0;
                            other.nemesisKillsOnPlayer = 0;
                        }
                    }
                }
                atk->isNemesis = true;
                atk->nemesisBounty = (atk->nemesisKillsOnPlayer == 0) ? 150 : (atk->nemesisBounty + 75);
                atk->nemesisKillsOnPlayer++;
                addPopup(atk->pos, "NEMESIS CROWNED! +" + std::to_string(atk->nemesisBounty) + "G", 0xF59E0BFF);
                toasts_.push_back({"NEMESIS RIVAL", atk->name + " CROWNED +" + std::to_string(atk->nemesisBounty) + "G", 4.0f});
            } else if (target.isNemesis && atk->team != target.team) {
                int bounty = target.nemesisBounty;
                if (atk->isPlayer) {
                    atk->gold += bounty;
                    addPopup(target.pos, "NEMESIS AVENGED! +" + std::to_string(bounty) + "G", 0xFACC15FF);
                    toasts_.push_back({"NEMESIS AVENGED", "CLAIMED +" + std::to_string(bounty) + "G BOUNTY", 4.0f});
                } else if (playerAssisted) {
                    if (Champion* p = mutablePlayer()) {
                        p->gold += bounty;
                    }
                    addPopup(target.pos, "NEMESIS AVENGED! +" + std::to_string(bounty) + "G", 0xFACC15FF);
                    toasts_.push_back({"NEMESIS AVENGED", "CLAIMED +" + std::to_string(bounty) + "G BOUNTY", 4.0f});
                } else {
                    atk->gold += bounty;
                    addPopup(target.pos, "NEMESIS SLAIN! +" + std::to_string(bounty) + "G", 0xFACC15FF);
                }
                target.isNemesis = false;
                target.nemesisBounty = 0;
                target.nemesisKillsOnPlayer = 0;
            }
        } else if (!firstBloodClaimed_) {
            firstBloodClaimed_ = true;
        }
        awardXpNear(target.pos, attackerTeam, 85.0f);
    }
}

void Game::applyDamageToMinion(Minion& m, float dmg, int attackerChampId, bool isAbility) {
    if (m.baronEmpowered) dmg *= 0.7f;
    if (isAbility && attackerChampId > 0) {
        if (auto* atk = findChampById(attackerChampId)) {
            if (atk->alive && atk->team != m.team) {
                float sv = spellVampRatio(*atk);
                if (sv > 0.0f) {
                    atk->hp = std::min(atk->maxHp, atk->hp + dmg * sv);
                }
            }
        }
    }
    if (dmg > 0.0f) {
        m.hitFlashTimer = 0.10f;
    }
    m.hp -= dmg;
    if (m.hp <= 0.0f && m.alive) {
        m.alive = false;
        Team killerTeam = (m.team == Team::Blue) ? Team::Red : Team::Blue;
        if (auto* atk = findChampById(attackerChampId)) {
            if (atk->team == m.team) {
                // Creep Deny: deny enemy gold and halve enemy XP
                addPopup(m.pos, "DENIED!", 0x94A3B8FF);
                awardXpNear(m.pos, killerTeam, 11.0f);
                return;
            }
            int g = m.isCaster ? 32 : 24;
            atk->gold += g;
            atk->cs++;
            if (atk->isPlayer) {
                addPopup(m.pos, "+" + std::to_string(g) + "g", 0xFACC15FF);
            }
        }
        awardXpNear(m.pos, killerTeam, 22.0f);
    }
}

void Game::applyDamageToTower(Tower& t, float dmg, int attackerChampId) {
    if (auto* atk = findChampById(attackerChampId)) {
        if (atk->heraldBuffTimer > 0.0f) dmg *= 1.45f;
    }
    if (dmg > 0.0f) {
        t.hitFlashTimer = 0.10f;
    }
    t.hp -= dmg;
    if (t.hp <= 0.0f && t.alive) {
        t.alive = false;
        pushSound(SoundEvent::TowerDestroy);
        triggerCameraShake(10.0f, 0.35f);
        triggerRumble(0.90f, 0.50f, 240);
        Team killerTeam = (t.team == Team::Blue) ? Team::Red : Team::Blue;
        for (auto& c : champions_) {
            if (c.team == killerTeam) c.gold += 200;
        }
        if (auto* atk = findChampById(attackerChampId)) {
            atk->gold += 100;
        }
        if (t.team == Team::Red) {
            matchRedTowersDown_++;
            const Champion* p = player();
            const Champion* atk = findChampById(attackerChampId);
            if ((atk && atk->isPlayer) || (p && p->alive && dist(p->pos, t.pos) < 550.0f)) {
                unlockAchievement("tower_destroyer");
            }
        }
        addPopup(t.pos, "TOWER DESTROYED! +200g", 0xFBBF24FF);
    }
}

void Game::applyDamageToJungle(JungleCamp& j, float dmg, int attackerChampId, bool isAbility) {
    if (isAbility && attackerChampId > 0) {
        if (auto* atk = findChampById(attackerChampId)) {
            if (atk->alive) {
                float sv = spellVampRatio(*atk);
                if (sv > 0.0f) {
                    atk->hp = std::min(atk->maxHp, atk->hp + dmg * sv);
                }
            }
        }
    }
    if (dmg > 0.0f) {
        j.hitFlashTimer = 0.10f;
    }
    j.hp -= dmg;
    if (j.hp <= 0.0f && j.alive) {
        j.alive = false;
        j.respawnTimer = (j.name == "Baron") ? 90.0f : 40.0f;
        if (auto* atk = findChampById(attackerChampId)) {
            atk->gold += 110;
            atk->hp = std::min(atk->maxHp, atk->hp + 140.0f);
            atk->mana = std::min(atk->maxMana, atk->mana + 100.0f);

            if (j.name == "Sentinel") {
                atk->blueBuffTimer = 30.0f;
                addPopup(j.pos, "+110g BLUE BUFF!", 0x38BDF8FF);
            } else if (j.name == "Bramble") {
                atk->redBuffTimer = 30.0f;
                addPopup(j.pos, "+110g RED BUFF!", 0xF87171FF);
            } else if (j.name == "Drake") {
                for (auto& ally : champions_) {
                    if (ally.team == atk->team) ally.drakeBuffTimer = 45.0f;
                }
                addPopup(j.pos, "DRAKE TEAM BUFF!", 0xFBBF24FF);
            } else if (j.name == "Baron") {
                for (auto& ally : champions_) {
                    if (ally.team == atk->team) {
                        ally.gold += 250;
                        if (ally.alive) ally.baronBuffTimer = 60.0f;
                    }
                }
                addPopup(j.pos, "BARON NASHOR SLAIN!", 0xA855F7FF);
            } else { // Herald
                atk->heraldBuffTimer = 40.0f;
                addPopup(j.pos, "HERALD SIEGE!", 0xC084FCFF);
            }
            if (atk->team == Team::Blue && (j.name == "Drake" || j.name == "Herald" || j.name == "Baron")) {
                matchEpicsSlain_++;
                const Champion* p = player();
                if (atk->isPlayer || (p && p->alive && dist(p->pos, j.pos) < 600.0f)) {
                    if (j.name == "Drake") unlockAchievement("dragon_slayer");
                    if (j.name == "Baron") unlockAchievement("baron_slayer");
                }
            }
            if (atk->isPlayer) {
                playerJungleClears_++;
            }
            awardXpNear(j.pos, atk->team, 55.0f);
        }
    }
}

void Game::updateStealth() {
    for (auto& c : champions_) {
        if (!c.alive) {
            c.inBrush = false;
            c.stealthed = false;
            continue;
        }
        c.inBrush = map_.isInBrush(c.pos);
        if (!c.inBrush) {
            c.stealthed = false;
            continue;
        }
        bool revealed = false;
        for (const auto& e : champions_) {
            if (e.alive && e.team != c.team && dist(c.pos, e.pos) < 170.0f) {
                revealed = true;
                break;
            }
        }
        if (!revealed) {
            for (const auto& t : towers_) {
                if (t.alive && t.team != c.team && dist(c.pos, t.pos) < t.range) {
                    revealed = true;
                    break;
                }
            }
        }
        if (!revealed) {
            for (const auto& w : wards_) {
                if (w.team != c.team && w.timer > 0.0f && dist(c.pos, w.pos) < w.visionRadius) {
                    revealed = true;
                    break;
                }
            }
        }
        c.stealthed = !revealed;
    }
}

bool Game::isVisibleToTeam(Vec2 pos, Team team) const {
    for (const auto& c : champions_) {
        if (c.alive && c.team == team && dist(pos, c.pos) <= 440.0f) return true;
    }
    for (const auto& m : minions_) {
        if (m.alive && m.team == team && dist(pos, m.pos) <= 270.0f) return true;
    }
    for (const auto& t : towers_) {
        if (t.alive && t.team == team && dist(pos, t.pos) <= std::max(t.range + 60.0f, 420.0f)) return true;
    }
    for (const auto& w : wards_) {
        if (w.team == team && w.timer > 0.0f && dist(pos, w.pos) <= w.visionRadius) return true;
    }
    return false;
}

void Game::awardXpNear(Vec2 pos, Team team, float amount) {
    for (auto& c : champions_) {
        if (!c.alive || c.team != team) continue;
        if (dist(c.pos, pos) <= 520.0f) {
            c.xp += amount;
            while (c.xp >= c.xpToNext && c.level < 18) {
                c.xp -= c.xpToNext;
                c.level++;
                if (c.isPlayer) pushSound(SoundEvent::LevelUp);
                c.xpToNext += 45.0f;
                c.maxHp += 65.0f;
                c.hp += 65.0f;
                c.attackDamage += 6.0f;
                c.abilityPower += 5.0f;
                if (c.isPlayer) {
                    addPopup(c.pos, "LEVEL UP!", 0x38BDF8FF);
                    if (c.level == 6 || c.level == 11 || c.level == 16) {
                        c.pendingBoonDrafts++;
                        if (!c.boonDraftOpen) {
                            c.boonDraftOpen = true;
                            c.boonCursor = 0;
                            c.shopOpen = false;
                            c.tpSelecting = false;
                            scoreboardOpen_ = false;
                        }
                        addPopup(c.pos, "BOON DRAFT READY!", 0xFACC15FF);
                    }
                }
            }
        }
    }
}

void Game::addPopup(Vec2 pos, const std::string& text, uint32_t color) {
    if (popups_.size() < 40) {
        popups_.push_back({pos, text, 0.95f, color});
    }
}

void Game::triggerChainLightning(Champion& caster, Vec2 impactPos, int primaryTargetId, float aaDmg) {
    int rank = caster.boonRanks[static_cast<size_t>(BoonId::ChainLightningAA)];
    if (rank <= 0) return;

    float arcDmg = aaDmg * (0.45f + 0.20f * static_cast<float>(rank - 1));
    constexpr float ARC_RANGE = 240.0f;
    int bouncesLeft = 2;

    for (auto& e : champions_) {
        if (bouncesLeft <= 0) break;
        if (e.alive && e.team != caster.team && e.id != primaryTargetId &&
            dist(impactPos, e.pos) <= ARC_RANGE) {
            applyDamageToChampion(e, arcDmg, caster.id, caster.team);
            lightningArcs_.push_back({impactPos, e.pos, 0.22f});
            bouncesLeft--;
        }
    }
    for (auto& m : minions_) {
        if (bouncesLeft <= 0) break;
        if (m.alive && m.team != caster.team && m.id != primaryTargetId &&
            dist(impactPos, m.pos) <= ARC_RANGE) {
            applyDamageToMinion(m, arcDmg, caster.id);
            lightningArcs_.push_back({impactPos, m.pos, 0.22f});
            bouncesLeft--;
        }
    }
    for (auto& j : jungle_) {
        if (bouncesLeft <= 0) break;
        if (j.alive && j.id != primaryTargetId && dist(impactPos, j.pos) <= ARC_RANGE) {
            applyDamageToJungle(j, arcDmg, caster.id);
            lightningArcs_.push_back({impactPos, j.pos, 0.22f});
            bouncesLeft--;
        }
    }
}

void Game::triggerCooldownDash(Champion& caster) {
    int rank = caster.boonRanks[static_cast<size_t>(BoonId::CooldownDash)];
    if (rank <= 0) return;

    float shave = 1.5f * static_cast<float>(rank);
    caster.cdQ = std::max(0.0f, caster.cdQ - shave);
    caster.cdW = std::max(0.0f, caster.cdW - shave);
    caster.cdE = std::max(0.0f, caster.cdE - shave);
    caster.cdR = std::max(0.0f, caster.cdR - shave);
}

void Game::triggerCameraShake(float intensity, float duration) {
    shakeIntensity_ = std::max(shakeIntensity_, intensity);
    shakeTimer_ = std::max(shakeTimer_, duration);
}

void Game::triggerRumble(float lowFreq, float highFreq, uint32_t durationMs) {
    pendingRumble_.lowFreq = std::max(pendingRumble_.lowFreq, std::clamp(lowFreq, 0.0f, 1.0f));
    pendingRumble_.highFreq = std::max(pendingRumble_.highFreq, std::clamp(highFreq, 0.0f, 1.0f));
    pendingRumble_.durationMs = std::max(pendingRumble_.durationMs, durationMs);
}

RumbleRequest Game::consumeRumble() {
    RumbleRequest out = pendingRumble_;
    pendingRumble_ = {};
    return out;
}

void Game::pushSound(SoundEvent ev) {
    if (pendingSounds_.size() < 32) {
        pendingSounds_.push_back(ev);
    }
}

std::vector<SoundEvent> Game::consumeSounds() {
    std::vector<SoundEvent> out;
    out.swap(pendingSounds_);
    return out;
}

void Game::applyBoonChoice(Champion& c, BoonId id) {
    size_t idx = static_cast<size_t>(id) % 3;
    c.boonRanks[idx]++;
    addPopup(c.pos, boonName(id) + "!", 0xFACC15FF);
    toasts_.push_back({"BOON SELECTED", boonName(id) + " R" + std::to_string(c.boonRanks[idx]), 3.5f});
}

Champion* Game::findChampById(int id) {
    if (id <= 0) return nullptr;
    for (auto& c : champions_) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

Vec2 Game::findNearestEnemyTarget(Vec2 pos, Team myTeam, float range) const {
    float bestD = range;
    Vec2 best{0.0f, 0.0f};
    bool found = false;

    for (const auto& c : champions_) {
        if (!c.alive || c.team == myTeam) continue;
        float d = dist(pos, c.pos);
        if (d < bestD) { bestD = d; best = c.pos; found = true; }
    }
    if (!found) {
        for (const auto& m : minions_) {
            if (!m.alive || m.team == myTeam) continue;
            float d = dist(pos, m.pos);
            if (d < bestD) { bestD = d; best = m.pos; found = true; }
        }
    }
    if (!found) {
        for (const auto& t : towers_) {
            if (!t.alive || t.team == myTeam) continue;
            float d = dist(pos, t.pos);
            if (d < bestD) { bestD = d; best = t.pos; found = true; }
        }
    }
    if (!found) {
        for (const auto& j : jungle_) {
            if (!j.alive) continue;
            float d = dist(pos, j.pos);
            if (d < bestD) { bestD = d; best = j.pos; found = true; }
        }
    }
    return found ? best : Vec2{0.0f, 0.0f};
}

namespace {

std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

std::vector<std::string> parseJsonStringArray(const std::string& json, const std::string& key) {
    std::vector<std::string> result;
    const std::string pattern = "\"" + key + "\"";
    size_t keyPos = json.find(pattern);
    if (keyPos == std::string::npos) return result;
    size_t bracketStart = json.find('[', keyPos + pattern.size());
    if (bracketStart == std::string::npos) return result;

    size_t i = bracketStart + 1;
    while (i < json.size()) {
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\n' || json[i] == '\r' || json[i] == ',')) {
            ++i;
        }
        if (i >= json.size() || json[i] == ']') break;
        if (json[i] == '"') {
            ++i;
            std::string val;
            while (i < json.size() && json[i] != '"') {
                if (json[i] == '\\' && i + 1 < json.size()) {
                    ++i;
                }
                val += json[i++];
            }
            if (i < json.size() && json[i] == '"') ++i;
            result.push_back(val);
        } else {
            ++i;
        }
    }
    return result;
}

} // namespace

void Game::initAchievements() {
    achievements_ = {
        {"first_blood", "FIRST BLOOD", "SCORE THE FIRST CHAMPION KILL", false},
        {"tower_destroyer", "TOWER DESTROYER", "DESTROY AN ENEMY TOWER", false},
        {"dragon_slayer", "DRAGON SLAYER", "SLAY THE DRAKE IN THE RIVER PIT", false},
        {"baron_slayer", "BARON SLAYER", "SLAY BARON NASHOR", false},
        {"5v5_victor", "5V5 VICTOR", "WIN A MATCH BY DESTROYING THE ENEMY NEXUS", false},
    };
}

void Game::setSavePath(const std::string& path) {
    savePath_ = path;
    size_t pos = path.rfind("achievements.json");
    if (pos == std::string::npos) {
        pos = path.rfind("achievements.txt");
    }
    if (pos != std::string::npos) {
        careerPath_ = path.substr(0, pos) + "career.txt";
    } else {
        careerPath_ = path + ".career";
    }
    loadAchievements();
    loadCareer();
}

void Game::loadAchievements() {
    if (savePath_.empty()) return;
    std::ifstream in(savePath_);
    if (!in.is_open()) return;
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (content.find('{') != std::string::npos) {
        const auto unlockedIds = parseJsonStringArray(content, "unlocked");
        for (const auto& id : unlockedIds) {
            for (auto& a : achievements_) {
                if (a.id == id) a.unlocked = true;
            }
        }
        return;
    }
    // Legacy line-delimited fallback
    std::istringstream lines(content);
    std::string line;
    while (std::getline(lines, line)) {
        for (auto& a : achievements_) {
            if (a.id == line) a.unlocked = true;
        }
    }
}

void Game::saveAchievements() const {
    if (savePath_.empty()) return;
    std::ofstream out(savePath_, std::ios::trunc);
    if (!out.is_open()) return;

    std::vector<std::string> unlockedIds;
    for (const auto& a : achievements_) {
        if (a.unlocked) unlockedIds.push_back(a.id);
    }

    out << "{\n";
    out << "  \"version\": 1,\n";
    out << "  \"unlocked\": [";
    for (size_t i = 0; i < unlockedIds.size(); ++i) {
        if (i > 0) out << ", ";
        out << "\"" << jsonEscape(unlockedIds[i]) << "\"";
    }
    out << "],\n";
    out << "  \"achievements\": [\n";
    for (size_t i = 0; i < achievements_.size(); ++i) {
        const auto& a = achievements_[i];
        out << "    {\"id\": \"" << jsonEscape(a.id)
            << "\", \"title\": \"" << jsonEscape(a.title)
            << "\", \"unlocked\": " << (a.unlocked ? "true" : "false") << "}";
        if (i + 1 < achievements_.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n";
    out << "}\n";
}

void Game::unlockAchievement(const std::string& id) {
    for (auto& a : achievements_) {
        if (a.id == id && !a.unlocked) {
            a.unlocked = true;
            toasts_.push_back({a.title, a.desc, 4.0f, 4.0f});
            career_.summonerXp += 50;
            saveAchievements();
            saveCareer();
            break;
        }
    }
}

void Game::loadCareer() {
    if (careerPath_.empty()) return;
    std::ifstream in(careerPath_);
    if (!in.is_open()) return;
    career_.mastery = {};
    in >> career_.summonerXp
       >> career_.matchesPlayed
       >> career_.wins
       >> career_.totalKills
       >> career_.totalDeaths
       >> career_.totalCs
       >> career_.totalTowers
       >> career_.totalEpics;
    for (size_t i = 0; i < career_.mastery.size(); ++i) {
        int g = 0, w = 0, k = 0;
        if (in >> g >> w >> k) {
            career_.mastery[i] = {g, w, k};
        } else {
            break;
        }
    }
}

void Game::saveCareer() const {
    if (careerPath_.empty()) return;
    std::ofstream out(careerPath_, std::ios::trunc);
    if (!out.is_open()) return;
    out << career_.summonerXp << "\n"
        << career_.matchesPlayed << "\n"
        << career_.wins << "\n"
        << career_.totalKills << "\n"
        << career_.totalDeaths << "\n"
        << career_.totalCs << "\n"
        << career_.totalTowers << "\n"
        << career_.totalEpics << "\n";
    for (const auto& m : career_.mastery) {
        out << m.games << " " << m.wins << " " << m.kills << "\n";
    }
}

MvpSummary Game::computeMvp(Team winningTeam) const {
    MvpSummary best;
    if (champions_.empty()) return best;

    const Champion* mvp = &champions_.front();
    auto scoreOf = [winningTeam](const Champion& c) -> int {
        return c.kills * 100 + c.assists * 50 - c.deaths * 40 + c.cs * 4 + c.gold / 50 +
               (c.team == winningTeam ? 50 : 0);
    };
    int bestScore = scoreOf(*mvp);

    for (size_t i = 1; i < champions_.size(); ++i) {
        const Champion& c = champions_[i];
        int s = scoreOf(c);
        bool better = (s > bestScore);
        if (s == bestScore) {
            if (c.kills != mvp->kills) better = c.kills > mvp->kills;
            else if (c.assists != mvp->assists) better = c.assists > mvp->assists;
            else if (c.deaths != mvp->deaths) better = c.deaths < mvp->deaths;
            else if (c.cs != mvp->cs) better = c.cs > mvp->cs;
            else if ((c.team == winningTeam) != (mvp->team == winningTeam)) better = (c.team == winningTeam);
            else better = c.isPlayer && !mvp->isPlayer;
        }
        if (better) {
            mvp = &c;
            bestScore = s;
        }
    }

    best.championId = mvp->id;
    best.team = mvp->team;
    best.name = mvp->name;
    best.kills = mvp->kills;
    best.deaths = mvp->deaths;
    best.assists = mvp->assists;
    best.cs = mvp->cs;
    best.gold = mvp->gold;
    best.score = bestScore;
    best.statLine = "MVP: " + mvp->name + " " +
                    std::to_string(mvp->kills) + "/" +
                    std::to_string(mvp->deaths) + "/" +
                    std::to_string(mvp->assists) + " " +
                    std::to_string(mvp->cs) + "CS " +
                    std::to_string(mvp->gold) + "G";
    return best;
}

void Game::recordMatchEnd(bool victory) {
    if (matchRecorded_) return;
    matchRecorded_ = true;
    pushSound(victory ? SoundEvent::Victory : SoundEvent::Defeat);

    lastMatchMvp_ = computeMvp(victory ? Team::Blue : Team::Red);

    const Champion* p = player();
    int kills = p ? p->kills : 0;
    int deaths = p ? p->deaths : 0;
    int cs = p ? p->cs : 0;
    ChampClass cls = p ? p->archetype : selectedClass;

    int prevLvl = career_.summonerLevel();
    int xpEarned = (victory ? 150 : 80) + kills * 15 + cs + matchRedTowersDown_ * 20 + matchEpicsSlain_ * 25;
    lastMatchXpEarned_ = xpEarned;

    career_.summonerXp += xpEarned;
    career_.matchesPlayed++;
    if (victory) career_.wins++;
    career_.totalKills += kills;
    career_.totalDeaths += deaths;
    career_.totalCs += cs;
    career_.totalTowers += matchRedTowersDown_;
    career_.totalEpics += matchEpicsSlain_;

    auto& cm = career_.mastery[static_cast<size_t>(cls) % 6];
    cm.games++;
    if (victory) cm.wins++;
    cm.kills += kills;

    saveCareer();

    int newLvl = career_.summonerLevel();
    if (newLvl > prevLvl) {
        std::string desc = "PROFILE LEVEL UP!";
        if (prevLvl < 3 && newLvl >= 3) desc = "PERK UNLOCKED: +100G START!";
        else if (prevLvl < 5 && newLvl >= 5) desc = "PERK UNLOCKED: +80HP +5AD!";
        else if (prevLvl < 10 && newLvl >= 10) desc = "PERK UNLOCKED: +15SPD +8AP!";
        toasts_.push_back({"SUMMONER LVL " + std::to_string(newLvl), desc, 4.5f});
    }
}

int Game::unlockedAchievementCount() const {
    int count = 0;
    for (const auto& a : achievements_) {
        if (a.unlocked) count++;
    }
    return count;
}

} // namespace ln
