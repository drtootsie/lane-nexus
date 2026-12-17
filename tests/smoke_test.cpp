#include "Game.hpp"
#include "Map.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

namespace ln {
struct GameTestAccess {
    static std::vector<Champion>& champions(Game& g) { return g.champions_; }
    static std::vector<Minion>& minions(Game& g) { return g.minions_; }
    static std::vector<Projectile>& projectiles(Game& g) { return g.projectiles_; }
    static void performAA(Game& g, Champion& c) { g.performAutoAttack(c); }
    static void updateProjectiles(Game& g, float dt) { g.updateProjectiles(dt); }
};
} // namespace ln

static void testMapSmoke() {
    ln::Map map;
    CHECK(map.blueBase().x < map.redBase().x);
    CHECK(!map.laneWaypoints(ln::Team::Blue, ln::Lane::Mid).empty());
    CHECK(!map.laneWaypoints(ln::Team::Red, ln::Lane::Mid).empty());

    std::vector<ln::Tower> towers;
    map.createInitialTowers(towers);
    CHECK(!towers.empty());

    std::vector<ln::JungleCamp> camps;
    map.createInitialJungle(camps);
    CHECK(!camps.empty());
}

static void testCreepDenyingMelee() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Vanguard, ln::Lane::Mid);

    auto& champs = ln::GameTestAccess::champions(game);
    auto& minions = ln::GameTestAccess::minions(game);
    minions.clear();

    ln::Champion* player = nullptr;
    ln::Champion* enemy = nullptr;
    for (auto& c : champs) {
        if (c.isPlayer) player = &c;
        else if (c.team == ln::Team::Red && !enemy) enemy = &c;
    }
    CHECK(player && enemy);

    player->pos = {1800.0f, 1800.0f};
    enemy->pos = {1950.0f, 1800.0f};
    enemy->xp = 0.0f;
    int startGold = player->gold;
    int startCs = player->cs;

    // Healthy allied minion (>= 50% HP) must NOT be denied
    ln::Minion healthyAlly;
    healthyAlly.id = 9001;
    healthyAlly.team = ln::Team::Blue;
    healthyAlly.pos = {1840.0f, 1800.0f};
    healthyAlly.maxHp = 260.0f;
    healthyAlly.hp = 140.0f;
    minions.push_back(healthyAlly);

    ln::GameTestAccess::performAA(game, *player);
    CHECK(minions[0].alive);
    CHECK(minions[0].hp == 140.0f);
    CHECK(player->denies == 0);

    // Low-HP allied minion (< 50% HP) SHOULD be denied, awarding 0 gold & halved XP (11 vs 22)
    minions[0].hp = 40.0f;
    ln::GameTestAccess::performAA(game, *player);
    CHECK(!minions[0].alive);
    CHECK(player->denies == 1);
    CHECK(player->gold == startGold);
    CHECK(player->cs == startCs);
    CHECK(std::fabs(enemy->xp - 11.0f) < 0.01f);

    // Enemy minion takes priority over deniable allied minion
    minions.clear();
    ln::Minion deniableAlly;
    deniableAlly.id = 9002;
    deniableAlly.team = ln::Team::Blue;
    deniableAlly.pos = {1830.0f, 1800.0f};
    deniableAlly.maxHp = 260.0f;
    deniableAlly.hp = 40.0f;
    minions.push_back(deniableAlly);

    ln::Minion enemyMinion;
    enemyMinion.id = 9003;
    enemyMinion.team = ln::Team::Red;
    enemyMinion.pos = {1845.0f, 1800.0f};
    enemyMinion.maxHp = 260.0f;
    enemyMinion.hp = 40.0f;
    minions.push_back(enemyMinion);

    ln::GameTestAccess::performAA(game, *player);
    CHECK(minions[0].alive);   // Ally untouched
    CHECK(!minions[1].alive);  // Enemy minion prioritized
    CHECK(player->cs == startCs + 1);
}

static void testCreepDenyingRanged() {
    ln::Game game;
    game.startMatch(ln::ChampClass::Ranger, ln::Lane::Mid);

    auto& champs = ln::GameTestAccess::champions(game);
    auto& minions = ln::GameTestAccess::minions(game);
    auto& projs = ln::GameTestAccess::projectiles(game);
    minions.clear();
    projs.clear();

    ln::Champion* player = nullptr;
    for (auto& c : champs) {
        if (c.isPlayer) { player = &c; break; }
    }
    CHECK(player);
    player->pos = {1800.0f, 1800.0f};

    ln::Minion deniableAlly;
    deniableAlly.id = 9010;
    deniableAlly.team = ln::Team::Blue;
    deniableAlly.pos = {1920.0f, 1800.0f};
    deniableAlly.maxHp = 260.0f;
    deniableAlly.hp = 40.0f;
    minions.push_back(deniableAlly);

    // Non-AA spell projectile (canDeny = false) must NOT hit allied minion
    ln::Projectile spell;
    spell.id = 9901;
    spell.ownerId = player->id;
    spell.team = ln::Team::Blue;
    spell.pos = {1918.0f, 1800.0f};
    spell.vel = {100.0f, 0.0f};
    spell.damage = 100.0f;
    spell.life = 1.0f;
    spell.canDeny = false;
    projs.push_back(spell);
    ln::GameTestAccess::updateProjectiles(game, 0.016f);
    CHECK(minions[0].alive);
    CHECK(player->denies == 0);

    // Ranged AA projectile (canDeny = true) aims at and denies allied minion
    projs.clear();
    ln::GameTestAccess::performAA(game, *player);
    CHECK(projs.size() == 1);
    CHECK(projs[0].canDeny);
    for (int i = 0; i < 20 && minions[0].alive; ++i) {
        ln::GameTestAccess::updateProjectiles(game, 0.02f);
    }
    CHECK(!minions[0].alive);
    CHECK(player->denies == 1);
}

int main() {
    testMapSmoke();
    testCreepDenyingMelee();
    testCreepDenyingRanged();
    return 0;
}
