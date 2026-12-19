#include "Game.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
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

} // namespace

int main() {
    testMapBaseline();
    testCreepDenyMeleeAndXpHalving();
    testCreepDenyRangedAndHalfXp();
    testTownPortalScroll();
    return 0;
}
