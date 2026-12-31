# NeuroStrike: Operation Blackout (v2)

A 2D top-down stealth, arcade combat, and puzzle game built in C++17 and C11 with SDL2.

## Features
- **Stealth & Core Feel:** Smooth damped camera, player acceleration/knockback, particle effects, shadow zones (`tile == 2`) that halve detection range, **Sneak (`Shift`) / Walk / Sprint (`Ctrl`)**, **Silent Takedown (`F`)**, and **Throwable Decoy (`Q` / Right-Click)**.
- **AI & Hazards:** Patrol, Heavy, Sniper, Drone, and Shielded Boss enemies using A\* pathfinding, Amanatides–Woo DDA raycast vision cones, search/investigate behavior, Security Cameras, and pulsing Laser Grids.
- **3 Weapons:** Silenced Pistol (`1`), Rifle (`2`), and Shotgun (`3`) with wall-blocked projectiles and hit/muzzle flashes.
- **6 Mission Minigames & 3 Upgrade Puzzles:** Wire Match, Circuit Reroute, Pattern Sync, Keypad Memory, Frequency Tuning, Bomb Defuse; plus Arithmetic, Caesar Cipher, and Logic-Grid upgrade challenges with non-repeating question IDs.
- **5 Missions & Campaign Flow:** *Perimeter*, *Barracks*, *Server Block*, *Armoury*, and *Command Core* with story briefings, Mission Rank (`S/A/B/C`), 3 Save Slots, Difficulty Modes (`Recruit`, `Operative`, `Ghost`), Fullscreen (`F11`), and SFX/Music volume settings.

## Controls
- **Move:** `W` `A` `S` `D` or Arrow Keys (`Shift` = Sneak, `Ctrl` = Sprint)
- **Aim & Shoot:** Mouse cursor + Left Click
- **Throw Decoy:** `Q` or Right Click
- **Silent Takedown (behind unaware guard):** `F`
- **Switch Weapon:** `1` (Silenced Pistol), `2` (Rifle), `3` (Shotgun)
- **Hack / Upgrade:** `E` near Door, Terminal, Alarm Panel, or Upgrade Station
- **Pause Menu / Pause Puzzle (preserves timer):** `Esc`
- **Fullscreen Toggle:** `F11`
- **Debug Overlay (A\* paths & sound radius):** `F1`
- **Developer Screenshot Capture:** `./build/neurostrike.exe --screenshots <dir>`

## Build, Test & Release

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/neurostrike
```

For a standalone Windows build without MSYS2, build `build-release` (`-DCMAKE_BUILD_TYPE=Release`) and run `dist/neurostrike.exe`.

## Team Members
- Ram Kumar Sharma
- *(Add additional team members here)*
