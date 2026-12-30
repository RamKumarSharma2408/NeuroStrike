# NeuroStrike (ESD project)
2D top-down stealth + arcade combat + puzzle game. Full spec: docs/report.pdf. Plan: docs/PLAN.md.

## Stack (do not change without asking)
- C++17, with collision and line-of-sight routines in C (.c files, extern "C" headers)
- SDL2, SDL2_image, SDL2_ttf, SDL2_mixer (SDL2, NOT SDL3)
- CMake + Ninja, MSYS2 UCRT64 GCC; must stay portable to Linux
- nlohmann/json for levels, puzzle data and saves

## Layout
src/{core,world,ai,combat,puzzle,ui,persistence}, tests/, assets/, data/

## Design decisions
- GameStateManager states: Explore, Combat, TacticalPause, UpgradePuzzle. One drives at a time.
- Alert FSM: Idle -> Suspicious -> Alert -> Combat. Player in a vision cone for more than 1.5 s escalates. Alert decays when the player evades.
- Puzzles freeze the world. Mission puzzle timeout triggers the alarm and Combat.
- Vision cones use raycasting; guards cannot see through walls.
- Collision checks X and Y separately (wall sliding).
- Patrol/chase pathfinding: A* on the tile grid.
- Save file stores level, upgrades and used question IDs (no repeated questions).
- Levels and puzzles are data-driven (JSON).

## Working rules
- Do ONE milestone from docs/PLAN.md at a time, then stop and report.
- Before coding, show a short plan and wait for approval.
- The build must compile with no errors and tests must pass before a milestone is done.
- Use placeholder shapes until milestone 7. Only original or CC0 assets; record sources in assets/CREDITS.md.
- No multiplayer, networking or 3D.
- After each milestone, explain the new code in simple language (the team must defend it in a viva).
- After each milestone, once I have tested and approved it, run git pull --rebase, commit with a clear message and push to origin main.
