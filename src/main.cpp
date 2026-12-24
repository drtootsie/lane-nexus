#include "Audio.hpp"
#include "Game.hpp"
#include "Renderer.hpp"
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif
#include <algorithm>
#include <cmath>

namespace {

float rawAxis(Sint16 v) {
    return std::clamp(static_cast<float>(v) / 32767.0f, -1.0f, 1.0f);
}

} // namespace

int main(int /*argc*/, char* /*argv*/[]) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    int winW = 1280, winH = 720;
    SDL_Window* window = SDL_CreateWindow(
        "Lane Nexus — 3-Lane MOBA",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        winW, winH,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) {
        SDL_Log("CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* sdl = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!sdl) {
        SDL_Log("CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_GameController* pad = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            pad = SDL_GameControllerOpen(i);
            if (pad) break;
        }
    }

    ln::Game game;
    if (char* pref = SDL_GetPrefPath("LaneNexus", "LaneNexus")) {
        game.setSavePath(std::string(pref) + "achievements.json");
        SDL_free(pref);
    }
    ln::Renderer renderer(sdl);
    ln::AudioEngine audio;
    audio.init();

    bool running = true;
    bool fullscreen = false;
    bool prevBuy1 = false, prevBuy2 = false, prevBuy3 = false;
    bool prevTp = false, prevTpLeft = false, prevTpRight = false, prevAttack = false;
    bool prevShopToggle = false, prevShopLeft = false, prevShopRight = false, prevShopBuy = false;
    bool prevItem1 = false, prevItem2 = false, prevBuyback = false;
    bool prevScoreboard = false;
    bool prevBoonLeft = false, prevBoonRight = false, prevBoonConfirm = false;
    Uint64 prevTicks = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        ln::InputState menuEv;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            } else if (ev.type == SDL_CONTROLLERDEVICEADDED && !pad) {
                pad = SDL_GameControllerOpen(ev.cdevice.which);
            } else if (ev.type == SDL_CONTROLLERDEVICEREMOVED && pad) {
                SDL_GameControllerClose(pad);
                pad = nullptr;
            } else if (ev.type == SDL_KEYDOWN && ev.key.repeat == 0) {
                const auto sym = ev.key.keysym.sym;
                if (sym == SDLK_F11) {
                    fullscreen = !fullscreen;
                    SDL_SetWindowFullscreen(window, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                }
                if (game.phase() == ln::GamePhase::Title) {
                    if (sym == SDLK_UP || sym == SDLK_w || sym == SDLK_LEFT) menuEv.menuCycle = -1;
                    if (sym == SDLK_DOWN || sym == SDLK_s || sym == SDLK_RIGHT) menuEv.menuCycle = 1;
                    if (sym == SDLK_RETURN || sym == SDLK_SPACE) menuEv.menuConfirm = true;
                } else if (game.phase() == ln::GamePhase::ChampSelect) {
                    if (sym == SDLK_1) game.selectedClass = ln::ChampClass::Vanguard;
                    if (sym == SDLK_2) game.selectedClass = ln::ChampClass::Arcanist;
                    if (sym == SDLK_3) game.selectedClass = ln::ChampClass::Ranger;
                    if (sym == SDLK_4) game.selectedClass = ln::ChampClass::Shadow;
                    if (sym == SDLK_5) game.selectedClass = ln::ChampClass::Titan;
                    if (sym == SDLK_6) game.selectedClass = ln::ChampClass::Frost;
                    if (sym == SDLK_LEFT) {
                        game.selectedLane = static_cast<ln::Lane>((static_cast<int>(game.selectedLane) + 2) % 3);
                    }
                    if (sym == SDLK_RIGHT) {
                        game.selectedLane = static_cast<ln::Lane>((static_cast<int>(game.selectedLane) + 1) % 3);
                    }
                    if (sym == SDLK_m) {
                        game.selectedMode = (game.selectedMode == ln::MatchMode::Mode3v3)
                                                ? ln::MatchMode::Mode5v5
                                                : ln::MatchMode::Mode3v3;
                    }
                    if (sym == SDLK_d) {
                        game.selectedDifficulty = static_cast<ln::BotDifficulty>(
                            (static_cast<int>(game.selectedDifficulty) + 1) % 3);
                    }
                    if (sym == SDLK_v || sym == SDLK_TAB) {
                        game.selectedMap = (game.selectedMap == ln::MapVariant::Classic)
                                               ? ln::MapVariant::Blitz
                                               : ln::MapVariant::Classic;
                    }
                    if (sym == SDLK_ESCAPE) menuEv.menuBack = true;
                    if (sym == SDLK_RETURN || sym == SDLK_SPACE) {
                        game.startMatch(game.selectedClass, game.selectedLane, game.selectedMode,
                                        game.selectedDifficulty, game.selectedMap);
                    }
                } else if (game.phase() == ln::GamePhase::Victory || game.phase() == ln::GamePhase::Defeat) {
                    if (sym == SDLK_LEFT || sym == SDLK_UP || sym == SDLK_a || sym == SDLK_w) menuEv.menuCycle = -1;
                    if (sym == SDLK_RIGHT || sym == SDLK_DOWN || sym == SDLK_d || sym == SDLK_s) menuEv.menuCycle = 1;
                    if (sym == SDLK_RETURN || sym == SDLK_SPACE) menuEv.menuConfirm = true;
                } else if (game.phase() == ln::GamePhase::Playing) {
                    if (game.pauseOpen()) {
                        if (sym == SDLK_UP || sym == SDLK_w) menuEv.menuCycle = -1;
                        if (sym == SDLK_DOWN || sym == SDLK_s) menuEv.menuCycle = 1;
                        if (sym == SDLK_RETURN || sym == SDLK_SPACE) menuEv.menuConfirm = true;
                        if (sym == SDLK_ESCAPE) menuEv.menuBack = true;
                    } else if (sym == SDLK_ESCAPE) {
                        const auto* cur = game.player();
                        if (!(cur && (cur->shopOpen || cur->tpSelecting || cur->boonDraftOpen)) &&
                            !game.scoreboardOpen()) {
                            menuEv.pauseToggle = true;
                        }
                    }
                }
            } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                const auto btn = ev.cbutton.button;
                if (game.phase() == ln::GamePhase::Title) {
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_UP || btn == SDL_CONTROLLER_BUTTON_DPAD_LEFT) {
                        menuEv.menuCycle = -1;
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN || btn == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) {
                        menuEv.menuCycle = 1;
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_A || btn == SDL_CONTROLLER_BUTTON_START) {
                        menuEv.menuConfirm = true;
                    }
                } else if (game.phase() == ln::GamePhase::ChampSelect) {
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_LEFT) {
                        game.selectedClass = static_cast<ln::ChampClass>((static_cast<int>(game.selectedClass) + 5) % 6);
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) {
                        game.selectedClass = static_cast<ln::ChampClass>((static_cast<int>(game.selectedClass) + 1) % 6);
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_UP || btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN) {
                        game.selectedLane = static_cast<ln::Lane>((static_cast<int>(game.selectedLane) + 1) % 3);
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || btn == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
                        game.selectedMode = (game.selectedMode == ln::MatchMode::Mode3v3)
                                                ? ln::MatchMode::Mode5v5
                                                : ln::MatchMode::Mode3v3;
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_Y) {
                        game.selectedDifficulty = static_cast<ln::BotDifficulty>(
                            (static_cast<int>(game.selectedDifficulty) + 1) % 3);
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_X) {
                        game.selectedMap = (game.selectedMap == ln::MapVariant::Classic)
                                               ? ln::MapVariant::Blitz
                                               : ln::MapVariant::Classic;
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_B) menuEv.menuBack = true;
                    if (btn == SDL_CONTROLLER_BUTTON_A || btn == SDL_CONTROLLER_BUTTON_START) {
                        game.startMatch(game.selectedClass, game.selectedLane, game.selectedMode,
                                        game.selectedDifficulty, game.selectedMap);
                    }
                } else if (game.phase() == ln::GamePhase::Victory || game.phase() == ln::GamePhase::Defeat) {
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_LEFT || btn == SDL_CONTROLLER_BUTTON_DPAD_UP) {
                        menuEv.menuCycle = -1;
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_DPAD_RIGHT || btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN) {
                        menuEv.menuCycle = 1;
                    }
                    if (btn == SDL_CONTROLLER_BUTTON_A || btn == SDL_CONTROLLER_BUTTON_START) {
                        menuEv.menuConfirm = true;
                    }
                } else if (game.phase() == ln::GamePhase::Playing) {
                    if (game.pauseOpen()) {
                        if (btn == SDL_CONTROLLER_BUTTON_DPAD_UP) menuEv.menuCycle = -1;
                        if (btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN) menuEv.menuCycle = 1;
                        if (btn == SDL_CONTROLLER_BUTTON_A) menuEv.menuConfirm = true;
                        if (btn == SDL_CONTROLLER_BUTTON_B || btn == SDL_CONTROLLER_BUTTON_START) {
                            menuEv.menuBack = true;
                        }
                    } else if (btn == SDL_CONTROLLER_BUTTON_START) {
                        menuEv.pauseToggle = true;
                    }
                }
            }
        }

        SDL_GetWindowSize(window, &winW, &winH);

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - prevTicks) / freq);
        prevTicks = now;
        if (dt > 0.05f) dt = 0.05f;

        ln::InputState input;
        const Uint8* kb = SDL_GetKeyboardState(nullptr);
        if (kb[SDL_SCANCODE_W]) input.move.y -= 1.0f;
        if (kb[SDL_SCANCODE_S]) input.move.y += 1.0f;
        if (kb[SDL_SCANCODE_A]) input.move.x -= 1.0f;
        if (kb[SDL_SCANCODE_D]) input.move.x += 1.0f;

        int mx = 0, my = 0;
        Uint32 mouseBtns = SDL_GetMouseState(&mx, &my);
        if (const auto* p = game.player()) {
            ln::Vec2 worldMouse{
                renderer.cameraPos().x + (mx - winW * 0.5f),
                renderer.cameraPos().y + (my - winH * 0.5f)
            };
            ln::Vec2 delta = worldMouse - p->pos;
            if (delta.lenSq() > 4.0f) {
                input.aim = delta.normalized();
                input.hasAim = true;
            }
        }

        input.attack = (mouseBtns & SDL_BUTTON(SDL_BUTTON_LEFT)) || kb[SDL_SCANCODE_SPACE];
        // Keyboard abilities: Q / E / R / F (leaving WASD free for movement)
        input.q = kb[SDL_SCANCODE_Q];
        input.w = kb[SDL_SCANCODE_E];
        input.e = kb[SDL_SCANCODE_R];
        input.r = kb[SDL_SCANCODE_F];
        input.flash = kb[SDL_SCANCODE_LSHIFT] || kb[SDL_SCANCODE_RSHIFT];
        input.summoner = kb[SDL_SCANCODE_C];
        input.ward = kb[SDL_SCANCODE_4];
        input.recall = kb[SDL_SCANCODE_T];

        bool b1 = kb[SDL_SCANCODE_1];
        bool b2 = kb[SDL_SCANCODE_2];
        bool b3 = kb[SDL_SCANCODE_3];
        bool shopBtn = kb[SDL_SCANCODE_P];
        bool item1Btn = kb[SDL_SCANCODE_Z] || kb[SDL_SCANCODE_5];
        bool item2Btn = kb[SDL_SCANCODE_X] || kb[SDL_SCANCODE_6];
        bool dpadLeft = false, dpadRight = false;

        if (pad) {
            ln::Vec2 leftStick = ln::applyStickDeadzone(
                {rawAxis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX)),
                 rawAxis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY))},
                0.15f);
            if (leftStick.x != 0.0f || leftStick.y != 0.0f) input.move = leftStick;

            ln::Vec2 rightStick = ln::applyStickDeadzone(
                {rawAxis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX)),
                 rawAxis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY))},
                0.15f);
            if (rightStick.x != 0.0f || rightStick.y != 0.0f) {
                input.aim = rightStick;
                input.hasAim = true;
            }

            if (SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8000 ||
                SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A)) {
                input.attack = true;
            }
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X)) input.q = true;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_Y)) input.w = true;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B)) input.e = true;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) input.r = true;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) input.flash = true;
            if (SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 8000) input.summoner = true;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK)) input.ward = true;
            if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) input.recall = true;

            dpadLeft = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
            dpadRight = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;
            shopBtn = shopBtn || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP);
            item1Btn = item1Btn || dpadLeft;
            item2Btn = item2Btn || dpadRight;
        }

        input.buy1 = b1 && !prevBuy1;
        input.buy2 = b2 && !prevBuy2;
        input.buy3 = b3 && !prevBuy3;
        prevBuy1 = b1; prevBuy2 = b2; prevBuy3 = b3;

        bool tpBtn = kb[SDL_SCANCODE_G];
        input.tp = (game.phase() == ln::GamePhase::Playing) && tpBtn && !prevTp;
        prevTp = tpBtn;

        bool sbBtn = kb[SDL_SCANCODE_TAB];
        bool sbEsc = game.scoreboardOpen() && kb[SDL_SCANCODE_ESCAPE];
        input.scoreboardToggle = (game.phase() == ln::GamePhase::Playing) && !game.pauseOpen() &&
                                 ((sbBtn && !prevScoreboard) || sbEsc);
        prevScoreboard = sbBtn;

        input.pauseToggle = menuEv.pauseToggle;
        input.menuCycle = menuEv.menuCycle;
        input.menuConfirm = menuEv.menuConfirm;
        input.menuBack = menuEv.menuBack;

        const auto* curPlayer = game.player();
        bool shopEsc = curPlayer && curPlayer->shopOpen && kb[SDL_SCANCODE_ESCAPE];
        input.shopToggle = (game.phase() == ln::GamePhase::Playing) &&
                           ((shopBtn && !prevShopToggle) || shopEsc);
        prevShopToggle = shopBtn;

        if (curPlayer && curPlayer->boonDraftOpen) {
            bool leftBtn = kb[SDL_SCANCODE_LEFT] || dpadLeft;
            bool rightBtn = kb[SDL_SCANCODE_RIGHT] || dpadRight;
            if (leftBtn && !prevBoonLeft) input.boonCycle = -1;
            else if (rightBtn && !prevBoonRight) input.boonCycle = 1;
            prevBoonLeft = leftBtn;
            prevBoonRight = rightBtn;

            bool confirmBtn = input.attack || kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_SPACE];
            input.boonConfirm = confirmBtn && !prevBoonConfirm;
            prevBoonConfirm = confirmBtn;

            input.attack = false;
            input.buy1 = false;
            input.buy2 = false;
            input.buy3 = false;
            input.shopToggle = false;
            input.tp = false;
            input.scoreboardToggle = false;
            prevItem1 = item1Btn;
            prevItem2 = item2Btn;
            prevShopLeft = false;
            prevShopRight = false;
            prevShopBuy = false;
            prevTpLeft = false;
            prevTpRight = false;
            prevAttack = false;
            prevBuyback = false;
        } else if (curPlayer && curPlayer->shopOpen) {
            bool leftBtn = kb[SDL_SCANCODE_LEFT] || dpadLeft;
            bool rightBtn = kb[SDL_SCANCODE_RIGHT] || dpadRight;
            if (leftBtn && !prevShopLeft) input.shopCycle = -1;
            else if (rightBtn && !prevShopRight) input.shopCycle = 1;
            prevShopLeft = leftBtn;
            prevShopRight = rightBtn;

            bool buyBtn = input.attack || kb[SDL_SCANCODE_RETURN];
            input.shopBuy = buyBtn && !prevShopBuy;
            prevShopBuy = buyBtn;
            input.attack = false;
            prevItem1 = item1Btn;
            prevItem2 = item2Btn;
            prevTpLeft = false;
            prevTpRight = false;
            prevBoonLeft = false;
            prevBoonRight = false;
            prevBoonConfirm = false;
            prevAttack = false;
            prevBuyback = false;
        } else if (curPlayer && curPlayer->tpSelecting) {
            bool leftBtn = kb[SDL_SCANCODE_LEFT] || dpadLeft;
            bool rightBtn = kb[SDL_SCANCODE_RIGHT] || dpadRight;
            if (leftBtn && !prevTpLeft) input.tpCycle = -1;
            else if (rightBtn && !prevTpRight) input.tpCycle = 1;
            prevTpLeft = leftBtn;
            prevTpRight = rightBtn;
            bool rawAtk = input.attack;
            input.attack = rawAtk && !prevAttack;
            prevAttack = rawAtk;
            prevShopLeft = false;
            prevShopRight = false;
            prevShopBuy = false;
            prevItem1 = item1Btn;
            prevItem2 = item2Btn;
            prevBuyback = false;
        } else {
            prevTpLeft = false;
            prevTpRight = false;
            prevBoonLeft = false;
            prevBoonRight = false;
            prevBoonConfirm = false;
            prevShopLeft = false;
            prevShopRight = false;
            prevShopBuy = false;
            prevAttack = input.attack;

            if (curPlayer && !curPlayer->alive) {
                bool bbBtn = input.attack || kb[SDL_SCANCODE_RETURN];
                input.buyback = bbBtn && !prevBuyback;
                prevBuyback = bbBtn;
                prevItem1 = item1Btn;
                prevItem2 = item2Btn;
            } else {
                prevBuyback = false;
                input.useItem1 = item1Btn && !prevItem1;
                input.useItem2 = item2Btn && !prevItem2;
                prevItem1 = item1Btn;
                prevItem2 = item2Btn;
            }
        }

        game.update(dt, input);
        audio.setSettings(game.audioSettings());
        audio.setInMatch(game.phase() == ln::GamePhase::Playing && !game.pauseOpen());
        for (ln::SoundEvent sev : game.consumeSounds()) {
            audio.play(sev);
        }
        if (pad) {
            ln::RumbleRequest rumble = game.consumeRumble();
            if (rumble.durationMs > 0) {
                Uint16 low = static_cast<Uint16>(std::clamp(rumble.lowFreq, 0.0f, 1.0f) * 65535.0f);
                Uint16 high = static_cast<Uint16>(std::clamp(rumble.highFreq, 0.0f, 1.0f) * 65535.0f);
                SDL_GameControllerRumble(pad, low, high, rumble.durationMs);
            }
        }
        renderer.render(game, winW, winH);
    }

    audio.shutdown();
    if (pad) SDL_GameControllerClose(pad);
    SDL_DestroyRenderer(sdl);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
