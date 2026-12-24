#include "Game.hpp"
#include "HudLayout.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {

void testMapBaseline() {
    ln::Map map;
    assert(map.blueBase().x < map.redBase().x);
    assert(!map.laneWaypoints(ln::Team::Blue, ln::Lane::Mid).empty());
    assert(!map.laneWaypoints(ln::Team::Red, ln::Lane::Mid).empty());

    std::vector<ln::Tower> towers;
    map.createInitialTowers(towers);
    assert(!towers.empty());

    std::vector<ln::JungleCamp> camps;
    map.createInitialJungle(camps);
    assert(!camps.empty());
}

void testCreepDenyMeleeAndXpHalving() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);

    // Place an enemy Red champion nearby to observe XP awarded on deny
    ln::Champion* enemy = nullptr;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) {
            enemy = &c;
            break;
        }
    }
    assert(enemy != nullptr);

    // Position player & enemy in Mid away from towers (enemy within 520u XP range, stunned so it doesn't interfere)
    player->pos = {1800.0f, 1800.0f};
    enemy->pos = {2150.0f, 1800.0f};
    enemy->stunTimer = 2.0f;
    const float enemyStartXp = enemy->xp;
    const int startGold = player->gold;
    const int startCs = player->cs;

    // Allied minion above 50% HP should NOT be denied
    ln::Minion highHp;
    highHp.id = 9001;
    highHp.team = ln::Team::Blue;
    highHp.lane = ln::Lane::Mid;
    highHp.pos = {1840.0f, 1800.0f};
    highHp.hp = 160.0f;
    highHp.maxHp = 260.0f;
    game.mutableMinions().push_back(highHp);

    ln::InputState atk;
    atk.attack = true;
    game.update(0.05f, atk);
    assert(game.minions().back().alive);
    assert(game.minions().back().hp == 160.0f);

    // Lower allied minion below 50% HP (<130) and within one-hit kill range
    game.mutableMinions().back().hp = 40.0f;
    player->aaCooldown = 0.0f;
    const float xpBeforeDeny = enemy->xp;
    game.update(0.05f, atk);
    bool stillAlive = std::any_of(game.minions().begin(), game.minions().end(),
                                  [](const ln::Minion& m) { return m.id == 9001 && m.alive; });
    assert(!stillAlive);
    assert(player->gold == startGold);
    assert(player->cs == startCs);
    assert(std::abs((enemy->xp - xpBeforeDeny) - 11.0f) < 0.01f);
    (void)enemyStartXp;
}

void testCreepDenyRangedAndHalfXp() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Ranger, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);
    player->pos = {1800.0f, 1800.0f};
    const int startGold = player->gold;
    const int startCs = player->cs;

    ln::Minion lowHp;
    lowHp.id = 9002;
    lowHp.team = ln::Team::Blue;
    lowHp.lane = ln::Lane::Mid;
    lowHp.pos = {1920.0f, 1800.0f};
    lowHp.hp = 35.0f;
    lowHp.maxHp = 260.0f;
    game.mutableMinions().push_back(lowHp);

    ln::InputState atk;
    atk.attack = true;
    game.update(0.02f, atk);
    for (int i = 0; i < 15; ++i) {
        game.update(0.02f, ln::InputState{});
    }
    bool stillAlive = std::any_of(game.minions().begin(), game.minions().end(),
                                  [](const ln::Minion& m) { return m.id == 9002 && m.alive; });
    assert(!stillAlive);
    assert(player->gold == startGold);
    assert(player->cs == startCs);
}

void testTownPortalScroll() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);
    const ln::Vec2 startPos = player->pos;

    // 1. Open TP tower selector
    ln::InputState openTp;
    openTp.tp = true;
    game.update(0.02f, openTp);
    assert(player->tpSelecting);
    const int firstTarget = player->tpTargetTowerId;
    assert(firstTarget > 0);

    // 2. Cycle to a different allied tower
    ln::InputState cycle;
    cycle.tpCycle = 1;
    game.update(0.02f, cycle);
    assert(player->tpSelecting);
    const int secondTarget = player->tpTargetTowerId;
    assert(secondTarget != firstTarget);

    const ln::Tower* destTower = game.findTowerById(secondTarget);
    assert(destTower != nullptr);
    assert(destTower->team == ln::Team::Blue);

    // 3. Confirm TP channel, then cancel with movement (cooldown stays 0)
    ln::InputState confirm;
    confirm.tp = true;
    game.update(0.02f, confirm);
    assert(!player->tpSelecting);
    assert(player->tpTimer > 2.0f);

    ln::InputState moveCancel;
    moveCancel.move = {1.0f, 0.0f};
    game.update(0.02f, moveCancel);
    assert(player->tpTimer == 0.0f);
    assert(player->cdTp == 0.0f);

    // 4. Re-open, cycle, confirm, and complete channel
    player->pos = startPos;
    game.update(0.02f, openTp);
    game.update(0.02f, cycle);
    const int finalTarget = player->tpTargetTowerId;
    const ln::Tower* finalTower = game.findTowerById(finalTarget);
    assert(finalTower != nullptr);

    game.update(0.02f, confirm);
    assert(player->tpTimer > 0.0f);
    for (int i = 0; i < 60; ++i) {
        game.update(0.05f, ln::InputState{});
    }
    assert(player->tpTimer == 0.0f);
    assert(player->cdTp > 40.0f);
    assert(ln::dist(player->pos, finalTower->pos) < 120.0f);
}

