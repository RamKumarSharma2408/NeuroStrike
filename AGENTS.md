# NeuroStrike: Operation Blackout (autonomous build)
Spec: docs/report.pdf (baseline) and docs/GAME_DESIGN.md (target; wins on conflict).

## Stack
C++17 plus C for collision/line of sight, SDL2 (+image, ttf, mixer), CMake + Ninja, MSYS2 UCRT64, nlohmann/json. Single player, 2D, offline.

## Autonomy
- Do not ask for approval or wait. Make reasonable decisions and log them in docs/DECISIONS.md.
- Track progress in docs/PROGRESS.md so a new session can resume.
- Improve the existing code; do not restart from scratch.

## Limits
- Work only inside this project folder. Never delete or change files outside it.
- Installs allowed: only MSYS2 packages this project needs. No piping downloaded scripts into a shell.
- Git: work on branch v2 only. Never force push, rewrite history or touch main. No secrets in commits.
- Only original or CC0 assets, recorded in assets/CREDITS.md. No copied characters, art or music.

## Quality bar
- After each phase: build, run tests, fix failures, run the game, commit, push v2.
- Never delete or weaken a test to make it pass.
- Claim something works only if you checked it; list what only a human can check.
- Game logic stays testable without SDL. Keep code readable and commented for a student viva.
