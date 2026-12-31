# Differences from the Baseline Project Report (`docs/report.pdf`)

While NeuroStrike: Operation Blackout preserves all core architecture and academic requirements from `docs/report.pdf`, the `v2` autonomous build expands the scope in several areas:

1. **5 Missions Instead of 2–3:**
   - Expanded from 2 prototype levels to 5 distinct missions (*Perimeter*, *Barracks*, *Server Block*, *Armoury*, *Command Core*), with narrative briefings between missions.
2. **6 Mission Minigames Instead of 3:**
   - Added **Keypad Memory**, **Frequency Tuning**, and **Bomb Defuse** alongside **Wire Matching**, **Circuit Reroute**, and **Timed Pattern Sync**.
3. **Stealth & Feel Enhancements:**
   - Added **shadow zones** (`tile == 2` halving guard/camera detection range), **Sneak / Walk / Sprint** stances with distinct noise radii, **Silent Takedowns (`F`)** from behind, **Throwable Decoys (`Q` / Right-Click)**, smooth camera damping, acceleration, knockback, and particles.
4. **Enemy Archetypes, Hazards & Weapons:**
   - Added **Heavy**, **Sniper**, **Drone**, and **Shielded Boss** archetypes (Boss shield is disabled by hacking the Shield Terminal), plus **Security Cameras** and **Laser Grids**.
   - Added **3 selectable weapons** (`1` Silenced Pistol, `2` Rifle, `3` Shotgun).
5. **UI, Progression & Polish:**
   - Added a **Minimap**, **Objective Arrow**, **3 Save Slots**, **Difficulty Modes** (`Recruit`, `Operative`, `Ghost`), **Mission Rank (`S/A/B/C`)**, **Fullscreen toggle (`F11`)**, and a `--screenshots` developer verification flag.
   - Used a portable 5x7 rectangle `BitmapFont` for crisp, asset-independent text rendering alongside `SDL_image` PNG sprites and `SDL_mixer` WAV audio.
