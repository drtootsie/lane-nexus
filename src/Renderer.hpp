#pragma once

#include "Game.hpp"
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#include <string>

namespace ln {

class Renderer {
public:
    explicit Renderer(SDL_Renderer* sdl);

    void render(const Game& game, int winW, int winH);
    Vec2 cameraPos() const { return cam_; }

private:
    void renderTitle(const Game& game, int winW, int winH);
    void renderChampSelect(const Game& game, int winW, int winH);
    void renderWorld(const Game& game, int winW, int winH);
    void renderHud(const Game& game, int winW, int winH);
    void renderMinimap(const Game& game, int winW, int winH);
    void renderScoreboard(const Game& game, int winW, int winH);
    void renderBoonDraft(const Game& game, int winW, int winH);
    void renderPauseMenu(const Game& game, int winW, int winH);
    void renderEndBanner(const Game& game, int winW, int winH);

    void setColor(uint32_t rgba);
    void fillCircle(int cx, int cy, int r);
    void drawCircle(int cx, int cy, int r);
    void drawThickLine(int x1, int y1, int x2, int y2, int thickness);
    void drawBar(int x, int y, int w, int h, float pct, uint32_t fg, uint32_t bg = 0x0F172ACC);
    void drawText(int x, int y, const std::string& text, int scale, uint32_t color);

    SDL_Renderer* sdl_;
    Vec2 cam_{1800.0f, 1800.0f};
};

} // namespace ln
