# NeuroStrike — Viva & Architecture Notes

This document explains each module and core algorithm in simple, clear terms for project evaluation.

---

## 1. System Architecture Overview

NeuroStrike separates **pure game logic** (no SDL dependency, unit-tested headlessly via CTest) from **rendering/input** (`SDL2`):
- **Core (`src/core/`):** Game loop (`Game`), `GameStateManager`, `Camera`, `AssetManager`, and RAII `SdlDeleters`.
- **World (`src/world/`):** `collision.c` (C11) and `TileMap` (JSON level loader).
- **Stealth AI (`src/ai/`):** `los.c` (C11 raycasting), `Pathfinder` (A\*), `AlertFSM`, and `Guard`.
- **Combat (`src/combat/`):** `CombatSystem` (projectiles, damage, pickups, reinforcement waves, upgrades).
- **Puzzles (`src/puzzle/`):** Common `Puzzle` interface + 3 mission minigames (`WireMatch`, `CircuitReroute`, `PatternSync`) + 3 upgrade puzzles (`Arithmetic`, `Cipher`, `LogicGrid`).
- **UI (`src/ui/`):** `PuzzleRenderer`, `MenuRenderer`, and `BitmapFont`.
- **Persistence (`src/persistence/`):** `SaveManager` (JSON save/load with safe fallback).

---

## 2. Key Algorithms Explained Simply

### A. Wall-Sliding Collision (`src/world/collision.c`)
- **Problem:** If a player moves diagonally `(dx, dy)` into a wall and we test both axes together, the player stops dead instead of sliding along the wall.
- **Solution:** `ns_move_with_wall_slide` moves and resolves **X first**, snapping flush to the wall edge if blocked, and then moves and resolves **Y** separately. That way, pressing `W + D` against a right-side wall still slides upward smoothly.
- **Why in C:** Placed in a `.c` file with an `extern "C"` header so low-level grid math stays fast, portable, and callable from both C and C++.

### B. Line-of-Sight & Vision Cones (`src/ai/los.c`)
- **Algorithm:** **Amanatides–Woo Grid DDA (Digital Differential Analyzer)** raycasting.
- **Why DDA instead of fixed pixel steps:** Fixed steps (e.g. every 4 px) can jump over thin tile corners. DDA calculates the exact distance (`t_max_x`, `t_max_y`) to the next horizontal and vertical tile boundary and steps cell-by-cell, guaranteeing no wall is ever skipped.
- **Vision Cone:** First checks distance (`<= range`) and angle (`|angle - facing| <= half_fov`), then calls `ns_has_line_of_sight`. For rendering, `ns_cast_vision_cone` casts 32 rays across the FOV and draws a semi-transparent triangle fan (`SDL_RenderGeometry`) clipped cleanly by walls.

### C. Guard Pathfinding (`src/ai/Pathfinder.cpp`)
- **Algorithm:** **4-directional A\* Search** on the tile grid using **Manhattan distance** (`|dx| + |dy|`) as the heuristic.
- **Why Manhattan & 4-way:** Guards move orthogonally between tile centers so they never clip corners of solid walls, and Manhattan distance is admissible (never overestimates) for 4-way movement, guaranteeing the shortest path.
- **Stuck Safeguard:** If a guard makes less than 4 px of progress for 0.75 s, `Guard` clears its cached path and triggers a fresh A\* search.

### D. Alert Finite State Machine (`src/ai/AlertFSM.cpp`)
- **States:** `Idle -> Suspicious -> Alert -> Combat`.
- **Transitions:**
  - Staying inside a guard's vision cone increases `alertLevel` (`0.0` to `1.0`) and `exposureTimer`; after **> 1.5 seconds** of sight, the guard escalates to `Combat`.
  - Hearing footsteps or gunshots (`soundRadius`) raises `alertLevel` up to `Alert` (investigating the noise) without jumping straight to `Combat`.
  - Evading out of sight and sound triggers a brief grace delay (`0.6 s`), after which `alertLevel` decays back down to `Idle`.

### E. GameStateManager (`src/core/GameStateManager.hpp`)
- Coordinates `Explore`, `Combat`, `TacticalPause` (mission puzzle), and `UpgradePuzzle` so **only one subsystem drives gameplay at a time**.
- Opening a mission puzzle freezes the world; pressing `Esc` pauses the puzzle while **preserving its remaining timer** so players cannot exploit `Esc` to reset the clock.

### F. Circuit Reroute Connectivity (`src/puzzle/CircuitReroutePuzzle.cpp`)
- **Algorithm:** **Breadth-First Search (BFS)** over a `4x4` grid of bitmask pipes (`North=1, East=2, South=4, West=8`).
- Each tile rotation shifts the bitmask 90° clockwise. BFS starts from the West input at `(0, 1)` and traverses only matching connected edges until it reaches the East output at `(3, 2)`.

### G. Persistence & Non-Repeating Questions (`src/persistence/SaveManager.cpp`)
- Stores `currentLevel`, `sfxVolume`, `musicVolume`, `unlockedUpgrades`, and `usedQuestionIds` in `data/saves/save.json`.
- Upgrade puzzles check `usedQuestionIds` before picking/generating a question so questions never repeat across retries or sessions.
- Missing or corrupted JSON files are caught safely and fall back to default `SaveData` without crashing.
