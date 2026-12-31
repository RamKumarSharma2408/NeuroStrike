# Soul pass: make the world feel alive

## Art direction
One consistent style, one palette, night-time military base, warm lamps against cold shadows. Never mix pixel art with smooth vector art.
Research first: compare asset packs and write docs/ASSET_RESEARCH.md with link, licence and why. Start with:
- https://kenney.nl/assets/top-down-shooter (CC0: characters, tiles, furniture)
- https://opengameart.org/content/voiceover-pack-40-lines (CC0: announcer lines)
- https://opengameart.org (CC0 animated top-down characters and effects)
Verify each licence on its own page. Where walk cycles are missing, animate in code (leg/arm layers, bob, lean, recoil).

## Characters
- Cipher (hero), a handler on the radio with dry humour, 4 guards with names and habits, one rival villain
- Portraits and typed dialogue; short intro and ending scenes
- Idle life: guards chat, smoke, stretch, yawn, check radios, react to lights going out and bodies

## World
- Props with purpose: crates, vehicles, desks, beds, barrels, fences; cover, destructibles, explosive barrels
- Each mission has its own look and landmark; no empty rectangular rooms
- Background and atmosphere: rain, fog, searchlights, flickering lamps, steam, dust, rats and birds
- Footprints, shell casings, broken glass that makes noise

## Sound
- Ambient loop per area, positional sound, footsteps by surface, music layers that follow the alert level
- At least 60 guard and handler lines, always subtitled, no line repeated back to back
- Voices load from assets/voice/<character>/<event>_<n>.ogg so recordings can be swapped in
- Placeholder voices: offline TTS only if that voice's own licence allows it; record it in CREDITS.md

## Avoiding a generic feel
Specific writing, not "You will never escape". Each character talks differently. Prefer a few detailed, hand-placed scenes over repeated filler.
