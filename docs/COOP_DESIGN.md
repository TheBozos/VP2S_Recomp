# Online co-op for up to 4 players — design

Status: approved by the user 2026-12-15 (answers at the end). Milestone 1 (battle split, 2 players) is built.

## What the user asked for

- Up to 4 players. In battle each player controls part of the party: 2 players = 2 characters each; 4 players = 1 each;
  3 players = each guest 1, the host 2.
- On the field there is one main player, the host. The others are **ghosts** that fly freely in the host's map, drawn as
  their player's character portrait (the first of their characters), semi-transparent.
- Each player can open the menus to edit their own party members.

## What the engine gives us

BozoEngine's netplay (`docs/netplay.md`, PR TheBozos/BozoEngine#335, on master after 0.7.66, not yet in a release) is
**delay-based lockstep over UDP**:

- every player runs the **whole game** on their own PC; only the controllers travel (a few bytes per frame);
- the host sends its save state to a joining player (a new "epoch"), then both run the same frames with the same pads;
- default input delay 3 frames (50 ms); a slow link stalls both games, they never drift;
- state hashes every 60 frames find desyncs, and the host's state repairs them;
- `net::remotePlayer()` + `PadState::peek(player, frame)` give a port the other player's pad on every machine;
- while live: no pause, fast forward, cheats or host clocks in the game (det mode), memory cards virtual.
- v1 limits: **two peers**, IPv4, no NAT punching, same build.

## Model: lockstep, not a host stream (recommended)

The brief imagined a host-authoritative game whose picture is streamed to the guests. Lockstep is better here:

