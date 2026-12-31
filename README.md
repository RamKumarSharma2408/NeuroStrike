# NeuroStrike (ESD Project)

A 2D top-down stealth, arcade combat, and puzzle game built in C++17 and C11 with SDL2.

## Features
- **Top-Down Stealth AI:** Patrol routes from JSON, 4-directional A\* pathfinding, Amanatides–Woo DDA raycast vision cones blocked by walls, sound radius detection, and an `Idle -> Suspicious -> Alert -> Combat` Finite State Machine.
- **Arcade Combat:** Mouse-aimed shooting, wall-blocked projectiles, guard return fire, reinforcement waves, health/ammo pickups, hit flashes, muzzle flash, and screen shake.
- **Tactical-Pause Mission Puzzles:** Wire Matching, Circuit Reroute (`4x4` BFS pipe grid), and Timed Pattern Sync minigames tied to locked doors, terminals, and alarm panels.
- **Upgrade Stations & Persistence:** Arithmetic, Caesar Cipher, and Logic-Grid puzzles unlocking permanent stat upgrades (`Max Health`, `Ammo Capacity`, `Fire Rate`) saved to `data/saves/save.json` with non-repeating question IDs.
- **Campaign & Menus:** Main Menu (`New Game`, `Continue`, `Quit`), Pause Menu with SFX/Music volume settings, HUD (Alert, Health, Ammo, Objective, Level), and 2 complete levels (`Outpost Alpha` and `Blackout Citadel`).

## Controls
- **Move:** `W` `A` `S` `D` or Arrow Keys
- **Aim & Shoot:** Mouse cursor + Left Click
- **Hack / Upgrade:** `E` near a Door, Terminal, Alarm Panel, or Upgrade Station
- **Pause Menu / Exit Puzzle (preserves timer):** `Esc`
- **Restart (when eliminated):** `R`
- **Debug Overlay (A\* paths & sound radius):** `F1`

## Prerequisites

### Windows (MSYS2 UCRT64)
1. Install [MSYS2](https://www.msys2.org/) (default path `C:\msys64`).
2. Open **MSYS2 UCRT64** terminal and install the toolchain and libraries:
   ```bash
   pacman -S --needed --noconfirm \
     mingw-w64-ucrt-x86_64-gcc \
     mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja \
     mingw-w64-ucrt-x86_64-SDL2 \
     mingw-w64-ucrt-x86_64-SDL2_image \
     mingw-w64-ucrt-x86_64-SDL2_ttf \
     mingw-w64-ucrt-x86_64-SDL2_mixer \
     mingw-w64-ucrt-x86_64-nlohmann-json
   ```

### Linux (Ubuntu / Debian)
```bash
sudo apt update && sudo apt install -y \
  build-essential cmake ninja-build \
  libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev \
  nlohmann-json3-dev
```

## Build, Test & Run

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/neurostrike
```

### Standalone Windows Release (`dist/`)
A self-contained release build with all required DLLs, `assets/`, and `data/` can be generated in `dist/` so `dist/neurostrike.exe` runs on any Windows PC without MSYS2 installed.

## Team Members
- Ram Kumar Sharma
- *(Add additional team members here)*
