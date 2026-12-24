#include "Renderer.hpp"
#include "HudLayout.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ln {

namespace {

// Compact 5x7 bitmap font for ASCII 32..95 (uppercase + digits + punctuation)
const uint8_t* glyph5x7(char c) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    static constexpr uint8_t SPACE[7] = {0,0,0,0,0,0,0};
    static constexpr uint8_t A[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11};
    static constexpr uint8_t B[7] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E};
    static constexpr uint8_t C[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E};
    static constexpr uint8_t D[7] = {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E};
    static constexpr uint8_t E[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F};
    static constexpr uint8_t F[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10};
    static constexpr uint8_t G[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F};
    static constexpr uint8_t H[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11};
    static constexpr uint8_t I[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E};
    static constexpr uint8_t J[7] = {0x07,0x02,0x02,0x02,0x12,0x12,0x0C};
    static constexpr uint8_t K[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11};
    static constexpr uint8_t L[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F};
    static constexpr uint8_t M[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11};
    static constexpr uint8_t N[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11};
    static constexpr uint8_t O[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E};
    static constexpr uint8_t P[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10};
    static constexpr uint8_t Q[7] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D};
    static constexpr uint8_t R[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11};
    static constexpr uint8_t S[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E};
    static constexpr uint8_t T[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04};
    static constexpr uint8_t U[7] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E};
    static constexpr uint8_t V[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04};
    static constexpr uint8_t W[7] = {0x11,0x11,0x11,0x15,0x15,0x1B,0x11};
    static constexpr uint8_t X[7] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11};
    static constexpr uint8_t Y[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04};
    static constexpr uint8_t Z[7] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F};
    static constexpr uint8_t D0[7] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E};
    static constexpr uint8_t D1[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E};
    static constexpr uint8_t D2[7] = {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F};
    static constexpr uint8_t D3[7] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E};
    static constexpr uint8_t D4[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02};
    static constexpr uint8_t D5[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E};
    static constexpr uint8_t D6[7] = {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E};
    static constexpr uint8_t D7[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08};
    static constexpr uint8_t D8[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E};
    static constexpr uint8_t D9[7] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C};
    static constexpr uint8_t COLON[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00};
    static constexpr uint8_t SLASH[7] = {0x01,0x01,0x02,0x04,0x08,0x10,0x10};
    static constexpr uint8_t PLUS[7]  = {0x00,0x04,0x04,0x1F,0x04,0x04,0x00};
    static constexpr uint8_t MINUS[7] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    static constexpr uint8_t EXCL[7]  = {0x04,0x04,0x04,0x04,0x04,0x00,0x04};
    static constexpr uint8_t DOT[7]   = {0x00,0x00,0x00,0x00,0x00,0x04,0x04};

    switch (c) {
        case 'A': return A; case 'B': return B; case 'C': return C; case 'D': return D;
        case 'E': return E; case 'F': return F; case 'G': return G; case 'H': return H;
        case 'I': return I; case 'J': return J; case 'K': return K; case 'L': return L;
        case 'M': return M; case 'N': return N; case 'O': return O; case 'P': return P;
        case 'Q': return Q; case 'R': return R; case 'S': return S; case 'T': return T;
        case 'U': return U; case 'V': return V; case 'W': return W; case 'X': return X;
        case 'Y': return Y; case 'Z': return Z;
        case '0': return D0; case '1': return D1; case '2': return D2; case '3': return D3;
        case '4': return D4; case '5': return D5; case '6': return D6; case '7': return D7;
        case '8': return D8; case '9': return D9;
        case ':': return COLON; case '/': return SLASH; case '+': return PLUS;
        case '-': return MINUS; case '!': return EXCL; case '.': return DOT;
        default: return SPACE;
    }
}

} // namespace

Renderer::Renderer(SDL_Renderer* sdl) : sdl_(sdl) {
    SDL_SetRenderDrawBlendMode(sdl_, SDL_BLENDMODE_BLEND);
}

void Renderer::setColor(uint32_t rgba) {
    SDL_SetRenderDrawColor(
        sdl_,
        static_cast<Uint8>((rgba >> 24) & 0xFF),
        static_cast<Uint8>((rgba >> 16) & 0xFF),
        static_cast<Uint8>((rgba >> 8) & 0xFF),
        static_cast<Uint8>(rgba & 0xFF)
    );
}

