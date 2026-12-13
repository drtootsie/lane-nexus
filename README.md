# Lane Nexus — 3-Lane MOBA (C++20 + SDL2)

A native, 60 FPS, controller-first 3-lane MOBA built in C++20 + SDL2 with zero external asset dependencies.

## Features
- **Full 3-Lane Map (Top / Mid / Bot + River + Jungle Camps):** Outer & Inner Turrets, Inhibitors, and Nexus for Blue & Red teams.
- **3v3 AI + Player:** Pick your champion and lane; allied & enemy AI champions lane, trade, last-hit, and push alongside minion waves.
- **3 Playable Archetypes:**
  - **Vanguard (Bruiser):** Dash Strike (`Q`), Iron Aegis (`W`), Whirlwind Cleave (`E`), Judgment Slam (`R`)
  - **Arcanist (Mage):** Arcane Orb (`Q`), Astral Bind (`W`), Nova Zone (`E`), Final Spark (`R`)
  - **Ranger (Marksman):** Piercing Bolt (`Q`), Blink Step (`W`), Volley (`E`), Trueshot Barrage (`R`)
- **Controller + Keyboard/Mouse:** Full Xbox One / Switch Pro Controller support via `SDL_GameController`, plus `WASD` + Mouse fallback.

## Build (Linux)
```bash
sudo apt-get install -y cmake pkg-config libsdl2-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/lane_nexus
```

## Controls
| Action | Xbox Controller | Keyboard / Mouse |
|---|---|---|
| Move | Left Stick | `W A S D` |
| Aim | Right Stick | Mouse Cursor |
| Auto-Attack | `RT` or `A` | Left Click or `Space` |
| Abilities (Q/W/E/R kit) | `X` / `Y` / `B` / `LB` | `Q` / `E` / `R` / `F` |
| Recall to Base | `D-Pad Down` | `T` |
| Buy Upgrade (150g–300g) | `D-Pad Left / Up / Right` | `1` / `2` / `3` |
| Fullscreen | `Back / View` | `F11` |