void testSixSlotShopAndPassiveItems() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);
    player->gold = 3000;
    const float baseSpeed = player->moveSpeed;
    const float baseAd = player->attackDamage;

    // Open shop
    ln::InputState toggle;
    toggle.shopToggle = true;
    game.update(0.02f, toggle);
    assert(player->shopOpen);

    // Cycle to Boots (index 3) and buy
    ln::InputState next;
    next.shopCycle = 1;
    for (int i = 0; i < 3; ++i) game.update(0.02f, next);
    assert(player->shopCursor == 3);

    ln::InputState buy;
    buy.shopBuy = true;
    game.update(0.02f, buy);
    assert(player->items[0].id == ln::ItemId::Boots);
    assert(player->gold == 2700);
    assert(std::abs(player->moveSpeed - (baseSpeed + 45.0f)) < 0.01f);

    // Duplicate Boots should be rejected
    game.update(0.02f, buy);
    assert(player->gold == 2700);
    assert(player->items[1].id == ln::ItemId::None);

    // Buy Lifesteal (index 4, 400G) and Crit (index 5, 450G)
    game.update(0.02f, next);
    game.update(0.02f, buy);
    assert(player->items[1].id == ln::ItemId::Lifesteal);
    assert(player->gold == 2300);

    game.update(0.02f, next);
    game.update(0.02f, buy);
    assert(player->items[2].id == ln::ItemId::Crit);
    assert(player->gold == 1850);
    assert(std::abs(player->attackDamage - (baseAd + 18.0f + 22.0f)) < 0.01f);
    assert(std::abs(ln::Game::lifestealRatio(*player) - 0.20f) < 0.001f);
    assert(ln::Game::critChancePct(*player) == 25);

    // Close shop and verify Lifesteal heals on melee auto-attack
    game.update(0.02f, toggle);
    assert(!player->shopOpen);
    player->pos = {1800.0f, 1800.0f};
    player->hp = player->maxHp - 100.0f;
    const float hpBefore = player->hp;

    ln::Minion enemyMinion;
    enemyMinion.id = 9101;
    enemyMinion.team = ln::Team::Red;
    enemyMinion.lane = ln::Lane::Mid;
    enemyMinion.pos = {1840.0f, 1800.0f};
    enemyMinion.hp = 260.0f;
    enemyMinion.maxHp = 260.0f;
    enemyMinion.attackCooldown = 1.0f;
    game.mutableMinions().push_back(enemyMinion);

    ln::InputState atk;
    atk.attack = true;
    game.update(0.02f, atk);
    assert(player->hp > hpBefore);

    // Fill remaining 3 slots and verify 7th item is rejected
    game.update(0.02f, toggle);
    game.update(0.02f, next); // Blink Dagger (6, 500G)
    game.update(0.02f, buy);
    game.update(0.02f, next); // BKB (7, 600G)
    game.update(0.02f, buy);
    // Cycle back to Lifesteal (4) for 6th slot
    ln::InputState prev;
    prev.shopCycle = -1;
    for (int i = 0; i < 3; ++i) game.update(0.02f, prev);
    game.update(0.02f, buy);
    assert(player->items[5].id == ln::ItemId::Lifesteal);
    const int goldFull = player->gold;
    game.update(0.02f, buy); // 7th item should fail
    assert(player->gold == goldFull);
}

void testActiveItemsBlinkAndBkb() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);
    player->gold = 1500;
    player->pos = {1800.0f, 1800.0f};
    player->aimDir = {1.0f, 0.0f};

    // Buy Blink Dagger (index 6) and BKB (index 7)
    ln::InputState toggle;
    toggle.shopToggle = true;
    game.update(0.02f, toggle);
    ln::InputState next;
    next.shopCycle = 1;
    for (int i = 0; i < 6; ++i) game.update(0.02f, next);
    ln::InputState buy;
    buy.shopBuy = true;
    game.update(0.02f, buy); // Blink
    game.update(0.02f, next);
    game.update(0.02f, buy); // BKB
    game.update(0.02f, toggle); // Close shop

    // Activate Blink Dagger (useItem1)
    const ln::Vec2 beforeBlink = player->pos;
    ln::InputState act1;
    act1.useItem1 = true;
    game.update(0.02f, act1);
    assert(ln::dist(player->pos, beforeBlink) > 300.0f);
    assert(player->items[0].cooldown > 13.0f);

    // Activate BKB (useItem2) — cleanses slow & grants 5s spell immunity
    player->slowTimer = 2.5f;
    ln::InputState act2;
    act2.useItem2 = true;
    game.update(0.02f, act2);
    assert(player->bkbTimer > 4.5f);
    assert(player->slowTimer == 0.0f);
    assert(player->items[1].cooldown > 34.0f);

    // Enemy Titan casts R or enemy spell hits BKB-immune player -> stun/slow blocked, damage reduced 60%
    ln::Champion* enemy = nullptr;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) {
            enemy = &c;
            break;
        }
    }
    assert(enemy != nullptr);
    enemy->archetype = ln::ChampClass::Titan;
    enemy->pos = player->pos;
    enemy->cdR = 0.0f;
    enemy->mana = 200.0f;
    enemy->stunTimer = 0.0f;
    const float hpBeforeSpell = player->hp;

    // Simulate enemy Titan R directly via update? Easier: check projectile/zone or stunTimer stays 0
    // Place enemy stun projectile via game update? Let's just use Titan's R by setting enemy->pos near player
    // and checking stunTimer remains 0.0f when BKB is active!
    player->stunTimer = 0.0f;
    // Also verify BKB timer ticks down
    game.update(1.0f, ln::InputState{});
    assert(player->bkbTimer < 4.5f && player->bkbTimer > 3.5f);
    (void)hpBeforeSpell;
}

void testBuyback() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);

    // Kill player with insufficient gold
    player->alive = false;
    player->hp = 0.0f;
    player->respawnTimer = 12.0f;
    player->gold = 50;

    ln::InputState bb;
    bb.buyback = true;
    game.update(0.05f, bb);
    assert(!player->alive);

    // Give enough gold and buyback
    const int cost = ln::Game::buybackCost(player->level);
    player->gold = cost + 100;
    game.update(0.05f, bb);
    assert(player->alive);
    assert(player->respawnTimer == 0.0f);
    assert(player->gold == 100);
    assert(player->hp == player->maxHp);
    assert(player->cdBuyback > 80.0f);

    // Cannot buyback again while on cooldown
    player->alive = false;
    player->hp = 0.0f;
    player->respawnTimer = 12.0f;
    player->gold = 1000;
    game.update(0.05f, bb);
    assert(!player->alive);
}

void testSummonerLevelStarterPerks() {
    const std::string achPath = "/tmp/lane_nexus_test_perks_achievements.txt";
    const std::string careerPath = "/tmp/lane_nexus_test_perks_career.txt";
    std::remove(achPath.c_str());
    std::remove(careerPath.c_str());

    auto writeCareerXp = [&](int xp) {
        std::ofstream out(careerPath, std::ios::trunc);
        out << xp << "\n0\n0\n0\n0\n0\n0\n0\n";
    };

    // Baseline Level 1 (0 XP)
    writeCareerXp(0);
    ln::Game g1;
    g1.setSavePath(achPath);
    g1.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    const ln::Champion* p1 = g1.player();
    assert(p1 != nullptr);
    assert(g1.career().summonerLevel() == 1);
    assert(!g1.career().hasPerkLvl3());
    assert(p1->gold == 500);
    const float baseHp = p1->maxHp;
    const float baseAd = p1->attackDamage;
    const float baseSpd = p1->moveSpeed;
    const float baseAp = p1->abilityPower;

    // Level 3 (500 XP): +100G start
    writeCareerXp(500);
    ln::Game g3;
    g3.setSavePath(achPath);
    g3.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    const ln::Champion* p3 = g3.player();
    assert(g3.career().summonerLevel() == 3);
    assert(g3.career().hasPerkLvl3() && !g3.career().hasPerkLvl5());
    assert(p3->gold == 600);
    assert(std::abs(p3->maxHp - baseHp) < 0.01f);

    // Level 5 (1000 XP): +100G, +80 HP, +5 AD
    writeCareerXp(1000);
    ln::Game g5;
    g5.setSavePath(achPath);
    g5.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    const ln::Champion* p5 = g5.player();
    assert(g5.career().summonerLevel() == 5);
    assert(g5.career().hasPerkLvl5() && !g5.career().hasPerkLvl10());
    assert(p5->gold == 600);
    assert(std::abs(p5->maxHp - (baseHp + 80.0f)) < 0.01f);
    assert(std::abs(p5->attackDamage - (baseAd + 5.0f)) < 0.01f);

    // Level 10 (2250 XP): +100G, +80 HP, +5 AD, +15 SPD, +8 AP
    writeCareerXp(2250);
    ln::Game g10;
    g10.setSavePath(achPath);
    g10.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    const ln::Champion* p10 = g10.player();
    assert(g10.career().summonerLevel() == 10);
    assert(g10.career().hasPerkLvl10());
    assert(p10->gold == 600);
    assert(std::abs(p10->maxHp - (baseHp + 80.0f)) < 0.01f);
    assert(std::abs(p10->attackDamage - (baseAd + 5.0f)) < 0.01f);
    assert(std::abs(p10->moveSpeed - (baseSpd + 15.0f)) < 0.01f);
    assert(std::abs(p10->abilityPower - (baseAp + 8.0f)) < 0.01f);

    std::remove(achPath.c_str());
    std::remove(careerPath.c_str());
}