void Renderer::fillCircle(int cx, int cy, int r) {
    for (int dy = -r; dy <= r; ++dy) {
        int dx = static_cast<int>(std::sqrt(static_cast<float>(r * r - dy * dy)));
        SDL_RenderDrawLine(sdl_, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

void Renderer::drawCircle(int cx, int cy, int r) {
    const int segs = 36;
    for (int i = 0; i < segs; ++i) {
        float a1 = (i * 2.0f * 3.1415926f) / segs;
        float a2 = ((i + 1) * 2.0f * 3.1415926f) / segs;
        SDL_RenderDrawLine(
            sdl_,
            cx + static_cast<int>(std::cos(a1) * r),
            cy + static_cast<int>(std::sin(a1) * r),
            cx + static_cast<int>(std::cos(a2) * r),
            cy + static_cast<int>(std::sin(a2) * r)
        );
    }
}

void Renderer::drawThickLine(int x1, int y1, int x2, int y2, int thickness) {
    int half = thickness / 2;
    for (int ox = -half; ox <= half; ox += 4) {
        for (int oy = -half; oy <= half; oy += 4) {
            SDL_RenderDrawLine(sdl_, x1 + ox, y1 + oy, x2 + ox, y2 + oy);
        }
    }
}

void Renderer::drawBar(int x, int y, int w, int h, float pct, uint32_t fg, uint32_t bg) {
    pct = std::clamp(pct, 0.0f, 1.0f);
    SDL_Rect rBg{x, y, w, h};
    setColor(bg);
    SDL_RenderFillRect(sdl_, &rBg);
    SDL_Rect rFg{x + 1, y + 1, static_cast<int>((w - 2) * pct), std::max(1, h - 2)};
    setColor(fg);
    SDL_RenderFillRect(sdl_, &rFg);
}

void Renderer::drawText(int x, int y, const std::string& text, int scale, uint32_t color) {
    setColor(color);
    int cursorX = x;
    for (char c : text) {
        const uint8_t* g = glyph5x7(c);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (g[row] & (1 << (4 - col))) {
                    SDL_Rect px{cursorX + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(sdl_, &px);
                }
            }
        }
        cursorX += 6 * scale;
    }
}

void Renderer::render(const Game& game, int winW, int winH) {
    setColor(0x0B1320FF);
    SDL_RenderClear(sdl_);

    if (game.phase() == GamePhase::Title) {
        renderTitle(game, winW, winH);
        SDL_RenderPresent(sdl_);
        return;
    }

    if (game.phase() == GamePhase::ChampSelect) {
        renderChampSelect(game, winW, winH);
        SDL_RenderPresent(sdl_);
        return;
    }

    renderWorld(game, winW, winH);
    renderHud(game, winW, winH);
    renderMinimap(game, winW, winH);

    if (game.scoreboardOpen() && game.phase() == GamePhase::Playing) {
        renderScoreboard(game, winW, winH);
    }

    if (const Champion* p = game.player(); p && p->boonDraftOpen && game.phase() == GamePhase::Playing) {
        renderBoonDraft(game, winW, winH);
    }

    if (game.pauseOpen() && game.phase() == GamePhase::Playing) {
        renderPauseMenu(game, winW, winH);
    }

    if (game.phase() == GamePhase::Victory || game.phase() == GamePhase::Defeat) {
        renderEndBanner(game, winW, winH);
    }

    SDL_RenderPresent(sdl_);
}

void Renderer::renderTitle(const Game& game, int winW, int winH) {
    (void)winH;
    int cx = winW / 2;
    drawText(cx - 190, 54, "LANE NEXUS", 5, 0x38BDF8FF);
    drawText(cx - 220, 114, "SOLO 3-LANE MOBA  -  60FPS NATIVE", 2, 0x94A3B8FF);

    const char* titles[3] = {
        "3V3 QUICK MATCH",
        "5V5 CLASSIC",
        "CHAMPION SELECT"
    };
    const char* subs[3] = {
        "3 LANES VS 3 AI  -  FAST SKIRMISH",
        "3 LANES + JUNGLER + SUPPORT",
        "PICK HERO, LANE & MATCH MODE"
    };
    uint32_t accents[3] = {0x38BDF8FF, 0x4ADE80FF, 0xFACC15FF};

    const int btnW = 480;
    const int btnH = 74;
    const int startX = cx - btnW / 2;
    for (int i = 0; i < 3; ++i) {
        int y = 190 + i * (btnH + 20);
        bool sel = (game.titleCursor() == i);
        SDL_Rect box{startX, y, btnW, btnH};
        setColor(sel ? 0x1E293BFF : 0x0F172AFF);
        SDL_RenderFillRect(sdl_, &box);
        setColor(sel ? accents[i] : 0x334155FF);
        SDL_RenderDrawRect(sdl_, &box);
        std::string label = (sel ? "> " : "  ") + std::string(titles[i]);
        drawText(startX + 24, y + 14, label, 3, sel ? accents[i] : 0xE2E8F0FF);
        drawText(startX + 42, y + 46, subs[i], 2, 0x94A3B8FF);
    }

    drawText(cx - 230, 488, "UP/DOWN: NAVIGATE   A / ENTER: SELECT", 2, 0xFACC15FF);
    drawText(cx - 125, 530,
             "ACHIEVEMENTS: " + std::to_string(game.unlockedAchievementCount()) + " / " +
                 std::to_string(game.achievements().size()),
             2, 0xA855F7FF);
    const auto& cs = game.career();
    drawText(cx - 275, 562,
             "SUMMONER LVL " + std::to_string(cs.summonerLevel()) +
                 "   W-L:" + std::to_string(cs.wins) + "-" + std::to_string(cs.matchesPlayed - cs.wins) +
                 "   K/D:" + std::to_string(cs.totalKills) + "/" + std::to_string(cs.totalDeaths),
             2, 0x38BDF8FF);
}

void Renderer::renderChampSelect(const Game& game, int winW, int winH) {
    (void)winH;
    int cx = winW / 2;
    drawText(cx - 190, 36, "LANE NEXUS", 5, 0x38BDF8FF);
    const std::string modeLabel = (game.selectedMode == MatchMode::Mode5v5) ? "5V5 CLASSIC" : "3V3 QUICK";
    const char* diffLabel = (game.selectedDifficulty == BotDifficulty::Casual) ? "CASUAL"
                            : (game.selectedDifficulty == BotDifficulty::Hard ? "HARD" : "NORMAL");
    const char* mapLabel = (game.selectedMap == MapVariant::Blitz) ? "BLITZ ARENA" : "CLASSIC 3-LANE";
    drawText(cx - 410, 96,
             "MODE: " + modeLabel + " (M/LB)   AI: " + diffLabel + " (D/Y)   MAP: " + mapLabel + " (V/X)",
             2, 0x94A3B8FF);

    // 6 Champion Cards (2 rows x 3 cols)
    const char* names[6] = {
        "1: VANGUARD", "2: ARCANIST", "3: RANGER",
        "4: SHADOW",   "5: TITAN",    "6: FROST"
    };
    const char* descs[6] = {
        "MELEE BRUISER / SPIN", "MAGE / STUN + LASER", "MARKSMAN / BLINK",
        "ASSASSIN / DEATH MARK", "TANK / UNSTOPPABLE", "ARCHER / ICE STUN"
    };
    uint32_t cols[6] = {
        0xF59E0BFF, 0xC084FCFF, 0x4ADE80FF,
        0xEF4444FF, 0xD97706FF, 0x38BDF8FF
    };

    int cardW = 280, cardH = 110;
    int startX = cx - (cardW * 3 + 40) / 2;
    for (int i = 0; i < 6; ++i) {
        int colIdx = i % 3;
        int rowIdx = i / 3;
        int x = startX + colIdx * (cardW + 20);
        int y = 148 + rowIdx * (cardH + 18);
        bool sel = (static_cast<int>(game.selectedClass) == i);
        SDL_Rect box{x, y, cardW, cardH};
        setColor(sel ? 0x1E293BFF : 0x0F172AFF);
        SDL_RenderFillRect(sdl_, &box);
        setColor(sel ? cols[i] : 0x334155FF);
        SDL_RenderDrawRect(sdl_, &box);
        drawText(x + 18, y + 20, names[i], 3, cols[i]);
        drawText(x + 18, y + 66, descs[i], 2, 0xCBD5E1FF);
        const auto cls = static_cast<ChampClass>(i);
        const auto& cm = game.career().champMastery(cls);
        int tier = game.career().champMasteryTier(cls);
        std::string mText = "M" + std::to_string(tier) + "  " +
                            std::to_string(cm.wins) + "W " +
                            std::to_string(cm.kills) + "K";
        drawText(x + 18, y + 90, mText, 1, tier > 0 ? 0xFACC15FF : 0x64748BFF);
    }

    // Lane Selector
    const char* lanes[3] = {"TOP LANE", "MID LANE", "BOT LANE"};
    drawText(cx - 140, 412, "STARTING LANE:", 2, 0x94A3B8FF);
    for (int i = 0; i < 3; ++i) {
        int x = cx - 260 + i * 180;
        int y = 446;
        bool sel = (static_cast<int>(game.selectedLane) == i);
        SDL_Rect box{x, y, 160, 48};
        setColor(sel ? 0x1D4ED8FF : 0x1E293BFF);
        SDL_RenderFillRect(sdl_, &box);
        setColor(sel ? 0x60A5FAFF : 0x475569FF);
        SDL_RenderDrawRect(sdl_, &box);
        drawText(x + 22, y + 16, lanes[i], 2, 0xFFFFFFFF);
    }

    drawText(cx - 255, 540, "ENTER / A: START   ESC / B: BACK TO TITLE", 2, 0xFACC15FF);
    drawText(cx - 290, 585, "MOVE: WASD/L-STICK   AIM: MOUSE/R-STICK   Q E R F / X Y B LB", 2, 0x64748BFF);
    drawText(cx - 125, 622,
             "ACHIEVEMENTS: " + std::to_string(game.unlockedAchievementCount()) + " / " +
                 std::to_string(game.achievements().size()),
             2, 0xA855F7FF);
    const auto& cs = game.career();
    drawText(cx - 295, 650,
             "SUMMONER LVL " + std::to_string(cs.summonerLevel()) + " (" +
                 std::to_string(cs.xpIntoLevel()) + "/" + std::to_string(cs.xpForNextLevel()) + " XP)" +
                 "   W-L:" + std::to_string(cs.wins) + "-" + std::to_string(cs.matchesPlayed - cs.wins) +
                 "  K/D:" + std::to_string(cs.totalKills) + "/" + std::to_string(cs.totalDeaths) +
                 "  CS:" + std::to_string(cs.totalCs),
             2, 0x38BDF8FF);
    std::string perkLine = "PERKS: ";
    if (cs.hasPerkLvl3()) perkLine += "LVL3 +100G  ";
    if (cs.hasPerkLvl5()) perkLine += "LVL5 +80HP +5AD  ";
    if (cs.hasPerkLvl10()) perkLine += "LVL10 +15SPD +8AP";
    if (!cs.hasPerkLvl3()) perkLine = "NEXT PERK AT SUMMONER LVL 3: +100G START";
    drawText(cx - 260, 678, perkLine, 2, cs.hasPerkLvl3() ? 0xFACC15FF : 0x64748BFF);
}

void Renderer::renderWorld(const Game& game, int winW, int winH) {
    if (const auto* p = game.player()) {
        cam_.x += (p->pos.x - cam_.x) * 0.14f;
        cam_.y += (p->pos.y - cam_.y) * 0.14f;
    }
    cam_.x = std::clamp(cam_.x, winW * 0.5f, Map::WORLD_SIZE - winW * 0.5f);
    cam_.y = std::clamp(cam_.y, winH * 0.5f, Map::WORLD_SIZE - winH * 0.5f);

    Vec2 viewCam = cam_;
    if (game.shakeTimer() > 0.0f && game.shakeIntensity() > 0.0f) {
        float t = game.matchTime();
        float mag = game.shakeIntensity() * std::min(1.0f, game.shakeTimer() / 0.15f);
        viewCam.x += std::sin(t * 73.0f) * mag;
        viewCam.y += std::cos(t * 91.0f) * mag;
    }

    auto toScreen = [&](Vec2 w) -> SDL_Point {
        return {
            static_cast<int>(w.x - viewCam.x + winW * 0.5f),
            static_cast<int>(w.y - viewCam.y + winH * 0.5f)
        };
    };

    // Draw 3 Lanes
    auto drawLanePath = [&](const std::vector<Vec2>& wps, int width, uint32_t col) {
        setColor(col);
        for (size_t i = 0; i + 1 < wps.size(); ++i) {
            SDL_Point a = toScreen(wps[i]);
            SDL_Point b = toScreen(wps[i + 1]);
            drawThickLine(a.x, a.y, b.x, b.y, width);
        }
    };
    drawLanePath(game.map().laneWaypoints(Team::Blue, Lane::Top), 190, 0x1E293BFF);
    drawLanePath(game.map().laneWaypoints(Team::Blue, Lane::Mid), 190, 0x1E293BFF);
    drawLanePath(game.map().laneWaypoints(Team::Blue, Lane::Bot), 190, 0x1E293BFF);

    // Draw River diagonal
    {
        SDL_Point r1 = toScreen({350.0f, 350.0f});
        SDL_Point r2 = toScreen({3250.0f, 3250.0f});
        setColor(0x0E749088);
        drawThickLine(r1.x, r1.y, r2.x, r2.y, 140);
    }

    // Base Fountains
    {
        SDL_Point bb = toScreen(game.map().blueBase());
        setColor(0x1D4ED844);
        fillCircle(bb.x, bb.y, 220);
        setColor(0x3B82F6AA);
        drawCircle(bb.x, bb.y, 220);

        SDL_Point rb = toScreen(game.map().redBase());
        setColor(0xB91C1C44);
        fillCircle(rb.x, rb.y, 220);
        setColor(0xEF4444AA);
        drawCircle(rb.x, rb.y, 220);
    }

    // Brushes
    for (const auto& b : game.map().brushes()) {
        SDL_Point tl = toScreen({b.x, b.y});
        SDL_Rect r{tl.x, tl.y, static_cast<int>(b.w), static_cast<int>(b.h)};
        setColor(0x14532DBB);
        SDL_RenderFillRect(sdl_, &r);
    }

    // Jungle Walls
    for (const auto& w : game.map().walls()) {
        SDL_Point tl = toScreen({w.x, w.y});
        SDL_Rect r{tl.x, tl.y, static_cast<int>(w.w), static_cast<int>(w.h)};
        setColor(0x1E293BFF);
        SDL_RenderFillRect(sdl_, &r);
        setColor(0x334155FF);
        SDL_RenderDrawRect(sdl_, &r);
    }

    // Zones (AoE abilities)
    for (const auto& z : game.zones()) {
        SDL_Point p = toScreen(z.pos);
        setColor((z.color & 0xFFFFFF00) | 0x44);
        fillCircle(p.x, p.y, static_cast<int>(z.radius));
        setColor(z.color);
        drawCircle(p.x, p.y, static_cast<int>(z.radius));
    }

    // Jungle Camps
    for (const auto& j : game.jungle()) {
        if (!j.alive) continue;
        SDL_Point p = toScreen(j.pos);
        bool isBaron = (j.name == "Baron");
        if (isBaron) {
            setColor(0xA855F766);
            drawCircle(p.x, p.y, static_cast<int>(j.radius + 10));
        }
        setColor(j.hitFlashTimer > 0.0f ? 0xFFFFFFFF : (isBaron ? 0x9333EAFF : 0xD97706FF));
        fillCircle(p.x, p.y, static_cast<int>(j.radius));
        drawBar(p.x - 24, p.y - 36, 48, 6, j.hp / j.maxHp, isBaron ? 0xC084FCFF : 0xFBBF24FF);
        drawText(p.x - 28, p.y + 30, j.name, 2, isBaron ? 0xE9D5FFFF : 0xFCD34DFF);
    }

    // Towers, Inhibitors, Nexus
    for (const auto& t : game.towers()) {
        if (!t.alive) continue;
        SDL_Point p = toScreen(t.pos);
        uint32_t col = (t.team == Team::Blue) ? 0x3B82F6FF : 0xEF4444FF;
        if (t.tier == 4) col = (t.team == Team::Blue) ? 0x38BDF8FF : 0xF87171FF;

        if (t.range > 0.0f) {
            setColor((col & 0xFFFFFF00) | 0x22);
            drawCircle(p.x, p.y, static_cast<int>(t.range));
        }

        setColor(t.hitFlashTimer > 0.0f ? 0xFFFFFFFF : col);
        fillCircle(p.x, p.y, static_cast<int>(t.radius));
        setColor(0xFFFFFFFF);
        drawCircle(p.x, p.y, static_cast<int>(t.radius));
        drawBar(p.x - 32, p.y - static_cast<int>(t.radius) - 14, 64, 7, t.hp / t.maxHp, col);
    }

    // River Power Runes (Dota-style)
    for (const auto& r : game.runes()) {
        if (!r.active) continue;
        SDL_Point p = toScreen(r.pos);
        uint32_t col = (r.type == RuneType::DoubleDamage) ? 0x38BDF8FF
                     : (r.type == RuneType::Haste) ? 0xEF4444FF : 0x4ADE80FF;
        setColor((col & 0xFFFFFF00) | 0x55);
        fillCircle(p.x, p.y, 22);
        setColor(col);
        fillCircle(p.x, p.y, 12);
        drawText(p.x - 18, p.y - 26,
                 r.type == RuneType::DoubleDamage ? "DD" : (r.type == RuneType::Haste ? "HASTE" : "REGEN"),
                 2, col);
    }

    // Minions
    for (const auto& m : game.minions()) {
        if (!m.alive) continue;
        if (m.team != Team::Blue && !game.isVisibleToTeam(m.pos, Team::Blue)) continue;
        SDL_Point p = toScreen(m.pos);
        uint32_t col = (m.team == Team::Blue) ? 0x60A5FAFF : 0xF87171FF;
        setColor(m.hitFlashTimer > 0.0f ? 0xFFFFFFFF : col);
        if (m.isSuper) {
            SDL_Rect r{p.x - 19, p.y - 19, 38, 38};
            SDL_RenderFillRect(sdl_, &r);
            setColor(0xFACC15FF);
            SDL_RenderDrawRect(sdl_, &r);
        } else if (m.isCaster) {
            fillCircle(p.x, p.y, static_cast<int>(m.radius));
        } else {
            SDL_Rect r{p.x - 13, p.y - 13, 26, 26};
            SDL_RenderFillRect(sdl_, &r);
        }
        if (m.baronEmpowered) {
            setColor(0xC084FCFF);
            drawCircle(p.x, p.y, static_cast<int>(m.radius + 5));
        }
        drawBar(p.x - 16, p.y - 22, 32, 4, m.hp / m.maxHp, col);
    }

    // Champions
    for (const auto& c : game.champions()) {
        if (!c.alive) continue;
        if (c.team != Team::Blue && (c.stealthed || !game.isVisibleToTeam(c.pos, Team::Blue))) continue;
        SDL_Point p = toScreen(c.pos);
        uint32_t col = (c.team == Team::Blue) ? 0x2563EBFF : 0xDC2626FF;
        if (c.isPlayer) col = 0x38BDF8FF;
        if (c.stealthed) col = (col & 0xFFFFFF00) | 0x77;

        if (c.blueBuffTimer > 0.0f) {
            setColor(0x38BDF899);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 9));
        }
        if (c.redBuffTimer > 0.0f) {
            setColor(0xEF444499);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 12));
        }
        if (c.baronBuffTimer > 0.0f) {
            setColor(0xA855F7CC);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 15));
        }

        if (c.spinTimer > 0.0f) {
            setColor(0xFB923C88);
            drawCircle(p.x, p.y, 125);
        }
        if (c.shield > 0.0f) {
            setColor(0xE2E8F0CC);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 6));
        }
        if (c.bkbTimer > 0.0f) {
            setColor(0xFACC15FF);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 10));
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 12));
        }
        if (c.isNemesis) {
            setColor(0xEF4444FF);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 14));
            setColor(0xFACC15FF);
            drawCircle(p.x, p.y, static_cast<int>(c.radius + 16));
        }

        setColor(c.hitFlashTimer > 0.0f ? 0xFFFFFFFF : col);
        fillCircle(p.x, p.y, static_cast<int>(c.radius));
        setColor(c.isPlayer ? 0xFACC15FF : 0xFFFFFFFF);
        drawCircle(p.x, p.y, static_cast<int>(c.radius));

        // Aim direction indicator for player
        if (c.isPlayer) {
            SDL_Point aimEnd = toScreen(c.pos + c.aimDir * 52.0f);
            setColor(0xFACC15FF);
            SDL_RenderDrawLine(sdl_, p.x, p.y, aimEnd.x, aimEnd.y);
            fillCircle(aimEnd.x, aimEnd.y, 4);
        }

        drawBar(p.x - 30, p.y - 40, 60, 7, c.hp / c.maxHp, c.team == Team::Blue ? 0x22C55EFF : 0xEF4444FF);
        drawBar(p.x - 30, p.y - 32, 60, 4, c.mana / c.maxMana, 0x38BDF8FF);
        drawText(p.x - 38, p.y - 54, "L" + std::to_string(c.level), 2, 0xF8FAFCFF);
        if (c.isNemesis) {
            // Draw golden crown above Nemesis
            int cx = p.x;
            int cy = p.y - 68;
            setColor(0xFACC15FF);
            SDL_Rect baseCrown{cx - 12, cy + 6, 24, 5};
            SDL_RenderFillRect(sdl_, &baseCrown);
            SDL_Rect p1{cx - 12, cy, 5, 7};
            SDL_Rect p2{cx - 2, cy - 3, 5, 10};
            SDL_Rect p3{cx + 7, cy, 5, 7};
            SDL_RenderFillRect(sdl_, &p1);
            SDL_RenderFillRect(sdl_, &p2);
            SDL_RenderFillRect(sdl_, &p3);
            setColor(0xEF4444FF);
            SDL_Rect gem{cx - 1, cy + 7, 3, 3};
            SDL_RenderFillRect(sdl_, &gem);
            drawText(p.x - 42, p.y - 84,
                     "NEMESIS +" + std::to_string(c.nemesisBounty) + "G", 1, 0xFACC15FF);
        }
    }

    // Projectiles
    for (const auto& pr : game.projectiles()) {
        SDL_Point p = toScreen(pr.pos);
        setColor(pr.color);
        fillCircle(p.x, p.y, static_cast<int>(pr.radius));
    }

    // Chain Lightning Arcs
    for (const auto& arc : game.lightningArcs()) {
        SDL_Point a = toScreen(arc.from);
        SDL_Point b = toScreen(arc.to);
        SDL_Point mid{(a.x + b.x) / 2 + 8, (a.y + b.y) / 2 - 8};
        setColor(0x38BDF8FF);
        drawThickLine(a.x, a.y, mid.x, mid.y, 4);
        drawThickLine(mid.x, mid.y, b.x, b.y, 4);
        setColor(0xFACC15FF);
        SDL_RenderDrawLine(sdl_, a.x, a.y, mid.x, mid.y);
        SDL_RenderDrawLine(sdl_, mid.x, mid.y, b.x, b.y);
    }

    // Stealth Wards (Allied)
    for (const auto& w : game.wards()) {
        if (w.team != Team::Blue || w.timer <= 0.0f) continue;
        SDL_Point p = toScreen(w.pos);
        setColor(0x22C55E22);
        drawCircle(p.x, p.y, static_cast<int>(w.visionRadius));
        setColor(0x4ADE80FF);
        fillCircle(p.x, p.y, 7);
        setColor(0xFFFFFFFF);
        drawCircle(p.x, p.y, 7);
    }

    // Fog of War overlay (coarse 56x56 screen-space grid)
    constexpr int FOG_CELL = 56;
    setColor(0x02061788);
    for (int sy = 0; sy < winH; sy += FOG_CELL) {
        for (int sx = 0; sx < winW; sx += FOG_CELL) {
            Vec2 worldCenter{
                cam_.x + (sx + FOG_CELL * 0.5f - winW * 0.5f),
                cam_.y + (sy + FOG_CELL * 0.5f - winH * 0.5f)
            };
            if (!game.isVisibleToTeam(worldCenter, Team::Blue)) {
                SDL_Rect fogRect{sx, sy, FOG_CELL, FOG_CELL};
                SDL_RenderFillRect(sdl_, &fogRect);
            }
        }
    }

    // Floating popups
    for (const auto& f : game.popups()) {
        SDL_Point p = toScreen(f.pos);
        drawText(p.x - 24, p.y - 20, f.text, 2, f.color);
    }
}

