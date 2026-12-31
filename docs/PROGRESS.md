# NeuroStrike: Operation Blackout (v2) — Progress Tracker

## Phase 1: Core Feel & Stealth Depth (Priority 1) — DONE
- [x] Smooth camera lerping, acceleration/friction, knockback, particles
- [x] Darkness vignette, shadow zones (`tile == 2`), flashlight/vision cones
- [x] Sneak (`Shift`), Walk, Sprint (`L-Ctrl`), Silent Takedown (`F`), Throwable Decoy (`Q` / RMB)
- [x] Minimap, Objective Arrow, Detection Indicator, `--screenshots` flag

## Phase 2: Content Expansion (Priority 2) — DONE
- [x] 5 Missions (`level1.json` .. `level5.json`), briefings, Security Cameras & Laser Grids
- [x] Guard archetypes: Patrol, Heavy, Sniper, Drone, Shielded Boss
- [x] 3 Weapons (`1/2/3`), 6 Mission Minigames, 3 Upgrade Puzzles, BFS Reachability tests

## Phase 3: Polish, Settings & Docs (Priority 3) — DONE
- [x] Menu art, adaptive music volume, 3 Save Slots, Difficulty Modes, Fullscreen (`F11`), Rank (`S/A/B/C`)
- [x] Standalone `dist/` Release build, `README.md`, `docs/VIVA_NOTES.md`, `docs/REPORT_CHANGES.md`

## Phase 4: Soul Pass (`SOUL.md`) — DONE
- [x] Visual critique (`docs/CRITIQUE.md`) & Asset research (`docs/ASSET_RESEARCH.md`)
- [x] Cohesive 16-bit night-time pixel-art props (`crate`, `barrel`, `explosive_barrel`, `desk`, `bed`, `vehicle`, `glass`, `lamp`) & portraits (`cipher`, `vex`, `guard`, `kaelen`)
- [x] Warm radial flickering lamps against cold shadows, rain/dust weather, footprints, shell casings, critters
- [x] Code-driven walk bob & firing recoil, named guards with idle habits, 62 subtitled dialogue lines (`data/dialogue/lines.json`) + `assets/voice/<character>/<event>_<n>.ogg` loader
- [x] Before/after screenshot comparison & refinement (radial lamp glow + dialogue reveal)


## Overhaul Gates (Hunter Assassin Spirit)
- [x] Gate 0: Root cause in `docs/DECISIONS.md`, magenta missing-asset fallback + `ERROR:` logging, assets copied next to executable, `BUILD V2.2 - OVERHAUL` on main menu, Kenney Hitman & Soldier sprites verified in `docs/shots/level1.bmp`
- [x] Gate 1: Layered renderer, camera zoom/look-ahead, drop shadows, render-target night darkness lightmap with additive lights, soft wall-clipped flashlight cones, canopy fade
- [x] Gate 2: Hand-designed layered JSON maps (Level 1 first, then Levels 2-5), full-map screenshots + reachability tests
- [x] Gate 3: Code-driven character animations (striding legs, bob/sway, turning, recoil, reload, slash arc, lunge, hit flash, death fall + stain, footprints, guard chat/`?`/`!`, tracers/casings/sparks) + 8-frame strips
- [x] Gate 4: Hunter Assassin feel (click/tap A* move + WASD, close auto takedown, shoot delay, health bars, gems/coins, skins/knives, stars, quick restart, traps, bushes, noise, barrels, puzzle doors)
- [x] Gate 5: Surface footsteps, positional SFX, ambient night loop, voice lines + subtitles, UI SFX, hit-stop, smoke particles, intro fly-over, animated victory stars, volume controls
- [x] Gate 6: `--screenshot` & `--autoplay` 3+ visual polish rounds vs `docs/target_look.png`, 60 FPS with 30 guards (512 FPS Release / 455 FPS dist), all 6/6 tests passing, standalone `dist/` build
