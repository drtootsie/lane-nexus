#pragma once

#include "Types.hpp"
#include <array>
#include <vector>

namespace ln {

enum class MapVariant : uint8_t {
    Classic = 0,
    Blitz = 1
};

struct RectObstacle {
    float x, y, w, h;
};

class Map {
public:
    static constexpr float WORLD_SIZE = 3600.0f;

    Map();

    void setVariant(MapVariant v) { variant_ = v; }
    MapVariant variant() const { return variant_; }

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
    MapVariant variant_ = MapVariant::Classic;
    std::array<std::vector<Vec2>, 3> blueWaypoints_;
    std::array<std::vector<Vec2>, 3> redWaypoints_;
    std::vector<RectObstacle> walls_;
    std::vector<RectObstacle> brushes_;
};

} // namespace ln