void Renderer::renderHud(const Game& game, int winW, int winH) {
    const Champion* p = game.player();
    if (!p) return;

    const HudBarLayout hud = computeHudBarLayout(winW, winH);

    // Top scoreboard bar (within 10-foot TV safe zone)
    SDL_Rect topBar{hud.topBarX, hud.topBarY, hud.topBarW, hud.topBarH};
    setColor(0x0F172AD9);
    SDL_RenderFillRect(sdl_, &topBar);
    setColor(0x334155FF);
    SDL_RenderDrawRect(sdl_, &topBar);

    int mins = static_cast<int>(game.matchTime()) / 60;
    int secs = static_cast<int>(game.matchTime()) % 60;
    char buf[128];
    std::snprintf(buf, sizeof(buf), "BLUE %d - %d RED   %02d:%02d   CS:%d   GOLD:%d",
                  game.blueKills(), game.redKills(), mins, secs, p->cs, p->gold);
    drawText(hud.topBarX + 20, hud.topBarY + 12, buf, 2, 0xF8FAFCFF);

    // Bottom Ability + Stats HUD (within 10-foot TV safe zone)
    int hudW = hud.bottomHudW, hudH = hud.bottomHudH;
    int hx = hud.bottomHudX;
    int hy = hud.bottomHudY;
    SDL_Rect hudBox{hx, hy, hudW, hudH};
    setColor(0x0F172AE6);
    SDL_RenderFillRect(sdl_, &hudBox);
    setColor(0x334155FF);
    SDL_RenderDrawRect(sdl_, &hudBox);

    // HP, Mana & XP bars
    drawBar(hx + 16, hy + 12, 260, 15, p->hp / p->maxHp, 0x22C55EFF);
    drawBar(hx + 16, hy + 30, 260, 11, p->mana / p->maxMana, 0x38BDF8FF);
    drawBar(hx + 16, hy + 44, 260, 6, p->xp / p->xpToNext, 0xA855F7FF);
    drawText(hx + 20, hy + 56, "LVL " + std::to_string(p->level) + "  AD:" +
             std::to_string(static_cast<int>(p->attackDamage)) + "  AP:" +
             std::to_string(static_cast<int>(p->abilityPower)), 2, 0xCBD5E1FF);

    // Active Buff badges
    int bx = hx + 20;
    if (p->blueBuffTimer > 0.0f) { drawText(bx, hy + 76, "BLUE", 2, 0x38BDF8FF); bx += 56; }
    if (p->redBuffTimer > 0.0f)  { drawText(bx, hy + 76, "RED", 2, 0xF87171FF); bx += 46; }
    if (p->drakeBuffTimer > 0.0f){ drawText(bx, hy + 76, "DRAKE", 2, 0xFBBF24FF); bx += 68; }
    if (p->heraldBuffTimer > 0.0f){ drawText(bx, hy + 76, "HERALD", 2, 0xC084FCFF); bx += 78; }
    if (p->baronBuffTimer > 0.0f) { drawText(bx, hy + 76, "BARON", 2, 0xE879F9FF); bx += 68; }
    if (p->bkbTimer > 0.0f) { drawText(bx, hy + 76, "BKB", 2, 0xFACC15FF); }
    if (p->stealthed) { drawText(hx + 210, hy + 76, "STEALTH", 2, 0x4ADE80FF); }

    // Multi-Kill Announcer Banner (Overwatch / Smash callout)
    bool hasBanner = !game.banners().empty();
    if (hasBanner) {
        const auto& banner = game.banners().back();
        const int bw = 460;
        const int bh = 74;
        const int bx = winW / 2 - bw / 2;
        const int by = hud.topBarY + hud.topBarH + 6;
        SDL_Rect bbox{bx, by, bw, bh};
        setColor(0x0B1320F2);
        SDL_RenderFillRect(sdl_, &bbox);
        setColor(banner.color);
        SDL_RenderDrawRect(sdl_, &bbox);
        SDL_Rect inner{bx + 2, by + 2, bw - 4, bh - 4};
        SDL_RenderDrawRect(sdl_, &inner);

        int headW = static_cast<int>(banner.headline.size()) * 6 * 4 - 4;
        drawText(winW / 2 - headW / 2, by + 10, banner.headline, 4, banner.color);
        int subW = static_cast<int>(banner.subtext.size()) * 6 * 2 - 2;
        drawText(winW / 2 - subW / 2, by + 44, banner.subtext, 2, 0xF8FAFCFF);
        float pct = (banner.maxTimer > 0.0f) ? (banner.timer / banner.maxTimer) : 0.0f;
        drawBar(bx + 12, by + 64, bw - 24, 5, pct, banner.color, 0x1E293BFF);
    }

    // Achievement Toast Popup (top-right slide-in banner)
    if (!game.toasts().empty()) {
        const auto& toast = game.toasts().front();
        constexpr int toastW = 380;
        constexpr int toastH = 58;
        constexpr float slideDur = 0.35f;
        float maxT = (toast.maxTimer > 0.0f) ? toast.maxTimer : 4.0f;
        float elapsed = std::max(0.0f, maxT - toast.timer);
        float slideFactor = 1.0f;
        if (elapsed < slideDur) {
            float u = elapsed / slideDur;
            float inv = 1.0f - u;
            slideFactor = 1.0f - inv * inv * inv; // Ease-out cubic slide-in
        } else if (toast.timer < slideDur) {
            float u = std::max(0.0f, toast.timer) / slideDur;
            slideFactor = u * u * u; // Ease-in cubic slide-out
        }
        int targetX = winW - toastW - 16;
        int offscreenX = winW + 16;
        int tx = offscreenX + static_cast<int>((targetX - offscreenX) * slideFactor);
        int ty = 14;

        SDL_Rect tbox{tx, ty, toastW, toastH};
        setColor(0x0F172AF2);
        SDL_RenderFillRect(sdl_, &tbox);
        SDL_Rect accent{tx, ty, 5, toastH};
        setColor(0xFACC15FF);
        SDL_RenderFillRect(sdl_, &accent);
        setColor(0xFACC15FF);
        SDL_RenderDrawRect(sdl_, &tbox);

        drawText(tx + 14, ty + 8, "ACHIEVEMENT: " + toast.title, 2, 0xFACC15FF);
        drawText(tx + 14, ty + 28, toast.desc, 2, 0xCBD5E1FF);
        drawBar(tx + 12, ty + toastH - 8, toastW - 24, 3, toast.timer / maxT, 0xFACC15FF, 0x1E293BFF);
    }

    // Q E R F (or Controller X Y B LB) ability slots
    const char* keys[4] = {"Q", "E", "R", "F"};
    float cds[4] = {p->cdQ, p->cdW, p->cdE, p->cdR};
    for (int i = 0; i < 4; ++i) {
        int ax = hx + 295 + i * 56;
        int ay = hy + 14;
        SDL_Rect slot{ax, ay, 48, 48};
        bool ready = (cds[i] <= 0.0f);
        setColor(ready ? 0x1E3A8AFF : 0x1E293BFF);
        SDL_RenderFillRect(sdl_, &slot);
        setColor(ready ? 0x60A5FAFF : 0x475569FF);
        SDL_RenderDrawRect(sdl_, &slot);
        drawText(ax + 16, ay + 14, keys[i], 3, ready ? 0xFFFFFFFF : 0x64748BFF);
        if (!ready) {
            drawText(ax + 10, ay + 52, std::to_string(static_cast<int>(std::ceil(cds[i]))) + "S", 2, 0xFACC15FF);
        }
    }

    // Summoner Spells, Ward & TP: Flash (RB / Shift), Heal/Smite (LT / C), Ward (Back / 4), TP (Start / G)
    const char* sumLabels[4] = {"FL", "HL", "WD", "TP"};
    float sumCds[4] = {p->cdFlash, p->cdSummoner, p->cdWard, p->cdTp};
    for (int i = 0; i < 4; ++i) {
        int sx = hx + 526 + i * 56;
        int sy = hy + 14;
        SDL_Rect slot{sx, sy, 48, 48};
        bool ready = (sumCds[i] <= 0.0f);
        uint32_t fillCol = (i == 2) ? 0x166534FF : (i == 3 ? 0x1D4ED8FF : 0x0F766EFF);
        uint32_t edgeCol = (i == 2) ? 0x4ADE80FF : (i == 3 ? 0x38BDF8FF : 0x2DD4BFFF);
        if (i == 3 && (p->tpSelecting || p->tpTimer > 0.0f)) {
            fillCol = 0x0369A1FF;
            edgeCol = 0xFACC15FF;
        }
        setColor(ready ? fillCol : 0x1E293BFF);
        SDL_RenderFillRect(sdl_, &slot);
        setColor(ready ? edgeCol : 0x475569FF);
        SDL_RenderDrawRect(sdl_, &slot);
        drawText(sx + 8, sy + 14, sumLabels[i], 2, ready ? 0xFFFFFFFF : 0x64748BFF);
        if (!ready) {
            drawText(sx + 10, sy + 52, std::to_string(static_cast<int>(std::ceil(sumCds[i]))) + "S", 2, 0xFACC15FF);
        }
    }

    // 6-Slot Inventory Bar (above left side of HUD)
    int activeIdx = 0;
    for (int i = 0; i < 6; ++i) {
        int ix = hx + 16 + i * 42;
        int iy = hy - 44;
        SDL_Rect islot{ix, iy, 38, 38};
        const ItemSlot& s = p->items[i];
        bool empty = (s.id == ItemId::None);
        uint32_t fillCol = 0x0F172AE6;
        uint32_t edgeCol = 0x334155FF;
        if (!empty) {
            switch (s.id) {
                case ItemId::Boots: fillCol = 0x0E7490FF; edgeCol = 0x38BDF8FF; break;
                case ItemId::Lifesteal: fillCol = 0x7F1D1DFF; edgeCol = 0xF87171FF; break;
                case ItemId::Crit: fillCol = 0x7C2D12FF; edgeCol = 0xFB923CFF; break;
                case ItemId::BlinkDagger: fillCol = 0x1E3A8AFF; edgeCol = 0x60A5FAFF; break;
                case ItemId::Bkb: fillCol = 0x713F12FF; edgeCol = 0xFACC15FF; break;
                default: break;
            }
            if (s.cooldown > 0.0f) fillCol = 0x1E293BFF;
        }
        setColor(fillCol);
        SDL_RenderFillRect(sdl_, &islot);
        setColor(edgeCol);
        SDL_RenderDrawRect(sdl_, &islot);
        if (!empty) {
            drawText(ix + 4, iy + 12, Game::itemShortName(s.id), 2, s.cooldown > 0.0f ? 0x64748BFF : 0xFFFFFFFF);
            if (Game::isActiveItem(s.id)) {
                if (activeIdx < 2) {
                    drawText(ix + 2, iy + 2, activeIdx == 0 ? "1" : "2", 1, 0xFACC15FF);
                }
                activeIdx++;
                if (s.cooldown > 0.0f) {
                    drawText(ix + 6, iy + 25, std::to_string(static_cast<int>(std::ceil(s.cooldown))), 1, 0xFACC15FF);
                }
            }
        }
    }

    // TP target selector & channel bar
    if (p->tpSelecting) {
        const Tower* dest = game.findTowerById(p->tpTargetTowerId);
        std::string label = dest ? Game::towerLabel(*dest) : "NONE";
        int bx2 = winW / 2 - 260;
        int by2 = hy - 90;
        SDL_Rect tbar{bx2, by2, 520, 34};
        setColor(0x0F172AF0);
        SDL_RenderFillRect(sdl_, &tbar);
        setColor(0x38BDF8FF);
        SDL_RenderDrawRect(sdl_, &tbar);
        drawText(bx2 + 12, by2 + 9, "TP -> " + label + "  (DPAD: CYCLE | START/A: GO | B: CANCEL)", 2, 0x38BDF8FF);
    } else if (p->tpTimer > 0.0f) {
        const Tower* dest = game.findTowerById(p->tpTargetTowerId);
        std::string label = dest ? Game::towerLabel(*dest) : "TOWER";
        int bx2 = winW / 2 - 140;
        int by2 = hy - 90;
        SDL_Rect tbar{bx2, by2, 280, 34};
        setColor(0x0F172AF0);
        SDL_RenderFillRect(sdl_, &tbar);
        setColor(0x38BDF8FF);
        SDL_RenderDrawRect(sdl_, &tbar);
        drawBar(bx2 + 10, by2 + 20, 260, 8, 1.0f - (p->tpTimer / 2.5f), 0x38BDF8FF);
        drawText(bx2 + 10, by2 + 4, "TP TO " + label + "...", 2, 0x38BDF8FF);
    }

    // 6-Slot Shop Modal
    if (p->shopOpen) {
        int sx = winW / 2 - 260;
        int sy = hy - 220;
        SDL_Rect sbox{sx, sy, 520, 166};
        setColor(0x0F172AF2);
        SDL_RenderFillRect(sdl_, &sbox);
        setColor(0xFACC15FF);
        SDL_RenderDrawRect(sdl_, &sbox);
        drawText(sx + 12, sy + 8, "6-SLOT SHOP  GOLD:" + std::to_string(p->gold) + "G  (DPAD:NAV A:BUY B:CLOSE)", 2, 0xFACC15FF);

        const char* labels[8] = {"+16 AD", "+24 AP", "+150 HP", "BOOTS", "LIFESTL", "CRIT", "BLINK", "BKB"};
        const int prices[8] = {200, 200, 200, 300, 400, 450, 500, 600};
        const char* descs[8] = {
            "+16 ATTACK DAMAGE & +12% ATTACK SPEED",
            "+24 ABILITY POWER & +60 MAX MANA",
            "+150 MAX HP & +2.5 HP/S REGEN",
            "BOOTS: +45 MOVE SPEED (UNIQUE)",
            "LIFESTEAL: +18 AD & +20% AA LIFESTEAL",
            "CRIT EDGE: +22 AD & +25% CRIT (1.75X AA)",
            "BLINK DAGGER: ACTIVE BLINK 340U (14S CD)",
            "BKB: ACTIVE 5S SPELL IMMUNITY (35S CD)"
        };

        int cur = (p->shopCursor % 8 + 8) % 8;
        for (int i = 0; i < 8; ++i) {
            int colIdx = i % 4;
            int rowIdx = i / 4;
            int cx = sx + 14 + colIdx * 124;
            int cy = sy + 32 + rowIdx * 48;
            SDL_Rect card{cx, cy, 118, 42};
            bool selected = (i == cur);
            bool afford = (p->gold >= prices[i]);
            setColor(selected ? 0x1E3A8AFF : 0x1E293BFF);
            SDL_RenderFillRect(sdl_, &card);
            setColor(selected ? 0xFACC15FF : 0x475569FF);
            SDL_RenderDrawRect(sdl_, &card);
            drawText(cx + 8, cy + 6, labels[i], 2, afford ? 0xFFFFFFFF : 0x94A3B8FF);
            drawText(cx + 8, cy + 24, std::to_string(prices[i]) + "G", 1, afford ? 0xFACC15FF : 0x64748BFF);
        }
        drawText(sx + 14, sy + 136, descs[cur], 2, 0x38BDF8FF);
    }

    // Shop quick-buy & active items hint
    drawText(hx + 275, hy + 74, "P/UP:SHOP TAB/START:BOARD 1-3:STAT Z/X:ACT", 2, p->gold >= 200 ? 0xFACC15FF : 0x64748BFF);

    if (!p->alive) {
        drawText(winW / 2 - 110, winH / 2 - 20,
                 "RESPAWN IN " + std::to_string(static_cast<int>(std::ceil(p->respawnTimer))), 3, 0xF87171FF);
        int bbCost = Game::buybackCost(p->level);
        if (p->cdBuyback > 0.0f) {
            drawText(winW / 2 - 110, winH / 2 + 16,
                     "BUYBACK CD: " + std::to_string(static_cast<int>(std::ceil(p->cdBuyback))) + "S", 2, 0x94A3B8FF);
        } else {
            drawText(winW / 2 - 150, winH / 2 + 16,
                     "A/SPACE: BUYBACK (" + std::to_string(bbCost) + "G)", 2,
                     p->gold >= bbCost ? 0xFACC15FF : 0x64748BFF);
        }
    }
}

