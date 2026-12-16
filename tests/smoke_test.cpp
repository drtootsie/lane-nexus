#include "Map.hpp"
#include <cassert>
#include <vector>

int main() {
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
    return 0;
}
