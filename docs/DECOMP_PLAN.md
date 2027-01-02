# Decompilation plan: game state out of the 32 MB

Branch `decomp/native-state` (started 2026-12-16), kept apart from `main`, which keeps shipping fixes to the released
game. `main` is merged in from time to time; nothing on this branch goes to `main` until a step is finished and its
checks pass.

## Why

The user (2026-12-16): "That 32MB is starting to bother me, and it's starting to look a lot like emulation... Can't we go
further into decomp for this?" The game's logic is still recompiled MIPS. It runs over one flat 32 MB array laid out like
the PS2's EE RAM: PS2 addresses serve as pointers, the kernel area sits below 0x100000, and the scratchpad is at
0x70000000. Rendering, UI text, meshes, textures, audio and movies are already native. What is left of the console is
the memory model under the game's own code and data.

**Goal.** Move the game, one subsystem at a time, to native C++ that the port owns: readable functions and native data
structures. A subsystem is done when its state no longer lives in that array and no recompiled code reads or writes it.
The array shrinks as subsystems leave it. At the end only code that has not been decompiled yet still uses it.

**Order (user, 2026-12-16):** "decomp the game first, then add back the coop". The order below follows the game's own
dependencies. Online co-op (`docs/COOP_DESIGN.md`) is not a driver: its tests stay in the full ctest as a regression
check, and co-op features (a world/player split, per-player language) come back on top of the decompiled game at the end.

## What lives in the 32 MB today

An inventory taken from the docs, the port's sources and the project notes on 2026-12-16. "Port" is `bozo/`. Addresses
are USA (SLUS-21452). Unknowns are marked as such.

### Layout

| Range | What |
| --- | --- |
| 0x0-0x100000 | PS2 kernel area. The game does not use it. **The port keeps its own data here** (see "Port data in guest RAM"). |
| 0x100000.. | Main ELF image (mod001 resident core, libc, SDK). Its bytes are also *read as data*: map scripts CRC-check the exe from 0x100000 (an anti-tamper trap: 0x423940 arms it, 0x384010 / 0x3d9388 spin on a mismatch). |
| 0x35ec80 | Overlay slot: mod003 (field engine) or mod027 (battle core). |
| 0x36d900 | mod028 (battle core 2). |
| 0x495500 | Camp / title page overlays (mod017 Settings at 0x495500-0x49c280). |
| 0x514080..~0x550000 | Pack overlays (battle and map effects; shared slots 0x514080, 0x523200, 0x532200, 0x53a380, 0x53d800, 0x542a80). |
| heap start..0x2000000 | The game's malloc heap (engine `gameHeap()`). Most live objects are here: scene, battle, units, field objects, camp menu, interpreter. |
| 0x70000000 (16 KB) | Scratchpad: the texture cache allocator object, the game's work stack (top 0x70003ff0). |

Code images in RAM are data the game reads (CRC checks, code-word guards the port uses to recognise sites). They stay
until the code that reads them is decompiled.

### By subsystem

