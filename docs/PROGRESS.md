# NeuroStrike: Operation Blackout (v2) — Progress Tracker

## Phase 1: Core Feel & Stealth Depth (Priority 1) — DONE
- [x] Smooth camera lerping (`Camera::followSmooth`)
- [x] Player acceleration/friction, knockback, and particle system
- [x] Darkness overlay, shadow zones (`tile == 2`) reducing detection, and flashlight/vision cones
- [x] Sneak (`Shift`), Walk, Sprint (`L-Ctrl`), Silent Takedown (`F` from behind), Throwable Decoy (`Right-Click` / `Q`)
- [x] Guard search/investigate timer before returning to patrol
- [x] Minimap, Objective Arrow, and Detection Indicator on HUD
- [x] Developer `--screenshots <dir>` flag for automated visual inspection

## Phase 2: Content Expansion (Priority 2) — DONE
- [x] 5 Missions (`level1.json` .. `level5.json`): Perimeter, Barracks, Server Block, Armoury, Command Core
- [x] Mission story briefings ("Cipher" narrative)
- [x] Security Cameras & Laser Grids
- [x] Guard archetypes: Patrol, Heavy, Sniper, Drone, and Final Boss (puzzle-shield mechanic)
- [x] 3 Weapons: Silenced Pistol, Rifle, Shotgun (`1/2/3`)
- [x] 6 Mission Minigames: WireMatch, CircuitReroute, PatternSync, KeypadMemory, FrequencyTuning, BombDefuse
- [x] Automated level reachability tests (all objectives & exit reachable from spawn)

## Phase 3: Polish, Settings & Docs (Priority 3) — DONE
- [x] Menu art, adaptive combat/stealth music volume, sound effects
- [x] Settings menu (SFX/Music Volume, Fullscreen `F11`), Difficulty modes, 3 Save Slots
- [x] Mission Rank (`S/A/B/C`) and Achievements
- [x] Screenshot capture & visual inspection pass (`menu.bmp`, `level1.bmp`..`level5.bmp`)
- [x] Standalone `dist/` Release build verification
- [x] Update `README.md`, `docs/VIVA_NOTES.md`, `docs/REPORT_CHANGES.md`, `assets/CREDITS.md`