void Renderer::renderMinimap(const Game& game, int winW, int winH) {
    const MinimapLayout mm = computeMinimapLayout(winW, winH);
    const int size = mm.size;
    const int mx = mm.x;
    const int my = mm.y;
    const int pad = mm.lanePad;

    SDL_Rect bg{mx, my, size, size};
    setColor(0x0B1320E6);
    SDL_RenderFillRect(sdl_, &bg);
    setColor(0x475569FF);
    SDL_RenderDrawRect(sdl_, &bg);

    float s = static_cast<float>(size) / Map::WORLD_SIZE;

    // Lanes on minimap
    setColor(0x334155FF);
    SDL_RenderDrawLine(sdl_, mx + pad, my + size - pad, mx + pad, my + pad);
    SDL_RenderDrawLine(sdl_, mx + pad, my + pad, mx + size - pad, my + pad);
    SDL_RenderDrawLine(sdl_, mx + pad, my + size - pad, mx + size - pad, my + pad);
    SDL_RenderDrawLine(sdl_, mx + pad, my + size - pad, mx + size - pad, my + size - pad);
    SDL_RenderDrawLine(sdl_, mx + size - pad, my + size - pad, mx + size - pad, my + pad);

    // Towers
    const Champion* pHud = game.player();
    for (const auto& t : game.towers()) {
        if (!t.alive) continue;
        int x = std::clamp(mx + static_cast<int>(t.pos.x * s), mx + 2, mx + size - 3);
        int y = std::clamp(my + static_cast<int>(t.pos.y * s), my + 2, my + size - 3);
        bool tpTarget = pHud && (pHud->tpSelecting || pHud->tpTimer > 0.0f) && pHud->tpTargetTowerId == t.id;
        if (tpTarget) {
            setColor(0xFACC15FF);
            int th = mm.towerHalf + 2;
            SDL_Rect hi{x - th, y - th, th * 2, th * 2};
            SDL_RenderDrawRect(sdl_, &hi);
        }
        setColor(t.team == Team::Blue ? 0x3B82F6FF : 0xEF4444FF);
        SDL_Rect r{x - mm.towerHalf, y - mm.towerHalf, mm.towerHalf * 2, mm.towerHalf * 2};
        SDL_RenderFillRect(sdl_, &r);
    }

    // Minions
    for (const auto& m : game.minions()) {
        if (!m.alive) continue;
        if (m.team != Team::Blue && !game.isVisibleToTeam(m.pos, Team::Blue)) continue;
        int x = std::clamp(mx + static_cast<int>(m.pos.x * s), mx + 1, mx + size - 2);
        int y = std::clamp(my + static_cast<int>(m.pos.y * s), my + 1, my + size - 2);
        setColor(m.team == Team::Blue ? 0x93C5FDFF : 0xFCA5A5FF);
        SDL_RenderDrawPoint(sdl_, x, y);
    }

    // Jungle camps on minimap
    for (const auto& j : game.jungle()) {
        if (!j.alive) continue;
        int x = std::clamp(mx + static_cast<int>(j.pos.x * s), mx + mm.jungleRadius, mx + size - mm.jungleRadius);
        int y = std::clamp(my + static_cast<int>(j.pos.y * s), my + mm.jungleRadius, my + size - mm.jungleRadius);
        setColor(0xFBBF24FF);
        fillCircle(x, y, mm.jungleRadius);
    }

    // Allied Wards on minimap
    for (const auto& w : game.wards()) {
        if (w.team != Team::Blue || w.timer <= 0.0f) continue;
        int x = std::clamp(mx + static_cast<int>(w.pos.x * s), mx + mm.wardRadius, mx + size - mm.wardRadius);
        int y = std::clamp(my + static_cast<int>(w.pos.y * s), my + mm.wardRadius, my + size - mm.wardRadius);
        setColor(0x4ADE80FF);
        fillCircle(x, y, mm.wardRadius);
    }

    // Champions (scaled icons with dark outline for 5v5 readability)
    for (const auto& c : game.champions()) {
        int r = c.isPlayer ? mm.playerRadius : mm.champRadius;
        int x = std::clamp(mx + static_cast<int>(c.pos.x * s), mx + r + 1, mx + size - r - 1);
        int y = std::clamp(my + static_cast<int>(c.pos.y * s), my + r + 1, my + size - r - 1);

        if (!c.alive) {
            if (c.team == Team::Blue) {
                setColor(0x64748BFF);
                drawCircle(x, y, std::max(3, r - 1));
            }
            continue;
        }
        if (c.team != Team::Blue && (c.stealthed || !game.isVisibleToTeam(c.pos, Team::Blue))) continue;

        setColor(0x0B1320FF);
        fillCircle(x, y, r + 1);
        setColor(c.isPlayer ? 0xFACC15FF : (c.team == Team::Blue ? 0x38BDF8FF : 0xF87171FF));
        fillCircle(x, y, r);
        if (c.isNemesis) {
            setColor(0xFACC15FF);
            drawCircle(x, y, mm.nemesisRadius);
        }
    }
}