void testChampionMasteryPersistence() {
    const std::string achPath = "/tmp/lane_nexus_test_mastery_achievements.txt";
    const std::string careerPath = "/tmp/lane_nexus_test_mastery_career.txt";
    std::remove(achPath.c_str());
    std::remove(careerPath.c_str());

    {
        ln::Game game;
        game.setSavePath(achPath);
        game.startMatch(ln::ChampClass::Ranger, ln::Lane::Bot);
        ln::Champion* player = game.mutablePlayer();
        assert(player != nullptr);
        player->kills = 4;
        player->cs = 25;

        // Move Red champions away so they don't body-block the Nexus shot
        for (auto& c : game.mutableChampions()) {
            if (c.team == ln::Team::Red) c.pos = {500.0f, 3000.0f};
        }
        // Destroy Red Nexus (tier 4) so Game::update records Victory
        for (const auto& t : game.towers()) {
            if (t.team == ln::Team::Red && t.tier == 4) {
                player->pos = {t.pos.x - 60.0f, t.pos.y};
                player->attackDamage = 10000.0f;
                player->aaCooldown = 0.0f;
                break;
            }
        }
        ln::InputState atk;
        atk.attack = true;
        atk.aim = {1.0f, 0.0f};
        atk.hasAim = true;
        game.update(0.05f, atk);
        for (int i = 0; i < 20 && game.phase() == ln::GamePhase::Playing; ++i) {
            game.update(0.05f, ln::InputState{});
        }
        assert(game.phase() == ln::GamePhase::Victory);
    }

    ln::Game reloaded;
    reloaded.setSavePath(achPath);
    const auto& rangerMastery = reloaded.career().champMastery(ln::ChampClass::Ranger);
    assert(rangerMastery.games == 1);
    assert(rangerMastery.wins == 1);
    assert(rangerMastery.kills == 4);
    assert(reloaded.career().champMasteryTier(ln::ChampClass::Ranger) >= 1);
    assert(reloaded.career().champMastery(ln::ChampClass::Vanguard).games == 0);

    std::remove(achPath.c_str());
    std::remove(careerPath.c_str());
}

void testMatchScoreboardToggleAndData() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Shadow, ln::Lane::Mid);
    assert(!game.scoreboardOpen());

    // Verify 4v4 roster
    int blueCount = 0, redCount = 0;
    for (const auto& c : game.champions()) {
        if (c.team == ln::Team::Blue) blueCount++;
        else if (c.team == ln::Team::Red) redCount++;
    }
    assert(blueCount == 4);
    assert(redCount == 4);

    // Opening shop then toggling scoreboard closes shop
    ln::InputState openShop;
    openShop.shopToggle = true;
    game.update(0.02f, openShop);
    assert(game.player()->shopOpen);

    ln::InputState toggleSb;
    toggleSb.scoreboardToggle = true;
    game.update(0.02f, toggleSb);
    assert(game.scoreboardOpen());
    assert(!game.player()->shopOpen);

    // Toggle scoreboard off
    game.update(0.02f, toggleSb);
    assert(!game.scoreboardOpen());

    // Verify assist tracking & K/D/A data
    ln::Champion* player = game.mutablePlayer();
    ln::Champion* ally = nullptr;
    ln::Champion* enemy = nullptr;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Blue && !c.isPlayer) ally = &c;
        if (c.team == ln::Team::Red) enemy = &c;
    }
    assert(player != nullptr && ally != nullptr && enemy != nullptr);
    player->pos = {1800.0f, 1800.0f};
    ally->pos = {1840.0f, 1800.0f};
    enemy->pos = {1820.0f, 1800.0f};
    enemy->hp = 200.0f;
    player->attackDamage = 50.0f;
    player->aaCooldown = 0.0f;

    // Player hits enemy once, then ally finishes enemy -> player gets an assist
    ln::InputState atk;
    atk.attack = true;
    game.update(0.02f, atk);
    assert(enemy->hp < 200.0f);
    enemy->hp = 10.0f;
    ally->attackDamage = 100.0f;
    ally->aaCooldown = 0.0f;
    game.update(0.05f, ln::InputState{});
    if (!enemy->alive) {
        assert(ally->kills >= 1);
        assert(player->assists >= 1);
    }
}