| Subsystem | Where | Known game code | Port today |
| --- | --- | --- | --- |
| Frame / main loop | step 0x35ded8, dt 0x35dee8 (= step / 60), written by mod003 3d6df0 and mod027 36c9e8..36ca88. Scene 0x35ddf8, graphics context 0x35de60, display record 0x35e170 (+814 config, +840.. screen scale and offset, +8e8 fields per update). | main loop and scene dispatch (mod001) | native_frame.cpp (rate, 30 fps unlock: field manager +9c), native_scene.cpp |
| Heaps and modules | game heap, module headers (+4 id, +8 load, +c text, +10 data, +1c ctor), slot table 0x1c8a30 (maybe the FR disc's) | loader 100d20, module ctor/dtor | native_modules.cpp, tools/battle_modules.py |
| Disc and files | decrypted file table 0x1ca63c (0xc00 starts, sizes at +0x3000; read by 11ebc0), field file list 0x482800 (612 records) and parts 0x484e70, voice bank headers cached per event, SIF handler table [0x1df82c] | 11ebc0, field loader (mod003) | native_language.cpp rewrites the table, the field list and voice headers (other discs) |
| Save data ("game data" blocks) | block table 0x1d3690 (16 pointers, ids at +0x40), manager 0x1d3688. General record: money +6c ^0x37ce67a3, hash +18, Sealstones +26 / +8e. Roster (block 2): 36 records of 0x140, id from +0 / +1c, EXP +04, HP +08/+0c/+10, flags +62, level +12e, all XOR-keyed with checksums +14/+18/+34. Inventory [0x35ec18] (u32 per item id), item table [0x35ec08] (0x38 per item). Story flags and variables: block 3. Sealstone definitions [0x35ec10], live records 0x6615fc. | menus, battle (54 inlined HP checks in mod028), scripts, card save/load | native_cheats.cpp, native_warp.cpp (story flags), native_coop.cpp (party owners) |
| Event scripts | op table 0x48e2c0 (12 B per op, built at run time; op 0x6c sub-table 0x48e070). Interpreter object (0x608 B): +18 pc, +184 bits (vars 5000-5fff), +194 vars (1000-1fff), +424 condition, +428/+42c vars 0-fff, +604 args. Map interpreter at field manager +28, common interpreter 58c660. | step 3ee288, variables 3ed6a0, op 0x38 battle 3a0b90, Einherjar join 3c1d20 / 3b5d50 | native_warp.cpp (injects snippets at 0x80000, writes +18 / +604) |
| Field and map | field manager [0x48e048] (object 0x48e1d0): +8 map (+c4 collision), +14 camera (+a0 bit 0x40: it follows the leader), +18 leader (+a0..+a8 position), +28 interpreter, +98/+9c vblank wait and skip, +a0/+a8 time scale, +df bit 7 the 30 fps lock. | collision 3e6d30 and ground 422330, camp machine 461050 | native_frame.cpp, native_warp.cpp, native_coop.cpp |
| Camera | field camera [0x1ca090]: +2f0 view (row-major), +330, +460/+500 culling frustum, +5a0 FOGCOL, +5a8 fog. Battle camera rows `[[[0x36d880]+0x80]+0x18]`. Event camera: 512x512 target, fade class 0x161230. | frustum 207fcc / 208080 | native_frustum.cpp, native_scene.cpp, native_haze.cpp |
| Battle | battle object (class 0x16f7a0, found in the scene's +c000..+d800): party units +34..+40 in formation order, enemies +44.., Soul Crush gauge +12 (^0xe51f), results +42c (EXP). Unit: +818 record, +e0 face button (^0x3e7f), +150 position, +170 walk direction, +b9 state (1 stand, 2 follow, 3 stick walk), +2f8 id, +351 (unknown). Control object [0x36d880]: +20 gauge guard, +68 gauge owner, +70 leader id, +7c pad record (+48 stick), +80 display and camera, +ac..+b8 pads 0-1. Battle seed from the timers (36cbb4). **Unknown:** AP storage, battle menu layout, which module owns 0x36d880. | mod027, mod028 (stick step 39b400, attack checks 39f840 / 39fcc8 / 39fff8, AI 41e330, results 3d4134) | native_cheats.cpp, native_coop*.cpp, native_battle_sprites.cpp, native_math.cpp |
| Menus | camp object (built 463484): +b0 row, +bc cursor, +c0 count, +c4 action map, +c8 action, +d0/+d4 mode, +d8 page; menu object camp+0x60 (0x20b0 B, 9 entries of 0x310 at +4e0); action maps 0x48db38 / 0x48db48, layouts 0x48dc70. Settings page (mod017, class 0x16af50). Text lookup 2f0730 / 2f1880. **Unknown:** battle menu. | camp state machine 461050, mode dispatch 4610d4 | native_camp_cheats.cpp, native_settings_tabs.cpp, native_ui_* |
| Text | strings in loaded text files (per language: sizes differ, so heap layout differs), fonts (2.01 format, split at header +0x50), glyph lookup 2e90b0, widths 2e9120. Glyph caches are already host-side. | mod001 2e9xxx | native_ui_text.cpp, native_glyphs.cpp, native_language.cpp |
| Sound and music | music player object (heap, e.g. 0x5605e0); the music decoder is a VU1 program fed from EE buffers. Mixer and IOP state are host-side. **Unknown:** sound globals. | | native_music.cpp |
| Pad | held word 0x1ca1dc, config 0x35dda0 (+2a6 dead zone), battle pads in [0x36d880]. Controller/DBC state is IOP memory, not EE. | 11fa00 (stick) | native_controller.cpp |
| Random | game generator 0x35da00 (algorithm not decoded); procedural LFSR already host-side (native_random.cpp), seeded from the game at 0x29e20c. | | native_random.cpp, native_seed.cpp |

The port reads roughly 85-90 distinct game data globals or structures (509 `hostPointer` call sites, 211 of them in
native_math.cpp). The most read are 0x35ddf8, 0x48e048, 0x35de60, 0x35e170, 0x35de38, 0x1d3690, 0x35dee8 and 0x36d880.

### Port data in guest RAM

The port parks its own state in the kernel area, below 0x100000, so that save states and RAM hashes carry it. That is
the most emulation-like part, and the first to go.

| Range | Size | What | Read by game code? | Leaves with |
| --- | --- | --- | --- | --- |
| 0x80000-0x80100 | ≤ 0x100 | injected script snippets (battle op 0x38, encounter, Einherjar join, warp) + resume tag "VP2B" | yes, the event interpreter runs them | step 5 (interpreter) |
| 0x82000-0x82c40 | 0xc40 | camp Cheats menu: action map, cursor, labels, card copies, row texts | yes, the camp menu draws and walks them | step 7: **moved** (record 38, 2026-12-19) |
| 0x83000-0x84000 | 0x1000 | Settings tabs: panel, tab, row / choice tables, strings | yes, the settings page draws them | step 7: **moved** (record 39, 2026-12-19) |
| 0x84000-0x84060 | 0x60 | co-op ghosts ("GHST") | no, port only | **step 1, done** |
| 0x84080-0x84094 | 0x14 | co-op camp opener ("MENU") | no, port only | **step 1, done** |

Transient port writes (not state): the co-op collision query's scratch below the game thread's stack, SIF reply
buffers in the game heap, and native replacements writing their original's own stack frames.

## Method

Each subsystem goes through the same four stages. Each stage is one or more commits, and every commit passes the checks
in the next section.

1. **Typed view.** A C++ struct for each record, with named fields (`bozo/decomp/<subsystem>.h`), read and written in
   place over the guest bytes (keys and checksums as accessors). Port code switches from magic offsets to the view.
   Nothing moves; RAM hashes do not change.
2. **Port the code.** Every game function that reads or writes the subsystem's records is rewritten as readable C++
   against the view, and replaces the recompiled one (an override by address, or a native site where an override
   cannot reach: direct calls inside a module). Each function is checked by a **per-call differential test** before it
   is switched on: the generated function and the C++ one run from the same CPU context and RAM snapshot, then their
   registers and every RAM write are compared, over calls recorded from the bench routes. (No generic harness yet; the Dark Cloud decompilation is building one, and VP2S reuses it. VP2S already has
   per-routine fixtures in that spirit, e.g. tests/bozo_world_main.cpp runs a fixture's original and adapted generated
   functions against an independent reference.) Which functions are ported is listed in one table, so the
   last reader of a record is known.
   - **Whole functions, callees through the runtime.** A ported non-leaf function is a whole override. It calls its
     callees by guest address through the runtime's function table, so nothing resumes inside the original's labels.
     In the differential test, nondeterministic or huge callees are stubbed on both sides with the original's
     recorded arguments and results.
   - **Timing.** Inside an override, a stop that a callee asks for (an event due at its checkpoint, a blocking call)
     is deferred to the override's return. The Dark Cloud track measured this: 1,100 overrides that only called their
     originals changed its RAM hash. A port therefore charges what the original's call sites charge, in the same
     order. A function whose callees can block, or take an event mid-way, is ported only once the engine lets an
     override stop in place. Until then its callees are ported first and it stays recompiled. The bench shows any
     drift at once.
   - **Dead temporaries reach RAM.** A ported function leaves every register as the original does, including values
     the original only leaves behind (Dark Cloud: a2 after a vector copy, which a later routine spilled to a stack
     word, changed the RAM hash). The differential check therefore compares all GPRs (128 bits), FPRs, HI/LO and
     FCR31, not only results and callee-saved registers. The C++ sets these leftovers in a block apart from its real
     code.
   - **Non-leaf charge** (Dark Cloud, 74 routines with identical RAM): per call site the C++ charges the original's
     EE time (cycles += 8, ++checkpoints). It calls guest callees on a copy of the context with the cycle limit lifted,
     then copies registers and cycles back, keeping the thread's scheduling fields.
3. **Move the storage.** Once no recompiled function touches the record, it moves into a **world part**
   (`bozo/native_world.h`): a native struct the port owns, in the save-state section `vp2s-world`. Never two live
   copies: the guest bytes stop being written in the same commit. A guest pointer to the moved record (other objects
   hold 32-bit addresses) becomes a handle, so records that point at each other move together, as one graph.
4. **Delete the guest side.** Its allocation, keys and checksums (XOR keys and hashes are the game's anti-cheat over RAM;
   a native struct holds plain values), and the old load path of states from before the move.

The memory card format is the game's, and stays byte-exact. A moved subsystem writes and reads it through a native
serializer, checked against the game's own cards.

### Scope: the USA game first (user, 2026-12-17)

The decomp covers the USA game alone. The add-ons (text and voices from the other discs, fan translations, online
co-op) are re-added after it, on the native data. Checks per slice are the USA ones; add-on code that stands in a
move's way leaves the default path, with a note here of what to re-add. To re-add: the language code's file table
and field file list patches (now through guestBytes), voice headers, fonts; co-op's record readers.

### Order

By dependency: a subsystem moves after the ones it reads, and records that point at each other move together.

0. **The world section** (done): the state section, optional sections in the engine, the bench's world hash, tests.
1. **Port data in guest RAM** (started): the co-op ghost and menu areas (done); the rest leaves with its game reader
   (steps 5 and 7).
2. **Typed views of every known record** (the inventory above): port code without magic offsets. No behaviour change.
3. **Frame and main loop:** step and dt, scene dispatch, the field rate and vblank-wait fields (+98 / +9c). Small, and
   everything else hangs from it.
4. **Files and save data:** the file table and field file list (already rewritten by the language code: a native table
   makes that a lookup), then the game-data blocks (roster, items, money, flags, Sealstones) as one plain native
   `GameData`, with the memory card serializer. Everything later reads this.
5. **Event script interpreter:** the op table, variables and flags (through `GameData`), op by op. This removes the
   0x80000 snippets: warps and debug battles call the native interpreter directly.
6. **Field:** field manager, map, objects, leader, collision query, field camera and frustum.
7. **Menus:** camp, Settings, shops, the camp Cheats entry (removes 0x82000 and 0x83000: they become native menu rows).
8. **Battle:** mod027 / mod028, the largest (units, AI, gauges, battle camera, results). Within it: units and the control
   object first (a unit's position, state, button and record are what the AI, the camera, the HUD and the results read),
   then AI states, gauges and AP, the camera, and results.
9. **Text and sound control:** text files and fonts, the music player, voice banks.
10. **The rest of the heap:** what remains in RAM is listed and moved the same way. The code images go last (their CRC
    check is a map-script feature, decompiled in step 5).
11. **Co-op on the decompiled game:** the world/player split, where presentation stays per machine (language, camera,
    16:9) and only the world is compared. This includes **per-player language**: each machine loads its own strings and
    voices, and the world holds only string and voice ids. Once text and files are native (steps 4 and 9), a language
    is a presentation table rather than RAM contents of different sizes.

## Keeping the game running and checked while state moves

Every step leaves the game fully playable; only the place a record lives changes.

- **RAM-hash bench** (`perf/scenes.sh` in D:/BozoScratch/VP2S, 8 scenes of 1500 frames from named states, end RAM
  hashed). A headless run with `VP2S_BOZO_END_RAM=<file>` now also writes `<file>.world` and prints
  `[vp2s:world] hash=`.
  - Stages 1, 2 and 4 must leave both hashes as they were.
  - A storage move (stage 3) changes the RAM hash in exactly one way: the moved bytes are no longer there. Each such
    commit first proves the move is faithful. The old build's end RAM and the new build's end world must hold the same
    record at the end of every scene; a script decodes both into fields and compares them. After that proof, the new
    hashes become the reference.
- **Save states.** Old states keep loading. The world section is optional, and each part's `absent` takes its record
  from where an older state kept it: guest RAM, which the engine loads before the sections. The bench states and the
  named test states are therefore never rebuilt for a move. New states round-trip: save, load and save again give the
  same bytes, and the `vp2s-bozo-world-state` test does this for the section.
- **Determinism.** A world part holds no host pointer, host clock or per-machine setting. It is changed only by game
  code (native or recompiled) at game frames, from game inputs. Its fields are written in a fixed order and have no
  padding (`pod` of a struct with explicit fields, or field by field). Unordered containers are written in key order
  (the engine's walkers do this).
- **Lockstep.** The engine hashes EE RAM and the port's named sections at every hash interval
  (`FreeHost::hashSections`). `vp2s-world` is named in `NetplayOptions::hashSections`, so a moved record is compared
  between machines as RAM is. A joining guest receives it with the host's state, and a desync repair sends it again.
  The host-only `vp2s` section (texture caches and the like) stays unhashed. The co-op tests also compare every
  machine's end world.
- **PCSX2 comparison routes** (`docs/BOZO_MIGRATION.md`, pnach-driven routes, GS dumps). They are unaffected by where a
  record lives. Picture or behaviour parity is re-checked on a subsystem's own routes when its code is ported (stage 2),
  not when its storage moves.
- **Full ctest** at every commit, the co-op tests included (they also check the world now). Before a merge from `main`,
  the 8 bench scenes run once.

## Step 1, first slice: done

**What moved.** The co-op ghost area (0x84000, "GHST", 0x60 bytes) and camp opener area (0x84080, "MENU", 0x14 bytes)
left guest RAM. They are now the world part `coop` (bozo/native_coop.cpp `CoopWorld`). Only the port ever read them, so
the move needed no game function ported.

**What the slice built:**
- `bozo/native_world.h/.cpp`: world parts (name, serialize, absent), the `vp2s-world` section, `bytes()` and `hash()`.
  Each part is a nested section read only when present, so later parts do not break states from earlier ones.
- BozoEngine 0.7.81 (TheBozos/BozoEngine#368, release #369, pinned here): optional state sections
  (`Section::absent`, `state::serializeSection`, macro `BOZO_STATE_OPTIONAL_SECTIONS`). Without them, any new section would fail every existing state ("the file has
  sections this runtime does not know" / a section name mismatch). Engine test: `bozo-state-tests`.
- main.cpp: the section is registered after `vp2s`, named in `NetplayOptions::hashSections`, and dumped with the end
  RAM.
- Older co-op states: the absent path copies GHST / MENU from guest RAM into the part, then zeroes them in RAM.
- Tests: `vp2s-bozo-world-state` (round trip, hash, an older state and an older world). `tests/test_bozo_coop.py` reads
  the ghost and menu from the end world dump instead of RAM, and requires identical end worlds on every machine.

**Hashes.** A single-player run never wrote those areas, so the bench's RAM hashes are unchanged and its world hash is
constant (an empty co-op part). Checked 2026-12-16 on 0.7.78 and again on 0.7.81: all 8 scenes end on the reference
hashes (b18 157bb11f, b2f 41096f6b, e89 1a05ca01, map79 69a5a1df, map13 911d74ff, m277 3a491a60, m416 4b90deaf,
warp13 a524e3e4), world a82a9f0ef70eae08 everywhere. Full ctest: all pass, co-op tests included (they now also compare
the end worlds). `vp2s-bozo-bootstrap-key` needs `build_usa/native_bootstrap/live.bin` under the source root: a
worktree has none, and the check passes when given the main tree's file.

**A co-op state saved before the move** (GHST / MENU in RAM; checked by hand, 2026-12-16). The `main` build, with two
local players (`VP2S_COOP_PLAYERS=2`, `--pad-script2 tests/coop/guest_field.txt` from the map 13 bench state), saved at
frame 60600. Both builds then ran it on to 60700. Results:
- this branch's world part held exactly the bytes `main` kept at 0x84000 / 0x84080 (the ghost had flown on alike);
- its RAM there was zero;
- not one other RAM word differed.
This is the faithful-move proof the method asks for (old RAM vs new world, decoded side by side). It is not in ctest:
it needs a state from the old build.

## Step 2, typed views: done

**The views** (`bozo/decomp/`, namespace `vp2s::decomp`). A view is a Runtime and a guest address. It is false outside
the game's memory (0x100000..0x2000000), and its fields read 0 there and writes do nothing. Each record's layout,
XOR keys and checksums are written once, in its header:
- `guest.h`: `View` (`get` / `set` / `word` / `follow` / `vec3` / `matrix`), `load` / `store` / `loadWord`,
  `globalPointer`.
- `game_data.h`: the block table (`blockWithId`), `GeneralRecord` (money, the record hash 3d7a40), `PartyRecord` (id,
  HP, max / base HP, EXP, flags, kind, level, both checksums, the roster), `Inventory`, `ItemTable`.
- `battle.h`: `Battle` (found by class 0x16f7a0 in the scene, party and enemy units), `BattleUnit` (state, attack
  button, position, id, record), `BattleControl` ([0x36d880]: leader id, pad record, Soul Crush guard), `PadRecord`,
  `PadConfig` (dead zone, axis bytes).
- `field.h`: `FieldManager` ([0x48e048]: map / collision, camera, leader, interpreter, zone ring, the rate fields),
  `FieldObject`, `MapZone`, `FieldCamera` ([0x1ca090]: follow flag, view, projection, frustum, fog).
- `script.h`: `Interpreter` (the fetch layout of 3ee150, pc, variables, blob, arguments), `StoryBlock` (flags
  2000-4fff).

**Port code switched to them:**
- co-op (native_coop.cpp, native_coop_move.cpp): one battle search and one party-unit walk instead of four copies; the
  leader lookup, attack buttons, unit state, pad record and config, field leader, camera follow flag and matrices.
- cheats (native_cheats.cpp): the battle slot, the roster, the HP / flags checksums (restore, undie, strengthen share
  one consistency check), money and the general hash.
- warp (native_warp.cpp): the story block lookup, the field manager's interpreter, leader and zone ring.

Two lookups changed in a way that cannot matter in practice:
- the story-block lookup takes the first block with id 3 (it took the last; the table holds one);
- the views refuse a pointer outside the game's memory where a few readers only checked that the bytes existed.

**Checks.**
- New test `vp2s-bozo-decomp-views`: hand-built records, checksums written out by formula, the battle found at a moved
  offset, and absent addresses.
- `vp2s-bozo-cheats` keeps checking the cheats' writes against its own copies of the formulas: an independent oracle
  for the switch.
- Bench (2026-12-16): all 8 scenes end on the reference RAM hashes, world a82a9f0ef70eae08 everywhere.
- Full ctest: 116 of 118 pass. `vp2s-bozo-bootstrap-key` is the worktree's missing file (above).
  `vp2s-bozo-render-targets-gpu` failed once under the parallel load ("no present drew a frame behind the newest",
  renderer timing) and passed when rerun. The co-op lockstep tests all pass.

## Step 3, frame and main loop: started

### The routine harness (bozo/decomp/routine.h, install.cpp)

Dark Cloud's harness (DC_Recomp `decomp/`, branch `claude/decomp-a3a358`), brought over with three changes for VP2S:
- **Overlays share addresses.** A routine in an overlay names a guard word: the instruction at its address in its own
  module. When another module is resident there, that module's recompiled code runs. The original is looked up at each
  call, never at start-up.
- **Binding is an override** (`FunctionTable::setOverride`). Calls across modules and through pointers reach it. A
  direct call inside the same module (a plain C++ call in the generated code) still runs the recompiled routine, so the
  table below lists the direct-call count of each routine.
- **Loop checkpoints stop in place.** A routine's own checkpoint (a loop's back edge) is a real one
  (`Call::checkpoint`), with every live register set as the original has it there. A stop then resumes in the
  recompiled original at that label, which runs on exactly as if it had never been left.
  - Found the hard way: `BlockTable::find` that only charged the cycles passed every check, yet moved map 416's and
    map 79's RAM. The stop the original makes inside its loop had moved to the caller's next checkpoint.
  - In check mode the cycle limit is lifted around bound routines, so both sides of a comparison run to their return.

Modes:
- `VP2S_DECOMP=off`: bind, but run the originals.
- `VP2S_DECOMP=check`: differential at sampled calls.
- `VP2S_DECOMP_ONLY` / `VP2S_DECOMP_SKIP` / `VP2S_DECOMP_TRACE`: by symbol part or 0x address.
- `VP2S_DECOMP_EVERY`, `VP2S_DECOMP_REPORTS`, `VP2S_DECOMP_PROBES`.

Test `vp2s-bozo-decomp-check`: check mode over 600 frames of the map 13 field state.

### Routines

| Address | Routine | Kind | Direct calls (bypass) | Through the table |
|---|---|---|---|---|
| 0x11f590 | `Frame::takeVblanks` (frame object [0x35dda0] +10, decomp/frame.h) | leaf | 0 | 4 |
| 0x10d0f0 | `GameData::instance` (0x1c8d00) | leaf | 44 | 258 |
| 0x1010a0 | `GameData::blocks` (+a990 = 0x1d3690) | leaf | 0 | 188 |
| 0x1012b0 | `BlockTable::find` (loop checkpoint at 1012b8) | leaf | 0 | 202 |

**Checks (2026-12-17).**
- Routines on: all 8 bench scenes end on the reference RAM hashes, world a82a9f0ef70eae08.
- `VP2S_DECOMP=off` gives the reference too.
- Check mode: 3,916 checks over the 8 scenes, 0 failed, all 4 routines called.
- A check run's own end hashes differ on map79 and m416: with the cycle limit lifted, stops move. As in DC, a check
  run is a check, not the reference.

- Full ctest: 118 of 119 pass. The one failure is `vp2s-bozo-bootstrap-key`, whose file a worktree lacks.

Dark Cloud's later lessons, to apply here:
- VU0 registers can carry state between routines: reproduce partial writes and stale fields.
- Mask the whole game-thread stack region when comparing RAM across a port that calls guest code.
- The easiest first native state is gp-relative globals: every access shows in the generated code, so "no recompiled
  access left" can be proven.

### The frame functions: resumable routines

The frame functions are not leaves:
- the field step, mod003 3d6df0 (`FieldManager::frameStep`, decomp/field_step.cpp);
- the battle frame loop, mod027 36c720 (`Battle::frameLoop`, decomp/battle_loop.cpp), which loops back to 36c738
  every frame until the battle's phase reaches 8.

They call code that stops (the vblank wait 11f5a0 spins on a flag the vblank handler clears; the display; object steps
through vtables). DC's `GuestCall` cannot stop, so they are **resumable routines** (`VP2S_RESUMABLE`,
`Kind::resumable`). The engine needs no change for them:
- An override reached from generated code runs on the thread's own context.
- A stop inside a callee jumps back to the dispatcher (setjmp / longjmp), as for generated code.
- When the thread resumes, the callee returns to the call site. `Dispatcher::enter` finds an override registered at
  that exact pc before it resumes generated code.

A resumable routine is registered at its entry and at each of its sites (`Site`): every call's return address and
each loop head its back edge's checkpoint can stop at. `call.resumedAt` says where it runs on from. Its rules:
- It is written with labelled resume points (a `switch` on `resumedAt`, then `goto`).
- It calls guest code exactly as the generated code does: `call.guest(target, site)` (`ra = site`,
  `checkpoint(8, target)`, `bozo_call_indirect`, return unless `pc == site`), `call.direct` for a same-module `jal`
  (the recompiled function, no override, as the generated C++ call).
- It keeps its live state where the original does (s-registers, its stack frame), never in C++ locals across a call.
- Every register is as the original leaves it at each call, native site, checkpoint and return. Port native sites
  inside it (VU0 products, the timestep hooks) run through `call.native(pc)` at the same point.

Timing then matches by construction.

**Direct calls.** Both routines were reached only by a direct call in their own module (3d95a4 in mod003, 36d424 in
mod027), which an override does not see. `tools/vp2_bozo.py` `DECOMP_OVERRIDES` adds an `override` external for each:
the recompiler then makes that call through the call table; with nothing bound the recompiled function runs.
`tools/vp2_decomp_generate.py` regenerates only those modules into a private folder (after checking the recompiler
reproduces the shared tree byte for byte without them), and `-DVP2S_DECOMP_GENERATED=<folder>` builds with it. The
loader skips kind-2 externals (the port binds them).

**The trace check.** A resumable routine's callees stop, so a call cannot be run twice and compared. Instead
`VP2S_DECOMP_RECORD=file` records, at each entry, each run-on at a site, each exit, and each guest call from one of its
sites (a tap on the callee, ra the site), every register at 128 bits, the FPRs, FCR31, HI/LO, the EE time and, at
sampled records, a hash of all memory. Runs are deterministic, so the run with the originals (`VP2S_DECOMP=off`) and
the run with the decompiled routines must give equal traces (`tools/vp2_decomp_trace.py`). Tests:
`vp2s-bozo-decomp-trace-field` (map 13, 600 frames) and `vp2s-bozo-decomp-trace-battle` (battle 0x18 from the forest).

Also resumable: `Frame::waitVblanks` (main 11f5a0, its spin loops' heads are its sites) and `Battle::run` (mod027
36d410: setup, the frame loop, the battle's end). `tools/vp2_decomp_sites.py` (test `vp2s-bozo-decomp-sites`) derives
every routine's sites from its generated body (call returns, checkpoint targets inside it; Dark Cloud's resumes.py
idea) and compares them with its `Site` list. The main image is regenerated too (`DECOMP_OVERRIDES['main']`): its
direct calls to `GameData::instance` (44) and `Frame::waitVblanks` (3) then reach the bound routines.

**Checks (2026-12-17).** 9 routines bound: all 8 bench hashes unchanged, off and on; the trace tests equal.
Before that, 6 routines bound. All 8 bench scenes end on the reference RAM hashes with them off and on
(the three battle scenes run `Battle::frameLoop`, every field scene `FieldManager::frameStep`), world
a82a9f0ef70eae08.

### What step 3 leaves in RAM

The frame state the routines use stays in guest RAM: the step and its seconds (35DED8, 35DEE8) are read by every
object's update, the frame object's vblank flag and count are written by the vblank handler, and the field manager's
rate fields (+98..+A8) by the field update (mod003 3d71d0, 9 KB). Each moves with its last reader: the step with
the field and battle objects (steps 6 and 8), the field manager's fields with the field (step 6), the frame object
with the vblank handler.

## Step 4, files and save data: started

### The work list: the blocks' readers

Every game function that looks a game-data block up by id (`BlockTable::find`, main 1012b0, with a constant id) is
found by `tools/vp2_decomp_census.py` over the generated code: 130 functions in 14 modules (block 1, the general
record: 28; 2, the roster: 32; 3, the story: 69; 4: 6; 5, the battle record: 26). The list is
`bozo/decomp/block_readers.txt`, and `tools/vp2_bozo.py` makes each of them an override external
(`DECOMP_WORK_LISTS`), so every call reaches a bound routine, direct calls inside a module included. With all 130 as
override externals and nothing bound, the 8 bench hashes do not change.

`bozo/decomp/census_probes.cpp` binds a probe on each (with `VP2S_DECOMP_CENSUS=1`); `VP2S_DECOMP_PROBES=file`
appends each run's call counts. Over the 8 bench scenes **45 of the 130 are called**, from 135 000 calls (Story::flag)
down to 1.

### How a reader is ported

- `tools/vp2_decomp_skeleton.py <generated> <module> <address> <symbol>` writes a first draft: the resume switch,
  the site table, calls as `call.guest` / `call.direct`, loop checkpoints, returns; the other statements as the
  generated code has them. It is a starting point: the port is rewritten from it as readable C++ with named fields.
- `bozo/decomp/block_lookup.h`: `lookUpBlock(call, id, sites, from)`, the three calls every reader opens with
  (GameData::instance, its blocks, BlockTable::find), resumable at each.
- Checked by the trace test on the 8 bench scenes (`perf`-style scenes, off vs on): every record equal.

### Lifted drafts: `tools/vp2_decomp_lift.py`

Porting by hand from the skeleton costs most of its time in mechanical translation. The lifter does that part: it
rewrites a generated function statement for statement into a draft that compiles and runs exactly as the original
(so it passes the trace check as it comes out), written over `decomp/lifted.h`:

- registers by their MIPS names (references into the context: `v0`, `a0`, `s1`), memory by the instructions' names
  (`lw`, `lbu`, `sh`), the zero register as 0, `u32` / `s64` where the generated code takes a word or a signed value;
- constants folded where the registers are known on every way in (`lw(0x36d880)` for `lui` + `lw`), known globals and
  callees named in comments (`bozo/decomp/names.txt`, and the ported routines' own names);
- the three-call block lookup as `lookUpBlock` (resumable at each call: `from` is the resume point once, then 0);
- the control flow structured where its shape allows (if, if / else, `for(;;)` loops with the original's checkpoint
  on the back edge); other jumps stay gotos to the original's labels, which are also the resume switch's targets;
- the frame: the site table, the resume switch, the guard word (or `VP2S_ROUTINE(..., leaf, ...)` with no site).

What it does not lift is kept as `LIFT_UNKNOWN(...)`, which does not compile; with `--list` such a routine is left out
of the file. Two shapes it used to refuse are lifted since 2026-12-17:
- **a jump through a table** the recompiler left unresolved (`lw r,(r)` after `addu r,r,base` after `sll r,r,2`, under
  an `sltiu` bound, the base from its `lui` + `addiu`): the table is read from the module image, every target must be
  inside the function, and the jump becomes the original's checkpoint then `switch(target)` over the targets' labels
  (abort on any other value). Every target is a resume site; `vp2_decomp_sites.py` expects them the same way;
- **an empty method** (the recompiler's name for a function that only returns) run on into or called at the end: a
  return;
- **recursion**: the generated body marks a call of itself (`recursed`) and jumps on the thread on the way out; a
  lifted routine calls itself through the table like any callee and returns through its Call, so both marks go.
VU0 microprogram calls (`bozo_vu0_callms`) are kept as generated.

`bozo/decomp/lifted_readers.cpp` is the work list's readers not yet written by hand, lifted (`--list
block_readers.txt --skip-ported`); `vp2s-bozo-decomp-lifted` checks it is what the lifter writes now (after a hand
port, lift again). A lifted draft is then edited by hand into named fields and moved to its subsystem's file, checked
again each time; the lifted one leaves the file by itself (`--skip-ported`).

Drafts are lifted from the decomp build's own tree (`--decomp`, VP2S_DECOMP_GENERATED): there a work-list routine is
called through the table (an override external), while the shared tree calls it as plain C++ when caller and callee
share a module. A draft or a hand port that calls such a routine with `call.direct` skips its override, so the
original's call is never recorded and the trace check stops there (BattleScene::step's call to 360270 did). The
sites test now also checks each site's `direct` flag against the decomp tree. The override is per module: 3617f0 is a
work-list routine in mod002, but mod027 still calls its own 3617f0 directly.

Overlays share addresses (mod003 and mod028 overlap), so with many routines bound two of them can own the same site
address: `install.cpp` binds both and runs the one whose module is resident (its guard word).
`vp2s-bozo-decomp-guards` (`tools/vp2_decomp_guards.py`) checks that each guard word is found at its address in exactly
one module image.

### Before a record moves: no reader left in guest code

A record leaves RAM only when no recompiled function reads or writes it any more. The census finds the readers that
look a block up by id; a function can also keep the block's pointer, or an address inside it, and reach it later
(Dark Cloud's move of an allocator field showed it: one undecompiled accessor still read the old home, and every
later allocation came out 0x4BAC0 short). So before a block moves, a scan of every image must come back empty: each
access to the block's range (through a kept pointer: callers of the readers that store the result; through a
constant address: lui pairs, gp-relative) that is not in a decompiled routine. That scan is part of the move step,
not an afterthought.

The scan's two halves:

- **Recorded** (`bozo/decomp/access_watch.cpp`): `VP2S_DECOMP_WATCH_BLOCK=<id>` makes the host pages under the block
  no-access; each fault inside it is recorded (read or write, offset, the host function and three callers), the
  instruction is single-stepped and the pages protected again. `VP2S_DECOMP_WATCH_OUT=<file>` gets the table (appended,
  so a bench run collects all scenes); `tools/vp2_decomp_accessors.py <exe> <table>` names the places with nm: a
  generated body is a guest function (`GUEST`, still to decompile), `vp2s_routine_0x...` a decompiled one, the rest
  native port code. The watch changes nothing: the 8 bench hashes stay as they are with it on. It lifts the protection
  before the end-RAM dump (a kernel write from a no-access page fails without an exception).
- **Static** (`tools/vp2_decomp_static_refs.py`): every function in every image that reaches a constant address range
  (lui pairs, gp), that calls given functions (`--calls`), or that loads through a kept pointer (`--via
  <global>:<offset>...`). Linear per function; it finds what the runs do not reach.

The game-data blocks have no constant address: GameData::instance (main 10d0f0) returns 0x1c8d00, GameData::blocks
(1010a0) returns it + 0xa990, the table; a block is found by id (BlockTable::find 1012b0). Each block is a heap chunk:
the allocator's header 0x20 bytes before it holds the chunk's size, header included, and the chunk's last 0x20 bytes
are the next chunk's header (the allocator, main 117f00 / 118230, walks them).

#### The story block's accessors (2026-12-17)

Block 3, 0x5530 bytes (0x687b00 in the bench states).

- Readers by id: the work list's 69 (block 3): 58 lifted, 3 hand-ported, the rest not reached
  (mod003 3d71d0, a jump table, and mod023 498b20, recursive, lifted since the lifter takes both).
- A kept pointer: mod027 36b0e0 (lifted) stores the block at **battle system ([0x36d880]) +f4** (and block 5 + 4 at
  +14c). Through it (`--via 36d880:f4`): mod028 3beef0 and 430ad0 (lifted), and **still recompiled** mod028 3a62e0,
  3b8150, 3bf5d0, 4f6c30 and mod036 51ae20 (the first three are reached in the battle scenes).
- No function reads the block table other than the readers and the table's own methods (`--calls 1010a0,1012b0`;
  mod003 399e20 only adds block 4).
- Port code that reads it: native_warp.cpp (story flags), native_cheats.cpp, native_coop.cpp (ghostOffsets).
- Not covered yet: the memory card's save and load (and the new-game set-up), which the bench scenes do not run; to
  watch on a card route before the move. A word at mod003 485490 points to +5500 in the field scenes; nothing reads
  through it in the runs and no code names that address (a leftover pointer, to confirm).

### Moved records: `bozo/decomp/moved.h`

A record whose readers are all decompiled leaves guest RAM: its bytes live in the world part `moved-records`; its guest
address stays as its **handle** (code still computes addresses from it, and other records hold it: the battle system's
+f4), and the guest bytes there are filled with 0xEE.

- Every decompiled access goes through `Call::load` / `store` / `save128` / `load128` / `loadQuad` / `storeQuad`
  (routine.h, the lifter writes nothing else) and the views' `load` / `store` / `loadWord` (guest.h, port code too):
  each asks `moved::at` first.
- Port code that reads or writes game data by address (cheats, camp cheats, co-op, widescreen, the general record's
  view) uses `vp2s::guestBytes(rt, address, n)` (decomp/guest_bytes.h): the native bytes inside a moved record,
  guest RAM elsewhere. `Runtime::memory.hostPointer` there would see the poisoned copy.
- A call from decompiled code into guest code with an argument register (a0-a3; t0-t3 too often hold leftovers) pointing into a moved record
  puts the record back in guest RAM for the call and takes it back after (`GuestCallScope`): the memory libraries
  (memcpy 132c88, memset 132e40: the card load copies the save into the blocks with them) run as they did, with
  their own timing. Any other callee still recompiled is counted and printed at exit ("guest call to 0x... with a
  moved record's address"): a reader still to decompile.
  While such a call runs, the record is **not moved** for anyone: decompiled code under it (a decompiled callee
  reached through the table, as 443aa0 calls 443b10 with a pointer into the block) reaches the same guest copy. The
  first version kept the redirect on there: the decompiled callee wrote the native bytes while the guest copy was the
  live one, and a nested call's take-back poisoned the outer one's copy; the card route diverged at once. Scopes nest;
  the outermost puts the record back and takes it again, and a frame that ends inside one takes nothing.
- The record is taken when the game makes it (each frame: the block's id in the table at a new address), or from guest
  RAM when a state from before the move loads (the part's `absent`). A run with the move off (`VP2S_DECOMP=off`, a
  routine skipped, `VP2S_DECOMP_NO_MOVE`) loading a state saved with it puts the bytes back at their home.
- **Proof.** The trace records hash RAM with the moved records in place, and `VP2S_BOZO_END_RAM` also writes
  `<file>.inplace` (RAM with them in place): those must equal the references from before the move, exactly. The real
  end RAM changes by the poisoned bytes only.

The story block (block 3) is the first record moved (2026-12-17). Checks:
- the 8 bench scenes: RAM in place equal to the references, the real RAM poisoned at the home;
- the trace check over the 8 scenes and the 4 trace tests (the debug poke writes through `moved::at` too: two tests
  hold story +198 with it);
- the card route (boot, title, Load Game from a scratch card: mod016 49ad10 unpacks the save into the blocks with
  memcpy): RAM in place equal to the same route without the move (`VP2S_DECOMP_NO_MOVE=1`);
- a state saved with the move at map 79 frame 61200 loads with the move and with `VP2S_DECOMP=off`: both end on the
  straight run's RAM.
- New Game from the title (pad script, 6000 frames, an empty scratch card): RAM in place equal to the no-move run;
- a card save at the inn save point (state dup/inn4.state, save menu, slot 2, Yes): the card files byte-identical with
  and without the move, RAM in place equal, no guest call with a moved pointer.

#### Block 4 and block 5 (2026-12-17)

**Block 4** (0xdd0 bytes, 0x690b60 in the bench states; neither card routine touches it: runtime only). Readers by id:
the census's 6 (mod003 375870, 3a0b90, 3d6310, 3d71d0, 4256d0, 4276d0), all lifted. The watch over the 8 scenes: 61
accesses; besides decompiled code only mod001 2bfce0 / 2c00a0 (a generic list: a0 is a list inside the block) and
mod003 399ab0, all called from lifted 375870 with a pointer into the block, so under the guest-call scope.

**Block 5, the battle record** (0x1230 bytes, 0x68d050). Readers by id: 26, all lifted. A kept pointer one level deeper
than the story block's: [0x36d880] +68 is an object whose **+14c keeps block 5 + 4**, and 15 functions read its +188
through it (`--via 36d880:68:14c`): mod027 362e00, mod028 3abfe0, 3ae2f0, 3b65b0, 3b6b40, 3ba7a0, 3bf5d0 (already
lifted), 3c1120, 3c9560, 3d28f0, 432fb0, mod033 515020, mod034 514b30, mod042 51b5d0, mod155 535680. The watch adds
three getters / setters the generated code has as linked entries (`// linked_entry_...`, which the tools now read like
`// FUN_` headers): mod001 30c890, 30c8c0, 30c9a0. Their list: `bozo/decomp/moved_accessors.txt` (an override
work list, one section per moved record), lifted into `lifted_moved.cpp` (nothing by hand).

#### Blocks 1 and 2 (2026-12-17)

The block's size is measured to its heap chunk's end (`blockSize`, game_data.h): the roster starts 0x10 bytes into its
chunk, so "the header 0x20 bytes before" does not hold for every block.

**Block 2, the roster** (0x2d00 bytes, 36 records of 0x140). Readers by id: 32, all lifted. The watch: besides
decompiled code only the port (applyNativeCheats, through `guestBytes`) and memcpy called by lifted 3ae880 in the
bench scenes. The routes add the roster builder (New Game, card load: 56 mod001 functions 2f4490..3010f0) and mod003
478580 (save route, reads the roster from guest code: one byte of a menu object differed). All lifted.

**Block 1, the general record** (0x110 bytes; money, the record hash, Sealstones). Read everywhere: 324 558 accesses
from 206 places over the 8 scenes. Kept pointers, found by searching an end RAM for words pointing into the block:
**[0x48e04c]** (the field's), **the battle system's +8c** ([0x36d880]), and a field object (0x67fc44 in the bench
state, no global route found: its readers come from the watch). `--via 48e04c` and `--via 36d880:8c` plus the watch's
recompiled places: 70 functions, added to `moved_accessors.txt` and lifted (nothing by hand). Two hand-port sites
went from direct to table calls (363810: 3617f0).

Two scope lessons from the first bench with block 1 moved. (1) The field's long-running process 435a90 is entered
with t3 = the general record, a leftover: with t0-t3 counted, its scope stayed open 81% of the frames and nothing was
really moved. Only a0-a3 count now; a callee taking a record in t0-t3 would read poison, which the proof catches.
(2) The in-place dump is written whenever the move is on, also from inside a scope (the records are home then). The
exit line `moved records at exit` gives the scope depth, the takes and each record's home, and `N of M frames ended
inside a guest call to X` names a scope that stays open.

(3) The bench scenes are not the whole census. With block 1 moved, New Game, card load and card save all diverged
(the record's hash words and its scrambled tail kept other values): the title overlay (mod002), the card serializer's
callers and mod003 460460/479e70 reach the record and none of them runs in the 8 scenes. The census for a block is
the bench watch PLUS `route_watch.sh BLOCK` (the three routes, move off); a route that diverges is bisected per
record with the debug switch `VP2S_DECOMP_MOVE_MASK` (bit i = g_records[i]). Port code read the record's flag byte in
two more places through [0x48e04c] (letterbox, UI text narrow caps): now `guestBytes`. The sites check now lets a call's callee stand where its return
address is also a loop head or a case label.

#### Step 6 begun: the field manager moved (2026-12-17)

The field manager (mod003 .bss 0x48e1d0, 0xf0 bytes; [0x48e048] and [0x1d5a08] point at it) is the seventh moved record
and the first that belongs to an overlay: the battle cores (mod027 / mod028) load over mod003. `kBound` in moved.cpp:
the record is taken while mod003 is resident (its word at 0x48dfa0) and set up ([0x48e048] holds the home); a disc read,
memcpy or memset over it (`moved::overwritten`, from the library hook), or a frame that finds the overlay gone, lets it
go without writing it back. The event op table that follows it (+0xf0, 254 entries) stays in guest RAM for now: the PS2
C++ member-pointer thunk (main 145870) reads it and does not lift as is.

Its readers (459, `field_manager.txt` -> `lifted_field.cpp`): the constant-address scan with `--gp`, the kept pointers
--via 48e048 / 1d5a08 / 1b64c0, and range watches (`VP2S_DECOMP_WATCH_RANGE=48e1d0-48e2c0`) over map79, map13, m277.
Port reads of its fields (native_frame, native_warp, native_ui_text, native_screen_rect, native_capture_fade) go
through `guestBytes`.

Three lessons, each a bug found here:
- **Every header kind.** The recompiler names functions FUN_, entry_, linked_entry_ and also gap_entry_ (2706),
  event_state_, camera_method_ and others. The tools read only the first three, so the census missed readers. All
  tools now take any `<kind>_<8 hex>` header.
- **Run-ons skip overrides.** A jump or fall-through into an overridden routine (a this-adjusting thunk: gap_entry
  44a710 subtracts 0x20 from a0 and runs on into 44a540) stayed a direct C++ call and ran the recompiled routine over
  the moved record. vp2_decomp_generate.py now sends such run-ons through the call table (`bozo_call_indirect`), and the
  lifter reads them back as `Call::runOn`, which dispatches through the table too. This also covers the earlier work
  lists.
- **Folding must see every register write.** The lifter folds known register values into addresses. A quadword load
  (`call.load128(addr, 4)`) writes a0 without an assignment: the op table builder 3e8fb0 reloads its addresses from its
  stack that way, and the draft wrote the table through the old a0 (New Game jumped to 0 at the first op). Folding now
  forgets the register a quadword load names, and everything at a native instruction site. Found by a skip bisect
  (`VP2S_DECOMP_SKIP` over the list's addresses, /d/BozoScratch/VP2S/bisect_skip.py) and the table diffed against a run
  with the routines off.
- **Overlays share addresses in one list.** The camp pages (48ef00, 495500 slots) hold routines at the same addresses:
  the lifter puts a routine whose address the list holds twice into `namespace lifted_<module>`. The sites check takes a
  loop back to a routine's entry as resuming from the top.

#### The field map object: the first heap record (2026-12-18)

The field manager's +8 (heap 0x58c560, 0xe0 bytes, the same address in every field scene) is the eighth moved record
and the first on the heap. `kHeap` in moved.cpp: the record is the object a kept pointer holds (the word at 0x48e1d8,
read through the field manager's native copy), to its heap chunk's end. It is taken while the pointer holds it and the
chunk header is the one it was taken with. When the pointer goes away but the chunk does not (the battle core replaced
mod003 and the field manager was let go), it is written back first; a changed chunk (freed, or a new object there) or a
disc read / copy / fill over it drops it.

Its readers: 21 routines from range watches over New Game, map79, b18, warp13 and m277
(/d/BozoScratch/VP2S/watch_scenes.sh, then watch_list.py turns the report into list lines), several of them mod001
engine routines (1fd110, 246760, 2b7c20, 2bef20 / 2bf2e0 / 2bfa90 / 2bffe0). strncpy (main 134d18) writes its name and
runs in a guest-call scope like the other libraries. One more, 42a940, never touches the record but is entered with its
+14 and runs across frames: as a guest call it kept every record in guest RAM for 1500 of 1501 frames (the summary's
"frames ended inside a guest call" line is the check for that). The sites check now indexes the generated files once
(it read them all per routine: 15 minutes at 930 routines, now 4 s).

#### The field camera (2026-12-18)

The field manager's +14 (heap 0x692250, 0x390 bytes) is the ninth record, a heap record like the map object. Its 40
readers come from one range watch over 0x692250-0x693810 (the camera and the leader, with the objects between),
split by offset. This is a different object from the render camera [0x1ca090].

A lesson: **the port's native sites read records too.** Native instruction sites (native_math's `record()`,
native_models' `value()`, native_trig's `record()` and about 360 `rt->memory.hostPointer` calls in bozo/native_*.cpp)
run inside lifted routines and resolved addresses straight to guest RAM, so they read the poison (a matrix site
refused 0xeeeeeeee floats). They now ask `moved::at` first (`guestBytes`); the hot accessors pay one branch on
`moved::g_any`.

#### The field leader; watches that follow the object (2026-12-18)

The field manager's +18 (heap 0x692ef0, 0x920 bytes) is the tenth record. Its census showed the limit of fixed
ranges: a heap object sits at other addresses in other scenes (New Game allocates differently), so a range watch over
the bench address misses the readers that run there; with the leader moved, New Game read poison in 383190. And a
range watch over a whole run also catches the allocator and heap setup writing that memory before the object exists.
`VP2S_DECOMP_WATCH_ANCHOR=<pointer address>` watches the object the pointer holds, wherever and whenever it is: the
census for a heap record is that watch over the five scenes (`watch_scenes.sh TAG a:<anchor>`). It found 5 camera and
9 leader readers the range had missed. 417690 and 4142d0, entered with the leader and running across frames, are lifted
for the same reason as 42a940.

Every scene a test runs is a census scene: the save route (an inn) and the talk trace's scene each had leader readers
the five bench scenes never reach (3cf0d0, 361bd0 ...); watch_scenes.sh now runs the save, load and talk scenes too.
Check mode cannot compare 120eb0 (it feeds the native graphics builder, host state the RAM rewind does not undo): it
runs decompiled only and counts as skipped (install.cpp `uncheckable`). The trace check hashed all 32 MB on every
64th record with one FNV chain (~10 ms each; the talk test passed 900 s): four lanes and every 512th record after the
first 256 (registers are still compared at every record) bring it to 377 s.

### The event interpreter (the field manager's +28)

Heap 0x58c660, 0x690 bytes, the same address in every scene: record 11. Its readers came from one anchored watch
over the eight scenes (`watch_scenes.sh TAG a:48e1f8`), 15 of them. The interpreter's step reaches its ops through
main 145870, a C++ member-pointer thunk (load the adjustment and the method, `jr t9`). That indirect jump is not a
plain call in the engine: outside an out-call `Dispatcher::jump` stops the thread (a longjmp) and the dispatcher runs
on from the target, so events and other threads can come in between. The first lift ran the method at once and
changed three bench scenes. The lifter now emits `call.jump(target)` (bozo_jump) before the run-on, as the original
does, and a jump to the entry ra is a return. Check mode cannot compare such a routine: the longjmp leaves the
comparison and the depth count halfway (every routine checked after it showed 0 checks), so `jumpsAway` routines run
as in on mode, counted as skipped. A heap record's chunk check folds the whole chunk header (size, tag, link), so a
free that keeps the size still reads as a different chunk.

### The render camera (the pointer at 0x1ca090)

Heap, 0x900 bytes, a new object per scene and per battle: record 12, with 68 readers from its anchored watch plus 44
direct callees the watches had credited to their call sites. Four lessons, each a crash or a hash before it held:

- A direct call (`jal` inside a module, a C++ call in the generated code) leaves ctx->pc at the call site, so the
  watch credits the callee's accesses to the caller. Rows with guest pc == guest ra at a lifted routine's direct site
  name the callee (watch_list.py now lists them).
- `call.direct` ran the callee's recompiled function even when the callee is decompiled; it now runs the decompiled
  body (install.cpp runDirect: on mode, no entry bookkeeping or trace record, as the original's direct call).
- EE addresses 0x2xxxxxxx / 0x3xxxxxxx are the uncached views of RAM: mod001 208ab0 stores the camera's projection
  block through a0 | 0x30000000. `moved::ramAddress` drops the top nibble for them (0x1fffffff left 0x10..., the I/O
  registers, and the store went to the poisoned home).
- A battle frees the camera and carves new objects from its chunk within one frame, and the chunk header can read the
  same. A moved record's home holds only poison, so any other byte there means the game wrote it: the record is let
  go, its last bytes put back wherever the home is still poison (freed memory keeps them in the original, and an
  object carved from the chunk read a field it never set). VP2S_DECOMP_POISON_CHECK names the first decompiled routine
  after which a home is written; VP2S_DECOMP_MOVED_TRACE logs heap takes and let-gos.

### The field manager's other heap objects

The manager holds 25 more heap objects at +4 .. +7c. One watch pass covers them all: VP2S_DECOMP_WATCH_ANCHOR takes a
comma list, each object followed on its own. It found 353 routines more (direct callees included); moved records now
scan only the records out of RAM (`g_active`), since `at()` runs on every decompiled access. 23 of the 25 moved
(records 12-34). +74 and +78 stay: they are the field's sub-heap descriptors (100c90 makes one the current heap,
`operator new` allocates from it), and the allocator, which stays in guest code, reads them. Found with
VP2S_DECOMP_POISON_ID (record i poisoned with byte 0x80 + i, so a poison pointer names its record). Two more traps:
VP2S_DECOMP_MOVE_MASK was 32 bits (bit 34 wrapped to bit 2: every bisect group crashed), now 64; and a listed
routine the port already overrides (the stick 11fa00) aborts install, which now lists every such conflict first. The
field traces then caught 41 readers the list had missed: the tools matched generated routines by the
`FUN_xxxxxxxx` name pattern, so port-named ones (native_empty_child_draw 2075a0, library names) were dropped as "??"
and never lifted; six tools now take any name. And routines the lifter left out (a line it could not lift) stay
recompiled and read moved records raw: the object dispatcher 221260 (an mfc0 Status read) walked the +38 list over
poison. The lifter now keeps mfc0 reads (`cop0Read`) and the port's untranslated VU0 sites (`untranslated`, the
generated fallback), so no listed routine is left out. Last, recursion: the generated code marks a call of itself (`recursed`) and, on a
return away from its self-call sites, jumps on the thread (bozo_jump), so the engine resumes each frame above (a run
on and a checkpoint each). The lifter dropped both marks, so a lifted recursive routine returned in place: same
state, but one checkpoint less (the battle trace, 4f55d0). Lifted routines now keep the mark (`selfCalled`) and
make the same jump.

### The map's collision object and the frustum

The collision query asks the map's +c4: a 0x320 object (class 162080) whose +14 / +1c point at the mesh buffers. It is
record 35, the first whose kept pointer lies in another heap record: a heap anchor may name a field
(`Heap{anchorAt,field}`, the word at [anchorAt]+field, read through the moved records), and so may the watch
(`VP2S_DECOMP_WATCH_ANCHOR=48e1d8+c4`). The watch found 10 readers more (mod003, 3e5d40 .. 43d730). The battle-scene
scan (`decomp::Battle::sceneSlot`) reads the word at its +0 while looking for the battle class: poison is never that
class, so it reads alike. The mesh buffers are file data, not state: they stay.

The culling frustum is the field camera's +460 / +500 (the camera moved with ccd6596): nothing more to move for it.

### Step 7 begun: the camp menu (2026-12-19)

The camp menu (SELECT on the field) is the field manager's +34 object's +30: a 0x180 object of class 167590, 0 while
the menu is closed, and its list at +60 (a 0x20b0 chunk). Records 36 and 37; their anchors run a chain
(`Heap{anchorAt,field,then,cls}`: [[0x48e204]+30]+60) and the first link must hold the class at its +0, because +30
holds other objects in other states. The watch takes the same chains (`VP2S_DECOMP_WATCH_ANCHOR=48e204+30+60`) and
found 112 readers (main, mod001/003/015/016/017/020/023), now listed. The new bench scene `camp79` opens the menu
on map 79 and walks Items, Equip, Skills, Attacks, Party, Status and Settings (never Data: saves stay untouched).

Port code that wraps a routine (the camp step's 461050) conflicted with the decompiled one: `port_wraps.h` lists
those, the install leaves them to the port, and the port wrapper runs the decompiled routine itself (`runBound`).

The camp records were at first never taken, and the reason hid every move for whole runs: a frame that ends inside
a guest-call scope skips the frame's pass (takes, let-gos), and a scope opened by decompiled code that leaves by a
thread stop (bozo_jump, a longjmp) never runs its destructor. The dispatcher 221260 calls each object's draw method
with the render camera in a1; one of them (246f50) stopped the thread, the scope stayed open, and from then on every
record stayed back in guest RAM ("1500 of 1501 frames ended inside a guest call to 0x2b86f0" in every bench scene).
Scopes now note the host stack address of the outermost one; any later scope, the frame's pass and the decompiled
entry close it when the host stack has gone above it (`dropDeadScopes`, counted at exit as "scopes left open by a
jump"), and a pass skipped inside a live scope runs when it closes.

With the moves real, two holes showed at once. The battle entry deletes the field manager's +78 sub-heap from guest code
(its destructor main 118bc0 walks a child list and deletes each child), and the +7c object (record 34) is one of
those children: a guest call with a sub-heap (+74 / +78) in a0 now opens a scope too (`g_owners`, read at each pass),
so the children are in RAM for it and the scope's close lets the deleted one go. And the camp menu reads the general
record and the roster through 9 routines no earlier watch saw (no scene opened the menu): a range watch over camp79
(65d5e0-65f000) found them, now listed. The move mask bisects such a drift fast: `VP2S_DECOMP_MOVE_MASK` one bit per
record on the scene's in-place hash.

The trace check then caught two more. The battle entry deletes the +7c object but leaves the field manager's pointer
as it was, and the battle allocates a 0x630 object at the same address: the record took that one and the battle read
poison. A heap record let go because its object was deleted while the pointer still held it now marks that pointer
stale (`g_stale`): not taken again until the pointer changes or an overlay's record is taken anew. And a let-go
right after a guest call (takeBack) wrote the native bytes back over the RAM copy, which is the live one then: the
camp step sets the menu's +172 inside a scope that also clears the menu's pointer, and the write was lost for some
frames (one byte in ten sampled hashes; `VP2S_DECOMP_RECORD_DUMP=<index>` writes a record's in-place RAM to find such
bytes). Write-back is now only for a record out of RAM.

### The port's camp Cheats rows and Settings tabs (2026-12-19)

The port parked two areas below the game's image for game code to draw: the camp Cheats entry's rows (0x82000,
0xc40) and the Settings tabs (0x83000, 0x1000). A range watch over both camp walks (camp79 opens Settings, the new
`cheat79` opens the Cheats list with `VP2S_CHEAT_MENU=1`) found only the port writing them (guestBytes) and decompiled
routines reading them: "0 still recompiled". They are fixed records 38 and 39 now, out of guest RAM from boot. They
are still byte tables in the game's own formats (the layout row, text strings): native menu rows come when the camp
menu's drawing is rewritten as C++ rather than lifted.

### The camp pages (2026-12-19)

The camp menu's pages are small heap objects in the camp object's slots, each of its own class, allocated when the
page opens: +24 Items (16ba90, 0xb0), +28 Equip (16a370, 0x850), +2c Skills (16c728, 0x50), +30 Attacks (16b3d0,
0x50), +38 Party (16aaf0, 0x1f0), +3c Status (16b4c0, 0x60), +40 Settings (16af50, 0xb0). Records 41-47, chains
[[48e204]+30]+slot with two class guards: the camp object's and the page's own (`Heap::last`), because a slot keeps
a freed page's pointer for a while and the next page can be allocated at the same address (Items, Status and
Settings all used c62ed0). camp79 only selected Equip, Skills, Attacks and Status (they wait in a character
chooser); the new scene `pages79` (warp/camp79p.txt) picks a character for each, so every page opens and closes.

The watch takes the same guard (`a+f+g=cls`); without it the freed chunk, merged with free space, made the extents
grow to 0x60680 and listed text routines that wrote the memory later. 57 page readers, then 60 more readers of the
camp object, its list and the general record / roster that only the open pages run (the camp79 watches never opened
them). Two more came from the poison stops (`VP2S_DECOMP_POISON_ID=1`; a script names the resident overlay at the
stop's pc, ra and stack returns by comparing RAM with each image): mod014 4a6830 (Equip, missed by the guarded watch)
and mod019 496940, which watch_list.py had named mod014: an address the page overlays share was given one module.
It now lists every overlay with a function there.

The Data page (slot +44, class 16af30, 0xb0, overlay mod016) is record 48. Its scene `data79` (warp/data79.txt)
opens Data from the menu and leaves without saving, on a copy of the routes' scratch cards (`--card-dir`): never the
user's. Four readers, all in mod016 (with mod021's function at the shared 49d090). Slot +34 (action 5) holds no
page in these saves: that row is not in the menu yet. The routes caught what data79 did not: the title's Load Game
and the inn save run the camp object too, with a 0x80 Data page in +44 (the card list), and nine more mod016
routines (and copies) read it there; the load route drifted and the save route wrote no card until they were listed.

### Step 8 begun: the battle object (2026-12-20)

Step 7's list is done (camp, its pages, Settings, the shop, the port's Cheats rows and tabs). The battle starts with the
battle object (class 16f7a0, 0xa0 bytes: party units at +34.., enemies at +44..), record 49. Its chain is
[[0x36d880]+68]+e8: 0x36d880 is mod027's battle system pointer, and on the field mod003 is loaded at that address, so
the chain's first links are words of mod003 there and only the object's own class (`Heap::last`) guards it.

The watch over the bench's battles (b18, b2f, e89) found 21 readers, all mod028. A watch over every battle of the
sweeps (`dsw/battlewatch.sh`: the 42 scripted battles and 139 encounters, 1500 frames into each) found 32 more that
those three never ran. watch_list.py had named some mod003: it took mod003 as always resident, but the battle cores
load over it; only main and mod001 are now. A battle sweep (`dsw/bsweep.sh`, on against off over the same 181) is
the wide check, as the map sweep is for the field. Poison ids stay out of hash checks: e89 with
`VP2S_DECOMP_POISON_ID=1` ends with another in-place hash, while the plain run (and the move masks with and without
record 49) match the off run (why is not yet known; the poison id run is for naming a stop only).

Poison stops a run only when it is used as an address. A missed reader that takes a float from a moved record just
computes with it: the battle sweep's battle 0x1600 stopped at the native particle check (an input past 1e8: 0xeeeeeeee
read as a float), and with poison ids (0x8b8b8b8b, a tiny float) it ran on silently. The move mask named record 11, the
render camera, which no battle had watched: the field's watches never ran a battle's readers of it. Every record a
battle can reach is watched over all 181 battles before step 8 moves on. The render camera's watch found 10 battle readers. Two of them are the
allocator (main 118230 / 118520, left in guest code as on the field). The port draws mod001 22f140 itself
(native_particle_draws.cpp, through the moved records): lifting it took the port's draw site away. Two battle-effect
overlays, mod037 and mod039, hold 5153e0 byte for byte, and no single word told one from the other. The lifter's guard
now only has to tell such a group from every other module, and the routine is listed once.

The battle sweep (`dsw/bsweep.sh`) then found 7 encounters whose in-place end differed from the off run, with no stop.
The move mask named record 3, the general record, and a block-1 watch over all 181 battles found its battle readers
(mod028 4bfa80, the pad configuration +14 / +16, and 417a90 with its direct callees). The sweep is then 181 of 181.

### The battle units (records 50-69)

The battle object's slots hold the units: the party at +34..+40, the enemies at +44..+80, each a heap object of its
character's or enemy's own class (17e0b0, 17f090, 184680, 18c2e0, 191440 ...; 0x1260..0x1790 bytes). Twenty records,
one per slot: kMax grew to 70, so `g_active` is sized by kMax and the move mask is read as a hex number of any length.
A unit's chain is one link longer, [[[0x36d880]+68]+e8]+slot (`Heap::deep`), with the battle object's class checked at
the middle (`Heap::mid`). As the classes vary, the unit's own guard is `kAnyClass`: a class word in the main image.

A watch over all 181 battles found 592 readers still recompiled, 750 work-list lines once the overlays sharing an
address are counted: mod028 and the shared code (`battle_core.txt`, 334 routines) and the enemy overlays mod111..mod292
(`battle_enemies.txt`, 414: each enemy's AI). They get lifted files of their own (lifted_battle_core.cpp /
lifted_battle_enemies.cpp, 50k lines each), so the two compile side by side. About 130 enemy overlays load at the
same addresses and share much of their code word for word, so for 42 routines no single word tells the module from
every other. Those get a second guard word (`VP2S_GUARD2`): two words that together tell it (`guard_pair`), and the
runtime checks both. The guards check reads them too.

Two things the units brought out:
- A new work list must be in `DECOMP_WORK_LISTS` (tools/vp2_bozo.py): the generator gives a listed routine an override
  in its module, and without it a recompiled caller's direct call runs the recompiled body, never the lifted one (the
  first b18 stop, mod028 4e5270, was lifted already). With the two battle lists the generator regenerates 150
  modules (the enemy overlays among them), and CMake picks the regenerated files at configure time: the generator
  now writes `modules.txt`, a configure dependency, so a new module reconfigures. Before that the enemy overlays were
  built from the shared tree and their lifted routines never ran (the first battle sweep: 20 of 136 failed).
- A lifted caller's direct call into a lifted callee now sets the context's pc to the callee's entry first, as the
  generated function does. Port native sites check it: the three-sine sites in mod001 2150f0 want 0x2150f0 and
  stopped the battle ("unported independent three-sine return contract") when a lifted 214e40 called it. With that,
  main 1f8aa0 (object overlap, port hooks inside) lifts and runs: its recompiled body read the units directly.

The battle sweep's first run on that build also found 12 more mod028 readers (a watch with the new exe over the
failing battles; 42db50, the shared sprite writer, is only code-checked by the port, so it lifts). b18, b2f, e89 and
0xbb then run clean under poison ids, the 13 bench scenes hash in place as before, and the battle sweep is 181 of 181
with the 20 unit records moved.

### The battle system's other objects (records 70-90)

[0x36d880] is the battle system (mod027 data, no class of its own); its +68 is the battle manager (mod028 data), whose
+e8 is the battle object. Both hold more heap objects, each of one class in the bench battles: the manager's +50
(16e220, 0x4c0), +54 (16e1d0), +64 (175ba0), +a4 (16e1f0, 0xad0), +b0 (16e150), +e4 (16f2f0), +f0 (16fc10, 0x640), +104
(16e500, 0x860), +108 (175b20), and the system's +7c, +94, +98, +9c, +a0, +a4, +dc, +ec, +f0, +f8, +fc, +114. They
are 21 records, `{0x36d880,0x68,f,0,class}` and `{0x36d880,f,0,0,class}`: on the field 0x36d880 holds mod003's
bytes, so the object's class is the guard. Two watches over b18, b2f and e89 (the watch takes many anchors at once,
but `$A36d880` in a shell loop is an empty variable: two watches found nothing until `${A}36d880`) gave 110 new
readers: mod027 and mod028, 7 in main and 12 in mod001, and some in mod002, mod035 and mod036.

The manager's +a4 (class 16e1f0) stays in RAM: it is the battle's file loader. Its fields are the descriptors the
asset routines 105a30 / 105940 are given (+68), and the reads complete later through them into guest RAM, so the
native copy went stale and the next overlay's constructor table (run by main 145810) read 0: a jump to 0 at battle
start. The move mask found it (each record alone ran; 72-74 together did not, then 73 alone).

Three battles were not enough: a sweep on that build failed 10 of its first 28 battles. The watch over all 181 (two
runs, one per anchor set) gave 147 more readers: 39 in mod001, mod027 / mod028, and the battle effect overlays
mod030..mod049 (now regenerated too). Two stay guest code: main 11fa00 (the port's stick override calls the original,
which writes through its pointer arguments: a lifted caller's guest call puts the records back for it) and mod001
22f140 (the port's particle draw). Then the failing battles run clean under poison ids, the bench is 13/13 in place
and the battle sweep 181/181.

Moving them made battles 2x slower (bench b18 19.8 s -> 39.9 s). Two costs:

- The hot guest callees. Each guest call that gets a moved record's address opens a scope: every record is put back
  into RAM and taken out again. The bench's `guest call ... with a moved record's address` counts listed them; two
  rounds of lifting the callees counted 1000 times or more (121, then 22) brought b18 from 225 000 scopes to 74 000.
  Three of them (main 12ade8, 12b188, 12d3a8) are pieces split off a routine whose branches leave the body: they do
  not compile lifted. main 1225b8 is a port override (the binding refuses it: the run stops at start).
- The lookup. `moved::at()`, which every lifted load and store calls, scanned all active records: about 60 in a
  battle. b18 alone took 9.5 s with no record moved and 34.5 s with all 91 (`VP2S_DECOMP_MOVE_MASK`). A page index
  now answers it: each 4 KB page of the 32 MB lists the active records on it (7 at most, else a full scan), and
  `refresh()` rebuilds the pages it filled. b18 takes 15 s with all records moved. Field scenes are 2.5x faster than
  before the slice (map79 25.9 s -> 11.0 s).

The trace-battle test failed with registers equal and 0x30 cycles / 3 checkpoints fewer at an exit of 267940.
`VP2S_DECOMP_SKIP` with any routine passed, which looked like a lifted routine at fault. But install.cpp turns record
moving off when any routine is skipped. The move mask on a short trace (to frame 63440, 50 MB of trace) found the
record: the battle system +dc (85). A watch on that scene found guest reader mod001 25d130, which the battle sweep's
watch (other states) had missed. It read the poison and took a shorter path. No hash showed it: only the trace's
cycle count did.

Two checker bugs, both in install.cpp:

- **Zero guards.** The sweep on this build drifted in two battles (0xbb, 0xba). The cause was `resident()`, which
  treated a guard word of 0 as no guard. mod148 534740 is a leaf whose guard is the word at +4 == 0, so it counted
  as resident in mod164's battles. Its lifted body ran there whenever the bound order put it first. A guard
  further in (guardAt) is now checked even when its word is 0. `g_bound` is stable-sorted, so routines sharing an
  address keep their registration order. tb/tk.sh (a sweep battle's trace diff) found the routine, and
  `VP2S_DECOMP_TRACE=0x534740` showed which one ran.
- **Nested calls.** Check mode compares a routine only at depth 1. Once their callers were lifted, mod003 381560
  and six more were only ever called nested, so the check test reported them "called, never checked". A nested
  call inside a sampled check's decompiled side now counts as skipped: it is compared with its caller. In check
  mode a direct call to a bound routine also goes through entry(), as on mode runs it.

The trace tests now get 2400 s from CTest and 1800 s per run. Under load the two runs plus the compare took longer
than 900 s, and a killed test left about 20 GB of traces. They now delete leftover trace folders over two hours
old when they start.

### The battle manager's next ten (records 91-100)

The manager's +13c, +140, +160 (class 152060: 0xf0, 0xf0, 0x20), +148 (16f160, 0x440), +150 (16f1c0, 0x450), +158 and
+15c (16ef10, 0x170), +164 (175340), +168 (175360) and +16c (175530) hold the same classes in b18, b2f and e89. One
181-battle watch (anchors `36d880+68+f=class`) found 69 reading places: 22 still recompiled (mod028, three mod027,
three mod030, one each in mod001 and mod003), lifted. The port's readers (segment collision, the UI texts, the
battle sprites, the battle camera) read through `moved::at` already.

From +640 on, the manager keeps a registry of every battle object: over 100 objects of class 154f90 (0x210 each), plus
the named ones. By class (b18, frame 63700):

| Class | Count | Size | What | Where it goes |
|---|---|---|---|---|
| 154f90 | 399 | - | render nodes (methods mod001 1e8xxx; GS packet words, colours) | presentation: with the renderer (step 10) |
| 16e500, 16f4c0 | 115, 8 | 0x860, 0x890 | models (their draw method is 239fd0) | presentation |
| 1526f0, 152780, 1528b0 | 17, 12, 5 | 0x230..0x270 | effect particles (render-node methods) | presentation |
| 16e3c0 | 3 | 0xb00 | battle actors: unit +880 (party and enemies) | game state: records 101-124 |
| 172b40 | 2 | 0xa40 | party actors: unit +87c | game state: records 101-124 |

The actors are one link below the units, `[[[[0x36d880]+68]+e8]+slot]+880`: records 101-124, a Heap record one link
longer (`tail`, `tailCls`), the unit's word read from its native copy when the unit is moved. A 181-battle watch
(bw125) found 22 guest readers (mod001, mod003, mod018/019/023/028), lifted into battle_core; the port's readers
(NativeModels::capture, the VU helpers in native_math, NativeScene::visibilitySphere) already go through moved::at or
guestBytes. b18 takes 5 actors.

A zero guard at the entry: mod028 498430 starts with a nop, so the lifter gave it guard (0, 0), which resident() reads as
unguarded (main's routines), and it ran in the camp's module at that address (pages79 stopped on a write past 32 MB).
guard_place never takes a 0 word now (here: +4, 0x460c0042). No other lifted routine had one.

The victory objects (records 125-140; bt6 f74000r + attack4, frame 77500): the battle interpreter (class 15bee0) is
not an object of its own but the battle manager's +3b0, so its +c4c / +c50 are the manager's +ffc / +1000: two 0x70
objects of class 174910 (linked through +4 / +8), each with an array of six pointers at +68 (a chunk of its own) to
children of class 1748d0 (0x120-byte chunks, 0x6f0 apart; their +11c points back). They are there all through a battle, not only at the victory.
Records: the two objects, the two arrays (`deep` +68 under class 174910, no class of their own), the twelve children
(`tail` 0..14 in the array; a tail at +0 is written kAt0, since tail 0 means none). The 181-battle watch bw141 found
16 guest readers (mod001, mod028), lifted into battle_core (main's file lookups 118230 / 118520 stay guest: port asset hooks); mod001 22f140's one
read (+aff) is the port's particle draw, through guestBytes.

The game moves these objects between the two pointers (the +1000 one goes to +ffc, +1000 then gets a new one). The pass
took records in table order, so +ffc (record 125) took the object while +1000 (126) still held it: its copy was 126's
poison, and mod001 2bf2e0's list walk read 0xfefefefe links (found only with the victory records alone in the move
mask). A pass now lets every heap record go first and then takes, and never takes a home another record holds.

moved.h holds only the capacity now (kCap 1024; the page index's record numbers 16-bit): the count and the names are in
moved.cpp, so a new record rebuilds that one file in seconds, not every lifted file (~35 minutes).

### The rest of the battle (records 141-185, 2026-12-21)

scan/gen.py walked 4 links from the battle system ([0x36d880]) in four dumps (b18, b2f, e89, the victory) and kept
every object whose path gives the same class in all four, presentation classes left out: 54 candidates. One access
watch over all 54 cost ~20 minutes a battle (181 battles: over a day), so the readers were found another way:

- one poison-id run per record, that record alone moved, 4 at a time (scratch tmp/batchpoison.sh): every record's
  first reader in one round, one relift per round instead of one per reader (3 rounds: 7 readers);
- the poison ids only catch a pointer read: a float or a flag read from the poisoned home gives no stop. So the bench
  ran too (hashes and the native battle polygons' range check), bisected by move masks (one record per run), and
  each record found that way got a watch over one or two battles (a few minutes): 1751c0 (+94 +4 +4), 15ac60 (+a0
  +1b8 ...), 16efb0 (+f8 +4, the battle sprite list: 13 mod028 readers), 16ebd0 (+9c +8), the +114 objects and the
  sprite list's +480 / +484 children;
- the sweep (every battle of the disc, 1500 frames each) then stopped in 63 of 181 battles, for effects no bench
  scene has. `tmp/maskrun.sh` bisected one battle per kind of stop, 4 runs a round, and the watch did the rest.

Left out (9), all of them scenes, or blocks a native reads whole at the guest home:

- the interpreters' +2dc / +2f8 / +308 objects and +2f8's +264: inside the render camera block;
- the battle UI text +a0 +d4 +b4 and its +8: the port's native UI text reads it at its guest home;
- the scene objects +94 +10 and +7c +10 (class 152060) and +f0 +8 (class 175800). The renderer's completion side
  clears their layer busy flags (+40dc ..) at the guest home, so mod001 221030's wait never ends (b18 hung), and
  NativeModels::capture reads them whole. Scenes move with the renderer (step 10).

### Every routine sees the moved records (2026-12-22)

Until now a record could move only once every routine reading it was lifted, since recompiled code read the old home.
Finding those readers (watches, poison ids, bisects) was most of the work of steps 6-8. With the CMake option
`VP2S_DECOMP_WIDE`, `bozo/decomp/guest_access.h` is forced in before each generated file: its `bozo::load` / `store` /
`load128` / `lwl` .. ask the moved records first, as the lifted code does. No reader has to be lifted for a move.

- Calls: a guest call with a record's address no longer puts the records back in RAM, except for one of the port's own
  native replacements, which read RAM directly (`GuestCallScope`).
- Letting go: every game write is in the native copy now, also the allocator's and an overlay loaded over the home, so
  the copy is always written back (all but the bytes the port wrote there itself). The first run dropped it when a
  battle loaded over the field manager (record 6): 0xf0 poison bytes left in RAM in the three battle scenes.
- Proof: with `VP2S_DECOMP_ONLY=no_such_routine` (every lifted routine off, the records still moved) the 13 bench
  hashes match.
- Speed (best of 3, alone): 500 battle frames 8.7 s -> 3.9 s, 500 field frames 3.7 s -> 2.8 s.
- Not covered: the port's natives that read guest RAM directly. The scene objects still wait for the renderer (step 10).

### Where it stands, counted (2026-12-22)

Counts replace the percentage given before (72-73%: the share of plan steps, a guess).

| Measure | Now | Of |
|---|---|---|
| Routines bound as lifted C++ (22811 different ones after joining 427 fragments, 4049 byte-for-byte copies) | 27284 | 27564 |
| Lifted routines a sweep really calls (battles, maps, events, random play) | 10821 | 23235 |
| Lifted routines rewritten by tool as plain C++ functions | 21338 | 22811 |
| Routines written by hand, with real names (the rest are drafts) | 25 | 27564 |
| Live heap objects out of the 32 MB, 13 bench scenes | 686 to 1,540 a scene | all but the few a library is given |
| Classes with a name (`bozo/decomp/classes.txt`) | 180 | 1795 |

"Moved out" is where an object's bytes live. The code that uses them is still machine-made drafts for all but 25
routines, and buffers, textures and packed files are still in the 32 MB.

### Whole modules (2026-12-22)

`tools/vp2_decomp_modules.py` lifts every routine listed in `bozo/decomp/modules/<module>.txt` (what the step lists
leave) into `<VP2S_DECOMP_GENERATED>/lifted/`, 120 a file. These drafts are built, not committed: the lists are the
source, and a routine enters the repository when it is written by hand. The lifter reads each module once now: a full
relift went from 10-20 minutes to 2.

| Module | Routines | Lifted running | Checks |
|---|---|---|---|
| mod027, the battle core | 119 | all | 13 bench hashes, 13 traces |
| mod028, the battle | 3526 | all | 13 bench hashes, 13 traces, 181 battles |
| mod003, the field | 4350 | all but 1 | 13 bench hashes, 13 traces, 62 maps |
| mod001, the engine core | 3461 | all but the port's 14 | 13 bench hashes, 13 traces, 30 battles, 62 maps |
| main, the program file | 1130 | all but the port's, 9 hooks, 3 PS2-only | the same, new game, load, save, 15 ctests |
| 346 overlays (menus, enemies, effects, maps) | 14140 | 10033 lifted, 4049 copies, 58 are padding | 13 bench hashes, 13 traces, 181 battles, 551 of 552 maps, the same routes and ctests |

27284 routines bound, of 27564 in 351 modules (an earlier total, 22656, covered 172 modules only). The 280 left are
padding, the port's own, the allocator and asset hooks, and 3 that have no use off a PS2 (`eret`): 140f40 and 141080,
the exception handlers (only 140a20 installs them), and 141b10, a store in kernel mode (from 141b80 / 90 / a0, which
nothing calls). They stay as they are. The port's own overrides stay (`VP2S_DECOMP_OVERRIDES=<lo>-<hi>` lists them). The lifter takes system calls, ei / di, mtc0, tail
calls, a division's break and a branch likely that goes back.

Two lifter faults the engine core showed: a branch likely's target was not counted as a jump (its label was dropped),
and a call's delay slot ran before `ra` was set (the port's sites there check it).

The overlays share addresses, so a lifted routine runs only while its guard words are in memory. The first build
stopped in battle 0x2f: mod112's "routine" at 0x533230 is padding, its guard word 0 was read as "always loaded", and it
ran for mod138's routine. Padding is no longer listed, and the guard checker flags a zero word at the entry.

What the sweeps do not show: they call 7277 of the 23235 lifted routines (main 325 of 913, mod001 1700 of 3445, mod003
1692 of 4336, mod027 90 of 115, mod028 1852 of 3521, overlays 1584 of 10871, named 34 of 34). A warp stands still in its
map and a battle is one fight, so events, menus and most enemy moves are hardly reached. The other 15958 have passed
only the static checks (guards, sites) and the compiler.

Map 45 stopped with the decomp off too (a port gap, fixed on main in 3478d60); with main merged all 552 maps pass.

### Reaching the rest: events and random play (2026-12-22)

Two sweeps, decomp on against off, the end RAM compared with the records in place (scripts in D:/BozoScratch/VP2S/dsw):

- `esweep.sh`: the 91 event maps (463 and up), each entered with its story flag, CROSS every 40 frames, 6000 frames.
  1052 routines no battle or map called, and 7 failures, all of moved records, none of a lifted routine:
  - 541, 542, 544, 546, 560 stopped: the asset tracker took one pointer to a whole freed heap block (a battle's 13 MB)
    with moved records in it. It reads the asset ranges only, so it takes guest RAM's pointer now.
  - 543, 555 drifted: these events replace a save-data block. A record found by block id moved on to the new block and
    left the poison in the old one; its last bytes are written back now, as for the other kinds of record.
- `fsweep.sh`: 2400 frames of a random pad (walk, talk, attack, menus), seeded by the state's name, from every third
  story state of `past/` (146). 2000 more routines, no drift. State m320 stops with the decomp off too: "unported native
  capture fade strips (8 for 640x448)", a gap of the port.

`union.py DIR...` counts what the sweeps call: 10329 of 23235.

Checks from here on: bench and traces on every change; the 30 battles that call 94.6% of the routines all 181 call
when battle code changes; 62 maps when field code changes; all 181 battles at milestones only.

### Every heap object, by class (`bozo/decomp/objects.cpp`, 2026-12-22)

The rest of the heap is no longer moved one kept pointer at a time. The game's allocator (main 118520 / 118320, free
118230) is hooked: at the end of a frame each new block whose first word is a class (a pointer into main's class tables)
moves to a native image at the same offset, and its home is poisoned. It returns to RAM when the game frees it, or when
something that does not know of it reads it (a library, a disc read, an access that covers it in part). This replaces
the 179 hand-listed heap records (7 to 185, but the port's two): `moved.cpp` keeps nine records, the save blocks and the
fixed ones. The sections above on heap records describe how those were found, not the code as it is now.

- Live objects: 686 to 1,540 in the 13 bench scenes (88 to 126 classes, 0.8 to 1.8 MB), all native but the few a library
  is given. The earlier count of about 4,900 was wrong: most of it was freed memory, which keeps its headers.
- In RAM still: blocks that are no object (buffers, textures, packed files, models), objects over 256 KB, the battle's
  file loader (16e1f0).
- Freed and reused memory keeps old class words. Three rules keep a buffer there from being taken for an object: after a
  state load only blocks on a heap's own list count; a new block whose first word has not changed since its allocation is
  left; and 15bee0, the root class every destructor writes last, is never an object.
- `VP2S_DECOMP_NO_OBJECTS=1` turns it off; `VP2S_DECOMP_OBJECTS` / `VP2S_DECOMP_SKIP_OBJECTS` (classes) bisect a drift;
  `VP2S_DECOMP_OBJECTS_LOG=1` prints every take and return.
- RAM hashes cannot see a drawing mistake, so five scenes were also captured with the decomp on and off: 77 pictures, all
  identical.
- The off hashes are cached: maps 206, 254 and 424 failed only because theirs predated the merge of main. Run the decomp
  off again before looking for a drift.

### Every other heap block (2026-12-22)

Objects are about 1 MB of the 14 MB in use on map 79 (3.7 of 29 in battle 0x18); the rest is buffers, tables and unpacked
files. The same store moves those as well (`VP2S_DECOMP_NO_BLOCKS=1`: objects only). Left in RAM: pools (blocks that
hold blocks: the allocator walks them), blocks of the kStay classes, and whatever a library or the kernel is using.
Checked against the original, same end RAM: 13 bench scenes, their 13 call traces, 3 routes (new game, load, save),
30 battles, 65 maps, 91 events, 438 random-play states; 15 ctests. No slower than objects only (battle 0x18, map 79).

- What it took: the lifted drafts' unaligned loads and stores (`lwl` .. `sdr`) went straight to guest RAM. The unpackers
  (main 1013f0, 101950, 101f20) work by them alone. `unaligned.h` gives them the moved look-up.
- Memory a kernel call is given (a semaphore's parameters on a thread's stack) goes back to RAM (`kernelArguments`).
- `VP2S_DECOMP_HOME_GUARD=<file>` (home_guard.cpp, named by `tools/vp2_home_guard.py`) makes the old homes no-access and
  lists every host function that still touches one. None in b18, pages79, m277 (60 frames), shop26 (410) and map13 (360).
- This moves bytes, at the same offsets, into a second image. It is not typed native data. What it gives is one door
  (`moved::at`) that every access goes through, so a block can be given a real type without hunting for its readers.

### The program's fixed data (2026-12-27)

The variables and tables of the main program and of each module (data and bss) are held out of the 32 MB too: about
390-420 KB in a scene. The bytes moved; they are not typed native data. `objects.cpp`, `takeFixed`:

- A module is known by its header at its place in memory; its data and bss are taken at the frame's end, piece by piece,
  except where a record of `moved.cpp` lies. The main program's part ends
  at 1e7e00.
- Fixed data handed to the console library or the kernel goes back to RAM for good, 0x1100 bytes around the address:
  how long the thing is, nobody says.
- When the instruction cache is flushed after a module was unpacked, the places are looked at afresh (`codeLoaded`).
- Save states carry it both ways, also into runs without the move.
- Switch: `VP2S_DECOMP_NO_FIXED=1` leaves it in RAM.

Checked with and without: 13 scenes, 30 battles, 62 maps, new game / load / save routes, all with the same memory at the
end; no measured cost in time.

### Heap blocks that went back for nothing (2026-12-27)

Walking the game's own block lists at the end of a run showed that far less of the heap was out of RAM than the moved
counts said: a block handed to the console library or the kernel went back for good, and most of those were false.

- The library's timer calls and the kernel's thread and semaphore calls were given numbers (a time, a thread) or left-over
  registers that look like addresses. `argumentsRead` and `kernelPointers` now say which arguments are pointers
  (`tools/vp2_library_arguments.py` reads it from the routines' instructions).
- Disc reads and copies are done with a block when they return: it is taken again at the frame's end.
- A buffer with leftovers of old blocks in it passed for a memory pool. A pool is now one whose own list is alive.

Heap held out of the 32 MB at the end of a run, before and after: field (map 79) 5.0 to 9.4 MB, battle 0x18 3.6 to
11.4 MB, map 277 to 20.1 MB. What the lists still show in RAM is the pools themselves (their blocks are out, their
headers and free space are not), thread stacks and a few buffers the console library keeps.
`Battle::frameLoop` read its view matrix past the door (`bozo::load128`); it now asks it like all else.

### Code, class tables and the last blocks (2026-12-27)

The images of the program and its modules are held out of the 32 MB whole now: code, class tables, texts, data and
cleared data (3.7 MB in a field scene, 4.3 MB in battle, with the fixed data above). The bytes moved; they are not typed.

- Nothing runs from them: the game's code is compiled in. What is still read is read through the same door: the words by
  which the port knows its sites and tells modules apart (`dispatchNativeFast`, `residentCopyOriginal`,
  `native_code_check.cpp`, `native_frame.cpp`), and the game's own checks of its code.
- The first 0x40 bytes at each of the 19 places modules load at stay: the engine tells by them which module lies there
  (`FunctionTable::addModule`).
- Code given to the kernel or the library (a handler, a thread's start) goes nowhere; nobody reads it by address.
- The SDK's timer records are read and written through the door by the port's timer (`native_timer.cpp`), so they moved.
- The threads' stacks and the two kinds of block that were kept back (classes 16e1f0 and 15bee0) moved as well.

What is left in the 32 MB: the modules' first bytes, the pools' own headers and free space, the first thread's stack, and
a few small buffers the console library keeps.

### `main` merged, and what its check found (2026-12-27)

BozoEngine 0.7.104, the texture pack, the languages' battle voices, the pause sheet's sites and the widescreen fixes came
over from `main`. The whole check found four faults, three of them older than the merge:

- The area map stopped the game. The field calls into the map view that is open (0x495580 and others, a different routine in
  each view's module), and the converter had taken the arguments from the battle routine at the same address, which reads
  none. Such a call now passes what the routine of any of the modules reads, and leaves out what only some read when the
  caller has nothing there. **The proof cannot see this fault**: it compares only the arguments a call says it passes.
  The bench scene `area` (the area map opened, then paused) covers it.
- Save states left out the blocks waiting for a second look (`g_later`), how long they wait, and the modules' ids: a co-op
  guest could take a block out of RAM at another frame than the host. They are saved now; older states still load.
- The pause sheet's two sites go by registers of a longer routine, as the letterbox's do: that routine stays a draft.
- `--battle` stayed armed on a co-op guest that joined after the host's battle had begun (a desync in the port's digest). It
  is kept through the state the run starts from only.

Six unit tests still expected truncating arithmetic or a return-address check; they follow the engine's rounding now.
`VP2S_COOP_WORLD_DUMP=<stem>` writes the compared state at every hash, to find such a desync; it shows on one core.

### Routines proven over the game's own memory (2026-12-27)

`VP2S_DECOMP_PROVE_MEMORY=<image>[,<image>...]` tries the routines that made-up memories never bring to their end over a
scene's end memory (`VP2S_BOZO_END_RAM`'s `.inplace`), their arguments objects found in it. Of the 343 routines never
proven, 62 passed the usual 32 rounds that way. Alone and over up to 3,000 rounds 19 of those differed after all, mostly in
registers left over for a call, and 16 ended in fewer than 8 rounds: 28 became plain C++, 316 stay on the list.
So 32 rounds can miss a rare difference: a routine that comes off the list is tried alone, over 3,000.

`103870` (the disc reader's poll) stays a draft for good: `2ec610` asks it in a loop until a read is done, and only the call
to the draft lets the other threads run. The proof compares results and cannot see that; the boot does.

### Drafts to C++: `tools/vp2_decomp_clean.py`, `bozo/decomp/clean.h` (2026-12-22)

A lifted draft is still the MIPS code: every register, every sign extension. The tool rewrites it as a C++ function of
its arguments (flow graph, single assignment, simplification, loops and conditions put back), without a register file:

    i32 fn_mod028_44c010(i32 a0, f32 x0)
    {
        const i32 v1 = I16[a0 + 0x18];
        if(v1 <= 0){
            return 0;
        }
        i32 v2 = I32[a0 + 4];
        i32 v3 = 0;
        while(x0 != toFloat(I16[v2 + 6])){ ...

Names and types are still missing: `a0 + 0x18` is a field nobody has named. Done (2026-12-23): 9,487 of the
10,926 drafts that call nothing, 6,179 of the 12,309 that call others or wait. The files are written from the game's code, so they stay in
`build_usa/bozo_decomp_gen/clean/` and are not committed. A cleaned routine runs in its draft's place;
`VP2S_DECOMP_DRAFTS=1` runs the drafts alone.

What a cleaned routine does not do as the original: it leaves the temporaries it used, and the stack under it, alone, and
its loops take no EE time. The first is only right when no caller looks. The game's compiler does look: it keeps values
in temporaries over a call it knows leaves them alone, and sometimes reads one the callee set. The tool follows every
draft's code after its calls and refuses a routine whose leftovers are read (about 600). 24 hand-written routines could not
be followed for this; there only v0 and f0 are taken as read, so a read of another temporary would be missed.

A draft also runs in every overlay that holds a byte-for-byte copy of its routine. The tail it jumps to can be other code
there (mod032 514f40 in mod045): the tool compares the overlays' images and refuses those (5). No run or proof shows this.

Cleaned routines call each other as C++ functions. A call to anything else (a draft, a method through a pointer, the
port's own code) goes through a `Bridge`, which puts the arguments in a register file and takes the results out. A thread
may have to wait inside such a call, with C++ frames below it: the engine then keeps the whole host stack and runs the
other threads on another one (BozoEngine `docs/specs/kernel.md` 3c). What a routine hands over must be complete: kernel
calls, member-pointer thunks and the port's handlers read registers that no analysis of game code shows, so their
arguments are listed or read from the original instructions, and a routine whose arguments are not known stays a draft.

No save state can be made while a host stack is kept. Four routines in which idle threads sit for ever therefore stay
drafts (`RESTS` in the tool; `VP2S_DECOMP_TRACE_KEPT=1` shows what holds a stack at each frame's end). The moved memory has
a state section of its own, `vp2s-moved`, before the port's others, which read that memory as they load. The test
`vp2s-bozo-decomp-state` saves in a battle, loads and compares the end of both runs.

Checks:

- `VP2S_DECOMP_PROVE=<rounds>`: each cleaned routine against its draft on random registers and memory (results, every
  register it should keep, all of RAM). A random test, not a proof in the strict sense. A routine that never got to its
  end there (device registers, mostly) is listed in `tools/vp2_clean_unproven.txt` and stays a draft. The first version of
  this check could not follow a jump into a shared tail and passed 339 routines it had never compared: it now says why
  each round ended early.
- `VP2S_DECOMP_SCRUB=1`: what a routine may leave changed is set to fixed values, so that a run with the cleaned routines
  and one with the drafts (`VP2S_DECOMP_DRAFTS=1` too) must end with the same memory. `=0`: timed alike, not scrubbed.
- `VP2S_DECOMP_CLEAN_ONLY=<lo>-<hi>` with both: only those routines cleaned, to find the one that changes a scene;
  `VP2S_DECOMP_TRACE_ROUTINE=<hex>`: one routine's arguments and results, call by call.

Without the scrub, battles 0x18 and 0x2f end with 3 and 4 words of RAM that differ from the original's, all the same value
in the fourth word of a 16-byte row: most likely an uninitialised component copied with its vector (not traced to its
writer). New Game and card load
end with 231 and 209 other words: old stack contents a cleaned routine never writes. The reference hashes of these four
are for `VP2S_DECOMP_DRAFTS=1`. Scrubbed, drafts and cleaned routines end equal: 13 bench scenes, 30 battles, 64 maps, New
Game, card load; the 77 pictures of five scenes are the original's. (The battles, maps and pictures ran with 8,052 cleaned
routines; 84 of them were taken out after, by a stricter reading of the callers and of the proof.)

A plain run (`VP2S_DECOMP=on` alone) must not be compared with `off` by its end memory: a cleaned routine takes no game time,
so on a map the two runs end a frame or so apart. Compare drafts and cleaned routines, both with `VP2S_DECOMP_SCRUB=1`.

### Names (`tools/vp2_clean_names.py`, `bozo/decomp/layouts.txt`, 2026-12-25)

The plain C++ is written with names where the converter knows a value to be an object: `U8[v5 + I32[i32(self) +
DiscReader::requests] + DiscRequest::kind]` for `U8[v5 + I32[i32(a0) + 0x14] + 0x2a]`. Three sources:

- `classes.txt` and its tree: a routine in a class's method table is a method of it, its first argument is `self`, and it is
  called after the class and its slot (`ScreenFade_virtual10`). In the tables of unrelated classes, or at an address several
  overlays use: no name.
- `layouts.txt`: fields (with what a pointer there points to, so that names carry on through it), records in arrays,
  methods outside the tables, plain functions, globals that hold an object. Only names with evidence.
- Fields go down to a class's children.

A name changes no code: `--numbers` writes the output without any, and must give the same files as before a change to the
names. On 2026-12-29: 18,511 of 21,453 routines named (at least 12,676 of them by rule only: a routine whose machine code is the same as a named one's takes its name and its own address; a class without a name of its own lends its method the name of the class it is built on (or, for a method that several branches share, of the class they have in common), what the slot is for and the address; a routine that builds an object, or only reads or sets one named field, is named after that; 241 are script instructions known only by number) and 269,829 of 326,165 memory accesses by name (82.7%, about 1,900 of them the x, y, z and w of vectors and about 2,060 of them the packets for the graphics chip, each named by one rule; the total was 309,598, until 15,062 on the stack became vectors and 1,812 were folded into the calls that write packets word by word; about 600 more went with 447 checksum loops that became calls and about 3,300 with the loops that clear bit sets, tools/vp2_clean_sums.py); places of the stack frame that are written before they are read became C++ variables in 534 routines (tools/vp2_clean_locals.py). The remaining drafts are followed too, for what they hand to routines (tools/vp2_clean_drafts.py). Types also spread from a routine to what it is given (an argument handed to a class's method is of that class), and from routines without a name whose argument is known by what they do with it (`given` in layouts.txt). A number kept under a key tells its object too: two keys at one place are never shared by two types (`key`). The table a class puts in its objects is written by the class's name (`classTable`, `classes::`).
The next names are one line each in layouts.txt.
(Not in that count: about 24,800 more accesses read or write the place of an object's method table and already say so, as
`classTable`. They are kept apart, so that the running count stays the same measure from one day to the next.)

### Vector routines (2026-12-29)

Routines with VU0 maths can be cleaned too: 120 of the 181 where the drafts' own instructions give the same memory as the
port's hand-written handlers in the 106 scenes (`tools/vp2_clean_vectors.txt` lists the sites). The total of memory accesses
grew by about 9,100 with it, as whole vectors count now.

- `tools/vp2_vu0_programs.py` turns the game's VU0 programs into C++; the proof runs them too. 353 vector instructions that
  the generator leaves out for the port (13 routines) are back in the drafts.
- A vector whose lane nothing ever set is stored with 0 there.
- Checked on 2026-12-29: all 21,453 cleaned routines over 42 million rounds, 0 differ once nine were judged (24 never run to their end there); all 832 jobs.
- What the proof cannot see: it makes up the stack, so a word that a routine passes on without setting it looks the same on
  both sides. In the game it is what an earlier routine left there, and a cleaned routine leaves other things (it saves no
  registers). `STARTS_UNSET` names the one case found so far (261060: the w of an effect's speed); the scenes show such a case.
- Not done: routines whose handlers feed the renderer, those whose handler cuts off where the instructions round, and the
  skinning program.

### The classes (`tools/vp2_class_map.py`, 2026-12-22)

A class of the game is a method table in main: two zero words, the destructor at +8, then the methods. A constructor
stores its parents' tables, then its own; a destructor the reverse. The tool reads those stores out of the lifted
routines and gives the whole tree (`docs/DECOMP_CLASSES.md`): 1795 classes, 1737 with a parent, 722 with a size. Names
and kinds are in `bozo/decomp/classes.txt`; a kind (state, view, ui, sound, engine) goes down to the children until one
has its own. By kind: state 825, view 336, ui 99, engine 56, sound 1, not known yet 478. Inherited kinds are a first sort,
not a proof: a class counted as state may turn out to be drawing only.

- Two roots hold the game's rules: 15bee0 (field, story, menus' owners) and 16e6d0 (battle). A battle unit is 172320, with
  155 enemy classes under 176090 and 56 character classes under 176210.
- The battle bodies (16e3c0, 172b40) descend from the models, but the battle moves them: position and animation are in
  them, so they are state.
- 153630 and 159c50 are live classes the tree misses (a routine stores them in a way the tool does not follow).
- For co-op, the state classes are what the players' machines must agree on; the view classes are rebuilt from them.

### Smaller traces (2026-12-21)

A trace record held the whole register file (720 bytes); a scene writes 3-20 million, so a trace was 5-14 GB, two per
scene, and the compare read each file whole into RAM (the PC swapped with several running). Records are now compact by
default: 56 bytes, the registers folded into one hash (k0/k1 left out, as the compare does), the file opened by the
magic `VP2DTRC2`. `VP2S_DECOMP_RECORD_FULL=1` writes the full records again, to see which register differs once a
compact compare has found the record. The compare streams 4 MB chunks. trace-talk: 1390 s to 202 s; all 13 trace
scenes in about 15 minutes.

### The shop (2026-12-19)

A shop is the object at mod003 0x48eee0 (class 168650, 0x168f0 bytes), 0 outside a shop: record 40, a direct anchor
with a class guard. The scene `shop26` warps to map 26's merchant from a late-game state (`past/m26.state --warp
26,-1110,0,-794,270`), opens the Buy and Sell lists and leaves without buying. Its watch found 20 readers (mostly
mod023, the shop overlay); the general record's pad configuration (+14 / +16) has 3 more.

That town also ran 18 readers of the field manager's objects that no earlier scene ran: the watches only know the
scenes they run. And it showed that the +7c object is no plain object: it is a sub-heap, a child of the +78 sub-heap,
whose allocator (main 118320) walks the children at +34.. from guest code. Like +74 / +78 it stays in RAM (record 34
keeps its slot with no anchor). A decomp map sweep (`dsw/dsweep.sh`: every map warped, on against off, in-place end
hashes and poison stops) is the wider net.

### The decomp map sweep (2026-12-19)

`dsw/dsweep.sh TAG` warps to every map of warps.tsv from the map-79 state (64 200 frames) with the decomp on and off
(PAR 2, an exe copy so the build tree stays free), and writes PASS / STOP / DRIFT / OFFSTOP with the in-place hashes;
`dsw/stops.py TAG` groups the stops by moved record (poison 0x80 + index) and recompiled routine, `dsw/mapmask.sh`
bisects one map by move mask, `dsw/mapwatch.sh` runs the anchored watch over chosen maps.

The first sweep (s60): 131 pass, 418 stop, 2 drift, 1 stop with the decomp off too (map 45, a model destination the
port never handled). 405 of the stops were one: the dungeon map panel (class 167200) took its frame origin from the
field manager's +c object (+3c6c, read by mod001 25aa40), poison then, and the port's panel check refused it. The
rest: the render camera from mod001 2a89c0 / 2a1230 / 2575b0, the field camera from 37cf70, the field manager from
367e90. A watch over 22 of those maps gave 16 + 27 more readers (field_manager.txt); the battle step's call of
361f90 is through the table now. One lifter fix came with it: a jump table runs the engine's jump hook after its
checkpoint, as the original (`call.jump`): without it the shop's 4a1180 ran its case in place where the original
stopped the thread there, and the shop26 trace differed.

The second sweep (s62, with those readers): 534 of 552 pass. Two more fixes came out of it.
- Overlay guards. A routine at an address several overlays share is told apart by one word (routine.h). The word
  was picked to differ only from the modules with the same entry word; mod010's word at 48ef84 equals mod008's, its
  entry word does not, and map 1 (mod010 resident) ran mod008's lifted 48ef80. The guard word now differs from every
  other image at that address (vp2_decomp_skeleton.py guard_place).
- Copies across a record's edge. The IOP command sender (13a3f0, native) sends a fixed 4 KB from a heap buffer whose
  tail runs into the next heap chunk, the render camera on maps 78 / 135 / 259 / 262 / 560. The original sends those
  bytes as they are; `guestCopy` (guest_bytes.h) copies each byte from where it lives, and the sender and the module
  transfer use it. The edge check names its host caller now (for nm).

The rest were readers. Maps 158 / 160: the event interpreter read by mod005 48ef90 and five mod003 routines. The
seven drift maps (274 275 326-328 335 343): mask bisection named the event interpreter alone (record 10); its +424..
+430 are read by the map overlays mod011 48eff0 and mod012 48efe0. Map 471: mod003 367ea0, a leaf that returns a
field-manager word which 446b90 hands to 367e90 (the stop showed in the callee), and mod001 222b10. Each of those
maps passes now.

The third sweep (s67, at 92fd178): 551 of 552 maps pass, in-place end RAM equal to the decomp off. The one left,
map 45, stops with the decomp off too (a native model's alpha-test destination, class 154dc0: a port gap, not the
decomp's).

#### Step 5: the event script ops (2026-12-17)

The op table (0x48e2c0) is built at run time: 254 ops of 12 bytes, PS2 member-function pointers {delta 0, -1,
function} (holes at 0x08, 0x48, 0x5d ...), 240 distinct handlers; op 0x6c has its own table at 0x48e070 (29 ops, 24
handlers). Read from a bench end RAM, all mod003. The 234 not yet decompiled are `event_ops.txt` (an override work
list), lifted to `lifted_events.cpp` (19 664 lines, nothing by hand; `linkLiftedEvents`, test
vp2s-bozo-decomp-lifted-events). Some handlers are `entry_` functions (reached only through the table): the lifter,
the sites check and the static scan now read those headers too. Some handlers run on into one of 17 shared tails the recompiler split off as its own `entry_` function
(39fee8, 3adf58 ...): the draft runs it through the function table (`call.runOn`), as the generated code jumps to it.

Then the interpreter itself: its step (3ee288) lies inside 3ee150, lifted with the handlers; the script object's
other methods (3ed000-3ef000) and the helpers the handlers call most (2bff10, 112 calls; 2bedb0; 379cb0) joined the
list: 261 lifted, 570 routines bound. The talk port's call of 3eedf0 became `call.guest`.

Both interpreter objects (the map's at field manager +28, the common one at 58c660) are on the heap (the image ends at
0x549080): they move with the heap-record model, not as fixed records. The 0x80000 snippets (debug `--warp`,
`--battle`, the Einherjar join) stay until then: the handlers read their argument words through the interpreter's +604,
so the words must stay addressable; they go with the interpreter's move.

#### The file table (2026-12-17)

The decrypted file table lives in the CD manager (the system object 0x1c8d00 + 0x17c0, returned by 1010d0) at +17c:
0xc00 first sectors (low 24 bits), the sizes at +317c, a third band at +617c; 0x9000 bytes at 0x1ca63c. It is the
sixth moved record, the first at a fixed address (`kFixed` in moved.cpp: no block id), taken at the first frame.

Readers, found by their offsets from the manager (+17c / +317c / +617c over every module; the other hits were
constants): 11ec40 (boot: decrypts into a buffer, copies to the table), 11e9a0 (file read: the start sector), 11e520
(a file's bytes, size << 11), 119ae0 (the stream loader) and 11e3a0 (a file's start). All five lifted. The language
code's table patches go through `guestBytes`.

How 11e3a0 was found: with four readers lifted New Game diverged though the table's bytes ended equal and no
poisoned sector was ever read. `VP2S_DECOMP_FIXED_RANGE` (moves part of a fixed record) put it in band 1; a watch
(`VP2S_DECOMP_WATCH_RANGE=lo-hi`, new) over the pages wholly inside band 1 (1cb000-1cd000) named 11e3a0 in one run.
A watch over the whole table is unusable: its edge pages hold hot globals and every access faults. The offset search
had missed it because I kept only functions that also used +317c / +617c. The constant-address scan now takes
`--gp` (1d0b70, the threads' gp; start-up's is not found): no gp-relative access reaches the table.

The field file list (mod003 0x482800, 612 records, parts at 0x484e70) is overlay data, laid again at each load of the
field module: it moves with the field loader (step 6).

#### The card image (2026-12-17)

The save writer mod016 49b210 and the reader 49ad10 (both lifted) move the records through the card image, the buffer
at the save object's +2C, with the C library's memcpy:

| image   | bytes  | from / to                     |
|---------|--------|-------------------------------|
| +0x0000 | 0x40   | header: +0 a word from 11f650, +4..+7 per party slot, +C the field map (+AC of [[0x48e048]+8]), +E/+F, +10 0x23f1afd1, +14 |
| +0x0040 | 0x108  | block 1, the general record (0x110 long: its last 8 bytes stay out) |
| +0x0180 | 0x2d00 | block 2, the roster           |
| +0x2e80 | 0x1204 | the inventory ([0x35ec18])    |
| +0x40c0 | 0x1230 | block 5, the battle record    |
| +0x5300 | 0x5530 | block 3, the story block      |
| +0xa840 | 0xa84  | one byte per 16 image bytes: their sum |

memcpy and memset on a moved record are native (`moved::nativeLibrary`): when the record side lies wholly in one record
and the other side touches none, the library runs with no bytes (its return, pc and clock as ever) and the bytes move
on the record's native copy, with no put-back of the other records. This also covers a guest-call checkpoint that stops
before the call: the thread then runs the library from guest code, outside any scope.

A call into a routine that runs decompiled (`runsDecompiled`: bound, its module resident, not skipped) opens no scope
either: it reads the native copy and its own guest calls open theirs. Before, the roster builder 2f8770 (entered with
the roster in a0) kept all five records un-moved for 40-56% of the New Game and card load frames. Now no route or scene
ends a frame inside a scope; the routes do 45 / 51 / 8 copies (New Game / load / save) on the native records.

### Ported (2026-12-17)

| Routine | Address | What it is |
|---|---|---|
| Story::flag | mod003 440be0 | story flag n (1024 bits at +694) |
| Story::fieldVariant | mod003 4404c0 | the field list's first variant + 2 x story +1A0 |
| Story::nearVariant | mod003 440520 | the variant file nearest the field's file (sorted list 486b40) |
| Script::condition | mod003 3ed380 | a condition code's truth: object word, local, story word, story bit, temporary bit |
| Script::value | mod003 3ed6a0 | the same codes' values |
| Script::setVariable | mod003 3ed500 | the same codes written |
| FieldObject::setState | mod003 3f1a60 | an object's state change (previous, arguments, flags, child dropped) |
| Battle::countdown | mod028 3c0460 | a battle's 25 s countdown on the battle record's timer |
| Leader::talk | mod003 415820 | the talk button: the object in front, its condition, its talk line |
| Field::leave | mod003 45d2a0 | the leader's place kept in the story block, the field's objects deleted |
| Story::slotHasKind | mod003 454bc0 | the story's 8 slots (+714): a kind blocked (0x2f) or present |
| SoundSource::start | mod003 3ef2f0 | a field sound, its volume scaled by the sound setting (story +2822) |
| StageLoader::step | mod003 39a8f0 | a battle stage's parts read one a frame once the disc is free |
| BattleScene::BattleScene | mod027 363b50 | the battle scene: handles, the record's timer (1000), camera, a coin for its order |
| BattleScene::step | mod027 363810 | the scene's phases: set up, load, wait, end (a tamper check clears 1fff000) |
| Battle171cf0::Battle171cf0 | mod028 46fc30 | a battle object with the general record's pad buttons (+14, +16, +DA) |
| Pad::actionCode | mod001 2f2970 | an action's button code from the general record's pad configuration |

The story block's layout as the readers show it: +4 the story bits (0x3000), +184 temporary bits (128, cleared by
39fd00), +194 story words, +1A0 the field variant, +694 the story flags (1024), +714 eight slots (8 bytes: owner, s16 id, owned bit),
+2820 (s16) the object states switch, +2822 (s16) the sound volume (percent).
The general record keeps the pad configuration as halfwords, each XOR-keyed: +A / +C / +E / +10 / +12 / +14 / +16
(keys 93ac, a5b5, 1806, 0f47, 63af, 75fa, 5643) and +D8..+E6 (25d2, 095b, 65b8, 1384, d80a, 98a5, 3ace, b4f9); its
+18 holds a hash of +24..+D6 that 30ce70 checks (a mismatch can clear 0x78000 bytes at 9f1000).
The script's variable codes (16-bit, +0x2000 for conditions): 0x0nnn object locals (+428), 0x1nnn story words,
0x2000..0x4fff story bits, 0x5nnn temporary bits, 0xffff the object's last result (+424).

## The build made faster (2026-12-27)

Measured on the same PC with the same 4 compile jobs, while other projects used it too (so times vary by a tenth or so):

| What | Before | Now |
|---|---|---|
| `vp2s-bozo-headless` from nothing | about 40 min (not timed: 9,600 s of work in the build's log without the test programs, over 4 jobs) | 1,030 s (1,161 s before the headers were precompiled) |
| only the plain C++ files (a naming batch) | 814 s of compile time, 115 s of it one file | 210 s at `-O2`, 102 s at `-Og` |
| the converter from nothing | 390 s | 114-143 s |
| the converter, nothing changed | 150 s | 12 s |
| `libvp2s_bozo_game.a` + `libvp2s_bozo_kernel.a` | 2.3 GB | 0.37 GB |

Where the time went:

- `moved.h` defined `g_pages` and `g_objectAt` as `inline`: each of 2,000 object files held a copy (2.1 MB). They are
  `extern` now and live in `moved.cpp`; the code of a guest access is as long as before.
- The drafts were compiled at `-O3` though their plain C++ runs in their place. They are at `-Og`.
- One generated file of 9.5 MB kept one job busy while the others were done: big ones are split at 600,000 characters.
- The three kinds of generated files have their common header precompiled (`vp2s_generated` in `bozo/CMakeLists.txt`).
- The converter started again from nothing each time. `--kept FILE` keeps each routine's result with everything it was
  made from (its draft, the results of the routines it calls, the answers about types it asked for) and redoes a routine
  only when one of these changed; `--settled` writes the files only once the names settle.

`VP2S_CLEAN_OPTIMIZE` is how the plain C++ is optimised: `-O2` unless set, `-Og` in the work tree. Processor time of
three scenes over 2,400 frames, five runs each, least of the five: 36.0 / 39.8 / 44.6 s at `-O2`, 36.3 / 39.1 / 46.2 s at
`-Og`, the end memory equal.

What does not get faster this way: a change to `moved.h`, `guest_access.h` or the engine's headers rebuilds every file, and
the 812 recompiled ones alone are 1,825 s of compile time, 1,942 s without the precompiled header: their own code, not the
headers, takes it. They go when the game no longer needs them. A change to the converter's core also rebuilds the list of
callers (about 350 s, one process).

Eleven routines that 32 proof rounds had passed differed from their drafts over 320 rounds; they are drafts again
(`tools/vp2_clean_unproven.txt`).

## The tests made faster (2026-12-28)

A batch of names changes the text of the plain C++, mostly not its machine code. `tools/vp2_code_prints.py` takes a print
of every plain C++ routine from the object files: its bytes, what the linker fills in, and the constants it uses, with
routines known by address and guard and not by name. What a new build needs is read off from the prints of the last build
that passed:

- nothing differs: neither the proof nor a scene is run (the build must still boot). Batch 212, names only, had its verdict from the
  tests in 1 s; the same check over everything took 45 minutes (batch 211);
- only plain C++ routines differ: the proof takes those alone, over 320 rounds in place of 32
  (`VP2S_DECOMP_PROVE_ONLY=@file`), and the fewest scenes, battles and maps are played that run each of them. Which
  routines a scene runs is noted when its reference is made (`VP2S_DECOMP_PROBES`);
- any other object file differs: everything is played.

Tried with a fault planted on purpose (a timer 1 % too fast in 0x3854f0, the step of an action's sounds): one of the 106
scenes was chosen, and its end memory differed after 38 s. The proof had passed it: over made-up memory the frame's step
read as nothing. Up to 400 changed routines are now proven over eight other fillings and the seven kept memories of real
scenes as well (`VP2S_DECOMP_PROVE_EVERY=1`), which finds this fault in 9 s.

The reference of a scene (the end memory with the drafts) depends on everything but the plain C++, so it is kept, packed,
under the print of the other object files, and made again only when one of them changes.

What this does not see: a routine that no scene runs is judged by the proof alone, as before; the lists that register the
plain C++ are not in the prints (the converter's `--numbers` output is compared for them). All 181 battles and 552 maps
are still for milestones.

## The data typed, first part: records as structures (2026-12-29)

`tools/vp2_clean_records.py CLEAN OUT` runs after the converter and writes the files that
are compiled (`build_usa/bozo_decomp_gen/typed`; CMake falls back to `clean` without them).
`I32[a0 + PartyRecord::hp]` becomes `PartyRecord(a0).hp`, a field with a C++ type.

- 1,297 records with 10,920 fields; 237,242 uses go through a typed field, 9,695 use the
  same place with another type and stay as they were (`PartyRecord::Offset::hp`).
- 748 records have one C++ type for every field. The type of a field is chosen by a rule:
  the one most of its uses have.
- The other uses (`typed/mixed.json`) are, in the biggest groups looked at, record copies
  made four bytes at a time through float registers, vectors moved as one 128-bit value and
  flags read together as one larger number. They need richer descriptions, not other names.
- This is typed ACCESS. The bytes still have the game's layout, and an object is still
  found by its address in the game. Records held as C++ objects come next.

Checked: 106 of 106 jobs, and the hard proof over all 21,338 routines (0 differ, about 42
million rounds, 23 never run to their end).

Second part (batch 278): `typed/records.h` holds every record and every global that some file names, once. A
variable or a parameter used as a record's address is declared as that record (`const PartyRecord v74(v73.record);`,
then `v74.hp`): 15,651 variables and 9,358 parameters, 126,531 uses. A record inside another is a part of it
(1,212 fields; `BattleAttack(v1).flight.speed`), a field read as another type says so (`.as<f32>()`, 4,046 uses), four
floats at once are `.whole()` (7,711). 32,816 accesses are still written as plain addresses. Checked as the first part.

## Results of 32 bits (batch 296, 2026-12-31)

75 functions give an `i64`; 2,115 did, and 4,489 before batch 294. What a call by address gives is an `i32` too, unless it stands
as "site" in `tools/vp2_clean_wide.txt` (29 of 4,220), and what a draft gives ("draft", 2). `i32( )`: 8,135 in the text, were
44,239; `i64` variables: about 9,800, were 23,800; 2,742 more variables are records.

The search is that of batch 294, for results as well: v0 is followed to what set it, through class tables in both directions, and for
drafts through the original's instructions at each way out. A result that is only left over from an earlier call counts as a word.
The converter adds a routine whose own text makes a wide one (8). The proof's stand-in callees give words, so it does not see a
result cut wrongly after a call; `VP2S_DECOMP_NOT_WORDS` notes each result that is no word, in a run.

Checked: proof of 21,964 routines, 0 bad (168 never ran to their end); 18 scenes; 110 jobs. The recorder found 12 calls whose result
was no word: halves of a vector, left in v0 by routines that give nothing, and used by nobody. Two arguments declared i32
(`3dfe30` a2, `3ccf60` t0) hold what their caller never set, as in batch 294. The sweep of 832 jobs has not been run on it.

## Main merged up to 9bd967b, engine 0.7.120 (2026-12-31)

Three things a merge from main can bring that only the tests show:

- **Retired sites.** Main retired about 1,820 more native sites (`bozo/native_retired_sites.h`: NOPs in the shared
  tree). Lifted as the vector instructions they were, they write over what the handler beside them reads (`c->pc`;
  21510c, 216398): 17 of 18 scenes stopped, drafts and C++ alike. `tools/vp2_decomp_generate.py` keeps every one listed
  from `// trigSite` on a native site; the first 353 stay the instructions their routines were proven with. A lift
  should lose no `call.native`: count them against the commit before.
- **Maths that exists twice.** Main's matrix inverse (VU0's program 0x2d0) now rounds every step towards 0 (issue 34);
  `clean.cpp` had its own, rounded to nearest. Two scenes showed it, the proof did not: its drafts ran the engine's
  interpreter, which rounds to nearest as well. All three call `vp2s::invertRows` now, so the proof says nothing about
  that function itself; `vp2s-bozo-inverse-pivot` and the scenes do.
- 4c8fb0 (the battle labels) is a draft for good (KEEPS_FRAME_OF): the fan translations' words there read other
  registers than the USA disc's.

Checked: 18 of 18 scenes, 0 bad of 21,963 routines in the proof (168 never ran to their end), 21 tests (co-op, traces,
moved reads, kept threads). Not checked: the 832 jobs.

## Conversions that say nothing (batch 295, 2026-12-30)

`i64( )` stood 83,015 times in the plain C++, and 18,042 times now. Where a value goes to an `i64` anyway (an argument, a
variable, a result) or is compared with a small number, C++ widens it by itself. The last step of `tools/vp2_clean_records.py`
leaves those out (`tools/vp2_clean_casts.py`). What stays is shifted, joined with other bits, or handed to a template.

Checked: the machine code is the same but for 100 routines, which read their arguments in another order; the proof of every
routine (0 differ), the hard proof of these 100, 18 of 18 scenes.

## Arguments of 32 bits (batch 294, 2026-12-30)

13,473 arguments were an `i64`, nearly all because their routine passes them on whole. 568 are now. Results: 2,115 are an `i64`,
were 4,489.

An ordinary number or an address lies in a register as a word with its sign above it, so an argument that every caller gives
so can be an `i32` whatever the routine does with it. `tools/vp2_clean_wide.py` finds the others, and writes
`tools/vp2_clean_wide.txt`: what is 64 bits wide at its source (64-bit loads and sums, halves of vectors, unsigned words) spreads
through locals, results, calls, and calls by class tables. For callers that are not plain C++ it reads the original's
instructions before each direct call. The converter holds every direct call to the list and adds what does not fit (3).

The proof cannot see an argument cut wrongly: it starts each routine with words. So:

- Values that a routine computes and passes to a call out of it are compared whole there, as before.
- `VP2S_DECOMP_NOT_WORDS=FILE` notes each argument given through the registers that is no word; `tools/vp2_check_wide.py` tells
  those declared `i32`. The first build failed 4 of 18 scenes, and this named the place: `2c61d0`, two 64-bit words of a drawing
  register, from a caller that is not converted. That is why the instructions are read too.
- Left there now: `3ccf60` `t0` and `3dfe30` `a2`: registers their caller never set.

What a call by address gives where no test plays it stays a guess: for the results of such calls, 4,048 arguments would be wide.

Checked: the proof of every routine (0 of 21,964 differ, 168 never ran to their end), 18 of 18 scenes, 110 of 110 jobs, co-op,
save states, moved reads. Not run: the full sweep of 832 jobs.

## One function, one result (batch 293, 2026-12-30)

`absoluteOfFloat` gave an i32 (the mask it worked with) and its number beside it. The analysis of batch 291 now serves v0 as well
as f0 (`Callers.givers`, `ends_of`): where one of the two surely is the result, the other is what the work left there
(`proven`, `gives`). A routine that hands on its callee's result asks the callee only for one that it gives. After calls from code with
no draft, the original instructions tell whether f0 is read (`after_call`); before, it was taken as read.

`spare_f0`: 10,397 uses before, 7,087 now. Functions that give an f32: 980 (were 795); void: 8,158 (were 8,082). About 2,450 still
leave a number beside their result, most of them through places in class tables: 83 places count as giving a float.

The proof does not see a result wrongly dropped: the scenes and jobs do, against references of earlier builds.
Checked: the proof of every routine (0 of 21,964 differ, 168 never ran to their end), 18 of 18 scenes, 110 of 110 jobs, co-op,
save states, moved reads. Not run: the full sweep of 832 jobs.

## What a call left behind is no argument (batch 292, 2026-12-30)

An argument is set on every way from the last call. So a register that holds, on some way, what an earlier call left there is not
passed on to a method that only may read it (`Clean.left`, was: on every way), and does not count as handed on in the callers'
analysis (`given_in`). `spare_a1`, `a2`, `a3` and `t0`: 10,368 uses before, 3,478 now. Parameters: 37,176 (were 39,022).

If the game passes a variable it never set, the proof does not tell; the calls through pointers are to be looked at
(`vp2_check_pointers.py`). One new line there, `2473cc` to `246760`, `t0`: the original does not set it either.

Checked: the proof of every routine (0 of 21,964 differ), 18 of 18 scenes, 110 of 110 jobs, co-op, save states, moved reads.

## Which results are results (batch 291, 2026-12-30)

`spare_f0`, a number left in a register for the caller, stood 14,344 times in the plain C++; now 10,395. 18,813 routines counted as
giving both an integer and a number, because their address is kept somewhere. After direct calls a number is read from 150
routines, at 17 places of the class tables, and never after a call of a pointer from elsewhere. `Callers.floats` now tells which
routines give one:

- A number that reaches a return without a use on the way is for the caller: a compiler computes nothing for no one.
- One that the routine also stores counts for that routine where every way out has one, and is not inherited by those that end
  in a call of it (plain setters look the same).
- A routine with no draft counts if an instruction of the original sets `f0`.
- A call through a table hands one on where most methods at that place give one. Where a caller reads one after that place, the
  method keeps its number, but nothing is inherited.

Rules that failed: "set on every way" (the search for the ground, `422580`, sets none on an early exit), "set on some way" (nearly
all routines do), and judging by address (modules lie over one another).

Checked: the proof of every routine (0 of 21,963 differ), 18 of 18 scenes, 110 of 110 jobs, the co-op, save-state and moved-reads
tests. Not played since batch 285: the full sweep of 832 jobs. The proof cannot see a number wrongly held for unread: the drafts'
run is cleared by the same lists. For that only runs against a reference from an earlier build count, so the test tool must never
replace a reference by the build under test (it did, and hid this fault for two rounds).

## No more parameters than someone gives (batch 290, 2026-12-30)

39,022 parameters; the widest functions have 13 (9 of them). 451 had 15: four particle methods take seven floats, and share a
place in their tables with 634 others. New in `Callers.arguments`:

- What a routine only hands on is its argument if some call that leads to it can have set it.
- The later registers (`t1` to `t3`, `f14` up) count, at a call through a table, for the methods there that read them or hand
  them on in their own class. One call in the game (`2566f4`) sets all seven floats for that place.
- A second base's table goes on from the first one's only where the constructor stores the two in different places of the
  object. In the same place, one is the base class's own.

Checked: the proof of every routine (0 of 21,963 differ), 18 of 18 scenes, 110 jobs (6 of them differ from an older reference
in one word nothing reads, where this build's drafts agree), the calls through pointers (3,358 places; the five left are
registers that the original's caller does not set), the co-op, save-state and moved-reads tests. The first build of it passed
the proof and the scenes with an argument missing; only `vp2_check_pointers.py` told.

## Each function's own parameters (batch 289, 2026-12-30)

The plain C++ functions have 42,883 parameters in place of 155,800; 4 have all sixteen argument registers, 8,329 had. Why they
had them: a call through a pointer was taken to read every register, and so was every routine that ends in one or hands on
to one. What the converter knows now (`Callers.arguments`):

- What a routine reads itself, or gives to one that does, is an argument. What it only hands on to a method is one if a method
  at that place of the class tables reads it, and every caller that is known gives it.
- Routines are told apart by module and address: 2,089 addresses hold 5,862 routines, of different overlays.
- `tools/vp2_clean_call_classes.txt` (written by `vp2_method_slots.py --calls`): the methods a call can reach, where the text
  names the class. It only adds: classes are missing from it, so it never says that an argument is not one.
- Class tables are read whole from where the constructors say they begin, over runs of pure methods and into the second base's.
- `POINTER_CALLS`: the arguments of the library's calls through pointers, read by hand. `VARIADIC`: the printing functions, and
  the call by a member pointer (`145870`). They stay drafts.
- What an earlier call left in a register is no argument, round a loop either.

**The proof does not see an argument that is missing.** It compares what is passed. The first build passed the converter's own
check and stopped 16 of 18 scenes. `VP2S_DECOMP_POINTERS=FILE` notes each call through a pointer with the registers given, and
`tools/vp2_check_pointers.py` holds them against what the routine reads: 12 missing at first, each a fault above. Three are
left, in registers that the original's caller does not set either. It sees only the calls that are played (3,355 places), and
not where a call by a member pointer leads. Direct calls need no such check: the compiler counts their arguments.

21,962 routines are plain C++ (four fewer: `490f30` read memory in another order, printing functions are drafts); 294,191 of
360,175 accesses go by a name. Checked: the proof of every routine (0 of 21,962 differ, 168 never reach their end there), 18
of 18 scenes, 110 of 110 jobs, the co-op, save-state and moved-reads tests. The full sweep of 832 jobs is from batch 285.

## Port code that read where the game's objects no longer are (batch 288, 2026-12-30)

The complete ctest, run for the first time since the build was made faster, had ten failures of 130:

- **The four trace tests were right.** They compare the originals (`VP2S_DECOMP=off`) with the drafts, call by call. The cloth and
  hair of issue #32, merged from `main` on 2026-12-28, read the chains and joints with `memory.hostPointer`: on this branch those
  objects are out of guest RAM and only filler stands there, so which chains were calculated went wrong. The co-op ghosts' ground query
  read the field manager the same way (what that did to a ghost was not measured). All port code goes through `guestBytes` now, and
  `vp2s-bozo-decomp-moved-reads` refuses a new raw read (one that means guest RAM itself says "raw RAM").
  After it: 63.5 million records equal in field, field with a hold, talk and battle.
- The scenes, the jobs and the proof compare the drafts with the C++. **A fault in a handler both share does not show there**; only the
  trace tests and `vp2s-bozo-decomp-check` look at the originals. They belong to every milestone and to every merge from `main`.
- Two controller checks did not link any more, and the build stopped before three timer checks were made (`tests/nothing_moved.cpp`).
- The proof as a ctest ran out of its time: four parts now, 8 rounds, with the classes' method slots and the judged list.

On the build with all of it: the 18 scenes and the 110 jobs pass, the proof has 0 bad of 21,966 routines (168 never ran to their end),
the nine co-op tests, the kept-thread test and the raw-read test pass. The complete ctest was not repeated as one run: its ten
failures were each run again after their fix. The full sweep of 832 jobs is from build 285.

## Co-op on the decompiled game, and threads that kept a save from being made (batch 287, 2026-12-29)

The nine co-op tests were played on this branch for the first time since the retries of batches 283 and 284: eight failed.
The guest connected, but never took the host's state. A state is only saved or loaded while no thread rests inside converted
C++ (it would leave a host stack behind), and five threads rested there in every frame from the boot on. **No save state could
be made either in a game played from the boot.** The scenes, the 832 jobs and the proof do not show it: they load states and never
save one.

- The bodies of seven threads that loop for ever and wait inside the loop are drafts again (`RESTS`): `1076a0`, `107e10`,
  `108720`, `11be70`, `11c550`, `299c30`, `2bdd10`. 21,966 routines are plain C++.
- `tests/test_bozo_kept.py` (ctest `vp2s-bozo-decomp-kept`) fails when a thread rests inside converted code.

**All nine co-op tests pass now**: battle, leaving, four players, player 2 of 3 leaving, the host's cheats, a cheat changed
in battle, own-stick movement, field ghosts, menus. Every machine ends on the same memory. They run on one PC, not over the internet.

The proof of every routine (build 286, 21,973 routines, 42.6 million rounds): two differ, again when proven alone, and both on
random values no real object has. `374940`: an object's method slot holds an address inside the routine itself.
`253560`: the light's picture, a random word after a call, is the address of a hardware register (`10009020`): the draft
can read one, the C++ takes it for a bad pointer. 73 routines never end in the proof. Build 287: the changed routines and the
helpers' users proven again (0 bad of 21,966, 168 never ended), the 18 scenes and the 110 jobs pass. Three scenes that start from the boot
needed new recordings: the seven threads are drafts there now, and drafts and C++ agree. The two drawing fixes came after
those runs; the co-op tests and the pictures cover them.

**Save states made in play**: field, battle, shop, inn and a new game were saved half way, loaded, and played on to the same
end as the scene played straight through: the same memory in all five. (A save waits while a movie plays, by design.)

**The picture of a co-op battle.** Two faults, both of the port's own co-op drawing and there with the converted code off too:

- Black corners: the view's planes are moved out in co-op so that nothing is lost for the other players, so the game marks no
  object as crossing the view (+66), and the renderer, which cut only marked objects, dropped the ground triangles that pass
  under the camera. In co-op every object that can be cut is cut now (`native_models.cpp`). In one battle, 12 of the host's
  220 pictures had such a hole before, none after.
- "Missing portraits": the party panel fades out while the leader walks, as the game does it; the players' labels stayed.
  They fade with it now.

Every milestone plays the nine co-op tests and `vp2s-bozo-decomp-kept` (`ctest -R "coop|decomp-kept"`): the scenes only
load states and would not see such a fault again.

Left of step 11: a session over the internet; each player reading their own language (the host's is everyone's).

## Arguments by their type (batch 286, 2026-12-29)

295,702 of 362,451 memory accesses go by a name (81.6 %, 2,120 more; the total grew by 502 through the way they are written).
No routine was converted or put back.

- Two classes were one: the settings' screen and "the buttons' settings" of its page (`CampPageSettings`, 152 accesses).
- What a camera sees (`ViewVolume`) and the turned box that is tested against it (`TurnedBox`, by separating axes: `212950`).
- A method that returns a record gets the place for it as its first argument and the object as its second. The key tracks'
  curves (`2a5070`, `2a44e0`, `2a6c50`) had the two the wrong way round.
- `takes TYPE from slot N in ROUTINE`: what a method gives back in one routine that asks for the kind first.
- Something to pick up on the field (`3c8ba0`): its item or money, message page, script and story flag.
- By a script, not by hand: arguments that are used only as one place or colour, or as four rows (about 70 arguments).

What still goes by a number is mostly no field at all: words of drawing packets, copies byte by byte, the C library, and
values on a routine's own stack. More names there would say nothing, so this is the last broad pass over them.

Checked: 110 of 110 jobs, and the proof over all 21,973 converted routines (0 differ; 175 never end in it).

## Names by the case of a dispatch, and a clock the handlers moved (batch 285, 2026-12-29)

293,582 of 361,949 memory accesses go by a name (81.1 %, 2,748 more; no routine converted or put back).

- A routine that dispatches on a kind handles another class in every case. `cases TYPE at HOLDER OFF in ROUTINE from-to ...`
  in `layouts.txt` says which, by the address of the case's code. The one use: `2a89c0`, which applies a motion's tracks to the
  scene's objects (345 kinds). The class of each group of kinds was read off the live tracks in seven memory images, not guessed;
  the kinds none of those images holds stay without a name. 974 accesses.
- The rest: the film's bit reader (`1f27e8`), the general record's check (`2c01f0`), the disc drive (`11c550`), the shop, the
  records' screen, the map file's parts.
- The port's particle handler (`22f160`) asks the game to bring the camera up to date and puts the processor back as it was,
  the clock too. A routine that runs untimed counts elsewhere, and that count was not put back: one clock value came out 256
  higher or lower. It is put back now.

An effect whose particles have a width and a height apart gets two numbers for their spread and copies four; the other two are
what the stack held, in the original too. The comparison leaves those two out, for that kind of effect alone.

Checked: 18 of 18 scenes, 110 of 110 jobs, the strict proof of the 57 changed routines. The sweep of all 832
jobs on this build: 827 pass; 5 differ in the corrected clock value alone, from references kept from before.

## Hooks read one by one, jump tables, stops and waits (batch 284, 2026-12-29)

21,973 of 22,755 routines are plain C++; 782 are left. Of those, 352 hold the port's own handwritten sites, about 45 are
system calls and the processor's own state, 44 are shared three-line ends of other routines. (138 more than before; one,
`379100`, went back: it could only be written while a routine it calls was a draft.)

- 74 of the port's hooks were read one by one: what each reads, and what it changes. 12 stay closed
  (`tools/vp2_clean_unread.txt`): they go by their caller, or change a register the instruction does not.
- Unaligned loads and stores in two halves are one load or store; `break` and the loops the game stops itself in are
  `stopsHere`; a loop that waits for a byte is `waitWhile` (in mod001 and later only: `main` waits before mod001 is loaded);
  `ei` and `di` are `interrupts`.
- A jump table is found by the sum its word is loaded from, however far above its address is made: six more routines,
  one with 345 cases.
- The converter's scan takes under 4 GB, not 8: the modules' words are arrays, and what each instruction sets is kept once.

Two routines of the last batch are explained now: `1023e0` takes a 16-byte key in one register, `2c76d0` puts a 16-byte
value aside. The plain form carries 8 of the 16, so both stay drafts. `2e9640` writes one wrong half-word in the proof that is
not explained, though 344 played jobs run it without a difference: it stays a draft too.

One difference of the scenes was looked into and set aside: a glow (`2c83e0`) whose three factors are alike sets the strength
byte of its colour alone and draws by that; the other three bytes are what the stack held, in the original too.

290,834 of 361,949 memory accesses go by a name (80.4 %; the total grew by the new routines and the way their hooks are written).

Checked: 18 of 18 scenes, 110 of 110 jobs, the strict proof of the 1,661 changed routines, and 2,000 rounds over the new ones.
What still differed was judged by hand, a line and its reason each (`tools/vp2_clean_wrong_methods.txt`). 20 of the changed
routines never end in the proof. The full sweep and the proof of every routine come next.

## Functions cut in pieces, jumps, half registers, and the unproven retried (batch 283, 2026-12-29)

21,836 of 22,755 routines are plain C++ (18,789 named, most of them by rule); 284,130 of 349,072 accesses go by a name.
(22,755, not 22,811: 56 of the lifted routines were pieces of 15 functions, lifted whole now.) `main` 0.1.22 is merged.

- A routine that ends by jumping into another, by address or through a register, makes a call of it.
- The upper half of a 128-bit register is remembered through 64-bit results; vector registers live on over calls that
  leave them alone.
- The 140 routines on `tools/vp2_clean_unproven.txt` were all tried again: 85 of them now stay converted. The list has
  68 left: 55 of those, and 13 that this batch's rules had let through.
- `2ead10` and `2eb3a0` stay drafts (`ASKS_CALLER`): their handlers go by the return address. The proof cannot see that;
  11 of 18 scenes stopped on it.

Four faults of the checks themselves, none in the converted code: a jump's target was taken for a call's return address in
another program part; a routine that calls itself could not return in the proof; the time of a routine jumped into was
counted on one side only (a tick of the game's clock); the lanes nothing reads were not set aside with a fresh reference.

Checked: 18 of 18 scenes, 110 of 110 jobs against references made anew (engine 0.7.116), the hard proof over the changed
routines (1,786) and over the 431 new ones with 2,000 rounds. What still differed there was judged by hand, a line and its
reason each: registers a handler or a method does not read, or that an earlier call left over. One new routine that is
played, `11be70`, loops for ever in the proof and is not proven. The full sweep and the proof of every routine wait for the
end of this group of batches.

## Every job played, and routines freed from the port's handlers (batches 279 to 282, 2026-12-29)

21,453 of 22,811 routines are plain C++ (18,511 named, most of them by rule); 269,829 of 326,165 accesses go by a name.

The full sweep (every scene, battle, event and map job) on batch 278 found one real fault the 106 scenes had missed:
`1fbfb0`, whose handler carries a rule of the user's own. It is a draft again. Since then:

- Random draws, half-register reads and the overlay a handler belongs to are known to the converter and the proof.
- A handler that sets one register more says which (`GIVES`); one whose result is only its instruction's is on
  `OWN_RESULT`; those that never look at their caller are on `CALLER_UNSEEN`. Each was read before it was listed.
- An adjuster (a method that moves its object and jumps on) that reaches another routine in each overlay jumps by address.
- A handler that reads `at` is given it (`READS_AT`). The proof cannot see that a handler lacks a register: the first build
  stopped at boot in every scene. The scenes are now played before the full sweep.

Checked: 18 of 18 scenes. Full sweep, 832 jobs: 634 pass, 197 differ from an older reference only in words where this
build's drafts agree with the C++ (clocks and frame counters nearly always), event 507 passes since the tool sets its
known words aside. Hard proof over all 21,453: nine differed, all in argument registers `2e8df0` hands to its number
format, which reads none of them (`tools/vp2_clean_wrong_methods.txt`); 0 of the nine differ with that said. This is what
the jobs reach, not the whole game played through.

## Languages and co-op on the decompiled game (2026-12-31)

All seven set-ups run on the C++ version: French, German, Italian, Spanish, Japanese, the pt-BR translation, and Japanese
voices with English text. Each: a new game from the boot to the first town, then 103 story and castle maps in a hidden window.

- **Searches through all of memory** (`usaSystemFontInRam`, `replaceVoiceHeaders`) go through `guestSpans` (guest_bytes.h):
  the RAM, the heap objects and the moved records each from where they live, in address order. One `guestBytes` over the
  whole RAM stops at the first moved record.
- **Co-op:** the host's text and voices are everyone's; a guest without that disc is refused with a message. In a session the
  disc opens at once, not at the first read, so that every machine lays the files at the same frame. `textTablePending`
  counts the way back to English and a layer prepared before the host's game arrived.
- **Japanese maps 500, 504, 518** stopped on every version: their font lies uncompressed on the disc (`NativeGlyphs::font`).
- **As in the released game:** about 200 Japanese files stay English; the German and Spanish prompts of files 24 and 25;
  event 521's text in the European languages; an empty "Go up" label on map 89 in Japanese.
- **Diagnostic:** `VP2S_COOP_WORLD_DUMP=<stem>` writes the compared moved state at every hash; the first differing bytes name
  the cause.

Checked: co-op between English, French and Japanese machines in five mixes, no desync, identical end memory; the 12
co-op / kept / moved-reads tests. Not checked: battles in each language, a session over the internet.

## Main merged up to 0.1.25 (2027-01-01)

Port changes only: no routine was converted again. Two places needed the branch's own way:

- **Save states.** 0.1.25 writes one more field at the end (an open controller send). It is read before the session's voices,
  which only this branch writes, so a state of the released game loads: it ends after its own last field.
- **The freed particle template** (a Soul Crush's effect data) read its texture's header with `hostPointer`; here it is
  `guestBytes`.

Checked: 30 tests (the comparisons with the original code, co-op, language, models, and those of the files 0.1.25 changed); a
0.1.25 install updated to this version and built again (22 minutes, 4.7 GB); 103 maps and 14 battles started from a save state
0.1.25 made. The tests' first round of those maps was void and was repeated: the state was missing, and a game that cannot open
its state goes on to the title without an error. Count the `[state] loaded` lines, not only the endings.

## Frame cost (2027-01-02)

Game thread's own time per frame, median, hidden window, 0.1.25 / before / after: town 8.1 / 14.6 / 10.6 ms, battle 0x18
8.5 / 13.4 / 10.2, map 493 7.5 / 11.2 / 9.4. Measured side by side in the window: without it, a frame done early waits in
a loop and that loop hides everything else.

- `Frame::waitVblanks`: the turns before the one that stops are counted, not made.
- `moved::at` answers the usual cases from one cache line (`PageSlot::held`); `decomp/access.cpp` holds one function per
  kind of access.
- Calls find their routine in a table by address; main's and mod001's are checked for presence once (`kOverlays`).
- `Call::native` knows the retired sites. Ten drafts whose handler does their vector work no longer do it a second time
  (`DRAFTS_WITH_HANDLER`, tools/vp2_decomp_generate.py); this also took away most last-digit differences from main.
- To compare the whole state: a decomp run's `END_RAM` file `.inplace` against the plain file of `VP2S_DECOMP=off`. The
  plain file of a decomp run holds filler where data has moved out, so equal hashes of it say little.
- Battle 0x18 from a town state runs one frame late from frame 7726 on against the originals: a sound or disc request
  ends a frame later. It did so before this work too.
- **A wait behind a black screen can be shorter.** Plain C++ charges no cycles, so what the original computes for many
  frames takes none here. After the opening movie the first cutscene starts 98 frames (1.6 s) sooner than in the
  original, then runs with that same gap: a map script's checksum of the executable (`422b50`, 1.2 MB) and the memory
  routines it calls. The disc reads are the same, in the same order. Shown both ways from a state at frame 11900: with
  only `mod003::,fn_10` decompiled the next read starts at 11968, with only those original at 12065, as without the
  decompiled code. So pictures taken at the same frame number show other moments past a loading; compare them by scene.