void Renderer::renderScoreboard(const Game& game, int winW, int winH) {
    int blueCount = 0;
    int redCount = 0;
    for (const auto& c : game.champions()) {
        if (c.team == Team::Blue) blueCount++;
        else if (c.team == Team::Red) redCount++;
    }

    const ScoreboardLayout sb = computeScoreboardLayout(winW, winH, blueCount, redCount);

    SDL_Rect bg{sb.x, sb.y, sb.w, sb.h};
    setColor(0x0B1320F2);
    SDL_RenderFillRect(sdl_, &bg);
    setColor(0x38BDF8FF);
    SDL_RenderDrawRect(sdl_, &bg);

    drawText(sb.x + 20, sb.y + 14,
             "SCOREBOARD   BLUE " + std::to_string(game.blueKills()) +
                 " - " + std::to_string(game.redKills()) + " RED",
             3, 0xFFFFFFFF);
    drawText(sb.x + sb.w - 210, sb.y + 18, "TAB/START: CLOSE", 2, 0x94A3B8FF);

    drawText(sb.colName,   sb.headerY, "CHAMPION",  2, 0x94A3B8FF);
    drawText(sb.colLane,   sb.headerY, "ROLE",      2, 0x94A3B8FF);
    drawText(sb.colLvl,    sb.headerY, "LVL",       2, 0x94A3B8FF);
    drawText(sb.colKda,    sb.headerY, "K / D / A", 2, 0x94A3B8FF);
    drawText(sb.colCs,     sb.headerY, "CS",        2, 0x94A3B8FF);
    drawText(sb.colGold,   sb.headerY, "GOLD",      2, 0x94A3B8FF);
    drawText(sb.colStatus, sb.headerY, "STATUS",    2, 0x94A3B8FF);

    auto drawTeamBlock = [&](Team team, int startY, const char* title, uint32_t titleCol) {
        drawText(sb.x + 22, startY, title, 2, titleCol);
        int rowY = startY + 22;
        for (const auto& c : game.champions()) {
            if (c.team != team) continue;
            if (rowY + sb.rowHeight > sb.y + sb.h - 4) break;

            SDL_Rect rowBg{sb.x + 16, rowY - 3, sb.w - 32, sb.rowHeight};
            setColor(c.isPlayer ? 0x1E3A8ACC : (team == Team::Blue ? 0x0F172ACC : 0x1F1218CC));
            SDL_RenderFillRect(sdl_, &rowBg);
            setColor(c.isPlayer ? 0xFACC15FF : 0x334155FF);
            SDL_RenderDrawRect(sdl_, &rowBg);

            uint32_t rowCol = c.isPlayer ? 0xFACC15FF : (c.alive ? 0xE2E8F0FF : 0x94A3B8FF);
            std::string cname = c.name;
            if (c.isNemesis) cname += " NEMESIS";
            std::string role = championRoleLabel(c);
            std::string kda = formatKda(c.kills, c.deaths, c.assists);
            std::string status = formatRespawnStatus(c.alive, c.respawnTimer);
            uint32_t statusCol = c.alive ? 0x4ADE80FF : 0xF87171FF;

            int textY = rowY + std::max(2, (sb.rowHeight - 14) / 2);
            drawText(sb.colName,   textY, cname, 2, rowCol);
            drawText(sb.colLane,   textY, role, 2, 0x94A3B8FF);
            drawText(sb.colLvl,    textY, std::to_string(c.level), 2, 0x38BDF8FF);
            drawText(sb.colKda,    textY, kda, 2, rowCol);
            drawText(sb.colCs,     textY, std::to_string(c.cs), 2, 0xCBD5E1FF);
            drawText(sb.colGold,   textY, std::to_string(c.gold) + "G", 2, 0xFACC15FF);
            drawText(sb.colStatus, textY, status, 2, statusCol);
            rowY += sb.rowStep;
        }
    };

    drawTeamBlock(Team::Blue, sb.blueHeaderY, "BLUE TEAM", 0x38BDF8FF);
    drawTeamBlock(Team::Red,  sb.redHeaderY,  "RED TEAM",  0xF87171FF);
}