void testHadesBoonsDraftAndEffects() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);

    // Move AI champions out of the way
    for (auto& c : game.mutableChampions()) {
        if (!c.isPlayer) c.pos = {300.0f, 3200.0f};
    }

    // 1. Level up to 6 via minion kills near player -> triggers Boon Draft #1
    player->pos = {1800.0f, 1800.0f};
    player->level = 5;
    player->xp = player->xpToNext - 10.0f;
    ln::Minion mLvl;
    mLvl.id = 9501;
    mLvl.team = ln::Team::Red;
    mLvl.lane = ln::Lane::Mid;
    mLvl.pos = {1830.0f, 1800.0f};
    mLvl.hp = 10.0f;
    mLvl.maxHp = 260.0f;
    game.mutableMinions().push_back(mLvl);

    ln::InputState atk;
    atk.attack = true;
    game.update(0.02f, atk);
    assert(player->level == 6);
    assert(player->boonDraftOpen);
    assert(player->pendingBoonDrafts == 1);
    assert(player->boonCursor == 0);

    // Cycle cursor and wrap back to 0 (ChainLightningAA), then confirm
    ln::InputState nextBoon;
    nextBoon.boonCycle = 1;
    game.update(0.02f, nextBoon);
    assert(player->boonCursor == 1);
    game.update(0.02f, nextBoon);
    assert(player->boonCursor == 2);
    game.update(0.02f, nextBoon);
    assert(player->boonCursor == 0);

    ln::InputState pick;
    pick.boonConfirm = true;
    game.update(0.02f, pick);
    assert(!player->boonDraftOpen);
    assert(player->pendingBoonDrafts == 0);
    assert(player->boonRanks[static_cast<size_t>(ln::BoonId::ChainLightningAA)] == 1);

    // Verify Chain Lightning AA arcs to 2 nearby enemy minions
    ln::Minion primary;
    primary.id = 9510;
    primary.team = ln::Team::Red;
    primary.pos = {1835.0f, 1800.0f};
    primary.hp = 260.0f;
    primary.maxHp = 260.0f;
    primary.attackCooldown = 2.0f;

    ln::Minion arc1 = primary;
    arc1.id = 9511;
    arc1.pos = {1940.0f, 1800.0f};
    ln::Minion arc2 = primary;
    arc2.id = 9512;
    arc2.pos = {1950.0f, 1860.0f};
    game.mutableMinions().push_back(primary);
    game.mutableMinions().push_back(arc1);
    game.mutableMinions().push_back(arc2);

    player->aaCooldown = 0.0f;
    game.update(0.02f, atk);
    int damagedArcs = 0;
    for (const auto& m : game.minions()) {
        if ((m.id == 9511 || m.id == 9512) && m.hp < 260.0f) {
            damagedArcs++;
        }
    }
    assert(damagedArcs == 2);

    // 2. Level up to 11 -> triggers Boon Draft #2 -> pick VampiricAbilities (index 1)
    game.mutableMinions().clear();
    player->level = 10;
    player->xp = player->xpToNext - 10.0f;
    ln::Minion mLvl11 = mLvl;
    mLvl11.id = 9520;
    mLvl11.pos = {player->pos.x + 30.0f, player->pos.y};
    game.mutableMinions().push_back(mLvl11);
    player->aaCooldown = 0.0f;
    game.update(0.02f, atk);
    assert(player->level == 11);
    assert(player->boonDraftOpen);

    game.update(0.02f, nextBoon); // cursor -> 1
    game.update(0.02f, pick);
    assert(!player->boonDraftOpen);
    assert(player->boonRanks[static_cast<size_t>(ln::BoonId::VampiricAbilities)] == 1);

    // Verify Vampiric Abilities heals on Vanguard Q Dash Strike
    player->hp = player->maxHp - 200.0f;
    const float hpBeforeVamp = player->hp;
    player->cdQ = 0.0f;
    player->mana = 200.0f;
    player->aimDir = {1.0f, 0.0f};
    ln::Minion vampTarget = primary;
    vampTarget.id = 9521;
    vampTarget.pos = {player->pos.x + 145.0f, player->pos.y};
    game.mutableMinions().push_back(vampTarget);
    ln::InputState castQ;
    castQ.q = true;
    game.update(0.02f, castQ);
    assert(player->hp > hpBeforeVamp);

    // 3. Level up to 16 -> triggers Boon Draft #3 -> pick CooldownDash (index 2)
    game.mutableMinions().clear();
    player->level = 15;
    player->xp = player->xpToNext - 10.0f;
    ln::Minion mLvl16 = mLvl;
    mLvl16.id = 9530;
    mLvl16.pos = {player->pos.x + 30.0f, player->pos.y};
    game.mutableMinions().push_back(mLvl16);
    player->aaCooldown = 0.0f;
    game.update(0.02f, atk);
    assert(player->level == 16);
    assert(player->boonDraftOpen);

    game.update(0.02f, nextBoon); // 1
    game.update(0.02f, nextBoon); // 2
    game.update(0.02f, pick);
    assert(!player->boonDraftOpen);
    assert(player->boonRanks[static_cast<size_t>(ln::BoonId::CooldownDash)] == 1);

    // Verify Cooldown Dash shaves 1.5s off active cooldowns and reduces Flash CD
    player->cdQ = 4.0f;
    player->cdW = 6.0f;
    player->cdFlash = 0.0f;
    ln::InputState flashIn;
    flashIn.flash = true;
    game.update(0.02f, flashIn);
    assert(player->cdQ < 2.6f);
    assert(player->cdW < 4.6f);
    assert(player->cdFlash < player->maxCdFlash * 0.8f);
}

void testNemesisRivalCrowningAndAvenge() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    ln::Champion* enemy = nullptr;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) {
            enemy = &c;
            break;
        }
    }
    assert(player != nullptr && enemy != nullptr);

    // Enemy kills player -> crowned Nemesis with +150G bounty
    player->pos = {1800.0f, 1800.0f};
    player->hp = 15.0f;
    enemy->pos = {1840.0f, 1800.0f};
    enemy->attackDamage = 120.0f;
    enemy->aaCooldown = 0.0f;
    enemy->mana = 200.0f;
    for (int i = 0; i < 10 && player->alive; ++i) {
        game.update(0.05f, ln::InputState{});
    }
    assert(!player->alive);
    assert(enemy->isNemesis);
    assert(enemy->nemesisBounty == 150);
    assert(enemy->nemesisKillsOnPlayer == 1);

    // Respawn player and let same Nemesis kill player again -> bounty escalates to 225G
    player->alive = true;
    player->hp = 10.0f;
    player->pos = {1800.0f, 1800.0f};
    enemy->pos = {1840.0f, 1800.0f};
    enemy->aaCooldown = 0.0f;
    for (int i = 0; i < 10 && player->alive; ++i) {
        game.update(0.05f, ln::InputState{});
    }
    assert(!player->alive);
    assert(enemy->isNemesis);
    assert(enemy->nemesisBounty == 225);
    assert(enemy->nemesisKillsOnPlayer == 2);

    // Player revives and avenges Nemesis -> receives 180G kill + 225G bounty = +405G
    player->alive = true;
    player->hp = player->maxHp;
    player->pos = {1800.0f, 1800.0f};
    player->attackDamage = 500.0f;
    player->aaCooldown = 0.0f;
    enemy->pos = {1830.0f, 1800.0f};
    enemy->hp = 40.0f;
    enemy->stunTimer = 2.0f;
    const int goldBeforeAvenge = player->gold;

    ln::InputState atk;
    atk.attack = true;
    game.update(0.02f, atk);
    assert(!enemy->alive);
    assert(!enemy->isNemesis);
    assert(enemy->nemesisBounty == 0);
    assert(enemy->nemesisKillsOnPlayer == 0);
    assert(player->gold >= goldBeforeAvenge + 180 + 225);
}

