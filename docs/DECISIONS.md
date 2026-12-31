# Autonomous Design Decisions (v2)

1. **Tile Grid Values (`0`, `1`, `2`):**
   - `0` = normal walkable floor
   - `1` = solid wall (blocks movement, projectiles, and line of sight)
   - `2` = shadow/cover floor (walkable, halves guard vision detection range against the player)
   - Keeping `ns_is_tile_solid` returning `1` only for `!= 0 && != 2` (i.e. `== 1`) keeps collision, A\*, and raycast C routines fast and backwards-compatible.
2. **Sneak / Walk / Sprint / Takedown / Decoy:**
   - `Left Shift` = Sneak (55% speed, 35 px noise)
   - Default = Walk (100% speed, 155 px noise)
   - `Left Ctrl` = Sprint (140% speed, 260 px noise)
   - `F` = Silent Takedown when behind an unaware/non-Combat guard within `1.3 * tileSize`
   - `Right Click` or `Q` = Throw Decoy pebble toward mouse cursor; emits a `280 px` noise pulse on landing so guards investigate and search.
3. **Developer Screenshot Flag (`--screenshots <dir>`):**
   - Renders Main Menu and each configured level cleanly to `.bmp` files in `<dir>` using `SDL_RenderReadPixels` + `SDL_SaveBMP` (no external image-encoding dependency needed; `.bmp` is directly inspectable via `read_file` or converted to PNG).
4. **Boss Puzzle-Shield Mechanic (Level 5):**
   - The Command Core Boss starts with an active energy shield (`shielded = true`) that deflects bullets. Dealing shield-breaker damage or pressing `E` near a Shield Terminal / hitting the Boss's shield threshold triggers a quick tactical puzzle; solving it drops the shield so the Boss can be defeated.
5. **Gate 0 Root Cause (Why Visuals Looked Like Circles/Blocks):**
   - The Kenney overhaul packs (`topdown`, `smokeparticleassets`, `kenney_*`) were inside `files/neurostrike_overhaul_pack.zip` and had not been extracted into `assets/`, while `AssetManager` silently fell back to programmatic circles/rectangles when textures were missing.
   - Fix: Extracted all Kenney CC0 packs into `assets/`, removed silent shape fallbacks, and made missing textures log a clear `ERROR:` to `stderr` and render bright magenta (`#FF00FF`) so missing assets are never hidden.