| | Lockstep (engine's model) | Stream the host's video / renderer commands |
| --- | --- | --- |
| Bandwidth | pads only (<1 KB/s) | 5-20 Mbit/s video, or a large command stream |
| Picture | native on each PC, each at its own resolution/16:9/HD pack | the host's picture, compressed |
| Latency | own pad: 50 ms delay for everyone, the same on every screen | guest: input up + video down + encode/decode (100+ ms) |
| Work | port: route pads to characters; engine: >2 players | video encoder/decoder or a renderer command protocol to build |
| Risk | the port must be deterministic (desync detector + repair exist) | none for determinism |

So: **every player runs the game**; the host is the authority only in that it starts the session, owns the save
(memory cards) and repairs desyncs. A consequence: everyone sees the same game picture (the host's camera), because
everyone's game is the same game.

## Battle: who drives which character

Each party unit attacks on its own face button: `unit+0xe0` (halfword XOR 0x3e7f: □ 0x8000, × 0x4000, △ 0x1000,
○ 0x2000), the battle's units +0x34..+0x40 in formation order, read from the game's **pad 0**.

**Built (bozo/native_coop.cpp, bozo/native_controller.cpp):** the game's pad 0 is composed when the controller bridge
samples it: the host's pad without the guests' characters' buttons, plus each guest's presses of exactly those buttons.
Outside battle pad 0 is the host's alone. Everything is read live from guest RAM at the sample, so it is the same on
every machine and keeps nothing between frames (a state load needs no fix-up). Verified on battle 0x18: a guest
pressing △/○ gives the same battle as the host pressing them (enemy HP 816 to 702 both ways); the host pressing △/○
with a guest owning them does nothing (816).

Tried first and dropped: the attack checks (mod028 39f840 / 39fcc8 / 39fff8) read the pad at `+0xb4 + 4 * (unit+0x351
& 3)`, so the game seems to support a pad per unit, and the pad manager `[0x36d880]` holds pads 0 and 1 (+0xac/+0xb0
held, +0xb4/+0xb8 pressed). But a unit set to pad 1 never attacks (other code needs the press on pad 0, and the byte
means more than a pad number), so pad 0 composition it is.

| players | host | guest 1 | guest 2 | guest 3 |
| --- | --- | --- | --- | --- |
| 1 | 1 2 3 4 | | | |
| 2 | 1 2 | 3 4 | | |
| 3 | 1 2 | 3 | 4 | |
| 4 | 1 | 2 | 3 | 4 |

Known limit: in battle the guests' buttons are theirs everywhere, so a battle menu or tutorial box that wants △/○ (2
players) takes them from the guest, not the host.

**Moving** (user 2026-12-16: "own stick moves own", done): each guest's left stick walks their own characters, the
host's walks the leader. The game's stick step `39b400(control, unit)` (mod028; stick through the battle camera, past
half travel the unit walks in state 3 along +170, below it stops) is called only for the leader (3a7448, the unit whose
+2f8 is the battle's leader id). A native site at its entry (`coop::nativeMoveInstruction`, bozo/native_coop_move.cpp)
first runs it for each guest unit with that guest's stick in the pad record ([[36d880]+7c] +48/+4c, converted like
11fa00 with the session's dead zone). A guest unit the follow AI took back (state 2, past a leash of about 250) is stood
(41e330 state 1) while its stick is held, so the AI does not fight the stick; released, the AI brings it back within
the leash as the game does for followers. Moving lets battle time run, as the leader's walk does. **Test**:
`vp2s-bozo-coop-move` (guest holds right: their characters end 250+ from the leader, the host's second stays near,
identical end RAM).

**Camera** (user 2026-12-16: "when the host moves and the joined player doesn't, the screen should NOT change one
bit"; "players attack two different sets of enemies"): a guest's battle camera owes nothing to the game's live camera
(which follows the host's leader). The game's follow shot is taken once per battle (height, distance, pitch, lens); the
guest's view is that shot moved to the centre of their own characters and turned to face the enemy nearest them, its
facing taken again only when their characters move. The game's other shots (attacks, an enemy's turn) are shown, faded
in and out over 0.3 s, only when aimed at one of the guest's characters (the party member nearest the shot's line of
sight); the host's attacks and the hits it takes leave the guest's view as it was. The height follows only a walk (a
character thrown up by a hit lifts nothing). The guest's left stick turns with that camera (up walks toward their enemy).
Checked: the host walking with the guest still gives 400+ identical guest views; the host attacking with the guest idle,
one view through every shot (until a hit pushes the guest's own character).
The party panel (class 16efb0) fades while the leader walks (38b640, per member +4c0): on a guest's screen it is drawn
with its alphas from before the fade (native_battle_sprites.cpp keepPartyPanel), the RAM untouched.
Guests' characters stand where their players leave them: the follow AI (41e330 asked for state 2 by the leash at
41e238) never takes them (mod028 native 41e344), and the "other members fade out while the leader walks" alpha
(489340's colour, native 48934c) stays 1 for them. Nothing in a co-op battle is culled by the host's view (the frustum
planes pushed 20000 out), and the cull pass keeps partly visible objects listed (mod001 220508..220568). All of it is
decided from the session's player count and the formation, so every machine runs the same.

**Syncs**: the host sends its state again for a settings change only at a calm moment (in control on the field, or in
battle), never as a movie begins (a guest cannot take a state during one). While a sync or a late player holds the
game, the window dims the picture with a line ("Syncing with the other players...", engine NetplayOptions::waiting).

The SELECT battle menu, START pause and Soul Crush timing extras stay on the host's pad — see question 3.

Latency: VP2 battles are action-gauge based; a 50 ms delay on every press (the same for all players, the host
included) is not felt much. Over the internet, 4-6 frames is likely; the host picks it.

## Field: ghosts

**Done (milestone 2, `bozo/native_coop.*`, hooks in `bozo/main.cpp`).** What it does, and where it differs from the plan:

- **State in guest RAM** at 0x84000 (free low memory after the settings tabs at 0x83000): magic `GHST`, the leader object
  the ghosts were placed for, frames stepped, the leader's last position, then x/y/z/active for guests 1-3. In RAM rather
  than port-side, so a save state, the session's RAM hashes and the state a joining guest receives all carry it. Alone
  (one player) the area is never written (cleared if a session left it set), so single-player RAM is unchanged.
- **Step** at each frame's end (the host's onFrame), from each guest's pad of the frame that just ran (lockstep has it on
  every machine). Left stick: across / along the camera's view (stick up = into the screen); R1 / L1: up / down. Axes
  are the rows of the field camera's view matrix (`[0x1ca090]` + 0x2f0, row-major like every game matrix; view y points
  down the screen). 6 units a frame, 4 up/down, at most 1500 from the leader. Leader = `[[0x48e048] + 0x18]`, position
  +a0/+a4/+a8. Nothing moves in battle or without a leader.
- **Placement**: beside the leader, in the camera's right/up units, on a new leader object (new map) and when the leader
  jumps more than 400 units in a frame (a warp; a map also sets its spawn point a few frames after loading).