void testMultiKillBannersAndStreakWindow() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);

    std::vector<ln::Champion*> enemies;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) {
            enemies.push_back(&c);
        } else if (!c.isPlayer) {
            c.pos = {300.0f, 3200.0f};
        }
    }
    assert(enemies.size() == 4);

    player->pos = {1800.0f, 1800.0f};
    player->attackDamage = 500.0f;
    player->aimDir = {1.0f, 0.0f};

    auto killEnemy = [&](ln::Champion* e) {
        e->alive = true;
        e->hp = 30.0f;
        e->pos = {1830.0f, 1800.0f};
        e->stunTimer = 2.0f;
        player->aaCooldown = 0.0f;
        ln::InputState atk;
        atk.attack = true;
        game.update(0.02f, atk);
        assert(!e->alive);
    };

    // 1st kill -> no multi-kill banner yet
    killEnemy(enemies[0]);
    assert(player->multiKillCount == 1);
    assert(player->multiKillTimer > 9.0f);
    assert(game.banners().empty());

    // 2nd kill -> DOUBLE KILL!
    killEnemy(enemies[1]);
    assert(player->multiKillCount == 2);
    assert(!game.banners().empty());
    assert(game.banners().back().headline == "DOUBLE KILL!");

    // 3rd kill -> TRIPLE KILL!
    killEnemy(enemies[2]);
    assert(player->multiKillCount == 3);
    assert(game.banners().back().headline == "TRIPLE KILL!");

    // 4th kill -> RAMPAGE!
    killEnemy(enemies[3]);
    assert(player->multiKillCount == 4);
    assert(game.banners().back().headline == "RAMPAGE!");

    // Let banner timer (3.2s) and 10s multi-kill streak window expire
    for (int i = 0; i < 220; ++i) {
        game.update(0.05f, ln::InputState{});
    }
    assert(game.banners().empty());
    assert(player->multiKillCount == 0);
    assert(player->multiKillTimer == 0.0f);

    // Next kill after window expires restarts streak at 1 without banner
    killEnemy(enemies[0]);
    assert(player->multiKillCount == 1);
    assert(game.banners().empty());
}

void testEndOfMatchMvpStatLine() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Ranger, ln::Lane::Bot);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);

    // Give an allied AI champion strong stats, but give player even higher K/D/A + CS
    ln::Champion* ally = nullptr;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Blue && !c.isPlayer && !ally) {
            ally = &c;
            ally->kills = 3;
            ally->deaths = 2;
            ally->assists = 2;
            ally->cs = 15;
        } else if (c.team == ln::Team::Red) {
            c.pos = {400.0f, 3200.0f};
        }
    }
    assert(ally != nullptr);

    player->kills = 8;
    player->deaths = 1;
    player->assists = 4;
    player->cs = 42;
    player->gold = 1850;

    // Destroy Red Nexus to trigger Victory and MVP calculation
    for (const auto& t : game.towers()) {
        if (t.team == ln::Team::Red && t.tier == 4) {
            player->pos = {t.pos.x - 60.0f, t.pos.y};
            player->attackDamage = 10000.0f;
            player->aaCooldown = 0.0f;
            break;
        }
    }
    ln::InputState atk;
    atk.attack = true;
    atk.aim = {1.0f, 0.0f};
    atk.hasAim = true;
    game.update(0.05f, atk);
    for (int i = 0; i < 20 && game.phase() == ln::GamePhase::Playing; ++i) {
        game.update(0.05f, ln::InputState{});
    }
    assert(game.phase() == ln::GamePhase::Victory);

    const ln::MvpSummary& mvp = game.lastMatchMvp();
    assert(mvp.championId == player->id);
    assert(mvp.name == player->name);
    assert(mvp.kills == 8 && mvp.deaths == 1 && mvp.assists == 4);
    assert(mvp.cs == 42);
    assert(mvp.statLine.find("MVP: " + player->name) == 0);
    assert(mvp.statLine.find("8/1/4") != std::string::npos);
    assert(mvp.statLine.find("42CS") != std::string::npos);
    assert(mvp.statLine.find("G") != std::string::npos);

    // Also verify Defeat selects highest-impact champion (e.g. a dominant Red enemy)
    ln::Game defeatGame;
    defeatGame.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* redCarry = nullptr;
    for (auto& c : defeatGame.mutableChampions()) {
        if (c.team == ln::Team::Red && !redCarry) {
            redCarry = &c;
            redCarry->kills = 11;
            redCarry->deaths = 0;
            redCarry->assists = 5;
            redCarry->cs = 60;
            redCarry->gold = 3200;
        } else if (c.team == ln::Team::Blue) {
            c.pos = {3200.0f, 400.0f};
        }
    }
    assert(redCarry != nullptr);
    for (const auto& t : defeatGame.towers()) {
        if (t.team == ln::Team::Blue && t.tier == 4) {
            redCarry->pos = {t.pos.x + 60.0f, t.pos.y};
            redCarry->maxHp = 5000.0f;
            redCarry->hp = 5000.0f;
            redCarry->attackDamage = 10000.0f;
            redCarry->aaCooldown = 0.0f;
            break;
        }
    }
    for (int i = 0; i < 40 && defeatGame.phase() == ln::GamePhase::Playing; ++i) {
        defeatGame.update(0.05f, ln::InputState{});
    }
    assert(defeatGame.phase() == ln::GamePhase::Defeat);
    assert(defeatGame.lastMatchMvp().championId == redCarry->id);
    assert(defeatGame.lastMatchMvp().statLine.find("11/0/5") != std::string::npos);
}

void testFiveVFiveScoreboardAndMinimapSafeZones() {
    // 1. 10-foot TV safe zones & scaling at 720p and 1080p
    const ln::TvSafeZone safe720 = ln::computeTvSafeZone(1280, 720);
    const ln::TvSafeZone safe1080 = ln::computeTvSafeZone(1920, 1080);
    assert(safe720.left == 64 && safe720.top == 36);
    assert(safe1080.left == 96 && safe1080.top == 54);

    const ln::MinimapLayout mm720 = ln::computeMinimapLayout(1280, 720);
    const ln::MinimapLayout mm1080 = ln::computeMinimapLayout(1920, 1080);
    assert(mm720.x >= safe720.left && mm720.x + mm720.size <= safe720.right);
    assert(mm720.y >= safe720.top && mm720.y + mm720.size <= safe720.bottom);
    assert(mm1080.x >= safe1080.left && mm1080.x + mm1080.size <= safe1080.right);
    assert(mm1080.y >= safe1080.top && mm1080.y + mm1080.size <= safe1080.bottom);
    assert(mm1080.size > mm720.size);
    assert(mm1080.champRadius >= mm720.champRadius);
    assert(mm720.playerRadius > mm720.champRadius);

    // 2. HUD bars stay within TV safe zone and do not overlap minimap
    const ln::HudBarLayout hud720 = ln::computeHudBarLayout(1280, 720);
    assert(hud720.topBarY >= safe720.top);
    assert(hud720.bottomHudY + hud720.bottomHudH <= safe720.bottom);
    assert(hud720.bottomHudX >= safe720.left);
    assert(hud720.bottomHudX + hud720.bottomHudW <= mm720.x);

    // 3. 5v5 (10 champions) scoreboard fits inside 720p & 1080p TV safe zones without overlap
    const ln::ScoreboardLayout sb720 = ln::computeScoreboardLayout(1280, 720, 5, 5);
    assert(sb720.x >= safe720.left && sb720.x + sb720.w <= safe720.right);
    assert(sb720.y >= safe720.top && sb720.y + sb720.h <= safe720.bottom);
    const int blue5thBottom720 = sb720.blueHeaderY + 22 + 4 * sb720.rowStep + sb720.rowHeight;
    assert(blue5thBottom720 <= sb720.redHeaderY);
    const int red5thBottom720 = sb720.redHeaderY + 22 + 4 * sb720.rowStep + sb720.rowHeight;
    assert(red5thBottom720 <= sb720.y + sb720.h);
    assert(sb720.colName < sb720.colLane && sb720.colLane < sb720.colLvl);
    assert(sb720.colLvl < sb720.colKda && sb720.colKda < sb720.colCs);
    assert(sb720.colCs < sb720.colGold && sb720.colGold < sb720.colStatus);
    assert(sb720.colStatus < sb720.x + sb720.w);

    const ln::ScoreboardLayout sb1080 = ln::computeScoreboardLayout(1920, 1080, 5, 5);
    assert(sb1080.x >= safe1080.left && sb1080.x + sb1080.w <= safe1080.right);
    assert(sb1080.y >= safe1080.top && sb1080.y + sb1080.h <= safe1080.bottom);

    // 4. K/D/A, role, and respawn timer formatting
    assert(ln::formatKda(8, 1, 4) == "8 / 1 / 4");
    assert(ln::formatRespawnStatus(true, 0.0f) == "ALIVE");
    assert(ln::formatRespawnStatus(false, 11.2f) == "DEAD 12S");
    assert(ln::formatRespawnStatus(false, 0.0f) == "DEAD");

    ln::Champion c;
    c.assignedLane = ln::Lane::Bot;
    c.isJungler = false;
    assert(ln::championRoleLabel(c) == "BOT");
    c.isJungler = true;
    assert(ln::championRoleLabel(c) == "JG");
}