void Renderer::renderBoonDraft(const Game& game, int winW, int winH) {
    const Champion* p = game.player();
    if (!p) return;

    const int w = 780;
    const int h = 250;
    const int sx = (winW - w) / 2;
    const int sy = (winH - h) / 2 - 24;

    SDL_Rect bg{sx, sy, w, h};
    setColor(0x0B1320F5);
    SDL_RenderFillRect(sdl_, &bg);
    setColor(0xFACC15FF);
    SDL_RenderDrawRect(sdl_, &bg);

    drawText(sx + 24, sy + 18,
             "LEVEL " + std::to_string(p->level) + " BOON DRAFT", 3, 0xFACC15FF);
    drawText(sx + w - 280, sy + 22, "DPAD L/R: SELECT  A: PICK", 2, 0x94A3B8FF);

    const BoonId boons[3] = {
        BoonId::ChainLightningAA,
        BoonId::VampiricAbilities,
        BoonId::CooldownDash
    };
    const uint32_t accents[3] = {0x38BDF8FF, 0xF87171FF, 0x4ADE80FF};
    const char* shortDescs[3][2] = {
        {"AA ARCS TO 2", "NEARBY ENEMIES 45 PCT"},
        {"HEAL 25 PCT OF", "ABILITY DAMAGE DEALT"},
        {"DASH SHAVES 1.5S CD", "+ FASTER FLASH"}
    };

    int cur = (p->boonCursor % 3 + 3) % 3;
    for (int i = 0; i < 3; ++i) {
        int cx = sx + 22 + i * 250;
        int cy = sy + 64;
        SDL_Rect card{cx, cy, 236, 152};
        bool sel = (i == cur);
        setColor(sel ? 0x1E3A8AE6 : 0x1E293BE6);
        SDL_RenderFillRect(sdl_, &card);
        setColor(sel ? 0xFACC15FF : accents[i]);
        SDL_RenderDrawRect(sdl_, &card);

        int rank = p->boonRanks[static_cast<size_t>(boons[i])];
        drawText(cx + 12, cy + 14, Game::boonName(boons[i]), 2, accents[i]);
        drawText(cx + 12, cy + 40, "RANK " + std::to_string(rank + 1), 2, 0xFACC15FF);
        drawText(cx + 12, cy + 72, shortDescs[i][0], 2, 0xE2E8F0FF);
        drawText(cx + 12, cy + 94, shortDescs[i][1], 2, 0xE2E8F0FF);
        if (sel) {
            drawText(cx + 12, cy + 126, "SELECTED", 2, 0xFACC15FF);
        }
    }
}