- **Draw** at the next frame's start, after the deferred models: a round token (user 2026-12-16: "a circle mask"), the
  player's colour as a disc (green / orange / blue for players 2-4) and the portrait over it cut to the same circle (the
  portraits are cut-out heads). Its height is the projected ghost size clamped to 5-10% of the frame (near ghosts do not
  fill the screen, far ones stay visible), its width round as shown (the frame's GS pixels are not square). Not
  depth-tested (always visible); portrait 75%, disc 19% (63% when no portrait is known). No edge marker yet.
- **Portraits** (FIS 0x30327076, 64x64): all 51 party characters (ids 1-11, 30-69), measured: a battle with the
  party made of copies of one character reads exactly that character's disc file (2085..2137), which holds its portrait.
  Valkyrie (10) has the one file left over (2094): no state of hers starts a battle. Table `kPortraits` in
  bozo/native_coop.cpp.
- **Each guest's camera follows their own ghost** (user 2026-12-16). Drawing only: on the guest's machine the field
  camera's published view (NativeScene::publishCamera) is moved by (ghost - leader), the host's orientation kept, so
  the guest's token sits where the leader sits in the host's picture. Guest RAM keeps the host's camera. What the game
  computes from the camera must stay the same on every machine, so the culling frustum (camera +460 / +500, written by
  the native 207fcc / 208080) is widened on every machine: each plane (points[i], normals[i]) moves out to the
  outermost of P and P + (ghost - leader) for every ghost (native_frustum.cpp widenFrustum). Checked: a run drawn as
  the host and the same run drawn as the guest end on identical RAM; two instances: no desync.
- **Ghosts stay in the map** (user 2026-12-16: "keep it in the map"). The map's collision is asked one vertical column
  at a time: the game's own query 3e6d30, as its ground query 422330 calls it on [[48e048] + 8] + c4, run as an engine
  out-call between frames on every machine (scratch below the game thread's stack). It returns every surface height in
  the column; none means a building or past the map's edge.
  - A ghost moves only over floor, kept 40..450 above the highest surface at most 60 above it (stairs lift it). A step
    onto no floor slides along one axis, or stays.
  - Towns (the host's camera stands over floor): the guest's camera point must stand over floor too, and so must the
    screen's edges at the leader's depth where the host's are.
  - Side views (the host's camera stands outside the walkable strip, as in the dungeons): the guest's camera only
    scrolls along the screen's x, as the game's does. It does not scroll past a side where the host's camera has
    stopped (the leader stands more than 48 off the screen's centre), nor past the floor's end at the screen's edge;
    the ghost stays on the guest's screen. The scroll is kept in the ghost area (+50), so drawing and the widened
    frustum use the same offset.
  - What is left: some floor of map 13 (its far corner) is dark for the leader too (checked by moving the leader
    there): a guest sees there what the host would.
- **Test**: `vp2s-bozo-coop-field` (tests/coop/guest_field.txt): two instances from the map 13 bench state, the guest
  flies its ghost, no desync, identical end RAM, ghost at least 400 from the leader. Local check without a network:
  `VP2S_COOP_PLAYERS=2..4` with `--pad-script2` (player 2's pad); `VP2S_COOP_TRACE=1` logs each ghost's position.

## Menus: "each player edits their own party members" (done 2026-12-16)

With lockstep there is one game, so one menu at a time, shown on every screen:

- any player opens the camp menu with their own SELECT on the field (the host's first when both press);
- while it is open, **only the opener's pad drives it** (the game's pad 0 is the opener's); the ghosts stop and are
  not drawn over it;
- a guest opener edits only their own party members. Camp modes (+d0.+d4): 3.2 the main list, 3.4 the character picker
  (+b0: the 1-based party row), 4 and up the pages (Equip 6, Skills 7, ...). Taken out of the guest's pad:
  - Confirm in the picker on someone else's character; L1 / R1 there (paging to the reserve);
  - L2 / R2 in a page (they change the character) while the party holds someone else's;
  - Confirm on Party (it changes who owns whom), Settings, Data and Cheats in the main list.
  A character in the party more than once (copies, user 2026-12-16: "both can edit") is editable by every owner of
  one of its copies.
- Kept in guest RAM at 0x84080 ("MENU": opener, the camp seen running): the camp's mode dispatch 4610d4 marks it every
  frame; pad 0's composition reads it once a frame. Items stay open to everyone: a guest may use an item on any
  character (user 2026-12-16: "Leave items open").
- **Test**: `vp2s-bozo-coop-menu` (forest state, frame 63350): the guest opens the camp, Alicia's confirm and R2 are
  refused, Rufus's Equip opens, Party is refused; the host's DOWN and CIRCLE do nothing (cursor 5, opener 1).

## Presentation: each machine its own (step 11 of docs/DECOMP_PLAN.md)

Only the world must be the same on every machine. What each player sees may differ.

**How it is told apart:** the same scene is played twice with one setting changed, and `tools/vp2_world_compare.py` lists
what differs at the end by object and field (`VP2S_BOZO_END_RAM`; the hidden window writes it too). Two runs with the same
settings end on the same bytes.

**Screen shape (2026-12-28).** In the field and the camp menu 16:9 changes only a few hundred words (what is drawn,
in which order, and the display's registers). In battle it changes much more: the game asks for its memory in
another order from the entry on, so every address after that differs. So the shape cannot be left to each machine as the
game has it. Instead:

- the **world** is always wide in a session: the host sets the game's own answer to 16:9 (its state then travels as any
  settings change). `widescreenRequested()` is the world's shape: frustum, zoom, how far the battle's markers go;
- the **picture** is each machine's own Video setting. `widescreenShown()` is asked by drawing only. 4:3 shows the middle of
  the wide world with the same cameras; a cutscene, which is framed for 16:9, is shown whole. "Stretched 16:9" shows that
  middle stretched (without the game's zoom-out, which would be the world's);
- the 16:9 style is no longer one of the session's settings. When the session ends the game's answer is this machine's own
  again.
- **Test**: `tests/test_bozo_coop.py --window` with `--host-env` / `--guest-env VP2S_OWN_PICTURE=4:3|16:9`. Alone:
  `VP2S_GAME_SCREEN=16:9 VP2S_OWN_PICTURE=4:3` in the hidden window ends on the same bytes as without it.

**Known limit:** markers over units may stand up to 96 units outside a 4:3 picture, since the game keeps them inside the wide one.

**Language: the host's, for everyone.** The game's text is in its files: another language has files of other sizes, so its memory
differs; other voices change the file table in it. The host's state names its text language and its voices, and a guest takes
both for the session (English too). A guest whose machine lacks that disc does not join: its own game goes on and the reason
is shown. The host changing the voices sends its state again, as for a cheat. A guest's own choice counts again after the
session (the text: from the next start). Each player reading their own language would mean that the world keeps the host's text and
drawing replaces it by its number: not done.

## Joining and leaving

- Join: the host opens a session (F2 > Online co-op), a guest joins with the host's **invite code** (engine 0.7.78,
  wyrmyon's UDP bridge `wyrmyon_link_udp.dll` beside the program, `bozo_add_invites`; no address, no forwarded port;
  user 2026-12-16: "I want the same thing for you") or with `address:port`; the engine sends the host's
  state and the guest's game continues from it. Headless: `--net-invite FILE` / `--net-join CODE`.
- Names (user 2026-12-16): "Your name" in the tab (kept in `<user>/netplay_name.txt`, `--net-name`); every machine gets
  every name with the state (engine 0.7.77). Drawn over the picture (`bozo::app::setPictureLabels`), drawing only: above
  each player's characters in battle in place of the P1/P2 glyphs, and above each ghost in the field.
- Builds: the session admits builds of the same code wherever each was installed (`cmake/vp2s_build_id.cmake`: the
  release's `release.ini`, or the commit and its changes), not the engine's default executable hash, which held the
  install folder's paths.
- Sync check: besides EE RAM, the engine compares a digest of the port's own state outside it (`portDigest`, engine
  0.7.80: the jitter's seed and draws, the procedural random stream, an armed debug battle, the session's settings).
  Test switch `VP2S_COOP_TEST_DIGEST_SKEW=1` on one machine: reported as "the port's state differ".
- The state a guest takes carries the port's own state too, with the native jitter's seed and draw count
  (`native_seed.h`): without them a guest joining while the host loaded placed records elsewhere (desync at the first
  hash, the cheats test under load). Joining mid-game works anywhere the game reaches its frame end (always).
  The guest's characters change owner at the next battle start (never in the middle of a battle).
- Leave / disconnect (user 2026-12-16: "characters go back to the host"): at once, also in the middle of a battle or a
  menu: every owner rule reads the player count each frame, so with the session over the host's pad is the game's
  pad 0 as it is, and the ghosts go. With 3-4 players a guest leaving ends only its part: the host gives the others a new
  state without it (a new epoch, the same frame everywhere), and the owners follow the new count; the later players
  shift down (players are the session's slots in order, `coop::slotOf`). **Tests**: `vp2s-bozo-coop-leave`: the guest
  leaves before the attacks, the host's own presses of the guest's buttons then hit (816 -> 702);
  `vp2s-bozo-coop-leave3`: of three players, player 2 leaves; player 3 becomes the second player, takes characters 3-4
  and its presses hit, and the host and player 3 end on the same RAM.
- Saves: memory cards are virtual during a session; at the end the session's saves are exported to the host's card
  folder `netplay/<date>`; nothing overwrites a real card without the player.

## Engine work needed

1. Release the netplay and pin it: done, 0.7.67 (TheBozos/BozoEngine#341).
2. **3-4 players**: done (2026-12-16, BozoEngine protocol 2): the host relays every player's input to every other (a
   star); guest-to-guest inputs go through the host, the delay covers the extra hop. Joins and leaves are new epochs
   (the state to every guest). `net::playerMask()` / `playerCount()` / `localPlayer()` for the port;
   `NetplayOptions::maxPlayers = 4`; `--net-players n` holds a test's host until n players are in.
3. Maybe a per-session "player list" message (names, slots) for the UI.

## Port work

- netplay hookup in `vp2s-bozo` (window: the Online co-op tab; headless: `--net-*` for tests), port version + hashes;
- determinism audit: every port path that reads a host clock or thread timing into the game (disc read timing, prefetch,
  sound, `VP2S_BOZO_SEED`, cheats) must use `det::enabled()`; the desync detector checks it in tests;
- battle: unit pad indices at battle start, pad manager pads 2-4, an on-screen tag per character (P1..P4) beside its
  button icon;
- ghosts (field), then menus, then 3-4 players.

## Milestones

1. **Two local instances, a guest drives characters 3 and 4 in a real battle** (host + guest over 127.0.0.1, hidden
   windows, scripted pads, battle `--battle 0x18` from the forest state): the guest's presses make units 3/4 attack,
   the host's presses of those buttons do nothing, both games end with identical hashes. Test in ctest.
2. Ghosts on the field. **Done** (see Field: ghosts).
3. Menus per player.
4. 3 and 4 players (engine relay): **done**. **Test**: `vp2s-bozo-coop-four`: four instances, each guest presses only
   its own character's button (players 2, 3, 4 = characters 2, 3, 4), the enemy's HP drops and all four end on the
   same RAM. Left: UI polish (names), internet test with the user.
5. Session rules (2026-12-16, **done**):
   - **The host's settings are the session's** (user: "sync the host to everyone"): cheat switches, Game Rate, stick
     dead zone travel in the host's state (`serializeSessionSettings`, state section after the armed
     battle); every machine reads `activeCheats()` / `sessionSettings()` while live. A change on the host (a switch, a
     setting, a request such as money or items, applied on the host only) makes the host resync (`lockstep.resync()`,
     at most every 3 s until a capture takes it). A guest's own choices wait. The camp menu's Cheats page runs on every
     machine alike, so it changes the session's copy everywhere (`campCheats()`) and the host's own follows. 16:9 itself
     is the game's RAM answer; the host's Video tab writes it and resyncs. **Tests**: `vp2s-bozo-coop-cheats` (host-only
     Foes 1 HP), `vp2s-bozo-coop-cheat-change` (turned on mid-battle: one resync, both end alike, enemy at 1 HP).
   - Teleports, zone/move steps, debug battles and the F2 Einherjar list are refused while live (`[vp2s:warp] ...
     refused`); the camp's Einherjar list works (every machine alike).
   - **Ghosts wait through events**: only while the field camera follows the leader (manager [48e048] + 14, +a0 bit
     0x40); in an event they are hidden, frozen, and each guest sees the host's view.
   - **Player tags**: "P1".."P4" in the player's colour over each battle unit's button disc (the HUD's party slots,
     page 6972756b:11c); drawn only.

## The user's answers (2026-12-16)

1. Map every portrait: done (51 characters). 2. A small party: each guest takes one character from its end, the host
keeps the first (2 players, 2 members: host 1, guest 2). Done (`partyOwners(players, members)`). 3. Party copies: both
owners may edit the shared record (menus milestone). 4. A guest's camera follows their own ghost: done.

## The user's answers (2026-12-15)

1. Lockstep: yes. 2. A guest presses their character's own button. 3. Battle movement/menu/pause host only for now:
OK. 4. Formation order. 5. Ghosts through the host's camera, sticks to fly, no world interaction: OK. 6. Menus one at
a time, driven by the opener, limited to their characters: OK.

## Open questions (as asked)

1. **Lockstep** (every player runs the game, pads only on the wire, everyone sees the host's camera) instead of
   streaming the host's video — OK?
2. **Guest buttons in battle**: a guest presses their character's own button as shown in battle (e.g. ○ and ×) —
   or any face button works for their (first) character, and with 2 characters the left/right pairs?
3. **The rest of the battle** (moving the party, battle menu for items, pause): host only — OK for now?
4. **Who gets which characters**: by formation order (table above) — or each player picks in a lobby?
5. **Ghosts**: visible only through the host's camera (everyone sees the same picture), fly with the left stick plus
   up/down; no interaction with the world — OK?
6. **Menus**: one menu at a time on everyone's screen, driven by the player who opened it, limited to their characters —
   OK?