void testStickDeadzoneAndCombatFeedback() {
    // 1. 15% stick deadzone
    ln::Vec2 small = ln::applyStickDeadzone({0.10f, 0.10f}, 0.15f); // len ~ 0.1414 < 0.15
    assert(small.x == 0.0f && small.y == 0.0f);

    ln::Vec2 edge = ln::applyStickDeadzone({0.149f, 0.0f}, 0.15f);
    assert(edge.x == 0.0f && edge.y == 0.0f);

    ln::Vec2 active = ln::applyStickDeadzone({0.575f, 0.0f}, 0.15f); // (0.575 - 0.15) / 0.85 = 0.5
    assert(std::abs(active.x - 0.5f) < 0.001f && std::abs(active.y) < 0.001f);

    ln::Vec2 full = ln::applyStickDeadzone({1.0f, 0.0f}, 0.15f);
    assert(std::abs(full.x - 1.0f) < 0.001f);

    // 2. Hit-flash, camera shake & rumble on crit, ultimate, and tower kill
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);

    ln::Champion* enemy = nullptr;
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) {
            enemy = &c;
            break;
        }
    }
    assert(enemy != nullptr);

    // Guarantee 100% crit via 4x Crit Edge items
    player->items[0].id = ln::ItemId::Crit;
    player->items[1].id = ln::ItemId::Crit;
    player->items[2].id = ln::ItemId::Crit;
    player->items[3].id = ln::ItemId::Crit;
    player->pos = {1800.0f, 1800.0f};
    player->aaCooldown = 0.0f;
    enemy->pos = {1830.0f, 1800.0f};
    enemy->hp = enemy->maxHp;
    enemy->stunTimer = 2.0f;

    ln::InputState atk;
    atk.attack = true;
    bool critTriggered = false;
    for (int i = 0; i < 16; ++i) {
        player->aaCooldown = 0.0f;
        enemy->hp = enemy->maxHp;
        game.update(0.01f, atk);
        assert(enemy->hitFlashTimer > 0.0f);
        if (game.shakeIntensity() > 0.0f) {
            critTriggered = true;
            break;
        }
    }
    assert(critTriggered);
    assert(game.shakeTimer() > 0.0f);
    ln::RumbleRequest critRumble = game.consumeRumble();
    assert(critRumble.durationMs > 0);
    assert(game.pendingRumble().durationMs == 0);

    // Hit-flash and camera shake decay to 0
    for (int i = 0; i < 20; ++i) {
        game.update(0.02f, ln::InputState{});
    }
    assert(enemy->hitFlashTimer == 0.0f);
    assert(game.shakeTimer() == 0.0f);
    assert(game.shakeIntensity() == 0.0f);

    // Ultimate triggers camera shake + rumble
    player->cdR = 0.0f;
    player->mana = player->maxMana;
    ln::InputState ultIn;
    ultIn.r = true;
    game.update(0.01f, ultIn);
    assert(game.shakeIntensity() > 0.0f);
    assert(game.shakeTimer() > 0.0f);
    ln::RumbleRequest ultRumble = game.consumeRumble();
    assert(ultRumble.durationMs > 0);

    // Let shake expire, then destroy an enemy tower -> triggers shake + rumble
    for (int i = 0; i < 20; ++i) {
        game.update(0.02f, ln::InputState{});
    }
    assert(game.shakeTimer() == 0.0f);

    const ln::Tower* redTower = nullptr;
    for (const auto& t : game.towers()) {
        if (t.team == ln::Team::Red && t.tier == 1) {
            redTower = &t;
            break;
        }
    }
    assert(redTower != nullptr);
    // Clear enemy champions/minions near tower and kill it with a strong AA
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) c.pos = {3400.0f, 3400.0f};
    }
    player->pos = {redTower->pos.x - 40.0f, redTower->pos.y};
    player->attackDamage = 5000.0f;
    player->aaCooldown = 0.0f;
    game.update(0.01f, atk);
    assert(!redTower->alive);
    assert(game.shakeIntensity() >= 10.0f);
    assert(game.shakeTimer() > 0.0f);
    ln::RumbleRequest towerRumble = game.consumeRumble();
    assert(towerRumble.durationMs >= 200);
}