void Renderer::renderPauseMenu(const Game& game, int winW, int winH) {
    SDL_Rect dim{0, 0, winW, winH};
    setColor(0x020617B8);
    SDL_RenderFillRect(sdl_, &dim);

    const int w = 440;
    const int h = 382;
    const int sx = (winW - w) / 2;
    const int sy = (winH - h) / 2;

    SDL_Rect bg{sx, sy, w, h};
    setColor(0x0F172AF5);
    SDL_RenderFillRect(sdl_, &bg);
    setColor(0x38BDF8FF);
    SDL_RenderDrawRect(sdl_, &bg);

    drawText(sx + w / 2 - 58, sy + 20, "PAUSED", 4, 0xFACC15FF);

    const auto& audio = game.audioSettings();
    const std::string labels[5] = {
        "RESUME",
        "RESTART MATCH",
        "QUIT TO TITLE",
        "SFX VOLUME: " + std::to_string(audio.sfxVolumePct) + "%",
        "BGM VOLUME: " + std::to_string(audio.bgmVolumePct) + "%"
    };
    for (int i = 0; i < 5; ++i) {
        int by = sy + 72 + i * 52;
        bool sel = (game.pauseCursor() == i);
        SDL_Rect btn{sx + 36, by, w - 72, 42};
        setColor(sel ? 0x1E3A8AFF : 0x1E293BFF);
        SDL_RenderFillRect(sdl_, &btn);
        setColor(sel ? 0xFACC15FF : 0x475569FF);
        SDL_RenderDrawRect(sdl_, &btn);
        std::string txt = (sel ? "> " : "  ") + labels[i];
        drawText(sx + 58, by + 13, txt, 2, sel ? 0xFACC15FF : 0xE2E8F0FF);
    }

    drawText(sx + 34, sy + h - 26, "A/ENTER: SELECT   B/ESC: RESUME", 2, 0x94A3B8FF);
}

