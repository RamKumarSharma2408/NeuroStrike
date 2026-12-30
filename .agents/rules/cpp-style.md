---
trigger: glob
globs: "**/*.{c,cpp,h,hpp}"
---
- Small classes, one responsibility each; headers in the same module folder.
- RAII for SDL resources; no raw new/delete.
- Frame-rate independent movement using delta time; target 60 FPS.
- Keep game logic (FSM, collision, puzzle checks) free of SDL so it can be unit tested.
- Comment the why of each algorithm (A*, raycast, FSM).