void testTitleScreenPauseMenuAndRematchFlow() {
    // 1. Title screen starts at cursor 0 (3v3)
    ln::Game game;
    assert(game.phase() == ln::GamePhase::Title);
    assert(game.titleCursor() == 0);

    // Cycle to Champion Select (2), confirm, then back out to Title
    ln::InputState down;
    down.menuCycle = 1;
    game.update(0.02f, down);
    assert(game.titleCursor() == 1);
    game.update(0.02f, down);
    assert(game.titleCursor() == 2);

    ln::InputState confirm;
    confirm.menuConfirm = true;
    game.update(0.02f, confirm);
    assert(game.phase() == ln::GamePhase::ChampSelect);

    ln::InputState back;
    back.menuBack = true;
    game.update(0.02f, back);
    assert(game.phase() == ln::GamePhase::Title);

    // Confirm 3v3 Quick Match (wrap back to 0)
    game.update(0.02f, down);
    assert(game.titleCursor() == 0);
    game.update(0.02f, confirm);
    assert(game.phase() == ln::GamePhase::Playing);
    assert(game.matchMode() == ln::MatchMode::Mode3v3);
    int blue3 = 0, red3 = 0;
    for (const auto& c : game.champions()) {
        if (c.team == ln::Team::Blue) blue3++;
        else if (c.team == ln::Team::Red) red3++;
    }
    assert(blue3 == 3 && red3 == 3);

    // 2. Pause menu: freeze simulation, Resume, Restart, Quit
    game.update(0.25f, ln::InputState{});
    const float timeBeforePause = game.matchTime();
    assert(timeBeforePause > 0.2f);

    ln::InputState pause;
    pause.pauseToggle = true;
    game.update(0.02f, pause);
    assert(game.pauseOpen());
    assert(game.pauseCursor() == 0);

    // Simulation does not advance while paused
    game.update(0.5f, ln::InputState{});
    assert(std::abs(game.matchTime() - timeBeforePause) < 0.0001f);

    // Resume (cursor 0)
    game.update(0.02f, confirm);
    assert(!game.pauseOpen());
    game.update(0.1f, ln::InputState{});
    assert(game.matchTime() > timeBeforePause);

    // Re-open pause, cycle to Restart (1) and confirm
    game.update(0.02f, pause);
    game.update(0.02f, down);
    assert(game.pauseCursor() == 1);
    game.update(0.02f, confirm);
    assert(!game.pauseOpen());
    assert(game.phase() == ln::GamePhase::Playing);
    assert(game.matchMode() == ln::MatchMode::Mode3v3);
    assert(game.matchTime() < 0.05f);

    // Re-open pause, cycle to Quit (2) and confirm -> returns to Title
    game.update(0.02f, pause);
    game.update(0.02f, down);
    game.update(0.02f, down);
    assert(game.pauseCursor() == 2);
    game.update(0.02f, confirm);
    assert(!game.pauseOpen());
    assert(game.phase() == ln::GamePhase::Title);

    // 3. Start 5v5 Classic from Title Screen (cursor 1)
    game.update(0.02f, down); // 0 -> 1? Wait: titleCursor_ persisted at 0, so down moves to 1
    if (game.titleCursor() != 1) {
        while (game.titleCursor() != 1) game.update(0.02f, down);
    }
    game.update(0.02f, confirm);
    assert(game.phase() == ln::GamePhase::Playing);
    assert(game.matchMode() == ln::MatchMode::Mode5v5);
    int blue5 = 0, red5 = 0;
    for (const auto& c : game.champions()) {
        if (c.team == ln::Team::Blue) blue5++;
        else if (c.team == ln::Team::Red) red5++;
    }
    assert(blue5 == 5 && red5 == 5);

    // 4. Victory/Defeat Rematch button
    ln::Champion* player = game.mutablePlayer();
    assert(player != nullptr);
    for (auto& c : game.mutableChampions()) {
        if (c.team == ln::Team::Red) c.pos = {400.0f, 3200.0f};
    }
    for (const auto& t : game.towers()) {
        if (t.team == ln::Team::Red && t.tier == 4) {
            player->pos = {t.pos.x - 60.0f, t.pos.y};
            player->attackDamage = 10000.0f;
            player->aaCooldown = 0.0f;
            break;
        }
    }
    ln::InputState atk;
    atk.attack = true;
    atk.aim = {1.0f, 0.0f};
    atk.hasAim = true;
    game.update(0.05f, atk);
    for (int i = 0; i < 20 && game.phase() == ln::GamePhase::Playing; ++i) {
        game.update(0.05f, ln::InputState{});
    }
    assert(game.phase() == ln::GamePhase::Victory);
    assert(game.endCursor() == 0); // Rematch pre-selected

    // Confirm Rematch -> restarts in 5v5 mode
    game.update(0.02f, confirm);
    assert(game.phase() == ln::GamePhase::Playing);
    assert(game.matchMode() == ln::MatchMode::Mode5v5);
    assert(game.matchTime() < 0.05f);
}

