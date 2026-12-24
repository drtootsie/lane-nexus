#pragma once

#include "Types.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace ln {

struct TvSafeZone {
    int marginX = 0;
    int marginY = 0;
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    int width = 0;
    int height = 0;
};

struct MinimapLayout {
    int x = 0;
    int y = 0;
    int size = 180;
    int lanePad = 14;
    int champRadius = 4;
    int playerRadius = 6;
    int nemesisRadius = 7;
    int wardRadius = 3;
    int jungleRadius = 3;
    int towerHalf = 3;
};

struct ScoreboardLayout {
    int x = 0;
    int y = 0;
    int w = 880;
    int h = 466;
    int headerY = 0;
    int blueHeaderY = 0;
    int redHeaderY = 0;
    int rowHeight = 28;
    int rowStep = 32;
    int colName = 0;
    int colLane = 0;
    int colLvl = 0;
    int colKda = 0;
    int colCs = 0;
    int colGold = 0;
    int colStatus = 0;
};

struct HudBarLayout {
    int topBarX = 0;
    int topBarY = 0;
    int topBarW = 520;
    int topBarH = 40;
    int bottomHudX = 0;
    int bottomHudY = 0;
    int bottomHudW = 772;
    int bottomHudH = 96;
};

inline TvSafeZone computeTvSafeZone(int winW, int winH) {
    // 5% broadcast / 10-foot TV title-safe overscan inset
    int mx = std::clamp(static_cast<int>(std::round(winW * 0.05f)), 16, std::max(16, winW / 6));
    int my = std::clamp(static_cast<int>(std::round(winH * 0.05f)), 16, std::max(16, winH / 6));
    TvSafeZone z;
    z.marginX = mx;
    z.marginY = my;
    z.left = mx;
    z.top = my;
    z.right = std::max(mx, winW - mx);
    z.bottom = std::max(my, winH - my);
    z.width = std::max(1, z.right - z.left);
    z.height = std::max(1, z.bottom - z.top);
    return z;
}

inline MinimapLayout computeMinimapLayout(int winW, int winH) {
    TvSafeZone safe = computeTvSafeZone(winW, winH);
    int minDim = std::min(winW, winH);
    int maxFit = std::max(120, std::min(safe.width / 3, safe.height / 2));
    int size = std::clamp(static_cast<int>(std::round(minDim * 0.24f)), 150, std::min(260, maxFit));

    MinimapLayout m;
    m.size = size;
    m.x = safe.right - size;
    m.y = safe.bottom - size;
    m.lanePad = std::max(8, size / 13);
    m.champRadius = std::max(4, size / 36);
    m.playerRadius = m.champRadius + 2;
    m.nemesisRadius = m.champRadius + 3;
    m.wardRadius = std::max(2, size / 55);
    m.jungleRadius = std::max(3, size / 50);
    m.towerHalf = std::max(3, size / 55);
    return m;
}

inline HudBarLayout computeHudBarLayout(int winW, int winH) {
    TvSafeZone safe = computeTvSafeZone(winW, winH);
    MinimapLayout mm = computeMinimapLayout(winW, winH);

    HudBarLayout h;
    h.topBarW = std::min(520, safe.width);
    h.topBarH = 40;
    h.topBarX = winW / 2 - h.topBarW / 2;
    h.topBarY = safe.top;

    h.bottomHudW = std::min(772, safe.width);
    h.bottomHudH = 96;
    h.bottomHudX = winW / 2 - h.bottomHudW / 2;
    h.bottomHudY = safe.bottom - h.bottomHudH;

    // Keep bottom HUD clear of the minimap while staying inside the TV safe zone
    if (h.bottomHudX + h.bottomHudW + 12 > mm.x) {
        h.bottomHudX = std::max(safe.left, mm.x - h.bottomHudW - 12);
    }
    if (h.bottomHudX < safe.left) {
        h.bottomHudX = safe.left;
    }
    return h;
}

inline ScoreboardLayout computeScoreboardLayout(int winW, int winH, int blueCount, int redCount) {
    TvSafeZone safe = computeTvSafeZone(winW, winH);
    int bRows = std::max(1, blueCount);
    int rRows = std::max(1, redCount);

    ScoreboardLayout sb;
    sb.w = std::clamp(safe.width, 560, 880);
    if (sb.w > safe.width) sb.w = safe.width;

    // Compact row geometry when 5v5 (10 champions) so it stays well inside 720p TV safe zone
    sb.rowHeight = 28;
    sb.rowStep = 32;
    int teamHeaderH = 22;
    int topHeaderH = 78;
    int teamGap = 10;
    int bottomPad = 14;
    int idealH = topHeaderH + teamHeaderH + bRows * sb.rowStep + teamGap + teamHeaderH + rRows * sb.rowStep + bottomPad;
    if (idealH > safe.height) {
        sb.rowStep = 26;
        sb.rowHeight = 23;
        idealH = topHeaderH + teamHeaderH + bRows * sb.rowStep + teamGap + teamHeaderH + rRows * sb.rowStep + bottomPad;
    }
    sb.h = std::min(idealH, safe.height);
    sb.x = std::max(safe.left, (winW - sb.w) / 2);
    sb.y = std::max(safe.top, (winH - sb.h) / 2);

    sb.headerY = sb.y + 52;
    sb.blueHeaderY = sb.y + topHeaderH;
    sb.redHeaderY = sb.blueHeaderY + teamHeaderH + bRows * sb.rowStep + teamGap;

    auto colX = [&](int refOffset) {
        return sb.x + (refOffset * sb.w) / 880;
    };
    sb.colName   = colX(22);
    sb.colLane   = colX(235);
    sb.colLvl    = colX(305);
    sb.colKda    = colX(370);
    sb.colCs     = colX(535);
    sb.colGold   = colX(610);
    sb.colStatus = colX(715);
    return sb;
}

inline std::string championRoleLabel(const Champion& c) {
    if (c.isJungler) return "JG";
    switch (c.assignedLane) {
        case Lane::Top: return "TOP";
        case Lane::Mid: return "MID";
        case Lane::Bot: return "BOT";
    }
    return "MID";
}

inline std::string formatKda(int kills, int deaths, int assists) {
    return std::to_string(kills) + " / " + std::to_string(deaths) + " / " + std::to_string(assists);
}

inline std::string formatRespawnStatus(bool alive, float respawnTimer) {
    if (alive) return "ALIVE";
    int secs = static_cast<int>(std::ceil(respawnTimer));
    if (secs <= 0) return "DEAD";
    return "DEAD " + std::to_string(secs) + "S";
}

} // namespace ln
