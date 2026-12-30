# NeuroStrike (ESD Project)

A 2D top-down stealth, arcade combat, and puzzle game built in C++17 and C11 with SDL2.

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

## Build & Run

From the project root (in MSYS2 UCRT64 on Windows, or your shell on Linux):

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

Run unit tests:
```bash
ctest --test-dir build --output-on-failure
```

Run the game:
```bash
./build/neurostrike
```

## Controls (Milestone 4)
- **Move:** `W` `A` `S` `D` or Arrow Keys
- **Aim & Shoot:** Mouse cursor + Left Click
- **Interact / Hack (Doors, Terminals, Alarm Panels):** `E`
- **Pause Puzzle (preserves timer):** `Esc`
- **Restart (when eliminated):** `R`
- **Debug Overlay (A* paths & sound radius):** `F1`
- **Quit:** `Esc` or close window
