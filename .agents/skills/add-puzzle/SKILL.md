---
name: add-puzzle
description: Use when adding or changing a mission minigame or upgrade puzzle.
---
1. Implement the common Puzzle interface: start(difficulty), handleEvent, update(dt), render, status().
2. Keep answer checking separate from rendering.
3. Put questions and timer limits in data/puzzles/*.json.
4. Every puzzle must be solvable; generated ones need a test proving it.
5. Add tests for win, lose and timeout.
6. Show on-screen instructions a first-time player understands.
