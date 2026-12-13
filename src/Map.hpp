#pragma once

#include "Types.hpp"
#include <array>
#include <vector>

namespace ln {

struct RectObstacle {
    float x, y, w, h;
};

class Map {
public:
    static constexpr float WORLD_SIZE = 3600.0f;

    Map();

    Vec2 blueBase() const { return {280.0f, 3320.0f}; }
    Vec2 redBase() const { return {3320.0f, 280.0f}; }

    const std::vector<Vec2>& laneWaypoints(Team team, Lane lane) const;
    const std::vector<RectObstacle>& walls() const { return walls_; }
    const std::vector<RectObstacle>& brushes() const { return brushes_; }

    Vec2 resolveWallCollision(Vec2 pos, float radius) const;
    bool isInBrush(Vec2 pos) const;

    void createInitialTowers(std::vector<Tower>& towers) const;
    void createInitialJungle(std::vector<JungleCamp>& camps) const;

private:
    std::array<std::vector<Vec2>, 3> blueWaypoints_;
    std::array<std::vector<Vec2>, 3> redWaypoints_;
    std::vector<RectObstacle> walls_;
    std::vector<RectObstacle> brushes_;
};

} // namespace ln
