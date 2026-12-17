# Lane Nexus — LoL & Dota 2 Feature Roadmap

A living backlog of League of Legends and Dota 2 mechanics to implement incrementally in small, playable bolts.

## Implemented
- [x] **3-Lane Map (Top / Mid / Bot)** with River, Jungle walls, and 6 Stealth Brushes
- [x] **Outer / Inner Towers, Inhibitors, and Nexus** with LoL-style tower aggro
- [x] **6 Champions** (`Vanguard`, `Arcanist`, `Ranger`, `Shadow`, `Titan`, `Frost`)
- [x] **3v3 Solo vs AI** (allied AI covers the other 2 lanes)
- [x] **Timed Jungle Buffs** (`Sentinel` Blue, `Bramble` Red, `Drake` Team, `Herald` Siege)
- [x] **Brush Stealth** (hides from enemy AI until proximity/tower reveal)
- [x] **Leveling (1–18)** + Last-Hit Gold + Quick-Buy AD/AP/HP Upgrades

## Next Up (In Progress / Planned)

### League of Legends Mechanics
- [x] **Inhibitor Super Minions:** Destroying an enemy Inhibitor spawns oversized, high-HP/damage Super Minions in that lane.
- [x] **Summoner Spells (`Flash` + `Heal`/`Smite`):** Dedicated blink-flash (`RB` / `Shift`) & context-sensitive Heal/Smite (`LT` / `C`).
- [x] **Fog of War:** Dim unexplored/unseen areas outside allied vision (champions, minions, towers, wards).
- [x] **Stealth Wards (`4` / `Select`):** Place temporary vision wards in brushes or river pits.
- [x] **Baron Nashor (Late-Game Boss):** Spawns at 10:00 in Herald pit; empowers nearby allied minions.
- [x] **AI Jungler Role:** Dedicated roaming jungler that clears camps and ganks overextended lanes.

### Dota 2 Mechanics
- [x] **River Power Runes:** Periodic runes (`Double Damage`, `Haste`, `Regen`) spawning in top/bot river every 45s.
- [x] **Creep Denying:** Attack your own low-HP (<50%) minions to deny enemy gold & halve XP.
- [ ] **Town Portal Scroll (`TP`):** Channel to teleport directly to any allied Tower.
- [ ] **Active Items / 6-Slot Shop:** Blink Dagger, BKB (spell-immunity shield), Lifesteal, Crit, and Boots.
- [ ] **Buyback:** Spend gold while dead to respawn immediately (with cooldown).
- [x] **Achievements & Meta-Progression:** Persistent unlockable achievements (`First Blood`, `Tower Breaker`, `Jungle King`, `Rune Hunter`, `Nexus Slayer`), Summoner Level XP, and cross-match career metrics (`W-L`, `K/D`, `CS`, `Towers`, `Epics`) saved via `SDL_GetPrefPath` with in-game toast popups.

### Progression, Polish & Player-DNA Mechanics
- [ ] **Summoner Level Perks & Champion Mastery:** Milestone starter perks at Summoner Levels 3/5/10 + per-champion win/kill mastery saved in `career.txt`.
- [ ] **Match Scoreboard (`Start` / `Tab`):** Live 4v4 K/D/A, CS, and Gold modal overlay.
- [ ] **Hades-Style Level-Up Boons (Lvl 6 / 11 / 16):** 1-of-3 gamepad augment draft (*Chain Lightning AA*, *Vampiric Abilities*, *Cooldown Dash*).
- [ ] **Nemesis Rival System (*Shadow of War*):** An enemy AI who kills you becomes a crowned Nemesis with a bonus gold bounty until avenged.
- [ ] **Multi-Kill & MVP Callouts (*Overwatch* / *Smash*):** *DOUBLE KILL!*, *TRIPLE KILL!*, *RAMPAGE!* announcer banners + end-of-match MVP stat line.
