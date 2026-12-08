# Widescreen (16:9): known issues

The game was made for 4:3. In 16:9 (Settings > Video > Screen Size > Widescreen) the port shows more of each scene at
the sides and moves the interface to the screen edges. Nothing below stops the game or loses progress. Each one is a
visual difference that 4:3 (Standard) does not have, or has only at its very edge.

If you see one of these and want the picture exactly as the PlayStation 2 showed it, switch to Standard.

## Open

| Where | What you see | Why | Status |
|---|---|---|---|
| Sunset cutscene skies (e.g. the scene with "Huh, looks like there's something left.") | Lighter slanted areas at the left and right of the sky, with straight edges | The game's haze leaves anything farther than a fixed depth untouched (treated as background). This sky lies right at that depth, so part of it gets the haze and part does not. In 4:3 the line only cuts the bottom-left corner; 16:9 shows more of the sky's far side. Measured 2026-12-06: the sky's depth runs from 28k to 89k against the cut at 32k (0x8000). | The game's own haze rule, shown more by the wider view (not yet compared with PCSX2 in this scene); no fix planned |

## By design

| Where | What you see |
|---|---|
| Full-motion videos | Shown in 4:3 with black bars at the sides (the videos are 4:3) |
| Title screen | Its sky and ground are stretched sideways (picked over black wedges at the sides) |
| Field map and other placed 2D screens | Kept at their 4:3 size, centred |

## Fixed

These looked wrong in 16:9 and are fixed. They are listed for anyone testing an older build.

- Event caption at the bottom (for example "A light warrior's soul emanates from the sword.") typing in at the screen edge, then jumping to its 4:3 place once the line grew long (2026-12-08).
- Battle item box (GET ITEM) sliding in and resting at the 4:3 edge instead of the screen edge (2026-12-07).
- White 4:3 square during a battle combo flash (Direct Assault, Over Attack), and the side HUD jumping to the centre while it shows (2026-12-07).
- Square flash and right-side smear when a battle starts from the field (2026-12-06).
- Puddles, crystals and screen distortions showing the picture stretched or cut (2026-12-06).
- Battle shockwave and lens effects sampling the wrong part of the screen (2026-12-06).