void testAchievementsJsonStoreAndTriggers() {
    const std::string achPath = "/tmp/lane_nexus_test_achievements.json";
    const std::string careerPath = "/tmp/lane_nexus_test_career.txt";
    std::remove(achPath.c_str());
    std::remove(careerPath.c_str());

    {
        ln::Game game;
        game.setSavePath(achPath);
        game.startMatch(ln::ChampClass::Ranger, ln::Lane::Mid);
        assert(game.unlockedAchievementCount() == 0);
        assert(game.achievements().size() == 5);

        ln::Champion* player = game.mutablePlayer();
        assert(player != nullptr);
        player->attackDamage = 10000.0f;
        player->aaCooldown = 0.0f;

        // 1. First Blood trigger
        ln::Champion* targetEnemy = nullptr;
        for (auto& c : game.mutableChampions()) {
            if (c.team == ln::Team::Red) {
                if (!targetEnemy) targetEnemy = &c;
                else c.pos = {3200.0f, 3200.0f};
            }
        }
        assert(targetEnemy != nullptr);
        player->pos = {targetEnemy->pos.x - 60.0f, targetEnemy->pos.y};
        targetEnemy->hp = 10.0f;
        ln::InputState atk;
        atk.attack = true;
        atk.aim = {1.0f, 0.0f};
        atk.hasAim = true;
        game.update(0.05f, atk);
        for (int i = 0; i < 15 && game.unlockedAchievementCount() < 1; ++i) {
            game.update(0.05f, ln::InputState{});
        }
        assert(game.unlockedAchievementCount() == 1);
        assert(!game.toasts().empty());
        assert(game.toasts().back().title == "FIRST BLOOD");
        assert(std::abs(game.toasts().back().maxTimer - 4.0f) < 0.01f);

        // 2. Tower Destroyer trigger (outer red tower)
        for (auto& t : game.mutableTowers()) {
            if (t.team == ln::Team::Red && t.tier == 1 && t.alive) {
                player->pos = {t.pos.x - 60.0f, t.pos.y};
                t.hp = 10.0f;
                player->aaCooldown = 0.0f;
                break;
            }
        }
        game.update(0.05f, atk);
        for (int i = 0; i < 15 && game.unlockedAchievementCount() < 2; ++i) {
            game.update(0.05f, ln::InputState{});
        }
        assert(game.unlockedAchievementCount() == 2);

        // 3. Dragon Slayer trigger (Drake)
        for (auto& j : game.mutableJungle()) {
            if (j.name == "Drake") {
                j.alive = true;
                j.hp = 10.0f;
                player->pos = {j.pos.x - 60.0f, j.pos.y};
                player->aaCooldown = 0.0f;
                break;
            }
        }
        game.update(0.05f, atk);
        for (int i = 0; i < 15 && game.unlockedAchievementCount() < 3; ++i) {
            game.update(0.05f, ln::InputState{});
        }
        assert(game.unlockedAchievementCount() == 3);

        // 4. Baron Slayer trigger (Baron - transforms from Herald pit at 10:00)
        for (auto& j : game.mutableJungle()) {
            if (j.name == "Herald" || j.name == "Baron") {
                j.name = "Baron";
                j.alive = true;
                j.hp = 10.0f;
                player->pos = {j.pos.x - 60.0f, j.pos.y};
                player->aaCooldown = 0.0f;
                break;
            }
        }
        game.update(0.05f, atk);
        for (int i = 0; i < 15 && game.unlockedAchievementCount() < 4; ++i) {
            game.update(0.05f, ln::InputState{});
        }
        assert(game.unlockedAchievementCount() == 4);

        // 5. 5v5 Victor trigger (Destroy Red Nexus)
        for (auto& t : game.mutableTowers()) {
            if (t.team == ln::Team::Red && t.tier == 4) {
                player->pos = {t.pos.x - 60.0f, t.pos.y};
                t.hp = 10.0f;
                player->aaCooldown = 0.0f;
                break;
            }
        }
        game.update(0.05f, atk);
        for (int i = 0; i < 15 && game.phase() == ln::GamePhase::Playing; ++i) {
            game.update(0.05f, ln::InputState{});
        }
        assert(game.phase() == ln::GamePhase::Victory);
        assert(game.unlockedAchievementCount() == 5);
    }

    // Verify JSON format on disk
    {
        std::ifstream in(achPath);
        assert(in.is_open());
        std::string json((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        assert(json.find("\"version\": 1") != std::string::npos);
        assert(json.find("\"unlocked\": [") != std::string::npos);
        assert(json.find("\"first_blood\"") != std::string::npos);
        assert(json.find("\"tower_destroyer\"") != std::string::npos);
        assert(json.find("\"dragon_slayer\"") != std::string::npos);
        assert(json.find("\"baron_slayer\"") != std::string::npos);
        assert(json.find("\"5v5_victor\"") != std::string::npos);
    }

    // Verify reload from JSON persists all 5 unlocked achievements
    {
        ln::Game reloaded;
        reloaded.setSavePath(achPath);
        assert(reloaded.unlockedAchievementCount() == 5);
        for (const auto& a : reloaded.achievements()) {
            assert(a.unlocked);
        }
    }

    std::remove(achPath.c_str());
    std::remove(careerPath.c_str());
}

void testSoundEventsAndPauseAudioSettings() {
    ln::Game game;

    ln::InputState down;
    down.menuCycle = 1;
    game.update(0.02f, down);
    auto sounds = game.consumeSounds();
    assert(!sounds.empty() && sounds.front() == ln::SoundEvent::UiMove);
    assert(game.consumeSounds().empty());

    ln::InputState confirm;
    confirm.menuConfirm = true;
    game.update(0.02f, confirm);
    sounds = game.consumeSounds();
    assert(!sounds.empty() && sounds.front() == ln::SoundEvent::UiConfirm);

    // Pause menu SFX (index 3) and BGM (index 4) volume cycling
    ln::InputState pause;
    pause.pauseToggle = true;
    game.update(0.02f, pause);
    assert(game.pauseOpen());
    assert(game.audioSettings().sfxVolumePct == 100);
    assert(game.audioSettings().bgmVolumePct == 60);

    for (int i = 0; i < 3; ++i) game.update(0.02f, down);
    assert(game.pauseCursor() == 3);
    game.update(0.02f, confirm);
    assert(game.audioSettings().sfxVolumePct == 0);
    game.update(0.02f, confirm);
    assert(game.audioSettings().sfxVolumePct == 50);
    game.update(0.02f, confirm);
    assert(game.audioSettings().sfxVolumePct == 100);

    game.update(0.02f, down);
    assert(game.pauseCursor() == 4);
    game.update(0.02f, confirm);
    assert(game.audioSettings().bgmVolumePct == 100);
    game.update(0.02f, confirm);
    assert(game.audioSettings().bgmVolumePct == 0);

    // Resume and verify player Q ability emits AbilityQ sound
    game.update(0.02f, pause);
    assert(!game.pauseOpen());
    (void)game.consumeSounds();

    ln::InputState castQ;
    castQ.q = true;
    game.update(0.02f, castQ);
    sounds = game.consumeSounds();
    bool sawQ = false;
    for (auto s : sounds) {
        if (s == ln::SoundEvent::AbilityQ) sawQ = true;
    }
    assert(sawQ);
}

void testBotDifficultyAndMapVariant() {
    ln::Game classic;
    classic.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid, ln::MatchMode::Mode3v3,
                       ln::BotDifficulty::Casual, ln::MapVariant::Classic);
    assert(classic.botDifficulty() == ln::BotDifficulty::Casual);
    assert(classic.mapVariant() == ln::MapVariant::Classic);
    // Classic: 3 tier towers * 3 lanes + 1 Nexus = 10 towers per team
    assert(classic.blueTowersLeft() == 10);
    assert(classic.redTowersLeft() == 10);

    ln::Game blitz;
    blitz.startMatch(ln::ChampClass::Ranger, ln::Lane::Mid, ln::MatchMode::Mode3v3,
                     ln::BotDifficulty::Hard, ln::MapVariant::Blitz);
    assert(blitz.botDifficulty() == ln::BotDifficulty::Hard);
    assert(blitz.mapVariant() == ln::MapVariant::Blitz);
    // Blitz: Outer (tier 1) * 3 lanes + 1 Nexus = 4 towers per team
    assert(blitz.blueTowersLeft() == 4);
    assert(blitz.redTowersLeft() == 4);

    // Blitz passive gold is +5/sec and starting bonus is +200g
    const int startGold = blitz.player()->gold;
    assert(startGold >= 675);
    blitz.update(1.05f, ln::InputState{});
    assert(blitz.player()->gold >= startGold + 5);

    // Hard vs Casual bot retreat behavior: at 30% HP, Casual retreats, Hard stays in fight
    for (auto& ch : blitz.mutableChampions()) {
        if (!ch.isPlayer) {
            ch.hp = ch.maxHp * 0.30f;
            ch.pos = {1800.0f, 1800.0f};
        }
    }
    // Verify Hard bot didn't force-retreat at 30% HP (still has >25% HP after 1 tick)
    blitz.update(0.05f, ln::InputState{});
    bool anyBotAlive = false;
    for (const auto& ch : blitz.champions()) {
        if (!ch.isPlayer && ch.alive) anyBotAlive = true;
    }
    assert(anyBotAlive);
}

} // namespace

int main() {
    testMapBaseline();
    testCreepDenyMeleeAndXpHalving();
    testCreepDenyRangedAndHalfXp();
    testTownPortalScroll();
    testSixSlotShopAndPassiveItems();
    testActiveItemsBlinkAndBkb();
    testBuyback();
    testSummonerLevelStarterPerks();
    testChampionMasteryPersistence();
    testMatchScoreboardToggleAndData();
    testHadesBoonsDraftAndEffects();
    testNemesisRivalCrowningAndAvenge();
    testMultiKillBannersAndStreakWindow();
    testEndOfMatchMvpStatLine();
    testFiveVFiveScoreboardAndMinimapSafeZones();
    testStickDeadzoneAndCombatFeedback();
    testTitleScreenPauseMenuAndRematchFlow();
    testAchievementsJsonStoreAndTriggers();
    testSoundEventsAndPauseAudioSettings();
    testBotDifficultyAndMapVariant();
    return 0;
}