void Renderer::renderEndBanner(const Game& game, int winW, int winH) {
    bool win = (game.phase() == GamePhase::Victory);
    const int bw = 580;
    const int bh = 258;
    const int bx = winW / 2 - bw / 2;
    const int by = winH / 2 - bh / 2;

    SDL_Rect box{bx, by, bw, bh};
    setColor(0x0F172AF2);
    SDL_RenderFillRect(sdl_, &box);
    setColor(win ? 0xFACC15FF : 0xEF4444FF);
    SDL_RenderDrawRect(sdl_, &box);

    const std::string title = win ? "VICTORY!" : "DEFEAT!";
    const int titleW = static_cast<int>(title.size()) * 6 * 5 - 5;
    drawText(winW / 2 - titleW / 2, by + 18, title, 5, win ? 0xFACC15FF : 0xEF4444FF);

    const auto& mvp = game.lastMatchMvp();
    if (!mvp.statLine.empty()) {
        SDL_Rect mvpBox{bx + 20, by + 72, bw - 40, 36};
        setColor(0x1E293BE6);
        SDL_RenderFillRect(sdl_, &mvpBox);
        setColor(mvp.team == Team::Blue ? 0x38BDF8FF : 0xF87171FF);
        SDL_RenderDrawRect(sdl_, &mvpBox);
        const int mvpW = static_cast<int>(mvp.statLine.size()) * 6 * 2 - 2;
        drawText(winW / 2 - mvpW / 2, by + 83, mvp.statLine, 2, 0xFACC15FF);
    }

    const std::string xpLine = "SUMMONER LVL " + std::to_string(game.career().summonerLevel()) +
                               " (+" + std::to_string(game.lastMatchXpEarned()) + " XP)";
    const int xpW = static_cast<int>(xpLine.size()) * 6 * 2 - 2;
    drawText(winW / 2 - xpW / 2, by + 122, xpLine, 2, 0x38BDF8FF);

    const char* btnLabels[3] = {"REMATCH", "CHAMP SELECT", "TITLE"};
    const int btnW = 166;
    const int btnH = 44;
    const int gap = 16;
    const int rowX = winW / 2 - (btnW * 3 + gap * 2) / 2;
    const int rowY = by + 158;
    for (int i = 0; i < 3; ++i) {
        int rx = rowX + i * (btnW + gap);
        bool sel = (game.endCursor() == i);
        SDL_Rect btn{rx, rowY, btnW, btnH};
        setColor(sel ? (i == 0 ? 0x15803DFF : 0x1E3A8AFF) : 0x1E293BFF);
        SDL_RenderFillRect(sdl_, &btn);
        setColor(sel ? 0xFACC15FF : 0x475569FF);
        SDL_RenderDrawRect(sdl_, &btn);
        std::string txt = btnLabels[i];
        int tw = static_cast<int>(txt.size()) * 6 * 2 - 2;
        drawText(rx + (btnW - tw) / 2, rowY + 14, txt, 2, sel ? 0xFACC15FF : 0xCBD5E1FF);
    }

    const std::string promptLine = "LEFT/RIGHT: SELECT   A / ENTER: CONFIRM";
    const int promptW = static_cast<int>(promptLine.size()) * 6 * 2 - 2;
    drawText(winW / 2 - promptW / 2, by + 220, promptLine, 2, 0x94A3B8FF);
}

} // namespace ln
