#include "Map.hpp"
#include <algorithm>

namespace ln {

Map::Map() {
    // Top Lane (Blue -> Red)
    blueWaypoints_[static_cast<int>(Lane::Top)] = {
        {280.0f, 3000.0f},
        {280.0f, 2000.0f},
        {280.0f, 1050.0f},
        {320.0f, 320.0f},
        {1050.0f, 280.0f},
        {2000.0f, 280.0f},
        {3050.0f, 280.0f},
        {3320.0f, 280.0f}
    };

    // Mid Lane (Blue -> Red)
    blueWaypoints_[static_cast<int>(Lane::Mid)] = {
        {560.0f, 3040.0f},
        {1150.0f, 2450.0f},
        {1800.0f, 1800.0f},
        {2450.0f, 1150.0f},
        {3040.0f, 560.0f},
        {3320.0f, 280.0f}
    };

    // Bot Lane (Blue -> Red)
    blueWaypoints_[static_cast<int>(Lane::Bot)] = {
        {600.0f, 3320.0f},
        {1600.0f, 3320.0f},
        {2550.0f, 3320.0f},
        {3280.0f, 3280.0f},
        {3320.0f, 2550.0f},
        {3320.0f, 1600.0f},
        {3320.0f, 550.0f},
        {3320.0f, 280.0f}
    };

    // Red waypoints are exact reverse of Blue
    for (int l = 0; l < 3; ++l) {
        redWaypoints_[l] = blueWaypoints_[l];
        std::reverse(redWaypoints_[l].begin(), redWaypoints_[l].end());
    }

    // Jungle solid terrain blocks (keeps lanes & river clear)
    walls_ = {
        // Top-Left Jungle blocks
        {620.0f, 820.0f, 260.0f, 360.0f},
        {620.0f, 1520.0f, 260.0f, 360.0f},
        {1120.0f, 620.0f, 340.0f, 240.0f},
        // Bottom-Right Jungle blocks
        {2720.0f, 2420.0f, 260.0f, 360.0f},
        {2720.0f, 1720.0f, 260.0f, 360.0f},
        {2140.0f, 2740.0f, 340.0f, 240.0f},
        // Mid-Jungle dividers
        {1260.0f, 1360.0f, 220.0f, 220.0f},
        {2120.0f, 2020.0f, 220.0f, 220.0f},
    };

    // Stealth / vision brushes along river & lanes
    brushes_ = {
        {1350.0f, 1980.0f, 140.0f, 140.0f},
        {2110.0f, 1480.0f, 140.0f, 140.0f},
        {190.0f, 1680.0f, 110.0f, 220.0f},
        {1680.0f, 190.0f, 220.0f, 110.0f},
        {1680.0f, 3300.0f, 220.0f, 110.0f},
        {3300.0f, 1680.0f, 110.0f, 220.0f},
    };
}

const std::vector<Vec2>& Map::laneWaypoints(Team team, Lane lane) const {
    int idx = static_cast<int>(lane);
    return team == Team::Blue ? blueWaypoints_[idx] : redWaypoints_[idx];
}

Vec2 Map::resolveWallCollision(Vec2 pos, float radius) const {
    pos.x = std::clamp(pos.x, radius + 20.0f, WORLD_SIZE - radius - 20.0f);
    pos.y = std::clamp(pos.y, radius + 20.0f, WORLD_SIZE - radius - 20.0f);

    for (const auto& w : walls_) {
        float closestX = std::clamp(pos.x, w.x, w.x + w.w);
        float closestY = std::clamp(pos.y, w.y, w.y + w.h);
        Vec2 d{pos.x - closestX, pos.y - closestY};
        float d2 = d.lenSq();
        if (d2 < radius * radius) {
            if (d2 > 0.0001f) {
                float len = std::sqrt(d2);
                pos = Vec2{closestX, closestY} + d * (radius / len);
            } else {
                pos.y = w.y - radius;
            }
        }
    }
    return pos;
}

bool Map::isInBrush(Vec2 pos) const {
    for (const auto& b : brushes_) {
        if (pos.x >= b.x && pos.x <= b.x + b.w &&
            pos.y >= b.y && pos.y <= b.y + b.h) {
            return true;
        }
    }
    return false;
}

void Map::createInitialTowers(std::vector<Tower>& towers) const {
    towers.clear();
    int nextId = 1000;

    auto addTower = [&](Team team, Lane lane, int tier, Vec2 pos) {
        Tower t;
        t.id = nextId++;
        t.team = team;
        t.lane = lane;
        t.tier = tier;
        t.pos = pos;
        if (tier == 4) { // Nexus
            t.radius = 48.0f;
            t.range = 380.0f;
            t.maxHp = 3200.0f;
            t.attackDamage = 135.0f;
        } else if (tier == 3) { // Inhibitor
            t.radius = 36.0f;
            t.range = 0.0f; // Inhibitors don't shoot
            t.maxHp = 1800.0f;
            t.attackDamage = 0.0f;
        } else if (tier == 2) { // Inner Tower
            t.radius = 34.0f;
            t.range = 350.0f;
            t.maxHp = 1600.0f;
            t.attackDamage = 110.0f;
        } else { // Outer Tower
            t.radius = 32.0f;
            t.range = 340.0f;
            t.maxHp = 1300.0f;
            t.attackDamage = 95.0f;
        }
        t.hp = t.maxHp;
        towers.push_back(t);
    };

    // Blue Structures
    addTower(Team::Blue, Lane::Top, 1, {280.0f, 1550.0f});
    if (variant_ == MapVariant::Classic) {
        addTower(Team::Blue, Lane::Top, 2, {280.0f, 2400.0f});
        addTower(Team::Blue, Lane::Top, 3, {280.0f, 2900.0f});
    }

    addTower(Team::Blue, Lane::Mid, 1, {1360.0f, 2240.0f});
    if (variant_ == MapVariant::Classic) {
        addTower(Team::Blue, Lane::Mid, 2, {920.0f, 2680.0f});
        addTower(Team::Blue, Lane::Mid, 3, {620.0f, 2980.0f});
    }

    addTower(Team::Blue, Lane::Bot, 1, {2050.0f, 3320.0f});
    if (variant_ == MapVariant::Classic) {
        addTower(Team::Blue, Lane::Bot, 2, {1200.0f, 3320.0f});
        addTower(Team::Blue, Lane::Bot, 3, {700.0f, 3320.0f});
    }

    addTower(Team::Blue, Lane::Mid, 4, blueBase());

    // Red Structures
    addTower(Team::Red, Lane::Top, 1, {1550.0f, 280.0f});
    if (variant_ == MapVariant::Classic) {
        addTower(Team::Red, Lane::Top, 2, {2400.0f, 280.0f});
        addTower(Team::Red, Lane::Top, 3, {2900.0f, 280.0f});
    }

    addTower(Team::Red, Lane::Mid, 1, {2240.0f, 1360.0f});
    if (variant_ == MapVariant::Classic) {
        addTower(Team::Red, Lane::Mid, 2, {2680.0f, 920.0f});
        addTower(Team::Red, Lane::Mid, 3, {2980.0f, 620.0f});
    }

    addTower(Team::Red, Lane::Bot, 1, {3320.0f, 2050.0f});
    if (variant_ == MapVariant::Classic) {
        addTower(Team::Red, Lane::Bot, 2, {3320.0f, 1200.0f});
        addTower(Team::Red, Lane::Bot, 3, {3320.0f, 700.0f});
    }

    addTower(Team::Red, Lane::Mid, 4, redBase());
}

void Map::createInitialJungle(std::vector<JungleCamp>& camps) const {
    camps.clear();
    float epicHp = (variant_ == MapVariant::Blitz) ? 700.0f : 950.0f;
    camps.push_back({2000, "Sentinel", {980.0f, 1300.0f}, {980.0f, 1300.0f}});
    camps.push_back({2001, "Bramble", {2620.0f, 2300.0f}, {2620.0f, 2300.0f}});
    camps.push_back({2002, "Drake", {2280.0f, 2480.0f}, {2280.0f, 2480.0f}, 28.0f, epicHp, epicHp, 48.0f});
    camps.push_back({2003, "Herald", {1320.0f, 1120.0f}, {1320.0f, 1120.0f}, 28.0f, epicHp, epicHp, 48.0f});
}

} // namespace ln
