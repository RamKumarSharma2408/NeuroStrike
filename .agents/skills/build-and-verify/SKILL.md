---
name: build-and-verify
description: Use before declaring any task or milestone complete.
---
1. cmake -S . -B build -G Ninja
2. cmake --build build
3. ctest --test-dir build --output-on-failure
4. Fix all errors and new warnings.
5. Run the game and list what the human should test by hand.
