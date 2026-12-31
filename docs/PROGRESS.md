# NeuroStrike: Operation Blackout (v2) — Progress Tracker

## Phase 1: Core Feel & Stealth Depth (Priority 1) — DONE
- [x] Smooth camera lerping (`Camera::followSmooth`)
- [x] Player acceleration/friction, knockback, and particle system
- [x] Darkness overlay, shadow zones (`tile == 2`) reducing detection, and flashlight/vision cones
- [x] Sneak (`Shift`), Walk, Sprint (`L-Ctrl`), Silent Takedown (`F` from behind), Throwable Decoy (`Right-Click` / `Q`)
- [x] Guard search/investigate timer before returning to patrol
- [x] Minimap, Objective Arrow, and Detection Indicator on HUD
- [x] Developer `--screenshots <dir>` flag for automated visual inspection

## Phase 2: Content Expansion (Priority 2) — IN PROGRESS
- [ ] 5 Missions (`level1.json` .. `level5.json`): Perimeter, Barracks, Server Block, Armoury, Command Core
- [ ] Mission story briefings ("Cipher" narrative)
- [ ] Security Cameras & Laser Grids
- [ ] Guard archetypes: Patrol, Heavy, Sniper, Drone, and Final Boss (puzzle-shield mechanic)
- [ ] 3 Weapons: Silenced Pistol, Rifle, Shotgun (`1/2/3`) — *implemented in CombatSystem; integrating into levels*
- [ ] 6 Mission Minigames: WireMatch, CircuitReroute, PatternSync, KeypadMemory, FrequencyTuning, BombDefuse
- [ ] Automated level reachability tests (all objectives & exit reachable from spawn)

## Phase 3: Polish, Settings & Docs (Priority 3)
- [ ] Animated sprite effects, menu art, alert-reactive music
- [ ] Settings menu (Volume, Fullscreen, Key Rebinding), Difficulty modes, 3 Save Slots
- [ ] Mission Rank (`S/A/B/C`) and Achievements
- [ ] Screenshot capture & visual inspection pass
- [ ] Standalone `dist/` Release build verification
- [ ] Update `README.md`, `docs/VIVA_NOTES.md`, `docs/REPORT_CHANGES.md`, `assets/CREDITS.md`
