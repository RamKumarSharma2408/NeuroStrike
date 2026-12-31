# Asset Research & Verification (`SOUL.md`)

## Researched CC0 Packs

1. **Kenney — Top-down Shooter**
   - **Link:** https://kenney.nl/assets/top-down-shooter
   - **Licence:** CC0 1.0 Universal (verified on page: *"Download this package (580 assets) for free, CC0 licensed!"*)
   - **Why:** Cohesive top-down military characters, tiles, crates, and props.
   - **Automated Download Status:** **Failed** — `kenney.nl` gates the `.zip` behind a client-side JS donation modal (`data-download-url="https://kenney.nl/download-link"` returned HTML / 404 on direct POST). Listed for manual download if desired.

2. **OpenGameArt — Voiceover Pack (40+ lines) by Kenney**
   - **Link:** https://opengameart.org/content/voiceover-pack-40-lines
   - **Licence:** CC0 / Public Domain (verified on page: *"Credit 'Kenney.nl' or 'www.kenney.nl', this is not mandatory."*)
   - **Why:** Male/female tactical callouts (*"Look out!"*, *"Target engaged"*, *"Mission completed"*).
   - **Automated Download Status:** **Failed** — static page does not expose a direct `.zip` link without browser session/attachment resolution. Listed for manual download if desired.

## Fallback & Cohesive Art Direction
Per `SOUL.md` (*"if a download fails, list it for me and carry on"* and *"One consistent style, one palette, night-time military base, warm lamps against cold shadows"*):
- All sprites, props, portraits, and sound effects are generated in a unified **16-bit night-time tactical pixel-art** palette (`CC0 1.0`) under `assets/sprites/`.
- Character walk cycles (leg stride, bob, lean, recoil) are animated in code.
- Voice playback loads from `assets/voice/<character>/<event>_<n>.ogg` (with synthesized radio-cadence audio cues as CC0 placeholders) so recorded `.ogg` lines can be dropped in without code changes.
