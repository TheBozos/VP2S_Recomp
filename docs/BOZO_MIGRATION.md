# BozoEngine migration: initial native bring-up

Started 2026-11-06 after VU0 collision-point increment `d99b892`. The existing
PS2Recomp launcher remains the playable baseline. **The Bozo runner is not
playable: it renders native movies, title models and the skip dialogue, but its
gameplay and Logun route remain unqualified.** It is an independent compiled
target, not a replacement DLL loaded into PS2Recomp.

User clarification (2026-11-08): the recent unstable-sky and camera-dependent
lighting reports concern DC, not VP2S. They are not VP2S migration follow-ups.
The earlier VP2S face/shading and general brightness comparisons remain open.

## Build and evidence

### Glow and Soft Focus settings (2027-01-02, issue #48)

F2 > Video > **Glow** (Normal / Half / Off) scales the sum of effects A and B (`native_dof.cpp`, image 6) before it is added
to the frame; Off skips them. **Soft Focus** (On / Off) skips the frame filter (`drawNativeFrameFilter`: blurred copies over
the whole picture, maps 59, 61, 70, 117, 468...), and with it the frame's mirrored alpha. Both are drawing only
(`native_picture_effects.h`), saved in display.ini (`glow`, `soft_focus`); tests: `VP2S_GLOW=0..100`, `VP2S_SOFT_FOCUS=0`.
The depth of field of cutscenes stays. GPU time a frame, scale 3, RTX 5070 Ti, medians of three runs (the cheat "No
bright sky and blur", which skips the whole chain, standing in for Glow Off): map 13 7.0 -> 3.8 ms, map 46 4.2 -> 3.2,
map 70 11.1 -> 8.5 without the glow and 6.4 without the filter.

### First release: the game built from the disc alone (2026-12-11)

A player's build (`tools/vp2s_build.py`, run by RecompLauncher or `Build VP2S.cmd`) has only the disc and the bundled
kit: no Ghidra, no captures, no key file. What the development tree took from elsewhere now comes from the disc:

- **SLE key.** `tools/vp2_sle_key.py`: frequency analysis of every SLE chain on the disc (plaintext mostly zeros), then
  accepted only if every chain decompresses to its size. It equals `build/sle_key.txt` byte for byte.
- **mod027** (battle core, 0x35ec80) is TOC file 1780 (with 1781, the battle interface pack, one read into 0xfb1040).
  mod003 unmasks its first 0x2c0 halfwords before calling the loader 100d20 (3d95e8): `s = s * 0x2844f + 0x7fff +
  0xaa2` from 0x19347, `h ^= (s >> 12) & 0xffff`; the rest is an ordinary SLE chain. Found by dumping the buffer after
  the load (frame 63379: the frame-63378 dump is taken before the load runs in that frame) and re-encrypting it for a
  known-plaintext comparison with the disc bytes; the halfword mask then came from the code at 3d9608.
- **mod028** (0x36d900) is an ordinary archive part (`assets/e/00ecf86040_000.bin`): `tools/battle_modules.py` now
  takes its slot too.
- **Module tails.** `battle_modules.py` cuts every module at the header's end (0x40 + text + data), not at its ctor
  end: the 47 old memory captures still 0x40 bytes short are replaced (mod147: ctor end 7492, image 7552). The
  disc-only extraction reproduces all 325 captured modules (277 identical, 48 with the full tail); generation, the
  105 tests and the scene bench are unchanged.
- **Function maps.** Ghidra's function lists, the SDK names and the entry finder's entries are committed per module
  (`recomp/maps/<module>.map`, 3.4 MB: addresses and names, no game bytes), with the SHA-256 of the module image each
  was made for. `tools/vp2_function_maps.py install` writes the files `vp2_bozo_prepare.py` reads, byte for byte as
  the old pipeline's (`check` proves it on the development tree).
- **The game folder.** `vp2s-bozo.exe` finds its data in `data\` next to it (`bozo/native_paths.h`, else the
  configured build tree) and `disc.iso` there when `--iso` is not given.
- **What a clean install found** (the release zip unzipped under `D:\...\Jeux Été`, built offline with the kit only):
  - `tools/vp2_music.py` loads PS2Recomp's `tools/vu1_lift.py`, outside `git archive`: `make_release.py` now ships it
    with the fork's GPL licence;
  - `Path.resolve()` follows the build's ASCII junctions back to the accented names the native tools cannot open:
    `vp2_bozo.py` uses `abspath`; a CMake cache made with another compiler path is started afresh (CMake otherwise
    drops it with every `-D`, the offline SDL3 / ImGui sources included, and goes online);
  - the glyph `manifest.txt` is read loose beside `glyphs.pack`: staged;
  - the engine opens files through narrow UTF-8 paths: `vp2s-bozo.exe` declares UTF-8 as its code page in its manifest
    (`bozo/vp2s_bozo.manifest`, MSYS2's default plus `activeCodePage`);
  - 18121 textures (4- and 8-bit texels stored as CT32) went through `build/port/vp2s_texconv`, a PS2Recomp-runtime
    helper: `vp2_textures.py` now lays them out with the GS tables in Python; all 10230 converted files are identical;
  - `tools/vp2_encrypted_assets.py` was not in the build (and needed numpy): it now runs, without numpy (one keystream
    per key);
  - three packs existed only as RAM captures: they are mode-4 word streams of the decrypt job (mod027 3698f0: word ^=
    s, s = a s + c), with the parameters of mod028 3ce700 (0x12487 / 0x175d9b: the results screen's texture pack
    00eaf9d800, the mesh pack 00eafa2800) and mod030 514294 (0x2f4b1 / 0xc4b93: a stage's font and textures
    01054e3000). The state comes from the SLZ header (shift 0, so one known word gives it) and the whole chain must
    decode; `vp2_encrypted_assets.py` tries every TOC file the other extractors leave and finds exactly these three,
    identical to the captures.

### Chapter 2: Dipan, and the castle hall's reverb handshake (2026-12-01)

From the Ballistic Rhino's map, the door of map 68 runs the chapter 2 opening
(Alicia asks Dylan for an escort; he calls her Valkyrie), the title "Chapter 2:
Darkness in Dipan", Dipan's streets (13, 14) and their houses, inns and shops,
and the Postern Gate (16), with no stop. Its inner door enters event map 486,
the castle hall, which waited forever on an empty shot.

**Cause.** The scene waits for a sound object (id 0x1a), which waits for the
sound player at 0x1c8d00 to apply a reverb change. The EE sends RPC 0x1b (Csi
server 0x1234 to Csd export 18). Csd's sound thread starts the change through
Csm export 8, which sets a busy flag and clears the reverb work area of core 0,
then core 1, chained on the transfer-end interrupts, then clears the flag. About
two frames later the EE asks with RPC 0x1c (Csd export 19) whether the change is
still running, and sends it again when it is not. VP2S delivers audio completions
at once, so the clear took no time and the answer was always 0.

**Fix (BozoEngine 0.7.5, PR 191).** `sceSdCleanEffectWorkArea` reports its end
after the area's SPU2 DMA time (16 IOP cycles per halfword; mode 7 is 0x18040
bytes, about 21 ms per core) through `LibsdHost::interruptCallAfterWork`, which
ready-completion hosts honour. The hall scene plays on. Pin 0.7.5 (also brings
0.7.3 and 0.7.4): tests 101/101, the 8 bench hashes unchanged.

### Chapter 1 story past the route: Mithra, Dylan, the Ballistic Rhino (2026-12-01)

Played from the tutorial battle to the end of chapter 1's Royal Underground
Path: the Mithra scene, the cave scene, Dylan joining, the guardian-beast gate
and the Ballistic Rhino boss (won, back to map 67).

**How the story runs.** Story scenes are separate event maps (481 Mithra at the
forest cave, 482 the cave talk, 483 Dylan, 485 the guardian beast) that a map's
doorway or exit handler enters with op 0x3a when its story flags allow. The
script condition stack: op 80 pushes a literal, op 4b a variable; op 81 8 is
"!=", 81 11 assigns (0xffff is the condition register), op d jumps when false,
op 07 1 calls a block (offset from the script blob's start). Variables 1000/1001
are only assigned on arrival (the area); story flags gate the scenes (482: 257e,
25de, 25df; 483: 257e, 25de, 25df; 485: 2580, 259b, 25de).

**Debug tools.** `--zone ID` puts the leader in a map trigger zone at the zone's
own floor; `--move X,Y,Z` puts her anywhere (an Einherjar sword placed by
op 0x10, which she examines rather than walks into). `tools/vp2_exits.py` lists
a RAM dump's exits and zones.

**Ported on the way.**
- Map 482's hair strand (the warp-only map of the sweep) also runs away when the
  game enters it itself: the sphere-centre site `239dec` now applies PS2 float
  rules to an exponent-255 or far joint translation, as the object transform
  already did.
- The guardian-beast scene loads module 100 at 0x52e600 (not on the disc's
  archive): captured, added to the inputs and to the gap-entry modules (its
  method at 0x52e890 is reached only through a pointer).
- Earlier the same day: save states wait for a live battle column capture, and
  the chest pop-up element 15fff0.

### Battles start by playing: the Lost Forest tutorial battle (2026-12-01)

- **Run:** `warp/map79_63351r.state` (scratch; the seeded copy, see "VU0 random draws"), headless, no `--battle`.
  Walking the forest (UP / LEFT / RIGHT / DOWN holds from 63400) meets the ghost; the event plays (photon crystal,
  "We've got company!"); Cross every 60 frames advances it.
- **Entry:** the map's interpreter 58c660 runs op 0x38 itself (`VP2S_BOZO_TRACE_SCRIPT_OP=38`): `00040011 01000100`,
  battle 0x11 at stage 4, scripted flags. The tutorial battle against the Skeleton follows.
- **Battle:** played by pad script (move, L3 held for AP, Square / Cross / Triangle attacks, R1 dash) through the
  lessons Moving, Action Points, Attack Range, Attack Mode (hits up to 4, a soul crush), Enemy Attacks, Dashing,
  to Advanced Tactics at 104000 with no boundary. That lesson asks for left analog stick moves per group: pad scripts
  gave only the D-pad (with its stick push), so BozoEngine 0.7.2 (PR 185) added stick-only names LUP LDOWN LLEFT
  LRIGHT / RUP RDOWN RLEFT RRIGHT. With them (scratch benc/stick.txt from 86000: split, stick moves, switch groups,
  dash, AP, attacks) the tutorial ends ("This battle is for real now!"), the Skeleton falls, the forest event plays
  ("So what exactly did we just fight?"), and walking on starts the next battle (Bullet Beetle, "Grouping" lesson)
  by itself; the blind script loses it: GAME OVER, then the memory card Load screen.
- **Pin:** 0.7.2 (0.7.0 + 0.7.1's sysclib / destination alpha test + PR 185): tests 101/101, the 8 bench hashes unchanged.
- **Harness note:** a state chained from `map79_63350.state` (before the random field) stops at the first draw
  (4a429c); start from `map79_63351r`.

### BozoEngine from its releases, not a submodule (2026-12-01)

- **Pin:** `cmake/bozo_engine.json` names BozoEngine 0.7.0 and the SHA-256 of `BozoEngine-0.7.0.tar.gz` (hashed here
  from the download). 0.7.0 is the old submodule commit `8c319c7` (PR 182) plus its version line.
- **Fetch:** `cmake/bozo_engine_fetch.cmake` (TMB_Recomp#121's scheme, paths adapted) downloads the release into
  `external/BozoEngine` with its hash checked, stamps `.release`, and does nothing while the stamp matches. An old
  submodule checkout there stops configure with a message to move it away. `bozo/CMakeLists.txt` includes it unless
  `VP2S_BOZO_ENGINE_ROOT` names another tree (`tools/vp2_bozo.py --engine`); the IRX fixtures follow that root.
- **Proof:** a clean clone with no engine folder and the old submodule build, same code otherwise: the 8 bench scenes and
  a 12000-frame boot route (`VP2S_BOZO_SEED=1`) end with byte-identical RAM. Tests 101/101 (the key check needs
  `build_usa/native_bootstrap/live.bin`, absent from a fresh clone, in both builds).
- **From now on:** an engine bump moves the pin to a newer release; unreleased engine work builds with
  `VP2S_BOZO_ENGINE_ROOT` at a local BozoEngine checkout.

### Victory sweep: what runs after a battle is won (2026-11-28)

- **Sweep:** every scripted battle and encounter, strong party, undying, enemies at 1 HP (`VP2S_CHEAT_WEAK_ENEMIES`).
  - 41 of 181 battles reached the field again.
  - 120 still fought at frame 72000. The test pad script often never reaches the enemy, or a tutorial box waits for
    input (0x11). That is a limit of the script, not of the port.
  - The rest stopped at the boundaries below.
- **Test-only `VP2S_CHEAT_DEFEAT_ENEMIES=1`:** live enemies drop to 0 HP under their HP checksum, with no menu entry.
  - The game's own death check and victory flow then run without the party reaching the enemy. Encounter 0x71 returns
    to the field this way.
  - Bosses such as 0x23's Wyvern keep fighting; not looked into yet.
- **48571c (mod028, 11 battles), `nativeBattleUnitFrame`:** a unit's quaternion goes through VU0 program 0x720, and
  its rows stay in vf8..vf10 across a method call. They are composed with the object's rows at `[+208] + d0`, as
  `nativeBattleBurst` does, B3 being the vf0 row the CPU stores at sp+e0. The optional pull before it
  (`sp+100 -= [513860] * f20`, MULAw / MSUBx) is ported too.
- **5330a8 (mod137, battles 0x34 / 0x4c, encounter 0xe1), `nativeSlotBlend`:** a lerp,
  `vf5 = A (1 - t) + B t` (MULAx / MADDx, xyzw) with `t = +17c4 / +17c0`. The words are checked because the slot is
  shared.
- **Jump to 0x5431b0 (18 battles):** slot-0x542a80 module mod275 (0x880 bytes) was not captured. It is now captured,
  wrapped, put through Ghidra / sdk / entries and registered.
- **Missing mesh packs `01060c8c00_000` and `01059a3e00_000` (victory models):** both come from disc file 2592, whose
  encryption neither `extract.py` nor `vp2_archives.py` opens. No pack key decodes its table.
  - They were captured with `VP2S_BOZO_CAPTURE_ASSETS` and converted with `tools/vp2_meshes.py`.
  - The offline route for file 2592 is still to be found (found 2026-11-29, see "Disc file 2592 offline").

### Static site audit and the battle module sweep (2026-11-29)

User: "Can't you find all that are not supported yet and implement them directly?" — then "Hand-port, battle first".
- **Audit:** `VP2S_BOZO_SITE_AUDIT=<build_usa/bozo/images>,<out>` on the headless exe loads main.elf, then each overlay's
  segments in turn, and offers every `native` site of its `.externals` to the handler chain with a blank CPU record. A
  site no handler takes is written to `<out>`; `<out>.taken` names the step and what it threw. A handler that recognises
  a word but only accepts its known callers still counts as taken (e.g. the leaf tests 1f6be0 / 1f6e10 refused the
  battle ray walk's route through 1f6eb0 until it was added), so a taken site is not proof it runs everywhere.
- **Before:** 6298 of 29401 sites open (4756 outside stubbed functions, in 968 functions; 1473 straight blocks but only
  267 distinct word sequences).
- **mod028:** 532 -> 15 open. Ported: the ray-tree walk 4a6030 (+ basis row, leaf route), solver 490f30 (the grab's
  twin: vf8 of 4944e0, vf30 - vf6 of 490570, guarded unit vectors), sphere walk 4a56e0 (spill snapshot), 4a84d0
  directions, 4ad210 integration, 490e00 contact, 484130 attached matrix (program 0xe4), 4833b0 unit step (4ab9a0's
  vf12 is now kept by nativeVectorTurn), 44d3c4 register spill, 4a4e30 object point, 48ab60 sample loop, marker
  projections 501xxx / 467980 (camera rows kept from their loads), jitter offsets, 44c0f0 packed quaternion (ITOF15,
  w = sqrt(1 - |xyz|^2)), small blocks, ten random draws, idiom distance24b. Left: 47a910 / 47ccf0, whose draws run
  natively (taskColourMesh / taskFlashMesh), so their VU code is not reached.
- Checks: ctest 99/99; the 8 bench scenes end with the same RAM hashes as before.
- **Battle effect modules** (mod036 / 037 / 039 / 042 / 044 / 045): all open sites closed, no new arithmetic: they are
  compiled copies of ported code. Their 144-site function is mod003 3fbbe0's emitter step (nativeBoundsFold now accepts
  each copy by prologue + jr ra); 51b2a0 / 51a2e0 are the slim emitter 291140 (nativeRowEmitter maps them, +28a160 /
  +2891a0, its helpers 51bae0 / 51bc70 / 51ab20 / 51acb0 retired like 2994b0 / 299640); 51ab50 / 519b90 are mod001 27a650
  (open there too, now nativeParticleIntegrate27a650). Game-wide open: 5781 -> 4049. ctest 99/99, bench hashes unchanged.
- **mod001** (f3d6485, 9cae79f): live open 1106 -> 16. The audit filter now also drops stub functions by their real
  range (1f82c0 box pair) and bodies the native mesh path or kernel patches replace (218220 / 236bc0 skinning, element
  methods 218600 morph, 2a03b0 env map, 2a1a40 colour scale, 29cfe0 UV scroll). Ported: the program emitter's orbit
  (+108) and spin (+132 = 2), five more 27a650 integration copies (now a copy table) and mod003 40f790, nine retired hook
  helper copies, mod003 bounds-fold copies 3f86c0 / 3ff190 / 4026b0, leaf boxes 290dd8 / 2910bc, hit sphere segment
  1f6a40, grid ripple 21bff0, sines 211ec0 (common-math programs 0x13d / 0x143 / 0x14f: an upper op reads the I value
  from before its own pair's LOI, so the first term is q c11, as listed) and slerp 215460, force fields 224b38 / 224c44,
  the context restore 223a30 (retired), bases 20c890 / 2a0cb0 (0x830), transposed rows 210adc / 206b20 (0x3e), quaternion
  programs 215e40 / 2156f0, idioms qmul, qpair, qpairdiff, qpack (gap per idiom). Left: 2a0a20, the env-map element's
  +30 (program 0x14e of the 31391c image, a variant of envMesh's 0x870); no caller of +30 has been seen.
- Testing lesson: build all targets before ctest (a run after building only the headless exe used stale test binaries).
- **mod003** (eb54c9c): live open 628 -> 0. The field module's physics library: object pair walks 36f400 / 36fc40
  (spill table, basis rows), geometry leaves 369620 / 369710 / 369760 / 369530 / 369e40, the spin RK4 369f40 (its first
  stage reads vf1 where the others read vf14: the caller's last dot3 block left it, kept by noteDot3), contact velocity
  36a630, triangle overlap 36ef60 + leaf 36eee0, quaternion RK4 371440 (37210c re-reads body+b0 for vf5), 44f050
  integration, 35f280's row points (410da0 now stores to a1), leaf boxes 44e6f0 / 360ac0 / 35fa00, idioms cross3 /
  summul2. Fixes on the way: 27a650's range bound, retired helper words matched by address and word (copies share
  addresses). Game-wide live open: 160 (mod164 27, mod068 18, mod001 16, mod028 15, mod010 15, small ones). A timing
  dip during this work was the PC: an older build measured the same.
- **Small modules** (final round): live open 160 -> 0. 24 random draws (mod068, mod112, mod152, mod169, mod194, mod202,
  mod214; an a1 target reaches the object's +28 getter, which takes a0 only), camera projections in mod211 / mod166
  (battle marker handler), mod164's copy of the 4ad210 integration, mod147's blend, idiom addsub3 (mod189 / mod132).
  Counted as not reachable, with the evidence in the audit filter (scratch audit/live.py DEAD): main 100910..10092c (the
  bootstrap patch jumps 100908 -> 100930), mod028 47a910 / 47ccf0 (drawn natively), mod010's marker rows (claimed once
  its first row ran: a blank audit cannot see it), mod001 2a0a20 (the env-map element's +30: the element lists' only
  walker, mesh owner 2188d0..21a628, calls +10 / +18; every other virtual +30 site acts on another class).
  Result: no live unported VU0 site in any of the 167 module images. ctest 99/99, bench hashes unchanged.

### Pack overlays in the static audit (2026-12-11)

User: "how many are left?", then "port them". The pack overlays built in since ea5961b (2026-12-03) had added 810 open
sites (197 functions, 43 distinct site sequences); none had been reached by the map, battle or user-party sweeps.
- **mod038 (module 0x26, slot 514080), 596 sites:** compiled copies of resident mod001 functions (a battle state holds
  mod001 word for word): emitter steps 2779e0 / 2847e0, particle integrate 27a650, slim / plain emitters 291140 / 2929e0,
  helpers 245540 / 2456d0 (twice) and 284050; plus mod037's linear step (nativeLinearEmitter, 0x390 higher). Found
  offline by function body (jumps, branch offsets, lui and gp / at immediates masked; scratch audit/twin/twin.py).
  `kResidentCopies` (main.cpp): a site in a copy runs its original's port, with the entry and return address shown
  translated and mapped back. The whole copy is compared with the resident original once per load (eight probe words
  tell a reload), so another overlay at these addresses, or mod001 gone, stays unported.
- **Random draws, 21 small modules (mod051 .. mod267), 80 pairs:** nativeRandomNext. Each target register is read only
  by mtc1s before it is written again, a return, or a call that does not take it (every path, scratch
  audit/twin/rcheck.py); mod258 541360 passes a1 to the +28 getter, which takes a0 only (as mod112).
- **Twins in other overlays:** mod193 / mod238 = mod137's blend 533050 (sites 0x8180 / 0xb600 higher), mod256 = mod166's
  marker projection (0xb600 higher). mod052 / 067 / 082 / 097 (+0 / +3c00 / +7800 / +b400): a new blend in
  nativeSlotBlend, vf1.xyz = A k + B (1 - k) with A's w, stored to sp+60 and sp+50.
- **Result:** live open sites 0 again (2010 listed = the known stubbed / dead / state-gated code). ctest 105/105, the 8
  bench scenes end with the same RAM hashes.
- **Run in the game (2026-12-11):** the slot-514080 pack modules are battle STAGE packs: `--battle ID,STAGE` reads disc
  file 1781 + STAGE (stage 0 = the map's own, 1785 on map 79), so module 0x26 = file 1800 = stage 19 (a rainy swamp).
  Every sweep so far used one stage per map, which is why none reached it. The static audit cannot see the particle
  driver's class check (native_particles.h particleClass): stage 19 stopped there three times, for its producer classes
  179050 / 179b70 / 179700 (178ce0's and 178870's layouts, the same producers). With them: battle 0x18 on stage 19 runs
  to 67000 with attacks, 5.7 M native calls in module 0x26 (linear step copy, copies of 284050 / 2929e0 among them), and
  matches PCSX2 (Coriander card + pcsx2_warp_pnach.py B:0x18,19 L3; mean luma 44.5 vs 45.0).

### Map-change stalls, the sound's crackle and the tutorial battle (2026-11-29)

- **User report:** fps drops on every map change, and the sound crackles. Measured: a warp 79 -> 13 had load frames of
  47, 29, 22, 91 and 31 ms. The sound is made on the game's frames, so a 32 ms speakers' queue ran dry for 93 ms.
- **Cause (`VP2S_BOZO_SITE_COUNTS`, two runs ending before and after the load):** native sites cost 198 ms in those 9
  frames. About 40 sites of the object matrix code (2492ac..249378) and other blocks inline in
  `nativeMathInstruction` (1fc6dc.., 211fb8.., ...) took ~2700 cycles a call: an inline block has no named
  sub-handler, so the site cache had nothing to call directly and every visit walked the whole cascade.
- **Fix, `mathInline`:** a site the inline blocks handle is cached with `mathInline`, the cascade with its named
  sub-handlers skipped (they declined the site before; the stateful ones stay off the direct path). The 9 load frames
  went from 198 to 72 ms of native sites, the worst frame from 91 to 26 ms. Every scene is faster: on the 1500-frame
  bench (start-up included) map 79 10.4 -> 6.8 s, map 13 12.1 -> 8.8 s, encounter 0x89 17.1 -> 13.2 s, battle 0x18
  13.1 -> 11.5 s. End RAM is identical in all 7 bench scenes, and `VP2S_BOZO_SITE_VERIFY=1` finds no claimant
  mismatch (bench `D:/BozoScratch/VP2S/perf/scenes.sh`).
- **Speakers' queue 64 ms** (`AudioOptions`, the engine's default 32). The hidden window now models the queue for
  32 / 48 / 64 ms (start and drop rules, drained in real time) and prints the milliseconds missing. On the warp: 17.3 /
  0.6 / 0.
- **Diagnostics:** `VP2S_BOZO_SLOW_FRAMES=<ms>` lists frames slower than that, with cached and cascade site calls;
  `VP2S_BOZO_PROFILE_TO=<frame>` ends the profile window.
- **Tutorial battle stop (user's play, frame ~10700): mod030 515224, `nativeTutorialProjection`.** Camera rows at
  *(*(*36d880+80)+18) in vf1..vf4, the point from mod028 3fe460 (a getter, no COP2) in vf5, program 0, vf6 to
  sp+180. Not reproduced here (the user's route from boot); the words and the frame are checked.
  The user's next stop, 515460, is the same function projecting its markers with the same rows: loops 515348..515534
  (515460/51546c/515470/515478) and 515578..5158d4 (515810..515828), point sp+150, result sp+140. Nothing between
  writes vf1..vf4 (214100: vf12..vf19; 215870's programs 0xce / 0xe4: vf6..vf17, vf31; the rest no COP2), so the
  rows stay after a store. Reproduced from the user's F5 state with L3 presses: 4 passes, SITE_VERIFY clean.
- **Stale checks fixed:** `vp2s-bozo-update-point` / `query-point` still expected NaN, denormal and far inputs to be
  refused; since dd6ed52 they take PS2 float rules.

### Disc file 2592 offline: the victory models (2026-11-29)

- **What the file is:** 595 voice sequences (tag word + 'SEQW', 'WAV ' and 'LIP ' chunks, decrypted by the battle
  core's job 3698f0 mode 4 with a key looked up from the tag) and, between them, 54 pack items, each a sequence and a
  victory model chain. The model packs captured at run time all come from these items.
- **How the game opens an item (traced on battle 0x2f, frame 66359):** the read is sector 0x20c138, 0x220 sectors
  (`VP2S_BOZO_TRACE_DISC=<lo>-<hi>` logs reads in a sector range). mod030 4e9ba0 XORs the first 13 words with
  `s = s * 0x10c7a5 + 0x561f` from 0x176a. mod027 366a30 then unmasks the 8-byte header with one of 39 pairs the game
  builds at run time (pointer *0x36d8d8), takes key = byte 5 ^ 0xea and decodes the table as for any pack. 365f70 /
  366170 decrypt the members with the pack stream cipher. Found with `VP2S_BOZO_WATCH_LIB=<address>` (the word checked
  at each library call) and then a scratch watch around indirect calls.
- **Offline:** `tools/vp2_archives.py` (LAYERED_FILES, outer_layer, layered_items) scans the file's sectors, undoes
  the outer layer and finds each key from the table, as for the other packs (the run-time masks are not needed). It
  writes 54 model chains. The 10 packs captured earlier come out byte-identical, and the other 4691 files the tool
  writes are unchanged. Only file 2592 has such items (files 2580..2599 scanned). Test: `tools/test_vp2_archives.py`.
- **Meshes:** 46 new `.msh` files; the 8 already converted from captures match. Battle 0x2f runs past its model load.
- **Capture fix:** `VP2S_BOZO_CAPTURE_ASSETS` skipped a part only when a `.pack` or `.bin` of its stem existed, so it
  saved 67 `.bin` copies of parts `extract.py` had written as `.rmac`, `.lctp` and the like. The texture index then
  listed one twice ("duplicate native texture manifest copy"). It now skips any extension; the copies were moved out.

### Real-hit sweep: the six `=2` stops settled (2026-11-29)

- **Method:** the six battles left by the second round ran with `VP2S_CHEAT_DEFEAT_ENEMIES=1` (0 HP, no fallen flag),
  so every death comes from a hit that lands. Pad scripts that keep the party moving and reach the leader: time in a
  VP2 battle runs only while the party moves, and the battle ends on the leader's death, not the minions'.
  - Walk up, then attack (0x35: the Troll Chief at the top of the stairs).
  - Weave left / right with SQUARE + CROSS after each step (0x89's flying Hresvelgr, 0xb5, 0xa3).
  - Mostly up with a turn every seventh step (0x46 left, 0x8f right).
- **Result:** all six win and return to the field. 0x35 / 0x89 / 0xa3 / 0xb5 / 0x46 never reached a boundary, so
  their `=2` stops (collision leaf 2204c8, particle draw input 22f160, 411de4) were cheat artefacts as assumed. 0x8f's
  real fight met three new sites, now ported:
  - **411de4, `nativeContactCentreLeftover`:** after 1f7b80(sp+310) returns > 0 the caller stores vf10 to sp+330 and
    reads x / y as a position. vf10 is what the contact point's general path leaves, its second centre (out[1]), now
    kept per runtime with the callee's sp. Modes 3 / 4 / 5 (other paths) and another call frame are refused.
  - **44d340, in `nativeParticleStep`:** a fifth emitter step class, 3652d0's integrator words with each load pair 8
    bytes earlier: `p.xyz = (p + 0) + v * dt`, dt from *35dee8.
  - **44cb30 and 38ecc0, in `nativeParticleBox`:** the point joins the driver's vf26 / vf27 box. Frames 0x40 and 0x60,
    emitter in a0. validateEmitter accepts both frames.

### Victory sweep, second round: defeat cheat and fallen enemies (2026-11-28)

- **Re-sweep with `VP2S_CHEAT_DEFEAT_ENEMIES=1` (the 140 battles that had not reached the field):** 74 returned to the
  field, 51 still fought at frame 70000, 15 stopped on the port.
- **Why 51 still fought:** their enemies sit at 0 HP with an empty bar but stand. VP2 runs an enemy's death on a hit,
  and the sweep's pad script often never lands one. `VP2S_CHEAT_DEFEAT_ENEMIES=2` (test only) also sets the enemy's
  fallen flag 0x0020 under the flags checksum `+14 = +1c ^ (+04 ^ (+62 + +30))`, the reverse of the undying cheat.
  Battle 0x30 (Kraken) then wins and returns to the field.
- **485950 (battles 0xc2 / 0xd6), `nativeBattleMirrorPoint`:** `{b - (a - b), b.w}` with a = the matrix translation
  at s2+90 (w 1), b = sp+100; two SUB.xyz, ps2f in listing order.
- **4948a8 (encounters 0x38 / 0xa4), in `nativeBattleGrab`:** the ray's direction `{-n.xyz, 1}` from the plane at
  sp+70 (MULw.w, SUB.xyz from vf0), stored to sp+80 before 4944e0. A path the first victory sweep never reached.
- **227e0c (battles 0xba / 0xbb, weak or 0 HP enemies), `publishFullPoint`:** far / exponent-255 / denormal inputs
  now take PS2 rules (MULAx / MADDAy / MADDAz / MADDw in VU words), each matrix logged once as `[vp2s:ps2-rules]`
  with its point. Where logged, the matrices were clean rotations and the points (scratchpad) far: x / z near
  1e36 or words like `f137d3f9 f148b7f9 f150abf9`.
- **Result (`=2`, 66 battles):** 60 back to the field, including every battle stopped above. 6 stop on new inputs
  (collision leaf 2204c8: 0x46 / 0x8f; particle draw input 22f160: 0x89 / 0xa3 / 0xb5; 411de4: 0x35). They and the
  far points above appear only with `=2` (the same battles ran clean at 0 HP alone): a death forced without a hit
  most likely spawns its effects at a hit position never written. Treated as artefacts of the test cheat, not
  ported around; a real hit-based sweep is the way to settle them (done 2026-11-29: confirmed for five; 0x8f's
  real fight needed 411de4, see above).
- **Jumps to 0x53e3f0 / 0x543060 (encounters 0x20 / 0x8f):** modules mod221 (slot 0x53d800) and mod278 (slot
  0x542a80) captured from end RAM (`sw3/modscan.py`) and registered.
- **Six more victory models** (`0105b8f700`, `0105c74c80`, `0105e32200`, `010638b580`, `0106c12e80`, `0107672280`)
  were captured by `VP2S_BOZO_CAPTURE_ASSETS` and converted. Their textures need the texture index rebuilt
  (`tools/vp2_textures.py --assets build_usa/extract/assets --index build_usa/vp2_texture_index.json --out
  build_usa/vp2_textures`, after moving the old index away) before regenerating; otherwise the model stops on
  "requires offline conversion/load provenance" (battles 0x2f / 0x73).
- **Particles (encounter 0xd7):** points with tag 0x20004000 (PRIM 0: neither fog nor ABE) are admitted, written
  opaque like the other points without ABE.
- **Shell redraw with routine 40 (encounter 0x1d, routines 8.12.40):** admitted. 40 writes the 12-bit UV row the
  shell steps read, the redraw starting from those UVs; 20, 26, 36 and second passes stay refused.

### Hair-chain stops: the game's runaway tips, PS2 float rules (2026-11-28)

- **Cause (Phantom Lurker, battle 0x4f; real and launched encounters alike):**
  - the chain owner (class 16f780, 16 nodes) has 4 pinned roots (type 1, nodes 0..3) and 12 dynamic nodes;
  - its constraint lists tie roots to level 1 (0..3 to 4..7) and level 1 to level 2 (4..7 to 8..11), but nothing ties
    the 4 strand tips (12..15), whose records have no list;
  - the update computes a joint's local as (parent world +90)^-1 x node (1fcfc0, the parent's method +68 returns
    +90), but the joint's transform (248fc0) composes it with the parent's +d0;
  - the parents' +90 carries their bone pivot (attachment +110 from +1d0 / +1e0 / +1f0, e.g. z -18.5), so the round
    trip node -> joint local -> joint position (1fe840) does not close. The tips are pushed every frame, the bone
    aim follows them, and they run off to the largest floats within about ten updates;
  - segments 1..11 keep their lengths throughout.
- **Port checked against the original, all matching:** 216d60, the rowpoint idiom at 1fcfc0, the pair constraint,
  the step integrator, the velocity update (factor 1 - min(1.9, +1c)), micro 0x728 (position W column from xyz only),
  method +20 (a plain store), the attachment product at 249318 and the object transform's composition orders.
- **Effect:** none visible. The captures with the tips past 1e10 show the Lurker drawn normally, so a PS2 carries
  the saturated words along. Only our natives refused them:
  - the object transform 249180 (objectWorld);
  - the force field's range test 1fbb00 / 1fbb40 / 1fbb88 (nativeRangeTest).
- **Fix: PS2 float rules there.**
  - When an input has an exponent-255 word (or, for the range test, is out of the host path's range), these natives
    compute in ps2f words in the host path's order instead of refusing.
  - Every other input keeps the host path bit for bit (regress4 unchanged).
  - tests/bozo_world_main checks an exponent-255 position.
- **Result:** all 11 hair-chain rows run to their frame limit, 0x23 x2 included (no longer an artefact). The atlas
  stands at 172 of 181 clean; the other 9 are instant-kill party falls.
- **The chain's collider transforms too:** the six full-transform sites (mathBlock53: 1fb418, 1fb610, 1fb8a0,
  1fbdf0, 1fbe90, 1fbf9c) take the same rule. NaN-pattern, denormal or exponent-255 words and overflowing products
  are now computed in ps2f words instead of refused. tests/bozo_bones_main checks four such cases against ps2f.
- **Map sweep:** maps 32, 47 and 482, the three "warp-only" maps (user decision 2026-11-25), were the same runaway
  hair chains. All three now run clean: **552 of 552 maps clean**.

### The hair-chain stops: investigation (2026-11-27)

The case is encounter 0x4f, Phantom Lurker, started from its own dungeon (map 137). The chain node is d92fe0, its parent
d92db0, its owner da6260 (class 16f780, 16 nodes) and its model root 8819e0.

- **Not frame pacing.** The battle's dt is clamp(vblanks since the last frame, 1, 4) x speed / 60, written at 36ca88.
  - Counts are 1 on almost every frame, with rare spikes (4, 7, 11, 12, 14 before the clamp).
  - Holding the count at 2 or at 1 (VP2S_BOZO_DEBUG_BATTLE_VSYNCS) still blows the chain up; only the frame moves.
- **The order, all game code, frame 63737:**
  1. The enemy is built with its root at the origin.
  2. The chain initialises from that pose (ra 1fed14); the parent's world tx is about -85.
  3. Battle unit placement (3b7f.., ra 3b8074) sets the root to (1300, -65, 1200), through the model's method +20.
  4. From frame 63738 the parent's own transform (ra 248ff8) is about 1400 units from where the nodes were left. The
     chain's bone aim turns the parent toward its far nodes, its orientation swings every frame, and the update
     diverges.
  The object transform 248fc0 is a lazy dirty-flag update (+50 / +51 / +61, the parent's +64 first). The port replaces
  only its two store sites, so the order is the original's.
- **The game has two ways to absorb such a jump:**
  - **Base chain reset:** owner +1c set (the update skips while the owner's actor +34 has a +6a flag in 0x59). The
    next update then snaps every node to its joint (1fd1a8..1fd23c). This owner's actor is 0 and +1c stays 0.
  - **Battle owner mode +6c** (class 16f780, update 3d5a00): 0 updates, 1 / 2 blend, 3 frozen, 4 resets (every node to
    its joint, then 0). The chain command function 43dab0(model, command, arg): 0 freezes (mode 3), 1 turns a
    frozen chain into mode 4, 2 / 3 / 4 set modes 0 / 1 / 2. 0xa / 0xb set the model's +61 / +62. 29 call sites
    pair a freeze with an unfreeze (3e3884 / 3e3624, 3f372c / 3f3264, 41c8c4 / 41cc58, wrappers 43da90 / 43da60, ...).
  - In this battle the owner's mode is written once, to 0 at construction, and never changes, so no command reaches it.
- **Not the launch form either:** the launcher now also takes an encounter's 0xff form (a one-entry inline
  formation, --battle 0x4f,0,0x060000ff). It blows up identically.
- **A real encounter on map 137:** walking into the ghost runs the enemy's own op 0x38 (inline table, default 0x4d).
  The battle drawn was 0x4d (Tear Soul) on every seed tried, so it does not separate the cases. Forcing 0x4f by
  poking the table and the enemy's drawn ids (+984 / +988 of objects 690150 / 690b10, class 15f030) still gave 0x4d:
  the record has four groups and the choice among them was not traced.
- **Open:** whether a real 0x4f encounter (or the PS2) issues a freeze / unfreeze for this enemy. The next step is to
  trace the group choice so a real encounter can draw 0x4f, or to find which 43dab0 caller a battle start uses.
- **Real encounters (2026-11-28), map 137, walking into the ghost (class 15f030, objects 690150 / 690b10):**
  - The battle id is at +18 of the transition object (class 15d5d0, +4 / +8 its methods' words 15d5ec / 15d600, +14
    the touched enemy). Poking the enemy's drawn ids (+984 / +988) to 0x4f makes the real encounter start battle 0x4f.
    It runs clean to frame 70000.
  - Its enemies are not the launched 0x4f's, though: Tear Souls and an Electrical Chip, 5 chain owners, none with 16
    nodes. The launched 0x4f has 17 chain owners, among them the Phantom Lurker's. Poking the counts (+994 / +995,
    arg1's top byte, the entry counts) did not change the formation. A real encounter's enemies follow the touched
    enemy, not only the battle id.
  - A real encounter's enemy is placed the same way (built at the origin, then moved by the same placement code,
    ra 3b8074), about 480 units here. Its chain (owner dd0e10, 6 nodes, +24 = 0) survives. Later in the battle the
    unit's state 11 (state step 41e6d0, table 5103d0) freezes it (3e3750: command 0, mode 3, frame 64301), and the
    unfreeze (3e3550) resets it (mode 4, frame 64758).
  - So the launched Lurker formations (16-node chains with +24 = 0.2, placed about 1800 units from the origin) may
    not occur in real encounters on that map. That is still unproven for a map whose visible enemy is a Lurker.
- **A real Phantom Lurker encounter stops the same way (2026-11-28): not a launcher artefact.**
  - **Setup:** warp from the map-79 save to map 137, with the ghost's encounter record patched before it spawns
    (VP2S_BOZO_DEBUG_POKE 9b330c..9b332c: every id 0x4f, every count byte 6), then walk into it (touch.txt).
  - **What decides the enemies:**
    - the visible enemy draws its battle when it spawns, and that draw loads the battle's enemies; patching +984 /
      +988 later changes only the battle number;
    - the entry's count byte picks the formation: 4 gives {Tear Soul x2, 18dc60 x2} or {187210, 18dc60 x3};
    - 6 gives {187440 (Phantom Lurker), 18e230 x2}, the launched 0x4f's formation;
    - the visible enemy's +100 (0xc351.., 19 values over the maps) does not change them.
  - **Result:** the real encounter has the Lurker and stops with the same exponent-255 chain input (object d92c40,
    class 154f90) between frames 66000 and 66500. The launched 0x4f also lasts until about 66600: the divergence
    starts at placement, but the stop comes about 2000 frames later.
  - **Left:** either the PS2 diverges too, or a chain or transform port deviates. Saturated PS2 floats on a common
    enemy would show stretched polygons, so a port deviation is the likelier one.
- **Hunting a port deviation (2026-11-28):**
  - **Checked against the original listing, all matching:**
    - 216d60, the parent inverse: rows 0..2 are a true rigid inverse (Rt, -Rt t); only row 3 is (t, 1), which xyz
      ignores;
    - 1fcfc0..1fd018, the joint's local position (row dots in the original order). This block and the pair
      constraint's equal branch (1fc970..1fc98c) are the only chain-area sites the Lurker runs and battle 0x4d
      does not;
    - mathBlock47, the pair constraint (direction (second - first) / distance; the equal and weighted branches
      move each point by the right share);
    - mathBlock49, the step integrator (p + g dt^2 + a dt - v (damping dt) + v dt, the original ACC order).
  - **The velocity update** (1fe8f0..1fe934): v = (p - previous p) / dt, times a friction factor. It amplifies when
    dt jumps; the battle's first frames have vsync counts 4, 1, 4, 2.
  - **Inconclusive experiments:** a constant vsync count (1 or 2) plus a mode-4 snap at frame 63737 still diverges.
    The snap is not clean, though: the reset sends node +40 (a world position from initialisation) through the
    joint's method +20, which put node 13 about 1100 units off.
  - **Not compared yet:** the friction factor (an FPU MIN at 1fe914), the bone aim and rotation blocks, and joint
    method +20 for world-space nodes.
- **Diagnostics added (all off by default):**
  - VP2S_BOZO_TRACE_BATTLE_VSYNCS / VP2S_BOZO_DEBUG_BATTLE_VSYNCS: mod027 native site 36ca00;
  - VP2S_BOZO_TRACE_CHAIN=<joint>: at 1fd114, the owner, its reset byte and its actor's flags;
  - VP2S_BOZO_DEBUG_POKE=addr:word[@from[-to]],...: guest words written between frames (optionally only in a
    frame window);
  - VP2S_BOZO_TRACE_CHAIN also prints each node's distance to its joint ([vp2s:chain-nodes]).

### Battle re-sweep with a strong party (2026-11-27)

- **Strong party** (`VP2S_CHEAT_STRONG_PARTY=<hp>`, environment only, no menu entry): a live party member's battle
  record gets that base and max HP, and is held full, with the +18 checksum rewritten. The battle pointer is found by
  its class in the scene's +c000..+d800. Three layouts were seen: +cb88 from map 79, +cb28 and +cd68 from dungeons. The
  party slots stay at the pointer + 0x44.
- **Sweep:** all 181 rows (scripted to frame 80000, encounters to 68400; the 15 that need their dungeon start from it).
  Scratch sw2/sweep.sh, on a copied exe.
- **Ports:**
  - VRNEXT draws: mod157 53373c / 533774 / 5337ac (0x73), mod139 532c48 / 532c8c / 532d84 (0x79);
  - mod164's scratchpad work stack 5342fc / 534300 (0xba, 0xbb; vp2_bozo_kernel.py overlay sites);
  - the 0x720 turn point recognised by its 22 words anywhere in the slot modules (mod117 5328b4, mod137 53ad78, mod143
    5328f4 with other base registers). mod037 / mod042 / mod198's camera-offset copies stay nativeCameraOffset's;
  - mod028 4ab870, a vector turned toward another by t of their angle (nativeVectorSlerp): 4ab9a0's tail with other
    registers (0x92);
  - modules mod270 and mod292 (slot 0x542a80; 0xbf, 0x74 / 0x92 / 0xdd).
- **Result: 160 of 181 clean** to their frame limit.
  - **9 party falls:** instant-kill or status attacks fell the party with HP to spare (0x63: a skull spell at frame
    65100, hits of 1108-1846 before it). The battle ran without missing code until then.
  - **10 hair-chain stops** (0x8c, and encounters 0x4e, 0x4f, 0x50, 0x5d, 0x96, 0xae, 0xd0, 0xd1, 0xd9): battle 0x23's
    signature. 0x4f shows it even when started from its own dungeon (map 137). This weakens the reading that the
    map-79 launch causes it, so these are not classed as artefacts.
  - **2 launcher artefacts:** 0x23 (user decision).

### Field encounters from their dungeons; party wipes (2026-11-27)

- **Finding each encounter's map:** the encounter tables are searched for in saved map RAM (the map sweep's boundary
  dumps, plus fresh dumps of 50 candidate maps warped to with their story gates). Asset files are in disc order, so
  the maps already found bracket the rest. All 14 early faults have a map: 0x1e 100, 0x20 106, 0x4f 137, 0x35 277,
  0x89 323, 0x8a 324, 0xa9 354, 0xa7 368, 0xa4 373, 0xbf 381, 0xd2 415, 0xd6 416, 0xd7 423, 0xd5 438. Scripted 0x5f
  is also on 416.
- **The cause was not residency:** launched from their map, the battles still jumped into slots 0x532200 / 0x53a380 /
  0x53d800 / 0x542a80. The modules there were ones never captured (mod031, 143, 148, 166, 177, 187, 194, 195, 199,
  211, 214, 222, 223, 224, 242, 277, 284), not the known ones the earlier note named. Captured from RAM at the fault and
  registered.
- **Ports:**
  - the 0x720 turn point's copies in mod117 532bf8 and mod242 53e0a8 (nativeSlotTurnPoint takes a base list);
  - mod042's camera offset at 514574, mod037's word for word (nativeCameraOffset variant);
  - VRNEXT draws in mod166 5335dc and mod211 53b75c (native_random sites);
  - particle class 17ae30 (mod042, producer 514460, like 1781c0) qualified;
  - mod042's linear emitter step 515860, mod037's 516870 copied 0x1010 lower (nativeLinearEmitter maps the copy).
- **Result:** all 14 encounters and scripted 0x5f run to their frame limit without missing code. Encounters with no
  missing code: 139 of 139 bar the 4 chain-signature artefacts. Scripted: 40 of 42 (0x23 x2 artefacts).
- **Cheats fixed:** infinite health and weak enemies read the battle at a fixed offset in the scene ([1d366c] +cb88,
  party slots +cbcc). A variable-length block earlier in the scene moves it 0x60 lower when a battle starts from a
  dungeon map, so both cheats now find the battle by its class (16f7a0) in +c800..+cd00. tests/bozo_cheats_main
  covers both layouts.
- **Party wipes:** the map-79 save's party has 100 max HP. In 134 of the 175 non-artefact battles it is one-shot
  within 1-3k frames, and the game-over Data screen follows. Healing every frame cannot stop a one-hit kill, and
  weak enemies does not help when they act first. Those battles ran without missing code only up to the wipe. The
  atlas shows them as "Party fell" (bgallery.py compares captures with the Data screen).

### Field encounters: the visible enemies' battles (2026-11-27)

- **How the game picks them:** a visible enemy (mod003 388900) finds its encounter record with 3eda30, walking its own
  event script from its +1c offset to the first op 0x38. That op carries an inline table (arg1's low byte 0xff), which
  tools/vp2_encounters.py reads:
  - 1 or 4 groups of 16 bytes: 4 battle ids, 4 enemy counts, 4 weights;
  - weight bit 7 puts an entry in the second pool;
  - the enemy draws one battle from each pool (393630, weighted) into +984 / +988, and op 0x38's handler (3a0b90) uses
    them for an enemy with flag 0x20;
  - the stage is arg0's (0 here: the field's own +ae);
  - no script uses battle id 0xffff (the per-area list at field +428 / +194).
- **The list:** 531 tables, 139 battle ids (one overlaps the scripted list) -> build_usa/bozo/encounters.tsv, one row per
  id with its largest enemy count as the flags' top byte. That is arg1 without its 0xff byte, with no 0x0100 bit (the
  scripted battles' bit).
- **Sweep:** bsw/battlesweep.sh with LIST / OUT (esw/), from the map-79 state to frame 68000 (about 50 s of battle).
  First pass 107 of 139.
- **Ports:**
  - 49205c..4920c8, the solver sibling's guarded unit difference and offset point (vf25 kept unnormalised when the
    guard skips);
  - mod120 5326a0, a cross product (crossstore idiom);
  - mod174 53aa34, program 0x720's rotation applied to a point (nativeSlotTurnPoint; vf11 is never written, so only
    xyz).
- **Modules:** mod279, mod281, mod288 (slot 0x542a80) captured from end-of-run RAM and registered. mod281 was also
  scripted battle 0x74's missing code, not its event: 0x74 now runs clean, and the scripted battles stand at 39 of 42.
- **Standing:** 121 of 139 encounters clean.
  - **14 need their field:** the enemy code they call (e.g. 0x53e220 in mod218 / 219 / 225 / 236, slot 0x53d800) is in
    known modules that are not resident at the battle's first frame (63395/6). The visible enemy's dungeon map loads
    them; the launcher starts from map 79. Scripted 0x5f jumps to the same 0x534550 as encounter 0xd6, the same case.
  - **4 have 0x23's signature:** a class 154f90 chain diverges from its first update (2 at the object transform, 2 in
    the chain's collision leaf, ra 1fd668).
- **Atlas:** both kinds on one page (Scripted / Encounters filter).

### Battle 0x23's hair chain: what the evidence shows (2026-11-27)

- **Where it starts:** chain record de37d0 (node object dd7d30, parent dd7b00, class 154f90) is initialised at frame
  63395 at its node's world point (121, -335, -61). On the first chain update (63396) the point jumps by 240 units, and
  then grows each frame (velocity 3584, then -10249, ...) until exponent 255 reaches the object transform.
- **Why the jump:** the chain update converts the point into its parent's space with the inverse (216d60) of the
  parent's world matrix (+90, through 1fae30), then composes it back. At 63395 the parent's world matrix had
  translation 106.75 (set by the chain-init transform, ra 1fed14). At 63396 the parent's own transform (ra 248ff8) runs
  first and gives a different pose (translation 38.28, other axes), and the chain update's transform (ra 1fd0a4) another
  (43.4). The skeleton is placed or turned one frame after the chain started, which is the map sweep's warp-artefact
  pattern. dt then alternates 4, 1, 4, 2 vsyncs (0.067 ... 0.033) with damping 0.01, so the kick is never absorbed.
- **Ruled out:**
  - 216d60's "inverse" leaves (tx, ty, tz, 1) in its last row (an MMI transpose of all four rows). That is the game's
    code; only the w lane it feeds is wrong, and the object transform reads xyz;
  - the step integrator (1fcb08), the bone aim (1fe598) and the row-point transform match their listings;
  - starting the battle from map 13's state (the stage's own map) gives the same blow-up on the same kind of object.
- **Decision (user 2026-11-27, "Classify as artefact"):** both 0x23 rows are launcher artefacts, as maps 32 / 47 / 482
  were for the warp. The battle sweep stands at 38 clean, 2 artefacts, 2 needing their event.
- **Was open:** whether the real game places this skeleton after its chain starts too (it would then diverge on a PS2 as
  well), or whether our timing reorders the first updates. That needs the battle reached through its own event (scripts
  0078719880 / 00b9868070) on PCSX2.
- **Diagnostics (off by default):** VP2S_BOZO_TRACE_MOTION=<record> (step inputs, constraint pairs),
  VP2S_BOZO_TRACE_AIM=<node object>, VP2S_BOZO_TRACE_ROWPOINT=<store pc>, VP2S_BOZO_TRACE_BATTLE_SPRITES=<writer>.

### Battle sweep, round 6: battle 0x11's gauge (2026-11-27)

- **mod028 had not been regenerated since 00:36:** the generator refused a new native site placed on a call (sites cannot
  be instructions with a delay slot), and regen.sh still printed gen=0. Earlier rounds' mod028 changes (its module tail,
  switch-case entries) only reached the build now. Check bozo/logs/<module>_generate.log after each regeneration.
- **The AP gauge of the battle tutorial (stage 4, draw 4cb7xx, object ecae80):**
  - 430340 writes TEST_2 into the build: 0x5200d (alpha GREATER 0, AFAIL ZB_ONLY, Z GEQUAL) before the face, 0x5000d
    (KEEP) after. It is recorded at 4303b4 (packet checked) and accounted 32 bytes per write;
  - sprites drawn under ZB_ONLY carry depthMask: the renderer draws a depth-only pass of the whole quad (colour mask 0,
    no alpha test) before the sprite, since texels failing the alpha test still write depth;
  - the face is written inline at 4cbf50 in 42db50's layout (PRIM 256): read back at 4cc144;
  - its cells come from main 1208f0, a sibling of 120a80 (corners not frame-offset): flatQuad at its commit 120a58.
- **The stage draw 4cc6f0:** 42ed50's rotated paths (rotation +2c not zero) skip the 42efe0 hook. They are read back at
  the commit 42fe70 like 42df80's rotated polygons; colours and ST are checked against the game's.
- **Stage 4's texture set** uploads its pixels as PSMT4 (a 16x2 CT32 palette, then 64x64 4-bit). Texture-set uploads now
  admit CT32, PSMT8 and PSMT4, sized by their format.
- **Battle 0x11 (both rows) is clean:** 38 of 42. Left: 0x23 x2 (hair chain), 0x5f / 0x74 (event context).
- **Tests:** a TEST_2 case in the battle sprites check; the kernel signature test lists 120a58. ctest 99/99; regress4
  unchanged.

### Battle sweep, round 5: module tails, switch cases, stage 4's UI (2026-11-27)

- **Module tails:**
  - 60 modules captured by the old capture were 0x40 bytes short: it saved text + data, but an image runs to
    0x40 + text + data (the header's end). Among them are the battle cores mod027 / mod028 and mod030;
  - mod030 keeps the jump table of its switch at 51a148 (table 51b5d0) in those bytes, so Ghidra and the entry finder
    never saw it;
  - the 13 whose tails sit in the sweep's RAM dumps are repaired (their code checked against the dump first):
    mod027, 028, 030, 060, 068, 112, 133, 134, 138, 141, 147, 169, 197;
  - the capture now saves the header's full extent;
  - 47 remain short until a RAM dump holds them (D:/BozoScratch/VP2S/bsw/tails.py repairs them).
- **Switch cases:** the generator labels only entry points. A switch whose table the code addresses (lui / addiu
  of a table outside the code) now gets every case as an entry (find_entry_points: Image.addressed_tables). That
  adds 31 entries in mod001, 003, 014, 017, 028, 030. Battle 0x11's jr 51a148 resumes.
- **Stage 4's UI (mod030, battle 0x11):**
  - window 1765a0 (+20 the base 2e9640, destructor = its class then 2e95d0);
  - label 176510 (the battle label 16ed70's shape, +1c 519fd0 = 3837c0);
  - button 176570 (16edd0's shape, +20 2f1230);
  - these are admitted like mod028's battle copies.
- **Encrypted stage resources:**
  - disc file 0x1054e3000 is stream-encrypted under a key vp2_encrypted_assets.py does not cover;
  - its decoded part 0 (0x4960 bytes: a font at +80, texture 646f6e6f:5f at +2800) is captured from the game's own RAM
    into the build tree as asset 01054e3000_000, then converted offline (glyphs, texture index);
  - the font and texture refusals now name their addresses.
- **Object transform refusals** name the object, its class and parent. Battle 0x23's exponent-255 input is the hair-chain
  object dd7d30 (class 154f90, parent dd7b00), the family the map sweep classed as a warp artefact (user decision B).
- **Standing (42 rows):** 37 clean. Left:
  - 0x11 (stage 4, 0x0100): a gauge object whose draw 4cc6f0 calls mod028 430340, which writes an A+D TEST_2 into
    the battle sprite writer. Its value is 0x5200d (alpha test GREATER 0, AFAIL ZB_ONLY, Z test GEQUAL), then 0x5000d (AFAIL
    KEEP): a depth mask from a textured sprite in front of nine flat rectangles. The native battle sprites account for no
    TEST_2 writes and carry no depth write, so the flush refuses;
  - 0x23 x2: hair chain;
  - 0x5f / 0x74: event context.
- **Full re-sweep after the regeneration:** the same 37 clean, no new stop. Battle atlas: D:/BozoScratch/VP2S/bsw/bgallery.py
  writes .atlas/battles/cards.json for the page .atlas/battles/vp2s-battles.html (three frames and the stop reason per row).
- **Regression:** ctest 99/99; regress4 unchanged.

### Battle sweep, round 4: stage-module particles (2026-11-27)

- **Particle classes:** 177c00 (mod036, battle 0x2f), 17c2d0 (mod045, 0x30) and 18a6e0 (mod164, 0xbb) are admitted.
  The first two call 3d58e0 like 1781c0; the third keeps the base producer 22e650. All three keep the base draw and
  +4c..+5c slots.
- **Word-for-word copies:**
  - mod036 / mod045 carry mod037's sprite motion 51ed80 (at 516580 / 516fa0) and its plain-emitter step 5220f0 (at
    5198f0 / 51a310), 0x8800 / 0x7de0 lower, with its helpers 0x30 further on;
  - their sites map onto mod037's;
  - mod037's copy (so all three) steps its records 0xb0 apart (s4 * 11 * 16), not the plain emitter's 0x80. Battle
    0x54's index 1 showed it; map 142 had only index 0. The particles check runs the copy with 0xb0 records.
- **Particle draw:** the image 9 angle offsets read camera +5d4 / +5d0 through the 16-byte record helper, which
  refused (0x592ec4 is not aligned). They are plain words now. The draw test that expected a refusal there checks the
  offset instead (ay .5 - .25).
- **Bounds under PS2 float rules (battle 0x54):** unset particle records give ffedc1b8 x3 or 7ffffffe fffffffe ff8f16b5.
  Following the user's rule for this battle (2026-11-24, "Yes, PS2 float rules"), includePoint now keeps the box as
  MINI / MAX of VU0 words: exponent 255 is a number, a denormal reads as zero, order by sign and magnitude, bits kept.
  The empty-box check uses the same order; the sphere's PS2 path takes it from there.
- **Simple emitter trails (0xba, 0xbb):** a one-point trail (count <= 1) runs no point step (the loop starts at 1). It
  now ends at its anchor in the simple and row emitters, as the program emitter already allowed.
- **mod164 (0xba, 0xbb):**
  - its 21 RNEXT draws (each target read only by the next mtc1) are random sites;
  - 533830 leaves vf5 / vf12 to its only caller 532d60, which moves the point, stores it twice and measures it
    against vf5 (set to 1 at 532db0 for a pass that skips the load): nativeSlotCarry;
  - its step 532ac0 puts each particle in the box at 533010 (always the record point [s1]);
  - on its spawn path the normalise at 532ef8 uses vf26, the box minimum, as scratch, and from 532f0c the minimum is
    (|v|^2, y2, z2) as the game leaves it (NativeParticles::replaceMinimum).
- **Standing (42 rows):** 37 clean. Left:
  - 0x23 (x2): chain divergence;
  - 0x11 (stage 4, 0x0100): resume label;
  - 0x5f / 0x74: event context.
- **Regression:** ctest 99/99; regress4 unchanged.

### Battle sweep, round 3: slot-module sites and the solver's sibling (2026-11-27)

- **Slot modules (0x532200):**
  - mod147 533700 (battle 0x6e) blends three colour rows of its table at 0x533f80 with two pairs of FPU weights
    (QMTC2);
  - mod156 53468c (0xa0) has the guarded normalise words already ported at mod028 3e8a34 (added to its sites);
  - mod159 533b4c (0xc2) builds an orthonormal frame around two calls: n = unit(a x b), s = unit(n x v),
    u = unit(s x n), w = 0. Its 533f2c two-row blend is the new blend2 idiom;
  - nativeSlotBlend checks every site's word, since other modules share the slot.
- **The solver's sibling, mod028 491xxx (battle 0x1600):**
  - the box (a - b + p, a + b + p; xyz only): boxpair idiom; negdiff and subpair idioms;
  - the cross-call stores (vf30 - vf6 at 491a34 / 491ce0, vf8 at 4919e4);
  - three guarded blocks in nativeSolverRegisters: 491a70 direction, 491eb8 unit difference stored only when non-zero,
    491d88 offset point.
  - 490380 (ray against sphere: the quadratic's terms, then both hit points) and 490480 (closest points of two
    segments: s = 0 when the denominator is 0) are nativeSegmentPair.
- **Marker transpose guard:** mod010's marker claim at 491f90 trusted its rows-loaded flag, left set by the field.
  In a battle it threw on mod028's code; it now also checks its code block.
- **Standing (42 rows):** 31 clean. Left:
  - particle producer mode 6 (0x2f, 0x30) and mode 3 (0xbb); simple emitter inside a trail (0xba); row emitter
    record (0x54 x2);
  - 0x23's chain divergence (x2); 0x11 (stage 4)'s resume label; 0x5f / 0x74 (event context).
- **Regression:** ctest 99/99; regress4 unchanged.

### Battle sweep, round 2: a module's lost tail, the triangle test, the solver, a sphere pair, a disc (2026-11-27)

- **Module text past the header (battles 0xb7, 0xb9):** mod163 (0x532200) declares text 0x2c0 and no data, but two
  methods follow up to 0x5324f8. The main ELF's vtable at 0x18a040 calls 0x5324c0 (+10). wrap_elf cut .text at
  load + text, so Ghidra and the entry finder never saw them: "jump to 0x5324c0: no generated code". A module without
  data now keeps whole functions after its text, up to the last jr ra and its delay slot. That fixes mod163 and
  mod011; no other module changes.
- **Triangle test (battles 0x18, 0x55):**
  - mod028 490630 is a separating-axis test of two triangles: both normals, the parallel test, nine edge-pair axes,
    the six coplanar axes;
  - 4905b0 projects a triangle onto an axis, giving (min, max);
  - nativeTriangleOverlap / nativeTriangleProject store each vector the game stores, in its lane orders, re-reading
    the vertices through s1 / s0. Tested directly.
- **The rigid-body solver (same battles):**
  - new idioms: rowdots (4925b0, 492950, 493394, 48f6a8: lane k = row k . v), length24, spin (490570: v + w x (p - c)),
    sub21, summul, negone1, diffpair;
  - nativeSolverRegisters carries vf30 / vf6 / vf8 across the calls (4926a8, 492a64, 4927d0, 492b88, 4931e4, 4931fc),
    with vf8 from nativeBattleGrab's plane hit;
  - 0x18 and 0x55 now reach frame 80000.
- **Sphere pair (battles 0x75, 0xb9):** mod001 1fc180 is the sphere sibling of the 1fc300 capsule pair (chain part
  virtual +94). It takes the same matrix and weights; its delta has no second direction term. 0x75 is clean.
- **Disc hit (battles 0xba, 0xbb):** mod001 224590 projects the point onto the disc plane (+220 centre, w = r^2; +250
  normal) and measures |q - c|^2 - r^2. a1 is reused by the random draws in between, so the point carries from
  2245cc to 2247bc.
- **Not a module problem (0x5f, 0x74):** the slot they call (0x532200 / 0x542a80) is never loaded. In 0x5f's script,
  op 0x38 follows event ops (0x75 0x652 ..., 0x73, 0x72) that the launcher does not run. Both need their event
  context; they are left for the story route.
- **Round 3 standing (42 rows):** 26 clean. Left:
  - particle producer mode 6 (0x2f, 0x30) and mode 3 (0xbb); simple emitter inside a trail (0xba); row emitter
    record (0x54 x2);
  - slot-module VU0 sites 533700 (0x6e x2), 53468c (0xa0), 533b4c (0xc2), 4918f8 (0x1600);
  - 0x23's chain divergence (x2); 0x11 (stage 4, 0x0100)'s resume label; 0x5f / 0x74 (event context).
- **Regression:** ctest 99/99; regress4 unchanged.

### Battle sweep, round 1: 18 modules, routine 22's pass, a random draw, a box, a texture index (2026-11-27)

- **The battle list:** tools/vp2_battles.py scans the extracted assets for event-script op 0x38 (word 0x3802,
  (stage << 16) | id, flags). Plausible instructions have a count byte 1..7 on top of the flags and a zero low byte;
  other data holding 0x3802 is rejected. The result is build_usa/bozo/battles.tsv: 35 battle ids, 42 (id, stage,
  flags) rows. Inline formations (2) and the area table (id 0xffff) are counted, not listed.
- **The sweep:** each row runs from the map-79 state with --battle ID,STAGE,FLAGS, the attack4 pad and infinite health,
  to frame 80000 (about 3 minutes each). Round 1: 12 of 42 clean.
- **Modules:** 20 battles jumped into code no module provided. From end-of-run RAM at each fault, 18 unknown module
  headers were captured (load address +4 id, +8 load, +c text, +10 data, +1c end; file = load .. load + 0x40 + text +
  data): mod033, 036, 039, 041, 042, 045, 048 (0x514080); 153, 155, 156, 159, 162, 163, 164 (0x532200); 204, 207, 210
  (0x53a380); 286 (0x542a80). They are registered in vp2_bozo.py / vp2_bozo_prepare.py and run through the pipeline
  (wrap, ghidra, sdk, entries) and the regeneration; the files are game data and stay out of git.
- **Routine 22's second pass over an untextured pass 1 (battles 0x11, 0x18, 0x1600):**
  - pass 1's tags have PRIM 0c / 0d (Gouraud strip, no TME);
  - pass 2's have 5c / 5d, the same plus ABE and TME;
  - nativeSecondPass admits that (textures = true); the second pass takes its texture through its slot and draws it
    modulated (directColour off).
- **A random draw (battle 0x18 with flags 0x0300):** mod028 48d7e4 RNEXT / QMFC2 into v1. v1 is read only by the mtc1
  at 48d800 (sp+34 = sp+44 - 0.25 (r - 1)) before the lui at 48d86c; added to nativeRandomNext's sites.
- **A box (battle 0x55):** mod028 48f1f0, after its matrix, stores (a - b + p) and (a + b + p) with w = a.w to s2+40 / 50
  (a = [s1 + 10], b = [s1], p = the object's +7c position): nativeBattleBox, tested directly.
- **Texture index (battle 0x1c):**
  - stage 9's 'BM01' header (pack 00ed895030_000 +159380) is index 1 in the pack's own table, but the game registers
    it as 31304d42:2;
  - the header carries no index, and the game loaded that very header, so the location identifies the data;
  - resolve now accepts a copy whose tag matches whatever its index, and still refuses another tag there.
- **Round 2 (with the modules, routine 22, the random site and the box):** 20 of 42 clean. The next boundaries (texture
  index not yet in that run):
  - VU0 sites at 49065c (0x18, 0x55), 533700 (0x6e), 1fc1b4 (0x75, 0xb9), 22459c (0xba, 0xbb), 53468c, 533b4c, 4918f8;
  - particle producer mode 6 for classes 177c00 / 17c2d0 (0x2f, 0x30); a row emitter record (0x54);
  - three more missing modules (0x5f, 0x74, 0xb7); a resume label in 0x11's module;
  - battle 0x23's chain divergence (an object of class 154f90 at +-max).
- **Regression:** ctest 99/99; regress4 unchanged.

### Spot lights in model lighting mode 2 (2026-11-26)

- **Dispatch:** table C (spot lights, 0x55a in image 02a71b3e) gives each mode two pairs:
  - modes 0 and 1: 2ad0 / 2ae0 -> 3580;
  - mode 2: 2af0 -> 36a8;
  - mode 3: 2b00 -> 37d0.
  Table B (point lights, 0x552) sends modes 0-2 to 3200 and mode 3 to 3350, as decoded before.
- **Mode 2's routine 36a8** keeps 3580's unit vector u to the light (ERLENG), its cosine and its cone factor
  clamp((cos^2 - cone.x) cone.y, 0, 1), which is 0 when cos <= 0 (FMAND).
  - Its dot is the raw max(0, u . n) (3708), squared header 9.w times (the 3728 loop; 0 runs 65536).
  - It is then multiplied by the strength cone.z / |d| (3750) and by the cone factor (3788), and the factor gains
    colour times that.
  - Modes 0 / 1 instead take max(0, u . (n strength) cone) with no power.
- **Confidence:** the routine is software-pipelined. The per-vertex reading follows 3580's, which the HLE check
  validated on recorded runs. No recorded run has a mode-2 spot light, so this one is not checked against the
  microcode itself.
- **Native:** the spot loop has a mode-2 branch (with VU saturation), the light power is read in mode 2, and the
  mode-2 spot refusal is removed.
- **Test:** bozo_models_main checks a light above vertex 0 (unit dot: 0x602414) and one offset by 2 in x (dot .7071 ->
  .25: 0x422010; modes 0 / 1 would give 0x482111). Two spot lights with no colour add nothing.
- **Regression:** ctest 99/99; regress4 unchanged.

### Model lighting mode 2 (2026-11-26)

- **The case:** map 484 (story-gated arrival) stopped at "point/spot lights in mode 2". Mode 2 itself was never
  computed: its meshes drew with factor 1 (unlit), and only point or spot lights made it refuse.
- **The microcode:** table D (0x562 in image 02a71b3e) gives each mode two pairs, so mode 2 is the entry at +4
  (2b30: b 2f10). The routine is the same words in all four model program sets (02a71b3e, 2ca2f707, 5ee6d921,
  6bdcaefb):
  - mode 1's four dots of the normal with the light directions (vf05..07), clamped at 0 for all four (MAXx.xyzw);
  - each squared header 9.w times (the MUL vf31 loop at 2f60). Its 16-bit counter is decremented before the test,
    so 0 runs 65536 squarings: a dot ends at 0, 1 or +max;
  - factor = (((C0 d0 + C1 d1) + C2 d2) + C3 d3) + ambient (mem 19), w from mem 13.
- **Native:**
  - lightFactor computes mode 2 in that order, saturating as the VU does;
  - point lights (table B, routine 0x3150, modes 0-2) now apply in mode 2;
  - spot lights (table C) in mode 2 still refuse (not decoded);
  - a mode-2 mesh without a mesh block refuses.
- **Test:** bozo_models_main. The fixture's mode-2 mesh has ambient 1 (factor 1, as before). Light 0 along +z / 2
  with power 2 gives 0x442010; power 0 gives 0x402010 (squared to 0); a unit dot gives 0x802818. Point lights with
  no colour add nothing.
- **Scope:**
  - A sample of 31 maps (every 18th) all reach the frame limit; 5 use mode 2 (169, 187, 277, 313, 331; up to 68
    meshes).
  - Their scenes give ambient 0.2-0.57 and power 2, so those meshes are now lit, darker than before.
  - Map 277 before and after: the same scene, its lit surfaces shaded.
  - The battle, game-over and forest scenes have no mode-2 mesh.
- **Evidence:** map 484 reaches the frame limit (a dark interior, two figures). ctest 99/99; regress4 battle
  0c9960c8d9f6, forest 912f01332dbe, over 9df948c13063, route a3f2c8f4395d (unchanged; RAM hashes).

### Second-level story gates, the ribbon tag without FGE, map 482 (2026-11-25)

- **Gate semantics:**
  - The common script's gate is: push 0xffff, op 4b flag, push C, op 81 8, op 81 0x11, op 0d past the block. A trace
    shows it passes when the flag differs from C.
  - So a map's arrival wants each flag set where C = 0 and clear where C = 1. Setting every flag found closes some
    paths (map 559 has two arrival paths with opposite needs).
- **Map results:**
  - Second-level gates 0x25de / 0x25df open 483, 529, 534 (now visible).
  - 559 opens with 0x2679 and 0x25de set and 0x25df clear.
  - 484 now stops at model lighting mode 2 with point / spot lights (not ported: the mode-2 VU1 program's point-light
    path).
- **Ribbon tag without FGE (map 559):** a mode-2 ribbon block with tag 0x20264000 (PRIM 0x4c: Gouraud strip and ABE,
  no FGE) is admitted. Its fog variant still runs (F, image 5's guard quirk) but the material is not fogged.
  - Test: ribbon rounds with that tag, material unfogged, vertices equal to image 5's words.
- **Map 482 (forced story flags), classed as a warp artefact (as 32 / 47):**
  - Hair chain owner a45040 (class 163e10, 17 nodes) has two world-space nodes (15 and 16, byte 0 = 0) tied to the
    same joint a53ba0.
  - Each writes the joint's local offset from its own position and then takes its world position back. The two fight
    and the chain diverges to +-max.
  - The chain and its node table come from the game's own mod003 code (constructor near 3f3104), with no native
    code involved.
- **Atlas:** 549 + 4 clean (483, 529, 534, 559), 3 warp-only (32, 47, 482), 484 open.
- **Regression:** ctest 99/99; regress4 unchanged.

### Procedural mesh class 152b40: the second builder 247af0 (2026-11-25)

- **The case (map 558, story-gated arrival):** class 152b40's mesh method +60 (2022a0) calls the header 247f90, the
  second builder 247af0 (from 202520 / 202928) and the finish 247ec0 (from 202960).
- **The builder** mirrors 2476b0:
  - the same frame (SP - b0), projection (published for caller 202308), UV from the projected first point
    (SP+a8 / ac) and XYZF2 from the second (SP+80);
  - one difference in its packet: PRIM strip or fan with TME (ABE by s0) and one RGBAQ (s1, Q 1) before the points,
    then ST and XYZF2 per point.
- **Its sites:**
  - 247b40 (after 120fa0), 247e60 (the stored point), 247e90 (after 120f70);
  - loop head 247d08, VCALLMS 958 at 247d44;
  - the point index is in a2, and the stores go through r5 / r4;
  - it loads the second point (247d30) before its WAITQ / MULq.
- **Native:**
  - native_procedural.cpp / native_procedural_draws.cpp take a per-builder site table;
  - builder 2's points take the constant colour;
  - class 152b40 is admitted;
  - new non-COP2 sites 247b40 / 247e60 / 247e90 (kernel list, regenerated).
- **Test:** bozo_procedural_draws: a builder-2 strip of 4 points gives 2 triangles in s1's colour, and a builder-1
  site cannot add to its mesh.
- **Evidence:** map 558 reaches the frame limit (an event of light rays over a tree). ctest 99/99; regress4 hashes
  unchanged.

### Story-gated arrivals: capsule caller, cone targets, glyph span, ribbon fog (2026-11-25)

The maps reached with their story flags (VP2S_BOZO_WARP_FLAGS) stopped at four kinds of boundary:

- **Capsule pair 1fc300 and position response 1fc030, second caller (490, 522, 524, 530, 542, 547, 548, 554):**
  - The chain update also calls them at 1fdb10 (ra 1fdb18) and 1fdb88 (ra 1fdb90), the path taken when the part's
    +20 bit 2 is set.
  - These calls pass the same arguments, and VF24..27 are loaded at 1fda1c before both paths. Both callers are
    admitted; the math and bones tests alternate them.
- **Cone targets 20d760 (472, 478, 486, 494, 550):** a new native handler, nativeConeTargets.
  - For each source (+29c set, +2c8 == 6), 257bc0 gives the origin o, the direction n and the cone (cos, sin).
  - Each target's +5c gives p (w = its radius R); d = p - o.
  - The test is inside (|d|^2 <= R^2), else cone (t = d.n, t^2 >= cos^2 |d|^2 and t >= 0), else edge
    (s = t cos + sin sqrt(| |d|^2 - t^2 |), s >= 0 and s^2 - |d|^2 + R^2 >= 0).
  - The five SQC2 stores the EE branches on are computed with ps2f. Lanes the program leaves to older VU contents
    keep RAM's words.
  - Test: math fixture spans 20d898 / 20d8e0 / 20d920 against an independent reference (192 cases, hits and misses).
- **Glyph UV span (473, 521, 528):** glyphs 0x2f / 0x34 / 0x32 have advances 31 / 35 in a 32-wide image with border 2.
  - On the GS the extra texels are whatever the glyph cache holds next to the glyph. Natively nothing follows a glyph.
  - NativeGlyphFont::picture takes a minimum width (part | width << 8; save states keep it in the picture source's
    part) and pads with transparent texels to the power of two that holds the span.
  - Test: bozo_glyphs (padded 8-wide picture, own key, plain picture when within its width).
- **Ribbon fog, image 7 (548, 558):** image 7's fog variant (0f38..1660) forms image 5's F per point
  (MULAz.w / MADDq.w, MAX 0, MINI 255, FTOI4).
  - Q comes from the point's first vertex, and its second vertex keeps that F. The middle points' ADDi.w 2048 only
    sets ADC.
  - It has no ACC.w clobber, so image 5's guard adjustment stays image-5 only.
  - Test: the ribbon oracle's fogged rounds now run image 7 too (2580 fogged vertices).
- **Results:** all of these maps reach the frame limit except 558, which now stops at 247b40.
- **Regression:** ctest 99/99; regress4 battle 0c9960c8d9f6, forest 912f01332dbe, over 9df948c13063, route
  a3f2c8f4395d (unchanged).

### Black atlas pictures: story-gated arrivals and unlucky captures (2026-11-25)

- **The scan:** the last three captures (frames 63600, 63900, 64200) of 77 swept maps are entirely black; 74 are black in
  all three.
- **71 maps (469, 471-479, 481-484, 486, 488, 490-491, 493-495, 497-500, 502, 504-508, 510, 513-519, 521-530, 532-534,
  539-548, 550-561):** the game idles (about 7k library calls to the frame limit, against 25k-35k elsewhere).
  - The only interpreter (58c660, the common script 9b1e80) takes area 0x61 (op 48 61) and calls into it. At 9b215c
    it pushes 0xffff, then variable 0x259a (op 4b), then 0, evaluates operators 8 and 0x11 (op 81), and op 0d jumps
    past the arrival block (op 26 1, op 27 1, call 0x1f8, op 28 1) to the return at pc 0xc7. The script then ends
    (op 00 at 9b1ec0).
  - Script ops (table 48e2c0, 12-byte entries): 00 end, 01 wait, 06 return, 07 call, 0d jump when false (+424 == 0),
    80 push operand, 81 operator, 4b push variable.
  - Variables (3ed6a0): 0000-0fff interpreter +428; 1000-1fff +194; 2000-4fff are story flag bits in the save block
    with id 3 in the table at 1d3690 (bit n - 2000 at +4 + n / 8); 5000-5fff are bits at +184. 0x259a is story flag
    0x59a, clear in the map-79 save state.
  - The fade 161230 on layer 1 is a black hold (+98 = +9c = 0x80000000, duration 0) that nothing lifts, drawn over a
    full scene.
  - Map 26 (visible) takes area 1, and its script fades in with op 02 (0x80000000, 0, 0x0f, 0).
  - **Confirmed:** with flag 0x259a set at the warp, map 471 runs the arrival block and shows its harbour scene from
    frame 63700. So these maps are gated by story state the map-79 save state lacks, not by a port fault.
- **6 maps (107, 116, 133, 150, 153, 463):** the game is busy. Map 107 captured every 40 frames shows the field ("Head
  outward"), then a random encounter whose black transition precedes a 576 x 416 battle. The sweep's fixed capture
  frames fell on black moments (runs differ in encounters and heap garbage).
- **Diagnostic:** VP2S_BOZO_TRACE_SCRIPT_OP=100 prints every script op any interpreter fetches (op, address, args).
- **Debug warp option:** VP2S_BOZO_WARP_FLAGS=hex[,hex...] sets those story flags (2000..4fff) when the warp fires
  (native_warp.cpp), so a sweep can reach story-gated arrivals.
- **Per-map gates:** each map's script has its own gate (529: 0x25b5; 541-561: 0x267b..0x2680, and so on). A trace pass
  (VP2S_BOZO_TRACE_SCRIPT_OP=100) took the flag of every op 4b / 81 8 / 81 11 / taken op 0d sequence. Re-run with
  259a plus those flags:
  - 55 of 73 maps reach the frame limit.
  - 18 stop at new boundaries, code only their arrival scenes reach:
    - capsule pair caller mismatch at 1fc334 (490, 522, 524, 530, 542, 547, 548, 554);
    - unported algorithm at 20d7fc (472, 478, 486, 494, 550);
    - glyph UV extent at 2e83e4 (473, 521, 528);
    - exponent-255 object-transform input at 249180 (482);
    - particle ribbon fog variant at 22f160 (558).

### Maps 32 / 47: the chain diverges after a teleport (2026-11-25, warp artefact)

- **Chain:** owner 9e7000 (class 163e10), 22 nodes of 0xa0 bytes from +28; +14 is the count. Node byte 0 = 0 marks a
  world-space node tied to its joint (+4, class 15f5d0: +20 local translation, +30 quaternion, +d0 world matrix,
  +208 parent).
  - 1fe730: the joint's +20 = (parent world)^-1 x node position (216d60's "inverse" is a full transpose, so its row 3
    is (t, 1) and the written w lane is large. Harmless: the world update 248fc0 / 0x728 takes 1 x t, ignoring w).
  - 1fe840: the node position = the joint's world translation (+dc, +ec, +fc) after its method +64.
- **The case (map 32):** the map load places the character (root 9d6e20, class 154f90) at (2341, -5, -39) at frame
  63423. Six frames later mod003 43bd60 (set position through +108's method +20, then +64) moves it to (-108, -5, 58).
  Node 20 (joint 9ded10) keeps its old world position: its local offset becomes about -2450 and the chain integrates
  it to 1e18 by frame ~63440. The force field 1fbad0 (a wind: +260 direction x +270 strength with random jitter, ~100)
  then gets that position and the collision leaf refuses it.
- **Ruled out:** dt (35dee8 = 1/30, 35ded8 = 2 substeps, as in other maps); the world update's use of w.
- **Unknown:** whether the PS2 moves the character before the chain's first step (our debug warp's entry and timing
  may differ from a normal arrival).
- **User decision (2026-11-25): B, a warp artefact.** All four warp rows of each map (32: (-1580,-4,200),
  (270,-5,299), (900,-5,709), (1585,0,550); 47: (-1200,-5,-453), (-450,-5,-249), (239,-130,267), (655,-50,803)) stop
  the same way: the arrival is entry 0 from the map-79 save state, not the story's arrival. No port change; the map
  atlas lists both maps as "warp-only".

### Offscreen draw targets: frame switches 153880 / 1537e0 (2026-11-25)

- **The case:** maps 26, 27 and 546 stopped at a VIF1 device write (10009020) from 21dab0 / 21d820. These are the starts of
  two GS jobs (queue dispatcher 202094) that kick their own chain at +e0:
  - **153880 (start 21dab0, enqueue 21db10, completion 21daf0):** an offscreen target n = +68. REF 6 qwords at scene
    + e320 + (n - 1) x 60 set FRAME_1, ZBUF_1, XYOFFSET_1 and SCISSOR_1. REFE 16 qwords at scene + c320 + (n - 1) x 100
    clear it: TEST Z always, four 64-pixel sprite columns in one colour and Z, then TEST Z GEQUAL and SCISSOR inset by 1.
    Built by 21db40 (21df10 fills the scene's target packets).
  - **1537e0 (start 21d820, enqueue 21d880, completion 21d860):** the same register packet for the main frame (source
    +1e0, centred XYOFFSET, the whole +3c6c x +3c6e), then TEXFLUSH.
- **Map 26 (village):** two targets, 256 x 256 CT16 at FBP 1d7 (block 3ae0) and FBP 1ab (block 3560), each with its own
  Z16. Cameras 11a8400 and 1187c00 draw 4 models into each; model 10df930 then samples both through manager entries
  with no loaded copy ('sPlM' 1 at 3ae0). A loaded texture shares block 3ae0 (model 995e10 samples it as PSMT8), so the
  target is chosen only when the entry has no loaded copy (NativeTextures::hasModelImage).
- **Native:**
  - Both enqueues call their completions at once (kernel patches 21d89c / 21db2c, a0 kept as the object).
  - Native sites in the delay slots: 21db30 parses and checks the target (nativeOffscreenTarget), 21d8a0 checks the
    return to the main frame (nativeFrameSwitchSelectsMain).
  - The host claims an engine image (the capture pool 9..15) and draws the clear into it. Model batches until the
    return go to that image, remapped from the target's GS window onto the main screen rectangle, clipped to the inset.
  - Any other draw, shadow or deferred model while a target is selected fails loudly ("unported native draw into an
    offscreen target"), as does a target still selected at the next frame.
  - A mesh texture at a target's block, with no loaded copy, samples the image (TEX0 buffer width, format and size must
    match the target's).
  - The colour stays at the engine's precision (no CT16 quantisation). The sampled alpha is the drawn alpha, not
    TEXA's TA0 / TA1.
- **Tests:** bozo_graphics_install_main: target parse (size, block, format, clear colour and Z, inset), rejects (XYOFFSET,
  a gap in the clear, another clear Z, a FRAME mask, another target's clear), main-frame check, scene state.
  test_bozo_kernel: the patches and sites.
- **Evidence:** maps 26, 27 and 546 reach the frame limit. 26 and 27 show the village. 546 stays under a full black
  fade (161230, colour 0x80000000) with its 3D and offscreen pass drawn beneath.
  ctest 99/99; regress4 battle 0c9960c8d9f6, forest 912f01332dbe, over 9df948c13063, route a3f2c8f4395d (unchanged).

### Fade mode 2 (a circle) and the emitter bounds fold (2026-11-25)

- **Fade mode 2:** after the zoom fix, maps 160, 199 and 202 stopped at the fade 161230 with +f3 = 2 ("no completed flat builder").
  - Its builder (3d4178..3d44a4) writes one PRIM 24d fan: the centre (+c8, +cc) and 17 ring vertices, angle step pi/8 (add.s).
  - Ring k: x = c8 + float(trunc(cos(a) (0.9375 +b8 + |c8|)) + 0x800), y = cc + float(trunc(-sin(a) (0.9375 +bc + |cc|)) + 0x800).
    The full cosine 214210 and sine 2143e0 are the native ones (native_trig.cpp); XYZ2 keeps trunc(16 v).
  - Colours as mode 1: +f2 = 0 gives centre +a0, ring +98; otherwise centre +9c, ring +a0. Packet: 384 bytes (352 + 32).
  - Native: nativeFadeCircle in native_screen_rect.cpp; main.cpp draws the fan as triangles (centre, k, k + 1).
- **Bounds fold:** the emitter step 3fbbe0 (mod003, from the particle driver 22ed18) loads 48 particle points (LQC2 vf1)
  and folds each into the driver's box with MINI vf26 / MAX vf27. Natively each point joins that emitter's bounds at
  its MINI (nativeBoundsFold in native_math.cpp, first in the CLAIM chain). The entry word 27bdfdc0 guards against
  another overlay at the same addresses.
- **Tests:** bozo_font_main (mode 2: centre, ring 1/5/9/17, length, blend and GS range rejects);
  bozo_particles_main (the 3fbbe0 triple, another overlay).
- **Evidence:** maps 160, 199 and 202 reach the frame limit (202 continues into its forest-entrance event).
  ctest 99/99; regress4 battle 0c9960c8d9f6, forest 912f01332dbe, over 9df948c13063, route a3f2c8f4395d (unchanged).

### Screen zoom: its flush becomes its completion (2026-11-25)

- **The case:** maps 160, 199 and 202 stalled: the main thread spun at 221070 on the scene's pending flag +40dd.
  - Layer 1's pass (221188) had set that flag and called the screen zoom's draw 374be0.
  - The draw flushes its writer through 120eb0, whose enqueue (120f48) is retired natively. So the zoom's job never
    "completed": its completion 3757c0 -> 374bc0 -> 21c9a0, which clears +40dd, never ran.
- **Natively, as for the capture fade and the camp backdrop:**
  - The kernel turns the draw's flush call (374c00) into the zoom's completion 3757c0, with a0 = object + 90 in the delay
    slot 374c04.
  - The native site at 374c04 draws the zoom and does the flush's CPU bookkeeping: end tag 0x8000 / 0 after the packet,
    writer +8 / +c past it. The lease then completes at 374c10 as before.

**Evidence:**
- **Maps:** 160, 199 and 202 no longer stall; they now stop at a VU0 block, 3fc50c.
- **Tests:** test_bozo_kernel pins the two patch words.
- **Regression:** full ctest; regress4's scenes keep their hashes (the route's town dialogue uses the zoom).
- **Diagnostic:** VP2S_BOZO_TRACE_QUEUES prints each zoom draw with its writer and the queue header.

### Map 487: skinned meshes wait for their bone palette; the chain's push starts at zero (2026-11-25)

- **Map 487:** object 9b80b0 (skeleton 9b8970, 17 bones) was drawn with a bone palette (skeleton +4c + 40) that nothing had
  written. A watch run showed its last writer was a file read at frame 63390, so the skinned vertices came out NaN.
  - The palette builder 237284 / 2372bc writes that buffer for working models; a forest watch run confirmed it.
  - **User decision (2026-11-25):** a skinned mesh is not drawn until its palette has been built.
  - **Natively:** the builder's handler records each palette whose last bone it wrote (nativeBonePaletteWritten), and
    the model capture skips skinned meshes (routines 2 / 4) whose palette is not recorded. A save state does not carry
    the set, so a palette counts again once its builder runs.
- **Maps 32 and 47 (still open):** the chain update 1fd110 adds the push SP+4a0 after each collider's +8c. The force
  field 1fbad0 writes it only in range, and 1fd110 never initialises it.
  - **User decision (2026-11-25):** no push until a field writes one.
  - **Natively:** a native site at 1fd114, right after the frame is allocated, zeroes SP+4a0..4af; the original
    instruction then runs. 1fd110 is signature-checked.
  - **Not the cause:** a watch run shows the field writes pushes of about 100 every call in these maps. The joint
    still diverges for another reason, and both maps still stop at the collision leaf.

**Evidence:**
- **Tests:**
  - vp2s-bozo-native-models: a skinned fixture draws nothing before its palette is built, and as before afterwards.
  - vp2s-bozo-math: 1fd114 zeroes only SP+4a0..4af, and only with the chain's own prologue in RAM.
- **Maps:** 487 runs clean to the frame limit; 32 and 47 unchanged.
- **Regression:** full ctest; regress4's scenes keep their hashes.

### Map 535: a collider box whose matrix is not set does not constrain (2026-11-25)

- **The case:** map 535 stopped at "unqualified native full transform input" (1fbe90).
  - The hair / cloth chain (1fe210) calls each collider's +8c. For class 1622a0 (mod003, constructor 3f49c0) that is the
    box test 1fbe60.
  - The box test moves a point into the box's space through the inverse matrix +190, clamps it inside the half extents
    +220 (allowing for radius f12), and when it moved it, transforms it back through +150 and returns 1.
  - Two boxes there had never been set. One held NaN heap words; a watch run saw no write after its creation. The other
    held finite junk.
- **User decision (2026-11-25): no box until set.** For class 1622a0, an inverse matrix with an invalid word, or without
  the affine w column (0, 0, 0, 1), is "not set". The local point is then the box centre, so nothing is clamped and
  1fbf70 returns 0 (the transform back is skipped); a radius beyond a half extent is refused.
- **Rejected:** +20e bit 3 (set by the box setters 1fb120 / 1fb240 / 1fb330) is no guide. In the forest scene, set
  boxes keep it clear for a while, and a rule based on it changed the forest and route hashes.

**Evidence:**
- **Real boxes:** all 49 set class 1622a0 boxes in the four regression scenes have the affine w column; map 535's two do not.
- **Tests:** vp2s-bozo-math: NaN and finite junk give the centre. A large radius or another caller is refused. A set
  matrix and another class transform as before.
- **Maps:** 535 runs clean to the frame limit.
- **Regression:** full ctest; regress4's scenes keep their hashes.

### Opaque second pass: the same tags without blending (2026-11-25)

- **The case:** map 109 stopped at "unported native mesh second pass (routine 16)" (object 10e3170, block 10e4860).
- **What the game does:** rows 19 and 20 are exactly pass 1's GIF tags 13 and 14 (PRIM 3c and 3d, no ABE on either).
  ALPHA_1 (row 16) is 0, and rows 17 and 18 write pass 2's own TEX0 (slot 4, part 0). Table B's 1720 thus redraws the
  same triangles opaque with pass 2's texture, after pass 1.
- **Natively:** nativeSecondPass also admits that form (NativeSecondPass::blended false). The second batch then keeps
  pass 1's material (no GS blend) and samples its own texture, as a blended pass does.

**Evidence:**
- **Tests:** vp2s-bozo-native-models: map 109's rows give an opaque pass (slot 4, part 0, TEX0 213137e0); one tag
  matching that way and the other not is refused; the earlier blended cases are unchanged.
- **Maps:** 109 runs clean to the frame limit (its tower terrace draws).
- **Regression:** full ctest; regress4's scenes keep their hashes.

### Working-copy meshes with animated UVs (2026-11-25)

- **The case:** maps 264, 270, 271 and 535 stopped at "native mesh missing allocation provenance". The object's list
  (+77c, +7c2 set) named meshes that are neither a decoded file nor a published generated mesh.
- **What the game does:** the object keeps two byte copies of its model, +630 and +634, used in turn. The list names one
  copy's meshes, at the model's own mesh offsets. Compared with the disc model, only V2-16 words differ (map 264:
  762 words, every one a UV lane); the game animates the copy's texture coordinates (a waterfall).
- **Natively:**
  - A list mesh inside either copy, at one of the model's mesh offsets, is converted from the disc mesh at that offset.
  - Its positions and normals (the editable path) and its UVs are read live from the copy.
  - The UV bytes are found by running the disc mesh's own VIF codes as tools/vp2_meshes.py does (STCYCL addressing,
    STMASK / STROW, every unpack format). Vertex k's UV is row vertices + 4k + 1, and each pair must come from one V2-16
    unpack.
  - Every other word of the copy must still equal the disc mesh, or the model is refused.

**Evidence:**
- **Tests:** vp2s-bozo-native-models:
  - the walker finds the four UVs of a VIF stream in the fixture's disc mesh, and refuses a vertex without one;
  - listed captures through +630 and through +634 alone draw the copy's animated UVs;
  - a changed non-vertex word is refused.
- **Maps:**
  - 264, 270 and 271 run clean to the frame limit; map 264's waterfall draws.
  - 535 now stops later, in the collider chain 1fbe60 (via 1fe210).
- **Regression:** full ctest; regress4's scenes keep their hashes.

### Scene ownership of level-of-detail models (2026-11-25)

- **The case:** maps 10, 13, 14 and 280 stopped at "native model has no pending scene ownership". The model (class 154ca0)
  was drawn while the scene's pending object was a class 154dc0 object, which composedBy did not know.
- **What the game does:** 154dc0 and 154ca0 share the draw +60 = 246f50, a level-of-detail model.
  - 246f50 creates up to three levels (class 154ca0, 247234..247268) in the owner's slots +87c, +880 and +884.
  - While the owner is the pending object, it runs each level's +64 and its draw +11c (247318..247378), then its own.
- **Natively:** composedBy follows those three slots for any class whose +60 is 246f50, recursively, as it follows a
  composite 1599a0's slots and list.

**Evidence:**
- **Tests:** vp2s-bozo-models: an owner composes a level two slots deep; another class's +87c is not followed; a level
  does not compose its owner.
- **Maps:** 10, 13, 14 and 280 run clean to the frame limit; map 10's cathedral shows its characters.
- **Regression:** full ctest; regress4's scenes keep their hashes.

### Native occlusion culling: occluder leaf 222b10 and VU0 program 0xd58 (2026-11-25)

- **The case:** maps 99, 109, 280 and 471 stopped at 22293c, the clip-row loads of the occluder pass 222850.
- **What the game does (mod001):**
  - The scene pass 2200d0 asks 222850 for the occluders in front of its camera (at most 26). Their leaf 222b10 runs
    on VU0 with the clip rows camera +3f0 in vf24..vf27.
  - Each leaf writes a 9-qword record into VU0 data memory at vi1 = 8 + 9k:
    - the four corners (+220..+250) through the world rows +90, as program 0x1f0's transpose leaves them;
    - five unit plane normals: the camera position and each edge, n_k = (p_k+1 - p_k) x (p_k - e), and the face,
      n4 = (p0 - p1) x (p2 - p0), each scaled by RSQRT(|n|^2).
  - The normals are negated when the undivided clip face normal (c1 - c0) x (c2 - c0) has z > 0. A single-sided
    occluder (+21c) facing away is rejected first.
  - The leaf stores to its stack the clip corners, the face normal and the corners divided by their clip z. The compiled
    code turns these into outcodes, and +218 is the nearest clip z.
  - Then, per object sphere and per occluder no nearer than it, program 0xd58 (VU0 image uploaded from 312aac) computes
    the five distances (s - p_k) . n_k and (s - p0) . n4. It sets VI2 from the sticky sign of each distance minus the
    radius. When no sign is set, the object is occluded (+6a |= 0x10).
- **Natively (bozo/native_occlusion.cpp):**
  - The leaf's VU0 work is restated on PS2 float words in the listings' order.
  - Its stack stores land at their own sites.
  - The records live in a native per-pass array indexed like VU0 data memory.
  - 0xd58's verdict is read back through CFC2 at 220218.
  - A pass is open from 22293c to 220294 (a native site reached after the test loop or its skip), and a save waits for
    it.
  - The scene loop 2200d0, the pass 222850 and the leaf are signature-checked.
- **Note:** the orientation follows an orthographic winding (undivided clip x, y). A quad seen nearly edge-on can get the
  opposite orientation from its perspective view; that is the game's own rule, kept as it is.

**Evidence:**
- **Tests:** vp2s-bozo-occlusion: 200 occluders against a double-precision restatement (corners, unit normals, clip
  corners, projections, face normal). Program 0xd58 matches its restatement for spheres behind, in front, beside and
  4000 random spheres. 120 spheres straight behind a facing occluder are occluded.
- **Maps:**
  - 99 and 471 run clean to the frame limit.
  - 109 now stops at mesh second-pass routine 16.
  - 280 now stops at the scene-ownership boundary (with 10, 13 and 14).
- **Regression:** full ctest (99); regress4's scenes keep their hashes.

### Map 408: a sphere read before it is set counts as outside (2026-11-25)

- **The case:** class 172b40 (mod028) is in the scene before its setter (method +128, 498420: position +20 into +7f0,
  radius into +7fc) has run. The visibility pass 220b70 reads its sphere through method +5c; a watch run showed the
  bytes came from an earlier file buffer (x = NaN, radius -6.3e29).
- **User decision (2026-11-25): not visible until set.** In NativeScene::visibilitySphere, a sphere with a lane of
  exponent 255 or a negative radius is outside the frustum and not intersecting; the projected point stored at object
  +70 (220bb4, in the branch's delay slot) keeps the value already there.

**Evidence:** vp2s-bozo-graphics-install (map 408's bytes and a negative radius alone); map 408 runs clean to the frame
limit; full ctest; regress4's scenes keep their hashes.

### Native field UI pieces: picture, shadow frame, name tab, symbol, highlight; mod198 camera offset (2026-11-25)

- **The case:** maps 329, 333, 432, 433 and 446 stopped in the field UI layer at classes the native layer capture did not
  admit (167b80, then 165e00 under layer family 168010, then 167fe0); map 446 at 167b50, then 167ac0, then 167b20; map 215
  at a VU0 block of overlay mod198.
- **Ported (bozo/native_ui_text.cpp), each from its build's listing in PS2 float order (ps2f), captured at the build's
  "built" flag store (+3b) or last packet store and drawn by the native UI layer; the packets are never sent or decoded:**
  - **Picture 167b80 (4689f0):** one sprite of the field resource sheet (TEX0 as the pause logo's), rect +1f0, scaled by
    element +54, placed by 0.8 / 1.0687 from the frame origin; alpha converted unsigned.
  - **Shadow frame 167b50 (468620):** nine Gouraud quads in black from its vertex table 48dd50, 8 units around the element's
    rectangle through the display record's frame mapping; inner alpha int(0.5 (layer +e0 x element +28) / 128).
  - **Name tab of layer family 168010 (writer 46cb50, called by ornament 165e00's build):** path B (layer +365 set) is two
    sprites, rects +200 / +210, placed from the width of the layer's text (+108, as 2ef860 returns it) and drawn right to
    left in mode 3 (+367 & f); path A is the ported ornament 449580 plus an eight-vertex strip in 2b41ad (alpha 0 at its
    ends), appended to the ornament's plate. The ornament site notes path A from 449580's saved return address.
  - **Symbol sprite 167fe0 (46c3a0):** one sprite, rect by type +64, tinted 804040 (type 1, rows swapped), 404080 (type 0)
    or 808080; scales (1, 0.9333) when bit 5 of [*48e048] +de is set (3d4fe0 with mask 8), else (0.8, 1.0687). The uploader
    path (element +58 set) is refused until a map uses it.
  - **Highlight bar 167b20 (4683a0):** a six-vertex strip in 2b51bd, alpha a at the quarter column and int(0.2 a) at the ends.
  - **Text class 167ac0:** admitted like 15a600: the base text methods, a destructor that calls 2eeb00, and hooks that only
    set request flags on the owning layer 15fd30.
- **Cross-checks at each site:** the build's own registers or stack results (edges, colours, XYZ words, UVs) must equal
  the native computation; two registers (a1, v1) reloaded before 468614 were found this way and are not compared.
- **mod198 53aa74 (map 215):** the program-0x720 camera-offset block of mod037 5154f4 at other addresses and registers
  (quaternion SP+90, point SP+b0, stored through a1); nativeCameraOffset now serves both from one table.
- **Model light factor (map 487 diagnosis):** mode 3's specular term is squared `power` times; the VU saturates an overflow
  at +-max, so the native code now does too. Map 487 still stops: a vertex position and normal are already NaN before
  lighting; the model checks now name the failing value.
- **Signatures:** 468620, 4689f0, 46cb50, 46c3a0, 3d4fe0 and 4683a0 are checked in vp2_bozo_kernel.py.

**Evidence:**
- **Tests:** vp2s-bozo-ui-text: the picture with map 433's values (UVs at log2 8 and 7, alpha conversions), the shadow
  frame with map 446's, the name tab (both modes and path A's strip) with map 433's layer and rects, the symbol (types 0, 1,
  2, rect-sized and wide), the highlight with map 446's; vp2s-bozo-math: the mod198 camera offset.
- **Maps:** 329, 333, 432, 433, 446 and 215 run clean to the frame limit; 142 (mod037) stays clean.
- **Map 408 (open, asked):** class 172b40's sphere (+7f0) is read by the visibility pass before its setter (method +128)
  runs; a watch run shows the bytes come from an earlier file buffer. The user is asked how to define it.
- **Regression:** full ctest; regress4's scenes keep their hashes (frame limit reached).

### Native lens flare: its three element writers and the flash (2026-11-25)

- **The case:** 9 maps (108, 358-364, 504, 519) stopped at the lens flare's DMA kick 255ad0 (class 155b50).
  - Its build 255b60 writes one GIF packet each frame: ALPHA_1 0x48 (Cs As + Cd), depth test always, no depth
    write.
  - When +23e is set and the intensity f21 > 0, a flash: screen-width / 64 sprites of 64 × height from
    (0x800 − w / 2, 0x800 − h / 2), colour +230 with alpha FTOI(128 f21).
  - Then each element's +c, called with the light's window position f12 / f13, scale f14, angle offset f15,
    intensity f16 and stretch f17 / f18.
- **The three writers, ported in their EE float order (ps2f):**
  - **2550d0 (disc):** a fan (centre +14, rim +18 at +24 · f14). Then a strip to (+24 + +28) · f14 in the element's own
    words +18 / +1c; the writer does not scale these by the owner's colour as it does elsewhere. Then a strip to
    (+24 + (+28 + +2c)) · f14, ending in +20 at alpha 0.
  - **2549a0 (four rings):** ring k from R_k to R_k + w_k (R_0 = +28, w_k = +2c + 4k), colours +14 + 4k inside and
    +18 + 4k outside. The innermost and outermost edges are at alpha 0.
  - **253770 (rays):** per ray of the +44 table and per segment of angular width +3c, the triangles (centre, A, B) and
    (A, B, C). The tip C is at the mid angle, with alpha 0.
  - **Shared:**
    - Alpha min(FTOI(128 · f16 · +10), 128), with the compiler's unsigned clamp.
    - FTOI(0.2 r) + 9 points (at most 48), at angles f15 + 2πi / (n − 1) through 213fd0's sin/cos.
    - Nothing is drawn when the outer radius leaves the window.
    - Colours are (c · o · 0x80808081 >> 32) >> 7.
- **Natively:**
  - Sites at the build's entry, at each writer's entry (from the build's loop) and at the flash (256408, a delay
    slot) record the triangles.
  - The kernel turns the draw's enqueue 255b4c into the job's completion 255b10. Its delay slot 255b50 is the native
    site that draws them: untextured, Gouraud, GS blend 0x48, in GS window pixels.
  - The compiled writers still build their packet, which is never kicked or decoded.
  - The writers, the completion and the build are signature-checked in vp2_bozo_kernel.py.
- **Note:** native sites cannot sit on a `jal`; the recompiler fails silently. They go on its delay slot.

**Evidence:**
- **Tests:** vp2s-bozo-flare. The three writers are restated in double precision from the listings: 300 cases,
  34,402 triangles; positions within the 12.4 truncation, colours and counts exact. Also off-screen culling, the
  flash's sprites and alpha, and the colour scale.
- **Maps:** all 9 run clean. Map 360's sun shows its glow through the trees.
- **Regression:** full ctest; the four scenes keep their hashes.
- **Atlas:** 525 of 552 maps clean.

### Map 142's rain (mod037): linear emitter, camera offset, the sprite and plain emitter copies (2026-11-25)

Map 142 (a forest at night, in the rain) runs mod037 particle classes. Each is now native:

- **Producers:** 1781c0 / 178870 / 178ce0 (and their word-identical vtable copies 179ee0 / 17a590 / 17aa00) do their
  own set-up, then call 175920's gated producer 3d58e0; the draw is the base 22f140. They are admitted.
- **Camera offset (5154f4):**
  - It turns the camera's quaternion (s2+30) into rows with program 0x720, then dots them with (0, 0, −320, 1) in
    the listing's lane orders, giving SP+50. The camera's +20 copies that to its position.
  - The w lane comes from vf11, which this code never writes. As for the segment box, only xyz is stored, and SP+5c
    keeps the 1 the CPU wrote.
- **Linear emitter step (516830, a leaf):** dt; per 0x60-byte record, P.xyz = (p + 0) + v dt to the output and back
  into the record. No box.
- **Sprite motion (51ed80):** 3cb370's four blocks with other registers (two swapped), a third copy in
  nativeSpriteMove's table.
- **Plain emitter copy (5220f0):** 2920e0 word for word (126 VU0 words, same frame, registers and records).
  - Its sites are the plain ones 290010 higher up to the particle loads, and 290020 higher from them.
  - Its helpers 522a40 / 522bd0 are 298dd0 / 298f60 at +289c70; their spill words are retired.

**Evidence:**
- **Tests:**
  - 256 linear-emitter particles through the VU0 reference, plus 2 refusals.
  - The sprite-motion test runs all three copies (288 moves).
  - The plain-emitter test runs half its seeds through the mod037 copy's addresses.
  - Three camera offsets (identity and two quarter turns), w untouched, plus 2 rejections.
- **Maps:** 142 runs clean (its rain is drawn).
- **Regression:** full ctest; the four scenes keep their hashes.
- **Atlas:** 516 of 552 maps clean.

### Negative particle colours, UI layer admissions by code, colour morph 29b520, mod037 (2026-11-25)

- **Negative particle colours (maps 136, 140, 299, 304):** the lighting pass multiplies by row 13 and clamps to
  [0, row 0]. So a negative point colour lit by it draws as 0, and unlit it wraps in the GIF byte (−1 → 0xff).
  - The refusal that remained for the lit case is gone.
  - The ribbon test's rounds with colours from −80 up (lit and unlit) match the words of images 3, 4, 5 and 7.
  - A negative tint is still refused.
- **UI layers (maps 2, 329, 333, 432, 433, 446):** the pause-kind layer now admits its entries by their code, not
  their address:
  - a flushing producer anywhere (map 446's 3b2fd0 behind thunk 3b3180, word for word 3afca0);
  - the bracketed completion 44a540 behind thunk 44a710 (maps 329-433);
  - a deferred completion with the 2f2390 prologue anywhere (map 446's 467f30, flags at +744..);
  - an object teardown that is a thunk to a wrapper calling only the base 2ef0f0 (map 2's 490580).
  - Text class 168b30 (map 2's overlay, a 15a450 subclass with its own update 4908b0) is admitted. Its update calls
    the base 2efce0 first and only sets flags.
- **Colour morph 29b520 (maps 286, 537):** writes MMI-packed RGBA8 colours into a mesh's table. vf3 = (t, 255).
  - Each entry is FTOI0(c1), or FTOI0(max(min(c1 · 1 + c2 t, 255), 0)). In block C, c1 is the integer colour the EE
    unpacked into r8 (QMTC2).
  - The loads capture c1 / c2 / t, and the QMFC2 sites set r8 (128 bits) in ps2f words.
- **mod037 (map 142):** the overlay at 514080 that map 142 jumps into was captured from end-of-run RAM and
  registered. Its particle class 1781c0 places the emitter relative to the camera, then calls 175920's gated producer
  3d58e0; it is admitted.

**Evidence:**
- **Tests:**
  - Ribbon test rounds with negative colours, against images 3, 4, 5 and 7.
  - The particle-draws test's lit negative now draws alpha 0.
  - UI test: the second flushing producer, the bracketed and the third deferred completion, and the wrapped
    teardown, each with rejections for another word.
  - 256 colour-morph entries over four blocks against float arithmetic, plus FTOI0 saturation and 2 rejections.
- **Maps:** 63, 76, 136, 140, 143, 286, 299, 304, 462, 537 run clean. Maps 329-433 and 446 now stop at the picture
  elements 167b80 / 167b50. Map 2 runs clean; map 142 reaches mod037's emitter step 516870.
- **Regression:** full ctest; the four scenes keep their hashes.
- **Atlas:** 515 of 552 maps clean.

### Table-B 32 / 34: the emboss redraw; the ray-sphere hit test 3e6c20 (2026-11-25)

- **Routines 32 and 34 (maps 459, 460, 461):** after the kick, table B redraws the mesh with its UVs shifted along the
  light. It is emboss bump mapping.
  - **The shift** (1bc0..1e48 in set 0, shared by 32 and 34):
    - For each triangle t of a strip, per axis c: the plane through (p_c, u, v) gives T_c = B / A and B_c = C / A.
    - With L = mem[37] · s (point mode: normalize(p[t+2] − mem[37]) · s), vertex t's 12-bit UV becomes
      FTOI12(ITOF12(uv) − (T̂·L, B̂·L)). A strip's last two vertices take its last triangle's shift.
    - The scale s is row 16.y (0.01 here). mem[40].w selects point mode. mem[37] is as the object set-up leaves it:
      row 37 through O's rigid inverse with table A and mem[40].w, else Rn^T · row 37.
  - **Its redraw** (1808 → the vertex loop 0918): the mesh again, with the tags that rows 13 / 14 hold then and
    ALPHA 0x48 (Cs As + Cd).
    - 32's packet is pass 1's rows 8 / 9 / 10. Map 459's mesh draws pass 1 subtractively (0x42: Cd − Cs As), so 32
      adds the shifted copy.
    - 34's packet is rows 16 / 17 / 18. It follows routine 16's pass, which has copied rows 19 / 20 (PRIM with ABE)
      into the tags and drawn with row 16's 0x42.
  - **Natively:**
    - nativeEmbossStrips runs in VU float words (ps2f). A 1 / 0 saturates, so degenerate triangles shift by nothing,
      as on the VU.
    - The model path adds the pass after pass 1 (32) or after the 16 pass (34), in routine order.
    - It is refused when a UV-generating routine, the shells, the projector or lines take part, or when a pass routine
      precedes 32.
  - Routine 16's pass now admits a nonzero row 16.y. That is the ALPHA register's high word: FIX is its low byte,
    used when C = 2. 52 / 54 stay refused behind their gate.
- **Ray-sphere hit 3e6c20 (map 461):** the hit test's sphere follow-up (from 3e7120 / 3e72e0). It works on the segment
  a2 (O, D) and the sphere a1 (centre in the hit object's space, radius w).
  - C = the hit object's VF1..VF4 (358cd8) · centre, E = O − C.
  - a = D·D, b = D·E, c = E·E − r², disc = b² − a c, written to SP+0. The EE branches on it.
  - The hit points O + D t (t = −b / a, or (−b ∓ √disc) / a) go to a3 / a3+10. Only the written lanes are stored.

**Evidence:**
- **Tests:**
  - The shift against its own microcode, lifted with the PS2Recomp lifter and run as a test-only oracle on random
    strips (tests/bozo_emboss_oracle.inc): directional, point, and strips with repeated vertices. 48 strips, 651
    vertices, every UV within 1/4096. The lifted run also showed the result does not depend on incoming registers.
  - 513 ray-sphere cases match ps2f arithmetic in the listing's order: 261 crossings, 251 misses and an exact tangent.
    Another caller and a changed word are refused.
- **Maps:** 459, 460, 461 run clean. Map 459's cave pillars show the relief.
- **Regression:** full ctest; the four scenes keep their hashes.
- **Atlas:** 504 of 552 maps clean.

### Slim emitter 291140; opaque fogged line strips; mesh algorithm 34 behind its gate (2026-11-25)

- **Slim emitter (maps 46, 48, 272, 459, 460, 489, 514):** these stopped at 2911e0, the step of mod001 291140 (frame
  0x150, called from the driver at 22ed38).
  - It is the plain emitter 2920e0 compiled again for records of 0x60 bytes, with no colour, rate or change.
    - Setup: dt and the drift only.
    - Loads: p +10, v +30, A +50, acc +40.
    - The same curve and main block, minus the colour.
    - Three record stores: A, P, V.
    - Kind 2's squares go to sp+140 and kind 5's rows to sp+130.
  - Its trail tails are the plain emitter's 48 words in order. Its hook helpers 2994b0 / 299640 are 298dd0 / 298f60 at
    +6e0, and their spill words are retired as theirs are.
  - nativeRowEmitter now takes it as a third variant. All 99 of its VU words are sites.
- **Opaque fogged line strips (maps 46, 48):** next they drew line strips with tag 0x20154000 (PRIM 0x2a: FGE, no
  ABE). This is admitted as the points' 0x20104000 is: ABE and FGE are read from the tag, so the strips are drawn opaque
  and fogged.
- **Mesh algorithm 34 (maps 459, 460, 461):**
  - Table A's 34 is a bare JR vi10. Table B's 34 (1ba8 in set 0) is the same code in every VU1 set that has it.
  - It is 32's routine with the register packet from rows 16 / 17 / 18 and ALPHA 0x48, instead of rows 8 / 9 / 10.
    The delay slot of its table entry loads the gate, row 17.w, as for 32 / 52 / 54.
  - 34 is now admitted with them: it is refused only when the live row 17.w is set.
  - The three maps have the gate set. Row 16.y = 0.01 is the scale of 32's UV shift (1bc0..1e48: a tangent frame from
    the strip's positions and UVs, the UVs moved along the light, then redrawn through 16's tail). They now stop at that
    named boundary.
  - The second-pass refusal prints its material rows.

**Evidence:**
- **Tests:**
  - 300 slim-emitter particles (450 trail points, five store kinds, curves, three trail kinds) through the VU0
    reference, word by word. A wrong record and a foreign word are refused.
  - The ribbon test's strips with tag 0x20154000: drawn opaque and fogged, equal to image 4's words.
- **Maps:**
  - 46, 48, 272, 489, 514 run clean.
  - 459, 460, 461 stop at routine 34's pass.
- **Regression:** full ctest; the four scenes keep their hashes.
- **Atlas:** 501 of 552 maps clean.

### Sprite step: particles without a written position are skipped (2026-11-25)

- **The case:** map 464's live sprite particles 6..11 hold leftover words in their position (f237f925 f714e940
  ff82a22f: exponent 255 and other non-positions). The step's box (3ca828) refused them.
- **User decision (2026-11-25):** "Skip them natively".
- **Now:** a moved point with an exponent-255 or denormal lane is not included in the driver's box. The particle's
  records and draw are left as they are.

**Evidence:**
- **Maps:** map 464 runs clean.
- **Regression:** full ctest 97/97; the four scenes keep their hashes.
- **Atlas:** 496 of 552 maps clean.

### Push-out loop 397780: a pair without objects keeps the registers unknown (2026-11-25)

- **The case:** 4 maps (216, 350, 351, 436) stopped on "object pair spill without registers" at 3984f4.
  - 397780's pair set-up 1f9130 returns at once when either member has no object (+4 = 0). It loads no registers.
  - The loop does not test that: it spills vf1..vf9 to sp+3a0, calls the second object's +20 / +64, restores
    them, reloads vf8 from sp+460 (398608) and runs 1f88d0.
  - The registers the game spills there are whatever the last pair left. The native state holds none when no pair
    has been set up since the run began (these runs start from a save state).
- **Now:** as for 430180, the spill marks its frame and leaves its slots; the restore returns the unknown set; and
  398608's reload leaves an unknown set unknown. A reader that needs the registers still refuses. None did on
  these maps.

**Evidence:**
- **Maps:** all 4 run clean.
- **Regression:** full ctest 97/97; the four scenes keep their hashes.
- **Atlas:** 495 of 552 maps clean.

### Flat fades with their own blend; mod149 and mod049 captured (2026-11-25)

- **Fade blend (maps 137, 138, 145, 146):** these flat fades (class 161230, mode 0) have +f4 = 2.
  - The builder (3d37cc) sets ALPHA_2 from the table at 3140e0, indexed 2 for +f4 0 (0x44, normal), 1 for +f4 2
    (0x148, Cs As + Cd: additive), 7 for +f4 1, else +f4 itself.
  - The fade now carries that ALPHA, and the draw applies it as GS blend factors unless it is 0x44. Factor 3 is
    refused.
  - captureFade and beginFade no longer require +f4 = 0.
- **Modules:** map 372 / 374 jumped to 0x533460 (mod149, slot 0x532200), and map 452 to 0x514c70 (mod049, slot
  0x514080). Both were captured from end-of-run RAM and registered.

**Evidence:**
- **Tests:** the flat-fade test without the +f4 rejection (any table index is now admitted).
- **Maps:** all 7 run clean.
- **Atlas:** 491 of 552 maps clean.

### Row-matrix points (mod003 35f4f8 / 410da0); the second sprite-motion copy (361ea0) (2026-11-24)

- **The case:** 4 maps (104, 105, 130, 444) stopped at 35f4f8. There, LQC2 vf1..vf4 load the rows at a2, then
  410da0(a0 = a1 = s0+30+16 i), for i < 8, takes each point in place through them.
  - The lanes sum as x ((x+y)+z)+w, y ((y+x)+z)+w, z ((z+y)+x)+w, w ((w+y)+z)+x.
  - The store is the jr's delay slot (410dec).
- **Then:** the same maps reached 361ea0, the +10 of classes 15c0c0 / 15c710. It is 3cb370's four blocks at other
  addresses. Their step 35ff80 loads its own box point (a2), so it is a box-triplet entry.
- **Now:**
  - nativeRowPoints captures the rows at their loads and transforms each point at 410dec, only when 410da0 returns
    to 35f524. It uses VU0 macro arithmetic (ps2f mul, nearest add): the older rowPoint helper's rounding differs
    from the VU0 reference.
  - nativeSpriteMove takes the second copy's sites.

**Evidence:**
- **Tests:**
  - 256 row points through the VU0 reference word by word.
  - The sprite-motion test runs both copies (192 moves).
- **Maps:** all 4 run clean.
- **Atlas:** 484 of 552 maps clean.

### Sprite-particle motion (mod003 3cb370 / 3ca780, classes 1609a0 / 160bc0) (2026-11-24)

- **The case:** 6 maps (463-468) stopped at 3cb3f0. That is the +10 of field emitter classes 1609a0 / 160bc0,
  called from the driver at 22ecf8.
- **The +10:** vf3.x = dt (QMTC2 3cb3f0 / 3cb5ec). Then, per live particle, one of four blocks does LQC2 vf1 = p,
  vf2 = v; P.xyz = (p + 0) + v dt (ADDA, MADDx; w stays p.w); two SQC2 (the output and the record).
- **The step (3ca780, +18):** it copies each record to the output on the EE. It extends the driver's box with MINI
  / MAX of vf1, which it never loads.
  - vf1 is still the +10's last moved point: the +14 (3ca9c0) returns at once, and the driver runs no VU0 between.
  - So every particle includes that one point, as the game does.
- **Now:** nativeSpriteMove runs the four blocks and includes that point at 3ca828.
  - The bounds error now prints the point's words.

**Evidence:**
- **Tests:** 192 moves through the VU0 reference (four blocks, both dt sources), both destinations compared whole.
- **Maps:** 463, 465, 466, 467 and 468 run clean.
  - Map 464 stops at the box: its live particles 6..11 carry words such as f237f925 f714e940 ff82a22f in their
    position. Their records hold no position the game wrote; they look like other data. This is left for the
    user to decide.
- **Atlas:** 480 of 552 maps clean.

### Haze: mask and gamma together, any depth shift, the two-lobe path (2026-11-24)

- **Mask and gamma together (11.z = 1, 11.y = 1; maps 82-85, 491):** the listing applies the mask (1808..1860)
  and then the gamma (1878..18c0). hazeVertexColour already composes them; nativeHaze now admits it.
- **Depth shift 3 (maps 392, 407, 414, 426):** the packet builder 2c5580 is general in the shift. It does shift
  doublings, then adds 2^(shift-1) Ad / 128 into blue's low shift bits. Shifts 1..8 are admitted. The test's GS
  model was fixed below shift 5.
- **Two lobes (8.x = 1; the same four maps):** vertex routine 1410 branches to 1520..15e8.
  - The cosine is not clamped by 1.w (no MAXw).
  - A second lobe 8.y / (8.z + 8.w cos)^1.5, weighted by qword 6, joins Rayleigh and the first Mie lobe in the
    scatter.

**Evidence:**
- **Tests:** shift 3's indices against the step-by-step GS model; the two-lobe and both-flags colours differ from
  their single-path forms. On map 392's real constants and tiles, the six vertices of tile (row 3, column 6)
  computed by this formula equal the VU1 analysis interpreter's bytes exactly (92 94 79, 93 95 79, ...).
- **Maps:** all 9 run clean.
- **Atlas:** 475 of 552 maps clean.

### Lens flare: the element loop's projections (2026-11-24)

- **The case:** 9 maps (108, 358-364, 504, 519) stopped at 256698. That is inside the lens-flare owner's draw
  (class 155b50, block entry 256038): the loop over its element list (+21c, classes 155ad0 / 155b10 / 155b30).
- **What it does:** it projects each element's point at SP+2b0 with program 0 (LQC2 vf5, VCALLMS 0, CFC2.I, SQC2 vf6
  back to SP+2b0). The matrix is vf1..vf4 as the flare block loaded them from SP+360.
  - Nothing between writes vf1..vf4. The elements' +c (2550d0 / 253770 / 2549a0) use no COP2 except through
    213fd0, which uses vf12..vf20 and vf31. 120fa0 / 120f70 use none.
- **Now:** nativeFlareProjection keeps the rows after its store and projects the loop's points with them.

**Evidence:**
- **Tests:** after each of the 128 flare cases, two element points projected in place match the ps2f oracle
  (384 projections).
- **Maps:** all 9 pass 256698. They stop at the flare packet's DMA kick (D2 QWC write at 255ad0, the owner's +234
  / +238). The flare draw itself is not native yet.

### Height grids: normals pass (29eb48) and the grid element (class 163e30) (2026-11-24)

- **The case:** 8 maps (132, 133, 323, 360, 364, 452, 457, 458; lava and water surfaces) stopped at 29eda4.
  That is the height-grid simulation's normal pass, which the element's +1c (3f3260) runs before the frame's
  animator.
- **The normals (29eb48):** per interior point, the EE stores the gradient (h(x+1) - h(x-1), -[+30].y,
  h(z+1) - h(z-1)) at sp+80.
  - LQC2 vf1 = sp+80, then VCALLMS 0x9b0: the main image's normalise. That is vf3.xyz = vf1 * rsqrt((x^2 + y^2)
    + 1 z^2), vf3.w = 1, with vf31 = (1, 1, 1) from 29eda4.
  - The loop is pipelined: each SQC2 vf3 stores the call before it, the last one after the loop.
  - CFC2.I t1 = vi0 is 0.
- **The element (+10 29e8f0, plain EE code):** for each of the mesh's N vertices, with index = u16 descriptor[k]:
  - position.y = (*(e+40))[index];
  - the normal = the qword (*(e+4c))[index].
  - Its +18 (29ef10) has no group test: every included mesh moves the cursor by (2N + 15) & ~15.
- **Now:**
  - nativeHeightNormals runs the normals pass.
  - The animator admits 163e30 (code hashed) in its first pass, before positions and normals go back to the packet,
    and skips it in the second.

**Evidence:**
- **Tests:**
  - 176 normals against the main image's 0x9b0 transcribed through the VU0 reference, pipelined as the loop is.
  - 24 grid meshes: positions.y and normals; a mesh outside the element's group bits keeps its vertices but still
    moves the cursor; an index past the grid is refused.
- **Maps:** 5 of the 8 run clean (132, 133, 323, 457, 458; map 132's lava surface draws). 360 and 364 reach
  256698; 452 jumps to a missing module (0x514c70).
- **Atlas:** 466 of 552 maps clean.

### Second emitter class's mod003 copy; particle collision shapes; opaque particle points (2026-11-24)

**Second emitter class's mod003 copy**

- **The case:** 20 maps stopped at 40cfa0 / 40cfa8, in prepare 40cf30 of field classes 162440 / 162550 / 162660.
- **What it is:** 156500's code once more. Prepare 40cf30 and step 40c590 have every site 177010 higher and the same
  0xb0 records. Their hook helpers 4102d0 / 410460 are 298a60 / 298bf0 word for word.
- **Now:** nativeSimpleEmitter keeps a variant per prepare (156500, 156610's 0x80 copy, this one). Prepare and step
  must agree. The helpers' hook words are retired.

**Particle collision shapes**

- **The case:** maps 182-188 reached 223580 / 223360: the +90 of the collision objects the emitters' 2240c0 walks.
  The call is test(shape, A, B, V, out velocity, out point) -> hit.
- **Sphere 223360** (centre +240, w = 0.5; r +224; r^2 +228):
  - sp+0 = (|A - c|^2, |B - c|^2);
  - on a hit, n = m / |m| with m = ((A - c) + (B - c)) * c.w;
  - the point c + n r, where r is the vf21 loaded from sp+0 before 22342c reuses sp+0;
  - the velocity below with s = (+260) * n and k = +230.
- **Rectangle 223580:**
  - sp+280 = ((A - P).N, (B - P).N) and the projection X = B - N (B - P).N;
  - with +221, a second plane for A;
  - sp+260 = M X (rows +2c0) for the bounds +230 / +238;
  - on a hit, the point X and the velocity with n = N, s = (+2b0) * N, k = +250;
  - with +222, sp+50 = M' X (rows +340) for the effect calls. The 32-register spill around them is retired.
- **Velocity:** W = V k.x; d = sum(W * n); e = (((s.x + s.y) + d) + s.z) k.y; out = n e + (n e + V) k.z.
- **Stored w lanes:** stores whose w lane holds a register leftover keep the destination's w. No draw reads a particle
  position's w.

**Opaque particle points**

- Points may also come without ABE: tag 0x20104000 (PRIM 0x20, FGE only; maps 182-188). They are drawn opaque.

**Evidence:**
- **Tests:**
  - The collision shapes against the VU0 reference word by word: 38 / 62 sphere hits / misses, 20 / 80 rectangle,
    25 second planes, 3 effect transforms. Every store is compared.
  - The second-class emitter test runs all three copies (1080 particles).
  - Image 3 runs four more rounds with the opaque tag (224 point captures).
- **Maps:**
  - Of the 20 emitter maps, 6 are clean. The others stop at:
    - 29b554: 286, 537;
    - mesh provenance: 264, 270, 271, 535;
    - table B: 63.
  - Maps 182-188 now run clean; 62 and 288 already reached a line-strip tag, now ported.
- **Atlas:** 461 of 552 maps clean.

### Haze gamma variant (11.y = 1, 11.z = 0); particle line strips with fog (2026-11-24)

**Haze gamma variant**

- **The case:** 14 maps (259-271, 535) stopped on "haze scattering variant (0 1 0)". The VU1 program's flags at
  constant qword 11 select:
  - at 17f8, 11.z: the elevation mask (1808..1860);
  - at 1870, 11.y: the gamma (1878..18c0) instead of 128 * scatter (18c8).
- **The gamma:** 256 * exp(11.x * ln(scatter / 2)), clamped to 255.
  - **ln, 19b8:** t = (x - 1) / (x + 1). The result is 2t plus the coefficient qwords 13.. (2 / (2k + 1)) on t^3,
    t^5, t^7, t^9, stepping by t^8: 12.x qwords in the loop at 1958, then one more.
  - **exp, 1c60:** 1 + |a| + q21 . (|a|^2 .. |a|^5), then 12.y more qwords with those powers multiplied by a itself.
    That is the program's own step (vf24 = the argument, not a^4). The reciprocal is taken for a negative argument
    (MAC sign & 0xe0).
  - The series are evaluated as written. With no light (scatter 0) they give 0.1655, byte 42, where a true power
    would give black.
- **Now:** hazeVertexColour takes the mask and the gamma from their flags. nativeHaze admits (11.y, 11.z) = (0, 1)
  and (1, 0).

**Line strips with fog**

- **The case:** maps 62 and 288 draw mode-1 particles (image 4) with the fog variant (+32c) and the tag 0x20354000
  (PRIM 0x6a: line strip with FGE).
- **The fog variant** (0a30..) is image 3's, with one difference:
  - each vertex's F = clamp(fog.x + fog.y q, 0, 255);
  - a chunk's first vertex is coloured from vf18 before its load (row 96's FTOI0 in the first chunk, 0 after);
  - the difference: it judges each vertex's guard one vertex ahead (CLIPW 0b08), so the FCSET 0xffffff at a strip's
    end (0b30) replaces the next strip's first judgement. In every strip after a chunk's first, the segment from its
    start to the next vertex is not drawn.
- **Now:** the material fogs only with FGE and the variant.

**Evidence:**
- **Tests:**
  - Haze: with the program's constants and no light, exactly 0x802a2a2a. The VU1 analysis interpreter gives 42 on
    map 259's real constants. ln / exp near 1 match; a series past its constants is refused. The forest's six mask
    colours are unchanged. The scene-effects fixture sets 11.z.
  - Line strips: four rounds of the fog variant against image 4's words, F included (168 strip captures).
- **Maps:**
  - The haze maps pass: 8 clean, 6 reach 40cfa8.
  - Maps 62 and 288 run clean.

### Glow above strength 8: the further level passes (2026-11-24)

- **The case:** 15 maps (359-375, 513, 550, 555) stopped on "glow multi-pass level gain (2d4dc4)". Their glow
  strength (+dfc4) is above 8, so level = strength / 2 is above 4.
- **What the game does** (2d4ca0):
  - Level 0's colour is 255, and f = level / 4 is kept.
  - 2d5058 then repeats while f > 0. Each pass redraws the level copy over itself, with the same sprite and
    ALPHA 0x08 (TEX0 is the copy's own buffer, from 2d8ef0 / +13120). Its colour is 255 with f /= 4 while f > 4,
    then int(64 f + 0.5) and f = 0.
  - Each pass doubles colour / 128 over the clamped copy, as level 0 does.
- **Now:** glowGains returns those passes. The effect draws each as copy -> image 4 with its gain, then back.

**Evidence:**
- **Tests:** the gain schedule at strengths 9 (one pass, 72), 40 (255, 80) and 100 (255, 200), and no pass at 8.
- **Maps:** none of the 15 stops on the gain. 9 run clean. The others stop at:
  - 256698: 359, 363;
  - 29eda4: 360, 364;
  - a missing module at 0x533460: 372, 374.
- **Atlas:** 440 of 552 maps clean.

### General particle emitter: mod003's copy for the field classes 162330 / 163fa0 (2026-11-24)

- **The case:** 17 maps (137-147, 376, 479-561) stopped at 40ea08, in 40e990: the +c of field emitter classes
  162330 / 163fa0. Their vtables are 154810 / 154a30's with mod003 code:
  - prepare 40e990 is 2451d0;
  - step 40d1b0 is 2439f0;
  - +14 3f56a0 is 23fa40;
  - +1c is 405b20.
- **What differs:** every VU0 site of the prepare and step sits 1c97c0 higher (the +14's sit 1b5c60 higher). The
  only other differences are:
  - two scalar table addresses (3563a0 / 356370 become 48d730 / 48d700), read by EE code, not by these sites;
  - the parent-hook helpers 40f420 / 40f5b0, which are 245540 / 2456d0 word for word, 1c9ee0 higher.
- **Now:**
  - programCanonical maps the copy onto the general emitter's sites. Its records are 0x170 bytes, as the general
    step's. The 0x140 stride is now chosen only for the battle copy (1585f0), not for any copy.
  - The step's random draws map the same way.
  - 40f420's hook words are retired.
  - 3f56a0's 48 box triplets are listed, each load / MINI / MAX word checked against the image.

**Evidence:**
- **Tests:** the general emitter test runs both copies. All 384 particles (576 trail points) match the VU0 reference.
- **Maps:** all 17 pass 40ea08, and 11 run clean. **Atlas:** 431 of 552 maps clean. The others stop at:
  - an unported fade type/mode (class 161230, mode 2): 137, 138, 145, 146;
  - a live table-B pass (routine 32/52/54): 140, 143.

### Particle points without fog (image 3, PRIM 0x40) (2026-11-24)

- **The case:** 10 field maps (61-93, 190-193) stopped on "particle image 3/5 GS state (ALPHA reg 42, tag
  20204000:41)".
  - Their owners (class 154180) draw in mode 0: image 3, one GS point per particle.
  - Their GS row block's tag has PRIM 0x40 (points, ABE) where the ported one has 0x60 (points, FGE, ABE).
  - ALPHA_1 is 0x148: Cs * As + Cd, additive.
  - No fog variant is set (+32c = 0) and lighting is off (+310 = 1).
- **Now:** image 3 accepts both tags. The material fogs only when the tag's FGE is set **and** the owner selects the
  fog variant. Without FGE the GS never fogs, whatever F the variant writes. The variant's first-point colour quirk
  follows the variant, not FGE.

**Evidence:**
- **Tests:** the image 3 test runs four more rounds with the no-FGE tag (168 point captures in all). Positions and
  colours match the VU program's words; the material has no fog and every F is 1.
- **Maps:** 9 of the 10 run clean. Map 76 reaches a live table-B pass (routine 32/52/54).
- **Atlas:** 420 of 552 maps clean.

### Vertex colour scale element (class 1594d0) native; chain filter fixed (2026-11-24)

- **The case:** 22 maps (61-91, 155-208, 467, 515-518) stopped on the animated vertex element class 1594d0.
- **What it is:** its +10, mod001 2a1a40, runs VU0 program 0xca0 of the image uploaded from 31391c (EE 313dc0).
  - Its mesh record's +10 is the 4-byte vertex stream: source u16 +1e, as the loader fills it at 21a110.
  - Its descriptors walk like the UV scroll's: count at +0, index bytes from +10. Its +18 is the scroll's code.
  - For each listed index, each byte b becomes `ftoi0(max(min(itof0(b) * s, 255), 0))`, with s the element's
    +40..+4c per lane.
  - The EE loop loads word k before storing word k-1's result, so a repeated index is scaled once. A count
    below 1 still scales the first index.
- **Now:** colourScaleMesh runs it in the animator's second pass, then writes the stream back to the packet. The
  code and the micro program are hashed. It is refused beside the battle colour or flash elements, whose order
  against it would matter.
- **Chain filter fixed:** the list builder (218b10) and the loader's data walk (219b50) take an element only when
  +d **and** +18 are set. The native chain took +d **or** +18.
  - An element whose +1c expired clears +18. That element (a UV scroll on maps 91 and 191) was counted, which
    shifted the data index.

**Evidence:**
- **Tests:** 60 meshes match the 0xca0 listing and the 2a1a40 loop, with repeated indices, clamped lanes, zero
  counts, and 20 meshes behind an expired chain element. An index past the stream and changed code are refused.
  The env-map and colour-scale fixtures now set +18 as live elements do.
- **Maps:** none of the 22 stops on 1594d0. 15 run clean. The others stop at:
  - the particle image 3/5 GS state (ALPHA 42): 61, 76, 91, 191;
  - the main loop waiting at 0x112150, as map 160 already does: 199, 202;
  - algorithm 3cb3f0: 467.
- **Atlas:** 411 of 552 maps clean.

### Particle emitter class 156610 native (the 0x80-record copy) (2026-11-24)

- **The case:** 18 maps (61-93, 189-193, 459-461, 487, 490) stopped at 2953a8. That is the prepare (vtable +c,
  295330) of emitter class 156610, owned by class 154180 at owner+0xa90. Its step is +18, 2949a0.
- **What it is:** the second emitter class (1563f0 / 156500: prepare 295f20, step 295580) compiled again for particle
  records of 0x80 bytes:
  - the prepare is 295f20's code word for word;
  - the step is 295580's except the record index (`s4 << 7` for `s4 * 0xb0`, three instructions fewer);
  - every VU0 site sits exactly 0xbf0 lower.
- **Now:** nativeSimpleEmitter also runs 294b18..29540c, looking its sites up at pc + 0xbf0. The words are still
  checked at the real pc. The record stride (0x80 or 0xb0) is fixed by the prepare that ran, and a step of the other
  class is refused.

**Evidence:**
- **Tests:** the second-class emitter test runs twice, the second pass with every site shifted and 0x80-byte
  records. All 720 particles (1080 trail points) match the VU0 reference.
- **Maps:** none of the 18 stops at 2953a8 any more. Maps 89, 189 and 490 run clean. The others stop at:
  - the animated vertex element class 1594d0: 61, 64, 76, 91, 191;
  - particle image 3/5 GS state (ALPHA 42): 90, 92, 93, 190, 192, 193;
  - algorithm 2911e0: 459, 460;
  - mesh algorithm 34: 461;
  - a nonfinite model input: 487.
- **Atlas:** 396 of 552 maps clean.

### Countdown timer HUD (class 168e10) native; mod046 captured (2026-11-24)

- **The case:** the 32 timer maps (289-321, Rufus's soul: "If the timer at the bottom left reaches zero...") stopped
  at the UI layer on element class 168e10, mod008's timer, whose build 48fea0 writes its own GS packet. The build
  runs once per +3b clear, in GS context 2 with ALPHA_2 0x44 (0x3140f0). It draws:
  - REGLIST sprites A and B (PRIM 356, RGBAQ, UV, XYZ2, UV, XYZ2) over the field resource image (the frame);
  - a Gouraud strip (PRIM 24c: three RGBAQ, two XYZ2 each);
  - then up to five glyph sprites over the uploader entry its 4430c0 call names: minutes tens unless under 10,
    minutes, the colon (hidden on its blink), seconds tens, seconds. Their colour is 0x404080 when time is low.
- **Now:**
  - mod008's site list (vp2_bozo_kernel, the builder's code hashed whole) observes each register the builder stores.
    The store words are checked and the register is read from the word; the packet is never read.
  - At 490640 it reads the uploader query (s2, s0).
  - nativeTimerSprite / nativeTimerStrip decode the words. The plate (frame icons, strip, late glyph icons) is drawn
    by the native UI layer, which now admits 168e10 with its captured plate.
  - A native site may not sit on a jal: the uploader query site is the `move a0, s2` before it.
- **mod046 (slot 0x514080)** was captured from map 290 (12 timer maps jumped to 0x515070).

**Evidence:**
- **Tests:** a sprite from stored words (12.4 corners, 10.4 UVs over 256 x 64, Z), and the strip's four triangles
  and colours.
- **Maps:** 31 of the 33 now run 850 frames clean; map 300 shows "7:52" at the bottom left with its bar. Map 304
  reaches routine 32's live table-B pass (refused), and map 299 a negative particle colour.

### Field overlays get their pointer-only entries (2026-11-24)

- **The case:** maps 289-321 (33 maps) stopped on "no code at 0x48f2b0", 27 frames after the warp. The module at
  0x48ef00 is mod008, byte-identical in RAM and on the disc. 0x48f2b0 is a function reached only through a vtable.
  tools/find_entry_points.py lists it in build_usa/entries/mod008.txt, but vp2_bozo_prepare applied those gap
  entries to captured modules only.
- **Now:** the field overlays mod004-mod013 (slot 0x48ef00) get them too, 98 entries in all. The core modules (main,
  mod001-mod003; about 1800 more) keep Ghidra's boundaries, which the native sites are written against.

**Evidence:**
- **Maps:** none of the 33 maps reaches missing code. One runs 850 frames clean; 32 stop at the next boundary, class
  168e10: mod008's countdown timer HUD ("If the timer at the bottom left reaches zero, Rufus's soul will disappear"),
  which the UI layer admits as neither text nor a known element.
- **Regression:** full ctest 97/97; the four scenes run to their frame limit with their hashes.

### Table B: shells 12 / 14, second passes 18 / 28, 32 / 52 / 54 refused (2026-11-24)

- **Disc data** (all 1.37M meshes scanned with vp2_meshes' unpack):

  | Routine | Meshes | Gate set | Notes |
  |---|---|---|---|
  | 12 | 1671 | all | counter 3, push 0.33..1.17, colour step (0, 0, 0, -8.5); skinned meshes, routines 8 4 12 |
  | 14 | 1139 | all | counter 4, push 1.25, colour (0.64, 0.64, 0.64, -9.6), jitter 0.005, seed 2bc22 |
  | 18 | 1616 | 422 | |
  | 28 | 16549 | 1265 | |
  | 32 | 44 | 3 | |
  | 52, 54 | none | | |

- **12 / 14 (1488 / 1590, lifted with vu1_lift):** shell redraws.
  - **Per step:** colour = FTOI0(min(max(ITOF0 + data1, 0), 255)) and position += normal * data0.x. 14's part also
    adds a UV jitter (R - 1.5) * data0.z: two RNEXTs a vertex, 2 (n + 1) a step, RINIT from data0.w, then cleared.
  - **The counter data0.y** falls by one a step. 12's code runs into 14's, so a 12 dispatch can step twice.
  - **Each dispatch** sets vi12, and 0f58 redraws from 08b8, past table A, with the mesh's own material.
  - **Natively:** nativeShells gives each redraw's vertices. Each redraw is a batch re-lit with the vertex's lighting
    factor and re-guarded and re-culled.
  - **Refused:** shells with another table-B pass, with generated UVs (20 / 26 / 36 / 40), with lines, and with
    jitter without a seed.
  - **Lighting:** shells are re-lit at their moved positions through the vertex loop's own lighting, now a lambda
    shared with pass 1, as the VU's redraw runs the lighting again. Battle 0x18's skinned mode-3 meshes (routines
    8 4 12) need this. Maps 1, 65 and 79 capture pixel-identical after the refactor.
- **18 (1870):** its data's per-vertex UVs (12-bit), then the second pass.
- **28 (1138 -> 26's 1178):** reflectionTexture with 28's own data row, and alpha when on, then the second pass.
  - Pass 1 over the feedback picture (maps 103, 445): pass 2 keeps that source when its slot is the same picture,
    and otherwise samples its own texture.
- **32, 52, 54:** refused when row 17.w is set; no live one in the clean maps.
- **Converter:** VPM5 / VPN3 keep 12 / 14's data rows 0..1, 18's UV list and 28's data row.

**Evidence:**
- **Tests:**
  - converter: the table-B data;
  - nativeShells: 12's 3 -> 1 -> 0 sequence (two redraws, pushed 2 and 3, alpha 120 -> 102 -> 93), the clamps, an
    empty counter, and 14's jitter from the seed (exact RNEXT).
- **Regression:** the battle and over scenes run to their frame limit with their hashes. The regression script now
  removes the RAM dumps first: a failed run had left the previous dump in place and printed its hash.
- **Maps:** the 20 clean maps whose traced meshes use 12 / 14 / 18 / 28 still run 850 frames clean. Map 194's
  tanks and map 207's moss look layered. They are not yet compared with PCSX2.

### Table B routine 46: the projected darkening pattern (2026-11-24)

- **The routine:** table B 21e0, lifted with the fork's timed vu1_lift so that the pipelined flags are exact. It is
  gated by mem[36].z and row 21.x (which it clears, independent of the 16/22/50 pass's row 21.y).
  - **Per vertex (object space):** q = ((r46 + r43 x) + r44 y) + r45 z, and S, T, Q = FTOI12(q.xyz) go to the UV
    row. The colour row's .w is 0 when q.z < 0 (vf14's S z), or when the z-lane MAC flags of f = ((t.z + t.y) + t.x),
    t = (r42 - p) * n, meet the mask r40.z (0x20: facing away). Otherwise it is FTOI0(r36.w).
  - **Material:** row 16.x = r16.x (ALPHA_1), row 19.y = r16.y (the tag's PRIM), rows 17/18.xy = r40/r41 (TEX0).
    Then 16's tail draws (1748).
- **Seen (maps 1, 65, 79, traced):**
  - row 21.x = 1 and r36.z = 1 on every traced object;
  - ALPHA 0x46 = Cd (1 - As), r36.w = 64 (half strength), mask 0x20, PRIM 0x5c;
  - TEX0 TBP 3280 (4-bit; the texture-manager entry with that TEX0 is found by its low word);
  - an orthographic projector whose r46 offsets each object so that the pattern stays continuous in world space;
  - S, T spanning several units per mesh (-5..5), so the texture repeats: a ground darkening pattern, not one
    blob. Clamped, every pixel took the edge texel and nothing showed.
- **Now:** a third batch after pass 1, ordered with the 16/22/50 pass by the routines' order. It uses the projected
  S/Q, T/Q, the lit alpha (r36.w times lighting's alpha factor, clamped as pass 1), and the projector's texture
  (CSA, TCC, TFX from r41), repeating, FGE from its PRIM, and no depth write.
- **Assumption:** the CLAMP register this pass draws with is not in these rows; repeat is read from the UV spans.
- **Refused:** an ALPHA with a reserved field, a PRIM not textured and blended or of another type than row 13's,
  other tag bits, mask bits besides Z/S z, no manager entry for the TEX0, and the feedback picture.

**Evidence:**
- **Tests:** projectedTexture on Logun's projector rows (S exact, Q = 1); facing away is off, mask 0 keeps it, and
  q.z < 0 is off.
- **Maps:** a sample of 41 clean maps still runs clean. Logun's cliff face gains a mottled darkening; it is not yet
  compared with PCSX2.
- **Regression:** the four EE-RAM hashes are unchanged; they cover game state, not the drawn frame.

### Table B second passes: routines 22 and 50 (2026-11-24)

- **The audit:** every routine's work sits in one table: A before the kick, or B after it. The native path admitted
  12, 14, 18, 22, 28, 32, 46, 50, 52 and 54 on table A alone, where they are bare returns. Their table-B routines
  rewrite the vertices, then redraw through 16's tail (1748 / 1720 -> 0918).
- **The gates:**
  - 16, 18, 22, 28, 50: row 21.y, tested and cleared, so the first of them in the routine order draws.
  - 32, 52, 54: row 17.w.
  - 46: mem[36].z and row 21.x.
  - 12, 14: their data .y.
- **Measured:** a trace (VP2S_BOZO_TRACE_TABLE_B, off by default) over the 362 clean maps found row 21.y set on every
  traced mesh. Live: 50 on 66 maps (3701 meshes), 22 on 26, 28 on 6, 18 on 2. mem[36].z was set for 23507 of 46's
  meshes (row 21.x not traced).
- **Now:**
  - 22 (0f90): routine 20's sphere map (bal 0fd0), then 1720. Pass 2 takes sphereMapTexture's S/Q, T/Q from the
    vertex's (skinned) normal.
  - 50 (2348): bal 2398 adds object row (38 + data.x).zw to the UVs, then 1720. Pass 2 takes pass 1's UVs plus that
    offset; it is refused when pass 1's UVs are generated (20, 26, 36, 40).
  - Pass 2 uses the 16 path: per-vertex UVs mapped through the emitted triangle order.
- **Data:** the converters keep 50's offset row index (data .x). The formats moved to VPM4 / VPN2, so stale packs
  refuse to load.
- **Rules relaxed** (seen on maps 65 and 124): pass 1 may already blend (pass 2's PRIM = pass 1's | ABE), and row
  16.w may be 0 (row 65, as pass 1's row 8.w). Pass 2 redraws the same depths, so that register's depth write
  changes nothing drawn. Ad (C = 1, ALPHA 0x58 on map 65) is the renderer's GS blend.
- **Still open:** 12, 14, 18, 28, 32, 46, 52 and 54's table-B passes are still not drawn; 46 has the widest reach.

**Evidence:**
- **Tests:** the converter keeps 48 then 50's index. The second-pass rules cover the row 21.y gate, row 65, pass 1
  blended, and the refusals.
- **Maps:** the 89 clean maps with a live 22 or 50 mesh still run 850 frames clean, now with their second passes.
  They are not yet compared with PCSX2 frames; map 65's torch glow looks right.

### Mesh algorithm 16: the blended second pass (2026-11-24)

- **The case:** 12 maps refused mesh algorithm 16.
- **What the game does:** the model programs run a mesh's algorithms from two tables.
  - Table A (bases 0x483 / 0x4ab / 0x499 / 0x42c / 0x454 / 0x442) runs before the mesh's kick. Its entry 16 is a bare
    JR vi10 in every copy.
  - Table B (base + 0x32) runs after the kick (0f28). Its entry 16 (set 0x00's 0x1720) draws the mesh again: rows 19
    and 20 become the GIF tags 13 and 14, and the register packet is row 7's tag with rows 16, 65 or 66
    (mem[15].y | row 16.w), 17 and 18. Pass 1 sends 8, 65/66, 9 and 10. Then it re-enters the vertex loop (0918).
  - Every such mesh in the sweep's dumps has pass 2 = pass 1 with PRIM.ABE set and ALPHA_1 from row 16: 0x48 (Cs As
    + Cd), 0x44 (blend) or 0x42 (0 - Cs).
  - The texture is row 21's slot and palette part, as row 15's (block +98 / +9c) are pass 1's. Map 107's pass reuses
    pass 1's image; map 124's samples manager slot 1 (TBP 3a40), whose TEX0 is the one row 18 writes.
- **Now:** nativeSecondPass qualifies the rows. The capture then adds a second batch after pass 1: the same
  triangles, pass 2's texture, the GS blend from row 16, and no depth write (the rule for blended meshes).
- **Refused:** a slot whose TEX0 is not row 18's, the feedback picture, a reserved blend field, a pass 1 already
  blended, row 65 selected, and any other PRIM or tag change.
- **Row 65/66, verified 2026-12-31:** the pair is ZBUF_1 without and with ZMSK (EE RAM, battle stage 51). Every model
  program set takes row 66 when object row 15.y or mesh row 8.w is not 0 (0800..0858), whatever PRIM.ABE says. The
  capture's depthWrite follows it.
- **A mesh's block outside the disc parts (2026-12-31):** it is an entry of the object's material palette (+734). A sorted
  list (+7c2) draws the meshes in any order with it, and the game changes it live (ABE for a fading character). The
  material is read from that block, not from the disc or from the mesh before (issue #32: solid orange orb light, stage 22).
- **The "Reading disc." sign (2026-12-31, issue #32):** record [35ec00] (class 15a9e0). A sync read sets +51 bit 3; its
  update 30b690 counts +44 (300 = five seconds) down and then shows a page. The page's element 15a8f0 (build 30aad0 ->
  30ac10) is the dim, the panel and the frame: `nativeDiscSign`, checked against the packet the original builder writes. To
  see it: `VP2S_BOZO_DEBUG_POKE` with +44 = 3f800000 and +50 = 0000080b for one frame.
- **Screen-copy mesh with TEX0 0 (2026-12-31, issue #30, battle 0x24):** *(35d9c0) is cleared by the copy owner's
  constructor (206960) and set by its first build (205ab0). A mesh built before that is admitted and samples the
  previous frame.
- **Seen but not ported here:** table B also has routines for algorithms the native path already admits (12, 14, 18,
  22, 24, 28, 30, 32, 34, 38, 42, 46, 50, 52, 54). Those run after the draw, and some may be passes of their own.

**Evidence:**
- **Tests:** map 107's rows, map 124's two-texture rows, and five refusals.
- **Maps:** of the 12 maps, 9 now run 850 frames clean (107, 124, 126, 127, 128, 129, 131, 134, 135). 130 and 358
  move on to 35f4f8 and 256698; 462 also needs algorithm 34. The glow itself is not yet checked on screen.

### Field-map modules captured (2026-11-24)

- **The case:** 29 maps jumped into code no module provided: 0x514970..0x53c040.
- **Captured:** from end-of-run RAM dumps (one map per target), every module header found in the overlay area that
  was not yet captured, 15 in all:
  - mod034, mod040, mod043, mod044 (0x514080);
  - mod118, mod126, mod127, mod151, mod152 (0x532200);
  - mod184, mod198, mod200, mod202 (0x53a380);
  - mod219, mod231 (0x53d800).
  Each file runs from the load address to max(text + data, the header's ctor address +1c), as the recent captures
  do. They are registered in tools/vp2_bozo.py and vp2_bozo_prepare.py; the files are game data and stay out of git.
- **Wrapper fix:** mod044's last counted word (+793c) is a `jr ra`. Its delay slot and two this-adjusting thunks
  (0x51b9d0, 0x51b9e0) lie past the header's text. wrap_elf took a final `jr ra` for a clean end and cut them;
  that case now includes the delay slot, and the existing thunk scan then covers both thunks. Of the 117 modules,
  only mod044 has the pattern.

**Evidence:**
- **Maps:** of the 29 maps, 26 now run 850 frames clean. Still open:
  - 215 reaches a VU0 site in mod198 (53aa74);
  - 408 reaches a frustum test on a NaN sphere (as battle 0x59);
  - 107 reaches mesh algorithm 16.

### Object-pair registers kept across 430180 and 1f8aa0 (2026-11-24)

- **The case:** 27 maps stopped at 430858, mod003 430180 (a sibling of the push-out loop 397780). It keeps vf1..vf9
  across its calls to 41f610, which runs the object-pair routines itself. It saves them with SQC2 to sp+170 at
  4302f4, 430858 and 430a50, and loads them back with LQC2 at 430604 (vf9 at 430628, after a branch), 4309cc and
  430abc. No scalar code reads that area.
- **Now:**
  - nativeObjectPairSpill covers these blocks as it covers 397780's.
  - 1f8aa0 (and its battle compile 4a6c40) saves vf1..vf9 on entry and loads them back at every exit. Natively it
    used to drop the tracked set at both points; it now saves the set at its spill and returns it at each exit's
    restore. A restore without its spill is refused.
  - The path 4302d8 -> 430718 skips 430180's first spill, so 430858 saves its caller's registers, which native
    state does not hold. The frame is then marked: its slots stay untouched and the restore returns an unknown set,
    so a later reader still refuses it. 397780 keeps its strict refusal.

**Evidence:**
- **Tests:** the 430180 blocks (the branch word at 430624 is not claimed), a set surviving 1f8aa0 while another is
  loaded in between, the unpaired restore, and an unknown set carried through spill and restore with its slots
  untouched.
- **Maps:** of the 27 maps, 16 now run 850 frames clean (71, 116, 122, 156, 175, 207, 217, 222, 244, 255, 283, 354,
  384, 404, 411, 431). 10 reach missing modules and 1 reaches mesh algorithm 16.

### Point-light shadow (mem[14].w) native (2026-11-24)

- **The case:** 42 maps refused the shadow classes 159880/1599a0 when mem[14].w (object+31c) was set.
- **What the game does:**
  - 2b82f0 checks the light object's +2c8 & 3. Clear: a directional light, mem[14].w = 0, its direction in mem[37],
    flattening from 214780. Set: mem[14].w = 1, the light's world position (w 1) in mem[20], flattening from 2148a0
    (a projection through that point) in mem[5..8].
  - The object set-up 0x238 takes mem[20] through O's rigid inverse (table A).
  - Set 0xa's own set-up (0xf38, 10d0..10e0) copies it to mem[37].
  - The shadow program (USA set 0xa at 31_4140[0xa] = 324030) culls each triangle with vf01 = vf21 - mem[37]
    (0778..0788, 0808..0818) instead of the fixed direction.
- **Now:** nativeShadowPrisms takes a point flag. The capture passes the light's object-space position, rigidInverse
  of mem[20], refused unless its w is 1. The flattened projection already divides by w.

**Evidence:**
- **Tests:** a point light keeps the triangles facing it and culls those facing away, whatever its x and y. The
  directional cases are unchanged.
- **Maps:** of the 42 maps, 29 now run 850 frames clean. 6 stop at 430858 and 7 reach missing modules.
- **Trace:** map 212 at frame 63900 shows the shadow object 9a2920 with a far light (-1e7 in x, object space) and
  38/28 counting faces.

### Environment-map element 159340 native (2026-11-24)

- **The case:** 47 maps stopped at the animated-UV boundary (219210) on element class 159340. Its +10 method, mod001
  2a03b0, runs VU0 program 0x870 (uploaded from 31391c) once per (vertex, strip) pair of its descriptor. The program
  reflects eye - position about the normal, turns the direction through the element's rows (+50..+70) and maps it to
  a UV pair: v from a cubic in y, u from an odd polynomial in x/z or z/x plus a quadrant offset. The EE loop then
  unwraps u across the 0/1 seam within one strip (steps of 1 when |u - previous u| > 0.4) and writes
  (v << 16) | (4096 (u + steps)) into the mesh's UV words. These are the flag-8 words, not the 4-byte stream.
- **Now:** envMesh computes the same thing. It follows the program's operation order, its Q timing (every Q read
  lands on its DIV/RSQRT completion), the I-bit rule (an upper op reads the old I) and the FSAND flags of the FMAC four
  cycles earlier. The loop uses EE FPU words. It runs in the UV pass, in list order with the scroll elements, and is
  refused after a position-rewriting element.
- **Refused:**
  - a descriptor shorter than the mesh's pairs (the method would read past its scratchpad copy);
  - meshes with fewer than 2 vertices;
  - a vertex index outside the mesh.

**Evidence:**
- **Test:** 40 random meshes match a pair-by-pair transcription of the 0x870 listing, with its I constants read from
  the upload bytes, followed by the 2a03b0 loop. All five branches are covered, plus 194 seam steps and 90 strip
  resets. The short-descriptor refusal is checked.
- **Maps:** of the 47 maps, 12 now run 850 frames clean and 2 reach missing modules (227, 256). The rest stop at the
  point-light shadow mem[14].w (28), 430858 (4) and an object-pair spill (1). The map 213 capture shows the palace
  rails and pillars as expected.

### Particle mode 6: the camera's own update before its angles (2026-11-24)

- **The case:** mode-6 particles with angle offsets (+afb / +afc) read the drawing camera's +5d0 / +5d4. The queued
  draw 22f170 first calls the camera's +64 method when +61 is clear (22f268..22f27c), then reads the angles whatever
  +61 says.
- **Before:** the native capture ran at the pre-enqueue (22f160) and refused while +61 was clear.
- **Now:** it makes that same compiled call there through bozo_call_indirect, with the CPU state saved and restored.
  This assumes the camera's inputs are final once objects queue their draws.

**Evidence:**
- **Maps:** 28 of the 33 maps that stopped here run 850 frames clean. The rest reach 430858 (2), a UI layer build
  mode (2) and an object-pair spill (1). The sweep stands at 270 of 552 maps clean.
- **Tests:** particle tests pass; full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Map sweep baseline; camera basis normalize 2a0730 (2026-11-24)

- **All-maps sweep:** every map of warps.tsv (552), warped from the forest state, run to frame 64200 with captures.
  241 run clean, 267 stop, 44 need uncaptured modules. The atlas page (artifact) shows each map's capture and status.
- **mod001 2a06e8:** an object's copy of the camera rows at s2+50, LQC2 vf1..vf4, VCALLMS 0x830, CFC2.I t1, SQC2 back.
  0x830 normalizes lanes x, y, z over the three rows (inv = RSQRT((r0^2 + r1^2) + r2^2), as nativeWorldPosition's
  0x830); lane w and vf4 stay. This was the first stop on 47 maps.

**Evidence:**
- **The 47 maps** now reach the next unported piece, all the same one: the environment-map UV element (class 159340,
  +10 = 2a03b0). Its VCALLMS 0x870 is not the resident 0x830 tail; it is a VU0 program set uploaded to 0x800 from
  mod001's 31391c packet (reflection vector, arctangent polynomial, branches on FSAND). That port is next.
- **Tests:** full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### F2 > Teleport; battles 0x55 to 0x5a: modules (2026-11-24)

- **F2 > Teleport (window runner):**
  - A map list (ids only, 552 maps from the game's own exit scripts, build_usa/bozo/warps.tsv) with each map's entry
    points (position, facing, uses), and a Warp button.
  - A battle id + stage launcher.
  - Both arm the existing --warp / --battle requests, which fire at the next event-script step. The requests are now
    guarded by a lock: the panel runs on the window's thread.
- **Captured modules:** 122, 123, 116 (0x532200), 186 (0x53a380), 244 (0x53d800).
- **Map warps** (headless, from the forest state): 10 of maps 1..12 run 850 frames boundary-free (towns and
  interiors drawn natively). Map 2 stops at UI text class 168b30, map 10 at a model without scene ownership (239ff0).
  A full sweep of all 552 maps with a capture each is running.

**Evidence:**
- **Battles:** 0x55, 0x56, 0x57, 0x58 and 0x5a run boundary-free to 67000. 0x59 stops at the frustum test on an
  object sphere holding 2.6e27 / NaN (not yet traced).
- **Tests:** full ctest 97/97; the hidden window still runs at 60 fps with sound.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Battle 0x4d: mode-1 particles (VU1 image 4 line strips), five box copies, mesh depth keys (2026-11-24)

- **Producer:** mode 1 is produced like mode 0. 22eb14..22eb48 give it the default count (48 / points per particle),
  22ec44 leaves sp+c0 clear (the emitter's +10 is skipped), and 22ebf8 passes a3 = 0.
- **Particle box:** 2814e0, 27e160, 27ada0, 2779e0 and 232360 are 23fa40 compiled five more times (frame 0x240,
  emitter s5; each one's 144 VU0 words are 23fa40's in order). Battle 0x4d's mode-1 emitter takes 2814e0.
- **Draw (VU1 image 4):** GS line strips. The tag is 0x2025400000008000 / 0x41 (PRIM 0x4a: line strip, Gouraud,
  ABE), and ALPHA_1 comes from the block (battle 0x4d: 0x148).
  - Every record goes through image 3's projection (vf01..vf04 left by the set-up 238, guard rows 85..88) and is
    coloured with FTOI0 of its lit colour.
  - The header's z is the number of points per strip. At each strip's start FCSET 0xffffff marks the previous
    judgements outside, and FCAND 0x000fff covers this vertex and the one before. So a segment joins two
    consecutive points of one strip when neither is outside the guard.
  - Drawn natively as line segments (Material::lines). The fog variant (row 15.w) is refused: it would colour a
    chunk's first point from vf18 before its load, as image 3's does.
- **Mesh depth keys (23a288..23a4e8):**
  - The object's local-to-screen matrix at sp+a0 is either copied, or with a parent the product 23a330..23a36c:
    column i = ((P0 c.x + P1 c.y) + P2 c.z) + P3 c.w.
  - VCALLMS 0x1f0 loads it as columns: the diagonal is moved raw, the W row is 1*x, and the rest is 0+x.
  - Per mesh, VCALLMS 0 projects the centre stored at 314060: p = M v, then (p.x Q, p.y Q, p.z Q, Q) with Q = 1 / p.w,
    stored to sp+90, whose z is the sort key. CFC2.I sets t1 = 0.
  - The centre is stored as sign-extended halfword integers and read by VU0 as floats: the game's own words, kept
    as VU0 words (ps2f).

**Evidence:**
- **Battle 0x4d:** runs boundary-free to 67000.
- **Oracle:** 112 line-strip captures equal image 4's own words (1075 segments, 1325 vertices with ADC). The oracle
  gained FCSET.
- **Math test:** the mesh depth block (product, columns, projection, t1) on exact values, a projection refused before
  its columns, and another overlay's word left unclaimed.
- **Particle test:** covers 2814e0's first and r7 triplets.
- **Tests:** full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Battle 0x54: a game-written -4e29 particle, the particle sphere on PS2 float rules (2026-11-24)

- **Trace (VP2S_BOZO_WATCH on emitter 17201f0 +c0, then on its particle owner 1742330 +190):**
  - The emitter's drift (+c0) is not left unwritten. Every frame, slot 0xf4 (26efa0, from 22c49c) adds a push to
    it, and the step clears it after use.
  - The push is the parent object's movement (sp+f0 - +460) through the particle owner's rows at +190 (rows4 at
    22c460).
  - In frame 65476, game code (the 424a60 tree called from 424e90) wrote 50000000 00e9a210 0 into owner +190, which
    looks like a DMA tag. For the next nine frames the pushes read it as rows, until code near 2485b4 wrote real rows.
  - The drift reached -4.27e29 and the particle with it. Everything in that chain is game-written, so the PS2 does
    the same.
- **The user's rule** (2026-11-24, "Yes, PS2 float rules"):
  - The particle sphere (22f018) and its getter (22fa38 / 24830c) keep the host arithmetic they have always used when
    every input is qualified (finite normal, |v| <= 1e8). The in-range bits stay as they were: an all-ps2f version
    moved three end-RAM hashes, because the PS2 FPU add is not the exact-then-truncate the codec rounding models.
  - Other inputs, which were refused before, now follow PS2 float rules: the sphere in VU0 words (a denormal reads as
    zero, an exponent-255 word is a number, overflow saturates, a saturated sum takes ps2f's root) and the getter in
    ps2f FPU words.

**Evidence:**
- **Battle 0x54:** runs boundary-free to 67000.
- **update-point test:** a denormal, an exponent-255 word and 1.27e30 in the basis are now computed. The guard
  cases still reject without side effects.
- **Particle tests:** pass with the in-range bits unchanged; an exponent-255 padding is no longer a refusal case.
- **Tests:** full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Battles 0x1c, 0x32, 0x53: fogged points defined, mod134's random draws (2026-11-24)

- **Fogged points after a draw's first chunk** (VU1 image 3, row 15.w): each later chunk's first point takes vf18 as the
  previous chunk left it, VU memory the draw never wrote. The user's rule (2026-11-24, "Colour 0, invisible"): it is
  drawn with colour 0, which adds nothing with the block's ALPHA (Cs As + Cd). The first chunk keeps FTOI0 of row 96.
- **mod134 5336b8** (battles 0x1c and 0x32): two RNEXT / QMFC2 v1 draws (5336d8, 5337b4), each v1 read only by the
  mtc1 after it before `lui v1` rewrites it; they take the procedural random stream like the other listed sites.

**Evidence:**
- **Battles:** 0x1c, 0x32 and 0x53 run boundary-free to 67000.
- **Oracle:** 112 point captures equal image 3's words, now including fogged multi-chunk draws with later first
  points at colour 0.
- **Random test:** covers the two mod134 draws.
- **Tests:** full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Battles 0x3e, 0x4f to 0x54: modules, the plain emitter 2920e0, hook helper copies (2026-11-24)

- **Captured modules:** 185 (0x53a380, battle 0x4f), 181 (0x53a380, 0x51), 145 (0x532200, 0x54).
- **Plain emitter 2920e0** (battle 0x3e, vtable 156e60):
  - It is the trail emitter (mod003 40b080) compiled again for 0x80-byte records instead of 0xb0. Its mod001 copy at
    2929e0 (0xb0 records) was already native through nativeTrailEmitter. The EE code and site addresses differ, but
    121 of its 126 VU0 words are the row emitter's (2932f0) in order.
  - It runs in the row emitter handler as a variant: frame 0x170 (the 255s at sp+160); records [emitter+14] + s4*80;
    p, then six loads (v, A, acc from s6, C, rate, change); the curve row index t1 (vf11 * vf12.x).
  - Main step: P.xyz = ((p + 0) + drift*1) + v*dt and A.xyz = (A + 0) + v*dt, with no offset and no e/f.
  - Output s7. Five record stores. Kind 2's squares go to sp+150; kind 5 does the rows first and stores rows * P to sp+140.
- **Hook helper copies:** the per-kind and end helpers of both steps are retired like the others, word-checked: 298dd0
  and 298a60 (245540's layout), 298f60 and 298bf0 (2456d0's, as 298880).

**Evidence:**
- **Plain emitter:** 360 particles (540 trail points, six store kinds, curves, three trail kinds) match the VU0 reference.
- **Battles:** 0x3e, 0x4f, 0x50, 0x51 and 0x52 run boundary-free to 67000. 0x53 stops at the fogged point draw past
  its first chunk (the open question from battle 0x1c).
- **0x54 (question for the user):** stops at the particle sphere (22f018) with a bounds minimum of -4.27e29. The orbit
  emitter copy 293da0 adds the emitter's drift (+c0), and emitter 17201f0's +c0 holds f0ac8000 00f57ad0 0 0: the
  second word looks like an EE address. Other emitters of this class (vtable 1581b0) hold small drifts, zeros, or
  pointer-like or tiny junk there. The drift looks like it is read without ever being written for some emitters, so
  how to define it is the user's call.
- **Tests:** full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Battles 0x1c and 0x32: image 5 fog, emitter hook copy, a fifth box copy, mode-0 points (VU1 image 3) (2026-11-24)

- **Image 5 fog variant (row 15.w, 0ee8..15f8):** the same strips; each vertex's F = clamp(row68.z + row68.w Q, 0, 255),
  Q = 1 / its screen w, integer after FTOI4. Row 68 is the camera's +5a0 qword (z, w = the fog pair at +5a8, battle 0x1c:
  186 and 69000); FOGCOL is the camera's clear colour, as for models. In the loop, MULAz.w (1298, for vertex a's F)
  lands in the middle of vertex b's guard transform. A middle point's b is therefore judged against
  w = ((fog.z + g13 y) + g14 z) + g15; the native guard test does the same.
- **Parent-hook helper 297fd0** (245540 compiled again under the program emitter copy): its seven spill/restore words are
  retired like the general ones (word-checked).
- **Particle box 287c30** (23fa40 compiled a fifth time, the driver's 22ed1c call): its 144 VU0 words are 23fa40's in
  order, so its 48 triplets map one to one (frame 0x240, emitter s5).
- **Mode-0 particles (VU1 image 3):**
  - GS points: tag 0x2030400000008000 / 0x41 (PRIM 0x60: point, FGE, ABE). ALPHA_1 comes from the block (battle 0x1c:
    0x148, Cs As + Cd).
  - The draw header's MSCAL 238 (the resident set-up) stores the owner's local-to-screen matrix (screen x view x
    world) in rows 89..92 at 0308. At its end it loads those rows into vf01..vf04 (0608..0638) before overwriting
    them. Image 3 never loads vf01..vf04: it projects each record through them with its own divide, and judges it by
    rows 85..88 (guard x view x world; ADC when outside).
  - The colour is FTOI0 of the lit record colour (the same lighting and ambient code as images 5 and 7). Each point is
    drawn as one GS pixel.
  - Fog variant (09d0): F as in image 5. Each chunk's first point is coloured from vf18 before its record loads (FTOI0
    at 0a10, the load at 0a18). In the first chunk that vf18 is row 96, the block's A+D tag (0788, after the lighting
    call): FTOI0 of its words, 0 in battle 0x1c. In later chunks it is the previous chunk's load one past its records,
    VU memory the draw never wrote. That case is refused and the question goes to the user.

**Evidence:**
- **Oracle:** 112 point captures equal image 3's own words, run from its real 6e0 entry (1702 points, 698 ADC-culled,
  fogged single chunks included). 224 ribbon captures equal images 7 and 5 (3321 fogged vertices).
- **Tests:** the emitter copy's 297fd0 words and 287c30's triplets are covered.
- **Battles 0x1c and 0x32:** now stop at a fogged point draw past its first chunk (the open question).
- **Tests:** full ctest 97/97.
- **End RAM unchanged:** battle 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.
- **Still open, 0x23:** the object transform 249180 refuses the curve's saturated (exponent-255) position. Its native
  sums still use the old truncating rounding where the engine's VU0 adds round to nearest (the rounding audit), so
  extending PS2 float rules to it waits for that audit.

### The user's three answers applied: image 5 ribbons, screen-copy meshes, PS2 floats in the curve; BozoEngine 36991be (2026-11-24)

The user's answers (relayed by the hub, 2026-11-24): battle 0x1c's ribbon blend "A: normal alpha"; a screen-copy effect
with no copy "A: draw from previous frame"; battle 0x23's near-maximum curve "A: PS2 float rules".
- **Mode-2 particle draw (VU1 image 5):**
  - The owner's GS row block (+624) is there after all (the earlier note looked at +628, the kind template, which is 0).
    Row 97 is ALPHA_1 = 0x44, normal alpha, as the user chose. Row 102 is the strip tag 0x2036400000008000 / 0x41: PRE,
    PRIM 0x6c (Gouraud triangle strip, FGE, ABE, context 1), regs RGBAQ and XYZF2, with F = 0xff (no fog).
  - Image 5 is image 7 without a texture: the same ambient step (1a38) and lighting passes (1608; only the scratch
    addresses differ), and no tint or MINI 255. The colour is FTOI0 of the lit point colour, low byte per channel.
  - One difference in the program itself: its loop moves the next point into vf19 (0b80) one pair before ADDy / SUBx
    (0bb8). Each middle point's two vertices therefore sit at the next point's x, y, around its own z. The native draw
    does the same.
  - The draw refuses a block whose ALPHA register or strip tag differs, and refuses the fog variant (row 15.w).
- **Screen-copy procedural mesh (152ca0 / 152d50) with no copy published in its frame:** the batches sample the
  previous presentation (`kPreviousFrame`), in the same normalized coordinates a whole-frame copy would have.
- **Program emitter copy for class 1585f0 (step 2961a0):** its records are 0x140 bytes ((5i)64 at 2962fc), not the
  general step's 0x170 (243b4c). It still stores the script values at record+0x150 / +0x154 (2966b0, as 243f08 does),
  which lands in the next record, as on the PS2; the native stores go by address, so they do the same.
- **Hermite vector 2a68a0 (battle 0x23):** ((c0 w.x + c1 w.y) + c2 w.z) + c3 w.w per lane, in ps2f words. A denormal
  reads as zero, exponent 255 is a number, and overflow saturates. In-range inputs give the same bits as before.
- **BozoEngine 8a87fc3 -> 36991be** (needed by newer save states). Since e1518bf / 5deab59 its ps2f and VU0 ops use the
  host's SSE where it gives the same bits. That assumes the default round-to-nearest MXCSR, as the game runs, and
  raises the host's sticky exception flags. Five old-versus-native tests (particle physics, bones, math records, field
  distance, DOF matrix) therefore now run the original code at round-to-nearest only. They compare MXCSR without the
  sticky flags; rounding, FTZ and DAZ must still match, and the FTZ/DAZ variations still run.

**Evidence:**
- **Ribbon oracle:** 224 captures equal image 7's and image 5's own words (112 of them image 5: positions, ADC, colours,
  ambient and point lights); 7 refusals.
- **Hermite:** PS2 extremes covered (a denormal, exponent 255, a saturating product).
- **Procedural draws:** the no-copy submission samples the previous frame.
- **Emitter copy:** its first particle load (297490) accepts record 2 at 2 x 0x140.
- **End RAM unchanged** with the new engine: battle 64100 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063,
  route a3f2c8f4395d.
- **Battles:** 0x1e, 0x24, 0x29 and 0x37 run boundary-free to 67000. 0x1c and 0x32 get past their first ribbon draws
  and the emitter copy, then stop at a later image-5 draw that uses the fog variant (row 15.w, path 0ee8). 0x23 gets past the curve, whose saturated output reaches an
  object transform (249180) that still refuses exponent 255. 0x3e stops at 298b6c (not yet ported).
- **Tests:** full ctest 97/97.

### Battles 0x49 to 0x4e: modules (2026-11-24)

- **Captured modules:** 173 (0x53a380), 124 (0x532200), 280 (0x542a80, loaded at frame 63658 in 0x4d).
- **Evidence:** 0x49, 0x4a, 0x4b, 0x4c and 0x4e run boundary-free to 67000.
- **Open (0x4d):** a particle producer in mode 1 (object class 16f680, +aff 1), which selects VU1 image 4 (table 3141a0
  entry mode + 3). Neither its producer nor its draw is ported yet.

### Battles 0x43 to 0x48: modules, palette scale and crossfade, a second sphere-tree walk, the emitters' hook helpers (2026-11-24)

- **Captured modules:** 150, 131, 113, 114 (0x532200); 183 (0x53a380).
- **Palette scale** (mod028 3f9630 and its copy 3f89a0, battle 0x44): factors from 3f9240 at sp+a0 / sp+50 load vf1
  once. Each widened colour (PEXTLB/PEXTLH) then runs QMTC2, ITOF0, MUL by vf1, FTOI0 and QMFC2 t0; only memcpy 132c88
  runs between (`nativePaletteScale`).
- **Palette crossfade** (mod028 3f90f0 over +1010 and 3f8860 over +1060, battles 0x43, 0x44): vf1 = sp = (t, 1 - t, 255, 0)
  with t = +404 / +400; per pair, A t + B (1 - t), MINIz 255, MAXw 0, FTOI0 (`nativePaletteCrossfade`).
- **Sphere-tree walk, second compilation** (mod028 4a5b90, battle 0x43): `nativeSphereTreeWalk` takes a table of instances.
  This one has node s5, point s4, matrix s3, spill to sp+a0, restores 4a5e10 / 4a5f40 / 4a5f80, scale record sp+90 by a0,
  rows by v0 and its result at sp+90; it has the same arithmetic words as 1f7490. Its basis block 4a5d28 is a
  basisLengthSites row (output sp+80).
- **Emitters' parent-hook helpers** (mod001 245540 under the general step 2439f0, battle 0x43; 298880 under the row
  emitter, and its copy 298510 under 293da0, battle 0x48):
  - Around the hook call they spill and reload vf18 / vf29, then set vf17.xyz = 0, vf30 = 0 and vf5.x = dt.
  - The native emitters hold these values in their own state from the prepare and never read VU registers, so the
    21 words are retired, each checked against its word.
- **Tests:** the math test covers the palette scale (twice through the same factors) and the crossfade (clamped lane 216,
  kept alpha), each refusing a result without its load.
- **Evidence:** 0x43, 0x44, 0x45, 0x46, 0x47 and 0x48 run boundary-free to 67000.

### Battles 0x3d to 0x42: modules, a constructor table, emitter 28aff0, a basis block (2026-11-24)

- **Captured modules:** 147, 146 (0x532200); 285, 274 (0x542a80).
- **Module 147:**
  - Its text ends with three this-adjusting thunks, then 10 zero words. `wrap_elf.py`'s clean-end test looked back only
    5 words, so it stretched text into the data (strings) and the census failed. A thunk before up to 16 words of
    padding is now a clean end too; of the 87 modules, only 147's text end changes.
  - Its constructor (0x533e80) is listed by a table at +1d40..+1d44, just past text + data. Captures now run to the
    table's end (header +1c), so the `.init` section is made. No other capture lacked its table.
- **Particle box (0x3f):** mod001 28aff0 is 2847e0 compiled again (frame 0x240, emitter s5, records of 0x120): its 48
  triplets.
- **Basis lengths (0x3f):** mod028 4a65f0, object s0 (base a1 = s0 + 90), output sp+70 (on the scratchpad stack).
- **Evidence:** 0x3f, 0x40 and 0x42 run boundary-free to 67000. 0x3e reaches the screen-copy procedural mesh (as 0x1e,
  0x24, 0x29, 0x37).
- **Open, 0x3d and 0x41:** both stop in the first frame in the decryptor 366170 (called from 365fa0). Its job (a 0x20-byte
  heap block) holds a record count of 0x6be4 and offsets that point outside RAM. The launcher only injects op 0x38 with
  the id, so the game itself starts this job. Likely these ids are unused battle-table entries; to confirm in PCSX2.

### Screen shockwave 1746d0 native; projection leaf 36bc00 (2026-11-24)

- **Draw:** the kernel turns 1746d0's enqueue (4c0e7c, `jal 120c50`) into its completion `jal 42d4a0` (the owner +c0's
  +10, as the base UI flush's: 21c9a0 with the object). It also nops the delay slot (the writer load into a0).
- **Read-back:** site 4c0e80 reads the +90[+bc] writer's chain back, as the screen lens does (`nativeShockwave`):
  - CNT 9 setup: TEX0_2 must be the display buffer; TEX1_2 61 / 1; TEST_2 30000; TEXA 80/80; ALPHA_2 44; ZBUF_2 from
    [35de60]+170, whose ZMSK decides depth writes; RGBAQ; TEXFLUSH.
  - The REGLIST fan (UV, XYZ2): triangles about its first vertex.
  - The ring: the TEST_2 70000 header, then REGLIST strips of 5 (RGBAQ, UV, XYZ2) as triangles (0,1,2), (1,2,3), (2,3,4).
  - The END restore.
  - Any other shape refuses by name: builders 4c0fb0, 4c4350 and 4c50f0, and the 'TONO' local-copy mode.
- **Host draw:** `drawNativeShockwave` samples the previous presentation, bilinear for TEX1 61, with vertex alpha as the
  blend's As (TEXA's 0x80 on a PSMCT24 texture). The fan depth-tests always, the ring GREATER; depth is written unless
  ZMSK.
- **Projection leaf 36bc00** (its update's target projection, 4c62bc): rows from [[[36d880]+80]+18], the point, VCALLMS 0,
  and the store in jr ra's delay slot. It uses program 0 (`nativeBattleLeafProjection`).
- **Tests:**
  - The battle sprite test builds a chain of 4c28d0's shape and checks fan and strip corners, UVs, colours, depths, the
    depth-write flags, and five refusals.
  - The math test runs the leaf: (1, 2, 3, 2) through diag(2, 2, 2, 1) gives (1, 2, 3, 0.5); a store alone refuses.
- **Evidence:** 0x2c, 0x2d, 0x2f and 0x38 run boundary-free to 67000, drawing the shockwave natively. The look against
  PCSX2 is not checked yet; the frames seen at its start have vertex alpha 0.

### Battles 0x37 to 0x3c: modules, particle angle offsets, ambient and point lights (2026-11-24)

- **Captured modules:** 130, 140, 142 (0x532200); 171, 170 (0x53a380); 236, 218 (0x53d800); 276, 289 (0x542a80; 289 has no
  data and is saved to the header's end pointer).
- **Mode 6 angle offsets (0x37, VU1 image 9):** image 9 adds row 37.xy to the point's two angles before its sin/cos
  (0908 `ADD.xy vf27, vf27, vf16`). The draw fills row 37 at 22f250..22f2ec: x = -camera +5d4 when the emitter's +afb is
  set, y = -camera +5d0 when +afc, else 0. The camera is the draw's own; the native draw needs its +61 (updated) flag.
- **Ambient step of images 6 and 7 (all their draws):** both call 1830 / 1aa0 first (0738). When VU row 97.y (low 16 bits)
  is set, row 13.xyz = (((r5 s + r6 s) + r7 s) + r8 s) + r19 with s = row 100.y, and row 14.x (+310, "no lighting") is
  cleared.
  - Rows 96..110 come from the owner's GS block (+624), which the draw uploads itself (UNPACK 15 to 0x60, just before
    MSCAL 6e0). Row 97 is that packet's ALPHA entry, so its y is ALPHA.FIX (emitter +afa, set by 22dac0 with row
    100.y = +af0).
  - The native colour applied neither before: particles with FIX set drew without the ambient tint. Images 6 and 7
    now apply it; a draw without the block refuses. Image 9 has no such step.
- **Row 14.w = 2 lighting (0x37, 0x38, image 7 pass 1a50):** a per-point buffer starts at row 13. With row 14.y set, pass 1b28
  adds three point lights: L rows 20..22, colours 23..25, k = row 27.xyz, d = L - p, and
  buf.xyz = ((c1 k1/|d1| + (c0 k0)/|d0|) + buf) + c2 k2/|d2|. The apply 18f0 then gives colour * buf clamped to [0, row 0].
  Row 14.z (pass 1c78) still refuses.
- **Tests:**
  - The ribbon differential test now loads rows 96..110 and runs the real 1aa0 before the 0818 entry, through an E-bit
    return stub at 3ff0. Its interpreter gained RSQRT and WAITQ.
  - New cases: ambient on, one light, and three lights. All 112 captures equal image 7's words, colours included.
  - The mode 3 test checks the ambient tint by hand and the refusal without a block.
- **Evidence:** 0x39, 0x3a, 0x3b and 0x3c run boundary-free to 67000.

### Battles 0x31 to 0x36: modules, pull-back and distance, emitter 2847e0's box (2026-11-24)

- **Captured modules:** 158, 136, 137, 111, 139 (0x532200); 201, 192 (0x53a380); 282 (0x542a80, loaded at frame
  65482 in 0x35).
- **Formulas:**
  - `pullback`, mod137 534750 (0x34): n = normalize(b - a) (RSQRT of (x^2 + y^2) + 1*z^2) stored with a.w, then
    {b*1 - n k, b.w} (k = +3e8 via t0).
  - `distance24`, mod139 53272c (0x36): {sqrt((dx^2 + dy^2) + 1*dz^2), dy^2, dz^2, a.w} with d = a - b (SQRT Q, ADDq.x).
    The block after it is the existing `advance`.
- **Particle box (0x35):** mod001 2847e0 has 48 VU0 triplets (LQC2 point, MINI vf26, MAX vf27), like 23fa40; only the first
  ten were listed. The other 38 are added (point from r3, r4, r6 or r7; emitter in s5, frame 0x240).
- **Module 282's last function:** it runs 0x40 bytes past the header's text (0x4c0, no data, no bss) up to the
  constructor table at +500. `wrap_elf.py` already extends text to the next `jr ra`, but clamped data to text + data,
  which made `.data` negative once the capture held that code. Data now starts at the extended text end. Captures
  are saved up to the header's end pointer (+18) when the module has no data; 271 and 272's tails are zero.
- **Tests:** the math test runs both blocks with their real words (gaps included).
- **Evidence:** 0x31, 0x33, 0x34, 0x35 and 0x36 run boundary-free to 67000.
- **Open:** 0x32 stops at a mode-2 particle draw (+aff = 2), the ribbon draw already open from 0x1c.

### Battles 0x2e to 0x30: modules, mod138 draws, a particle texture sampled by a model (2026-11-24)

- **Captured modules:** 125 and 138 (0x532200).
- **Random draws (0x30):** mod138 532e68 draws four times (v1 at 532e70 and 532ed8, a0 at 532f90 and 532fd8); each target
  is read only by the mtc1 after it before it is written again, so they join the native random sites.
- **Particle texture sampled by a model (0x2f):** model f1b800 samples manager slot 121, key 36317076:3ac (disc copies
  differ), registered by the particle draw 22f140 at TEX0 block 3480.
  - The particle draw now publishes its resolved copy at the slot's TEX0 pixel block (and at its CBP, when one is set).
  - The manager's TEX0 for the slot has CBP 0 / CLD 0. Every model packet in EE RAM loads its CLUT from the shared block 3d90
    (a TEX0 with CLD 2 before the texture's TEX0), where the asset's palette is uploaded for the draw. So `modelImage` now
    takes the copy's own palette when TEX0 names no CBP, as for a plain key; a set CBP still needs a published palette.
  - **Test:** `vp2s-bozo-texture-publication` checks the no-CBP case.
- **Evidence:** 0x2e and 0x30 run boundary-free to 67000. 0x2f now stops at the type-3 queue job (112fe0 -> 123220),
  as 0x2c and 0x2d.

### The type-3 job of 0x2c, 0x2d and 0x2f is a screen shockwave (analysis, 2026-11-24)

- **Correction:** the "REFE 0x1aac000 / 0x8008" reported earlier was a misread. The refusal walked every qword as a DMA
  tag, but a CNT's payload is data. 0x...11aac000_00008008 is the GIF tag of the payload (NLOOP 8, EOP, A+D). The
  refusal now skips CNT payloads and names the queue entry's owner.
- **Producer:** mod028 class 1746d0 (constructor 4c7570, owner sub-object +c0 with vtable 174754). Its draw method
  4c0e50 queues the chain at +90[+bc] through 120c50 (type 3, owner +c0); 4c0fb0 builds it.
- **Chain (GIF path 3, battle 0x2f, object f54bf0):**
  - CNT 9, A+D: TEX0_2 = 0x6_68128ea0 (TBP 0xea0, TBW 10, PSMCT24, TW 1024, TH 512, TCC), TEX1_2 61 (linear),
    TEST_2 30000, TEXA 80/80, ALPHA_2 44, ZBUF_2 ZMSK, RGBAQ 808080, TEXFLUSH.
  - CNT 21: a 20-vertex UV + XYZ2 fan (a disc around the target's projected position).
  - CNT 164: TEST_2 70000, then 18 tristrips of 5 vertices (RGBAQ, UV, XYZ2; context 2, TME, ABE, FST): a ring
    whose UVs are pushed outward from the screen positions.
  - END 8: state restored (TEX1_2, TEXFLUSH, TEST_2, TEXA, ALPHA_2, ZBUF_2, SCISSOR_2).
- **So:** a refraction ring that redraws the screen copy at GS block 0xea0 displaced. Port: a native draw from the
  object's own fields (target +140 projected through 36bc00, radii and colours +d0..+10e) that samples the frame.
  Still to establish: which picture block 0xea0 holds at that point of the frame (a copy made earlier, or the frame).

### Battles 0x2b to 0x2d: modules, squad denormal lanes (2026-11-24)

- **Captured modules:** 135 (0x532200), 182 and 189 (0x53a380), 217 and 225 (0x53d800), 272 (0x542a80, loaded later, frame
  64507 in 0x2d).
- **Squad blend (mod001 214db8..214e1c):** battle 0x2c's phase-1 control holds packed halfwords (0x01000000 0x00010006 0x40
  0). VU0 reads a denormal lane as signed zero, so the blend now flushes those lanes before computing (as the visibility test
  does); NaN and huge inputs are still refused. The refusal now names the phase, both inputs and the weights.
- **Evidence:** 0x2b runs boundary-free to 67000; the trig test accepts a denormal lane and still refuses NaN / float max;
  full ctest 97/97; end RAM unchanged.
- **Open (0x2c, 0x2d):** a type-3 queue job (112fe0 -> 123220) kicks a VIF1 source chain: CNT 9 then REFE 0x1aac000 /
  0x8008 qwords (about 512 KB, likely a large image upload; the chain itself is not in EE RAM). Not analysed yet.

### Battles 0x28 to 0x2a: modules and a twice-stored advance (2026-11-24)

- **Captured modules:** 115 (0x532200), 172 and 180 (0x53a380).
- **Formula:** `advance2`, mod180 53a6dc (battle 0x29): P.xyz = P*1 + D*k (k from t0), w kept, stored to sp+50 and back to P.
- **Evidence:** 0x28 and 0x2a run boundary-free to 67000; the math test covers `advance2`; full ctest 97/97; end RAM
  unchanged.
- **Point-tree walk (0x29):** mod028 4a6840 and its mod001 original 1f62b0, recursive over the node's children and over
  the object's shapes (1f61c0). On the object-pair registers (rows 0..3 = vf1..vf4, row 4 = vf5, row 5 = vf6 the point):
  - the spill of vf1..vf5 on entry (sp+80 / sp+70) and its three restores, as a per-frame snapshot;
  - the 0x7f0 basis lengths (two basisLengthSites rows; the scalar code caches the largest in +204);
  - the overlap block: {centre.xyz, (r k)^2 - ((dx^2 + dy^2) + 1 dz^2)}, d = rows . centre (w by 1) - point, k = +204
    (QMTC2 in mod028, sp+60 in mod001), to sp+70 / sp+50;
  - 1f61c0's vf6 / vf8 spill around 248560; the sphere point test 1f6150 (the same formula) and the box point test 1f6040
    (inverse rows +190 . point to sp+10, half extents * k to sp+0).
- **Formula:** `retreat`, mod180 53ad94: P.xyz = P*1 - D*k (k = 50), w kept.
- **0x29** then stops at the procedural-mesh submission without a screen copy, as 0x1e and 0x24.

### Battles 0x22 to 0x27: modules (2026-11-24)

- **Captured modules:** 132, 141, 121 (0x532200), 197, 178 (0x53a380).
- **Evidence:** 0x22, 0x25, 0x26 and 0x27 run boundary-free to 67000; full ctest 97/97; end RAM unchanged.
- **Open:**
  - 0x23 reaches the Hermite curve 2a68a0 with near-maximum control values (-1.6e38 ..), computed by the effect
    script interpreter 2a89c0 from its loaded data; the curve refuses inputs above 1e8 (the refusal now lists all 20
    inputs). Question sent: evaluate with ps2f as the PS2 would, or dig into the opcode first.
  - 0x24 stops at the same procedural-mesh submission as 0x1e (no screen copy published).

### Battles 0x1f, 0x20, 0x21: modules and three VU0 formulas (2026-11-24)

- **Captured modules:** 117, 120 and 128 (0x532200), 174 (0x53a380).
- **Formulas (macro idioms):**
  - `clamp`, mod001 2282a0 (battle 0x1f): v = min(max(v, 0), c.x) on all four lanes, c = 35dba0 (the 255s);
  - `xzstep`, mod028 4ce0ec (battle 0x1f): P.xz = P*1 + normalize(d).xz * k (k from v1), P.y and P.w kept, stored in a
    `b` delay slot;
  - `direction27`, mod028 4ce548 (battle 0x20): normalize(a - b) with w = 1.

**Evidence:**
- **0x1f, 0x20, 0x21:** each runs boundary-free to 67000.
- **Tests:** the math test covers the three formulas; full ctest 97/97; end RAM unchanged (battle 0c9960c8d9f6, forest
  912f01332dbe, game over 9df948c13063, route a3f2c8f4395d).

### Battles 0x1c, 0x1d, 0x1e: modules, mode-2 production, mesh class 152ca0 (2026-11-24, in progress)

Launched from the forest state with `--battle 0x1c/0x1d/0x1e` and the attack4 pad.
- **Captured modules:** 119, 134 and 157 (0x532200), 176 and 206 (0x53a380), 287 (0x542a80), taken from RAM before
  each first call.
- **Particle mode 2 (battle 0x1c):** the producer 22eadc makes it as mode 4 (half count per chunk, a3 = 1). It only
  skips the emitter's method +10, which stays compiled. Its draw is VU1 image 5 (mode + 3), a ribbon program of its
  own (not image 7): not ported yet.
- **Procedural mesh class 152ca0 (battle 0x1e):** the same builder, finish and pre-enqueue as 152d50, with its own
  mesh method +60 (202b40) and destructor. Mesh start now checks the TEX0 that the header 247f90 writes, *(35d9c0)
  (the screen copy: PSMCT16 512 x 512, TBP 3180 or 2ec0), as well as the feedback key. Battle 0x1e then stops at the
  submission: no feedback copy has been published there, so what the mesh samples is open (question sent).
- **Clearer boundaries:** the mesh class and submission refusals name the failing condition.
- **Battle 0x1c's emitters:**
  - class 1585f0 (the mode-2 emitter) runs the general emitter compiled again: prepare 297970 and step 2961a0 hold
    its VU0 words in the same order, 527a0 / 527a8 higher. The program emitter and its random draws map those sites
    back to the general ones. Its +14, 28e290, is 23fa40 again (144 VU0 words, the EE code between them a little
    longer): its 48 box triplets are listed beside 23fa40's.
  - the mode-0 emitter's step 2932f0 is a new one, the **row emitter**: 0xf0-byte records with two row pairs
    integrated by dt (+b0 by +c0, +80 by +90, then +c0 by +d0, +90 by +a0), a scalar offset at sp+1a0 added to P and A,
    its own constants (dt, drift +c0, 0, 255), the general per-kind stores (kind 2: |A|^2, kind 5: e, f, then rows * P)
    and trails. Production mode 0 (default count, a3 = 0) is admitted.
- **Mesh set-up routines 50, 52, 54:** bare `JR vi10` in all eight set-up tables in EE RAM (battles 0x1c and 0x18, the
  forest), as 22 and 46: admitted.
- **Open:** the mode-2 draw (VU1 image 5) is untextured Gouraud ribbons (RGBAQ + XYZ2 per vertex, colour = FTOI0 of the
  point colour, offsets in eye space, a per-vertex divide). Its GIF tag comes from VU row 102, which no EE code in reach
  writes and the owner has no template (+628 = 0), so its PRIM / ALPHA are not known yet (question sent).

**Evidence:**
- **0x1d:** runs boundary-free to 67000.
- **0x1c:** reaches the mode-2 particle draw (its emitters, production and models are native).
- **Row emitter:** 360 particles (540 trail points, every store kind, row steps, offset, curves) match the VU0 reference;
  the copies' prepare, step and box triplets run at their own addresses.
- **Tests:** full ctest 97/97 (the particle test now refuses mode 5 where it refused mode 2; row emitter and copies added).
- **End RAM unchanged:** battle 64100 0c9960c8d9f6, forest 912f01332dbe, game over 9df948c13063, route a3f2c8f4395d.

### Battle HUD portraits: the party sheet the game composes in RAM (2026-11-23)

In the attack HUD the party's portraits stand beside their buttons (Alicia by □, Rufus by ×). The port showed Alicia
almost invisible and a garbled, stretched picture where Rufus should be.
- **What the game does:** the battle composes one 256 x 64 8-bit sheet in RAM (FIS e37600 in battle 0x18). It copies
  one portrait file's header (so the sheet carries Alicia's key 30327076:1e3), sets the pixel descriptor to 256 x 64
  and writes each member's 64 x 64 indices into its own column. It uploads the sheet to block 2600 through the image
  loader 36b4a0. Each member's palette is published apart (3fc0 Alicia, 3fc4 Rufus). The HUD draws each portrait as
  a textured quad: TEX0 2600, PSMT8H, the member's CBP, ST over the member's column.
- **What went wrong:** the publication at 36b5d8 resolved the file by its key alone, so block 2600 held Alicia's
  offline 64 x 64 picture. Column 0 of that picture is mostly background (Alicia hidden), and column 1 is part of
  her face through Rufus's palette (the garbled picture).
- **Fix:** when the pixel descriptor's size differs from the keyed file's, the publication takes the game's own
  indices from RAM (`NativeTextures::publishDerivedBlock`, 8-bit only). Save states keep such an image with its
  texels (key tag `DERV`). The enemy target portrait at block 2700 (key 33337076:951) is composed the same way.

**Evidence:**
- **PCSX2:** I loaded the user's battle state (slot 2) with the virtual DS4, attacked, and took a GS dump. The
  portrait quads and ours match exactly: (401.4, 288.8)-(444.6, 348.2) and (456.3, 317.1)-(499.4, 376.5), with the
  same ST and CBPs.
- **Port:** both portraits now show at their buttons, as in the user's reference screenshot.
- **Tests:** full ctest 97/97; end RAM unchanged (battle 64100 0c9960c8d9f6, game over 77000 9df948c13063). The texture
  test covers the composed sheet (wrong format, wrong size, null block), repaletting with
  another block's palette, and the save-state round trip.

### Battles 0x19, 0x1a, 0x1b: new modules, particle routines, force field (2026-11-23)

Launched from the forest state with `--battle 0x19/0x1a/0x1b` and the attack4 pad.
- **Captured modules:** 129, 144 (0x532200), 169, 191 (0x53a380) and 271 (0x542a80), each taken from RAM at its first
  call and added to `CAPTURED_BATTLE_MODULES` and the default inputs.
- **VU0 blocks:**
  - mod028 3e4e3c `offsetpair` formula (P - D t0, P - D t1);
  - table scales 3e511c / 3e51c0, where vf2.x is the f22 bits moved at 3e502c (every path passes it, no call between);
  - mod001 1fb950 radial force field: unit(d) m s2 / (len2 + s2), d turned when +228 < 0, m from the EE's own LCG.
- **Particles:**
  - trails after the physics step (40ae30 / 40aed0 / 40af70 and mod001 copies 291e90.., three variants), in the
    physics test's oracle;
  - the second emitter routine 408620 (mod001 copy 277290), with its own differential test
    (`vp2s-bozo-particle-motion2`, fixture script now takes `--start/--end`);
  - box leaves 40a700 / 40a7d0 (mod001 290eb0 / 290f80);
  - owner class 175920 (1725d0 with a gated producer 3d58e0);
  - mode-3 chunks with a producer group above 1: image 6 reads only the header's count (VU1 listing built from the
    MPGs at mod001 326940).
- **Visibility:** denormal sphere lanes read as signed zero (VU0), and a negative radius is evaluated literally
  (classes 16e3c0 and 172b40 keep other data at +7f0).
- **Models:** sphere map 20 after skinning 2/4 (battle 0x1a: routines 8 2 20) uses the skinned normal.
- **Runner icon:** `bozo/vp2s_bozo.rc` gives vp2s-bozo.exe the VP2S icon and version information.
- **Battle 0x1b's segment test:**
  - mod028 49dde8 `span` formula: P - D 50 and P + D 50 (xyz only) for the segment walk 1f6010;
  - mod001 1f7b80 case 5, the segment clip: P0 + (P1 - P0) t for t0 and t1 in [0, 1), xyz only, for the
    nearest-point pick 4ab680.
- **Acceleration of a new battle body:** class 16f5e0 (constructor mod028 38cd00) gets flag +4ab bit 0x10 from base
  22cab0, but nothing writes its acceleration +450..+458 before the update 2284ec adds it.
  - In battle 0x1b (frame 68771) a fresh body sat in the scratchpad writer's freed packet buffer. It read packet
    bytes as (1e-33, -6e33, NaN), and the velocity and particle bounds broke.
  - User decision: no acceleration until set. The vtable store 38cd8c is a native site that also writes zero there,
    the default the game's own init 2e6fb0 uses. Later setters override it.

**Evidence:**
- **0x19 and 0x1a:** both run boundary-free to 67000 (a Goblin and a Skeleton Soldier fight).
- **0x1b:** runs boundary-free to 72000 (Over Attack, an item drop, the next enemy wave).
- **Tests:** the math test covers the span, the clip and the body default (including a wrong class and another
  overlay's word at 38cd8c). Full ctest 97/97 before the body default; math test after it.
- **End RAM:**
  - forest walk 64000 912f01332dbe and boot route 12000 a3f2c8f4395d are unchanged.
  - battle 64100 is now 0c9960c8d9f6 and game over 77000 is 9df948c13063. Without the body default they are exactly
    dbb930255f27 and fce9a8b43db4. The differences are only bodies' +450..+458 (21 words and 3 words), which held heap
    leftovers and are now zero. Nothing in those runs reads them (flag bit 0x10 is clear there).

### Battle victory: contact impulses, results screen, return to the field (2026-11-23)

The victory run (attack5 from the 74000 state, weak enemies and infinite health) now goes through the whole victory:
scatter, results screen (Purification Complete, LV up), then back to the Lost Forest, with no boundary to 78000.
- **Contact impulse 494ea0:** contact velocities (spin x arm + velocity) of one or two bodies, the relative normal
  velocity, and the inverse-inertia terms (rows +650 applied to r x N, then x r, . N). One stateful handler.
- **Impulse application 4956a0 and its friction term 495b60:** an RK4 step over force and torque. Each stage adds
  the friction force 495b60 returns to the impulse. The momentum (+5f0/+5b0) and angular momentum (+600/+5d0) sums
  use (k1 + 2k2 + 2k3 + k4) / 6. The velocity is then the momentum times +870.
- **Contact basis 48cd94:** normal from the contact triangle, then two tangents. The first tangent crosses with vf0
  (zero xyz), so it is zero, as on the original.
- **Smaller 494ea0 blocks as formulas:** `impulse`, `negate1`, `dot26`, `negpair`.
- **More copies:**
  - a row-point copy at 495ad4;
  - the 0x7f0 basis length at 1f7b20 (mod001).
- **Formula matcher:** up to 12 plain words between COP2 words (was 7).
- **UI:** class 15a660 (an animated 15a200 frame chosen by +d0, built by 2eaa90) on the results screen. Its destructor
  2f2c20 joins the element paths.
- **Assets:** the results screen's texture pack `00eaf9d800_000` is encrypted with a key the extractor did not know.
  - `VP2S_BOZO_CAPTURE_HELD=1` writes every part the port tracks in RAM once.
  - That capture filled the extract; the texture keys and manifest were regenerated.
- **Battle launcher resume, in guest RAM:** `--battle` now writes a tag and the script's own pc after the op-0x38
  words (0x8000c, 0x80010). The interpreter's fetch there restores the pc.
  - Before, the pc was kept in host memory, which save states do not carry.
  - So a run loaded from a mid-battle state fetched garbage at 0x8000c when the field came back, and faulted at
    145870 (dispatch table + a garbage index).
  - States saved before this change lack the tag; `bt6/f74000r.state` was re-saved for the victory run.
- **Device-read boundary message:** it now names ra, a0, t9, sp and the code addresses on the stack.

**Evidence:**
- **EXP cheat on the real victory:** the first party record's persistent EXP is 0 before the battle and 5562 after it without the
  cheat. With `VP2S_CHEAT_EXP=3` it is 16686, exactly three times the gain.
- **End RAM:**
  - forest walk 64000 912f01332dbe, game over 77000 fce9a8b43db4 and boot route 12000 a3f2c8f4395d are unchanged.
  - battle 64100 is now dbb930255f27. It differs from 54ed654e0383 only at 0x8000c..0x80010, the resume tag and pc.
- **ctest:** 96/96 pass.

### Battle victory: the scattered bodies' integrator and contact helpers (2026-11-23)

The victory run continues inside the scatter's rigid-body code (still frame 75460):
- **Integrator 48f600**, one stateful handler:
  - the decay and scale blocks;
  - the position step;
  - four quaternion-step copies, sharing vf29..vf31 loaded once;
  - the RK4 sum (k1 + 2k2 + 2k3 + k4) / 6;
  - the moved position's distance (reads the row point's vf15).
- **Row-point copies:** seven of them, plus 49438c.
- **Contact averages:** 494320 and 496400 (their stored w is a VU lane the functions never set; the native store
  keeps the position's w).
- **Burst 48c380:** the half pair, and a turn whose 0x720 rows stay in VU registers.
- **Shape test 493a20:**
  - its vf1..vf9 spill and restore around its recursion are the object-pair registers 1f88d0 reads, carried faithfully;
  - the new sphere-gap formula publishes them;
  - two more 0x7f0 basis-length sites.
- **Contact grab 4947a0 and helpers:**
  - nearest contact;
  - ray against plane (its vf8 result stored by the caller);
  - normalise-and-offset blocks with QMFC2-tested branches;
  - the grab direction.
- **New formulas:** `distance3`, `scale1`, `addpair`, `negone`, `copy3`, `plane3b`, `spheregap` (the formula table now
  holds 32 words).
- **Random draw:** one more (48c5d8).

**Evidence:**
- **End RAM unchanged:** battle 64100 54ed654e0383, forest walk 64000 912f01332dbe, game over 77000 fce9a8b43db4.
- **ctest:** 96/96 pass.
- **Next boundary:** 494ea0, the contact impulse solver (angular terms through OPMULA/OPMSUB, about 500 instructions).

### Battle: the victory (scenario, screen lens 16e9e0, the scatter's VU0 blocks) (2026-11-23)

**Scenario.** The attack5 pad from the 74000 state, with two cheats as test switches:
- `VP2S_CHEAT_INFINITE_HEALTH=1`: the party survives.
- `VP2S_CHEAT_WEAK_ENEMIES=1`: a new cheat (also an F2 checkbox). Live enemies drop to 1 HP under their own checksum;
  fallen enemies are left alone. It finds them through the combatant table `[*1d366c + cb88]` (class 16f7a0): party
  units at +34..+40, enemy units at +44..+60, each unit's record at +818.

The Ballistic Rhino falls, then "Leader Down!", "OVER ATTACK!", and the units scatter. The run now reaches frame 75460.

**Screen lens, class 16e9e0** (build 377180; the "OVER ATTACK" zoom).
- **The producers write raw packets that sample the displayed frame:**
  - 3764e0: per item, an A+D block and a REGLIST fan of 34 (centre + 33 rim points on a 32-step circle; UVs at the
    item, positions scaled by +114 and rotated by +18);
  - 375db0: frame strips;
  - 375c80: a closing block.
- **The texture is the display buffer:** TEX0_2 = page (record +670) × 32, PSMCT24 + TCC; the frame presented last,
  640 × (448 × f), with f = 0.5 per field ([1e5984]).
- **Native:**
  - the vertices are read back just before each commit (376f68, 376490, 375d88) under exact tag, register and TEX0 checks;
  - they become frame-sampling strips (`NativeBattleSpriteBuild::kPreviousFrame`), drawn from the previous
    presentation, nearest, depth GREATER with depth writes, with TEXA's 0x60 folded into the vertex alpha;
  - per-corner UVs join the save state as an appended block (older states load without it).
- **Fix:** 375c80 had no export row, so it got an overlay entry; hook sites never sit on a `jal`.

**VIF-free VU0 blocks of the scatter** (each matched by its exact words, ps2f in listing order):
- **New formulas:**
  - `cross` (4cf0c0);
  - `scaledoffset` (4ce2c8);
  - `plane3`, the plane through three points (4cea70);
  - `doublesquare`;
  - `selfdiff` (both loads read one address in the listing);
  - an `advance` copy with k from v0.
- **Stateful handlers:**
  - unit collision 4cece0 (elastic response along the normal; VU state across a 20-slot loop with QMFC2 reads);
  - spin 4ce170 (half-angle quaternion from 213fd0's vf13, composed and normalised);
  - ground contact 4ceae0 with its callers' position steps (bounce, friction, spin axis; vf17 read after the return);
  - turn matrix 3e63e4 / 3e5cac;
  - row point 497508 / 496810 / 48e118 (with a second store);
  - shape extent 496fa0;
  - scatter offsets and scale in 48da30.
- **Random draws:** 12 more (3e6c90, 3e6cc0, ten in 48da30), each target read only by its `mtc1`.
- **Quaternion idiom:** now tolerates a `SQC2 vf0` before its CFC2.
- **Fix:** mathBlock22 (mod003's height bound) now checks mod003's words; mod028 has other code at 3e5ca4.

**Where the original reads VU registers the function never wrote, the native result uses defined values:**
- the turn matrix's fourth row (vf11) is the row the CPU wrote at sp+130 / sp+120;
- velocity w lanes keep their own w (the collision's vf9.w, the contact's vf12.w).

**Evidence:**
- **Victory run:** 74000 → 75460 with no boundary until the next one; the next boundary is the scattered bodies'
  integrator 48f600 (an RK4 step; its blocks share vf29..vf31).
- **End RAM unchanged:** battle 64100 54ed654e0383, forest walk 64000 912f01332dbe, game over 77000 fce9a8b43db4,
  boot route 12000 a3f2c8f4395d.
- **Unit checks:** `vp2s-bozo-battle-sprites` (lens fans, strips and restore: structure, UV normalisation, TEXA
  alpha, byte accounting, a wrong vertex count rejected), `vp2s-bozo-cheats` (weak enemies), `vp2s-bozo-height-bounds`
  (now with mod003's words in memory).
- **ctest:** 96/96 pass.

### Battle: game over to the Load screen (corner shade 175600, VIF1-direct UI 174530) (2026-11-23)

The attack5 scenario (party falls around 75000) now runs from the 74000 state to 77000 with no boundary. The run
covers the fall, the fade, the memory card check and the Data / Load menu.

**Corner shade, class 175600** (mod028; the frame-75160 boundary: a battle sprite flush with no build).
- **Its build 4f7a80** resets the +bb writer and calls three methods:
  - vt+a0 4f7a40 reserves four quadwords without writing them: the constructor's A+D block (ALPHA_2 0x44, TEST_2
    depth always, ZBUF_2 no depth write).
  - vt+a8 4f72d0 draws, by mode +e0.
  - vt+a4 4f7a00 reserves the constructor's closing block (TEST_2 5000d, ZBUF_2 1000000).
- **The drawing.** Eight Gouraud quads, then one solid triangle, in colour +d0:
  - two 9-float tables give the positions (50c450: 0..1) and the alphas (50c480: 1..0, times 128; the first quad
    starts at 0x80);
  - the fraction is +d8 / +dc;
  - mode 1 shades from the corner (+98 - 0x128, +9c - 0x128); mode 2 the opposite corner, from +b0 / +b4.
- **Native:** `NativeBattleSprites::cornerShade*`. The open checks the static block, then the strips are computed
  from the fields with EE float operations, and the close checks the closing block. Every byte of the writer is
  accounted for at the flush.
- **Check:** `VP2S_BOZO_VERIFY_SHADE=1` compares each shade with the vertices the original just wrote. Every shade
  of the game over (mode 2) matched to the bit.

**VIF1-direct UI, class 174530** (the next boundary: 42d2c0 writing VIF1 QWC/MADR/CHCR).
- **The build:**
  - header vt+7c 42d3e0 reserves one quadword for a VIF DIRECT code;
  - then ALPHA_2 and engine flat rectangles (120a80) follow;
  - trailer vt+80 42d370 writes DIRECT (qwc - 2) and stores qwc and the start in +c4/+cc[bb].
- **Its enqueue 42d340** queued a job whose start 42d2c0 kicks VIF1 directly.
- **Native, after the 15a850 pattern:**
  - the kernel makes the enqueue call the job's completion 42d320(object) at once;
  - site 42d340 draws the +bc writer's build;
  - the build opens one quadword in when 42d3e0 marked the writer;
  - the submit checks the DIRECT code against qwc and qwc against the content.

**Evidence:**
- **attack5:** 74000 to 77000, no boundary; end RAM fce9a8b43db4.
- **End RAM unchanged:** battle 64100 54ed654e0383, forest walk 64000 912f01332dbe, game over 75100 f6dd9f75de4b,
  boot route 12000 a3f2c8f4395d.
- **`vp2s-bozo-battle-sprites`:** corner shade modes 1 and 2 (corners at full fraction, the alpha ramp, one
  continuous band, 0x2f0 bytes accounted, a wrong block rejected) and the VIF1-direct open, submit and qwc/DIRECT
  checks.
- **ctest:** 96/96 pass.

### Save states carry depth readbacks in flight; the town glow checked against the PS2's own passes (2026-11-30)

**Save states:** in Logun's town a depth readback (122ab8 request, 29a4dc completion) is in flight at every frame end.
A state taken there failed to resume ("readback node ... has no recorded request"). `NativeDepthProbes::serialize`
now saves the pending requests, as a new trailing field of the vp2s section, so older states still load.
- Town state saved at route frame 25800, resumed to 26000: pixel-identical to the full route run.
- Forest state 63350 (older layout) still loads.

**The town glow is right.** A PCSX2 comparison of the route's town field (26000) showed ours +8..+10 brighter, most
in the bright sky. A replay of the GS dump's glow passes with GS blend arithmetic (frame copy, halvings, threshold,
lerp chains, the three levels, glare, the final add), run on our own glow-free frame, adds 14.9 on average; our
renderer adds 13.0, alike cell by cell.
- The copy's frame-alpha weighting (ALPHA 0x44, TCC 1) does not matter in a still scene: its target keeps last
  frame's copy, which nothing else writes, so it converges to the frame.
- The remaining difference could not be pinned down. The PCSX2 replay drifted a few frames (camera and signs
  differ), so a region comparison there is not valid.
- Lessons for dump reading: the game draws full-size sprites per 64-pixel SCISSOR strip (they look doubled when
  SCISSOR is ignored), and its lerp sprites use ST/Q, not UV.
- Diagnostics: `VP2S_BOZO_GLARE_SKIP`, `VP2S_BOZO_TRACE_ORDER` (it also prints the brightness tone band).

**Re-capture at matching moments** (user: "Yes, re-capture"). Each PCSX2 snap is paired with our frame of best edge
correlation among frames 25 apart:
- **The offset holds:** ours is about +8 brighter everywhere in the town (26050..26350) and +7..+9 on the world map
  (52000..52600).
- **The output paths are faithful:** the title logo (opaque texture, no lighting) matches PCSX2 within 0..3.
  PCSX2's PMODE shows circuit 2 alone with no scaling. The brightness tone band is exactly 2/2/2 (high 255, low 0).
- **So the town / world-map offset (about +5..8 %) is scene rendering, spread evenly over all geometry**, most likely
  model lighting. The next step is a per-vertex comparison of one lit mesh's RGBAQ in the dump against ours.

**Per-mesh lighting check** (user: "Yes, compare"):
- **Vertex colours overall:** over every lit, textured, opaque scene vertex, ours average 42.4 / 43.7 / 43.1 and
  the matched dump 41.2 / 42.3 / 41.8, about +3 %. The vertex sets differ a little (the cameras cull differently).
- **The first mesh (object a38de0, 22 triangles):** most vertices match within 1 (0x4b / 0x4a, 0x49 / 0x49). Some
  of the dump's ambient-level vertices are darker (0x2a..0x2e against ours 0x31 = ambient 0.767 x baked 64).
- **The inputs are the same.** In a PCSX2 save state taken at that moment, the object's rows (lights, ambient,
  material) equal ours; its heap is shifted by 0x230, and only the camera rows 9..11 differ. The baked vertex colours
  are a constant 64 in the original packet. Mode 1 in the microcode (table D +2: 2b20 -> 2e68) is ours: four dots,
  MAXx at 0, colours x dots + ambient, which cannot fall below ambient.
- **So the darker dump vertices are most likely a pairing error:** the dump's first 22 triangles mix in a
  neighbouring object. Not pursued further (diminishing returns).
- Diagnostics: `VP2S_BOZO_DEBUG_COLOUR_STATS=<frame>` (per-batch vertex colour means),
  `VP2S_BOZO_DEBUG_COLOUR_VERTS=<object>`, `VP2S_BOZO_DEBUG_LIGHT_OBJECT=<object>` (lights, baked colour, normal,
  factor per vertex).
- **Further checks (user: "Keep digging"):**
  - **Fog is the same:** over every fogged textured vertex, ours averages F = 237.2 and the dump 237.5, with the
    same percentiles (155 / 232 / 255 / 255 / 255). The first mesh has 199.7 vs 199, and FOGCOL is 0x5f5f56 on
    both.
  - **Mode 1 clamps in every model image:** 02a71b3e, 6bdcaefb, bdf62eea and eff679a2, both copies each (MAXx with
    vf00.x).
  - **Pairing by screen position** (`VP2S_BOZO_DEBUG_COLOUR_VERTS` now prints colour / fog / screen x / y): the
    best of our frames overlays the dump's first mesh at 3.1 px on average. At shared corners, PCSX2 shows a
    vertex below ambient (41 against 47), but the cameras differ slightly, so culling differs too and the
    pairing is not exact.
  - Not resolved. Exact parity needs the same frame on both sides, e.g. a rasterizer of the dump's own draws to
    compare draw by draw.
- **PCSX2 save states from a replay:** temporary hotkeys on the virtual pad (L3 next slot x7, R3 save: slot 8, never
  slot 1) were added and removed again.

**Draw-by-draw comparison** (user: "Yes, build it"):
- **Exact frame pair:** a held multi-frame GS dump (20261130142031) has frame 21 at our frame 25866 of
  `town25800.state`, to 0.031 px at the paired vertices.
- **The fourth light was wrong in 15 of 47 VU1 program sets:** those with the global light byte (+517, e.g.
  053e975f 2de8 / 2f10). There, modes 1 and 2 clamp only .xyz, and the fourth light's dot goes on raw (`move.w vf31,
  vf30`): no MAX at 0, and in mode 2 no squaring.
  - Ours clamped it like the other three.
  - The exactly paired vertices now match (colour diff 0.0 / 0.08 / 0.08, max 1).
  - The frame means barely moved, so the rest of the gap is per pixel.
- **`tools/pcsx2_gsrender.py`** rasterizes one dump frame's draws into one frame buffer with GS rules:
  - textures T4 / T8 / CT32 and the 8H / 4HL / 4HH uploads, the CLUT loaded at TEX0 / TEX2 (CLD);
  - bilinear, ST/Q, Gouraud, modulate / decal, fog, alpha test, depth test, blending, FBA, FBMSK;
  - `--exact`: the same with unrounded colour arithmetic, like a float renderer.
- **Two reader bugs fixed in `tools/pcsx2_gsdump.py`:**
  - A PACKED RGBAQ overwrote the Q a PACKED ST had just set, so every perspective UV collapsed to ~0.
  - TEX2 writes were not merged into TEX0 (PSM / CBP / CSA / CLD).
- **Result** (scene before the doubling pass, ours with `VP2S_BOZO_GLOW_SKIP`, `_GLARE_SKIP` and the new
  `_BRIGHTNESS_SKIP`; Alicia and the area label masked):
  - Ours is +2.2 per channel over the GS render.
  - The same render with exact arithmetic is +1.55 over the truncated one: every GS colour step (bilinear, modulate,
    fog, blend) floors, and ours rounds.
  - Ours against the exact render: +0.7. The PS2 render also stops at the first FBMSK 0xffffff run, so it leaves out
    the last ~4600 scene primitives.
- **So most of the town's offset is GS truncation,** doubled by the 2x pass, plus the glow's known +2. It is not
  lighting, fog or textures.
- Usage: `python tools/pcsx2_gsrender.py DUMP --frame 21 --fbp c6 --stop-fbmsk 00ffffff [--exact] --out x.png`.

**GS colour arithmetic on** (user: "Round down like GS"):
- **BozoEngine PR 177** adds `Renderer::setGsArithmetic`, off by default. When on, textured scene draws compute in
  truncated bytes, as the GS does:
  - the filtered texel and the interpolated vertex colour;
  - modulate `floor(T x C / 128)`;
  - fog `(F x C + (255 - F) x FOG) >> 8`.
- Blending stays on the GPU blender. Image passes are unaffected.
- VP2S turns it on in `NativeFramePublisher::next`. `VP2S_BOZO_EXACT_ARITHMETIC=1` restores exact math, for
  comparisons only.
- **Town frame 25866, scene before post:** +2.2 per channel over the GS render before, +0.4 now (the exact-math residual).
- **Full frame:** ours went from 75.1 / 81.8 / 72.4 to 69.7 / 76.0 / 67.1. PCSX2's snapshot is 68.0 / 73.5 / 65.3; the
  rest is the glow's known +2.
- **Route re-check** (user: "Yes, re-check the route"): boot route recaptured every 2000 frames, plus the dense town and
  world-map sets re-paired by edge correlation. Mean RGB, ours − PCSX2, before → now:

  | Scene | Before | Now |
  |---|---|---|
  | Interiors 34000 / 42000 | +2 / +2 | 0 / 0 |
  | Forest 58000 / 62000 | +2..+3 | −2..+2 |
  | Town (exact pairs 26050..26350) | +7..+10 | +2..+4 |
  | World map (exact pairs 52000..52600) | +7..+9 | +3..+6 |
  | Alicia close-up 14000 | −7 | −12 |

  - The Alicia close-up and frames 2000 / 8000 are not comparable as they stand: PCSX2's snapshot is a different
    moment there (black chapter card at 2000, another camera at 8000).
  - The world map is the largest gap left.
- **World map** (user: "Yes, the world map"):
  - **Renderer:** `tools/pcsx2_gsrender.py` now draws every buffer into GS memory, so post passes read what earlier passes
    drew. New options: `--stop-fbp`, `--stop-prim`, `--from-frame`, `--height`.
  - **Renderer checked:** dump 20261130131238 frame 1, fully rendered, matches PCSX2's own snapshot of it within 0.5.
  - **Pair:** our frame 51950 of `map51800.state` has the same camera. With the UI masked, the scene before post is
    within +0.3..+0.6.
  - **Cause:** the post chain (2x pass and glow). It adds 111.4 on the GS, 121.6 with exact arithmetic, and 114.4 on ours.
    - Each GS pass stores truncated bytes; our image passes rounded.
    - The level pass is two GS steps: modulate by colour / 128, then ALPHA 0x08 doubles. That drops the low bit.
    - The threshold (0x19) is one subtraction per pixel, in two half-width strips, as ours.
  - **Now:**
    - BozoEngine's GS arithmetic also truncates image passes on store.
    - `native_dof.cpp` draws the level gain as modulate (gain / 2), then x2.
    - World-map full frame: +3.3 / +3.5 / +4.0 before, +0.9 / +1.2 / +1.8 now.
    - Town full frame: 69.0 / 74.9 / 66.8, against PCSX2's 68.0 / 73.5 / 65.3.
- **Title glow re-check** (user: "Yes, the title"):
  - **Pair:** PCSX2's title dump (20261102181604) with our frame 1688 (`200:SQUARE,600:START`), sky pattern matched.
    The renderer garbles some logo textures (an untested format), but the sky renders cleanly.
  - **Isolating the glow** (the filter's layers, before the logo, haze and 2x pass): PCSX2 at prims 460 / 575. Ours
    with `VP2S_BOZO_FILTER_SKIP` (new), `VP2S_BOZO_BRIGHTNESS_SKIP`, and the later models hidden (logo/haze objects
    9a5c90, 9a7fa0, 9ad080, 9a9480, 9ab280).
    - The sky itself matches (96 / 106.5 / 114.2 vs 97.2 / 108.4 / 115.5).
    - Our reductions match PCSX2's (`VP2S_BOZO_DEBUG_FILTER_SHOW=N`, new).
  - **Cause:** the four layers blend `(Cs - Cd) x As / 128 + Cd` with As = frame alpha 63 x vertex alpha 7..9 / 128
    = 3..4. On the GS, As and the product are truncated, which removes about a third. The GPU blender cannot truncate.
  - **Now:**
    - BozoEngine blends GS-arithmetic image passes with gsBlend in the shader, against a copy of the target.
    - The title layers use gsBlend 0x44.
    - Glow added in the sky: ours 7.0 / 8.4 / 9.0, PCSX2 7.3 / 8.6 / 9.1. Before: 11.6 / 12.4 / 13.3, which the 2x
      pass doubled to about +9 too bright.
- **Spell-cast trail check** (user: "Check the spell trail", "Build a PCSX2 cheat"):
  - **Reaching a cast in PCSX2:** `tools/pcsx2_battle_pnach.py` writes a pnach that starts a battle like `--battle`.
    It hooks the interpreter step 3ee288 into a code cave at 0x80200 that injects op 0x38. It worked with:
    - a PCSX2 state saved in the Lost Forest after a route replay (`-statefile`);
    - the left stick on the virtual pad (`tools/vpad.py` LUP...);
    - a per-game settings file, removed afterwards.
  - 0x58c60c turned out to be the last warp target, not the current map.
  - **The PS2 cast** (battle 0x8f, dump 20261130180615): the trail's three passes run, but FBA_1 is 1 for every scene
    draw, the green Heal particles included. It is 0 only for the frame clear and the trail's own passes. So no pixel
    is below alpha 0x80, the trail image stays empty, and the frame does not change.
  - **Ours** mirrored the particles' raw alpha into the trail's alpha image. That drew the particle quads' outlines and
    edges as afterimages: about 30,000 pixels per cast frame, up to 300 levels.
  - **Now:** no mirroring. Our cast frames are identical to ones with the trail skipped (`VP2S_BOZO_TRAIL_SKIP`,
    new), like the PS2's.
  - `tools/pcsx2_gsrender.py`: FBA ORs bit 7; it used to add 128.
- **Town end to end** (user: "Yes, the town end to end"):
  - **Renderer:** `tools/pcsx2_gsrender.py` now implements DATE (destination alpha test). The town's shadow resolve
    needs it: alpha marks, a 4HH-texture stencil, then a 0x3f darkening limited by DATE.
  - **Renderer checked:** the town dump (frame 21, rendered from frame 20) matches PCSX2's snapshot within 0.4.
  - **Scene before post** (our frame 25866): identical, diff 0.01 / 0.01 / 0.02.
  - **The rest was the post chain.** The PS2 sums the glow levels (0x88 then 0x48, alpha 0x4c) and the 4 glare
    rotations (0x48, alpha 0x98) into one 128 x 89 image (1db) and adds it to the frame once. Ours added each level
    to the frame.
  - **Now:** `native_dof.cpp` sums into image 6 the same way.
    - Our sum is within +0.1 / +0.5 / +0.6 of PCSX2's 1db (`VP2S_BOZO_DEBUG_DOF_SHOW=6`, new).
    - Full frame: town +0.7 / +1.1 / +1.2, world map +0.5 / +0.8 / +1.4 (out of about 70 / 150).
    - What is left is the blur's shape: mixed in sign by brightness, small on average.
- **Battle vs PCSX2** (user: "Yes, the battle comparison"):
  - **Setup:** battle 0x8f in PCSX2, started by the pnach from the Lost Forest state, intro dumped every 30 frames.
    PCSX2 drops dump requests while one is still being written. Ours: `--battle 0x8f` from `map79_63351r.state`,
    paired by edge correlation (the camera is static after the intro).
  - **Renderer fixes needed for the battle:**
    - CT24 textures and uploads (alpha from TEXA, now recorded with each primitive);
    - REGION_CLAMP and REGION_REPEAT (the post chain's small buffers clamp to MIN / MAX windows; ignoring them made
      a white haze).
    - Dump 20261130192136 then renders within about 1 of PCSX2's snapshot; its HUD font is approximate.
  - **Results:**
    - Scene before post: +0.06 / −0.08 / +0.01, median 0. Only the idling characters' poses differ.
    - Post: the battle glow's threshold (0x8c) leaves nothing in this dark scene, as on the PS2. Full frame with the
      HUD masked: −0.09 / −0.35 / −0.11.
  - **Fixed:** untextured battle UI draws (flat polygons, bands, gauge bars) were drawn at vertex colour x 255 / 128.
    The GS writes the vertex colour itself.
    - The AP bar was 255 / 255 / 32 and constant (saturated). It now pulses 96..223 / 16, as on PCSX2.
    - Fix: `directColour` for untextured battle sprites.
- **Battle effects** (user: "Yes, the battle effects"):
  - **Captures:** PCSX2 battle 0x8f with attacks, 100 dumps. Ours: `attack4.txt`, no cheats. Both have the enemy spell
    Dark Savior (hits 1..3, dome, white burst, red blades, golden ground ring).
  - **Pairing:** action frames do not pair exactly (RNG, AI, party position), so the check is per draw: the GS blend
    forms of the effect draws in the dump against our batches (`VP2S_BOZO_TRACE_BLEND=1`, new).
  - **Found:** ALPHA 0x49 (Cd x (1 + As / 128), a brightening) is used by both. The engine's blender mapping had no
    factors for "X x C + X" and dropped the C term, so these draws did nothing: the golden ring stayed dim.
    0x42, 0x44, 0x46, 0x48 and 0x58 map correctly.
  - **Now:** BozoEngine blends X x C + X forms in the shader, against a copy of the target. Our ring brightens
    (up to +438 at the burst).
  - **Dome (checked after):** no gap. The pink PCSX2 screenshot was a hit flash, and its own dump is a few frames
    later, with a blue-purple dome and red rim (scene buffer rendered by `tools/pcsx2_gsrender.py`). Ours draws the
    same dome and the same pink flash on each hit: peak flash 3667 pink pixels at (245, 168, 202) against PCSX2's
    4841 at (247, 164, 189), with ours sampled every 4 frames. The earlier pair compared different moments.
- **Route scenes 2000 / 8000 / 14000** (user: "Yes, route scenes"): the earlier gaps were timing. Our route captured
  every frame near each PCSX2 dump (PCSX2 runs behind): chapter card = ours 1861..1911 (0..1), Alicia in the cloak =
  ours 7833 (mean -0.2..-0.35, 64x128 cells within 5), close-up = ours 13768 (mean -0.6..-0.7, cells within 4). The
  event view is the whole 512x512 buffer on the screen.
  - **Found: amber eyes.** Alicia's eye is drawn twice: the iris (T8, vertex alpha 0x13), then a gold glint over it with
    ALPHA 0x58 (Cs x Ad + Cd), weighted by the alpha the iris left. Events draw with FBA 0, so that alpha is about 19
    and the glint is faint; the engine stores 1.0 for opaque draws, so ours added it whole. Now a mesh whose pass 2
    reads Ad draws pass 1 as the GS blend "Cs", which keeps its alpha. Left iris (73, 55, 37) -> (36, 29, 26), PCSX2
    (39, 30, 28). These glint passes are the only Ad readers in the event dumps; battles have none (FBA 1 there).
  - Two runs of the same build differ by about 29000 pixels at 13768 (hair and cloth motion), so pixel diffs between
    builds need the same run twice before they count.
  - `tools/pcsx2_gsrender.py` gained CT16, depth in GS memory (PSMZ24 reads) and the T8 lanes of CT32 data; VP2's
    event depth of field still renders blurred there, so event scenes compare against PCSX2's screenshot.

### The title's glow at the frame's GS alpha (2026-11-30)

The title's five-level glow (frame filter 155d50: a copy of the frame, reductions 256..16, four layers stretched back
over it at vertex alpha 7..9) was twice as strong as on the GS, and the mid sky clipped to white.
- **On the GS** a layer blends at vertex alpha × the copied frame's alpha (TFX modulate, TCC 1). The frame's alpha is
  what the scene last wrote: the GS writes the source alpha whether it blends or not. The title's sky leaves 0x40: its
  second pass has vertex alpha 0x40, its palette (CLUT at block 0x3c80) alpha 0x80 throughout (read from the PCSX2 GS
  dump's memory).
- **Ours** copied the frame with an opaque material, which writes alpha 1.0, and OpenGL blending does not leave the GS's
  destination alpha anyway.
- **Now:** while the filter runs (it ran last frame), every scene model batch is mirrored into image 13 with the GS
  rule (colour 0, destination alpha = source alpha, on the frame's depth, over 0x80). The trail uses the same image
  then; since 2026-12-27 (issue #34) it reads a constant 0x80 instead, so both can run in one frame, and "it ran last
  frame" is an equality (a loaded save state takes the frame count back).
  - The filter's copy takes its alpha from image 13, and the reductions keep it (GS-style Cs with the source's alpha).
  - A frame with no model drawn before the filter (its first, the title's movie) keeps 1.0, which is the camera clear's
    0x7f there.

**Evidence:**
- **PCSX2 GS dump of the title** (2026-11-02 18:16) and 16 PCSX2 title snaps, against six of our title frames
  (980..1380, `200:SQUARE,600:START`). The right-hand sky column (x 560..630) is compared row by row.
  - Our glow adds about +18 per channel, the same as PCSX2's excess over our glow-off frames at the top of the sky.
  - Before, the mid sky clipped (G and B 255). Now every row is inside, or at the edge of, the PCSX2 range.
- **Boot route 12000:** end RAM a3f2c8f4395d, unchanged. 369 title frames use the mirrored alpha, and 410 movie frames
  keep 1.0.
- **ctest:** 100/100.

**The horizon crease: the frame's own clear** (same day, user: "Yes, the crease"). Ours showed a grey V-shaped crease
along the horizon (rows 270..282: about 213 grey, PCSX2 cyan 225/247/242).
- **Where it came from:** the floor (model 9a5c90's batches) is constant grey 0x80 with only vertex alpha ramping 0 ..
  0x91 .. 0xff. Its ramp blends over what lies below the sky's edge.
  - On the GS that is the frame's clear, teal 0x546432; grey over teal, doubled, is the cyan haze.
  - Ours had black there: the main frame's clear was never drawn.
- **The clear:** the frame target (the full-height composition object, 588ee0 on the title) clears the frame first each
  frame with its own packet (target +280 and two more buffers 0x510 apart). The packet holds PRIM sprite, TEST ALWAYS
  and RGBAQ = target +3e74, then 20 strips at Z 0. +3e74 is packed R G B A by 116680.
  - The colours seen: black (0x7f000000) on the route, teal on the title, near white (0x81ebf5ff) in battle.
  - `NativeFrameTarget::clearColour` reads it. `beginNativeFrame` draws it first, colour only: the presenter reads frame
    alpha 0 as "circuit 2 shows".
- **A misreading fixed:** the camera's +5a0 is its job's FOGCOL (2085a0 stores it at packet +90 for register 0x3d), not
  a clear colour. `NativeCamera::clearColour` is now `fogColour`.

**Evidence (crease):**
- Rows 240..294 of the right-hand column (means of six of our frames against 16 PCSX2 snaps) are within 6 points. The
  crease is gone.
- The movie (frame 560) and the camp menu (forest 63500) are pixel-identical to the earlier captures.
- Battle 0x18 at 63480 / 63720 is pixel-identical with and without the clear: the scene covers the frame.
- **ctest:** 100/100.

### Map changes: one asset pack per directory, not one file per asset (2026-12-03, user: "the drop when we change maps")

**Symptom.** The first visit to a map stalled. In a headless warp from the user's forest save, maps 78, 80, 296, 406,
137, 323, 96 and 368 gave 17 to 54 frames over 22 ms, totalling 0.8 to 2.3 s, with single frames up to 1.7 s. A
repeat of the same change in a new process ran smoothly (one frame of 33 to 70 ms).

**Ruled out.**
- The ISO: after reading the whole image into the file cache, new maps still stalled.
- The disc: it is an NVMe SSD. The game reads only about 260 sectors per map change.
- The profiler: the extra time was in no game function.

**Cause.** Every converted asset was its own file, read on the game thread the first time a map used it:
- `NativeModels::load`: 5,372 `.mesh` packs, 2.1 GB.
- `NativeTextures::load`: 10,231 `.tex` files, 464 MB.
- `NativeParticleDraws::material`: 2,499 `.pmat` files.

Windows real-time protection (on here) scans a file on its first open. The new `VP2S_BOZO_LOAD_TIMES=ms` diagnostic,
which also read each file a second time at once, showed:
- 122 files of map 368: 656 ms on first read, 31 ms on the second.
- A 17 KB texture: 15 ms, then 0.13 ms.
- PowerShell: opening 150 never-opened `.tex` files, with no read, took 992 ms.
- One 432 MB pack of all the textures: first open 5.4 ms; 150 random 17 KB reads, 12.7 ms in all.

After a map change, the game streams its textures in one or two a frame for about a second. Each first open made
that frame 30 to 45 ms.

**Fix.** `tools/vp2_asset_pack.py` writes `<directory>.pack`:
- Layout: "VPAK", version 1, count; per entry name, offset and size; then the bytes.
- Packs: `meshes.pack`, `vp2_textures.pack`, `particle_materials.pack`.
- The tools that write these directories pack them when they finish: `vp2_bozo_meshes.py`,
  `vp2_bozo_particle_materials.py`, `vp2_textures.py`, `vp2_bozo_texture_manifest.py`.
- A pack whose names, sizes and times still match its directory is left alone (0.2 s).
- The texture manifest tool no longer rewrites its unchanged static-palette texture, which kept the pack out of date.

`AssetPack` (`bozo/native_asset_pack.h`) opens the pack once, at start, and reads a file by name under a mutex.
Without a pack, or for a name it lacks, the loose file is read as before. The three loaders read through it, and their
parsing is unchanged.

**Evidence.**
- New maps 405 and 412 with the packs: all their asset reads took 13 and 6 ms in total. Slow frames after the state
  load: 8 frames of 23 to 66 ms (405) and one of 42 ms (412).
- Hidden window, new map 415: 60 game frames/s and 60 presents/s from t = 4 s. No asset read took 3 ms or more.
- One frame of about 60 ms remains at the moment of the change, during the black fade.
- A clean "without pack" comparison is no longer possible here: making the packs read, and so scanned, every
  loose file.
- An image prefetch of the 132 MB executable was tried and dropped: no evidence it helped.
- **Tests:** `vp2s-bozo-asset-pack` (pack read, loose fallback, damaged indexes refused) and `vp2s-asset-pack-tool`
  (layout, up-to-date skip, refresh). ctest 103/103.
- **Bench:** the 8 scene hashes are unchanged.

### The Settings page's Video and Quit tabs (2026-12-03, user: "In the settings")

The title's SETTINGS and the camp's Settings run the same page: overlay **mod017** (0x495500..0x49c280), camp mode
0xc (495580 makes the page object, class 16af50; 495760 is its state machine). The left list is the camp menu's list
widget at layout variant 6 (Game / Environment / Controls, labels 0x2c..0x2e); the right panel (class 16af60,
0x2990 bytes) builds a tab's rows from a table: 497670 (Game, table 49c020: y, label id, choices, count; choices are
column, line, id), 4973e0 (Environment), 4971e0 (Controls). Values live at panel +2938 + 4 row; 498fa0 reads them from the
game's settings, 4988b0 writes them back at each change. States: 1/2 the tab list, 3/4 the sub-list (Change / Undo /
Default, variant tab + 6), 5/6 the panel edits, 7/8 Undo's question (bank +14, message 0x38), 9/10 Default's (0x39).

With `bozo/native_settings_tabs.cpp` (on unless `VP2S_SETTINGS_TABS=0`) the list has six tabs:
- **Video** and **Graphics** are drawn by the Game page's builder with the port's tables (panel +2970 is told 1; the
  real tab is kept in port RAM 0x83000). The panel holds 12 rows and 13 choices in all (4995b0's loops), so the window's
  settings take two pages (user 2026-12-03: "allow borderless and multiple resolutions too"):
  - Video: Screen Size (Standard / Widescreen), Display (Window / Borderless / Full Screen), Resolution (up to six of the
    window's offered sizes of the picture's shape, 4:3 or 16:9, the largest that fit the monitor, the size set now always
    among them; in Borderless the monitor's size is used), Pause When Inactive?.
  - Graphics: Frame Rate (Normal / Smooth = the monitor's refresh), Anti-aliasing (4x), Texture Filtering (16x).
  - A row's table entry: y, label id, choices, count, columns (2), lines, 0; a choice: column, line, id (the
    Environment page's own rows have 3 and 4 choices on two lines). Rows are 66 high plus 28 per further line.
  - Changes go to the window at once (`bozo::app::video::post`, saved to video.ini); Undo restores the values from when
    the tab was entered, Default the engine's defaults for that tab's settings. Widescreen stays one setting with the
    game's own answer (the window's frame hook).
  - 497140 fills a switched tab's values (498fa0) before it builds its page: the page is made at that fill.
- **Quit** shows one line and, on Confirm, the game's own Yes / No question ("Quit the game?"); Yes ends the game
  (`requestStop`, as closing the window), No returns to the tab list.
- Sites (mod017, words checked in `tools/vp2_bozo_kernel.py`): 495bec (six-tab wrap), 495c84 / 495ca0 / 495ca8 /
  495cb0 (Confirm), 496028 / 496268 (Undo / Default answered), 4961d8 (Quit's No), 497154 / 497160 (tab switch),
  4976c0 (table), 4988d4 / 498fa4 (values), 499898 (panel set-up); the camp's row sites 463ba0 / 463f44 (variant 6:
  six entries) and text site 2f07dc (labels, help lines, question, rows).
- The panel's font: letters ASCII - 0x1f, '?' 0x20, and codes 1..31 the digits then `-+% !"#$&'()*,./:;<=>` (every
  code drawn in a row and read off the picture).
- The hidden test window and headless runs have no bridge: Video shows the defaults and changes nothing. A hidden
  window given its own file (`PS2X_VIDEO_CONFIG`) has the bridge and the video settings, to test them.
- Fixed 2026-12-03 (user: "The video options don't change when applied ?"): the window never had the engine's video
  settings on (`WindowOptions::videoSettings`, `video::loadAtStartup`), so posted changes were never applied, F2 >
  Video changed nothing and no video.ini was written. Each change is logged as `[vp2s:settings] Video: ...`, then
  `[video] applied ...`.

### Languages from the player's other discs: Japanese voices (2026-12-09, user: "optional disk we can add later")

The other regions' discs are optional add-ons over the USA game (`bozo/native_language.cpp`). They are found next to
the USA image (or in the user folder's `discs\`) by SYSTEM.CNF's boot file: SLES_546.45..48 French, German, Italian,
Spanish; SLPM_664.19 Japanese (the "Japan, Korea" disc: Japanese dub only, no Korean one).

- Every disc has the same 2860-file archive; the game finds a file through the table it decrypts at boot (0x11ec40:
  0x9000 bytes at sector 0x400, XOR stream seeded 0x49287491) into RAM at **0x1ca63c** (starts; sizes at +0x3000; low 24
  bits the sector / count). The European discs speak English (their voice banks equal the USA's); the Japanese disc
  differs in 141 voice banks (78 MB, `voiceBankFiles()`), each a table and SEQW items whose 'WAV ' (PS-ADPCM, 24 kHz)
  and 'LIP ' (lip sync) chunks travel together.
- Japanese voices: the disc is laid after the image (`DiscImage::addImage`, read on demand; engine 0.7.103) and the
  banks' RAM table entries point there, checked between frames (save states carry the table; entries past the image are taken as laid before and
  re-laid). Verified on event 470: the first line matches the Japanese bank's (0.62 normalised) in the recording, the
  USA line in the USA run (0.26 against 0.10).
- Menus, only with an add-on disc found: Settings gets a **Language** tab before Quit (Voices: English / Japanese); F2 >
  Languages. The choice is kept in `language.ini`, whose `disc=<image>` lines name discs anywhere (VP2S Launcher's
  Languages tab writes them, 2026-12-11). Tests: `VP2S_LANGUAGE_FOLDER=<dir>` (find discs, no ini),
  `VP2S_LANGUAGE_INI=<file>` (a language.ini of the test's own, its disc= lines included),
  `VP2S_VOICE_DISC=<image>`, `VP2S_WINDOW_SOUND_FILE=<wav>` (the hidden window's sound), `VP2S_BOZO_TRACE_DISC_ANY`.

### Japanese voices in battle (2026-12-26, issue #25)

- **Fighters' banks:** files 2138..2589 (one per fighter and situation, read whole at the file table's place and size)
  differ on the Japanese disc and are swapped in the table, as the event banks.
- **Shared banks:** 1779, 2590, 2592, 2837 and every other file from 2783 to 2829 (2821 is empty) hold many lines each.
  Their tables are members 64..91 of the battle interface's inner pack (file 1781, member 5, the chain at +80):
  {byte offset, id} pairs from +8, inverted (2592's plain), the end last. Both discs hold the same ids in the same order.
  In memory: *(*0x36d880 + 0x68) + 0x170 (2592), +174 (2837), +178 (2590), +17c (1779), +144 (a pack of the others).
- **The hook:** mod028 36e750 fills a request (+2c file, +30 bytes, +34 first sector in the file); at 36e9cc the line's
  start and size become the Japanese disc's (`sharedVoiceInstruction`). The table in memory stays the USA one.
- File 2592's 54 victory model packs (read by 4eb740) hold the same sequences on both discs: they stay the USA disc's,
  so the native models keep their identity.
- Packs and banks are encrypted with another key on each disc: comparing files byte by byte says nothing.
- **Checked:** battle 0x14 recorded in both languages; the samples of the Japanese lines found in memory are in the
  Japanese recording (0.13..0.37 normalised, seven of them) and not in the English one (under 0.07).
  `VP2S_BOZO_TRACE_LANGUAGE=1` lists the shared lines.

### The map's Controls page and BREAK MODE in progressive scan (2026-12-26, issue #25)

- **Controls on the map:** the pause owner's dark sheet (class 167170: notify 4524a0, submit 4524c0, builder 452500) is
  native (`beginPauseSheet`), its return entering its own notify, as the 4:3 letterbox's.
- **BREAK MODE:** the lens strips read the display height by the progressive flag at 0x1d5984 (it was read at 0x1e5984,
  always clear), and are laid over the whole frame in 16:9.

### Widescreen marked freed cameras (2026-12-26)

- **Seen:** battle 0xa7 in the window, 16:9, Portuguese text: "jump to 0x0" at 2a8a44 (the effect script interpreter's
  op 0), 900 frames in. The script's target pointer f27f70 had become 17f70 at the frame boundary (site 11f62c).
- **Cause:** `updateCameraShapes` (window only, so no headless sweep saw it) kept every camera ever seen and wrote
  +238 / +44a when the shape's number still matched. The camera f3fa90 was freed; its shape was still in memory.
- **Now:** a camera is touched in the update that works out its planes (207fcc / 208080), or, on a change of screen size,
  while its class pointer is the one it was seen with. tests/bozo_widescreen_main.cpp.
- **Method:** VP2S_BOZO_WATCH=<address> names the site; a fault now prints s0..s7 and the code addresses on the stack,
  and VP2S_BOZO_BOUNDARY_RAM writes the memory at a fault too.

### Languages: text from the European discs (2026-12-09, user: "the swap (of the sub AND the dub)")

- **Which files:** `tools/language_text_files.py` compares each European disc with the USA one chain by chain and keeps
  the files whose differing chains all decompress to mcps2lib text blocks (or that are raw mcps blocks): 249 French,
  244 German, 248 Italian, 247 Spanish. Only the file numbers are committed (`bozo/native_language_files.h`). Pictures
  (FIS/FAS/FPS, e.g. the "CHAPTER 1" title), MWo3 models and tables that differ are not served: they stay English.
- **Text next to other changes (user: "The main menu is not translated either"):** the boot screen (file 10: text, RMAC
  model, FIS, FAS in one chain) and the options menu text sat in files whose other chains (scripts, models) differ too.
  Those files are served as well (668 French instead of 249): each differing chain that is not text takes the USA
  chain with the same parts (part kinds, then sizes: French file 1481 orders a picture and its text differently, and
  pairing by rank laid the text where the game reads the picture: "native FIS resource has no completed decoded file
  owner"), laid in the other disc's slot (it must fit, so every offset stays the other disc's). A chain mixing text and
  other parts is rebuilt from the other disc's mcps chunks and the USA chunks of the rest (chunk next field = 16 +
  compressed bytes rounded up to 4); the other disc's RMAC cannot stay (the port's meshes are the USA ones: "missing
  semantic native mesh pack"). The list gives per file `file, n, (chain rank, USA chain rank, part mask)*n`. A rebuilt
  chain's USA parts get the USA chain's identity at publication (`languagePartChain` in `NativeAssets::finish`). Files
  where a USA chain does not fit stay English.
- **Serving them:** the files are laid in the game's table at virtual sectors from 0x800000 (`languageRead` answers the
  game's reads at the read hook, 0x12a360). Every chain identical to a USA chain is relabelled with its USA disc offset
  (`NativeAssets::relabel`), so the offline textures and models still match; 7322 of 7471 French chains keep their
  USA identity. Glyph fonts that exist only on the other disc are converted from RAM (`NativeGlyphs::convert`, checked
  identical to the offline conversion with `VP2S_BOZO_GLYPH_CHECK=1`).
- **mcps 2.01:** the European text is u16 codes (`ad 02 ...`) where USA 1.50 has bytes; the game's decoder (mod001
  0x2ed7e0) reads 15-bit codes either way (bit 0x80 joins the next byte, 0x4000 marks the 37 controls). The split between
  the system font and the event's own font moved: the glyph lookup (mod001 0x2e90b0) compares the code with 0x65; the
  2.01 fonts give it at header +0x50 (0x12d). Sites 0x2e90c0 / 0x2e90d8 (`nativeLanguageInstruction`) read it there
  (0x65 for every USA font, so the default path is unchanged).
- **System font:** file 8 is the system font: USA 95 glyphs, European 224 (the USA's 95 first, then the accented
  letters). It is read once at boot into a buffer of its size, so the text language takes effect from the next start
  (the table is laid at the first library call after the boot decrypts it).
- **Field file list:** the field overlay (mod003) holds 612 records at 0x482800 ({bytes to read, file - 1, kind, flags})
  and part pairs at 0x484e70 ({offset, bytes}, flags low byte = the record's part count, taken in order). They are USA
  layouts; the game sizes buffers and reads by them. Text that grows shifts the rest of the file: file 1195's MAP block
  ends at 0x1e8674 (USA) and 0x1e8828 (French), so the game read 0x3d1 sectors instead of 0x3d2 and stopped (main loop
  at 0x112150); then a part start (USA 0x1e8800 -> French 0x1e9000) left the scene black. `patchTextSizes` maps every
  record and part of a served file through the chain anchors (ends after the previous chain, starts before the next)
  whenever the overlay is resident (recognised by its whole USA bytes: 450 values for French).
  Since issue #30 a part's start is the sector with its own head ({0, entries, first offset, 0}, the same 16 bytes on every
  disc) and its end follows its last chain (`placeParts`): the anchors put file 213's last part (map 93, the orb of Dipan
  Castle) one sector early in Portuguese and gave 245 parts wrong byte counts. Portuguese parts: 873 of 873 now hold the
  USA bytes. A list a state brings already laid is laid again from the overlay's image.
- **Verified:** the route from boot with the French disc: chapter title name, every subtitle of the prologue with accents,
  the camp menu (Objets, Équipement, ...), field prompts (Vers la sortie, Auberge), to frame 45000. With the mixed
  files: the screen-size screen (Choisir format écran), the camp menu help line, the whole Options page (Ajuster les
  réglages du jeu, Ciblage, ...) from a French state. The port's own pages (Video, Graphics, Language, Quit) stay
  English.
- **States across languages:** a state stores the text language it was made in (vp2s section, after model sections).
  A European one stays for the session (its text, font and file sizes are in its RAM: a French state with the German
  disc chosen stopped in the camp menu, pc 2f2800); an English or older state takes the language chosen now. Its RAM
  font is then the USA one (95 glyphs): a European glyph asked of it is drawn as the plain letter (è -> e) instead of
  stopping the game (user hit "glyph 199 of 95" loading an English state with French text).
- **The port's pages** (Video, Graphics, Language, Quit) speak the text language of the run (`tr` in
  native_settings_tabs.cpp): accented letters as the European system font's glyph (Windows-1252 byte - 0x20), written
  as two bytes `(code-1)&0x7f|0x80, (code-1)>>7` (French "Réglages" holds c8 01 for é); with the USA font, plain letters.
- **After a save state** the disc image opens at its first read, so the frame hook cannot lay the files: the read hook
  lays them before answering (else the menu read zeros and the camp menu text read outside RAM at 2f1880).
- **Menus:** Settings > Language gets a **Text** row (English + the European discs found), F2 > Languages too; saved as
  `text=` in `language.ini`, shown from the next start. Tests: `VP2S_TEXT_DISC=<image>`, `VP2S_TEXT_FILES=<n,...>`.
- **Save states:** fonts converted in RAM are found again on load (`NativeGlyphs::restore`: the restored asset
  provenance names the part, the mcps header whose pixels match the key is converted again). A state made in English
  keeps the USA system font: make language test states from a boot with the text disc.
- **Battles:** battle 0x18 runs from a French state; the enemy name stays English (it is not in an mcps file: tables
  are not served yet).
- **Text pictures (2026-12-10, user: "The main menu still isn't in french !!"):** pictures that differ on the text
  disc (title menu, place cards, tutorial screens) are kept from it and converted from RAM when decoded
  (`bozo/native_fis_convert.cpp`, byte-exact with `tools/vp2_textures.py` on 122 FR + 122 DE pictures); they replace
  the USA picture of their key (`NativeTextures::addLanguagePicture`, saved in states). The title menu's words are
  pictures inside file 10's **RMAC** model: a differing RMAC is kept (with its FAS) when every mesh converts; its meshes
  become a VPN3 pack at run time (`bozo/native_mesh_convert.cpp`, byte-exact with `tools/vp2_meshes.py` +
  `tools/vp2_bozo_meshes.py` on both title models; `NativeModels::addLanguagePack`, saved in states) and its embedded
  pictures are registered (French keys 32317076:91d / 92a are new keys). The part mask's bit 15 now stands for every
  part from 15 on (file 641 has 56 parts).
- **Title feather (user: "The feather is on the word though"):** the cursor's x is a constant in the title module
  (module 2, disc file 3): USA 438 (minus 26.55 when the settings byte's bit 4 is set), European modules 376 / 394 /
  400 / 382 (minus 12.6 / 16.65 / 18 / 13.95) for fr / de / it / es, left of their wider words. Its three stores
  (0x3702a0, 0x370780, 0x370b8c; listed in `tools/vp2_bozo_kernel.py` mod002, so `tools/vp2_bozo.py --stage build`
  regenerates the module) get the text disc's x (`featherInstruction`). The European y formula (PAL height scale) is
  not taken: the rows are placed by the USA code.
- **Reordered chains:** pictures are kept only where the chain keeps its USA rank (file 1481 served whole hung the
  chapter 2 opening, frame 224314, main loop at 0x112150). A file whose chains the discs order differently and whose
  text fits the USA chain is served as the USA file with the text chain laid over (`usa_based`, mask 0xffff:
  1481 family, 29): its layout and pictures stay the USA disc's.
- **"CHAPTER 2" stays English:** the chapter card's word is picture 4e484f4a:2729 (file 61), byte-identical on the
  French disc; the French game shows it too. The subtitle under it is French text.
- **String ids (user: save screen with piled-up lines):** an mcps block's strings are an (id, offset) table at 0x80
  (offsets from header +0x28), and the game's modules (the USA ones: file 652's MWo3 is `CampStatus.ovl`, code) ask by
  id. French file 652 (save / load screen) adds 5 memory card messages after id 21, so "No.", "Chapter", "Lv", "Empty"
  and the place names showed the strings 5 before them (header "Données d'un autre jeu", messages piled on the right).
  Only tables whose ids run 1, 2, 3... are laid out again (`ids_in_order`). Sparse tables are looked up by id, and the
  discs give them alike. One case: file 89 (Villnore) has ids 1, 2, 3, 5..., the French block lacks only USA id 2893
  (a string of control codes). An earlier reading of it by rank wrongly found a missing "Lady"; the run refused that
  layout (the table was not in order), and a live Villnore run confirmed it. `tools/language_text_files.py` (`id_blocks`) pairs strings with equal bytes
  first (untranslated names, empty strings; difflib), then places one block in each stretch whose sides differ in
  count, where the strings pair best (control codes but line breaks, then length); in a stretch of one shape (labels)
  the block goes last, before the string that pairs again. The European discs share one layout, so the disc with the
  shortest stretch places it for the others with the same counts. The header lists
  per text block the other disc's count and its blocks; `renumberLanguageText` lays the decoded id table out again in
  place at publication (USA ids in order, a missing one takes the next string, extra ones last), when the table area
  has room; a table not in disc order (restored from a state) is left alone. A block with no room stays English:
  file 31 (staff roll, 224 USA names more).
- **Battle text (enemy, skill and item names):** battles read file 1780 (the battle core) and 1781 (the battle
  interface) in one read from 1780's first sector. 1781 is an encrypted `p@Ck` (tools/vp2_archives.py) whose key
  differs per disc. Member 0 is the game's code and data built for each executable, and member 5 is a clear pack
  whose first chain holds a clear pack of 116 members; its member 54 is the text block.
  - **Spanning reads:** `languageRead` served only the file holding a read's first sector, so the 1781 part of that
    read came back as zeros. It now serves the rest from the next files. The served files lie in file order, and
    1780 is laid as the USA file (triple 0xffff) so the span stays whole.
  - **Why mixed:** the whole French 1781 jumped to garbage (frame 3878, its member 0 is the European build's code).
    A copy with the French member 5 stopped on native assets of the inner pack keyed by offset (meshes, particle
    materials), which the larger French text block moves.
  - **What is served:** `mixPack` builds the USA pack, re-encrypted under the USA key and header. Member 5 is the
    USA's, but its inner pack is rebuilt: the USA inner pack, with the French text block appended at its end, the
    table entry pointing there, and the French pictures of equal size laid in place. The USA block's place is zeroed.
  - **Size limit:** the battle's heap takes about 0x188000 bytes for the two files (USA 1781 rounded up). A chain of
    literals (1219 sectors) read past RAM, and a greedy compressor (793..804 sectors) overran the heap (allocator
    0x118320). `literalChain` is now an optimal-parse compressor in the game's SLZ type 2 format (copies, short and
    long runs, chosen by bit cost): 780 sectors with the French text, under the USA 783. Every built chain is decoded
    back before use; a mismatch keeps English.
  - **Pictures:** only the pictures taken from the other disc are converted from RAM (`languageMixedPicture`, keyed by
    FIS tag and index). Converting every picture in the chain garbled the battle's target marker.
  - **Identity:** the rebuilt chains keep their USA identity (`rebuilt`, all parts). The USA meshes and particle
    materials hold (`languageMixedChain`). French battle 0x18 shows "Rhino balistique" with the USA marker.
  - **Ids:** this block's ids are sparse (19..14052) and looked up by id. Every id the USA code asks exists on every
    European disc. The ids only one disc has (USA 10013..10064, French 9861..9975) are the block's own glyph strings,
    which its strings call, so the block is not laid out again (`ids_in_order`).
  - **Other packs:** none of the other packs whose members differ between discs holds text (scanned: voice
    sequences).
- **Japanese text (SLPM_664.19, mcps 1.49a):** same block header (split 0x65), each block with its own glyphs;
  strings use a varint (glyphs from 0x80 take two bytes, `81 01`; controls three, `99 80 29`), which the USA code
  reads. 478 files; the menus read データ / セーブ / ロード / ページ. Three rules came with it:
  - **System font:** the Japanese file 8 block is a font alone (13 glyphs, no strings), while the USA code draws
    numbers and names with the USA one's 95 ASCII glyphs (it stopped: "glyph 51 of 13"). `is_text`: a block
    without strings counts only with at least 95 glyphs (the European one, 224 with accents, stays theirs).
  - **Ids by id:** blocks whose ids do not run 1, 2, 3... are looked up by id. A USA id with text missing from the
    other disc keeps the file English (`id_texts`, `has_text`): the staff roll (file 31, 152..228 names fewer on
    every disc), Japanese 89 (10 labels). About 200 Japanese files stay English this way (the save screen's
    lines among them).
  - **The executable's checksums:** a map file ends, after its last chain, with a header (u16 count at +6) and
    (CRC-32, length) records of the code from 0x100000 (lengths 0x12bfb0, 0x123b40). A map script checks them
    (field module 0x422b50, CRC polynomial 0x04C11DB7); a mismatch arms a countdown (0x423940: random + 300
    frames) and the code then spins at 0x384010 or 0x3d9388. Japanese Villnore froze at frame 8372 this way:
    files 24 and 25 were served on the Japanese layout with the Japanese executable's records. `buildText`
    lays the USA records over the other disc's (files 24, 25, 868, 869, 1480, 1481; the European lists serve
    them on the USA layout, so their records were already the USA's). Bisected with `VP2S_TEXT_SKIP=<n,...>`
    (tests: those files stay the USA ones).
- **Voice bank headers after a state load (user 2026-12-10: a state made in English, loaded mid-cutscene with
  Japanese voices, had no voice):** a bank starts with its line count and (u16 sector offset, u16 sectors) per
  line. The game keeps that header in RAM while an event plays and reads each line at the table's start plus that
  offset. With the table repointed to the Japanese bank under the USA header, the reads landed in the wrong sectors
  (traced: the same 0x18/0x1f counts at the Japanese start). When `applyLanguages` moves a bank's entry, every RAM
  copy of another language's header of that bank (the USA one, or a found disc's; whole header matched, same count)
  takes the header of the voices laid now (`replaceVoiceHeaders`). A line already requested when the state was
  saved still plays in the state's language. The headers are read when the voices are laid (boot), from the USA disc
  and the voice disc only: reading every found disc's at the first move stalled the line 234..466 ms (user: the
  sound "jumpy" after a state load; 82 underruns in two seconds).
- **Accents under the USA system font (user 2026-12-10, camp menu "Donnes", "quipement" from a state made in
  English):** the system font in RAM is the one read at boot, and a state made in English keeps the USA one (95
  glyphs). The game takes a glyph's width from that font's table (mod001 0x2e9120), so the European glyphs past
  95 drew with no width. `fitTextToSystemFont`: a European block (split 0x12d) laid while the USA system font is in
  RAM (found by its header: split 1, no strings, 95 glyphs) has each two-byte system glyph code (code | 0x80, 1)
  rewritten as the plain letter's code on two bytes ((code | 0x80, 0), the same varint value), so no string moves:
  "Donnees", "Equipement". A fresh start in French has the accents.
- **Text longer than its place (2026-12-31):** a text chain that does not fit the USA chain it is laid over is packed
  tighter (`packInto`); if that is not enough, its first part only is laid at the full unpacked size, and
  `layLanguageText` puts the whole part in memory as soon as the game has decoded it. German files 24 and 25 (422 bytes
  over), Spanish (9 over), and 91 / 1275 / 1283 / 1299 on every European disc (1299 = the opening of chapter 4). The unpacked
  text may take half as much memory again as the USA one; the Japanese save screen would take 6 times and stays English.
- **Japanese battles** stopped while loading: file 1781 took 882 sectors for the USA's 783 and broke the heap. It is now laid
  the same way at the USA size.
- **Uncompressed fonts:** the Japanese disc has some event fonts uncompressed (maps 500, 504, 518): `NativeGlyphs::font`
  takes them by their place on the disc.
- **Checked:** new games in five languages, 106 story maps in German and Spanish, eight battles. Not reached: files 869, 1275.
- **Files added to a list later go last** (`kLaterFiles`, 2026-12-31): the served files lie one after the other, and a save
  state holds the places its files were read from. The files added on 2026-12-31 first moved the later ones: a French state of
  the released version stopped at the next map load. Check a new list with states of the released version:
  `VP2S_BOZO_TRACE_LANGUAGE=1` prints each table entry that moves, which must be the added files only.
- **Not done:** the Japanese blocks that stay English; other places holding USA file layouts if any appear.

### Languages: fan translations built on the USA disc (2026-12-16, issue #6, user: "Yes, build it")

- **What:** a translated image made by a fan tool from the player's own USA disc (the one tested: trulio2's
  Valkyrie-Profile-2-Tools, GPL-3, pt-BR; never vendored, run only in scratch). Its SYSTEM.CNF still boots
  SLUS_214.52, so it is found by a list file instead: `<user>/languages/<code>.txt` (code=, name=, image=, size=,
  files=, ids=, battle=, battle_code=), written by `tools/language_text_files.py USA IMAGE --list FILE` (file numbers,
  addresses and instruction words only, nothing of the disc's content). `vp2s_build.py --translation IMAGE --list-out
  FILE` runs it with the build's SLE key; VP2S Launcher's Languages tab does that when "Add a disc image" is given an
  image that boots the USA executable and is not the game disc (a few minutes), then lists the language as a text
  choice. The game (`loadFanTranslations`, `bozo/native_language.cpp`) reads the lists at start; a list whose image
  is gone or changed size is skipped with a log line.
- **Files:** the same text layer as the European discs (659 files for pt-BR). In list mode a changed non-text part is
  also kept from the translation when its size is unchanged (the chapter files' area names), except map records
  (MWo3: they carry a check of the executable the fan build changed) and module packs (code). Files 3 and 22 (module
  packs: the fan build's anti-cheat removal and its title/menu glyph code) stay USA.
- **Decompression:** the fan compressor's type 1 and type 3 streams lack the end mark; `tools/slz.py` stops both at
  the header's size (the game's own streams decode the same).
- **Battle core module (1781 member 0):** its code stays the USA disc's (our compiled code). `battle=` lists the data
  runs it changes (the target label "Alvo", status labels and their pointers), laid into RAM where the USA bytes still
  stand after each load (`patchBattleModule`). `battle_code=` lists every changed instruction word; the ones the labels
  need run natively at 26 sites (`tools/vp2_bozo_kernel.py FAN_LABEL_SITES`, `fanInstruction`): the label's x and
  length (386a34, 3878c0), the label renderer 4c8fb0's glyph texture (the fan font draws each glyph as its own texture:
  TBP from the glyph's cell, UV 8,8; 4c93f8..4c9428 and the TEX0 words 4c9ab8/4c9c00/4c9d94), the letter class mask
  (4ca5dc) and two label places (4db070.., 4dc37c..). Only lui/ori/andi/addiu/sll/srl/addu/or/lw/sw/nop are run; the
  remaining changed words are the fan build's anti-cheat branches, which the USA code does not need.
- **Tests:** `VP2S_LANGUAGE_LISTS=<dir>` (lists from a test folder) with `VP2S_LANGUAGE_INI`. A state made in English
  keeps the USA file table (decrypted at boot), so check battles from a state booted in the translation: route to
  63351 in pt-BR, then on to the tutorial question at 68000 (st2/f68000.state in scratch), DOWN + CROSS: the first
  battle shows "Esqueleto", ALVO, VAZIO, "Desmaio" (its letters animate in).

### The camp menu's Cheats entry (2026-11-30, user: "Real game entry")

The cheats now have an entry in the game's own camp menu, below Data. It opens a Cheats list in the menu's own list
widget. Rows: **Health On/Off**, **Foes 1 HP/Off**, **EXP x1/x2/x3/x5/x10/x100/x1000** and **Money Max**, each with its own help
line. It is on in the window (F2 > Cheats can switch it off) and off in headless runs unless `VP2S_CHEAT_MENU=1`.
`bozo/native_camp_cheats.cpp`.

**How the camp menu is built** (mod003):
- **The camp object** (job; states in 461050 by mode +d0: 1 build, 3 main list 461390, 4 page overlay load, 5..13
  the page overlays' own modes) holds:
  - the cursor +bc (1-based), the entry count +c0;
  - a byte map +c4 from cursor to action, and the current action +c8.
- **Set-up 463484:**
  - with story flag 0x98 (Sealstones): 9 entries, map 48db38 [1..9];
  - without it: 8 entries, map 48db48 [1,2,3,4,6,7,8,9].
- **Actions:** 1 Items .. 9 Data. Confirm jumps through 48db90; 0 or above 9 lands on 4618d8, the buzzer (+e0 = 3;
  +e0 is the sound: 0 move, 1 confirm, 2 cancel).
  - The help line is message 0x33 + action.
  - A page action switches the same list to a sub-list (menu +2088 variant, +207c, +2090 = 4) and sets the camp's next
    mode.
- **The menu object** (camp +60, 0x20b0 bytes, vtable 167730) holds a fixed array of **nine** entries (0x310 bytes,
  ctor 462c30) at +4e0.
  - The layout table 48dc70 has one 16-byte row per variant: title id, list height (25 × count − 10), count, first
    label id.
  - Variants: 0 main with Sealstones (9), 1 main without (8), 2 Items tabs, 3 Sealstones, 4 Party, 5 Status,
    6 Settings, 7..9 Change/Undo/Default, 10 Data.
  - 463b00 and 463ec0 (the switch animation) read the row of +2088.
- **Text elements:** +110 bank, +114 id, +fc string. 2f0730 resolves them through 2f1880 and stores the string at
  **2f07dc**. Setting +119 and +3c makes an element read its string again.
- **Message encoding:** byte − 0x1f; space 0x0e; '.' 0x19; digits are the font's own codes 0x01..0x0a (the font
  record's +34 base). The camp messages are disc file 008af3c010 (mcps).

**The native part** (sites in mod003 unless noted; port data in guest RAM at 0x82000, below the game's image, so save
states keep it):
- **4634c8** (the early-game set-up's map store): the port's map [1,2,3,4,6,7,8,9,10] and count 9. A per-frame pass
  sets layout row 1 to 9 entries, height 215. The switch off restores 8 / 190, and nothing else is written.
- **2f07dc** (mod001): the ninth entry's label ("Cheats"), the title and the rows of variant 11, and the help lines,
  each recognised by its element's place in the menu object, the bank and the id.
  - The game's own ids stay in the elements as placeholders: label 0x1b, title 9, rows 0x25.., help 0x3d / 0x3e.
  - The help id alternates between the two so that the help object reads it again.
- **4618d8** (the buzzer) for action 10:
  - the list switches to variant 11 and the camp to mode 0x20, past the game's table of 14;
  - the confirm sound plays.
- **463ba0 / 463f44:** variant 11's layout row is the port's (5 rows from id 0x25, height 115; the fifth, Einherjar,
  added 2026-12-02), and variant 12's (the Einherjar list: 9 rows, height 215).
- **4610d4** (the mode dispatch) in mode 0x20 runs the list as the main list reads the pad:
  - +124 repeat: 0x10 up, 0x40 down;
  - +122 pressed against the configured confirm / cancel buttons;
  - the cursor goes into the list's highlight (+208c, +2090 = 3) and the feather (camp +4c, at 463aa0's place).
  - Cancel switches back to variant +b8 and mode −3, whose first state re-enters the main list on Cheats.

**Not done:**
- **The money shown** in the camp's bottom bar is read when the menu opens, so Money Max shows on the next opening.
- **Item giving** stays in F2 > Cheats (a 751-item search does not fit a nine-row list).

**With Sealstones unlocked** (user: "Yes, cover it") all nine slots are used, and a tenth would need the fields after
the array moved. Instead the main list scrolls by one entry, through the camp's own action map:
- **4634d0** (both set-up paths joined): with map 48db38 and nine entries, the camp gets the port's copy at 0x82200
  ([1..9]; 0x82210 holds the scroll).
- **461540** (`sw s0, 0xbc(s1)`, after the game's wrap):
  - down from Data (9 → 1) scrolls instead: the map names actions 2..10 and the cursor stays on slot 9, Cheats;
  - up from Items (1 → 9) scrolls back, or scrolls when already back;
  - the store, the highlight, the feather and +c8 = map[s0 − 1] (461570, the map's only reader) then follow s0;
  - the nine labels are refreshed.
- **2f07d0** (mod001, before 2f1880): a scrolled list's slot k reads label 0xa + k + 1. Slot 9 (id 0x13) becomes
  "Cheats" at 2f07dc.
- Data opens its own page from the scrolled list (slot 8, action 9), so the actions follow the map.

**Evidence:**
- **Sealstones:** the same state with story flag 0x2098 set (`VP2S_BOZO_DEBUG_POKE=687b14:1800000@63360-63360`).
  - UP shows Equip .. Data, Cheats with Cheats selected, and CROSS opens the Cheats list.
  - CIRCLE, then DOWN wraps to Items unscrolled.
  - UP UP CROSS opens Data (Save / Load).
- **Forest state 63350**, SELECT at 63400, then UP (wraps to Cheats):
  - the ninth entry and its help line;
  - CROSS opens the list; Health toggles On; DOWN DOWN, CROSS CROSS: EXP x3 with its help;
  - Money Max sets 99999999 in RAM, shown on the next opening;
  - CIRCLE returns to the main list on Cheats.
- **`vp2s-bozo-camp-cheats`:**
  - the switch off writes nothing;
  - the set-up, label, help, list switch, variant row, moves, toggles, cancel and EXP cycle;
  - the Sealstones scroll (down from Data, inner moves, up from Items, labels k + 1, slot 9 Cheats);
  - refusals: another map, another bank, another action.

### Einherjar: how they join, the spot test, and the Cheats list's Einherjar page (2026-12-02)

User: "can you check that we can unlock them all?", then "this could be used as a cheat", then "Couldn't this be a
list instead?".

**How the game adds a character.**
- Story characters (ids 1..11) rejoin with script op 0x67 (id, flag); handler 3b5290 finds the record by id.
- Einherjar (ids 30..69) join through script op **0x6c sub-op 17**. 3c48d0 dispatches op 0x6c's first word through the
  29-entry table at 0x48e070; sub-op 17 is 3c1f00. It reads the interpreter's var0 (+428) as the mode and var1 (+42c)
  as the value:
  - mode 0: a weighted pick from group var1. Groups are 15-byte rows at [0x482808] (0x487490) with up to seven
    (id − 30, weight) pairs. The pick joins (3b5d50, at 3c1d20's level) and marks the group's bit.
  - mode 1: joins id var1 + 30 directly (the story's Mithra, id 60).
  - mode 2: reads the group's bit into +424.
- **The roster** is save block id 2 (table 1d3690): 36 records of 0x140 bytes. A record's id is
  (lh +0 ^ 0x3f97) ^ ((+1c & 0x7fff) ^ 0x3b9a); id 0 is an empty slot.
- **Names:** the camp bank 008af3c010, message id + 0x43 (0x61 Lwyn .. 0x88 Woltar); '-' is byte 0x0b.

**The 20 spots.** Each group has one crystal (models 30027..30030) placed with op 0x09 in a dungeon script that sets
var 0x10bf to the group and runs mode 0 after a Yes / No choice. Groups and maps: 0 172, 1 70, 2 103, 3 143, 4 269,
5 286, 6 123, 7 461, 8 114, 9 167, 10 73, 11 449, 12 146, 13 156, 14 128, 15 108, 16 467, 17 113, 18 276, 19 81.
- Without Silmeria the crystal answers "Materialization is impossible without Silmeria" (chapter 5 on).
- Group 19 is Mithra alone; her crystal is hidden by flag 0x20b3 once the story has her join.
- **Test** (chapter 3 state, each crystal approached from four sides, Yes taken): all 19 available spots join an
  einherjar of their group natively. Map 286 needed module 32 and particle class 176b10 (d6cb4fa). The picks seen
  cover 33 of the 40; the other 7 were joined through the cheat below.

**The Cheats list's Einherjar page.** Its fifth row, **Einherjar**, opens a page (layout variant 12 with no list
rows, camp mode 0x21) where the four party cards show the einherjar, four at a time (user: "Why is there a double
list? Can't we just have the portrait one?" — the first version also kept a nine-row name list on the left):
- Up / Down move the feather over the cards (feather at 205, 126 + 82 per card, measured on screen). Past the fourth
  or the first the cards scroll by one; from the last einherjar Down wraps to the first, and back.
- The help line names the highlighted one: "Confirm: Name joins.", "Name joins on the field." once queued, "Name is in
  the party." once joined.
- Confirm queues the game's own join: `--join ID[,ID...]` does the same in headless runs.
  - At the next fetch of the **map** interpreter (field manager +28), the runner injects the words
    var0 = 1, var1 = id − 30, `6c 17`, then var0 / var1 restored to the script's values, then the battle launcher's
    resume tag (bozo/native_warp.cpp).
  - So a join chosen in the camp menu runs when the field steps again, as the game's own handler: the record, level
    and stats are the game's.
  - One join at a time: the next waits until the interpreter has resumed its own script.
- A queued or joined einherjar buzzes on Confirm.
- Cancel returns to the Cheats list on its fifth row.
- **The party cards show the einherjar** (user: "a list instead of the current party … with the name and the character
  profile … scrollable"). The four cards (class 167380, camp +64..+70) normally come from mod003 45edd0(card, record,
  slot), which needs a roster record. An einherjar not yet joined has none, so the page writes the fields 45edd0 would
  for its id:
  - the portrait (child +37c: id +458, flags +460, redraw +3b9) and the id element (child +464: +538, redraw +4a1);
  - the name (child +9ac: bank +abc, message id + 0x43 at +ac0, redraw +9e8 / +ac5, shown +9e9);
  - hidden: what needs a record (the slot button, level, HP, EXP, statuses and bars).

  The cards' own code loads and draws the portraits (all 40 load). Every field touched is kept first (port RAM 0x82500 +
  0x80 per card, 0x82700 = 1 while the page holds the cards) and written back on Cancel, with the redraw flags set, so
  the party's names, portraits and stats come back.
- Port data: layout row 0x82280, cursor 0x82290, scroll 0x82294, title 0x822a0, rows 0x822c0 + 0x40 × row.
- **The list help** moved to its own 0x40-byte slot (0x82240). At 0x82090 it had 0x20 bytes, and longer lines ran into
  row 0's text.
- **Help lines stay short.** A 44-character line crashed the game when the list switched back (a garbage pointer freed
  at 118230), so the help lines stay at the length of the game's own.

**Evidence:**
- `--join 31,39,54,59,44,43,68` from the map 70 state: all seven in the roster, the map script resumed at its own pc
  each time.
- In the game (map 70 state, `VP2S_CHEAT_MENU=1`): menu, Cheats, Einherjar; twelve downs (scrolled), Confirm on Guilm,
  down, Confirm on Roland ("Guilm joins", "Roland joins"); out to the field, both in the roster.
- `vp2s-bozo-camp-cheats`: the row, the list opening, variant 12's row, names, scrolling, wrapping, Confirm, the queued
  buzzer, "joined", Cancel and the injected words.

### Cheats: items and EXP; the camp menu's Items page runs native (2026-11-23)

**The inventory.** `[35ec18]` points at one u32 per item id: `(1 << 24) | (count << 16) | id`. It is not encoded and
has no checksum. Empty slots hold just the id.
- **Item table:** `[35ec08]`, 0x38 bytes per item; +30 is the stack limit (99 for most items), +00 the price.
- **Ids:** 0x2ef (751) of them.

**Item names** come from your own disc. `tools/vp2_item_names.py` (run by `tools/vp2_bozo.py`) finds the list
"Long Sword", "Rapier", … in the mcps message files and writes `build_usa/bozo/item_names.txt`, a game-data file that
is never committed.
- **Format:** NUL-separated, in id order.
- **Encoding:** byte + 0x1f; 0x0b '-', 0x0e ' ', 0x0f/0x14 apostrophe, 0x10 '"'.
- **Check:** id 0xe7 must read "Union Plume".

**Cheats added** (`bozo/native_cheats.cpp`; F2 > Cheats):
- **Item search and give:**
  - a search box over the names, a list showing "name ×count", an amount, and Give / Remove;
  - the count is clamped to the item's own stack limit.
- **EXP multiplier ×1..×10:** a rise of a persistent record's EXP (+04 `^ 6cdf397e`) is multiplied, with +04 and the
  flags checksum +14 rewritten.
  - **Replaced 2026-12-08** (user: x10 put the party's EXP "in the negative"). The rise was multiplied after the battle
    results had already settled the level (level byte +12e `^ b9`, check +34), so the menu's next = threshold(level + 1)
    − EXP (card 45edd0) went below 0. Seen headless: bt6 victory, x1 5562 EXP level 3, x10 55620 EXP still level 3.
  - The grant is mod028 3d0030: gain + decoded EXP at 3d0590 (party) and 3d0754 (gain from SP+e0), capped at
    999 999 999, then the level-up check 2f6180, then a 0x140 copy of the working record (87c140) into the persistent
    one (from 4310a0). Nothing is rewritten between frames any more.
  - **Moved to the battle's total 2026-12-08** (user: "the exp cheat doesn't work"). Multiplied at the two grants, the
    levels followed (x10: 1460 → 14600 each, "LV 2 up") but the results screen still showed the battle's own "Total
    Experience" (5843). 3d0030 reads that total from the results object (+42c `^` +28) and divides it by the party
    count; mod028 writes it at 3d4138 after clamping it (3d4118..3d4130, at most 0x75584b − 0x2e76b) and before the
    checksum over +428/+42c. The native site `nativeExpTotalInstruction` at 3d4134 (`xor v0, a0, a2`) multiplies a0:
    the screen shows 58430, each character gets 14607. Log line `[vp2s:cheats] EXP xN on the battle's total`;
    `VP2S_CHEAT_EXP_TRACE=1` also logs totals left alone.
- **Test switches:** `VP2S_CHEAT_GIVE=id:count` and `VP2S_CHEAT_EXP=n`.

### Code checks after a victory (2026-12-08, user: "fps drops")

- **Seen:** from the user's state (cave, frame 54640, `--battle 0x18`), the two frames after the victory took 74 and
  112 ms headless (87 and 110 ms in the window; one picture held 217 ms). The profile (VP2S_BOZO_PROFILE 59809..59814):
  guest 431b78 (62 of 133 samples) and 3ad580 (34): bit-at-a-time CRC-32 loops.
- **The loops:** mod028 has three, all MSB-first CRC-32, `state ^= byte << 24` then 8 shifts with the polynomial,
  starting at -1, the result inverted; a SignalSema + WaitSema yield every 0x12001 bytes. 3ad560: the main code
  (1 228 720 bytes from 1e7e40), one of three polynomials from a table at random, expected word s7 + s1 + 10, a mismatch
  sets bit 1 of a flag byte. 4319a0 (60 224 bytes from 35ed00, header +18) and 431b58 (mod028 itself, 1 726 784 bytes
  from 36d980, header +14), polynomial at SP+b0 / SP+a0.
- **Native:** `bozo/native_code_check.cpp` at each loop's head takes the bytes up to the next yield but one with a
  table and leaves the registers as the loop would; the loop does that byte, its yield and its end test as compiled.
  `VP2S_CODE_CHECK_TRACE=1` logs each check's CRC against the expected word: all three match. The two frames are gone
  (no frame over 30 ms after the battle). The end-of-run RAM is not the old build's: the check now ends in far fewer
  guest cycles, so the other threads run at other points (the new build is identical to itself run to run; party EXP
  and levels identical). Test: tests/bozo_code_check_main.cpp against the bit-at-a-time loop, with the same yields.

**The camp menu's Items page**, needed to see the items in game (SELECT, then CROSS on Items). Four gaps, each found by running it:
- **Empty methods after another function's return.** mod001 30c230 is a `jr ra` right after the previous function's
  delay slot, not after zero padding. `empty_stub_entries` now takes both.
- **Overlays mod014–mod025 at 0x495500** (the camp menu's pages; mod020 is `CampItem.ovl`) are now generated.
- **Calls into the overlay slot.** mod003 calls fixed addresses in whatever overlay sits at 0x495500 (461138 calls
  496110, which mod020's export omits).
  - `slot_call_entries` gives each overlay the common images' call targets that are a clean function start in it:
    16-byte aligned, after zero padding or a `jr ra` pair, and not inside a listed function.
  - A target meant for another overlay lands mid-code and is not taken.
- **Window scroll bar.** 2e9640 calls 2e9720 for +f3/+f4; 2e9720 draws only for +f3.
  - **Parts:** a track (2e9b90, a translucent black sprite), then a thumb and two end caps (2e9920: a 54768a sprite
    under afbbc4/363840 bevel line strips).
  - **The port:** their arithmetic from the element, the rectangle and the display record `[35e170]`. The lines
    become one-pixel strips in the window's background list, so the save-state layout is unchanged.
- **Two-sprite element 15ac60** (the page's item icons):
  - build 310480 draws sprites +50 and +b8 (each if +66 is set) and returns from the writer to 310548;
  - it is marked built at 310584; the destructor is 3102f0;
  - each sprite has its own one-part DTT and a menu page.

**Evidence:**
- **Items page:** `VP2S_CHEAT_GIVE=0xe7:50`, Lost Forest state 63350, pad `63400:SELECT/6,63520:CROSS/6`.
  - It renders Warrior's Arcanum 4, Dwarf Tincture 1 and **Union Plume 50**, with icons and quantities.
  - It runs to 63640 with no boundary.
- **The gift persists:** in RAM over 650 frames.
- **Unit checks:** `vp2s-bozo-cheats` covers health, money, items (give, remove, the stack limit) and EXP, all under the
  game's checksums, and that nothing is written with every cheat off.
- **End RAM unchanged:** battle 64100 54ed654e0383, forest walk 64000 912f01332dbe, game over 75100 f6dd9f75de4b,
  boot route 12000 a3f2c8f4395d.
- **ctest:** 96/96 pass.

**Not done yet:**
- **EXP in a real victory:** the multiplier is checked only on synthetic records, since the victory flow is not ported.
- **In-game menu entries for the cheats:** not started.

### Cheats (F2 > Cheats), and how VP2's anti-cheat guards the party (2026-11-23)

**The anti-cheat.** The game stores protected values XOR'd with fixed keys, each under a checksum. A mismatch is
treated as tampering: the code that reads the value marks the character fallen (flag 0x20), shows 0, or returns
the 0x120 sentinel.
- The checks are inlined in dozens of places (54 copies of the HP code in mod028 alone), not in one function.
- So the cheats write values the way the game does, checksums included, rather than patching every check.

**Party records.**
- **Where:** persistent records at `[1d3694] + i*0x140` (`1d3688` is the game-data manager); battle copies at
  `[*1d366c + cbcc]`, 4 slots, -1 outside battle.
- **Encoded fields:**
  - +08 base max HP `^ 358ff46b`, +0c max HP `^ 7db9fc97`, +10 HP `^ 1c6f7603`;
  - +62 flags `^ a9c3`; +5a kind `^ 65` (party 1, enemy 2); +12e level `^ b9`.
- **Checksums:**
  - +18 = +1c ^ ((+10 + 0x1d9) ^ (+08 + +0c)), the HP setter mod028 3b6040;
  - +14 = +1c ^ (+04 ^ (+62 + +30)), the flags setters 3a1f00 / 3b62a0;
  - +34 = +30 ^ (+12e ^ (+60 + +1c)), the level.
- **Check:** verified on both party records at frames 66000 and 67900.

**Money.** OTH is at +6c of the general record `[1d3690]` (0x130 bytes), `^ 37ce67a3`, at most 99 999 999. Its hash at +18 is
seeded with +04 over bytes +24..+d5: h = (byte << 8) + ((h * 0x343fd + 0x269ec3) >> 1) (mod003 3d7a40). Verified on
three dumps.

**Cheats** (`bozo/native_cheats.cpp`; applied between frames on the game's thread; window build, F2 > Cheats):
- **Infinite health:** each live party member in battle goes back to max HP, with the +18 checksum rewritten.
  Fallen members are not revived.
- **Set money.**
- **Test switches:** `VP2S_CHEAT_INFINITE_HEALTH=1` and `VP2S_CHEAT_MONEY=<n>`.

**Evidence** (attack5 from the 74000 state):
- **Cheats off:** end RAM identical to before (f6dd9f75de4b).
- **Keep my cheats** (issue #9): `cheats.ini` in the user folder holds the switches and the EXP multiplier, written when one
  changes; off by default. Hidden windows use none (`VP2S_CHEATS_INI=<file>` names one).
- **Infinite health:** Alicia holds 100/100 with a valid checksum to 75400, where without it she falls at about 75000.
  The battle goes on past the game-over boundary.
- **Money:** 123 456 with a valid hash.
- 95/95 unit checks pass.

**Not done yet.**
- **EXP multiplier:** it needs the victory flow, which the port does not reach yet.
- **Item spawning:** the inventory is not located yet.
- **In-game menu entries:** not started.

### Speed: battles at 60 frames a second (2026-11-23)

There are about 100 000 native site calls per battle frame. Each one paid about 1 900 cycles walking handler chains
(the top-level chain, then the math cascade's ~120 sub-handlers). Real work was a small share. The changes:
- **Fast path per site.** Keyed by (address, instruction word), so another overlay's code at the address is another
  site. It is held in a lazily made page table. A site goes straight to the handler that claimed it, and a math
  site straight to the math sub-handler that did (`CLAIM` in `nativeMathInstruction` records it).
  - A handler that later declines a site it claimed ends the run with a message.
- **72 inline blocks of the math cascade** became named sub-handlers, same order and code. The retired-word no-op
  lists (215298.., 2371e8.., 239cfc..) are among them.
- **Conditional handlers.** Only 11 handlers decide on more than the site and its word. ScreenRect, ScreenZoom,
  ColumnCapture, BattleSprite and StateSetup depend on state; ProceduralDraw observes 247ec0 and passes it on;
  UiWindow, UiSprite, SprWriter, BattleImage and BattleTextureSet read words elsewhere.
  - Each now checks its own site predicate first (`native_conditional_sites.cpp`).
  - A cached site is first offered only to the conditional handlers before its owner whose predicate accepts it.
- **`vp2s::nativeCast`.** `dynamic_cast` is cached per dynamic type (the vtable pointer), with the same results.
  The 201 per-call owner casts were 14% of the attack turn.
- **Model draw.** Per-mesh scratch vectors are kept between draws, and batch vertices are reserved: no heap
  allocation per mesh.
- **Profiler:** samples outside the executable are now listed by module. `VP2S_BOZO_SITE_COUNTS=<file>` gives calls
  per site.
- **Checks.** End-of-run EE RAM is identical with and without the cache, and with `VP2S_BOZO_SITE_VERIFY=1` (every
  site through the whole chains, claimant checked). Runs checked:
  - battle 750 frames;
  - forest walk;
  - boot route 12000 frames (now 136 s, was 824 s);
  - the game-over stretch 74000..75100.
  - 95/95 unit checks pass.
- **Result** (window, hidden, frame cap 60): the battle's attack turn (63351..67500) holds 59.5..60 in every
  2-second slice, and its sound keeps real time (70.4 s over 69.3 s). Uncapped it averages 92, worst slice 76.
  The forest field runs at 168 uncapped.

### Battle: the second particle emitter class, prepare 295f20 and step 295580 (2026-11-23)

The party's fall (frame 75120) uses an emitter of another class (vtables `1563f0` / `156500`). Its +c prepare
`295f20` and its +18 step `295580` are the general emitter's formulas without end conditions, offset or jitter:
- **Prepare.** It loads gravity from `[+f0]+10` (or 0), the drift (+c0), push 0, dt, 0 and the 255 clamp, in vf9,
  vf13, vf10, vf5, vf30 and vf29.
- **Step.** Particles are 0xb0 bytes. It loads p, v, A, acc, C, rate and change, then the parent push (sp+1a0) and
  the curve rows. The main step, output and collision come next, then the stores of each +d0 kind:
  - kind 2 adds |A|^2 to sp+180;
  - kind 5 adds rows * P to sp+170. Its row loads leave gravity = row 1 and push = row 2 for the particles after it,
    as in the game.
- **Trails.** The general emitter's three trail kinds, word for word. vf8 is reloaded per particle here, so there
  is no drift carry-over.
- **Native:** `nativeSimpleEmitter` covers 163 sites, word-checked, with strict order and the particle box.
- **Test:** `vp2s-bozo-particles-check` runs 360 particles (540 trail points) against the VU0 reference. They cover
  every store kind, push, curves, collision and the three trail kinds, plus order, record and word rejections.
- **Evidence:** the run passes both methods and reaches frame 75160. The next boundary is a battle sprite flush with
  no build (object 877ab0, site 42d4f0).

### Battle game-over object: row normalise, affine rows, spaced normalise (2026-11-23)

Three more VU0 forms in mod001, met at frame 75120 while the party falls:
- **Row normalise in place (5 copies: 224360, 224920, 224f18, 225168, 2254e0).** Each row of the 3x3 at a0 is scaled
  by RSQRT of its own squared length, and w is kept.
  - The sums follow the code's accumulator order: (x+y)+z for rows 0 and 1, (z+y)+x for row 2.
  - The 25 words are contiguous, so the rows are made at the first store. `nativeRowNormalise`.
- **`rows4one` macro idiom (2234f8, 2249bc).** `rows4` with MADDw taking vf0.w (1), not the point's w.
- **Spaced normalise (224a90..224b08).** obj+240 is normalised to obj+250. Ten CPU words that do not touch it stand
  between the load and the squares (more than the idioms allow), so the load is held per call frame.
  `nativeSpacedNormalise`.
- **Tests:** `vp2s-bozo-math-records` covers exact values, no write before the store, the copy at 2254e0, a store
  without its load, and the overlay refusal.
- **Evidence:** the run reaches mod001 295f90. That is the +c prepare `295f20` of a second particle emitter class
  (vtables 1563f0 / 156500), the sibling of 154810's prepare 2451d0. Its step, 295580 (+18), has about 450 COP2
  words.

### Battle: the visibility pass's own-camera switch, and parts no extractor opens (2026-11-23)

- **Frame 75120, mod001 220918 / 220978 (visibility).** An object whose +80 → +94 names a camera of its own
  (a game-over close-up) makes the pass switch cameras:
  - 207cc0 publishes that camera's frustum (native already);
  - then 220918 loads its view (+2f0, `VCALLMS 1f0`, vf1..vf4) and clip (+3f0, vf24..vf27);
  - 220978 does the same for the scene's camera (s4) on the way back.
  - **Native:** `NativeScene::visibilityCamera` swaps camera, view, clip and frustum in the pass's state. It refuses
    when the published frustum is another camera's, or when a load leaves the camera record. The nops at
    +10 / +14 are not sites.
  - **Test:** `vp2s-bozo-facing` covers: refused before the frustum, a wrong record, the switch, and the way back.
- **Frame 75120, mesh pack `00eafa2800_000`.** Disc file 1722 is neither an SLZ chain nor a `p@Ck` pack with any
  key, so neither `extract.py` nor `vp2_archives.py` writes its part. `VP2S_BOZO_CAPTURE_ASSETS=<folder>` (development)
  writes each decoded part the first time the game decodes it, under the extractors' naming, and never replaces a
  file.
  - The captured part went into `build_usa/extract/assets/e/`. The texture, mesh and manifest conversions were then
    rerun; they added the mesh pack and texture `vp18` 2de.
  - Game data stays in the build tree. The offline route to file 1722's format is still to find.
- **Evidence:** the run goes on to the next boundary, mod001 224360.

### Battle: textures with differing disc copies, and the target direction 49e1b0 (2026-11-23)

New scenario: `attack5` is `attack4` to frame 74000, then walk up to the rhino and attack every 180 frames. It
starts from a state saved at 74000, so each retry skips 10 600 frames.

- **Frame 74880, model texture 'vp18' 1a5.** The texture manager named it plainly, but the disc has 58 copies:
  57 field `.lctp` copies convert alike, and one battle `.pack` copy differs. So the key has no plain conversion.
  - **Native:** `NativeTextures::modelImage` resolves such a key in two steps: first the copy in the drawn mesh's
    own decoded part (the pack the model came from); else the image the battle loader published at the entry's
    TEX0 pixel block, with its CBP palette, when that image is this key's copy.
  - **Test:** `vp2s-bozo-texture-publication` checks the plain key, the copy in the mesh's part, the block fallback,
    a missing palette, and another key's copy.
- **Frame 74880, mod028 49e1b0 (battle target direction).** The block computes `normalize(*s0 - *s7)`.xyz with the
  usual ADDA/MADD squares and RSQRT. It keeps w from `*s7` and stores to sp+c0 (v1).
  - Nothing in the block writes memory or s0/s7, so the result is made at the store.
  - The function has no other COP2 code.
  - **Test:** `vp2s-bozo-math-records` checks (0,3,4) → (0, 0.6, 0.8), that nothing is written before the store,
    and the overlay refusal.
- **Evidence:** the run passes both and reaches frame 75120. The next boundary is main 220918.

### A window to play in: `vp2s-bozo --window` (2026-11-23)

The runner was a test harness only. `vp2s-bozo` is the same program built with the engine's real-time layer
(`bozo_app`):
- `--window`: the free host on the PC's clock (`FreeOptions::realTime`), the game on its own thread, and the window
  showing what the renderer publishes;
- input: the PC's gamepads and keyboard through `DevicePad` (`input.ini`);
- sound: the native DBC mixer's samples (`audioProvider`) go through `onAudio` to the 48 kHz `AudioDevice`;
- memory cards: in the user folder (`%APPDATA%\VP2S_BozoEngine\cards`), never the older runner's;
- save states: F5/F7 slots;
- a boundary ends the game with a message box naming the site.

`--hidden-window` is for tests only: no device is read and nothing is played; the run counts the samples instead.

**Evidence** (hidden window, RTX 5070 Ti):
- **Boot:** 1200 frames hold 59.9 frames a second, with 20.4 s of sound over the 20 s run.
- **Lost Forest field walk** (`map79_63350.state`): 21 to 36 frames a second.
- **Battle 0x18:** 12 to 14 frames a second. The sound is made on the EE clock, so below 60 frames a second it falls
  behind real time.

**Speed.** A profile of the battle (750 frames, headless) put most of the time in the native site dispatch.
- **The chain:** every site is offered to about 50 handlers in turn, and the math handler offers it to about 120
  sub-handlers, each scanning its own site table. 46 of those tables were function-local `constexpr` arrays, which
  can be rebuilt on the stack on every call (`nativeRandomNext` copied 588 bytes per site); they are now `static`.
- **The dispatcher:** it now remembers the handler that first claimed each site. On the next call it offers the site
  to that handler, preceded only by the handlers that may decline a site they claimed before:
  - overlay word checks;
  - shared sites whose owner is absent;
  - sites observed and then passed on.

  These are listed in `kConditionalSteps`. Every other handler decides by the address alone.
  `VP2S_BOZO_NO_SITE_CACHE=1` restores the whole chain.
- **Equivalence:** the end-of-run EE RAM is identical with and without the cache on the battle (750 frames), the
  forest walk (650 frames) and the boot route.
- **Effect:** the battle bench went from 41 s to 32 s, the boot route (12000 frames) from 824 s to 692 s, and the
  battle in the window from 12 to 14 frames a second to 22.

The math handler's own chain is not cached yet: its sub-handlers decline on overlay words, words at other addresses
and recorded state, so it needs per-site declarations first.

### Mesh set-up routine 22 is a no-op (2026-11-23)

At frame 72200, battle model object efdc60 draws a mesh whose set-up list names routine 22. The native draw
refused it ("unported native mesh algorithm 22"), so I read the VU1 library:
- in both layouts (set-up table 0x499 / 0x483), the table entry for 22 is `JR vi10`, a bare return;
- this holds in every saved image and in every copy of the library in EE RAM at the boundary.

So routine 22 does nothing, like 46. `publishGeneratedMesh` already admitted it, and the draw now does too.

### Random draw in class 173010's constructor (4a741c) (2026-11-23)

At frame 72200 the battle constructs an object of class 173010 at mod028 `4a73b0`, which draws one random value:
- RNEXT.x vf31 at 4a741c, then QMFC2.I a0 at 4a7420;
- the mtc1 at 4a7434 is a0's only reader; the early exit at 4a7464 returns without reading a0;
- the draw sets +3d4 = 0.13865 + 0.17453 · (r − 1).

The constructor draws four more values the same way, and they are table entries too:
- 4a75b4 into a0: +a0 = 0.9 + 0.3 · (r − 1);
- 4a77ec into v1: sp+78 = 0.5 − (r − 1), the z of a direction (its x comes from the scalar generator at 35da00) that the existing `normalize25` idiom then normalises;
- 4a7894 into v1: +3d8 = 2 + 5 · (r − 1);
- 4a78dc into v1: +3dc = 0.5 + 3 · (r − 1).

Each target is read only by its mtc1. The `SQC2 vf0` at 4a7750 is already handled by the generic constant store.

All five are `nativeRandomNext` pairs now. So is the class's method 4a7b0c, reached at frame 72240: 4a7bcc into a0, mtc1 at 4a7be0, then a0 = s3, giving int(−201.2 + 507.2 · (r − 1)). `vp2s-bozo-random-check` checks that a0 receives the stream's next value, with the other lanes zero.

### Sphere-tree walk 1f7490 (mod001) (2026-11-23)

Frame 71840, second attack turn: mod001 `1f7490(node a0, point a1, matrix a2, scale f12)` stopped at
its first COP2 word, 1f74f4. It is a recursive sphere-tree walk:
- entry `1f78b0`;
- children at node +0, 0x20 apart;
- node object s0 = a0+4.

It runs:
1. the 0x7f0 basis-length block `1f7608` (now a `basisLengthSites` row, output sp+60, max cached in +204,
   gated by +20e bit 6);
2. the overlap block `1f7660..1f76dc`, the same algorithm as 1f8aa0 / 4a6c40:
   - node a0+10 goes through the object's +150 rows, point a1 through matrix a2;
   - radius = a.w · (+204) + b.w · f12;
   - sp+70 = (((dx² + dy²) − r²) + dz², dy², dz², M1's w).

Then vf1..vf9 are the object-pair registers for the shape tests that 1f73a0 runs (1f8840 / 1f8100, already
native). vf1..vf9 are spilled to sp+90 on entry and restored on each miss; a hit returns with them
loaded. A child's spill holds its parent's registers, so the native spill keeps a snapshot of the
registers per frame (sp), and the matching restore puts it back. Nothing else reads sp+90.

`vp2s-bozo-math-check` covers this with the 4a6c40 numbers (result 23, 9, 9, 1) and a nested child
frame whose restore gives back the parent's registers. A 1f8840 sphere pair then reads 1 rather
than the child's −3. It also checks the rejections: a restore outside sp+90, a node centre not at
a0+10, and a restore with no spill.

### Battle polygon with per-corner ST (42df80 at 42e144) (2026-11-22)

A new pad scenario reaches the second attack turn. In `bt6/attack4.txt`, Alicia walks DOWN back
toward the rhino after frame 69210, where the old script walked her into the map edge. On that
turn the battle UI object `f384f0` (class `174ee0`) draws a textured 4-corner strip:
- mode 8, no image record, so the descriptor's corner floats supply the ST;
- tag `50d460`, PRIM 254;
- the ST is not an axis-aligned rectangle;
- corner 3 repeats corner 2, so the strip is really a triangle (a gauge tip):
  - ST (.02734, .02734), (.21641, .02734), (.02734, .07617) ×2;
  - corners (1914, 1999), (1941, 1999), (1914, 2006) ×2.

The native polygon used to refuse any non-rectangular ST. Now:
- `NativeUiSprite` carries `freeUv` and `cornerUv`;
- the strip stores each corner's (s, t) as the descriptor holds it (Q = 1);
- `nativeUiSpriteVertices` uses those per corner;
- rectangles keep the sprite form, and nonfinite ST still refuses.

`vp2s-bozo-battle-sprites-check` tests this case with the frame-71300 values.

The same object then draws 80 more textured strips (and one Gouraud strip) through the rotated
path:
- descriptor +3c ≠ 0 branches at 42e054 to 42e570;
- 42d8a0 rotates the corners;
- the corners are converted to pixels while the strip is written, so 42e144 never sees them;
- the flush used to stop at 42d4f0 with 7872 unowned bytes (frame 71320).

They are now read back at 42df80's common exit 42ebd8:
- s3 is the packet's end, which must match the mode's size;
- per corner, XYZ2 = 16x | 16y << 16 | z << 32, with z equal to descriptor +74;
- the native strip is rebuilt from those corners;
- its colours and ST must equal the words the game wrote.

Rotation counts only when +3c has a nonzero exponent: the EE compares ±0 and denormals equal to
zero. Tested with the first strip of frame 71320 (corners (77a0,7cf0) (7950,7d10) (77a0,7d60) ×2).

### Battle xz direction idiom (3dedb0, 3db650) (2026-11-22)

mod028 `3dedb0(object, point, ...)` and `3db650` both contain the same VU block, the
horizontal unit direction from a point to an object's +150:
1. LQC2 vf25 (a) and vf26 (b).
2. SUB.xz vf27 = b - a, then MUL.xz.
3. ADDz.x: x = dx² + dz².
4. RSQRT.
5. MOVE.yw vf27 = vf0.
6. MULq.xyz.
7. SQC2: the result is (dx·Q, 0·Q, dz·Q, 1).

Their xz distances (SUB.xyz, ADDz.x, SQRT, QMFC2) were already the `xzdistance` idiom.
- **Native:** the macro idiom `xzdirection` (any copy of the ten words, store at its own
  address).
- **Test:** `vp2s-bozo-math-check` checks that (1,9,1) to (4,-2,5) gives (0.6, 0, 0.8, 1),
  and that the store without its loads is refused.
- **Evidence:** the scripted attack run (`attack2.txt`) now runs its whole 72000-frame
  budget with no boundary (from 69211). Frame 71980 shows the battle live: Alicia in the
  field, the target's HP lowered after the attack, and the party panel, AP gauge and
  minimap drawn.

### Battle effect spawn 4a41b0: random size, offset and turn (2026-11-22)

The battle effect spawn mod028 `4a41b0` (class `172dd0`/`172e18`, position a0 kept in s5)
makes several random draws:
- a size 1 + (r-1)/4;
- with a3 set, an offset direction of three (0.5 - (r-1)) draws to sp+e0 and a length of
  10(r-1);
- a turn vector for `4ab9a0`.

Its one VU block (`4a43d8..4a443c`) normalizes the direction (RSQRT of (x²+y²) + 1·z²) and
stores position·1 + direction·Q·length to sp+d0, keeping the position's w.
- **Native:**
  - `nativeEffectScatter`: loads, length and store are word-checked and ordered, with the
    stack frame checked.
  - `nativeRandomNext` lists the nine further v1 pairs. Each v1 is read only by an mtc1,
    checked offline up to the next write or call.
- **Test:** `vp2s-bozo-math-check` checks that (0,0,4) with length 2 at (1,2,3,7) gives
  (1,2,5,7), and that a store before the length is refused.
- **Evidence:** the scripted attack run goes from frame 66450 to 69211. The next boundary
  is `3dedd4` (entry `3dedb0`, from `3deadc`).

### Battle general emitter +14 23fa40: 48 particle-box triplets (2026-11-22)

The general emitter's +14 method mod001 `23fa40` is called at `22ed18` for particles of two or
more points. It shifts their trail history with whole-qword EE copies. Each of its 144 VU0
sites belongs to one of 48 box triplets:
- LQC2 vf1 loads the point just written (r3, r4, r6 or r7);
- VMINI/VMAX join it to the driver's box.

Each triplet's MINI and MAX are adjacent, and no call falls between the load and them.
- **Native:** the triplets are added to `nativeParticleBox` (frame 0x240, emitter in s5, as
  in `2847e0`).
- **Test:** `vp2s-bozo-particles-check` runs three triplets, one per source register r3, r6
  and r7, and checks a MAX without its load is rejected.
- **Evidence:** the scripted attack run goes from frame 65538 to 66450. The general
  emitter's prepare, clock, +14 and step all run. The next boundary is mod028 `4a429c`
  (entry `4a420c`).

### Battle general emitter clock 23f3f0 (2026-11-22)

The general emitter's +10 method mod001 `23f3f0` is called at `22ecec`, after the prepare and
before the step. It advances each live particle's frame clock. vf3.x is dt (QMTC2 `*35dee8`,
`23f47c`). Then, in both the one-point and multi-point branches:
- the clock .xyz at +140 becomes (clock + 0) + rate·dt, where the rate is at +150;
- the result is stored to the output point +20 and back to +140.

The scalar frame index then overwrites the output's +2c.
- **Native:** `nativeEmitterClock` covers the 13 word-checked sites. Each particle record is
  checked against [a0+14] + t7·170.
- **Test:** `vp2s-bozo-particles-check` runs 192 particles in both branches against the VU0
  reference, plus timestep, order and record rejections.
- **Evidence:** the scripted attack run passes the clock at frame 65538. The next boundary
  is the emitter's +14 method `23fa40` (site `240b2c`, called at `22ed18`), which runs before
  the step.

### Battle general particle emitter 154810 (2026-11-22)

The attack's general emitter (class `154810`) runs two methods every frame:
- prepare mod001 `2451d0` (its +c, called from the driver at `22ec84`), which loads the
  step's constant registers: gravity ((+f8)+10, or 0), parent push 0, dt (`35dee8`),
  drift (+c0), zero, and the colour clamp 255;
- step `2439f0` (its +18, called from `22ed30`), which walks the live particles of
  0x170 bytes.

For each particle, the step does the following:
1. Program end conditions. It computes |A|^2 to sp+210, or the emitter's rows times the
   position to sp+200/1f0. That transform reuses vf5, so dt and the drift are reloaded
   after it.
2. Offset 0. The orbit at +108 is not ported and stays a boundary.
3. Jitter, from sp+1e0 (+132 = 1, random draws) or 0. The spin (+132 = 2) is not ported.
4. Loads, then the parent push (sp+260) and the curve rows.
5. The trail emitter's main step:
   - with jitter in the colour, gravity in the acceleration, and the push in the velocity;
   - an optional collision (P = sp+250, V += sp+260);
   - output, then the seven stores.
6. Trail kinds 2, 1 and 3. Kind 2 leaves its last direction in vf8, which becomes the
   next particle's drift unless an end condition reloads it. The native code keeps that
   carry-over.

The step's random draws (program opcodes 0x20..0x29 and the jitter) are 33 RNEXT/QMFC2.I
pairs. Each target register is read only by an mtc1.
- **Native:**
  - `nativeProgramEmitter` covers all 135 VU0 sites, word-checked. Its state lives per
    runtime. The steps are checked against the prepared emitter and the driver frame
    (sp+40 / sp+270), and P and the trail anchors join the driver's box.
  - `nativeRandomNext` lists the 33 draw sites.
- **Test:** `vp2s-bozo-particles-check` runs 192 particles (288 trail points) against the
  VU0 reference. They cover:
  - end conditions, jitter, push and curves;
  - collision and the three trail kinds;
  - order, record and word rejections.
- **Evidence:** the scripted 72000-frame attack run (`attack2.txt`) passes the prepare at
  frame 65538, where it used to stop at `245248`.
- **Not checked:** the step itself in game. The next boundary is the same emitter's +10
  method `23f3f0` (site `23f47c`, called at `22ecec`), which runs before the step at `22ed30`.
  So far only the unit test exercises the step.

### Battle trail element 1730d0 (2026-11-22)

The attack's trail element (class `1730d0`) has the +10 method mod028 `4a83e0(e, mesh
record)`, which is EE code with whole 128-bit copies. It keeps two rings of 60 qwords
(+40 and +400, one per edge of the trail). It fills the positions stream (record +4) from
the newest entry back, which is (+7c0 - count +808), wrapping:
- with the toggle (+80c) set, a vertex copies ring A at the entry;
- otherwise it copies ring B, then the entry steps back and the count grows.

The count is stored back minus one, and the toggle as it ends.
- **Native:** `trailMesh` in the animated-vertex path (`nativeUvAnimation`). The class is
  admitted by its +10 word hash, and positions must be streamed.
- **Test:** `vp2s-bozo-math-check` interleaves A2, B2, A1, B1, A0, B0 and checks the stored
  count and toggle.
- **Evidence:** the scripted battle runs its whole 66000-frame budget with no boundary.
  The attack, its effects and the party panel draw.
- **Not checked:** the last frame (65980) shows red striped boxes over the bottom-right EMPTY
  slot. Whether the game draws these is unverified (no PCSX2 comparison).

### Battle sprite builds opened additive (gauge bars 16f0a0) (2026-11-22)

The gauge-bar object `ee9060` (class `16f0a0`, flush `42d4c0`) resets its writer and opens
it with ALPHA_2 `0x148` (Cs As + Cd), not `0x44`. Then it draws engine flat rectangles
(`120a80`, PRIM `0x244`). The flush found no build.
- **Native:** `NativeBattleSprites::begin` opens a reset writer with either value. `0x148`
  makes the build additive from the start, so its sprites draw additive.
- **Test:** `vp2s-bozo-battle-sprites-check` checks a build opened with `0x148` and its
  flat rectangle, additive with the opening write accounted.
- **Evidence:** the scripted battle runs to frame 65383. The attack effect draws (frame
  65380), and the AP gauge and LEADER HP panel draw. The next boundary is the animated
  vertex element class `1730d0` (+10 = `4a83e0`) at `219210`.

### Direction idiom (direction26) (2026-11-22)

mod028 and mod068 repeat one VU0 block in 15 copies (e.g. `4a4094`, `3e4dc8`, `527948`):
LQC2 vf26 (a) and vf27 (b); ADDw.xyz vf31 = 1; SUB.xyz vf26 = b - a; squared length;
RSQRT; MULq.xyz; SQC2 vf26. The result is {(b - a) normalized, a.w}.
- **Native:** the `direction26` macro idiom (ps2f). Copies with a specific handler earlier
  in the chain, such as `4f5b38`'s segment direction, keep it. `481440`, whose block does
  not end in that store, is not matched.
- **Test:** `vp2s-bozo-math-check` checks a (0, 3, 4) direction with the w lane kept.
- **Evidence:** the scripted battle passes `4a4094`. The next boundary is the battle sprite
  flush `42d4f0` with no build (object `ee9060`, writer `ee91a0`), frame 65370.

### Palette crossfade 500df0 (2026-11-22)

mod028 `500df0` (from `501114`) crossfades a2 palette entries.
- **Once, before the loop:** vf1 = `sp` = (t, 1 - t, 255, 0) and vf2 = the entry's weights
  (`t0+20`).
- **Per colour:** the EE code widens two RGBA words to four words each, and QMTC2 brings
  them into vf3 (A) and vf4 (B). Then ITOF0; ACC = A t; vf4 = min(B w, 255);
  vf3 = min(ACC + vf4 (1 - t), 255); FTOI0; QMFC2 t0 (all four lanes). The EE code packs
  the bytes back and keeps B's alpha byte.
- **Native:** `nativePaletteFade`, a word-checked site table in ps2f, kept per call frame.
  A lane outside a byte rejects.
- **Test:** `vp2s-bozo-math-check` checks a result before its colours, a blended lane, a
  lane capped at 255, and the alpha lane.
- **Evidence:** the scripted battle passes `500ec0`. The next boundary is mod028 `4a4094`
  (entry `4a407c`, on the scratchpad stack), frame 65369.

### Vector turn 4ab9a0 (2026-11-22)

mod028 `4ab9a0(a0, a1, a2 vector, a3, f12 limit)` (called from mod068 `529334`) turns the
vector at a2 toward the direction a1 - a0:
- **`4ab9c0..4ab9fc`:** n = normalize(a1 - a0) to `sp+60`; w keeps a1's.
- **`4aba00..4aba10`** (a3 = 0): QMFC2 v0 = (v.n, v.y n.y, v.z n.z, v.w). The EE code takes
  `acos`, clamps it with `min.s`, and calls `214100(a2, -angle)`.
- **`4aba5c..4abab4`:** with c = v x n and d = c.v:
  out = ((v x c) * sin + c * d) + (v - c * d) * cos, normalized, to a2 with w = 1. Its
  vf13 (cos z, sin w) is `214100`'s result register, which is exactly the qword
  `214100` stores at a2; it is read from there.
- **Native:** `nativeVectorTurn`, a word-checked site table in ps2f, computed at the two
  stores and the QMFC2.
- **Test:** `vp2s-bozo-math-check` checks n = +z, v = +x, dot 0, and a quarter turn to
  (0, 0, -1).
- **Evidence:** the scripted battle passes `4ab9c0` and runs to frame 65369. The next
  boundary is mod028 `500ec0` (entry `500df0`, from `501114`, on the scratchpad stack).

### Chain aim 248a00 (2026-11-22)

mod001 `248a00` is a chain solver called from mod068 `527d54`. For each link it aims the
link from point P toward target T, with three VU0 blocks:
- **`248b84..248c24`:**
  - With rows M (`sp+e0`): v10 = M.P + r4 * 1 and v11 = M.T + r4 * 1 (vf0.w, not the points'
    w).
  - u and v are their normalized forms (RSQRT).
  - dot = (u.x v.x + u.y v.y) + u.z v.z, through MR32 rotations whose other lanes read
    registers this function never wrote. It is stored to `sp+d0`, x lane only (the EE code
    reads x), the other lanes left as they are.
  - cross = v x u (OPMULA/OPMSUB).
- **`248c38..248c50`** (when dot < `0x3f7ffffe`): axis = cross * RSQRT(|cross|^2), stored to
  `sp+c0` xyz. The EE code then writes the angle to its w lane.
- **`248c78..248cac`:** the quaternion product of `sp+b0` (215640's rotation) and the link's
  `s2+30`, the same formula as the bone aim's.
- **Native:** `nativeChainAim`, a word-checked site table in ps2f (`Ps2Word`), computed
  at the three stores.
- **Test:** `vp2s-bozo-math-check` checks identity rows with P on x and T on y (dot 0, x
  lane only; axis (0, 0, -1)), an axis without its aim, and the identity rotation times
  q2.
- **Evidence:** the scripted battle passes `248b84` and runs to frame 65363. The next
  boundary is mod028 `4ab9c0` (entry `4ab9a0`, from mod068 `529334`).

### mod068 point distances (2026-11-22)

mod068 (a battle overlay) has three copies of the point-distance block (`5272e4`,
`527974`, `527cdc`; A = a0, B = v0, OUT = v1). A scan of every overlay found no other
copy missing (mod001 `1fedd4` has its own handler). The block after them, "point plus
direction times distance" through QMTC2 t0, is the existing `advance` idiom.
- **Native:** three `distanceSites` rows.
- **Test:** `vp2s-bozo-math-check` checks the `527cdc` copy.
- **Evidence:** the scripted battle passes `527cdc`. The next boundary is mod001 `248b84`
  (entry `248b18`, from `527d54`'s call of `248a00`), frame 65348.

### Screen effect 1545f0: draw skipped, completion entered (2026-11-22)

Scene object class `1545f0` (constructor mod001 `2369d0`, builder `2350a0` = vtable +60,
enqueue `235070`). Its job (+90, vtable `15466c`: start `235000`, completion `235050`) kicks
a VIF1 DIRECT packet with two passes:
1. Clear a 256 x 128 image (FBP `1ed`). Shrink the 576 x 416 frame (TEX0 = the frame,
   TBP `1760`) into it in 18 strips, with alpha test LESS 0x80 on the frame's alpha and
   ALPHA Cs + Cd * 0x16.
2. Draw the image back over the frame (RGBAQ alpha 0x73, ALPHA 0x44). Alpha test is
   GREATER 0 and the destination alpha test (DATE/DATM 1) keeps pixels whose alpha is
   >= 0x80.

The native frame has no PS2-style alpha (the engine keeps coverage alpha) and the engine
has no destination alpha test, so what the effect shows cannot be determined here.

**User decision (2026-11-22): skip the draw, keep porting.** The kernel patches the
enqueue `23508c jal 201f20` into `jal 235050` (the job's completion, `21c9a0`), with a nop
delay slot so a0 stays the object. `21c9a0` clears +64, which is what the start's +64 = 1
would have led to. The builder still runs; nothing is drawn.
- **Test:** `tests/test_bozo_kernel.py` (graphics enable retirement) lists the two patch words.
- **Evidence:** the scripted battle runs to frame 65348. The next boundary is `527cdc`
  (entry `527cac`).
- **Open:** draw the effect once PCSX2 ground truth shows which pixels carry alpha below
  0x80.

**Drawn natively (2026-11-29, user: "Port it unverified").** The effect is the afterimage
trail of a battle spell cast. mod028 sets +96 for about 45 frames per cast (`4e5884` sets
it, `418084` clears it; battle 0x8f's plants casting Heal). Plain attacks never set it: the
PCSX2 slot-2 tutorial battle ran none in 66 GS dumps.

The packet, read from RAM at an active frame (writer +12c, its buffer + 0x40), has three
passes. The note above missed the first one:
1. The image (2^+9b x 2^+9c = 256 x 128 at blocks +124 >> 6) is drawn onto itself with
   RGBAQ alpha 0x68 and ALPHA 0x44. The colour is unchanged and the alpha decays by
   0x68 / 0x80.
2. The frame is shrunk into the image with ATST LESS 0x80 and ALPHA 0x29, FIX 0x16:
   colour = frame + old * 0x16 / 0x80, alpha = the frame's. Pixels that fail keep the
   old value.
3. The image goes back over the frame (RGBAQ alpha 0x73, ALPHA 0x44, ATST GREATER 0,
   DATE / DATM 1).

**Evidence on alpha:** PCSX2 dumps show nearly every 3D draw sets FBA (alpha >= 0x80),
attack slashes included. The trail's own set-up writes FBA_1 = 0.

**Native (`bozo/native_trail.cpp`):**
- Site `235088` in the enqueue, before the patched call. The patch stays.
- The handler checks every register of the packet and reads decay / gain / opacity.
- **Host:**
  - Image 13 holds the frame's GS alpha: G 1 and alpha 1.0 each frame it is used.
  - Particle-system draws (22f160, `NativeModelSubmission::effectLayer`) are mirrored into
    it while the trail ran this or last frame, with G 0 and their own alpha. This assumes
    they are the cast's FBA0 draws; it is unverified.
  - Images 14 / 15 alternate as the trail image.
  - The passes:
    1. decay copy;
    2. frame + image 13's alpha into scratch image 1;
    3. capture with alpha test LESS 0x80 and the GS blend Cd * FIX + Cs;
    4. composite with ALPHA 0x44, colour only, and image 13's G as the destination alpha
       test.
- The capture fades keep images 9..12.
- **Test:** `vp2s-bozo-scene-effects` parses the battle-0x8f packet and rejects 8 mutations.
- **Open:** compare against PCSX2 at a spell cast (needs a state in such a battle).

### Battle UI flush with +e8: the owner's completion (2026-11-22)

At frame 65313 the main loop waited forever at `221070`: the scene's pending layer object
`ea6110` (class `16ebd0`, flush method `3cd0c0`) never completed. With `+e8` set,
`3cd0c0` does not attach its owner (+c0) to the last texture upload (patched to `3cc900`).
It flushes its `+bc` writer itself (`120eb0` at `3cd214`, owner +c0), and nothing native
completes that job. On the PS2 the GS job queue calls the owner's completion after
every owned flush.
- **Native:** the kernel patches `3cd214` `jal 120eb0` into `jal 42d4c0` and the delay slot
  `lw a0, 0x90(v0)` into `move a0, s5`. The base flush `42d4c0(object)` uses the same writer
  (+90 + 4 * +bc) and owner, sets +64 = 1 as `3cd0c0` does, and its patched return enters
  the completion (`42d4a0`, identical to `3cc900`: `21c9a0`). The old `3cd218/3cd21c` sites
  are retired, so both flushes arrive at `42d4f0/42d4f4`.
- **Evidence:** the scripted battle no longer hangs. The next boundary is a VIF1 DMA write
  (`10009020`) at mod001 `235000` (from `202094`), frame 65314.

### Battle text 1748d0: glyph uploads and sprites read back (2026-11-22)

The battle party panel (layer `877560`) uses twelve texts of class `1748d0`, a `15a450`
subclass. They show names, HP and the EMPTY slots. Their +2c item callback is the game's
own `4c8fb0`, not `2e7e90`.
- **Upload list (+58):** per item it appends a 0x80-byte block:
  - DMA cnt 6;
  - A+D with BITBLTBUF PSMT4HL, TRXPOS = the cache cell (+d8/+dc), TRXREG = the font cell
    (32 x 28), and TRXDIR host-to-local;
  - an IMAGE tag and a DMA ref to the glyph's 4-bit pixels at `font+10 + index * font+20`.
- **Sprite list (+60):** REGLIST tags (TEX0_2, RGBAQ, UV, XYZ2, UV, XYZ2) with four
  sprites: a shadow (`55040404`) and the text (`55808080`), each split into a top band
  and a stretched bottom band.
- **Commit:** `sw s1, 0x60(s5)` at `4c9f78`.
- **Native:**
  - **Pending item:** `beginBattleGlyph` notes the item at the emitter's +2c call (`2e757c`)
    with both cursors.
  - **Read-back:** `battleGlyph` (new mod028 site `4c9f78`, word-checked) reads back both
    lists through the uncached alias. It checks that the upload is exactly the item's font
    cell (address, size, PSMT4HL).
  - **Sprites:** each sprite becomes an icon on `NativeGlyphFont::picture(index, CSA)` (the
    converter's palette parts are CSA 1/2). UV is relative to the cache cell and normalised
    by the power-of-two picture. Corners, colour and depth come from the packet.
- **Test:** `vp2s-bozo-ui-text-capture` checks a battle glyph read back through the
  uncached alias (UV, corners, colour, depth, picture), a commit without its item, and
  another glyph's address.
- **Evidence:** the scripted battle draws the party panel natively (frame 65300: ALICIA 63,
  RUFUS 100, EMPTY). At frame 65313 the run faults: no game frame ended for 120 fields,
  and the main loop waits at `221070` (ra `29e468`).

### Battle button element 16edd0 (2026-11-22)

The tutorial window's button prompt, class `16edd0`, is mod028's copy of `15a4e0`:
- its +20 build is the base `2f1230`;
- its +1c (`3838d0`) calls the base update `2f1310` only when the battle's pause flags are
  clear;
- its destructor `3835e0` sets its class, then inlines `2f11c0`'s body.
- **Native:** `nativeButtonElementClass` admits `16edd0` while +20 == `2f1230`, in the
  capture, the layer's children and the release. The new mod028 site `3835e0` is
  word-checked in the kernel list and at run time.
- **Test:** `vp2s-bozo-button-check` runs odd seeds as `16edd0`, with the generated
  original against the native element and the release at `3835e0`.
- **Evidence:** the scripted battle runs through the tutorial window and on to frame
  65295. The next boundary is UI text class `1748d0` (`2e74f0`, from `2efca8`).

### Battle text class 16ed70 (2026-11-22)

The battle message window's text, class `16ed70`, is mod028's copy of `15a600`. It has:
- the same build `2ecfa0` and text core `2e9320..2e75c0`, and +2c `2ed7e0`;
- deferred-flag setters at +3c..+54 that are word-identical to `15a600`'s (`383800..3838c0`
  against `2f26b0..2f2770`);
- a +1c (`3837c0`) that calls the base update `2ed050` only when the battle's pause flags
  (`*(*36d880+68)+4d & 9`) are clear. It stays compiled.
- **Native:** `nativeUiTextClass` admits `16ed70`.
- **Test:** `vp2s-bozo-ui-text-capture` checks its emitter lifetime.
- **Evidence:** the scripted battle's tutorial window ("About Grouping") draws its title,
  text with inline button icons, and reveal natively (frame 64120). The next boundary is
  the window's button sprite element, class `16edd0` (`2eb3a0`), frame 64136.

### Battle UI layer 16ec80 (2026-11-22)

The battle message layer (`e86bf0`) has the field pause layer's entries:
- layer `2c00a0..2bffe0`;
- base producer thunk `44d550`;
- object returns3 / `2ef0f0` / empty / colour setter `4018a0`;
- job +8 empty `440040`, and build thunk `44d560`.

Only its completion differs: `3830d0`, mod028's own copy of mod001's deferred completion
`2f2390` (same prologue, base `2eca00` call, then the +678..+680 flag methods), behind
thunk `44d570`.
- **Native:** `deferredCompletion` admits either copy by its words. The layer's children
  admit the `16ee00` window (guarded by +20 == `2e9640`).
- **Test:** `vp2s-bozo-ui-text-capture` checks the battle layer's entries and a copy
  without its base call. The window child is covered only by the route.
- **Also:** `test_bozo_texture_manifest.py` now expects the `(plain, copies)` result that
  e064fde introduced. It had been failing since that commit.
- **Evidence:** the scripted battle draws the message window (frame 64040, empty window
  over the field). The next boundary is its text child, class `16ed70` (`2e74f0`), frame
  64044.

### Battle window class 16ee00 (2026-11-22)

The battle has a UI layer (`e86bf0`; types `16ec80/16ec9c/16ed18`) whose first child is a
window of class `16ee00`. Its +20 build is the base window builder `2e9640` itself.
Its destructor `383660` sets its own class, then inlines `2e95d0`'s body
(`2ef4d0(+40, -1)`, `2f3320`).
- **Native:** `windowType` admits `16ee00` while `16ee00+20 == 2e9640`.
- **Destructor:** the new mod028 site `383660` (word-checked in `vp2_bozo_kernel.py` and
  at run time) releases the snapshot and resets the +50 sprite, as `2e95d0` does.
- **Test:** `vp2s-bozo-window-check` checks the admission, the refusal when +20 differs,
  the release, another class, and another overlay.
- **Evidence:** the scripted battle builds the window and runs to frame 64033. The next
  boundary is the layer itself (`2ec9e4`: unported UI layer types
  `152060/16ec80/16ec9c/16ed18`).

### Short sine/cosine leaf 213ea0 (2026-11-22)

mod001 `213ea0` is `214100`'s leaf (short polynomial, x^9..x^3) with three differences:
- its quadrant pair goes to `35db10` (Z/W);
- the (k4, k5, cos, sin) result goes to `35da80`, the coefficient record's second qword,
  instead of (a0);
- its scalar tail returns `35da8c / 35da88` (W / Z).
- **Native:** `shortTangentSites` in `bozo/native_trig.cpp`, using `reduceSineCosine` and
  `shortSineCosine`.
- **Test:** `vp2s-bozo-trig-check` now generates `213ea0` (fixture
  `tools/vp2_bozo_trig_fixture.py`). It compares the original with the native leaf on 384
  cases across four rounding modes, with whole CPU/RAM/FP equality, and covers 25 new sites.
- **Evidence:** the scripted battle passes `213eb0` (called at `227078`) and runs to frame
  64032. The next boundary is an unported native window class (site `2e9640`, called
  from `2ecb90`).

### Battle sprite builds: a later ALPHA_2 makes the sprites after it additive (2026-11-22)

Writer `e9d300` holds:
- ALPHA_2 0x44, written by 120860 when the build opens;
- two TEX0_2 writes;
- two sprites;
- a second 120860 with ALPHA_2 `0x148` (Cs As + Cd);
- six more sprites, with alpha 0x00..0x6a: fading copies.

The flush (`42d4f0`) found these 32 bytes unowned.
- **Native:** `NativeBattleSprites::blend` accepts 0x44 or 0x148 on an open build, only
  when the writer's cursor is exactly at the build's recorded content
  (`accountedBytes`). Later sprites carry `additive`. The flush counts each such write,
  and `drawNativeBattleSprites` draws additive sprites with `Blend::Additive`. Other
  values reject.
- **Save states:** the blend fields go in a new appended state field, "battle blends", so
  the battle-sprite section is unchanged and older states still load.
- **Test:** `vp2s-bozo-battle-sprites-check` checks the additive tag, the accounting,
  another writer, a cursor past the content, and an unported value.
- **Evidence:** the scripted battle flushes `e9d300` and runs to frame 63790. The next
  boundary is mod001 `213eb0` (entry `213ea0`, called at `227078`).

### Battle label projection, mod028 4fcae0 (2026-11-22)

`4fcae0` loads vf1..vf4 once with the camera rows at `*(*(*36d880+80)+18)`
(`4fcb3c..4fcb48`). It then projects points with program 0 (LQC2 vf5 = (v0), VCALLMS 0,
CFC2.I, SQC2 vf6 to (v0)):
- in its own blocks `4fcd14`, `4fce04`, `4fceec` and `4fcfdc`, to `sp+e0`;
- in callee `4fc750` (frame 0x70; its only caller is `4fcbcc`), at `4fc884`, to its `sp+50`.

Every callee was checked recursively. The only other COP2 user is main `214100`, which
uses vf12..vf18 and vf31, so the rows stay the loaded ones. What the projected points
label is not identified.
- **Native:** `nativeBattleLabelProjection` (`program0Projection` on rows kept per
  runtime). Each block checks that it runs in the frame that loaded the rows.
- **Test:** `vp2s-bozo-math-check` checks both kinds of block and a block outside that
  frame.
- **Evidence:** the scripted battle passes `4fcb3c` and runs to frame 63788. The next
  boundary is the battle sprite flush `42d4f0`. Writer `e9d300` holds 640 bytes, but only
  8 sprites and 1 texture are recorded.

### 4a50b0's node path: basis lengths at 4a52a8 (2026-11-22)

`4a50b0`'s node path loads vf12..vf14 from the node's object (s1, base a1 = s1+90), then
runs VCALLMS `0x7f0`, CFC2.I t1, and SQC2 vf6 to `sp+70`. This is the common-math
basis-length block.
- **Native:** one more `basisLengthSites` row.
- **Test:** `vp2s-bozo-math-check` gives the same lengths as the other rows (5, 2, 5,
  with w untouched).
- **Evidence:** the scripted battle passes `4a52a8`. The next boundary is `4fcb3c` (entry
  `4fcae0`, called at `4fdcd0`), frame 63783.

### VU0 random draws: the procedural stream in save states (2026-11-22)

mod028 `4a45d8` runs RNEXT.x vf31 and then QMFC2.I v1 (`4a45dc`). This is the first
native consumer of VU0's R register, which the game seeds once at boot: mod001 `29e1d0`,
from the global set-up `249914`, takes 23 bits of its RNG `10c740` and runs RINIT.
`ProceduralRandom` already modelled that stream (the same LFSR, taps `400010`).
- **Native:** `nativeRandomNext` (`bozo/native_random.cpp`) is a site table: draw, then
  move. The compiled code reads only v1's low word (mtc1: the angle 2 pi (r - 1)), so the
  other lanes are written 0.
- **Save states:** states never carried the stream, so a loaded state had lost it (and a
  stream at 0 never moves). The vp2s section now ends with a "random" field. An older
  state leaves the stream unknown, and a draw refuses.
  `VP2S_STATE_RANDOM_SEED=<hex>` upgrades such a state explicitly.
- **Upgraded battle state:** every RNEXT was a boundary until now, so no native run had
  advanced the stream after boot. A boot with `VP2S_BOZO_SEED=1` seeds `39d672`
  (measured). The battle state was re-saved from `map79_63350` with that value, as
  `map79_63351r` (scratchpad, private). The original state's boot seed is unknown. Any
  value the game's own RNG gives at boot is a legal game state.
- **Test:** `vp2s-bozo-random-check` checks eight draws against an independent stream, a
  move before its draw, another overlay, and an unseeded stream refusing.
- **Evidence:** the scripted battle passes `4a45d8` and runs to frame 63783. The next
  boundary is `4a52a8` (4a50b0's VCALLMS `0x7f0` node path).

### Nearest of points, mod028 4ab680 (2026-11-22)

`4ab680(point, points, count, out)` keeps the index of the point nearest to `point`.
- **Per point:** vf31 = (a1) - vf30, squared (xyz). Then vf31.x = SQRT((x + y) + 1 * z),
  via ADDq.
- **QMFC2 v1:** x is the distance, y and z the squares, and w the point's own w (SUB and
  MUL write xyz only).
- **Native:** `nativeNearestOfPoints`, a word-checked site table with ps2f rounding, kept
  per call frame.
- **Test:** `vp2s-bozo-math-check` checks two points (the whole v1 each time) and a
  point before its centre.
- **Evidence:** the scripted battle passes `4ab698`. The next boundary is `4a45d8` (entry
  `4a45d4`), frame 63764.

### Contact point, main 1f7b80's general path (2026-11-22)

`1f7b80(out)` takes the midpoint of two objects' overlap along each axis. Its VU0 block
`1f7f20..1f7fac` loads:
- extents vf11 (`sp+a0`) and vf12 (`sp+90`);
- centres vf9 and vf10;
- rows vf1..vf4 and vf5..vf8.

It computes and stores:
- vf9 and vf10: each centre through its rows, ((r1 x + r2 y) + r3 z) + r4 * 1, stored to
  `sp+80` and `sp+70`;
- vf11 and vf12: each extent through the 3x3 part, (r1 x + r2 y) + r3 z with ABS.xyz,
  stored to `sp+60` and `sp+50`.

The scalar code then takes the midpoints.
- **Native:** `nativeContactPoint`, a word-checked site table with ps2f rounding, kept
  per call frame. The kind 3/4/5 paths at `1f7bac..1f7de0` are not ported.
- **Test:** `vp2s-bozo-math-check` checks a rotated object and a translated one, the four
  stores, and a store before the loads.
- **Evidence:** the scripted battle passes `1f7f20`. The next boundary is mod028 `4ab698`
  (entry `4ab680`, called at `4a567c`), frame 63764.

### Picked object's segment registers, mod028 4a55e0 (2026-11-22)

After the nearest-point walk picks an object (`*(5136c8)`), `4a55e0` loads vf1..vf4 with
that object's rows (`+150`, `4a562c..4a5638`). It then runs QMTC2 t0 -> vf5 (`4a563c`),
which copies the whole 128-bit register. x is the object's scale `+204`, from mfc1; y is
its sign extension. Then it calls `1f5ba0`, whose tests read only vf5.x and .y.
- **Native:** these sites record `objectPairRegisters` (rows 0..3 and row 4 = t0) in
  `nativeSegmentSphere`, next to `4f5ab8`. Rows of an object other than the picked one
  reject.
- **Test:** `vp2s-bozo-math-check` checks the five sites and the rejection.
- **Evidence:** the scripted battle passes `4a562c` and `1f5ba0`. The next boundary is main
  `1f7f20` (entry `1f7b80`, called at `4a5658`), frame 63764.

### Battle nearest point, mod028 4a50b0 (2026-11-22)

`4a50b0(node, out, best)` walks a node tree recursively and keeps the entry that is
closest to a reference point.
- **Per node:** LQC2 vf11..vf14 load the object's rows (`s1+150`) and vf15 the reference
  (`*(5136d8)`).
- **Per entry:** vf10 = ((r1 x + r2 y) + r3 z) + r4 * 1. Its distance to the reference is
  computed as SQRT((dx^2 + dy^2) + 1 * dz^2). QMFC2 passes it to a3, and the compiled code
  reads only the low word.
- **Closer entry:** SQC2 stores vf10 to `(s4)`.
- **Native:** `nativeBattleNearestPoint`, a word-checked site table with ps2f rounding,
  kept per call frame. The node path through VCALLMS `7f0` (`4a52a8`) is not ported.
- **Test:** `vp2s-bozo-math-check` checks an entry at distance 6, the stored point, and
  out-of-order refusals.
- **Evidence:** the scripted battle passes `4a52f4`. The next boundary is `4a562c` (entry
  `4a55e0`), frame 63764.

### Models that sample the screen-feedback picture 'L@tF' 1 (2026-11-22)

The enemy's hit effect is object `ee14b0`, class `16e500`. Its five meshes are
routine-40 (screen-projected UV) meshes. They blend (Cs - Cd) As + Cd, with alpha
around 25, over texture key `4674404c:1`. That key is not a file: it is the
screen-feedback picture the game builds each frame (class `152e80`).

The manager registers that picture with TEX0 at `manager+1010+16i`: 512 x 512 (TW = TH
= 9), CT16. The battle's feedback object is in mode 1, which filters the 576 x 416
frame into a 512 x 512 image, native image 5. Mesh UVs therefore map onto it
unchanged.
- **Native:** `NativeModels::capture` takes the feedback copies. A mesh with this key
  samples image 5 (`fromFrame` 1, source 5, not direct colour). It rejects in these
  cases:
  - no image is published in the current frame;
  - the image is not mode 1 or not 512 x 512;
  - TEX0 has another size;
  - a picture part is not 0.
- **Test:** `vp2s-bozo-models-check` checks the admitted case and the three rejections.
- **Evidence:** the scripted battle draws the hit effect, frame 63760. The next boundary
  is mod028 `4a52f4` (entry `4a50b0`, scratchpad stack), frame 63764.
- **Not checked:** the distortion is not compared with PCSX2. A dark mode-3 object
  appears in the same frame (`e88d90`, directional lights only, ambient weight 0.5); it
  was not reviewed.

### Mode-3 point lights: the specular table B (2026-11-22)

Code image 02a71b3e, routine `0x3350`. This is table B (point lights, `object+314`) in the
specular mode 3. It is software-pipelined one vertex behind, and its first pass goes to a
dummy slot at `0x381`. For each of the three lights (positions mem[20..22], colours
[23..25], strengths [27]):
- dq = (L - p) * (S / |L - p|^2), computed as DIV then MULQ.
- **Diffuse:** max(0, n . dq) * header 11.y. It is not raised to the power.
- **Specular:** max(0, n . h) squared header 9.w times, with
  h = (dq + (eye - p) / |eye - p|) * header 11.z.
- **Factor:** it gains C0 D0 + C1 D1 + C2 D2 + C0 S0 + C1 S1 + C2 S2, summed in that order.

A power of 0 rejects: the VU loop would wrap.

The analysis interpreter (scratchpad) gives exactly this for lights 0 and 2 on random
input. Light 1 differs there only because that interpreter makes DIV results available at
once: the MULQ at `3478` reads the `3438` quotient, because the `3470` DIV has not completed
yet.
- **Native:** `bozo/native_models.cpp`, in the point/spot block.
- **Test:** `vp2s-bozo-models-check` has a mode-3 fixture with one light (diffuse plus
  specular, exact to one unit) and the power-0 rejection.
- **Evidence:** the scripted battle draws object `dc6980`. The next boundary is native
  texture `4674404c:1` without offline provenance (object `ee14b0`), frame 63743.

### Particle box in mod001 2847e0: ten more triplets (2026-11-22)

mod001 `2847e0` is an emitter method called from the particle driver at `22ed20`. Its
frame is 0x240 and it keeps the emitter in s5. It has ten LQC2 vf1 / MINI.xyz vf26 /
MAX.xyz vf27 triplets, one per point kind. Each point comes from the output just written
(r3) or from the record (r4).
- **Native:** ten more `nativeParticleBox` entries (`bozo/native_math.cpp`). Each point
  joins `NativeParticles::includePoint` for the driver frame.
- **Test:** `vp2s-bozo-particles-check` checks one r3 site and one r4 site, plus a MINI
  without its load.
- **Evidence:** the scripted battle passes `284f14`. The next boundary is native point
  lights in specular mode 3 (`native_models.cpp`, object `dc6980`, site `239ff0`), frame
  63743.

### rows4 macro idiom: a point times four rows, w from the point (2026-11-22)

mod001 `22b734`: LQC2 vf5 (point, a1), vf1..vf4 (rows, s2); MULAx/MADDAy/MADDAz/MADDw.xyzw
vf5 = ((r1 x + r2 y) + r3 z) + r4 w, with w taken from the point (rows3's sibling at
`22b6d4` adds no fourth row); SQC2 vf5.
- **Native:** the `rows4` entry in `macroIdioms` (`bozo/native_math.cpp`), ps2f in program
  order.
- **Test:** `vp2s-bozo-math-check` checks exact values (6, 14, 27, 1).
- **Evidence:** the scripted battle passes it. The next boundary is mod001 `284f14` (entry
  `2847e0`, called from the particle driver `22ed20`), frame 63743.

### Particle templates up to 51 kinds (2026-11-22)

The particle draw `22f160` needed material `1089cc800/0+30ce0` (an encrypted battle pack),
which the converter had skipped. Its sprite grid is 32 x 1: 32 kinds, stride 160 (32 kinds
of 5 qwords).
- **Cause:** both `tools/vp2_bozo_particle_materials.py` and `NativeParticleDraws::material`
  capped kinds and stride at 16. That was an assumption, not a format limit.
- **The real ceiling:** the template's kind UNPACK count (word +bc) is 5 x kinds in an 8-bit
  field, so at most 51 kinds.
- **Fix:** both now admit 1..51. The other layout checks are unchanged (extent = 0xc0 + 80
  kinds, stride a multiple of 5).
- **Effect:** 9142 templates across the decoded files, up from 7666 (the encrypted packs
  included).
- **Evidence:** the particle tests pass, and the scripted battle draws it and reaches frame
  63743. The next boundary is mod001 `22b734` (entry `22b6fc`).

### Battle gauge bars: the engine's flat rectangle writer main 120a80 (2026-11-22)

The battle sprite writer `e5e7a0` (object `ee9c70`, class `16f0a0`) flushed 1184 bytes no
recorder owned: ALPHA, then 18 flat strips (PRIM 244, 2x26 px bars at depth ffee6b, stale Q).
- **Investigation:** three hypotheses were ruled out with traces before the fix.
  - Rotated `42df80`/`42ed50` paths: their end hooks ran for every other object and never
    for this one.
  - Strips recorded under another writer: no traced strip landed in this buffer.
  - The data tag 50d440: only `42ec70` reads it.
  A trace of the build's ALPHA call (120860) gave the build method: class `16f0a0`'s
  `38d5e0`, which calls main `120a80` once per bar.
- **Original:** `120a80(writer, x0, y0, x1, y1, z t0, ..., colour t2)` builds the same
  REGLIST tag bit by bit (6 registers 555510), PRIM 0x204 or 0x244 (writer +15), stores only
  the RGBA word, and writes four XYZ2 = (0x800 - frame size / 2 + coordinate) << 4 with z <<
  32. It commits its cursor at `120c30`.
- **Native (`NativeBattleSprites::flatQuad`, site `120c30`):** the strip is read back from
  the packet into the writer's open battle build. Writers without one (any other caller of
  this game-wide function) are left alone. It refuses a strip not 64 bytes long, PRIM 0x204,
  or corners at differing depths. The main kernel site list (and its test) gains `120c30`.
- **Test:** `vp2s-bozo-battle-sprites-check` covers no build, the three refusals, and one
  recorded bar.
- **Evidence:** the scripted battle flushes the bars and reaches frame 63741. The next
  boundary is particle draw `22f160`: material `1089cc800/0+30ce0` (an encrypted pack) is not
  converted.

### Shape tree 1f5c30: mod001's original walk, a table with 4a6470 (2026-11-22)

mod001 `1f5c30` is the walk the battle compiled as `4a6470`.
- **Original:** spill vf1..vf5 to sp+70 (`1f5c8c`); a 0x7f0 basis-length call (`1f5d90`,
  object s0, output sp+50); vf5 = sp+60 (`1f5df0`, v0) and vf1..vf4 = s0+150 (`1f5df4`..,
  v1) for `1f59c0` / `1f5640`; restores at `1f5e1c`, `1f5f64`, `1f5fcc`. It recurses into
  itself (`1f5f88`, `1f6028`).
- **Native:** `nativeBattleShapeTree` is now a table (`shapeTreeSites`: spill and frame, the
  scale load and its register and offset, the row loads and their register, the restores)
  holding both instances. The basis call is a new `basisLengthSites` row.
- **Test:** `vp2s-bozo-math-check` runs the mod001 instance (spill, loads, restore) and
  refuses rows from another record.
- **Evidence:** the scripted battle passes it. The next boundary is the battle sprite writer
  `e5e7a0` (object `ee9c70`) at its flush `42d4f0`, with 1184 bytes no recorder owns.

### Battle shape tree 4a6470: the object-pair registers through a recursion (2026-11-22)

mod028 `4a6470(node s5, a1, a2)` walks a node's shapes and recurses into its children
(`4a6740`).
- **Original:** it spills vf1..vf5 to sp+90 on entry (`4a64e4`..`4a64f4`). It loads vf5 =
  sp+80 (the shape's radius +204 and a global scale) and vf1..vf4 = s0+150
  (`4a664c`..`4a665c`) for main's segment/sphere test `1f59c0` and `1f5ba0`. It restores
  vf1..vf5 on its exits (`4a6770`.., `4a67a0`..).
- **Native (`nativeBattleShapeTree` in `bozo/native_math.cpp`):** vf1..vf5 are the
  object-pair registers' rows 0..3 and 4, which `1f59c0`'s port reads. The loads fill
  them. The spill keeps them per call frame and the restore gives them back, so a child's
  call leaves its parent's registers as they were. Words are checked and frames verified; a
  restore without its spill is refused.
- **Test:** `vp2s-bozo-math-check` runs a parent and a nested child (spill, load, restore)
  and refuses a second restore.
- **Evidence:** the scripted battle passes it. The next boundary is main `1f5c8c` (entry
  `1f5c30`, from `1f5ba0`), still frame 63740.

### Battle object overlap 4a6c40: the battle's compile of 1f8aa0 (2026-11-22)

mod028 `4a6c40` runs main `1f8aa0`'s object-pair overlap algorithm, compiled separately (422
of its words differ, so it is not mapped by offset).
- **Spills:** SQC2 vf1..vf9 to sp+d0 on entry (`4a6cf4`..`4a6d14`), LQC2 back on each exit
  (`4a7034`, `4a7250`, `4a7290`). No native state: they write nothing and invalidate the
  object-pair registers, as 1f8aa0's do.
- **Basis lengths:** the two common-math 0x7f0 calls (`4a6e10` object s3 -> sp+b0, `4a6f40`
  object s2 -> sp+a0) are new `basisLengthSites` rows.
- **Overlap block (`4a6fa4`..`4a701c`):** radii from sp+c0, centres a1 = s5+10 and a0 =
  s4+10, transforms s3+150 / s2+150. It computes ((dx^2 + dy^2) - (r1 a.w + r2 b.w)^2) +
  dz^2 to sp+c0, with the same arithmetic as 1f8aa0's port (pair products, nearest
  rounding). It records vf1..vf9 as the object-pair registers for the shape tests that
  follow.
- **Native:** `nativeBattleObjectOverlap` in `bozo/native_math.cpp`, word-checked.
- **Test:** `vp2s-bozo-math-check` checks that the spill writes nothing, an exact overlap
  value (23), and refuses a centre that is not s5+10.
- **Evidence:** the scripted battle passes it. The next boundary is a VU0 site at `4a64e4`
  (entry `4a6470`, called from `4a6748`), still frame 63740.

### Battle advance 49c3b0: b += c (a.x k), a.x += a.y k (2026-11-22)

mod028 `49c3b0` (the scripted attack, frame 63740) steps a battle object.
- **Original (`49c7a4`..`49c7e8`):** QMTC2 t0 (f21) -> vf4; LQC2 vf1 = (s5), vf2 = (s2),
  vf3 = (s1); MULx.xyz vf5 = vf1 k; MULAw/MADDx vf2.xyz = vf2 + vf3 vf5.x; ADDy.x vf1.x +=
  vf5.y; SQC2 vf2 to (s2), vf1 to (s5). The last store is in the delay slot of `49c7e4`.
  Other lanes are stored as loaded.
- **Native (`bozo/native_math.cpp`, `nativeBattleAdvance`):** word-checked sites per call
  frame. Both results come from the loads. Stores without their loads are refused.
- **Later blocks:** the function's normalised difference (`49c834`) and distance
  (`49c8fc`) pass through the existing idioms.
- **Test:** `vp2s-bozo-math-check` covers exact values (w lanes kept) and refuses a store
  first.
- **Evidence:** the scripted battle passes it. The next boundary is a VU0 site at `4a6cf4`
  (entry `4a6c40`, sp in the scratchpad work stack), still frame 63740.

### Battle particle mode 4 (VU1 image 7): ribbons, ported (2026-11-22)

`NativeParticleDraws::capture` admits mode 4 and draws image 7's ribbons natively.
- **Which path:** the owner's VU rows are owner +230 + 16 row. The +220 REF opens with
  the VIF code UNPACK 0x2f qwords to row 0; row 36 = (1a0, 240), the output buffers,
  confirms it. Battle owner `1737ad0`: row 15 = (0, 1, 0, 0), so 15.w = 0 and the battle
  runs the first path (`0868`..`0f28`).
  - The second path (`0f38`..`1660`, 15.w set) is a fog variant. It writes XYZF2 with fog
    clamp(row 68 terms, 0, 255) and puts ADC through +2048 before FTOI4. It is not ported;
    15.w (+32c) set refuses.
  - Row 14.w = 2 (+31c) selects another lighting pass (`1a50`); it refuses too.
- **Subroutines `1670`..`1d78`:** identical to image 6's `1400`.. (only branch targets
  move). `1670` is the lighting pass the existing colour code transcribes: colour x row 13
  (+300), MINI row 0 (+230), MAX 0, skipped when row 14.x (+310) is set.
- **Correction:** `tools/vu_disasm.py` printed FCAND as `fcand vi03, 0x3ffff`. FCEQ,
  FCAND and FCOR always write vi01; the `03` is the top of imm24 = 0x03ffff, the last three
  CLIPW judgements. The tool is fixed. So the guard does feed ADC: `ibeq vi01` picks vi11
  (0xff0) or vi06 (0x8ff0, bit 15 = ADC) for each XYZ2 w word.
- **Per ribbon** (xtop qword: x = count, z = group = points per ribbon; records of 3 qwords):
  - The kind comes from the first point only (record +44, ILW at `0970`). The kind rows are
    2e9 + **5** kind: +2 (u0, v0, q0), +3 (u1, v1, q1), +4 tint.
  - T starts at v0 and steps by (v1 - v0) / (group - 1) per point. Both vertices of a point
    share T (the second vertex stores vf27.y, `0d30`); S is u0 / u1.
  - Direction in eye xy: first - next at the first point, prev - last at the last point,
    0.5 (prev - cur) + 0.5 (cur - next) between. d = dir x width (+32) x ERLENG. A zero
    direction gives ERLENG +max and 0 x max = 0: the battle's first frame has all 22
    points at one position, a zero-width ribbon.
  - Vertices: (p.x + d.y, p.y - d.x) and (p.x - d.y, p.y + d.x).
  - Colour: as modes 3/6.
  - The first point's two vertices always carry ADC, so no triangle bridges two ribbons in
    one GIF packet. A later vertex carries ADC when any vertex of the triangle it completes
    is outside the guard. Every FCAND the program uses is 4 or more cycles after its CLIPW.
  - The second vertex is divided by the first one's Q (`0b58`, `0d08`, `0ea8`). That equals
    per-vertex projection only while the screen w row has no x/y term, so a nonzero
    screen[12] or screen[13] refuses.
- **One pass:** image 7 never reads the pass header (VU 2e0). It draws once, with ALPHA
  variant 0 (VU 2e5).
- **Native:** each ribbon becomes the GS strip as a triangle list, (j-2, j-1, j) for every
  vertex j >= 2 without ADC. A group below 2 refuses (the VU loop would never end).
- **Test `vp2s-bozo-particle-ribbons`** (`tests/bozo_particle_ribbons_main.cpp`):
  - It reads image 7 from `mod001.elf` at test time (table 3141a0 entry 7 -> REF -> MPG
    uploads) and runs its words from the `0818` entry (lighting `1670`, then `0868`) in a
    small sequential VU1 interpreter. The interpreter uses pair semantics and the engine's
    `bozo::vu0` / `ps2f` arithmetic; ERLENG = rsqrt(1, x²+y²+z²).
  - 72 captures (groups 2..48, 1..3 chunks, two kinds, lighting on/off, coincident points,
    perspective w, a turned view) must equal the oracle's GIF output:
    - the same triangles in order (1407 drawn, 2161 ADC-culled);
    - XYZ within 1.5/16 px;
    - ST/Q to 1e-5;
    - RGBA exact.
  - It also checks the 5 refusals. Three deliberate mutations of the native code (vertex
    side, guard culling, T step) each fail it.
- **Evidence:** in the scripted attack, `22f160` now draws owner `1737ad0` (1 batch) at
  frame 63739. The next boundary is at frame 63740: "unported native VP2S algorithm at
  pc=49c7a4". It is a VU0 block in mod028 function `49c3b0`: `49c7a4` is QMTC2 t0, vf4,
  then LQC2 loads, on the scratchpad stack (sp 70003e00).

Analysis notes kept from before the port (the doc's earlier "2e9 + 3 kind" was wrong: 5
qwords per kind):
- **Image:** mode 4 selects VU1 image 7 (table `3141a0` entry 7 = mod001 `325240`). It is a
  REF to a VIF packet (0x16e qwords) with three MPG uploads (`0x6e0` x256, `0xee0` x256,
  `0x16e0` x213), about 725 pairs. Extract it by walking the VIF codes (STMASK +1 word,
  STROW/STCOL +4, UNPACK sized by vn/vl, DIRECT qwc) into a 16 KiB image. Read it with
  `tools/vu_disasm.py`.
- **Path when VU word 15.w is 0 (`0868`..`0f28`):** a ribbon (triangle strip) builder.
  - Per point: eye space from rows 77..80. The direction in xy (z = 0) is first - next at
    the start (`09d0`..`0a20`) and 0.5 (prev - cur) + 0.5 (cur - next) in the middle
    (`0bb0`..`0bd8`). ERLENG normalises it and the point's width (record -1 .x) scales
    it.
  - Two vertices at p.x +/- d.y, p.y -/+ d.x (`0a98`..`0ab0`).
  - Texture: S/T from the kind rows (`2e9` + 3 kind, +2 / +3), and T steps by (t1 - t0) /
    (count - 1) per point (DIV at `0980`, `addw.y` at `0b70`). Q comes from the
    projection.
  - Colour: point colour (record -2) times the kind tint (+4), MINI 255, FTOI0.
  - Each vertex: screen rows 52..55 then FTOI4; guard rows 56..59, CLIPW / FCAND -> the
    XYZ2 ADC bit (no drawing kick for that vertex).
  - The last point's path is at `0d80`.
- **Path when 15.w is set (`0f38`..`1660`):** a second variant, not read yet.
  Subroutines: `1670`..`1d78`.
- **Next:** transcribe both paths into `nativeParticleDraws` (mode 4 batches as strips, with
  ADC turning off each flagged vertex's triangle), and test them against a VU1 oracle over
  image 7.

### Battle stream-encrypted files: the offline extractor's missing assets (2026-11-22)

The scripted attack needed the mesh pack `01089cc800_000.mesh`. No asset existed: nothing
between disc 0x1008510e0 and 0x109949840 had been extracted.
- **Cause:** that region is encrypted as whole files.
  - The battle loader (mod028 `3936f0`) reads a file and looks its first word up in a
    six-entry (state, tag) table at 0x50fca0.
  - It then calls the battle core's decrypt job (mod027 `3698f0`) with multiplier 0xceb3,
    increment 0x1c7b, shift 5 and mode 2.
  - Per halfword: s = 0xceb3 s + 0x1c7b (mod 2^32), and the halfword is XORed with
    (s >> 5) & 0xffff (`368c90`). This matches all 64 KB of the battle's decrypted chain
    in RAM.
  - The plaintext is an ordinary SLZ chain (a `p@Ck` pack). `tools/extract.py` finds
    chains only by their plain headers, and `tools/vp2_archives.py` covers another cipher
    (pack member tables).
- **Tool (`tools/vp2_encrypted_assets.py`):** reads the key table from the mod028 image and
  scans every sector start for the six tags. It decrypts with a vectorised keystream (the
  LCG jumped per block), requires an SLZ/SLE chain, and writes each part with the
  extractor's naming (`<disc offset:010x>_<part:03d>`, `.pack` for p@Ck). Existing files
  must match, or it stops. The USA disc gives 190 files.
- **Then:** `tools/vp2_meshes.py` and `tools/vp2_textures.py`, with the texture index
  rescanned (26131 -> 27380 entries). The manifest has 5295 plain keys and 440 copies by
  provenance.
- **Not covered:** the decrypt job's other callers (mod028 `36e32c`, `3b7058`, `3ce700`:
  mode 4, keys from other sources).
- **Test:** `tools/test_vp2_encrypted_assets.py` checks the vectorised keystream against the
  game's loop across three blocks (odd length, three states), and a round trip.
- **Evidence:** the scripted battle loads model `e88d90` from its new mesh pack. The next
  boundary is the particle draw `22f160`: "native particle draw has no admitted scene/point
  owner".

### Battle emitter box 48a820: a fourth particle-box instance (2026-11-22)

mod028 `48a820` is a battle emitter's +18 method, called by mod001's particle driver at
`22ed30`.
- **Original:** per record it loads the point at +10 (`48a9cc`, LQC2 vf1 from v0) and grows
  vf26/vf27 by MINI/MAX (`48aa10`, `48aa14`). Those are the driver's box registers: loaded at
  `22ec9c`, published at `22efd8`.
- **Native (`nativeParticleBox` in `bozo/native_math.cpp`):** the box table now carries a
  load word, source register and emitter register per instance. This one is word d8410000,
  v0, and s6 (a0 is reused), with frame 0xf0. Its points join `NativeParticles`' explicit
  bounds for the driver frame, as the three mod003 instances' do.
- **Test:** `vp2s-bozo-particle-publications` grows the bounds through the new instance, and
  refuses an emitter that is not the frame's.
- **Evidence:** the scripted battle passes it. The next boundary is a battle model whose
  offline mesh pack is missing: `01089cc800_000.mesh` (object `e88d90`, site `239ff0`).

### Battle record shift 48ad10: a saved quadword fills the tail records (2026-11-22)

mod028 `48ad10` keeps a ring of 0x40-byte records.
- **Original:** LQC2 vf1 = the last record's +10 (`48adc0`). The CPU then shifts the
  records' +10 fields along (LQ/SQ), and SQC2 vf1 fills each remaining record's +10
  (`48ae0c`, a loop): a plain 128-bit copy of the saved value.
- **Native (`bozo/native_math.cpp`, `nativeBattleRecordShift`):** the saved quadword is kept
  per call frame and copied exactly. A fill without the save is refused.
- **Test:** `vp2s-bozo-math-check` fills three records with the saved value after its source
  was overwritten (NaN and -0 bit patterns kept), and refuses a fill without the save.
- **Evidence:** the scripted battle passes it. The next boundary is a VU0 site at `48a9cc`
  (entry `48a878`), still frame 63739.

### Battle segment points 48b260: A t + B u per record (2026-11-22)

mod028 `48b260(object, index)` fills up to 0x16 records of 0x40 bytes along the segment
`49f310` built.
- **Original:** LQC2 vf1 = A (+0), vf2 = B (+10) once (`48b280`, `48b284`). Per record:
  QMTC2 t (from 1, minus the step) and u (from 0, plus the step) into vf3.x / vf4.x
  (`48b2d0`, `48b2d4`); MULAx/MADDx.xyzw vf3 = A t + B u; SQC2 to the record's +20
  (`48b314`).
- **Native (`bozo/native_math.cpp`, `nativeBattleSegmentPoints`):** word-checked sites per
  call frame. A store without the points or that record's weights is refused.
- **Test:** `vp2s-bozo-math-check` runs five records (t = 1 .. 0 by .25) exactly, and refuses
  a store without weights.
- **Evidence:** the scripted battle passes it. The next boundary is a VU0 site at `48adc0`
  (entry `48ad10`), still frame 63739.

### Battle half vectors 49f310: two vectors halved into a new object (2026-11-22)

mod028 `49f310` (reached by the scripted attack) allocates a battle object and fills it.
- **Original:** QMTC2 t0 (0.5f) -> vf3; LQC2 vf1 = (s4), vf2 = (s3); MULx.xyz both by
  vf3.x; SQC2 vf1 to the object (a1 / s1) and vf2 to its +10 -> {xyz * 0.5, w}. Two copies:
  `49f418`, `49f4e0`.
- **Native (`bozo/native_math.cpp`, `nativeBattleHalfVectors`):** word-checked sites per
  call frame. Both results come from the loads, which are made before either store. Stores
  without their loads are refused.
- **Test:** `vp2s-bozo-math-check` runs both copies with exact halves (w kept), and refuses a
  store first.
- **Evidence:** the scripted battle passes it (frame 63739). The next boundary is a VU0 site
  at `48b280` (entry `48b260`, from `48bb54` in `48baa0`, which `49f310` calls next).

### Battle input: scripted attacks, and particle textures by provenance (2026-11-22)

The battle waits for commands, so `tools/pad_scripts/battle_0x18_attack.txt` drives it from
the map 79 state (`--load-state map79_63350.state --battle 0x18`, absolute frames). It walks
UP for 120 frames from 63560, then tries Square (Alicia) and Cross (Rufus) in ten windows,
walking a little between them. It needs `--frames 66000`.
- **First new code reached:** the particle draw `22f160` (mod001) loads `36317076:3ac`
  ("vp16"), whose 21 disc copies are not all alike.
- **Native (`bozo/native_particle_draws.cpp`):** that draw now resolves its key by the
  origin of the texture header its info block names (info + *(info+c)), through
  `NativeTextures::resolve`. The game-manager check still compares the raw key.
- **Evidence:** the attack starts. At frame 63720 the side-on attack view is up with the
  party, the Rhino, the button icons and the PLAYER HP / AP bars, all native. The particle
  tests pass. The next boundary is a VU0 site at `49f418` (entry `49f3b4`) at frame 63739.

### Battle scratchpad work stacks: mod028's eight switches parked like mod001's (2026-11-22)

A queued handler found thread 1's only live frame with sp in the scratchpad (70003e60 at
`47d290`, then 70003430 at mod001 `1f8f08`). The kernel takes handler stacks only from the
thread's declared RAM stack.
- **Original:** some battle passes run on a scratchpad work stack: saved = sp; t0 =
  70003ff0; `move sp, t0`; the call; `move sp, saved`. mod001 `2bf040`/`2bf058` (s1) was
  already parked. mod028 has the same idiom:
  - `47ddb8`/`47ddc4` (s1, around the map pass `47cdf0`);
  - six with s0, whose entry is the call's delay slot: `3d740c`, `3fc3bc`, `3fcacc`,
    `3fd09c`, `42499c`, `424eac`, each returning at the next word.
- **Native (`bozo/native_kernel.cpp`, `nativeWorkStackSite`):** a site table with the saved
  register per pair. Entry parks the RAM sp (the kernel's `parkThreadStack`); return resumes
  it. Handlers queued meanwhile get their stack below the parked RAM sp. The mod028 words
  are checked (`move sp, t0` / `move sp, s1|s0`). The kernel's mod028 list adds the 16
  sites.
- **Test:** `vp2s-bozo-kernel` parks and resumes `47ddb8`/`47ddc4` and `3d740c`/`3d7410`,
  checks the handler stack below the parked sp, and refuses another overlay's words and a
  saved register that is not the sp.
- **Evidence:** `--battle 0x18` runs the whole 65000-frame budget with no boundary
  (frame 64980: party, the Ballistic Rhino, target and HP panels, minimap, turn markers, AP
  bar and the red range area, all native).

### Battle flash element 172080: the task's 255, a factor table per vertex group (2026-11-22)

Class `172080` is the second battle task with an animated vertex element.
- **Original:** its slot +1c, mod028 `47cdc0`, resets the cursor +3c and ends with QMTC2 t0
  = 255.0f -> vf23, MULx.w vf23.w = vf0.w * vf23.x (`47cdd8`, `47cddc`), then returns. Only
  its element draw +10, `47ccf0`, reads vf23.w, in a later call.
- **Rule (user decision 2026-11-21, as for `171f20`):** each task keeps the value its own
  `47cdc0` loaded (always 255).
- **Draw (`taskFlashMesh` in `nativeUvAnimation`, checked against the USA bytes, fnv
  4ccd27596acefa72):** per group of 4 stream vertices:
  - a 24-bit index from 3 bytes at +34 + cursor (cursor += 3);
  - k = byte (+38)[index] / 128 (EE FPU);
  - the group's first colour c (PEXTLB/PEXTLH, ITOF0);
  - vf21 = (c.rgb, 255 - c.a), vf20 = c + vf21 k;
  - FTOI0, keeping each lane's low byte, stored for all four vertices.

  The cursor is written back.
- **Test:** `vp2s-bozo-math-check` runs two groups through the animator (k = 0.5 and 1,
  including byte wrap), checks the cursor, and refuses a draw without its 47cdc0.
- **Evidence:** `--battle 0x18` runs to frame 63923. The next boundary is a native handler
  at `47d290` running with the stack in the scratchpad (sp 70003e60).

### Battle point scale 47e8c0: points times vf30.x before packing (2026-11-22)

mod028 `47e8c0` builds battle strips through the vertex packer `4d7060`.
- **Original:** QMTC2 t0 -> vf30 at `47ec2c` (0.4f, the delay slot of `47ec28`, so every
  path runs it). Then four blocks (`47ecc4`, `47ed9c`, `47ef64`, `47f0ec`): LQC2 vf1 = (v0),
  MULx.xyz vf1 *= vf30.x, SQC2 back to (v0) -> {p.xyz k, p.w}.
- **Native (`bozo/native_math.cpp`, `nativeBattlePointScale`):** word-checked sites. vf30 is
  kept per call frame. A block without the scale, or storing elsewhere than it loaded, is
  refused.
- **Test:** `vp2s-bozo-math-check` runs all four blocks against the ps2f product (w kept), and
  covers both refusals.
- **Evidence:** `--battle 0x18` passes it to frame 63486. The next boundary is a VU0 site at
  `47cdd8` (entry `47cdc0`, called from the task loop `218b58`).

### Battle textures by load provenance: each enemy pack's BM01:1 (2026-11-22)

The battle texture set (object `e69600`, writer `877680`) loads `31304d42:1` ("BM01"): 53 enemy
packs each carry their own 128x64 4-bit BM01:1, with different content. The manifest
deliberately omitted the ambiguous key, so the flush `3cd1b0` was refused.
- **Manifest (`tools/vp2_bozo_texture_manifest.py`):** a key whose copies differ, all of them
  converted, is listed per copy as `tag index name pack offset`. The pack is the decoded
  part's stem `{disc:010x}_{part:03}`, the offset that of its texture header, as
  `tools/vp2_textures.py` indexes it. The USA disc gives 277 such copies; a key with an
  unconverted copy stays absent.
- **Runtime (`bozo/native_textures.cpp`):**
  - Each distinct conversion of a key gets a synthetic key {tag, 0x80000000 | variant << 16 |
    index}, numbered in manifest order. It is stable, so save states keep (tag, index)
    unchanged.
  - `resolve(key, header origin)` picks the copy at the origin of the loaded FIS file's
    texture header (FIS+10 + *(FIS+1c)).
  - The battle image loader `36b5d8` and the texture set `3cd174`/`3cd1b0` publish through
    it.
- **Pixel formula corrected:** the set's pixel data is FIS+10 + *(D+8) + 80, as its chain
  builder computes it (`3cd760`). The earlier D+10 + *(D+10) + 80 only agreed by
  coincidence: BM01's D+10 holds 0x101 on the disc.
- **Test:** the texture-publication test resolves three copies (two sharing a conversion)
  and loads them. It refuses another offset, the bare key, a disc-level origin, another
  key's copy, a key listed both ways, and a malformed pack name.
- **Evidence:** `--battle 0x18` publishes BM01:1 as copy 3 (palette block 3d88, pixels 30e0)
  and reaches frame 63485. The next boundary is a VU0 site at `47ec2c` (entry `47eb24`).

### Battle triangles: the 42fec0 writer through 42df80 (2026-11-21)

`42df80` was reached with 3 corners (object `e69600`, a small Gouraud triangle fading from
alpha 0x50 to 0).
- **Original:** the triangle writer mod028 `42fec0` reserves space, writes its own header and
  calls `42df80` with 3 corners. The header is flat 50d420 (PRIM 243: RGBAQ, XYZ2 x3, NOP;
  64 bytes) or Gouraud 50d430 (PRIM 24b: (RGBAQ, XYZ2) x3, NOP; 80 bytes). The zero word
  `42df80` writes after the corners (`42e1c8` / `42e23c`) is that NOP.
- **A wrong turn, corrected:** before reading the packet, I first assumed the 4-corner header
  and asked the user about bytes the GS would read past the primitive. The triangle header
  shows the packet is complete. The answer chosen (draw the three corners as one triangle)
  is what the GS draws.
- **Native (`bozo/native_battle_sprites.cpp`):** `polygon()` accepts 3 corners. `strip()`
  checks the triangle headers and counts 64 / 80 bytes. The triangle is drawn as a strip
  whose fourth corner repeats the third (an empty second triangle). Textured triangles are
  refused (42fec0 has no ST header). The dispatcher checks `42fec0` against the USA bytes
  (fnv ee6b3c0b773a0526) and the two tags.
- **Test:** `vp2s-bozo-battle-sprites-check` records the battle's Gouraud triangle and a flat
  one. It refuses flat bits under the Gouraud header, a textured or 2-corner polygon, and the
  4-corner header.
- **Evidence:** `--battle 0x18` passes it. The next boundary is a texture without offline
  provenance, `31304d42:1`, at the texture-set flush `3cd1b0` (writer `877680`).

### Battle colour element 171f20: the task's own colour pair (2026-11-21)

Class `171f20` is a battle task with an animated vertex element.
- **Original:** its slot +1c, mod028 `47a9b0(task, object)`, ends with LQC2 vf21 =
  object +9a0, vf22 = +9b0 (`47aa5c`, `47aa60`: the pair `47ae40` fills) and returns. Only
  its element draw +10, `47a910`, reads vf21/vf22, in a later call (from the animator
  `219210`). Other code that also uses those registers runs in between, so on the PS2 the
  blend gets whatever they last held.
- **Rule (user decision 2026-11-21):** each task keeps the pair its own `47a9b0` loaded.
- **Native (`bozo/native_math.cpp`):**
  - `nativeBattleTaskColours` takes the two loads (the source must be the object's +9a0).
  - `taskColourMesh` is the element in `nativeUvAnimation`, checked against the USA bytes
    (fnv 3a7920c6b9ab95d9). It colours the 4-byte vertex stream two vertices at a time.
    From the cursor +34 and the phase +40 (EE FPU): t = phase + entry, minus 2 when not
    t <= 1, then |t|; u = 1 - t. The colour is FTOI0(pair.a t + pair.b u), with the low
    byte of each lane kept (PPACH/PPACB). The cursor is written back as its final value - 4.
  - A draw without its task's pair is refused. The pairs are not in save states.
- **Test:** `vp2s-bozo-math-check` runs a 6-vertex mesh through the animator: three pairs
  including the wrap, the cursor, refusal without a pair or with another source, and later
  object changes not reaching the task.
- **Evidence:** `--battle 0x18` passes it to frame 63484. The next boundary is a 3-corner
  polygon from `42df80` at `42e144` (object `e69600`).

### Battle band writer 383cb0: three Gouraud strips read back (2026-11-21)

The battle sprite writer `ebc290` (object `ebc130`, class `16ee30`) reached its flush
`42d4f0` with 608 bytes no recorder owned: ALPHA, then six untextured alpha-blended Gouraud
strips (PRIM 24c, four corners each, depth fff4dd).
- **Original:** they come from mod028 `383cb0(object, index)`, called twice. It does not use
  the shared header `42ec70`. From the object's two rows of four points it writes three
  strips after one reservation (`120fa0`): the object's GIF tag (+d0/+d8), PRIM 24c, then
  per corner RGBA (`sw`: Q keeps stale buffer bytes, unused without a texture) and XYZ2 =
  16 x | 16 y << 16 | fff4dd << 32, then a NOP.
- **Ruled out:** the rotated paths of `42df80` and `42ed50` were checked first. They write
  Q = 1.0, while these packets carry stale Q, so they were not hooked (not exercised here).
- **Native (`bozo/native_battle_sprites.cpp`, `band`, site `3843a0`):** the code is checked
  against the USA bytes (fnv 23a73ec964306dc5). At the site (s4 object, s3 writer, v0 the
  end), the three strips are read back from the packet the game wrote, never recomputed:
  - the tag, PRIM, NOP and depth must match;
  - the packet must be three strips long, from the writer's open end;
  - all three are checked before any is recorded.

  The flush's byte account counts them as polygons (96 bytes each).
- **Test:** `vp2s-bozo-battle-sprites-check` records three strips (stale Q bytes included),
  and refuses a short packet, another writer, a NOP, a depth and a tag that differ, with no
  partial record.
- **Evidence:** `--battle 0x18` flushes `ebc130` with 6 sprites. The next boundary is a VU0
  site at `47aa5c` (entry `47a9d8`).

### Battle corner crosses 481260: the side-axes block natively (2026-11-21)

mod028 `481260` (called from the copier worker at `47fa4c`) tests the four corners of an
object against two axes.
- **Original:** LQC2 vf1, vf2 = the object's +a00 + 32 a1 and +10 (`4813f4`, `4813f8`),
  once. Then, per flagged corner: vf26 = sp+50 (the base), vf27 = the corner (its y set to
  sp+54 first), n = normalize(vf27 - vf26) (ADDAy/MADDz with vf31 = 1, RSQRT), vf10 =
  vf1 x n, vf11 = vf2 x n (OPMULA/OPMSUB). SQC2 stores both to scratchpad 3fe0 / 3ff0, and
  the CPU reads their y signs.
- **Native:** the same formula as `3e9764`, so `nativeBattleSideAxes`
  (`bozo/native_math.cpp`) now takes a role per word-checked site and covers both tables.
  As before, the stores write xyz only.
- **Test:** `vp2s-bozo-math-check` covers two corners (n = z, then n = x) with the stored w
  lanes untouched, and refuses a store without the axis loads.
- **Evidence:** `--battle 0x18` passes it. The next boundary is the battle sprite writer
  `ebc290` at its flush `42d4f0`: 608 bytes of content that no recorder owns (0 sprites).

### Battle copier worker 47f5a0: timer-0 reads as the frame's first line (2026-11-21)

mod028 `47f5a0` is the time-sliced worker of mod027's streaming copier.
- **Original:** the copier calls it at `36937c` with a1 = its deadline - T0. The worker sets
  its own deadline T0 + a1 - 3, saves its progress (+d84..+d8c) and returns once a timer-0
  COUNT read passes it. Its nine reads are at `47f60c`, `47f824`, `47f894`, `47fb4c`,
  `47fe0c`, `480604`, `480838`, `4809ac` and `481074`. Its step count +d80 caps the work at
  0x1e steps.
- **Native (`bozo/native_seed.cpp`, kind 'c'):** the copier's existing rule applies. There
  is no scan-out, so each read is the frame's first line (0), and the worker is never cut by
  PS2 scan timing. Its saved-progress path stays as written. The sites are word-checked,
  and the kernel's mod028 block checks the words and lists them as native.
- **Test:** `vp2s-bozo-seed-check` checks that each read sets only its destination
  register, to 0, and that another word at the address is not claimed.
- **Evidence:** `--battle 0x18` passes them. The next boundary is a VU0 site at `4813f4`
  (entry `481260`, called from `47fa4c`).
- **Note:** `tests/test_bozo_kernel.py` already fails without this change: COP0
  performance consumer at `146104` in main.

### Battle 47bfa4: point advance and colour scale as macro idioms (2026-11-21)

mod028 `47bfa4` places an object relative to a battle anchor. It uses two short VU0 blocks,
which are now `nativeMacroIdiom` entries (`bozo/native_math.cpp`).
- **`advance` (`47c108`):** LQC2 vf1 = sp+c0 (point), vf2 = sp+d0 (direction). The FPU
  computes k = (f2 + f1) + 0.5 f3, and MFC1/QMTC2 move it from t0 to vf3. MULAw.xyz ACC =
  vf1*1; MADDx.xyz vf1 = ACC + vf2*k; SQC2 -> {p + d k, p.w}. It has the same shape as
  `scaledsum`, with the point and direction registers swapped.
- **`colourscale` (`47c280`):** LQC2 vf1 = the +9a0 colour (from `47ae40`); QMTC2 t0 -> vf2
  (1/128); MULx.xyz vf1 *= k; MULx.w vf1 *= vf0.x; SQC2 -> {rgb/128, w*0}.
- **Test:** `vp2s-bozo-math-check` compares 128 cases of each, with the game's words, against
  the ps2f oracle (random scale and upper lanes).
- **Evidence:** `--battle 0x18` passes both. The next boundary is a timer-0 COUNT read
  (`10000000`) at `47f5a0`.

### Battle generated meshes without normals: writer byte +d1 (2026-11-21)

The battle writer subclass 174f90 (mod028 kick `4d75f0`) can leave the normals lane out
of a generated mesh. The native mesh check refused it (`4d7ef0`: "header outside its
sections (size 976 of 976, 40 vertices, 1 strip)"): six sections with a material, where it
expected seven.
- **Original:** with the writer's byte +d1 set, `4d7858` branches past the normals lane, and
  `4d7a28` writes the STCYCL 4/1 (01000104) before the UV lane instead. The battle mesh
  seen: header, material, strips, UVs, colours, packed positions (V3-16, +d0 = 2), routine 8,
  lighting mode 0.
- **Native (`bozo/native_models.cpp`):** a UV lane right after the strips means no normals.
  The section count must then be 5 + material, and the stride sits before the UV lane.
  The VU rows would keep an earlier mesh's normals (memory this mesh never writes), so the
  normals are NaN and nothing may read them:
  - publication refuses routines 2/4/20/26/36/40 and lighting modes other than 0;
  - the draw also refuses point and spot lights, or a borrowed material in another mode.
- **Test:** `vp2s-bozo-spr-writer` admits the route's mesh without normals, and refuses
  mode-1 lighting, a missing stride, and a missing material lane.
- **Evidence:** `--battle 0x18` passes it; the next boundary is an unported VU0 site at
  `47c108` (entry `47bfa4`).

### Battle vertex packer 4d7060: FTOI4 position natively (2026-11-21)

mod028 `4d7060` (sibling of the ported packer `4d7150`) turns the a1 position into 12.4 fixed
point before packing x, y, z as halfwords into its builder.
- **Original:** LQC2 vf1 = a1 (`4d7068`), FTOI4 (`4d706c`), SQC2 to t2 = sp+0 (`4d7070`).
- **Native:** the three sites join `nativeBattleVertexPack` (`bozo/native_math.cpp`):
  `vuFtoi` with 4 fractional bits, truncated and saturating. The destination must be the
  frame's sp+0.
- **Test:** `vp2s-bozo-math-records` checks (1.5, -2.25, 100.03, 0) -> (24, -36, 1600, 0)
  and refuses another destination.
- **Evidence:** `--battle 0x18` passes it. The next boundary is the generated-mesh check at
  `4d7ef0` (entry `4d75f0`): "header outside its sections (size 976 of 976, 40 vertices,
  1 strip)".

### Battle colour pair 47ae40: two RGBA bytes to VU0 floats natively (2026-11-21)

mod028 `47ae40(object, a1, a2)` turns two packed RGBA byte colours into float vectors.
- **Original:** the CPU widens each colour to four words (PEXTLB/PEXTLH with zero;
  compiled MMI). QMTC2 moves t0/t1 to vf1/vf2 and 0.5f to vf3. ITOF0 converts them,
  MULx.xyz halves r, g, b, and SQC2 stores them to +9a0/+9b0. The alpha word keeps its
  byte value (w is not scaled).
- **Native (`bozo/native_math.cpp`, `nativeBattleColourPair`):** word-checked sites. The
  QMTC2 sources are captured per call frame and the stores computed exactly (the lanes
  must be bytes).
- **Test:** `vp2s-bozo-math-records` checks (128, 64, 255, 128) -> (64, 32, 127.5, 128)
  and (0, 1, 2, 3) -> (0, 0.5, 1, 3).
- **Evidence:** `--battle 0x18` passes it; the next boundary is `4d7068` (entry `4d7060`).

### Battle ground plane 4981b4: the VU0 triangle plane natively (2026-11-21)

mod028 `4981b4` fits a plane through an object's three ground points: P0 = +8f0, P1 = +900,
P2 = +910.
- **Loads:** vf1 = P0 before the first `4ab730` call. vf2 and vf3 are loaded after the CPU
  may have set their y to P0's.
- **Plane:** a = normalise(P1 - P0), b = normalise(P2 - P0) (ADDAy/MADDz sums, RSQRT);
  n = a x b (OPMULA/OPMSUB); n.w = -(n . P0). It is stored to sp+80, then negated and
  stored again when n.y < 0.
- **Slope:** the CPU's k = -1/n.y enters vf1 by QMTC2. vf30 = (n.x k, 0, n.z k, n.w k) is
  stored to +8c0 (y = f(x, z)). Its y lane is the 0 the block's own ADDy.y wrote.
- **Native (`bozo/native_math.cpp`, `nativeBattleGroundPlane`):** word-checked sites with
  the points kept per call frame (ps2f, nearest). Stores without their loads are refused.
- **Matrix product:** the one that follows (`498364..4983d0`) is the existing
  matrix-product idiom.
- **Test:** `vp2s-bozo-math-records` covers a flat plane through y = 1 in both windings
  (the CPU flip) and its slope, and refuses a store without the loads.
- **Evidence:** `--battle 0x18` passes it; the next boundary is `47ae78` (entry `47ae40`).

### Battle column capture and UI completions: the first complete native battle frame (2026-11-21)

The colour readback at `29a4dc` (PSMCT24) came from mod028's column capture class (vtable
`175290`). It runs as a state machine at +1ea:
- **State 2 (`4de910`):** reads the frame back as nine 64-pixel columns into image
  records at `align128(+94) + k * (+1e4 & ~15)`, through readback nodes `+98..`.
- **State 3, per column (`4de130`):** uploads each record into a transient texture-cache
  allocation ('kuri', `29d9b0`/`29c5e0`, a type-3 chain) and draws it as one sprite
  (PRIM 356, UV (0.5, 0.5) to (64, height), placement from +1a0..).
- **Flush (`4dde60`):** enqueues the uploads (`386300`) and flushes the draw writers
  (`120eb0`); the last one has owner +90.
- **Native (`bozo/native_column_capture.cpp`):**
  - `4de910`'s entry registers the effect: its nodes, records and a kept engine image
    (the capture fade's slots).
  - At the readback completion, a registered node's colour request copies the frame drawn
    so far into that image, once per capture. `NativeDepthProbes::complete` now hands
    colour requests to the owner and refuses unowned ones. The readback sits at its place
    in the scene's list, so the frame drawn so far is what the PS2 reads.
  - The records' pixels in EE RAM stay unwritten: only the upload read them, and its
    enqueue (`4ddea0`) is retired.
  - Each sprite is recorded where `4de130` computed it (`4de718`; the build's end at
    `4de888`). Its TEX0 must have the record's format, TCC 0 and a large enough area.
  - At the flush (`4dded0`/`4ddef4`) the sprite is drawn from column k of the image
    (nearest, modulate, alpha blend, no depth), under a lease checked like the UI writers'.
  - The game reads 1 + 224 * +1dc = 417 rows of a 416-row frame. The extra row clamps to
    the frame's last row, the battle-entry capture's rule for texels past its snapshot.
- **Completions:** no native queue completes `120eb0`'s owner jobs. The 3cd0c0 UI family
  completes through its texture set's patched enqueue, but these two flushes had no path:
  - the base UI flush `42d4c0` (class `16ef10`'s HP panels; its `jr ra` at `42d4f8` becomes
    `j 42d4a0`);
  - the column flush (`4ddf20` becomes `j 4ddb70`).

  Both enter their class's own completion (`21c9a0`, the scene's) with a0 set in the delay
  slot, as the screen rectangle's flush does. Without them the scene waited on +40ac
  forever.
- **Tests:**
  - `vp2s-bozo-column-capture` (new): the nine requests with the battle's values (PSMCT24,
    64 x 417), the first frame's column-1 sprite (1824,1840 to 1888,2256), the build end,
    the flush lease and the last column's completion.
  - `vp2s-bozo-battle-sprites` still passes with the completion change.
- **Evidence:** `--battle 0x18` ends frame 63480, the first complete native battle frame.
  It shows the stage, the enemy and the UI (party HP panels, AP gauge); the nine columns
  draw 1:1 (identity placement). The next boundary is an unported VP2S algorithm at
  `4981f0` (entry `4981b4`).

### Battle camera projections: four in-place program-0 copies natively (2026-11-21)

mod028 projects points through the battle camera with VU0 program 0 in four places that
load the rows themselves: `384b0c`, `384b74`, `387330` (in `386fbc`) and `4c8670`.
- **Layout (each copy):** R..R+c loads LQC2 vf1..vf4 from the camera rows
  `*(*(*36d880+80)+18)`. R+14 loads LQC2 vf5 (the point). Then come VCALLMS 0 (R+20),
  CFC2.I t1/vi0 (R+24) and SQC2 vf6 (R+2c). Only the base registers differ between copies.
- **Native (`bozo/native_math.cpp`, `nativeBattleCameraProjection`):** each copy's words
  are checked from its rows register. The rows and point are captured, and the store
  writes `program0Projection` (the same formula as the battle unit and flare projections);
  t1 = 0. A store without its rows and point is refused.
- **Not ported yet:** the eleven other `VCALLMS 0` sites in mod028 carry their rows over
  from earlier code (like `4d10a0`); each needs its own analysis.
- **Test:** `vp2s-bozo-math-records` covers `387330`: rows diag(2,2,2,1), point (1,2,3,4)
  -> (0.5, 1, 1.5, 0.25). A second store is refused.
- **Evidence:** `--battle 0x18` passes it. The next boundary is a graphics-memory readback
  in format 1 (PSMCT24) at `29a4dc` (entry `29a4b0`); only depth formats are ported.

### Battle side axes 3e9470: two VU0 cross blocks natively (2026-11-21)

mod028 `3e9470` (a battle UI class's placement routine) runs two VU0 blocks.
- **Block 1 (`3e9764..3e97bc`):** loads a = sp+170, b = sp+180, P0 = sp+1a0 and
  P = sp+160. It normalises d = P - P0 (ADDAy/MADDz sum, RSQRT, MULq) and stores
  a x n and b x n (OPMULA/OPMSUB) to sp+100/110.
- **Block 2 (`3e989c..3e98e0`):** runs in the following loop, around the `214100` calls.
  It reloads only P (sp+e0) and reuses a, b, P0 and vf25 from block 1. Its results go to
  sp+c0/d0.
- **Native (`bozo/native_math.cpp`, `nativeBattleSideAxes`):** word-checked sites. The
  loads are kept per call frame and the formula is computed at the vf10 store (ps2f,
  nearest). Block 2 without block 1 in the same frame is refused.
- **Stores write xyz only.** Their w lanes would be VU registers this function never set,
  and it reads back only the y lanes (sp+104/114, sp+c4/d4), so w keeps its memory value.
  The variant at `481434` (vf1/vf2 from elsewhere) is not ported.
- **Test:** `vp2s-bozo-math-records` covers both blocks (cross products of unit axes, w
  lanes untouched) and refuses block 2 alone.
- **Evidence:** `--battle 0x18` passes it; the next boundary is `387330` (entry `386fbc`).

### Battle UI quads: polygons, rectangles and every build drawn natively (2026-11-21)

The battle UI's second primitive family draws 4-corner triangle strips after the header
`42ec70`, which picks one of four REGLIST forms from the descriptor's mode bits (4 = Gouraud,
8 = textured): flat `244` (tag `50d440`, 64 bytes), Gouraud `24c` (`50d470`, 96), textured
`254` (`50d460`, 96), both `25c` (`50d480`, 128; ST with Q = 1). Two writers fill it: the
polygon writer `42df80` (corners computed into `sp+e0`, called from `42ec20` and directly
by many classes) and the rectangle writer `42ed50` (axis-aligned, 12.4 edges).
- **Native (`bozo/native_battle_sprites.cpp`):**
  - `42df80` is recorded at `42e144`, after its unrotated corner loop, and `42ed50` at
    `42efe0`, where its two unrotated paths join (x0 = v1, y0 = t0, x1 = v0, y1 = a0, z = s3).
    One shared strip record checks the header at the writer's open end and takes the
    colour(s), depth and ST. ST comes from the image record's texels (`0x397fffd5 * texel`)
    or from the descriptor's corner floats (admitted only as an axis-aligned rectangle).
    Rotated paths and other corner counts are refused.
  - Builds now open at the game-wide ALPHA writer `120860`: a call with 0x44 on a freshly
    reset writer (+8 = +c = base + 0x40) opens one. The first sprite, polygon or flush
    binds and checks the object (battle UI family, its +bb writer). This replaces the 27
    word-matched build sites, which missed several reset idioms (e.g. `4d1650`).
  - Selection pairs outside `3cd330` (13 sites, found by their palette load
    `lui 0x130` + `jal 120740`): the delay slot of the second `120740` call ORs the TEX0;
    it is read from that OR's two registers. These are the UI sheet (PSMT4HH) and 8-bit
    PSMT8H images (e.g. `4f2874`).
  - Untextured strips draw with an untextured material; Gouraud ones carry per-corner
    colours (`NativeUiSprite::gouraud`).
- **Battle image loader fix:** `36b4a0`'s blocks were swapped. a3 -> s4 is the pixel block,
  and t0 -> s3 the palette block, whose part uploads the file's palette
  (FIS+10+*(FIS+24)). Palettes now publish at their real blocks (3fc0.., 3ff0).
- **Repaletted images:** a TEX0 may pair one file's pixels (pv02 `1e3` at 2600) with a
  palette-only file's palette (`1df` at 3fc4). `NativeTextures::blockImage` builds that
  combination once (indexed formats only).
- **Tests:** `vp2s-bozo-battle-sprites` covers flat, Gouraud, textured and rectangle strips
  with the battle's values (the Gouraud bar 80101010, the textured panel texels
  5e8/738/f68/b68), the 120860 opening rules and the extents. `vp2s-bozo-textures` covers
  `blockImage`.
- **Evidence:** `--battle 0x18` now flushes four UI objects natively in its first UI frame
  (~63479): `eb0b40` 19 sprites; `ebaaf0` 2 polygons; `ea03d0` 15 (sprites, Gouraud bars,
  3 selections); `e8bcd0` 56 (sprites, panels, rectangles, 25 selections). Not yet checked
  on screen: the run stops in that same frame.
- **Next boundary:** an unported VP2S algorithm at `3e9764` (entry `3e970c`).

### Battle 2D sprites: the UI family's sprite lists drawn natively (2026-11-21)

The battle's 2D UI objects build their draw lists in one of two writers (`+90`/`+94`,
chosen by `+bb`) and flush the other (`+bc`) a frame later through `120eb0`, from
`3cd0c0` (the texture-set classes `174e30`, `175450`, ...) or the base flush `42d4c0`
(`174300`). A build method resets its writer and writes ALPHA_2 = 0x44 (`120860`), then
texture selections and sprites from the shared writer `42db50` (REGLIST tag at `50d450`:
PRIM 0x256, RGBAQ, ST/XYZ2 twice).
- **Native (`bozo/native_battle_sprites.cpp`):**
  - The writer reset is hooked in all 27 build methods: the delay slot of their `120860`
    call, found by its exact words; the object register comes from the `addu` or the
    method's `move sN,a0`.
  - Texture selections are recorded as graphics-memory blocks:
    - `3cd330`'s 8-bit path (one TEX0);
    - its 4-bit path (palette load plus TEX0 composed from the image record);
    - `4f0e90`'s battle UI sheet (512x256 PSMT4HH, from the layout table
      `*(36d880)+0x68`).
  - Each sprite comes from `42db50`'s joined corner path (`42ddd8`): 12.4 corners, z,
    colour `+24`, and ST from the descriptor's floats or the image record's texels
    (`0x397fffd5 * texel`).
  - At the flush the writer must hold exactly ALPHA, the selections and 64 bytes per
    sprite. Pictures are then resolved, because the same frame's texture-set upload
    publishes them after the build. The list is drawn with the UI material, and the
    scalar flush keeps its bookkeeping.
- **Texture set:** the upload method now accepts any class running `3cd0c0` (owner vtable
  = vtable + 84, completion `44d590`).
- **Test:** `vp2s-bozo-battle-sprites`. It covers the build, selections, both ST paths,
  corner and depth limits, and the flush checks. The texel case reproduces the first
  sprite's ST words from the battle (`3bbfffe0 3e51ffdd 3dcbffde 3e96ffe7`).
- **Evidence:** `--battle 0x18` draws class `174e30`'s list natively (19 sprites, 1 texture)
  at about frame 63470.
- **Next boundary:** class `174fb0` (build `4d8740`) writes quads through the second
  primitive family: header `42ec70` (flat 0x244, textured 0x254, Gouraud 0x24c/0x25c;
  REGLIST tags `50d440..50d480`) with the vertex writers `42df80`/`42ed50`.

### Battle texture set 174e30: images published, its sprite draw next (2026-11-21)

The battle's frame-cycling uploads come from mod028 class `174e30` (method `3cd0c0`):
for each image of its current set it queued a type-3 chain on the graphics queue
(`35dd78`), the last with the owner `+c0` (completion thunk `44d590` -> `3cc900`,
which tail-calls `21c9a0`). Each chain is REF(0x70-byte image packet)/REF(data)
pairs, a CNT tail (TEXFLUSH and a TEX0_2 write) and END. Each pair uploads one FIS
file's palette (`FIS+10+*(FIS+24)`, then +80) or pixels (descriptor
`D = FIS+10+*(FIS+1c)`, packet `D+10+*(D+10)`, then +80) as a CT32 rectangle.
- **Native:** both enqueues are patched (`3cd170` now calls `3cc900`, `3cd1ac` is
  gone). Their delay slots publish the file under the packet's BITBLTBUF blocks, as
  the battle image loader does; the chain shape, CT32 format, rectangle size and
  the owner's completion are checked. The route publishes `iruk:11c` (palette
  `3d74`, pixels `36a0`).
- **Not covered by a unit test:** the textures suite has no host for this site;
  the evidence is the battle run's queue trace.
- **Next boundary:** the same class flushes its GS packet through `120eb0`
  (writer `+90`, caller `3cd21c`): about 20 screen-space textured sprites (REGLIST
  PRIM 0x256, RGBAQ, ST, XYZ2 twice) from that texture, the battle's 2D UI. It needs a
  native UI owner.

### Battle VU0 normalise, xz length, unit projection (2026-11-21)

The battle runs past frame 63470 (the enemy in the forest). The next boundary is a
texture upload: main's frame-cycling texture queue (`112ed0`, channel-2 completion
`112e00`) sends a battle effect's animated texture frames (a CT32 palette and a
128x128 CT32 block of indices) from its file through `123220`.
- **4-lane normalise `3e8a34`** (also `491d4c`, `4938a0`): the squares sum with w^2
  (`MADDw`), `QMFC2 t0` feeds the CPU's zero test, then `RSQRT` and the scale.
- **Macro idioms** (word-recognised, like the existing ones): `normalize25` (44
  copies in mod028), `rows3` (`4e6654`), and the xz length to a GPR, alone
  (`xzlength`) or of a difference (`xzdistance`); it ends in a `QMFC2` to v0, v1, a0
  or a1, which now has its own idiom word.
- **Battle unit projection `4d10a0`:** the camera rows are loaded once, then program
  0 runs per unit; they are captured once and kept (only scalar code, a virtual
  getter and `42db50` run between).
- **Tests:** math-suite cases for each, with exact values.

### Battle ribbon element, battle ground height (2026-11-21)

The battle now draws from the map 79 state: frame 63400 shows the forest
fading in, and frame 63470 the first enemy in the forest (583 batches, 17319
vertices). The next boundary is mod028 `3e8548` (VU0 at `3e8a34`).
- **Point distance copies:** mod028 holds the `3fd3f8` distance block 27
  times. `381b84` (in `381ae0`) and the other 19 copies not yet covered are now in the
  distance table, each with its own A/B/OUT registers taken from its words.
- **Ribbon element (class `172b10`):** its `+10` method, mod028 `498940`,
  runs natively inside the vertex animator (`219210`). Each mesh is a run of
  6-vertex segments built from the element's points at `e+70` (stride 0x30)
  with EE FPU arithmetic (ps2f). Segments past `e+250` zero their words of
  the flag-4 stream, which the animator now copies (4 bytes per vertex at
  mesh `+1e`). The xz bounds at `*(e+60)` and the cursor `e+254` are written
  back as the original writes them. The method and the height code are
  checked by hash (FNV-1a over `498940..498d58` and `4ab140..4ab5e4`).
- **Ground height `4ab140`:** with byte `e+258` set, each vertex takes the
  battle ground height, a bilinear s16 grid per tile with holes filled from
  their neighbours. With more than one tile, the choice reads `p.y`, a slot
  the ribbon's frame never writes (`sp+e4`): that case is refused, to be
  defined by the user. This battle has one tile.
- **Test:** the math suite builds a ribbon element on the animator (flat and
  ground-following, one tile, a hole) with exact expected vertices, stream,
  bounds and cursor, and checks the two-tile refusal.

### Battle segment tests, live fog bit, segment ends (2026-11-20)

The battle runs to frame 63400 from the map 79 state.
- **Segment registers:** mod028 `4f58f0` loads vf1..vf4 (object rows) and vf5
  (scale, offset) for mod001's segment tests (`1f5ba0`). They are recorded in
  `objectPairRegisters` (rows[0..4]).
- **Segment/sphere `1f59c0`:** a quadratic in program order. `DIV` 1/(2a);
  the discriminant takes four `MSUB`s; `SQRT`; then both roots, x lanes only.
- **Segment/box `1f5640`:** both points in box space (row dot products in
  the VU lane orders) and the extents widened by vf5.y; the slab tests after
  it stay scalar.
- **Directions and distances:** `4f5b28` normalised direction; `3d7b34`
  distance; `4f5a68` basis lengths.
- **Segment ends `3e47b0`:** two lerped ends, optionally offset by R·p. On the
  rotation path the offset is the `ACC` lanes left by its row block, without
  the translation term.
- **Live fog bit:** the battle sets PRIM.FGE in a published mesh's material
  tags (mesh `+b4`/`+c4`). The draw already reads row 13's tag live, so the
  immutability check now allows that bit to change.
- **Next:** a battle vertex-animation element (class `172b10`, mod028 `+10`
  method `498940`) with attribute set 5 (positions and bit 4) in the
  animator `219210`.

### Battle collisions, packed meshes, more mod028 blocks (2026-11-20)

The battle now runs to frame 63395 from the map 79 state; captures are written
from 63385 on.
- **Shape tests** (`nativeBattleShapes`):
  - **Set-up:** mod028 `4f5630` tests an object against battle shapes. Its
    overlap block records the object-pair registers (vf1..vf4 = object
    `+150` rows, vf5..vf8 = shape rows and (0, 0, 0, 1), vf9 = scales) in
    `objectPairRegisters`.
  - **Tests:** mod001's sphere/sphere `1f8840` and box/sphere `1f8100` run
    on those registers.
  - **Around them:** the vf6/vf8 spills of `1f73a0` and `1f88d0` around
    `248560` (its stale-inverse check: basis lengths, `|len - 1|`) and the
    rigid inverse's VU0 translation (`216cb0`, `-(R^T t)`).
- **Motion callback:** mod001 `1e80e0` is admitted next to mod003 `3749f0`;
  its five words are identical (`+50` = 1, `a1` copied to `+30`).
- **Packed generated meshes:** the battle writer with `+d0 = 2` unpacks its
  positions as V3-16 (`FTOI4` halves). They are accepted when the routines
  read 4-bit fixed point and never read W (no routine 2); W is 0 natively.
- **More blocks:**
  - distance/length table: `37a820`, `38256c`, `3825a8`, `3826d0`, `382798`;
  - `382470`'s normalise (`RSQRT`) and in-place row point;
  - `4f44f0`'s approach (direction, then a 50-unit step), twice.
- **Next:** mod028 `4f5ab8` (in `4f58f0`).

### Native memmove with provenance; battle reaches its shape tests (2026-11-20)

- **`memmove` (main `132d38..132e40`)** is now native. It is retired like the
  other overridden SDK functions: a stub on every word and a hash guard; the
  entry is `nativeMemmove` in `bozo/native_kernel.cpp`. The bytes move with
  overlap allowed, and their asset provenance moves with them, as `memcpy`'s
  does. Before this, a FIS file copied with it had no origin. The battle
  copies portraits that way (mod028 `4f2f70`), and the copy is then uploaded
  by the battle image loader. The kernel suite checks the overlap and the
  moved origin.
- **Distance sites** are a table: `3fd3f8` and `382154` (`t4 - t2` to `t3`).
- **Next boundary:** mod028 `4f5630`, an object pair test against battle
  shapes. It runs the basis lengths of `s4+90` to `sp+60`, a sphere overlap
  (rows `s4+150` · `s1+10`, minus `s0`), then on overlap leaves vf1..vf4 =
  `s4+150` rows, vf5..vf8 = `s0+10..30` and (0, 0, 0, 1), and vf9 = `s0+40`
  for mod001 `1f73a0`. That dispatches by shape kind to `248560`, `1f8100` and
  `1f8840`, none of which are ported yet.

### Battle module 133, battle meshes, more mod028 sites (2026-11-20)

- **Module 133** (`0x85`): loaded into mod112's slot at `0x532200` (text
  `0x15c0`, data `0x100`, no constructors). It was captured from RAM at its
  first call (mod028 `3bc35c`), so its data is still as loaded. Saved as
  `build_usa/captured_modules/00532200_133.bin` and run through the same
  pipeline stages; it is in `CAPTURED_BATTLE_MODULES` and the default inputs.
- **Battle meshes:**
  - **Writer subclass `174f90`:** the battle's scratchpad writer is a subclass
    of `152ac0` with the same fields. With `+d0` set, its kick `4d75f0` ends
    with mod001's poll and fromSPR start 2d6a20 higher, word for word. These
    are native sites mapped onto the existing ones (the RAM word is compared
    with mod001's counterpart).
  - **V4-16 normals:** its mesh packs the normals lane as signed V4-16
    (`FTOI12` halves, `4d71cc`), which VIF sign-extends to the same integers.
    The generated-mesh path accepts this only when the routines read normals
    as 12-bit fixed point.
- **Particles:** owner class `1725d0` (another battle subclass on the base
  producer and draw); mode 4 is accepted by the producer (group up to 48
  points). Its draw needs VU1 image 7 (table `3141a0` entry 7 at `325240`,
  about 725 pairs at `0x6e0`, a strip builder unlike image 6) and is not
  ported yet.
- **VU0 sites:** basis lengths are now a site table (`43c120`, mod001
  `239b54`); vertex pack `4d7150` (`FTOI12`/`FTOI4`, ps2f truncation and
  saturation: `vuFtoi`); box sphere `3fd5f0` (centre and `RSQRT` radius,
  `bozo::ps2f`).

### Battle particles: mod001 copies of the field emitters (2026-11-20)

The battle's particle owners run mod001 functions the field never used.
A word-for-word comparison with `jal` targets masked
shows they are **byte-identical copies** of mod003 functions that are already
ported; only their module-local `jal` targets differ. Each port now maps the
copy onto its listed sites with a fixed offset:

| mod001 | mod003 original | offset | port |
|---|---|---|---|
| `284050` | `409700` step | `1856b0` | `nativeParticleStep` tables |
| `28a8a0` | `409fb0` step | `17f710` | `nativeParticleStep` tables |
| `2929e0` | `40b080` trail emitter | `1786a0` | `TrailLayout::offset` |
| `293da0` | `40b990` orbit emitter | `177bf0` | `TrailLayout::offset` |
| `27da10` | `408e90` motion | `18b480` | shifted pcs and block entries |
| `291910` | `40a8b0` physics | `178fa0` | shifted pcs |
| `299140` | `410640` physics callback | `177500` | shifted pcs, entries, return addresses |

- **Particle class:** the battle's owner class `16f680` (mod028 overrides its
  update and draw slots) has the field emitter's record layout. The producer
  (`22eadc`) and the draw accept it next to `154180` (`particleClass`).
- **Result:** the battle's first particle frames run natively. The run stops at
  a mode-4 owner (class `1725d0`): mode 4 (and 2) halves the per-chunk count
  and passes a flag (`s7` = 1) to the emitter methods. Modes 3/6 are ported;
  mode 4 is next.

### Battle set-up: images, zero depth, battle VU0 sites (2026-11-20)

`--battle 0x18` from the map 79 state now runs module 27's set-up and the
battle's first object updates. It stops in the particle producer (`22eae0`)
for the battle object (class `16f680`, mode 3).
- **Battle images** (`nativeBattleImageInstruction`, `bozo/native_textures.cpp`):
  - **Loader:** module 27's `36b4a0(FIS, buffer, ..., palette block,
    pixel block, ...)` built a 0x70-byte image packet per part and queued
    each as a type-1 upload (flags 1: free the packet). The last part has an
    owner (class `175c60`, built by mod028 `506420`) whose completion `5063e0`
    frees the buffer and itself.
  - **Native:** both enqueues (`36b5d0`, `36b6b0`) are patched out. At
    `36b5d8` (s2 = FIS+0x10 on both paths) the decoded file is published
    under its graphics-memory blocks, which come from the battle's layout
    table `*(36d880)+0x68` and are the handle its draws use (pixels and
    palettes apart). The former enqueues (`36b5d4`, `36b6b4`) run the
    completion's frees through the game's deferred-free ring (`1205b0`, ported
    as `guestDeferredFree`).
  - **Not covered:** a derived image (mod028 `4f2950` greys a copy of a FIS)
    stops with a message.
  - **First run:** `kuri` (`6972756b:15a`): pixels `3ff0`, palette `800`.
  - **Save states:** the block maps are saved at the end of VP2S's section;
    older states end before them and still load.
- **Zero-depth sphere** (`sphereVisibility`): the battle's radius-10000 stage
  object sits exactly at the origin, and the field camera's depth row gives
  z = 0. VU0's `DIV` by zero gives ±max and the products saturate, so
  natively x and y become ±`FLT_MAX` (or stay a signed zero). Depth, radius
  and classification are unchanged.
- **Height query at a never-written point:** mod028 `4233c4` passes `sp+0x40`,
  which it never writes. The words there are saved registers (`0x43c4fc`,
  `0x90`), denormal as floats. The row-point input now reads denormals as zero,
  as VU0 does (ps2f), so the point is (0, 0, 1, 0). Inf/NaN patterns and
  values above 1e8 still stop the run. The range test is an integer compare,
  so the host's denormal flag stays clear. The call's result is unused, and
  the next query clears its outside-the-map flag (`+0x255`) first. Like the
  uninitialised collider plane, this is the game reading memory it never
  wrote; the definition is open to the user's decision.
- **`strstr`** (main `134ed8`): main never calls it, so Ghidra left it out;
  mod028 `43c2a0` does. It is now a pinned main entry.
- **mod028 VU0 sites** (`bozo/native_math.cpp`, math suite cases):
  - `43c120` basis lengths: program `0x7f0` → `objectBasisLengths`.
  - `48ee30` shape origin: `+1b0` = source + optional offset, w = 1; held
    per frame across the sin/cos calls.
  - `48edb0` shape world point: `+1c0` = rows · `+1b0`.
  - `48f0d0` box: centre copy and eight corners, ± extent; optional in-place
    transform.
  - `48efd0` box to world: corners `+20..` to `+a0..`, centre `+180` to
    `+190`.
  - The world-point and box sites use the height query's row-point block,
    with the same accumulation order.
  - Scalar words inside these ranges still run as compiled.

### Battle modules in the build (2026-11-20)

The battle replaces the field's mod003 at `0x35ec80` with **module 27**
(`0x1b`): text `0xe940`, data `0x280`, bss `0x80`, one constructor
(`0x36d800`). It is not in the disc archive's 25 modules. The rest load
beside it: 028 (`0x36d900`, 1.7 MB), 030, 060, 068, 112, 175/179, 220,
captured from memory on Nov 2.
- **Module 27, captured:** taken from EE RAM at the fault before its
  constructor ran (`VP2S_BOZO_END_RAM`, text + data). It matches the user's
  PCSX2 battle state byte for byte. Saved as
  `build_usa/captured_modules/0035ec80_027.bin` (local game data), then
  wrapped, analysed with Ghidra, SDK-matched and entry-scanned by
  `tools/pipeline.py` (`VP2S_BUILD=build_usa`, stages wrap / ghidra / sdk /
  entries).
- **Pipeline:**
  - **Inputs:** `tools/vp2_bozo.py` now defaults to mod027, 028, 030, 060,
    068, 112, 175, 179 and 220 as well. mod028 gets 16 chunks; it has 40
    explicit untranslated boundaries, mod068 9 and mod112 2.
  - **Constructor tables:** `vp2_bozo_prepare.py` drops their trailing zeros
    (mod028's terminator, mod027's padding).
  - **Gap entries:** for the captured battle modules it adds the old entry
    finder's functions in Ghidra's gaps; each spans to the next known start.
    These are methods reached only through vtables the modules fill in main's
    data at run time; mod027's `0x35f040` was one.
- **Timers in module 27** (`bozo/native_seed.cpp`, 19 checked sites): it sets
  T0 to count H-blanks (mode `0x83`) and reads the timers two ways.
  - **Clock:** its streaming copier (`3676f0..369374`) rounds T0 up to the end
    of the frame (525 lines) or field (262) minus a margin as a deadline, then
    copies as much as the remaining lines allow. Natively a clock read is 0,
    "the frame has just begun", so a whole frame's budget remains; random
    values had made the budget negative and the copy size about 3.9 GB.
  - **Entropy:** `363440` (count mod n) and four timers mixed into the battle
    seed at `36cbb4` get a seeded 16-bit sample.
  - **Writes:** the mode and count writes are dropped.
- **`SQC2 vf0`** (mod027 `35fe28`/`35fe30`) stores the hard-wired
  (0, 0, 0, 1) natively (`nativeConstantStore`); the math suite has the case.
- **Diagnostic:** `memcpy`/`memset` calls larger than RAM print their caller.

**Result:** `--battle 0x18` loads the battle modules and runs module 27's
set-up, the copier and its seed. It stops at a battle texture upload: GS
image `122bf8` from the graphics queue (`112fac`), enqueued by mod027 at
`36b5d8`. Native battle images are next.

### Battle-entry capture (class 15a850): native, field snapshot (2026-11-20)

After op 0x38 the transition object (class `15d5d0`, update `375870`)
creates the mod001 class `15a850`. It captures the screen and swirls it:
- **Build `3094d0`**, states `+f8` 0..3:
  - state 0 plays sound `0x1de`;
  - state 1 creates the readback group `15a7a0` (`+a4`) and requests, per
    slice (`+100` = 9), a PSMCT16 readback of a 64 x 416 frame column
    (`29a520`, sbw 9: 576 x 416);
  - state 2 waits for the group (`+d8` bit 0) and a 2-frame countdown
    (`+dc`), sets the camera and viewport (the frame becomes 576 x 416),
    then repaints the capture on the GS at once (`3078d0` with a1 = 1,
    path-3 uploads, `DISPFB2`, list kick `120cc0`).
- **Update `308c60`** rotates the 2N+1 column boundaries about the screen
  centre (atan2 `12e2d8`, sin/cos `214210`/`2143e0`; twist `+b0`, scale
  `+b8`) into `+a0`, 16 bytes per boundary (x, y top; x, y bottom; 12.4 as
  floats).
- **Strip writer `3078d0`** writes one textured strip per half slice:
  - **culling:** a strip is skipped if any x or y exceeds 65536, or if both
    x (or both y) of one boundary are <= 0;
  - **UV:** U = h*32 + 0.75 .. + 31.25, V = `+c4` .. 416 - `+c4`;
  - **Z:** `*(35df00)` - 1 - `+e0`;
  - **colour:** 0x7f7f7f with alpha 0x80, or 128 * (1 - min(`+c8`, `+d0`) / `+d0`);
  - **grid:** a final grid of 10 x 7 CT24 64 x 32 tiles from the display
    buffer (TBP = display FBP), covering the screen 1:1. That is the
    previous frame as a trail, alpha (TEXA 0x60 * cvt(160 * `+c0`)) >> 7.
- **Job:** `+90`, vtable `15a8cc`. Its enqueue `308c30` puts it on the VIF1
  queue; kick `308bd0` sends the chain at `+150` (9 x upload + strips, REFE
  grid).

**Native** (`bozo/native_entry_capture.cpp`):
- **Snapshot slot:** build state 1 (site `3096bc`) claims a capture-fade
  image for the object and its group.
- **Group submit:** `307170` (site `307188`, its call patched to the
  completion `307130`) copies the last complete frame (the previous
  presentation; the frame drawn so far lacks the field at this scene slot)
  into that image and records the size. The copy draws unclipped, then
  restores the scene clip: the map panel's scene `SCISSOR` (class `1597e0`)
  clips every later draw of the frame, and had cut the first copies down to
  the minimap's rectangle. A GS readback ignores the scissor. The host now
  tracks the scene clip it sets.
- **Readback nodes:** they reach the main graphics queue's readback entry,
  which calls `29a460`. Its override completes recorded colour requests at
  once through the node's notify `299c00`; any other node runs the original.
- **Enqueue `308c30`:** site `308c48` draws the strips and the grid from the
  object's fields, with no packet read. The patched call runs the job's
  completion `308c10(object)` instead of the queue.
- **State 2 -> 3:** the immediate repaint, the `DISPFB2` write and the list
  kick are patched out.
- **Signatures:** `3078d0`, `308c10..308c60`, `308c60`, `3094d0`,
  `307130..3071a4`.
- **Native haze:** now takes 96-row tiles. The 416-high frame has rows of
  128, 96, 96, 96, each with its own grid; the scene-effects test has the
  case.
- **Capture harness:** it now resizes its hidden window instead of
  recreating the GL context when the frame size changes; before, every kept
  image was lost at 512 x 512 -> 576 x 416.

**Result:**
- `--battle 0x18` runs the transition natively: 18 strips plus the grid
  each frame, rotating.
- The snapshot is the field as last shown, and the strips swirl it.
  `VP2S_BOZO_DEBUG_ENTRY_SHOW` draws the snapshot 1:1 instead of the strips.
- The slices span 576 columns (sbw 9) but the field frame is 512 wide. Until
  2026-12-06 the UVs were divided by the 512 snapshot: the last 64 columns
  clamped (streaks at the right, a band in 16:9) and the picture was squeezed.
  PCSX2 (Coriander's house) shows the strips at rest giving back the field
  picture 1:1 (1.01 x 1.02), so the UVs are now fractions of the strips' own
  span (576 x 416) over the shown snapshot.
- The first two strip frames still draw into the field's 512 x 512 frame (it
  becomes 576 x 416 a frame later): the picture covered the middle 416 rows
  over the old field, the user's "square flash". The strips' frame is now
  mapped onto the frame drawn, as the PS2's immediate repaint shows it.
- At frame 63369 the game jumps into module code at `0x36d800` that the
  build does not have: the battle modules (captured earlier: 028 at
  `36d900`, 030, 060, 068, 112, 175/179, 220) are next.

### Battle launcher: --battle through event-script op 0x38 (2026-11-20)

User request: launch battles with chosen enemies. The encounter IS an
event-script command, run by the map's own interpreter (`58c660`) when an
enemy touches the party: op `0x38`, handler `3a0b90` (handler table entry in
RAM at `0x48e2c0 + 0x38*12`). Seen on map 79 with
`VP2S_BOZO_TRACE_SCRIPT_OP=38` (a new diagnostic in the fetch hook): the
instruction `0x3812` with arg0 `0x00000012`, arg1 `0x010000ff` and 16 words
of inline formation (enemy `0x12` four times, `0x19191919`, ...).
- arg0 = (stage << 16) | battle id. Stage 0 means the field's default
  (field manager `+ae`, 4 in the forest). Battle id `0xffff` takes the id from
  the save-data block of type 3 (`1d3690` list) `+194 + 4*area[+428]`.
- arg1 = flags (low 24 bits) | byte << 24. Flags `0xff` take the inline
  formation (`3a0f30`); the game's scripted battles pass `0x01000100` or
  `0x01000300` with a predefined id (the disc's scripts have about 50, e.g.
  `0x00060018`, `0x002600be`).
- `3a00c0` derives the encounter flags from party equipment; `3a0e80` rolls
  15% from the generator `35da00` into flag bit 0. The handler then builds the
  transition object (class `15d5d0`, constructor `377620`; its update `375870`
  creates the screen-capture class `15a850`).
- The handler advances the pc itself from the count byte of the blob word at
  the pc, and yields (returns 0).

`--battle ID[,STAGE[,FLAGS]]` (flags default `0x01000100`; `0xff` is refused,
since it needs an inline formation) makes the next instruction fetch of any
interpreter read `0x3802, (stage<<16)|id, flags` from low RAM. The pc points
at the snippet through the blob (32-bit wrap, as the handler's own address
sum), and that interpreter's next fetch gets its own pc back. Tests: parsing,
eight rejections, the words, the injection, the resume and an untouched
second interpreter.

**Result:** from the map-79 state, `--battle 0x18` starts the battle from
script pc `41`. The run reaches the same stop as a real contact: the
battle-entry transition's VU1 job (`308bd0`, below).

### Map 79: walking to the ghost (2026-11-20)

From the map-79 state, a pad script (`frame:BUTTON/frames`, absolute frames)
pages through the photon tutorial with CROSS (two topics, done by frame
~62400; later CROSS presses fire photons) and then walks. LEFT leads to the
map exit ("Leave the Lost Forest?"); RIGHT from frame 63400 reaches the
user's PCSX2 slot-1 position, the ghost on Alicia's left. Three stops:
- Record placement `30ce84` (object init `30ce70`, the 16-offset jitter):
  the object can live on the scratchpad stack (`0x70003dd0`, the
  "Photons" prompt). The check now accepts EE RAM or scratchpad.
- Object pair set-up `1f9130` (mod001, called from mod003 `398324`): a
  sibling of the overlap `1f8aa0`. Two `0x7f0` basis-length calls (object
  `s1` to `sp+40`, `s0` to `sp+30`; scalar code keeps each maximum at
  `+204`), then vf1..vf4 = `s1+150`, vf5..vf8 = `s0+150`, vf9 = the two
  radii at `sp+50`, recorded as the object-pair registers for the box-pair
  test `1f82c0`. The basis-length code is shared with `1f8aa0`
  (`objectBasisLengths`); signature `1f9130..1f93fc`.
- The mod003 push-out loop `397780` keeps those registers across two
  virtual calls: SQC2 vf1..vf9 to `sp+3a0`, LQC2 back, then vf8 from `sp+460`
  (the second object's moved position row) before `1f88d0` runs the shape
  test. Native: the spill writes the registers' words, the restore reloads
  them from RAM, the row is replaced (signature `397780..399244`).
The math suite checks 64 set-ups against the ps2f reference, the spill /
restore / row round trip and six rejections.

**Result:** the next stop is a device write to `0x10009020` (VIF1 `QWC`) at
`308bd0`: the kick of a VU1 job (vtable `15a8d8`, object `+90`, enqueued on
the VIF1 queue `*(35dde0)` by `308c30`) that sends its own DMA chain at
`job+150`. Its class (methods `3071b0..30aa60`, build `3094d0`) also uses
the depth-readback node (`29a520`): a new native draw to port. No battle
yet.

### Map 79: orbit emitter 40b990 and the photon tutorial window (2026-11-20)

Continuing toward a forest encounter on map 79 (`--warp 79` from
`forest_60300`, empty pad script).
- `40b990` (mod003, called by the particle driver `22ed38`) is the trail
  emitter `40b080` on records of 0x120 bytes, plus an orbit: radius `+b0`,
  angles `+80`, their rates `+c0`/`+90` and accelerations `+d0`/`+a0`, last
  offset `+e0`. After the position load, radius and angles advance by rate*dt
  (stored back); scalar code (sine/cosine `213fd0`) writes the change of the
  orbit offset to `sp+1a0`, which joins P and A (`(((p+0)+offset)+drift)+v*dt`,
  `((a+0)+offset)+v*dt`). After the colour clamp the rates advance by
  accel*dt and are stored with the records (before the rows in mode 5). The
  output pointer is `*(sp+160)`; mode 2 publishes at `sp+190`, mode 5 at
  `sp+180`; curve index `a3`; the three trail kinds are 40b080's words.
  `nativeTrailEmitter` now takes a layout (sites, frame, stride, loads, main
  sites, record stores, publications, curve register); every one of the 159
  VU0 words of `40b990..40c434` is a listed site (signature added). The
  particle suite runs 144 orbit particles (six modes, three trail kinds, 0..2
  curve rows) against the VU0 reference, beside the 144 trail particles; a
  dropped offset term fails it.
- The map then builds a UI layer `15fef0/15ff0c/15ff88` (mod003; a subclass
  of the mod001 layer `15a510`). It has the generic layer entries, but its
  completion is `2f2390` (job `+10` = thunk `3b3130`): the base `2eca00`
  first, then the layer's deferred requests by flag (`+678..+681`, its type's
  `+bc..+e0` methods), scalar and compiled. The layer check now accepts this
  completion, verified by its prologue and base call.
- Its text element is `15a600` (mod001): `15a2f0` with request hooks
  (`+3c..+54` only set those flags on the layer at `+3b0`) and a destructor
  `2f2780` that restores `15a2f0` and calls `2eeb00`. It is admitted as a text
  class, also as a button-icon text; the class list is now one predicate
  (`nativeUiTextClass`) shared by both checks.
- Its "next" arrow is the button sprite element `15a4e0` (mod001, layer
  `+1e8`): the update `2f1310` binds sheet entry `0x25` (`2ec260`) and animates
  it; the build `2f1230` makes one sprite-writer call on `+50` (shown by `+bc`,
  position = layer origin + `+18/+1c`, colour multiplier 0) and returns to
  `2f12cc`, the same shape as `15a200`'s `2eaa90`. It is captured at `2f12cc`
  and released at its destructor `2f11c0` (native sites, signature
  `2f11c0..2f1310`). The button test runs `2f1230` original against native
  (16 seeds, CPU/RAM identical, sprite and depth checked, two rejections).

**Result:** map 79 runs natively from the warp to frame 62500: the layer is
the "Projecting Photons" tutorial window, drawn with its text reveal, button
icons and blinking arrow. It now waits for a button press; no enemy has been
reached yet. A map-79 state at frame 60500 makes the next runs short.

### Toward a battle: the user's PCSX2 encounter, particle step 409fb0 (2026-11-20)

User request: launch battles with chosen enemies. No native run had entered a
battle. The user saved two PCSX2 states (slots 1 and 2, map 79 of the Lost
Forest): next to a ghost, then inside the battle (Skeletons; Alicia, Rufus).
- Entering battle unloads mod003 (the field) and loads another module at
  `35ec80`, plus code in the battle slots (`514080`, `523200`, `526e00`,
  `532200`, and the enemy slot `53a380`, which is empty in the field). The
  top-level mode object (`35db30`, `35dc20`) changes.
- No event-script interpreter exists in battle, and the field's was idle (pc
  41): the encounter is not a script command. Its trigger and enemy-group id
  are still unknown.

To reach an encounter natively, `--warp 79` (from `forest_60300`) and wait for
the forest's enemies. Map 79 met first `409fb0`, a fourth particle class's
step (records of 0x120, position `+f0`, velocity `+100`): the same VU0 words
and roles as `409700`, at its own listed sites (signature `409fb0..40a6f8`).
The math suite now runs 768 particle steps, four classes, against the VU0
oracle.

**Result:** map 79 then stops at mod003 `40ba48` (function `40b990`, called
by the particle driver `22ed38`). It is an emitter like the trail emitter
`40b080`, but not a copy: about 60 VU0 instructions, with its own loads, box
updates and stores.

### Debug teleport: --warp through the game's own map change (2026-11-20)

User request: a way to jump to any map, so boundaries can be found and
ported per area instead of one by one along the route.

**How the game changes map.** Event scripts run in an interpreter (class
`1620e0`, the world map's at `58c660`). Its step `3ee150` fetches one word,
`(op << 8) | count`, and calls the handler from a table of 12-byte member
pointers at `48e2c0`; the script pc is `+18`, the argument pointer `+604`.
Op `0x3a` (handler `3af3b0`) is the map change: map, entry, x, y, z, camera
(-1), facing in degrees. It builds a request (class `1656c0`, filled by
`443b10`) and queues it on the field manager with `3d6140`. The world map's
CROSS on the Lost Forest calls script routine `c16`, which runs
`0x3a(82, 0, -2145, 0, 42, -1, 270)`. Found from RAM diffs of the named
states (`stateram.py`-style reads of the uncompressed `memory` section), a
watch on the interpreter, and the handler table.

**The warp.** `--warp MAP` or `--warp MAP,X,Y,Z[,FACING[,ENTRY]]` arms one
request. A native site at the step's fetch (`3ee288`, signature-checked
`3ee264..3ee2a8`) then gives the next running interpreter one op-0x3a
instruction, written to free low RAM (`80000`, the PS2 kernel's area, unused by
the native kernel). The site points `a1` and `+604` at it and rewinds `+18`
by 8, so the interrupted script resumes where it was. The game's own handler,
request and loader do the rest. World-map and field scripts both fetch every
frame (worldmap_54000 at script pc 49, forest_60300 at pc 4e).

**Entry points.** `tools/vp2_warps.py` scans the extracted assets for op-0x3a
instructions and writes `build_usa/bozo/warps.tsv` (game data, not
committed): 552 maps, 1,160 distinct entry points, each with its use count
and first source. `--warp MAP` takes the most used entry. Combine it with
`--save-state FILE --save-state-at N` to make a named state for an area.

`VP2S_BOZO_TRACE_ASSETS=1` (diagnostic) prints every part load with its caller and disc origin.

Tests: `vp2s-bozo-warp` (full and short forms, table lookup, 10 rejections,
the instruction words).

**Result:**
- From `forest_60300`, `--warp 13` changes map: the camera object's map
  word (`35dc00 -> +98`) goes from 78 to 13. Alicia stands in a still-dark
  scene at 60340, and the run then stops at mod003's VU0 site `40af70` (a
  particle emitter).
- From `worldmap_54000`, `--warp 82` (the forest) stops at the world-map haze
  variant (0 1 1). The world map has not faded out as it does on CROSS, so
  that path is new.

Both stops are new boundaries for the per-area work, not warp failures.

### VU1 set-up routine 40: texture coordinates projected from the screen (2026-11-20)

Disc mesh `aea42754/0+121d0` (routines [8, 40]) had no converted record:
routine 40 was the last set-up routine the converter rejected. 6,461 disc
meshes use it, as (6, 40), (40), (8, 40), (40, 28) or (8, 12, 40); never with
skinning or another UV routine.

**Where.** Table entry 40 branches to `0x2188` (layout 0x499; `0x20d8` in
the 0x483 layout). Its delay slot loads the vertex count, `vi07` = header
2.y. The body (`0x2188..0x2288`) is byte-identical in every code image that
has the table. The loop is software-pipelined two vertices deep and stores
each vertex's UV row (`-11(vi06)`).

**What it computes**, per vertex, with data rows d0 (at the routine's
offset) and d1 (the next row):
- q = n d0.z + p: the position pushed along the normal;
- c = G (q, 1), where G is rows 85..88: the guard matrix the mesh program's
  clip test uses (natively `camera+0x370 * view * world`);
- s = row38.xy * d1.xy, o = row39.xy + d0.xy (object rows 38/39; routine 48
  uses the .zw lanes of the same rows);
- S, T = (c.xy s + o c.w) / c.w as 12-bit fixed point, Q = 1.0 (4096).

Data rows on disc: mostly d0 = (0, 0, 40 or 50), d1 = (1.25 .. 5, 0.909).
A few have offsets (1, 1) or (0.1, 0.1), or a push of -7..72.

**How it was qualified.** The routine was lifted from its microcode with the
PS2Recomp lifter, as for routine 26 (a scratch copy whose final `jr` ends
the run), and run as a test-only oracle on random vertices and guard
matrices with four disc data presets. The prologue needs only `vi07` (the
table slot's delay load). 48 cases are in
`tests/bozo_screen_projection_oracle.inc`. A float32 evaluation in the VU's
order matches all 96 lanes exactly; the models suite checks
`screenTexture` within 2/4096, Q = 4096, and the UV row's w untouched.

**Port.**
- `tools/vp2_meshes.py` keeps routine 40 and writes its data (offset x, y,
  push, scale x, y); `tools/vp2_bozo_meshes.py` and the loader carry it.
- At draw time the native path computes S/4096, T/4096 from the guard
  matrix and live rows 38/39. Combinations with skinning or UV routines 20,
  26, 36 or 48 reject.

Regenerated packs: 1,361,390 meshes converted, so every disc mesh now
converts (no set-up routine is rejected).

**Result:** from `forest_60300` the routine-40 mesh (object `9fd300`) now
converts, and the route stops at its texture: "native texture 4674404c:1
requires offline conversion/load provenance". That is probably the run-time
picture this effect samples. The routine-40 draw has not been compared with
PCSX2.

**State compatibility.** The first version also saved routine 40's data in
the model section, which made every named state fail to load; each run then
booted from scratch and replayed the route. Run-time (batcher) meshes reject
routine 40, so the data is no longer saved and the named states load again.
A state that fails to load now ends the run.

### Particle templates with several kinds per pass (VPP3, 2026-11-20)

Particle template `aea42754/0+d20` (the forest spawn's effect) had no converted
material. Its VU1 0x6e0 pass header (`+20`) is x = 2 passes, y = 5, z = 25.
The converter pinned z = 5. Per the earlier analysis of 0x6e0, z is the
qwords added to the kind base vi3 after each pass, and a kind is 5 qwords.
z = 25 therefore means pass p draws kind + 5p: the template is a 5x2 grid,
and the second pass uses the second row. In every converted template y equals
z / 5, so y is the number of kinds per pass.

**Changes:**
- **Converter (`tools/vp2_bozo_particle_materials.py`).** It now writes
  `VPP3`, with a stride (z / 5) after y. A template is rejected only when z is
  0, not a multiple of 5, or has a high word. Admitted templates rise from
  4071 to 6707 (strides 1..16). In all of them every pass fits inside the
  template.
- **Draw.** Pass p uses kind + p · stride, and a kind past the template
  rejects.

Tests:
- The converter tests add a stride case (5x2 grid, z = 25) and z rejections.
- The particle-draw suite adds a two-kinds-per-pass draw (pass 1 draws
  kind 2's shape) and a kind running past the template.

**Result:** the particle draw passes. From `forest_60300` the route now stops
at disc mesh `aea42754/0+121d0` (routines [8, 40]). Routine 40 is the last
set-up routine the mesh converter rejects.

### DOF order, saturating 216e04, unset collider planes (2026-11-20)

**DOF glare before glow.** The refusal is removed. `+130fc` marks buffer 428 as
written. Pass A's level-0 write replaces 428 only when it is clear, pass B
clears it only when it is clear, and the final add happens at `2da2a0`.
Either order gives the same image.

**The next stop:** 216e04 refused with "transposed inverse translation
overflow" on object `9c70d0`, whose matrix held about 1e20 values. The chain
of causes, traced with `VP2S_BOZO_WATCH`:
- Object `9c70d0` gets that matrix from its parent `9c6e10`, whose quaternion
  was about 6e9.
- The bone aim (1fe598..1fe6c0) built that quaternion toward a chain point at
  (PS2 max, -8.7e15, 436).
- The plane contact (1fbfb0, called from 1fe210) projected the point onto
  the plane of collider `9d0330`. Its words were heap garbage:
  n = 7cec7750 99777777 …, o = 77ffb770 77777777 ….

The diagnostic itself was extended: `VP2S_BOZO_WATCH` now also reports a
change made by compiled code between two native sites, naming both sites.

**Game behaviour.** Collider class `163c40` (mod003 constructors 3ad540 and
3f4930, size 0x250) joins the collider table (1ff0b0) as soon as it is built.
Its update 3f26c0 does nothing else until the spawn timer `+240` runs out:
5.0, minus 2.0 per update. On the third update it stores 0 and calls 1fb530,
which writes the plane at `+220`/`+230`. Until then the chain reads whatever
was in the heap block. Here that is an old thread stack: written at frame
1488 when the thread started at library `142150`. Its bytes differ between two
identical runs from boot, so this read is undefined on the PS2 as well.

**Changes:**
- **Port decision (user, 2026-11-20): no plane until set.** At 1fbff0, an
  owner of class `163c40` whose timer is not 0 yields distance +1.0, so 1fbff8
  takes the miss branch. Every other owner is evaluated as before.
- **216e04 in PS2 words.** It is now `(r0*t.x + r1*t.y) + r2*t.z` in
  `Ps2Word`, with W kept. Overflow saturates instead of being refused, an
  exponent-255 word is a number, and a denormal reads as zero. The reference
  in the bones suite now uses ps2f words. Its rejection cases became value
  checks, apart from the aliasing rejection, which stays.
- **Bones suite.** It also checks the unset-plane rule: a garbage plane with
  the timer at 1.0 gives +1, and the timer at 0 evaluates the plane.

**Result:** 91/91 suites pass. From `forest_60300` the route now passes the
spawn. It stops on an unconverted particle material, `aea42754/0+d20`
(site 22f160, entry 22f140).

### Forest walk: particle mode 6 (2026-11-19)

The pad script now holds RIGHT at 60100, 61100 and 62100 inside the Lost Forest
(the minimap's entrance "E" is on the left). A private named state,
`build_usa/states/forest_60000.state`, starts there.

Running right stops at once on particle emitter `c5ab60` (class `154180`),
which is in mode 6 (`+aff`); the producer and draw admit mode 3 only. The
refusal message now names the class, mode, `+b04`, index and `+af9`.
- **Producer (`22e650`).** Modes 3, 5 and 6 take the same chunk-size path
  (`22eb68`, 0x12 / group); only mode 5 has extra cases (`22e6b0`, `22e2e8`).
- **Draw header (`22ddf0`).** Its jump table `356350` maps the mode to s3 =
  mode + 3, which `29e2a0`/`29e280` use to pick the VU1 microcode image (table
  `3141a0`). Mode 3 is image 6 (`326940`, 0x147 qwords); mode 6 is image 9
  (`32b5f0`, 0x16f qwords). Both load at `0x6e0`, but image 9's point loop
  differs throughout: its subroutines move (`1830` -> `1ab0`, `1400` -> `1680`)
  and the sin/cos rotation block is rewritten.

Porting mode 6 means transcribing image 9's point path, as was done for
image 6. It is not started.

**Mode 6, ported.** Image 9 differs from image 6 only in its corner geometry.
Colour (point colour × the kind's tint, MINI 255), the eye-space point (rows
77..80), the projection (52..55), the guard test (56..59; FCAND turns any
corner outside into ADC on that triangle) and the 4-corner strip are the same.
- The record reads (ax +32, ay +36, scale +40, kind +44).
- Each corner (x, y, z), with z from the shape rows +8 / +24, turns by ax in
  x/y with a uniform scale, then by ay: y' = cos(ay) y and z' = sin(ay) y +
  cos(ay) z. The program's row for z in y is vf00.y = 0, so y has no z term.
- ax/ay add VU row 37 (header +260/+264): the camera angles when emitter +afb /
  +afc is set. That part is not ported; either flag refuses.

The producer admits mode 6 (same chunk path). The forest emitter class also
needed:
- its motion step `44b8f0`: a byte-identical copy of `3652d0` at +e6620, now in
  the copy list with `38d900`;
- its bounds box `44aef0`: 3649f0's three box words at `44af7c`/`44afa4`/
  `44afa8`, frame 0x40.
Both have source guards.

**Haze, shift 8 and a finer grid.** Deeper in the forest the haze runs with
shift 8. The shared builder `2c5580` then emits 8 doubling sprites and an add of
0x80·Ad/128 with all of blue writable. In general: shift doublings, add
2^(shift-1)·Ad/128 into the low shift bits of blue. So for shift 8 every Z ≥
2^16 is 255 and below that the index is 0, 0x80 or 0xc0. `hazeRampIndex(z,
shift)` admits the observed 5 and 8. The tile records then hold a 4x8 grid of
16 px cells instead of 2x4 at 32. The grid is now cells x, (y-1) cells down, and
must fill 64x128.

Tests:
- particle draws: a mode-6 point checked to the corner, plus the refusal for
  camera offsets;
- math: the step's 44b8f0 copy (32 of 192 cases);
- particles: the third box;
- haze: shift 8 against the step-by-step GS transcription;
- all 91 suites pass.

Route: from the private `forest_60300` state it walks on into the next area
(black transition). It stops at the DOF's "glare-before-glow order" refusal
(`2da980`).

### Forest minimap: line meshes, off-centre camera (2026-11-19)

The minimap is a native model, object `eeb2d0` (class `1546d0`), with seven
generated meshes drawn through camera `ed6870`: the map quad (4-bit texture),
two icon meshes, the green arrow, the arrow's outline, the view-rectangle
outline and a single segment. PCSX2 draws the outlines as GS lines (PRIM 0x42,
LINE STRIP). Two native faults made the minimap one orange block:
- **Lines.** The generated-mesh importer kept PRIM's ABE/TME/FGE bits but not
  its type, so every mesh became triangle strips, and the (144,82,35) outline
  was filled over the arrow and icons. `material[6]` now carries bit 0 FGE,
  bit 1 LINE STRIP and bit 2 LINE (spare bits, so the save-state layout is
  unchanged). Line meshes are drawn as segments through the engine's new
  `Material::lines` (BozoEngine PR #109, GL_LINES).
- **Off-centre camera.** The model, particle and procedural draws took the
  camera's frame size as 2*(centre - viewport origin) and scaled around the
  centre. That is right for centred cameras (centre 2048). The minimap camera
  has its origin at the frame's (1792, 1792) but its centre at (1894, 1907), so
  its frame came out as 204x230 and was blown up 2.5x. The frame is now
  2*(2048 - origin), scaled about 2048: unchanged for every centred camera, and
  1x for the minimap.

The forest minimap now shows PCSX2's layout: the map region with its shadow
edge, the "E" icon, the green arrow and the thin orange view rectangle. The
arrow looks slightly narrower than PCSX2's diamond (not measured yet). All 91
suites pass.

### Lost Forest: scissor, camera job, map panel, short name plate (2026-11-19)

**Correction to the haze commit (089d69c).** Its call patch `2e0b8c` was not
paired with a mod001 native site. An ordinary EE instruction such as the delay
slot `2e0b90` reaches the native dispatcher only when its pc is in the
module's native-site list; the VU0 sites dispatch on their own. So the original
`lw a0` ran, and the completion `2e0b50` received the queue pointer instead of
the object, while no haze was drawn. Natively there was also a frame-size
mismatch: the frame target's height is scaled (512.96), so the check now
allows less than one pixel. With `0x2e0b90`, `0x2b5b50` and `0x2085c4` in the
mod001 list (the kernel test pins it), the haze draws every forest frame
(5702 draws to 60000) and the forest shows PCSX2's red veil.

**Scene scissor, class `1597e0`.** Builder `2b5b60`. Its packet is only a
SCISSOR write: x0 = `+a4`, x1 = `+ac`, y0 = `+a8`, y1 = `+b0`; in the forest
24..179 x 24..139, the minimap. A source object (`+94`) instead takes the
rectangle from `112960`, which is not ported. In PCSX2 that scissor stays set
to the end of the frame. Natively:
- the enqueue `2b5b30` becomes the completion `2b5b10` (patch `2b5b4c`);
- site `2b5b50` flushes deferred models, then sets the renderer clip;
- the next native frame starts unclipped (`beginNativeFrame`).

**Camera job resubmission, `2085a0`.** It copies the clear colour into the
camera job's record and queues job `153140` again (`2085c0`). The main enqueue
`208a90` was already retired. This one is retired too, and `2085c4` publishes
the native camera again.

**Field map panel, mod003 class `167200`.** Builder `4541d0`: the minimap's
backdrop, all screen-space prims, ALPHA_2 0x44, Z `fd67eb`:
- opacity `+b0`: the panel alpha is (uint)opacity, the border alpha
  (uint)(0.75 * opacity); zero draws nothing;
- rectangle 24..180 x 24..140 plus `+94`/`+98`. With `(+a4)->+1683` bit 2 it
  grows by `+b4`: 24-24t, 180+332t, 140+373.96t, truncated;
- a gradient strip from (b7,81,4d) at the top to (7a,54,26) at the bottom;
- four 2-pixel border strips in (28,10,10).
The enqueue `454190` becomes the completion `454170` (patch `4541b4`), with
mod003 native site `4541b8`. The test reproduces the PCSX2 forest prims
exactly (opacity 89.5).

**Name plate path B, `465b38`.** Taken when the text size is under 29 or layer
`+2ac` bit 0 is set (mirrored). It draws two sprites and no strips:
- rect `+140` over [X, X+L] (reversed when mirrored), rows Y-4 .. Y-4+h140;
- the cap, rect `+150`, 0.85·h150 wide (x0.75 with the flag; path B reads the
  height field, path A the width), at the far end.
The mirrored image tail (`4660f4`) puts the image at x0 = (X+L) - (16+w) with
width w (no 0.85), and y0 = (Y + s0/2) - (h >> 1).

Tests:
- scene effects: scissor rect and 7 rejections; a synthetic haze object end to
  end (192 vertices, the 64-entry table, 12 rejections); the map panel and its
  growth (6 rejections);
- UI text: path B plain and mirrored, and the mirrored tail;
- all 91 suites pass.

Route: from `forest_54270` it reaches 60000 with no boundary. The minimap's
content is still wrong: a flat orange block where PCSX2 shows the map and the
"E" marker. That draw is not identified yet.

### Lost Forest haze, native (2026-11-19)

Object `5ba2c0` (class `15a020`) is the forest's atmospheric haze. PCSX2 shows
it inside the forest as a strong reddish veil with light shafts. The game builds
it in mod001 `2dfeb8..2e31f8` and draws it as GS passes over 64x128 tiles
(VIF1 chain from `+100`):

1. The Z24 buffer is copied tile by tile into a scratch image, then reshuffled
   through 16-bit views: blue = Z bits 16..23, doubled five times with clamping,
   plus 0x10·Ad/128, where alpha holds Z bits 15..14 when bit 15 is set. Natively
   this is `hazeRampIndex(z)`, a pure function of Z >> 14 that saturates at 255
   from Z ≥ 2^19.
2. The scratch is read back as 8-bit texels through a CLUT. The CLUT is the
   256-entry exponential ramp `+134c4` that `2df060` builds; the game pre-swizzles
   it for CSM1, so lookup k gives `table[k]`.
3. A VU1 program (uploaded at `0x6e0`; `MSCAL 1050`, `MSCALF d88`/`1048`) builds
   per tile a 3x5 vertex grid (32 px cells) from the tile records
   (`+13940 + row*0x1400 + col*0x200`: screen origin/step, world base and
   column/row steps). Each vertex gets an in-scattering colour. The final strips
   texture the ramp image modulated by that colour, then ALPHA 9:
   out = T.rgb·V/128 + scene·T.a/128.

The vertex colour, decoded from the VU1 path that the flags select (`8.x` = 0,
`11.y` = 0, `11.z` = 1; constants block `+18b30`). With r = point − camera
(qword 2) and L the light direction (qword 1):
- cos = max(r·L/|r|, L.w)
- s = |r.y|/|r|
- S = (q4·7.x(1+cos²) + q5·7.y/(7.z + 7.w·cos)^1.5)·q3
- colour = min(255, 128·S·max(1 + q9·exp(q10/(q10+s)), 0)), alpha 0x80

ERLENG is the reciprocal length. FMAND (shown with a wrong immediate by
`vu_disasm.py`) is MAC & vi02: exp of a negative argument is 1/exp(|x|). A
scratchpad analysis interpreter of the program confirms the formula exactly on
451 captured vertices with an injected light colour, and on 6 synthetic cases.

Native: the enqueue `2e0b70`'s call becomes the class completion `2e0b50`
(patch `2e0b8c`). The delay slot `2e0b90` draws one frame-sized grid with the
engine's new `depthColours` lookup (64 RGBA entries by Z >> 14, BozoEngine
PR #108) and `DestinationBySource`. No transfer is queued, and no GS register or
packet word is read. Admitted:
- 24-bit Z (format `0x31`) at shift 5;
- ramp alpha ≤ 0x80;
- 128-pixel tile rows covering the frame, and 2x5 tile grids at 32 px.

Anything else is refused. The haze test covers:
- all 2^24 depth indices against a step-by-step transcription of the GS passes;
- 6 vertex colours (all exact);
- 4 rejections.
The kernel signatures gained the patch line, and source guards cover
`2df060`, `2dfeb8`, `2e1a7c`, `2e0b50` and `2e0b70`.

In this entry frame the light colour (q3) is zero, so the tint is zero and only
the ramp attenuates. The forest's first haze frames fall during the black
transition (frames ~54260+), so there is no visual comparison yet.

Route: from `build_usa/states/forest_54270.state` (private), the haze passes
at 54281 and the run stops at class `1597e0`'s kick `2b5ad0` (normal-mode
VIF1 of `+a0`, QWC `+9c`; enqueue `2b5b30`, completion `2b5b10`). All 90
suites pass.

Capture note: denser `VP2S_BOZO_CAPTURE_EVERY` makes the fade at 54200 darker
(75 / 50 / 14 mean for every 100 from 54000 / every 10 / every 100 from 54200).
Runs with the same capture settings are identical. Not investigated yet.

### Lost Forest entry: three mod001 VU0 sites (2026-11-19)

The pad script now presses CROSS at 54100, 54500 and 55000 on the world map to
enter the Lost Forest. A named state `build_usa/states/worldmap_54000.state`
(private) starts on the map. Entering the forest stops at three VU0 sites, in
the area/transition code of mod001 (`2dfeb8..2e31f8`):

- **`2dfeb8` two-point projection (block `2e0184`).** LQC2 vf1..vf4 load the
  rows at `SP+120`, which an MMI transpose just before has written. Then twice
  (`2e0248`, `2e02e8`): vf5 = `SP+160`, program 0, vf6 to `SP+170`. Only
  FPU/integer code runs between the sites, so the rows stay in the registers;
  they are captured at their loads. Program 0's arithmetic is now shared with
  the flare projection (`program0Projection`). 1024 projections against a ps2f
  oracle (rows overwritten in RAM after the loads), 6 rejections.
- **`2df060` exponential ramp (block `2df0e8`).** It builds a 256-entry table
  at `s0` with VU0 macro code. With q = max(vf25.x / (i·vf25.z + vf25.y),
  vf26.x) and x = (s1+13470)·q per lane, it evaluates the 13-term series
  e(x) = 1 + x + Σ c·xⁿ (coefficients at `3578b0`). Each entry is
  FTOI0(min(vf24·(1 − 1/e).xyz | vf24.w/e.w, 255)), where vf24 = (255,255,255,128).
  i is vf13.x, which equals the loop counter a1. The loop writes none of the
  inputs, so the native code at the QMFC2 (`2df384`) rereads them from RAM, and
  no state crosses the loop's back edge (a save point). The MMI pack and the
  store stay compiled. 16384 entries against a ps2f oracle, 4 rejections.
- **`2e1a7c` grid point.** vf1 = `SP+200`, vf2 = `SP+1f0`, vf4 = `s5+188f0`
  load once before the loop `2e2190..2e2d90`. Each pass writes
  ((vf4 + vf0) + vf1·p.x) + vf2·p.y to `SP+210`, with p = `SP+1e0`. The loop
  writes none of the three records and keeps s5/sp. Its callees (`2f3a60`,
  `2f3900`, `2f39c0`, `2c6b40`, `2f3b00`) have no COP2, so the store rereads
  the records. 1024 points against a ps2f oracle, 4 rejections.

Route: from the world-map state, the CROSS presses fade the map out, and the
run reaches object `5ba2c0`'s VIF1 kick `2e0b10` (D1_QWC `10009020`; chain from
`a0+100`, CHCR `105`) through the draw queue (ra `202094`). As with the particle
draw, this needs a native draw from the object's records before the enqueue,
not a DMA replay.

### World-map particle draw bucket (2026-11-19)

The world-map particle (object `1335110`, class `154180`) has `+210 = 2`.
The native draw at `22f160` refused any nonzero `+210`, but the draw never
reads it:

- `22fa50` turns it into the draw bucket: `+60 = (+210 ? 2 : 0)`, unless the
  later cases (`+6a` bit `0x1000`, mode 5, `+b00`) override it.
- `21ea80` puts objects with a nonzero bucket on per-bucket lists, which
  `21e7f0` sorts before the `22f140` calls. The bucket only changes call order,
  and the native submissions keep that order.
- In the `22f140` builder, `+210` is read only on the path without a kinds
  template (`22f898`, writing `+104` of the packet). The admitted draw always
  has a kinds template; there `+104` comes from the template's `+c..+f`.
- The other `+210` readers (`225290`, `225590`) are effect-manager loops that
  stay compiled.

`+634 != 0` (template load state) is still refused. The particle test now draws
128 seeds with `+210` set to 1 or 2 and checks the same quads. The rejection case
that used `+210` now uses `+634 = 4`.

Route: from `build_usa/states/rufus_50600.state`, it passes 50765 and reaches
frame 54000 with no boundary. The world map (Solde, Lost Forest, with the place
description box) renders. The pad script ends at 45800, so the run idles on the
map. Going further needs new input to enter the Lost Forest.

### mod010 48fa10 marker projection (2026-11-19)

The case at `491f40` of mod010's `48fa10` calls `207cc0(camera)` and loads
two camera matrices:
- LQC2 vf24..27 = camera `+3f0`, rows R0..R3;
- program 0x1f0 on camera `+2f0` into vf1..4, copied to vf20..23.

Then, for 64 records (`s1 += 0x40`), it runs: LQC2 vf5 = `*s1`, VCALLMS 0xb60,
CFC2.I t1 = VI0, SQC2 vf6 to SP+170. The loop counter reuses s0, so the camera
pointer is gone by then.

Program 0xb60 was read from VU0 micro memory in a PCSX2 state
(`vu0MicroMem.bin`), the first full listing of it here. Its first half computes
`p = ((R0*v.x + R1*v.y) + R2*v.z) + R3*1`, `Q = 1/p.z`, then `vf6 = (p.x*Q,
p.y*Q, p.z, v.w)`. The frustum half (the visibility loop's VI2) and vf20..23
are not read here.

The native port keeps the rows from their loads per runtime and serves each
projection from them, in `ps2f`:
- **Rows survive the loop.** They live across calls and the loop's dispatcher
  checkpoint, so the save-state section saves them.
- **The module is checked.** mod004..mod013 share these addresses, so the sites
  are served only while RAM holds mod010's block `491f40..4923a0`, checked by
  FNV-1a 64 at the first row load and at each point load.
- **The length after the loop needs nothing new.** The `s0+100` length at
  `492f88` is the known length idiom, already served.

Tests (`vp2s-bozo-math-records`, given the private mod010 image to copy its
code into test RAM):
- 640 projections match the listing, with the rows kept from their loads;
- the loads change no RAM or CPU state;
- a changed word in the block, or a runtime without the rows, is not claimed.

**mod010's virtual leaves (`4949b0..494ab0`).** The next stop was a jump to
`4949f0`, vtable `+74` of the object mod003 `383de0` updates. Nine small leaves
there have no static reference, because their vtables are built at run time, so
the export omitted them. `vp2_bozo_prepare.py` admits all nine, checked by one
sha256 over the span:
- three empty methods, two that return 0, and one that clears `*t2`;
- the `+4a0` setter;
- clearing bit 6 of `+2bc`;
- the zero test of the three floats at `+1f0`.

**Save states wait for every open native record.** A save now also waits while
any of these owners has open work that later publishes into guest memory:
particle builds and updates, squads, motion updates, media buffers, screen
rectangles, screen zooms, state setups and debug fonts. Before this, only UI
owners were checked. The named state `build_usa/states/rufus_50600.state`
(private, not committed) loads and matches the uninterrupted run at 50700 in
RAM and pixels.

Route: from the Rufus state, it passes the event, leaves for the world map
(Solde and the Lost Forest) and stops at frame 50765, on an unported particle
variant: object `1335110`, `+210 = 2`, one 1x1 kind (site `22f160`).

### Save states (2026-11-18)

VP2S implements BozoEngine's save states (engine `docs/save-states.md`). Options:
`--save-state FILE --save-state-at FRAME` and `--load-state FILE [--load-state-at FRAME]`.
The game tag is `SLUS-21452`. The engine saves guest memory, the dispatcher and its own
devices at the dispatcher's safe point. VP2S adds one section, `vp2s`, covering:
- DBC and the SDK clock;
- asset provenance: ranges, calls, jobs, steps;
- generated model meshes;
- textures: pending loads, palettes, pixels, images, menu pages, publications;
- UI button sheets, windows, texts and name plates.

Every owner saves all of its fields, including records keyed by a guest stack, because a guest
call can be suspended between two of an owner's hooks.

Engine pictures cannot be written to a file. Each picture VP2S makes comes from one of three
factories over offline data:
- a texture asset's palette part;
- a glyph of a converted font;
- the camp-menu backdrop built from two assets.

The factories record each picture's source (`native_picture_source.h`). A held picture is
saved as its source and made again on load. Texture assets are saved as their `TextureKey`,
fonts as their `GlyphFontKey`. Owners with a build or capture in flight report the state
unsaveable, and the engine retries at the next safe point. `VP2S_STATE_TRACE=1` names each
owner as it is saved or loaded, which finds the owner a failed load is missing.

Check: `tools/bozo_state_check.sh BINARY SAVE_AT END OUTDIR`. The first run saves at SAVE_AT
and runs to END. A second process loads the state and runs to END. EE RAM at END and the last
frame must be identical. Results, all identical in RAM and pixels:

| Save at | Run to | Scene |
|---|---|---|
| 3000 | 3100 | Boot |
| 41500 | 42000 | Inn |
| 50600 | 50660 | Rufus event |

A load at 41700 (`--load-state-at`) of the 41500 state also matched the uninterrupted run's RAM.
The owners were found one failed load at a time: the SDK clock, asset provenance, button
sheets, then name plates. Route checks now start from named states near the scene under test
instead of replaying from boot.

### The Rufus event: small-radius glow, mod010's layer copies, an omitted lookup (2026-11-18)

Three boundaries, in route order, after the event that follows leaving Solde:

**Small-radius glow (`2d5e80`).** `2d6ea0` computes the radius `+13208` =
`+dfc0` x work width / `+131ac`, capped at 50. Above 3 it is scaled by 0.4 and
`2d4ca0` draws three levels. Otherwise `2d5e80` draws one level, its blur a
VU1 job (post `+dfe0`, kick `2e64b0`). The job's taps come from the same
builder `2e6070` (`glowChain`), and the level is added straight to the frame.
PCSX2 GS dumps (`build_usa/p2m2/glow_small`, replay `--dump-at`, d_50820):
- threshold 25 on 128x89;
- level copy at 0x40, doubled;
- horizontal lerps at -1 texel (alpha 15) and +1 (alpha 12), colour 0x80;
- vertical colour 0xff;
- composite onto the frame at 0x4c.

`glowChain(1)` gives exactly those taps (the pair's far weight rounds to 0).
The weight differs from the large path: `2d6664` scales `+dfc8` by the DOF
gain itself (38 x 2 = 76 = 0x4c), not by gain/3. Native trace: threshold 25,
taps 2, work 128x89, gains 1/1/1.99, weight 76. Test: `glowChain(1)` against
the dump's taps.

**mod010's UI layer (`1693d0`/`1693ec`/`169468`).** Its entries are copies of
the pause/prompt layer's helpers (return 3, empty, the colour setter) and of
its thunks (`495140` -> `2ec9c0`, `495150` -> `2ec9a0`, `495160` -> `2eca00`),
at mod010 addresses. The layer check now admits those entries by their code:
the helper's exact words, or a thunk's target and adjustment. Tests: mod010's
copies admitted; a changed helper word or thunk rejected.

**Omitted lookup `3ed310`.** mod010's event code calls mod003 `3ed310`, a leaf
that walks the 16-byte records at `*(a0+600)+8` for key `a1` (-1 ends) and
returns the record or 0. It lies in a gap of the analysis export, so it is now
its own entry in `overlay_entries` with a byte signature.

Route: past these three. It next stops at mod010's guarded VU0 site `491f44`
(entry `491f40`).

### Every module that loads at 0x48ef00 is compiled (2026-11-18)

The event after leaving Solde (Dylan: "The name's Rufus") faulted at frame
50666: the field module jumped to `0x48ef80` and found no compiled code.
Ten extracted modules load at `0x48ef00` (mod004 to mod013), and only mod004
was in the compiled set. Every ELF has an analysis export, so the default
`--inputs` of `tools/vp2_bozo.py` now includes mod005 to mod013. All nine
generate with no untranslated instructions. The runtime picks the loaded one
by its 64-byte header identity, as for mod004. Their VU sites stay guarded
(mod005 9, mod010 44, mod011 18, mod013 9). After `--stage generate`, the
port needs a CMake reconfigure (`-DVP2S_BOZO_CODE=ON`) to pick up the new
sources. All 89 suites pass.

Route: past frame 50666. It then stops at the glow's unported small-radius
path (`2d5e80`).

### Leaving Solde: the gradient fade, fade mode 1 (2026-11-18)

"Yes" on "Leave Solde?" (CROSS at 45800) starts a fade (class `161230`) in
mode 1 (`+f3` = 1, `+f4` = 0), which native rejected (it had modes 0 and 4).
The builder `3d3660` takes mode 1 at `3d38e0`:
- ALPHA_2 from the `+f4` = 0 entry `3140f0` (0x44), as the other modes.
- One REGLIST packet (`120fa0`, 6 qwords): PRIM `0x24c` (Gouraud triangle
  strip, blended, context 2) and four RGBAQ/XYZ2 pairs.
- Colours: `+f2` = 0 gives a = `+a0`, b = `+98`; otherwise a = `+9c`,
  b = `+a0`. The vertices are (`+d0`,`+d4`) a, (`+d8`,`+dc`) b,
  (`+e8`,`+ec`) a, (`+e0`,`+e4`) b, each plus 0x800. Depth is `+c0` + `+f1`.

That makes a two-colour gradient quad. Native builds it in `beginFade` and
draws it through the wipe's strip path (`NativeScreenRect::stripVertices` = 4).
The checks are those of the wipe: the pending scene owner, the blend entry,
exactly 128 bytes in the writer, and vertices inside the GS range.

Tests (font suite): strip order, positions, colours for both `+f2` values
and depth, plus rejections for the wipe's length, another blend, hidden,
out of range and not the pending owner. Route: to 47600 (rc 0). The fade
goes to black, then the event plays natively: "I'll guide you to the Royal
Underground Path", Alicia's close-ups, and Dylan's arrival ("Hm? Oh,
nobody"). Not compared with PCSX2 yet.

### Leaving Solde: the town exit prompt's layer (2026-11-18)

The pad script now walks out of the inn (DOWN at 43700), back across the inn
square, and left to the city's west edge (LEFT at 45200). There the game
shows an "Exit" prompt, then "Leave Solde? Yes / No". The prompt's UI layer
(types `15fc60`/`15fc7c`/`15fcf8`) stopped the route. Its entries are the
pause/camp-menu set except the producer: object `+18` is thunk `3b31b0`, and
job `+18` is `3afca0`, which calls `FlushCache(0)` (`137460`, a native kernel
call) and then the base producer `2ec9c0`. The layer check now admits that
producer pair, with the thunk and both `jal` words checked (the argument is
`daddu a0, zero, zero`, `0000202d`). Nothing else differs, so no new drawing.

Tests (UI text suite): the exit layer is admitted with the real words, and
rejected when the call, its argument, the producer or the thunk differ, or
with half of the producer pair. Route: to 46600 (rc 0), the "Leave Solde?"
dialog drawn natively. `tools/pad_scripts/bozo_logun_armory.txt` is the
route's script again (it had stopped at 41650).

### Inn save-point light column: mode 0 keeps the object colour (2026-11-18)

PCSX2 draws a translucent blue column over the inn's save point; native drew
nothing visible there. The column is an ordinary model (object `9e1a90`,
class `1546d0`, model `c6fe10`, generated meshes `c6fe70` and `c70410`):
untextured Gouraud strips, ALPHA 0x48 (`Cs*As + Cd`), lighting mode 0, no
light table A, plain flag (`object+310`) clear. Its object colour (row 13) is
(0.246, 0.249, 0.381, 0.171), which is the dump's vertex colour 3e/3f/61,
alpha 2b. Native drew it, but black and doubled:

- **Mode 0 colour.** Native, like the old port's `runLighting`, zeroed RGB
  in mode 0 without table A and with plain clear. The model program says
  otherwise. In code image 02a71b3e, the no-table-A mode table at `2b10` is
  `b 2b50` with `ibeq vi2 (plain), vi0 -> 2b68` in its delay slot. With
  plain clear it runs the `2b68` loop: `ITOF0` of the vertex colour, `MUL` by
  `mem[13]` (`vf31`), `MINI` by `mem[0]`. So mode 0 now always keeps the
  object colour. (The plain-set branch returns through `2cf8`, which is not
  read yet; it keeps its existing behaviour.)
- **Untextured colour.** The GS draws an untextured vertex colour as it is.
  The renderer treats vertex colour as 0x80 = 1 unless `directColour` is set,
  so untextured model meshes were twice as bright. They now set it.

Tests (models suite): a mode-0 copy of the fixture mesh keeps the object
colour for plain 0/1 and table A 0/1; untextured batches carry
`directColour`. Route, frame 41950 against PCSX2's OSD-free 41850 shot (mean
RGB): column base 18/21/16 before, 39/40/46 now, PCSX2 36/38/43; top
18/19/16 before, 25/26/27 now, PCSX2 22/23/23. Only the column's pixels
change. A new diagnostic line, `[vp2s:model-empty]` (with
`VP2S_BOZO_TRACE_MODELS_AT`), names meshes whose triangles are all guarded or
culled.

### Inn glow: the game's work size, gains and truncating lerp chain (2026-11-18)

The inn's glow (effect A, +dfbc) was drawn with the harbour's fixed values and
came out about twice as bright as PCSX2 at the left window. The inn's GS dump
(d_41950, primitives 15637..15769) and the EE settle each step:

- **Work size** (2d6ea0): the levels are the fitted work image +13204 x +13200
  (inn 91x64, halved twice), not the 128x89 base.
- **Gains** (2d4ca0, 2e6360; `glowGains`): +dfc4 = 3.5 gives a level-0 copy at
  vertex 0x70 doubled by ALPHA (x1.75), the horizontal pass at 0x80 and the
  vertical at 0xff. Above 4 a multi-pass path (2d4dc4) is rejected.
- **Downsample**: the frame copy is halved by 512 -> 256 strips (a 2x2 box)
  before it is resampled to 128x89 and thresholded; the threshold is convex,
  so the box changes the result.
- **Blur** (2e6070; `glowChain`): each pass is a base copy and eight lerps
  `C = floor((S - C) * a / 128) + C` (offsets -7, +7, -5.31, +5.31, -3.38,
  +3.38, -1.44, +1.44 texels; alphas 07 06 1d 18 2c 21 29 1f). Each step
  truncates in 8 bits, so no linear kernel reproduces it: a float kernel was
  the main excess. The engine draws it exactly
  (`Material::ImageProcessing::chainTaps`, BozoEngine branch
  `codex/vp2s-glow-lerp-chain`).

Evidence: a test-only replay of the dump's post sprites with GS rules
(paged memory, region clamp, scissor, integer blend), on native's glow-free
frame, gives window +24 against PCSX2's +26. With float blending it gives
twice as much, which is what native did. Tests: `glowGains` and `glowChain`
against the dump's colours, taps and order (frame-copy CPU suite); the engine's
GPU test checks the chain against a CPU reference of the same integer steps,
and four admission guards.

Route, frame 41950 against PCSX2 (mean RGB): left window 100/104/90 before,
89/95/81 now, PCSX2 81/86/73; glow added over the frame 8.4 before, 5.1 now.
The rest of the window gap is the passes the GS also truncates (level copy,
composite) and its sampling positions: a model of the native passes with
those floors gives 4.2.

The blue light column at the save-point ornament is fixed (next entry). (The ceiling looked brighter in PCSX2's 41950 shot
only because PCSX2's on-screen "saved as" messages cover its top left; the
OSD-free 41850 shot of the same static view matches native there within
1..3 levels.)

### Past the street exit: a particle step copy, the trail emitter, a short sine pair (2026-11-17)

The route now continues past the camp menu: RIGHT at 41500 leaves the street
through its exit into the inn square (new area, loads and draws natively),
then UP at 41650 walks toward the inn. Three VU0 boundaries met there are
native, each with tests; the route then stops at the particle draw (below).

**Particle step 409700** (mod003, called from 3f4df4). A third class's copy
of 3652d0's step `p.xyz += v*dt` (records of 0xb0, position +80, velocity
+90): the same VU0 words in its own layout, so its 26 sites are listed
exactly (`particleSites409700`). Guard 409700..409e88. Test: 64 more seeds
(four loops, dt from v1 or s0, two stores) against the VU0 oracle: 576 steps.

**Trail emitter 40b080** (mod003, an emitter method of the driver 22ed38,
driver frame = sp + 170). 126 VU0 instructions, ported as one semantic step
per particle (`nativeTrailEmitter`): the record set (+10 position, +20
colour, +30 velocity, +40 acceleration, +50 anchor with age in W, +60 colour
rate, +70 rate change), the optional 1/60 curve (emitter+68 rows times the
scalar fraction), the step (P = (p + drift) + v*dt, colour clamped to 0..255,
anchor, velocity and its W countdown, rate), the output pair, the six mode
branches' record stores, mode 2's |anchor|^2 and mode 5's emitter+80 matrix
publications on the stack (the scalar code decides deletion), and the three
trail rebuilds (+d7 = 1, 2, or a non-unit +54) that walk the particle's output
points with RSQRT normalisation. Every point and trail anchor joins the
driver's box. Each site checks its word, order and the address it reads or
writes. Guard 40b080..40b984. Test (particles suite): a test-only oracle runs
every site's own word through the engine's VU0 reference (`bozo::vu0`) on a
separate RAM; 144 particles over all modes, trail kinds and 0..2 curve rows
(216 trail points) leave identical records, outputs, publications and box.

**Short sine/cosine 214100** (mod001). 213fd0's leaf with the polynomial
started two terms later (x^9..x^3; quadrants at 35daf0):
`shortSineCosine`. Guard 214100..21420c; the trig fixture compiles the leaf
and every VU0 word must be bound. Test: 384 generated-leaf cases (four
rounding modes, DAZ/FTZ, quarter-turn edges) with CPU/RAM/FP identical to the
reference publications, and 65536 arithmetic cases (its error against
sin/cos stays under 0.01, the polynomial's own reach at |r| near pi).

**Particle templates: VU1 0x6e0's pass header (VPP2).** The route then
stopped at the trail emitter's draw (22f160): its template's first VU1 qword
(+20, uploaded to VU address 2e0) held 2 where the converter, reading it as a
CLAMP register, admitted only 0/1. Program 0x6e0 itself settles it: after
each XGKICK it increments vi4 and ends when vi4 = ILW.x 2e0, otherwise it adds
ILW.z 2e0 to the kind base vi3 (from 2e9) and runs every point again, and it
loads its ALPHA from 2e5 + vi4. So x is a pass count (1..4) and z the kind
stride per pass (5 qwords, one kind: already pinned by the converter's guard);
the template's GIF packet has only TEX0 and ALPHA, no CLAMP. `VPP2` records
passes (and the raw y word); the draw emits one batch per pass, pass p using
kind + p and ALPHA variant p, all points of a pass before the next. Of the
4071 converted templates 3582 have one pass, 427 two, 59 three, 3 four (the
old draw drew only the first pass of those). U clamp / V repeat stays as the
single-pass draws had it: the game's CLAMP for these kicks is not in the
template and is unverified. Tests: converter (pass bounds 1..4), a two-pass
draw (both batches, blends, each pass's kind shape) and a kind running past
the template in pass 1 rejecting.

**Route:** to 43600 (rc 0): out of the street, across the inn square, into
the inn (41800) to the counter beside its save-point ornament and its
two-pass trail particles. All 89 suites pass. Not compared with PCSX2 yet.

### Camp menu against PCSX2: untextured UI colour (2026-11-17)

PCSX2 (slot 1, SELECT, F8 + GS dump) against the route's frame 39000: the
layout, backdrop, portraits, panels and text agree (the PCSX2 shot is the
640x448 frame scaled 1.292 x 1.384, offset 2,2; correlation 0.93). One real
difference: the menu list was about twice too bright and too blue. The dump
shows its translucent panel as PRIM 24c (TME=0) colour 20,2c,50 at alpha 0x38:
over black PCSX2 gives 0f,13,22, native gave 1d,28,47, the panel's RGB doubled.
For an untextured GS primitive the vertex RGB is the colour itself; only
texture modulation reads 0x80 as 1.0. Every untextured UI draw (window
backgrounds, panels, selection bars, flat and additive triangles) now uses
`nativeUiFlatMaterial`, the engine's `directColour`. Measured after the fix
(PCSX2 / before / after): strip 0e,13,21 / 1d,28,47 / 0f,14,24; button
0e,0f,0e / 11,13,16 / 0e,0f,0e. Field windows and the pause bar used the same
doubled path and are corrected by the same rule. Test: the material's fields
for both blends.

Checked after the fix: the pause bar's line (24c strip 2b1243 to 2b51bd) peaks
at bd,51,2b in both PCSX2 and the route (32200); the "Skip this sequence?"
window background (route 1380) measures 1b,23,3e / 18,1f,3b / 20,2e,46 in
PCSX2 and 1a,23,3d / 18,1e,3a / 20,2e,47 natively.

**PCSX2 references without focus.** Injected keys reach whatever window the
user has in front, so PCSX2 is now driven through a virtual pad: ViGEmBus
(installed) with `tools/vpad.py` (ctypes over ViGEmClient.dll from
`VPAD_VIGEM_CLIENT`), PCSX2 Pad 1 also bound to SDL-0. `tools/
pcsx2_vpad_replay.py SCRIPT OUT --until F --capture-from A --capture-to B`
replays a route pad script in real time (+250 frames for the boot) and saves
`PrintWindow` captures, with no focus. `tools/pad_script_to_p2m2.py` writes the
same script as a PCSX2 input recording (playback is GUI-only).

### The camp menu, native (2026-11-17)

The route now opens the camp menu (SELECT at 38600), moves to Equip, enters and
backs out, closes it and walks on: it runs to 41500 (serial 26545 at 38500 as
before). The menu is drawn natively from the game's own scalars; nine
boundaries were ported, each with tests.

**Menu images (loader 167368, `45e870`).** The menu set-up 45d940 loads four
FIS files through four short-lived image objects, each queuing a palette and a
pixel type-1 upload, then deletes them; the draws name the pictures only by
the game's own handle (page, format, palette page): (800, 24, R+94),
(1000, 24, none), (800, 2c, R+98), (1000, 2c, R+9c) (24/2c = the four-bit
high/low nibble formats). Both enqueues (45e9f0, 45ea10) are patched out; the
entry 45e870 records the call's handle (a3, a2, t0; s1 is reused for the width
before the end) and 45ea18 publishes the decoded file under it
(`NativeTextures::publishMenuPage`; the ready check 45e7f0 then finds nothing
queued). Test: 14 publications and rejections (another class, not a FIS file,
another file's descriptor, no buffer, no recorded call, s2/s3 differing from
the call, palette flag without a page, no decoded provenance).

**Image lists 15aa20 (build `30c5a0`, quad list 2ead10 returning to
30c628).** The sprite's record (+5a page, +5c palette page, +5f format, +60/+61
log2 size, copied by 2ec200 from the layer's record, e.g. 464240's
(800, 2c, R+98)) resolves the published menu image; the quad captures of the
window border path fill the element's own snapshot. Destructor 30c530
releases it. Test: 32 seeds run the original and the native-site build with
identical CPU/RAM, picture/UV/depth checks; an unpublished handle, a size that
differs from the record and an owner that is no UI layer reject.

**Sprite elements 15a200 and subclass 168410 (build `2eaa90`, writer 2eb3a0
returning to 2eab28).** With a DTT (+b8) the sprite's handle resolves the menu
image, otherwise the button sheet bound at 2ec308 stays; the one sprite becomes
the element's snapshot. Destructors 2eaa20 / 462a60 (the subclass inlines the
base teardown). Test: 32 seeds, both classes, three layer types, CPU/RAM
identical, picture and UV; rejections as above.

**FIS sprite element 168440 (base 15a4b0, build `2f0fa0`, writer return
2f1050).** 2ebbe0 binds the sprite to the element's own FIS file (+b8, the
portrait loaded by 479ee0 into +cc), with texture-cache bookkeeping and an
upload packet in the element's buffer that native drawing never submits. The
picture is that file under its key, the DTT (+bc) gives the parts; destructor
47a1c0. The portrait is a part of the camp resource, itself a part:
**`NativeAssets::begin`** now names a part whose chain lies in decoded memory
by that memory's own identity (bit 63 set, never a disc offset). Test: nested
identities are stable per parent bytes and index, distinct otherwise.

**Panel 167560 (build `460d20`, site 460f24)** and **scissor 15a420 (build
`2ef5b0`, site 2ef780).** The panel's corner, depth and alpha scalars are
still in t1/t4/a2 at its "built" store; with the element colours they make one
Gouraud strip. The scissor's compiled SCISSOR value (t2) becomes the element's
frame-pixel clip; the layer draw maps it through the frame origin to the
engine's `setClip` and clears the clip at layer start and end. Tests: the
panel's strip and rejections; 32 scissor seeds (whole frame, layer offset,
clamping) CPU/RAM identical.

**Camp menu layers.** Four layer types (167730, 167470, 167380, 1682f0) carry
the pause layer's entries; layers are now recognised by every layer/object/job
slot but the destructors, not by type address. Test: a camp menu layer is
accepted, a different layer or job slot rejects.

**Backdrop 1672d0 (submit `45e570`).** Its build 45e5b0 writes one full-frame
SPRITE from page 800, PSMT4HL, a CLUT loaded from +c4, UV (0.5, 0.5) to
(511.5, 383.5). That surface is the first menu image (512x256) with the second
(512x128, no palette of its own) 256 rows below it, both through the first
image's palette: natively one 512x384 picture composed from the two offline
assets (`nativeMenuBackdropPicture`, cached per pair). The submit's
UI-producer call is patched to the scene completion 21c9a0; its delay slot
draws the sprite. Test: corners, UVs, colour, the composed rows (the second
part's own palette is ignored), the cached picture, and rejections (class,
not built, not the scene's pending layer, unpublished palette, wrong sizes).

Hidden for now and unported: the gradient bar 1683e0 (build 4799c0).

### Toward the camp menu: 0x720 idiom, wipe fade, menu graphics clear (2026-11-16)

A route step SELECT at 38600 (camp menu) met four boundaries; three are ported,
the fourth (menu images) is the next work. The committed route still ends at
38500.

**Generic 0x720 quaternion idiom (`37e180`).** The program-0x720 block
(LQC2 vf5; VCALLMS 0x720 at +4/+8; CFC2.I t1,vi0 as the next COP2 word;
SQC2 vf8..vf10 at 0/16/32 of one base; plain EE words between, no branch,
jump or other COP2 word) is inlined 39 times across mod001/mod003 (a scan of
every module). `nativeQuaternionIdiom` recognises it by these words around the
PC, last in the fallback chain (17 blocks keep their dedicated handlers): the
quaternion is captured at the load, the rows written at the stores. Test:
192 synthetic blocks (seed 0 = 37e180's own words; varied bases, call slot,
gaps, a base and source rewritten before the stores) match the 0x720 oracle;
a store without its load rejects, a branch inside leaves it unclaimed.

**Fade 161230 mode 4 (`3d363c`).** +f3 = 4 is a slanted gradient wipe
(builder 3d3ad0..3d4170): progress +a4/+a8 moves 6 edge pairs (115 px apart,
the last 2w/w further, top edges offset by the height, clamped to
[0, 4095]); +9c's alpha byte 0x80 runs it leftward from the right edge (colours
+98 -> +9c), otherwise rightward (+9c -> +98); 5 ramp pairs take the first
colour's RGB with alpha trunc(table 488430[i] * (a_to - a_from)), the last pair
the second colour; PRIM 24c (Gouraud strip, blended, context 2), ALPHA 0x44.
`nativeFadeWipe` computes it with ps2f float ops; the lease checks the whole
256-byte packet extent, +f2/+f4 = 0, no draw flags, the screen box at
+b8/+bc. Test: the game's own packet (camp menu opening, all 12 X values, both
Y, the 5 alphas and the end colour) matches exactly; the other direction,
clamping, and the lease rejections.
Also: a fade whose builder exited early (+63 = 0: no writer, skip, pause gate
or hidden) has an untouched writer, which 120eb0 leaves alone; its submit now
draws nothing and completes (`skipFade`).

**Menu graphics clear (`122bf8` from `45e318`).** The camp menu set-up
45dd30 zero-fills a 256 KiB buffer and queues N 256x256 PSMCT24 type-1 uploads
of it: a clear of physical graphics memory. Like the boot clear, only its
enqueue (`45e310`, no owner, no free flags) retires; allocation, fill,
descriptors and frees stay. Guard `(0x45dd30,0x45e350)`.

**Next: menu images (`122bf8` from `45e9f8`).** 45e870 reads an image file
(102650) into a buffer and queues its palette (s4+10, when +f4) and pixel
(s4+80) uploads: a real texture that needs native ownership (FIS identity,
like 29cc30), then the menu's own draws.

Diagnostic: the image-owner boundary now names the last type-1 enqueue
(return address, source, count, owner).

**Route:** all 38500 frames (rc 0, capture serial 26545); all 89 suites pass.

### Alicia's ground shadow: VU1 shadow program 0x6f0 natively (2026-11-16)

**What the PS2 does** (PCSX2 GS dump at the Logun Waiting Area, slot 1 state),
per shadow object, on the main frame:
1. 8 full-screen sprites, alpha only, DATE: pixels with alpha bit 7 set (the
   shadow receivers: the ground draws alpha 0x80) start at 0x70, others at
   0x20. Alicia draws alpha 0x7f, so she never receives.
2. The volume (580 triangles here): the frame's alpha read back as PSMT8H
   through a CLUT, CSA 0/1 per face by screen winding (A+D TEX2 from
   mem[40]/mem[41]): +-16 per face, depth GREATER, alpha only.
3. 8 sprites, black, alpha 0x3f, (Cs-Cd)As+Cd, where alpha bit 7 is set: the
   darkening (x0.508).
4. 8 sprites restore the alpha.

**The volume program** (listed from a recorded code image; 0x1408 is only the
mesh set-up passes). Per strip triangle of the set-up vertices: odd triangles
swap their first two vertices; n = (b-a)x(c-a); a triangle with
dot(light, n) < 0 is skipped (directional, mem[14].w = 0); a kept one emits
the strip a b c c' a a' b b' c' a' (c' through the flattened matrix), every
unclipped face drawn (the ADC store is in a branch delay slot), interior strip
edges suppressed (their quads cancel anyway: planar, opposite windings). A
Python model of this rule matches all 120 recorded shadow runs exactly
(667 prisms, every vertex within 2/16 pixel).

**Its inputs** (2b82f0 fills the object's VU rows, object+230+16n):
- mem[37]: the world light; set-up 0x238 turns it by Rn^T into object space.
- mem[5..8]: rows of the object-to-world matrix flattened along the light onto
  the ground (world y = 10 in the forest recording). The VU projects it like
  the world matrix: mem[5..8] at the run = P^T V F, as mem[896..899] = P^T V O
  (23 recorded runs, relative error < 1e-7).

**Native.** `NativeModels::capture` for classes 159880/1599a0 builds the faces
(`nativeShadowPrisms`): top through the object's screen matrix, flattened copy
through camera screen x view x F, both adjusted to the native target like the
model matrix; faces in GS screen space split by winding into increments and
decrements. `nativeShadowPass` draws them: stencil cleared by the first, depth
GREATER, no colour or depth writes; then the black alpha-0x3f quad where the
count is above 0 (`stencilPositive`, BozoEngine 0.7.13: a receiver's alpha
counts from 0x70, so only +1 and up reach 0x80; a negative count stays out). A
point light (mem[14].w != 0) rejects (unverified).

**Receivers.** The engine writes frame alpha 1.0 for opaque draws, so bit 7
cannot single out receivers. Two native stand-ins:
- order: models composed by a shadow owner (`deferUntil`) are drawn after the
  owner's shadow pass (on the PS2 they are drawn before it, but alpha 0x7f keeps
  them out). Any other host draw or a frame boundary draws deferred models first;
- footprints (2026-12-02): every batch drawn earlier in the same picture whose
  vertex alphas are all below 0x80 and that writes alpha (characters draw 0x7f,
  the ground 0x80) is drawn again before the darkening with no colour or depth
  write, emptying the count where it is still the visible surface
  (`nativeShadowExclusions`, StencilOp::Zero). In the Lost Forest Alicia's face
  and head are their own model (99f5d0), drawn before her body's shadow
  (9993b0), which darkened her cheek and jaw by ~12% (user report); with the
  footprints the face matches the no-shadow picture (106,49,39 vs 107,49,39).

**Result.** Logun Waiting Area, frame 26000: a shadow from Alicia's feet to the
right, as in PCSX2; median darkening x0.544 there (GS formula x0.508).
Tests: `bozo_models_main` (faces kept/skipped by the light, strip parity,
closed prisms' signed areas cancel, w <= 0 and strip mismatch reject; the
pass's materials, order and quad; shadow-class capture and `deferUntil`).
Diagnostic: `VP2S_BOZO_TRACE_MODELS_AT` also prints each shadow's light,
matrices and face counts.

**Route:** all 38500 frames (rc 0, capture serial 26545), cutscenes, town, pause and house unchanged apart from the shadow; all 89 suites pass.

### Alicia's hair: shadow volumes drawn as colour; effect rotations and particles (2026-11-16)

**Hair (user report).** In the field, Alicia's hair was near-black from the
front. PCSX2 (slot 1 Logun state, Waiting Area) shows it light blonde.
- `VP2S_BOZO_TRACE_MODELS_AT=<frame>` (diagnostic, new) prints every model
  batch of one frame: object, mesh, texture key and palette part, mean texel
  and vertex colour, GS screen box, routines, class, selector flags, blend.
  Run at least two frames past it (it switches on at the end of the previous frame).
- The hair texture (33317076:4c), its palette and its vertex colours
  (47,49,48,127) match the PCSX2 dump exactly.
- Over her draws object `999540`, class `1599a0`: untextured, black,
  alpha 64, blend (Cs-Cd)As+Cd, covering her down to the ground.
- **What that object is.** Classes `159880` and `1599a0` have slot `+60` =
  `2b86f0` (ordinary models: `23c6c0`). It builds the object's own model
  packet with `2b6640`: VU1 set 0xa, entry 0x6f0, TEX2 PSMT4HH over the
  frame. Both job vtables (`154794`, `159a64`) are identical: a queued job only
  kicks the packet already built at `+720`. So the queued model is a shadow
  volume, and on the GS it writes only frame alpha (PCSX2: 580 volume
  triangles with FBMSK ffffff, no black colour draw over her).
- **Fix.** `NativeModels::capture` submits no colour batches for those two
  classes; a class that matches but lacks `2b86f0` rejects. The ground shadow
  the volume feeds (stencil count, darkening) is still not ported.
- Hair mean over the same box: before (41,38,32), after (121,111,85),
  PCSX2 (105,98,80) (PCSX2's frame is softer).
- Test: `bozo_models_main` checks both classes with the model pointer
  cleared (never read), a wrong slot rejects, and an ordinary class still
  reaches the model path.

**Effect rotation (route boundary `418814`).** After the house, Circle builds
a `15e870` object in `417f50` from its owner `s1`: owner `+a0/+b0` copied to
`+70/+80`, then two identical program-0x720 blocks (LQC2 vf5 from `s2+80`,
VCALLMS 0x720, CFC2.I, SQC2 vf8..vf10 to `s2+30`). Native: the quaternion
matrix of `s2+80` (only `s2+60..6c` are written between the load and the
stores). The recompiled block enters after the allocator call (block-5c) or
at the null check (block-1c). The same block (identical from the allocator
return to the third store, temp registers aside) appears nine times in mod003:
`412bcc`, `412ddc`, `43128c`, `4314d4`, `433614`, `433904` (object in s0),
`41861c`, `418814` (s2), `419884` (s3); a mod001..4 scan found no others of
that shape (`379234` differs and is not claimed). All nine are handled from
one table; each block's bytes (block-5c .. block+58) are guarded, plus the
whole of `417f50`. Test in `bozo_field_distance_main` cycles all nine
(256 oracle cases, 256 rejections).

**Particles after the swing (boundaries `38d980`, `38cf0c`).**
- `38d900` is a copy of the particle step `3652d0` (p + v*dt): every VU0 site
  is 0x28630 higher with the same words; only the record strides differ
  (x4/x32 instead of x8/x16). `nativeParticleStep` maps the copy onto the
  same site table. Guard `(0x38d900,0x38df90)`; the math test runs all four
  loops at both addresses.
- `38cea0` is another emitter method (a leaf, called from the driver at
  `22ed38`): two scaled sums `b + a*s` with s from v1 (MFC1 f0, QMTC2 v1), a
  new `scaledsum` word set beside the v0 one; then the particle box words at
  `38cfec`/`38d010`/`38d018` (VMAX in the delay slot of `beqz a3`).
  `nativeParticleBox` now takes a frame offset per method (0x40 for `3649f0`,
  0 for this leaf). Guard `(0x38cea0,0x38d0a0)`; tests: 128 v1 scaled sums
  against the ps2f oracle, and the leaf box (bounds, order, wrong frame).

**Route script.** Continues after 35000: TRIANGLE 35100, DOWN 35600,
CROSS 35800 (heads outside), CIRCLE 36200 and 36400, UP 300 at 36700,
DOWN 420 at 37100, CROSS 37600. Run with `--frames 38500`.

**Result:** the route runs all 38500 frames (rc 0, capture serial 26545): out of the house, two sword swings, back in and out; Alicia's hair is blonde throughout. All 89 suites pass.

### Extended route: the field pause and a house (2026-11-16)

**Route script.** `tools/pad_scripts/bozo_logun_armory.txt` now continues
after frame 32000:
- START at 32100 (the pause);
- CIRCLE at 32500 (closes it);
- RIGHT for 300 frames at 32800, then DOWN 300 at 33200 (into a house);
- UP 300 at 33600, SQUARE at 34000, CROSS at 34400.

Run it with `--frames 35000`.

The pause had five boundaries, all ported.

**Frozen frame, class `1670d0`.** This is a capture-fade subclass. It shares
the capture-fade capture (`3d2d7c` in the base update), builder `3d2630` and
submit `3d2520`. Only four vtable slots differ:
- destructor `453d20`;
- update `4523f0`: the base update, then +ab0 ramps by 8 between 0 and 128;
- `+8c 451fc0`: allocates the writer;
- `+9c 452040`: called after each strip's sprite inside the strip loop that
  the native fade retires.

`452040` adds 16 copies of the strip:
- colour 0x505050, alpha trunc(+ab0 / 10);
- copy k moved by (-k, -2k);
- the last strip's right edge stays.

The copies move only left and up, so no later strip's sprite covers an
earlier strip's copy. Per pixel, the game's strip-by-strip order is
therefore the same as copy order. `nativeCaptureFadeTrail` draws one or two
quads per copy after the base sprite. The four fade sites admit both classes.
`452040..4523f0` and `4523f0..452498` are guarded.

**Copy timing.** The snapshot is now copied at the capture site itself.
The original reads back the frame on screen (display +160) during that
frame, which is the previous presentation. The pause culls the town (+6a)
from the next frames, so a later copy can miss it.

**Text `15a350`.** This class is a sibling of `15a450` on the base `15a170`.
It shares the emitter, item callbacks, placement and draw. Its own methods:
- `+20 2eed90` lays out and emits once (+3b);
- `+1c` does nothing;
- `+100` is a layout scale, not a reveal control.

Its destructor `2eeb80` calls the base `2e9490` without `2f0de0`, so it has
its own release site, `2eeb80`. Both are guarded.

**Layers `166fe0/166ffc/167078` and `166f20/166f3c/166fb8`.** They have the
event layer's job entries (`3b31c0`, `3b31d0` -> `2eca00`) and the base
teardown `2ef0f0`. Only their destructors are their own. The thunk words
are checked.

**Logo `166ef0`.** Builder `4514f0`, site `4516f0`. It draws one sprite of
the field HUD sheet's rect +30:
- x = 512 (73 + layer x)/640 + originX;
- y = 512.96 (79 + layer y)/480 + originY;
- colour 808080, alpha int(layer +e0).

**Bar `1670a0`.** Builder `451a60`, site `451b64`, after the rectangle
writer `475050`. It draws:
- black from (int x, int y) to (512, int(128 + y)) at the layer's depth;
- a Gouraud strip at depth ffffaa: dark `802b1243` at 16X, light `802b51bd`
  at 16X + 2560, dark again at 16(512 + Y). That right end uses Y: it is
  the game's own end, reproduced as is.

**Headless captures.** `VP2S_BOZO_CAPTURE_EVERY=N` (from
`VP2S_BOZO_CAPTURE_FROM`) saves a numbered PNG every N frames. The capture
now keeps one hidden GL context for the whole run. Before, each capture
released the GPU state, so kept images (9..15) and the previous frame were
lost between captures: the pause showed black headless. Frames that are not
captured are not presented headless; to see frame-to-frame effects, capture
every frame across them.

**Result.** With captures every frame, the pause shows the frozen town
dimmed (mean 65.8 -> 43.8, x0.67) and smeared up-left, under the logo, the
help text and the bar ("Solde", "Chapter 1"). My earlier note gives PCSX2
about 0.58 here; this is not re-measured. CIRCLE resumes, and the walk
enters a house whose interior and "Head outside" prompt are drawn. The
route runs all 35000 frames (rc 0, serial 23045); all 89 suites pass.

### VU1 set-up routine 26: reflection map from the eye's position (2026-11-16)

Disc mesh `6e2785b8/0+6cb80` (routines [8, 26]) had no converted record:
the offline converter rejected routine 26. Routine 26 is common: 3,725 disc
meshes use it, with routine 6 or 8, after skinning 2/4, or alone. Only
routine 40 now remains unconverted.

**Where.** Table entry 26 (instruction `0x499 + 26`) branches to `0x1220`.
Its delay slot sets `vf31.xyz = 1` and loads vertex 0's position into
`vf09`; `vf08` is the object-space eye (HLE `runObjectSetup`). The loop is
software-pipelined around `ERLENG`/`P`.

**What it computes**, per vertex:
- d = eye - p, inv = 1/|d|, c = n.d;
- r = 2c n - d; v = Rn r with v.y negated (rows 73..75);
- x = v.x inv, y = 1 + v.y inv, z = v.z inv, q = sqrt|y|;
- S, T, Q = (x + 1.41421 q, z + 1.41421 q, 2.82843 q) as 12-bit fixed
  point, into the UV row;
- when the routine's data `.y` is set: colour.w = FTOI0(data.x + data.w
  (1 - c inv)^2). The program's lighting stage later clamps it (`MINI`
  with the limit row, then `MAX` 0).

Data rows on disc: (0, off) or, with alpha, (32, 96), (38.4, 89.6),
(51.2, 96) and (128, 64).

**How it was qualified.** The formula was not taken from the listing
alone. The routine was lifted from its own microcode with the PS2Recomp
lifter (a scratch copy whose final `jr` ends the run), linked with the VU1
core and run as a test-only oracle on random vertices. The prologue first
disagreed until the table slot's `vf09` preload was supplied; with it,
every vertex matches and the initial `P` does not matter. 40 oracle cases
are in `tests/bozo_reflection_oracle.inc`. The models suite checks
`reflectionTexture` against them: S, T, Q within 2/4096, alpha exact, no
alpha when off.

**Port.**
- `tools/vp2_meshes.py` keeps routine 26 and writes its data row
  (f32 base, i32 on, f32 scale); `tools/vp2_bozo_meshes.py` and the
  loader carry it.
- At draw time, after skinning, the native path computes the UV (S/Q,
  T/Q) and, when on, feeds the alpha into the existing lighting clamp.
- Combinations with 20, 36, 48, or skinning after 26, reject.

Regenerated packs: 1,354,929 meshes converted; only the 6,461 routine-40
meshes are still skipped.

**Result:** the armory route runs to its end, all 32000 frames, with no
boundary (serial 20045). The last frame is a bright town square with
townspeople. It has not been compared with PCSX2.

### Generated meshes: the batcher's chunks drawn by the native model path (2026-11-16)

User decision: a native reader for the batcher's sections.

**What a chunk is.** Each published chunk is one mesh in the game's own
model format, the same layout as disc meshes. Model object `13da980`
(class `1546d0`) draws the block through `+7bc`. The route's mesh is a
single textured 4-vertex ground quad (y = 2):
- normals (0, -1, 0);
- UV 0.086..0.914;
- colour (128, 128, 128, 16);
- routine 32;
- ALPHA `0x42`, PRIM `0x5c`.

**Reading it.** At the kick, after the sections are copied,
`NativeModels::publishGeneratedMesh` builds the semantic mesh record from
the writer's sections, in the writer's order:
- header: the writer's halfword stores into V4-16 rows 0..6;
- material: rows 7..21 behind `6c0f8007`;
- lanes: strip lengths (S-8), then with STCYCL 4/1 normals (V4-32),
  UVs (V2-16), colours (V4-8) and positions (V4-32), closed by STCYCL 1/1.

Each lane's VIF word must equal the one the writer's code composes from
the vertex count and the header's rows, so nothing is decoded. Values
convert exactly as `tools/vp2_meshes.py` converts disc meshes: routines
6/8 fixed point, UV /4096; material semantics as
`tools/vp2_bozo_meshes.py` names them. Routines with frame data reject.

The record is kept by RAM address with a byte snapshot. The model path
uses it only for a mesh without disc provenance, and only if every byte is
unchanged. The single exception is the material block's `+5c` (mesh
`+9c`): the palette entry the game assigns after publication (0 -> 1),
which the path reads live anyway. The rejection lists the first differing
words.

Tests, in the writer suite (35 checks): the route's mesh shape is
admitted and republishing replaces it. It rejects:
- a lane at another VU row;
- a missing STCYCL 1/1;
- a wrong header size;
- a strip/vertex mismatch;
- a sphere-map routine;
- a different material lane word;
- non-contiguous sections.

**Result:** the walk continues 44 frames, deeper into Soul Street (serial
14832). It stops at a disc mesh missing from the offline packs:
`6e2785b8/0+6cb80` (model object `11e5ff0`), not yet analysed.

### Scratchpad sprite batcher: sections published natively (2026-11-16)

User decision: publish the batcher's records natively (rather than a
separate native draw).

**Chunk kick** (tail of `200e60`):
- the `D_STAT` poll at `20148c` reads channel 8 as done (natively every
  transfer is complete once published);
- the `SADR`/`QWC`/`D_STAT` stores retire;
- at the `CHCR` store (`2014d0`, value `0x105`, `a2` = the scratchpad half)
  `nativeSprWriterSections` walks the half and each section's data is
  copied to its address; the asset provenance of those bytes is cleared
  (`NativeAssets::overwrite`).

The walk admits only the writer's layout:
- `CNT` tags whose address is the running cursor, from inside
  `[+78, +78 + 16*+b8)`;
- zero qwords as empty tags: the absent 17-qword texture block, and lane
  slots zero-filled up to 40 qwords;
- one `END` tag, at which the cursor must equal `+7c`;
- all of it inside its 0xc00-byte half. Anything else rejects.

**Descriptor transfer** (`200840`): the poll at `200954` reads as done;
the stores retire; at `2009d4` (`0x101`) `+30*3` qwords from `SPR+1800`
go to `+28+30`.

**`sceDmaGetChan` / `sceDmaSync`** (`123220` / `1237f0`) from `20097c` /
`20098c` and `201810` / `201820` only, for the context's channel 8:
fromSPR base, and 0 (nothing in flight). Other callers still reject.

Guards: `200840..2009f0`, `200e60..2014f0`, `201600..201940`; sites are in
`SPR_WRITER_SITES`. The `vp2s-bozo-spr-writer` suite (26 checks) covers the
game's layout with and without a texture block, 1/4/40 instances, a
40-qword empty run, and each rejection. A first version capped empty runs
at 17 and rejected the route's real lane padding.

**Result:** the chunk and frame pass (serial 14788). The next stop is
expected: model object `13da980` (class `1546d0`) draws the generated
block (`+7bc` = `138c680`, the writer's buffer), and the native model path
rejects it ("native mesh missing allocation provenance"). Native models
take geometry only from offline-converted disc assets. Drawing this block
needs a reader for the writer's own semantic sections, keyed by the
writer's publication rather than by disc origin, without generic packet
decoding.

### Analysis: the scratchpad sprite batcher (mod001 class 152ac0) (2026-11-15)

The boundary at serial 14787 (`1000d080`, fromSPR SADR) belongs to a
generic sprite batcher in mod001, not to one effect. Not yet ported.

**The writer** (class `152ac0`, 0xd0 bytes):
- constructor `201b30`;
- setup `201940(n, size, slots, chunk)`:
  - `n` RAM output buffers at `+20`/`+24`, `(size+0x20)*4` bytes each;
  - `slots` words at `+b0`;
  - a descriptor array at `+28`, `(min(chunk, slots)+2)*48` bytes;
- `2009f0` registers up to 8 **FIS images** found by magic `0x534946` in a
  chunk list (`+54+4i`, sizes at `+34`/`+44`/`+4c`, count `+30`);
- `200840` starts the frame: descriptor records at SPR `+1800`, sent out
  through a normal-mode transfer (channel 8, `CHCR 0x101`);
- `200b00` **begins a batch** from a 0x20-byte material record:
  - `+0` count;
  - `+2` ALPHA index (table `3140e0`, 8-byte stride);
  - `+3` FIS slot (TEX0 from the slot tables);
  - `+5/+6/+7` mode bytes (`+6 == 3` reads a vector at `+8..+10`);
  - `+14` float;
  - `+18..+1c` flags.

  It writes a VU1 constant/header block into the SPR buffer (`+84`): a
  GIF tag `...8004`, words at `+20..+bc`, and the UNPACK headers at
  `+70/+80` built from `+0`;
- callers fill per-instance lanes: two quadwords per instance through
  cursors `+94`/`+9c`, pointer arrays `+a4`/`+ac`, count `+c4`, at most 40
  per chunk (`200aa0` flushes at 40);
- `200e60` finalizes a chunk (DMA tag and UNPACK V4-32 `6d078000`);
- `2014f0` flushes: it waits for channel 8, then a destination-chain
  fromSPR (`SADR` = SPR, `CHCR 0x105`) scatters the chunks into the RAM
  buffer at `+7c`.

Vtable `152ac0`: `+08` destructor `201aa0`, `+0c` `200770`,
`+10` `2007e0` (buffer accessors), `+14` `25ca00`, `+28` `201bf0`.

**The user on Soul Street** is mod003 class `166e50` (object `693870`):
- `+14` = `450680`;
- the first call creates the writer (`+1b0`, `201940(2, 0x9c40, 8, 8)`), a
  `FISP` resource (`382ab0`) registered into it, and a `23f120` child
  (`+1b4`, 0x860 bytes);
- every 30 time units (`+1c0`), it walks the scene's characters
  (`48e048+4` list; flags `+18&8`, `+2bc`, `+2c0`, `+4b4`, method `+2c`)
  and adds instances through `200b00` / `200aa0` / `201850`.

It is probably a per-character ground effect (footsteps or splashes in the
rain); not yet confirmed against PCSX2.

**Frame lifecycle (read since):**
- `201850` begins a frame: it selects RAM buffer `+20/+24` by `+74`,
  reserves a 0x60 header (`+2c`, uncached), resets the counters and
  flushes.
- `201600` ends it:
  - finalizes the open chunk, then fills the header:
    - `+0` = 0x60;
    - `+4` = `a1`;
    - `+18` = `f12`;
    - `+34` = chunk count `+b4`;
    - `+38` = size;
    - `+3e/+3f` flags;
  - writes the FIS image list (`+c0` entries from `+b0`) after it;
  - sends the descriptors (`200840`);
  - calls `25cab0(writer, header - 0x10)`.
- `25cab0` (base class `25ca00`) stores the data pointer at `+8`, sets
  `+1c`, and registers the writer with the manager at `*(35de40)` through
  `21cbd0`. The accessors `200770` / `2007e0` hand that block to the
  manager's consumers.

So the batcher **generates a model-like data block in RAM** that the
game's ordinary renderer then draws. It is not a separate VU1 path.

**Still to find before a native port:**
- which consumer draws the registered block, and whether the native model
  path accepts this generated format;
- the VU1 program the RAM buffers feed (its `MSCAL`, and how each
  instance expands into a sprite: position, size, UV, colour);
- the queue path that sends `+20/+24`;
- the exact instance lane layout.

The native port should then capture the batch material (FIS slot, ALPHA,
modes) at `200b00` and the instance records at their writes, draw native
quads with the published FIS images (as the particle draw does), and
retire both SPR transfers with their completion bookkeeping intact.

### Particle colour below zero, as the VU1 program draws it (2026-11-15)

The Soul Street particle (object `fd9840`, class `154180`, lighting
identity mode) has a point colour of (255, 255, 255, -1.0) at the end of
its fade. The old draw rejected any negative channel.

**Evidence: the program itself.** The DMA chain at `object+620` uploads
static microcode from `326940`: `MPG` to VU1 `0x6e0..0x1b18` (image hash
`c8e40f07`). After the point chunk's `UNPACK`, it starts `MSCALF 0x6e0`.
The colour path in that program:
- `0b38`: `lq vf11, 1(vi13)`, the point colour (`+16`);
- `0b40`: `lq vf12, 4(vi02)`, the kind's tint (`+64`);
- `0b60`: `MUL vf12 = tint * colour`;
- `0b80`: `MINIi vf12, I=255`;
- `0ba8`: `FTOI0`.

There is no clamp at zero. GIF PACKED RGBAQ keeps each 32-bit word's low
byte. So a channel of -1.0 (with tint 1) draws as **0xff**, values in
(-1, 0) truncate to 0, and -300 draws as 0xd4.

The identity path now computes `min(colour * tint, 255)`, truncates toward
zero (saturating at INT32_MIN), and keeps the low byte. The non-identity
path has its own clamp to `[0, limit]`, so a negative channel there still
rejects, as do negative tints. The particle-draw suite checks
-1 -> ff, -0.5 -> 0, -2 -> fe, -300 -> d4, and the non-identity rejection.

**Result:** the walk reaches serial 14787. It stops at a scratchpad DMA
write, `1000d080` (fromSPR SADR), at `200e60`, called from `201510`.

### Soul Street VU0 sites: scaled sum, particle step, box, draw setup (2026-11-13)

Four VU0 boundaries on Soul Street, each ported from its exact words:
- **`433c70`** (mod003 `433c08`), idiom `scaledsum`:
  - `LQC2 vf1` (`s4+1f0`) and `vf2` (`sp+150`);
  - `QMTC2 v0 -> vf3` (v0 = 2.0);
  - `MULAw.xyz ACC = vf2*1`, `MADDx.xyz vf1 = ACC + vf1*vf3.x`;
  - `SQC2 vf1` -> {b + a*s, a.w}.

  The idiom capture now records a `QMTC2` (a GPR quadword into a VF
  register) at its own site. The same routine's second block is the
  existing length idiom.
- **`3652d0`** (mod003, particle step, four loop variants):
  - dt arrives once through `QMTC2` (`365350` from `v1` = `*(35dee8)`,
    `36554c` from `s1`);
  - per particle: `LQC2` position and velocity, `VADDA.xyz ACC = p + 0`,
    `VMADDx.xyz p = ACC + v*dt`, two `SQC2`.

  `nativeParticleStep` lists all 26 sites with their exact words, and
  rejects any out-of-order use.
- **`3649f0`** (mod003 emitter method, called from the driver at
  `22ed38`): `LQC2 vf1` (the point copied to the output), then
  `VMINI vf26` and `VMAX vf27`. vf26/vf27 are the driver's box, loaded at
  `22ec9c` and published at `22efd8`. `nativeParticleBox` feeds the point to
  `NativeParticles::includePoint` for the driver frame (method `sp + 40`).
- **`22f3a4` / `22f3d8` / `22f404`** (mod001 particle draw setup): idioms
  `muladd` (`MULA.xyzw` + `MADDw`: a*b + c) and `product2` (`MUL.xyzw`).
  The first two store in the delay slot of `b 22f418`. The idiom walk now
  admits an unconditional `b` (`beq zero,zero`), like `jr ra`, only before
  the final store. A conditional branch still breaks the match.

Tests:
- math suite: 128 scaled-sum, 192 particle-step and 128 draw-setup cases
  with the game's words;
- particles suite: the box sites growing a real driver box, plus
  order/emitter/word rejections.

**Result:** the walk reaches serial 14782 and stops at the existing particle
draw's check, "negative native particle colour" (`22f160`). In the dump:
object `fd9840` (class `154180`, lighting identity mode 1) has a point with
colour (255, 255, 255, **-1.0**), kind 0. Open question before admitting
it: does the original VU1 particle program clamp a negative channel to 0
(invisible), or does the packed GIF byte wrap it to 255? The program has
not yet been identified (transport `22f0e0`).

### Component product 366d10 and far procedural points (2026-11-13)

After the capture fade, the walk enters a new area (Soul Street, Solde),
and two boundaries follow.

**`366d10`** (mod003, called from `39dc9c`) is a VU0 leaf: `LQC2 vf12`
(`a0+560`), `LQC2 vf13` (`a0+570`), `VMUL.xyzw vf12 = vf12*vf13`, then
`SQC2 vf12` (`a0+580`) in the delay slot of its `jr ra`. It is now the macro
idiom `product`: `out[i] = vuMul(a[i], b[i])`. The idiom walk now accepts a
`jr ra` between the last two words only when its delay slot is the idiom's
final store; any other control word still breaks the match. The math suite
runs 128 cases with the game's words; changing the `jr` to a branch leaves
the store unclaimed.

**Procedural sheet `12b13c0`** (class `152d50`, the screen-feedback draw).
The builder (`2478c0..2479c0`) computes UV as an affine function of the
projected first position (`+24c/+250` scales, offsets):

    u = f5 * (f9 + (p.x - f3) * obj[+24c])
    v = f4 * (f8 + (p.y - f3) * obj[+250])

Points projected far off screen, or near the camera, carry huge positions
and UVs. Two points from the route's rejection diagnostic:
- x 21459, uv -28.25/56.77;
- x 251198, uv 2200/-5682.

Both have ADC set. The old `|uv| <= 16` limit was a guess, not a
qualification. A point only reaches the GS through a drawn triangle, so the
checks are now:
- UV must be finite;
- every emitted triangle's three points must lie within the GS XYZ2 range
  (0..4096 px), because the GS would wrap a larger coordinate and a native
  draw would not. Outside that range it rejects with the point list.

On the route, every drawn triangle is in range. Five new cases cover this.
The rejection now prints the point and the mesh's earlier points.

**Result:** the walk reaches Soul Street, with the area title "Solde / Soul
Street" and the "House" prompt drawn natively (serial 14768). It stops at
VU0 site `433c70` (routine `433c08`, a0 = scratchpad `70003dc0`).

### Capture fade 1610f0: a native frame snapshot (2026-11-13)

The frame readback at frame 26560 belongs to the **capture fade**, mod003
class `0x1610f0`, a subclass of the fade `0x161230`. It shows the frame as it
was when the fade began, redrawn over the new scene under the fade colour: a
crossfade. Its methods:
- `+14` update `3d2cd0`;
- `+18` submit `3d2520`;
- `+60` builder `3d2630`;
- `+9c` `3d2400`, empty.

**State byte `+9d4`:**
- **0, capture.** Taken when `+a4 < 0`, `+9c4` is set and `48e048+8c` bit 0
  is clear. One readback node per 64-pixel strip (`+aa0` strips), registered
  with the scene; each strip has an upload header in `+9c4`. Then
  `+a0 = +98` and state 1.
- **1.** The update destroys the nodes and sets state 2.
- **2, draw.** The builder draws only now. Each strip is uploaded through the
  texture manager (`29d9b0`, TEX0 from `23db00`: TBP, TBW, PSM, TW, TH, with
  **TCC 0** and modulate). It is drawn as a sprite, context 2, at
  x = `0x800 - w/2 + 64 i`, y = `0x800 - h/2`, UV +0.5 on pixel corners (one
  texel per pixel). The colour is `+a0`, with ALPHA `0x44` (`3140f0`, normal
  blend), TEST_2 ZTST always, ZBUF_2 ZMSK. `3d3500` then restores the
  defaults.
- The submit enqueues, per strip, the upload chain (type 3) and the draw
  (type 2), then a final type-2 packet.

**Native port, no readback:**
- **Capture.** Patch `3d2d78` (`lui`) to `b 3d3020`, the state-0 tail. Site
  `3d2d7c` (the branch's delay slot) checks the capture condition and claims a
  kept engine image for the object. No nodes, no headers.
- **Copy.** Site `3d2630` (builder entry) copies once, in the frame the
  builder draws into, the **previous presentation** (`kPreviousFrame`,
  stable per game frame) into that image. That is what the GS frame held
  when the game read it back. The frame opens at `114550`, after the
  update, so the copy cannot be issued at the capture itself.
- **Build.** Site `3d2698` (draw path, state >= 2) records colour `+a0`,
  depth `+c0` and the screen (`35de60` `+3c6c/+3c6e`), and requires
  `64 * strips` = width. Patch `3d27b8` to `b 3d2c40`: the builder keeps its
  own packet (register header, `3d3500` defaults, terminator) with strip
  count 0, and skips only the texture-manager allocation, strip uploads and
  sprites.
- **Submit.** Site `3d2520` requires strip count 0 and draws the snapshot
  full screen, 1:1: vertex alpha, GS alpha blend, no depth test, no depth
  write. Its only entry is then the builder's own register packet (0x11
  qwords, exactly the writer range; more rejects). As for the flat fade,
  its final type-2 enqueue (`3d2600`) becomes the real completion:
  `jal 21c9a0` with `a0 = s3 - 90` in the delay slot. `21c9a0(object)`
  clears `+64` and the scene's pending flag `+40dc`, which is also what the
  job's `+14` (`3d24d0`) calls.
- Two wrong turns, recorded:
  - Patching that enqueue to `nop` left `+40dc` set; the main loop spun
    at `221070` and no frame ended after 26562.
  - Keeping the enqueue sent the packet to DMA (`123220` from `112fc0`,
    source `3069fe90` = `+9d8`; the "owner" printed there is the source).

**Engine.** Auxiliary images go from 8 to 16 (`Material::kAuxiliaryImages`).
`kPreviousFrame` stays 8. Images 9..15 are free for kept images: an image
keeps its pixels until a draw into it in a later frame. The bloom, DOF,
feedback and frame-copy effects keep 1..7. The `render_targets` GPU test
copies the previous frame into image 12 and samples it two frames later,
including a repeated presentation. Seven captures can be alive at once; an
eighth recycles the oldest, and a recycled fade's draw rejects.

Guard `3d2400..3d30c0`. Tests:
- `vp2s-bozo-capture-fade`: claim, single copy, build/submit, recycle, and
  geometry;
- the kernel test pins the four patch words and four sites.

Known limit: `releaseGpu` (a lost context) clears the kept images.

**Result:** the capture fade (object `69bd30`, image 9) is captured at frame
26560 and drawn for 29 frames (26562..26590, colour `82828282` down to
`45454545`). The game then changes area (black partial frame, serial
14637; not yet compared with PCSX2). It stops at the next boundary: the
guarded native-algorithm site `366d1c` (entry `366d10`, ra `39dc9c`).
All 88 suites pass. The engine change is BozoEngine branch
`codex/vp2s-kept-images`; the submodule bump waits for its merge, as for
PR #89.

### Extended town route: prompt layer 165c60 and bar 165c30 (2026-11-13)

**Route script.** `tools/pad_scripts/bozo_logun_armory.txt` takes the Logun
route and appends, from frame 26400, the armory walk of the PS2Recomp
script `armory_usa.txt`, converted to frames at 60 per second:
- LEFT for 540 frames;
- UP for 72;
- LEFT for 48;
- CROSS three times.

The Bozo route does not skip cutscenes, so control returns around frame 25600
(the name plate) rather than at 108 s.

**Layer `165c60/165c7c/165cf8`** is the sibling of `165d30`: same thunks, base
teardown `2ef0f0`, and the bracketing completion `44a540`. It is admitted
next to it. The UI-text suite admits it and rejects a mixed tuple and another
completion.

**Element class `165c30`** (build `4489b0`) is a prompt bar:
- placement = element `+58/+5c` + layer `+40/+44`, scaled from 640x480 to the
  512x512 target. Then x1 = 6 + (ox + (512*X/640 - 2)) and y0 = 4 + (oy +
  (512.96*Y/480 - 2));
- y1 = 4 + (y0 + h), with h from rect `+160` (`+16a`);
- a cap from rect `+160` over [x1 - cap, x1], where cap = h (times 0.75 with
  the global flag);
- a body from rect `+170` stretched over [x1, 0x800 + width/2], the right
  edge of the screen;
- alpha = layer `+e0` * element `+28` / 128.

Native site `448d70` (the join after the cap width) records x1, y0, y1, cap,
right, the colour and the resource. `nativeBar` builds both sprites on ps2f
words. The UI-text suite reproduces the route's built packet: x 35072 /
35468 / 36864, y 35304..35896. The guard covers `4489b0..448f80`.

**Result:** the scripted walk moves Alicia through two more streets (serial
14608). It then stops at the GS readback thread again (CSR write at
`299c78`). Some readback request reaches it by a path the depth-probe port
does not cover. Traced (`VP2S_BOZO_TRACE_READBACK`):

**Frame capture through the readback node.** At frame 26560, 160 frames into
the scripted walk, mod003 routine `3d2cd0..3d30b8` does the following:
- allocates and clears a buffer (`112860`, `132e40`);
- constructs a readback node (`29a720`), sets its `+65` (owner queue, type 6
  via `29a504`);
- requests strips of the **main frame**: block = FRAME (`ctx+160`) * 32 =
  `18c0`, PSMCT32, 64 wide, 513 rows, x = 0..448 step 64, into `s4+80`;
- registers the node with the scene (`*(35ddf8)->vtbl+24`);
- calls `3d4530`.

It is most likely an area-transition or snapshot effect of the current
screen. The depth-probe port covers neither colour formats nor the owner-queue
path, so the thread is woken and its GS transfer rejects.

A native port has to snapshot the native frame into a native image, keyed by
the destination buffer's identity. It then has to draw that image wherever
the consumer (`3d4530` and the code using `s4+80`) shows those pixels. The
consumer is not yet analysed; the engine's frame snapshot images exist, but
are not yet bound to an EE buffer.

### Event title ornament 165e00; the route runs all 40000 frames (2026-11-13)

**Element class `165e00`** (layer `165d30`) is a custom element like the name
plate. It has an empty `+1c`, and its `+20` (`4494f0`) builds once through the
layer's `+c4` method `449580`. That builder is linear:
- ALPHA 44, and a TEX0 pair for the same UI page;
- the resource object `590420` (`48e048` `+5c`) again;
- two REGLIST tags of two sprites each.

The builder computes left = ox + 512*x/640, right = ox + 512*(+288 + (x +
text))/640 and top = oy + 512.96*y/480. Mode `+28c` 1 or 2 moves left out, or
right out, by 128.

Native site `449790` (after those adjustments) records left (f21), right
(f20), top (f22), colour (s3) and the resource. `nativeOrnament` then
transcribes, on ps2f words:
- y0 = 16*(top-6) and y1 = y0 + 16*(h+5);
- the centre, from rect `+a0`: left to 0.5*(left+right), then mirrored to
  right;
- the wings, from rect `+90`: [left-w, left] and, mirrored, [right, right+w].

It is stored per element and drawn by the layer walk with the name plate.

**Tests.** The UI-text suite reproduces the route's built packet: all four
sprites' x, y and mirrored UV. Guards: `4494f0..449580`, `449580..449cc0`.

**Result:** the protected route runs **all 40000 frames** ("frame limit 40000
reached", capture serial 28045) with no rejecting boundary. The last frame is
the playable town: Alicia and the party, a cat, and the "Waiting Area" label
with its ornament. All 86 suites pass. The pad script ended long before, so
the run idles in town; going further needs a longer input route.

### UI layer 165d30 admitted (2026-11-13)

mod003 layer `165d30/165d4c/165dc8` uses:
- the same producer/build thunks (object `+18` 3b3150, job `+c` 3b31c0);
- the base teardown `2ef0f0` as object `+10`;
- its own completion `44a540`. That completion calls `100c90` with a value
  from the `48e048` record (`+78`), then the base `2eca00` with the same
  arguments, then `100c90` with the returned previous value: a context saved
  and restored around the base. It stays compiled.

The layer is admitted by those entries, the thunk words and the
`jal 2eca00` at `44a58c`. The UI-text suite rejects a completion that skips
the base and another teardown.

**Result:** the route then stops at its child element class `165e00`
(`58dd00`).

### Object yaw quaternion block 396a80 (2026-11-13)

mod003 `396a80` turns an object's quaternion into a yaw angle:
- LQC2 vf5 loads `a0+b0`;
- program `0x720` runs;
- CFC2.I t1/vi0;
- SQC2 vf8..vf10 store the three rows to SP+20;
- the scalar code hands those rows to `410df0` (native) and `atan2`.

It is ported like the `396c00` facing rotation, through `math::quaternionMatrix`
(W lanes 0, as entry 0x720 leaves them). a0 stays the object until after the
stores. The field-distance suite has 256 cases matching the engine VU0 oracle
(scratchpad and aliased stacks; RAM outside the rows unchanged) and 256
rejections (destination, source, entry, nonfinite input). The guard covers
`396a80..396b2c`.

**Result:** the route reaches serial 13578. It stops at the native UI layer
again, on another layer subclass: types `165d30/165d4c/165dc8`.

### Event UI layer 167850 admitted; custom element 167820 next (2026-11-12)

**UI layer `167850`/`16786c`/`1678e8`** (mod003, constructor `466c80`):
- it builds through the same thunks as the message layer: object `+18` is
  `3b3150` (`j 2ec9c0`, a0 -= 20), job `+c` is `3b31c0` (`j 2ec9a0`,
  a0 -= b0);
- its completion (job `+14`) is the base `2eca00` itself;
- object `+10` is thunk `466ef0` -> `466c10`, which calls the base `2ef0f0`
  and then releases `+274`/`+26c`. That is teardown; the native draw and
  completion do not use it.

It is admitted by those vtable entries and instruction words, including the
base call at `466c20`. The UI-text suite admits it and rejects another
completion, a teardown that does not call the base, and a changed thunk
adjustment.

**Next boundary: element class `167820`** (at `13268dc`). It is not
text-derived:
- it shares only the element draw `+10 2f32d0`;
- `+1c` (`4489a0`) is empty;
- `+20` (`4650d0`) calls `465150`, a large custom GIF packet builder
  (about 0x11b0 bytes, through the writers `475230`/`4751e0`). It reads the
  frame size from `35de60`, a texture record from global `48e048`, and
  element floats from `+e0`.

That needs its own native draw port.

### Element 167820: name-plate banner, analysis (2026-11-12)

**The packet.** Built once: `+20` builds when `+3b` is clear and then sets it.
The packet lies at `+48..+4c`, behind a DMA END tag at `+34`. On the route
(element `13268dc`, 27 qwords) it holds:
- `ALPHA_2 44`;
- `TEX0_2 8007fe8621300000`, then `8007fe8621b10800`: a CLUT load, then a
  256x256 PSMT8H page at block 800;
- four SPRITEs (PRIM `356`: sprite, textured, ABE, FST, context 2), each
  RGBAQ, UV, XYZ2, UV, XYZ2, forming a 2x2 plate. Texels: u 0.5..232.5 and
  233.5..253.5, v 219.5..252.5. Z is fffece;
- two flat strips from the rectangle writer `475050` (PRIM `244`), colours
  `80010101` and `80f8f8f8`: a dark and a light underline.

On the route the plate sits about 210 px left of the 512x512 target.

**Texture identity.** The TEX0 comes from global `48e048` `+5c`: object
`590420`, class `165b40`. That is the native FIS resource class (published by
object at `447b84`), here with key {4e484f4a, 272b}. Its log2 sizes are
`+238`/`+239` (8, 8) and its sub-image table is `+224`. The native draw can
use `imageAsset(590420)`; no GS address is involved.

**Builder `465150(layer, packet)`.**
- Prologue: ALPHA via `475230`, TEX0 pair via `4751e0`.
- Placement: x = screen origin + `+40`*512/640, y = origin + `+44`*512.96/480.
- Plate length: the text child at `+f0` (`2ef860`, `+c` width) and `+27c`,
  both scaled by 512/640.
- Under 29 the narrow path `465b38` is taken; otherwise path A
  (`4653e8..465b30`): sprites whose texels are the table rectangles at
  `+b0`, `+140`, `+150` through the UV helper `410c30`. The two rectangles
  come from `475050` (x0, y0, x1, y1, z, rgba).
- Tail (`465ee0..`): when the event texture uploader `+60` reports its upload
  done (`4430c0`, `+12ac` bit 0), it adds a TEX0 pair and the uploaded image.
  On the route the build ran before the upload finished, so the tail is absent.

**Plan.** Transcribe paths A/B and the tail as a native producer from these
fields, keyed by element. Draw the sprites with the resource image and the
strips untextured, ALPHA 44 (Cs-Cd)As+Cd, at the element's depth. Test
against the route packet values above.

**Native (path A and tail, 2026-11-12).** The builder's first argument is the
layer: placement, length, alpha, depth and the text child are layer fields.

Native site `4653e8` (path A's first instruction) records what the compiled
builder computed: X (f24), Y (f23), L (f28), colour (s6), depth (fp), the
resource (s5), text size (s0) and the layer. `nativeNamePlate` then
transcribes the rest of path A on PS2 float words (`ps2f` FPU
add/sub/mul/div/cvt):
- four sprites, from table rects `+b0`, `+150`, `+140`, `+150` through the UV
  helper's `(1<<log2)/256` scaling;
- the cap width `0.85*w`, times 0.75 with the global flag (`48e04c` byte 3,
  bit 4);
- the two strips at y offset 28, written by the `475050` writer, with the
  screen origin added.

The tail is drawn when layer `+270` is set and the uploader `+26c` reports
done. It adds the uploaded image, under its uploader-entry identity:
- x from 16+X over `0.85*w`;
- y from `((Y + s0/2) - 0.85*h/2) - 8`, over h;
- alpha `+e0*+298`.

It is drawn after the strips, as on the PS2. Path B (`465b38`) and the narrow
tail still reject.

The plate is stored per element when it is built. The packet is built once,
so the native draw is too. The layer walk draws the element from that store.

**Pitfall found.** A check at `465f04` fired on every build: it is the delay
slot of the tail's last `beqz`. The site moved to `465f08`, the tail's first
own instruction. The earlier "tail reached" boundary was this false alarm.

**Tests.** The UI-text suite rebuilds the route's inputs with ps2f (layer
`+40` -266, `+44` 379, `+27c` 240, `+2a4` 75). All four sprites' XYZ2 and UV
match the route's built packet. Both strips match too: dark
(1654,2227)-(1774,2229), light (1652,2225)-(1772,2227). The cap and the tail
geometry/UV scaling are also checked. Kernel guards: `4650d0..466300`,
`475050..475280`, `410c30..410da0`.

**Result:** the plate "Solde / Port of Logun" renders, sliding in at the
left, over the town (the fade has lifted). The route reaches serial 13576 and
stops at mod003 VU0 site `396a8c` (entry `396a80`, ra `3ab5cc`).

### Event texture uploader (2026-11-12)

The type-3 queue entry (dispatch `112fd8`, sending a source DMA chain through
`123550`) came from mod003 class `165630`, an event-effect texture uploader.

**What it does.** Its update `443270` walks up to 16 entries (0x18 bytes at
`+10a8`: TEX0 pair, image `+10b8`, callback `+10bc`). For each, it allocates
or finds a texture-manager slot by FIS key (`29d9b0`, with `29d7c0` evicting
and retrying), then builds the slot's upload packet (`29c5e0`). Each upload
becomes a REF(7-qword packet) / REF(pixels) / END chain at `+1228` (count
`+12a8`). On the route: a 128x128 PSMT8 image to block 3280 and its 16x16
CLUT to 3e24.

Its draw `4431c0` queues each chain as type 3, the last with owner `+90`.
Completion `443190` sets `+12ac` bit 0 and runs scene completion `21c9a0`.
Event-effect draws in mod003, 008, 010, 021, 023 and 024 read an entry's TEX0
through the getter `4430e0`.

**Native.** The image is a decoded FIS file: the pixels are part 0, offset
0x600, of disc file 6e6be300, and the header holds key {4e484f4a, 272d}.
- The enqueue call `443234` is patched to `443190`.
- Site `443238` (its delay slot) checks the submission against the draw: chain
  pointer, type 3, owner only on the last chain, and block entry `4431c0` or
  the loop label `44323c`.
- It publishes every registered FIS image (decoded-file provenance and FIS
  magic required) under its entry address, which is the identity the
  consumers will resolve, and releases empty entries.
- It sets a0 to the uploader.

There is no GS transfer, chain read or job. With several chains, the
completion runs once per chain; the repeats are no-ops.

**Tests.** The resource suite has 9 cases: publication on both entries, plus
rejections for entry, owner, chain, type, class, magic and provenance. The
kernel test pins the patch and the site, and guards `443140..443710`.

**Result:** the route passes the uploads (serial 13548). It stops at the
native UI layer `2ec9e4`, which rejects an unported layer type/build mode:
types 152060/167850/16786c/1678e8, mode83 1, modeca 2.

### Object-list collision loop admitted (2026-11-12)

mod003 `41f340` walks an object list (from `s5+14`, next at `+8`). For each
object it sets the table global `358cc8` the way the `1f7370` wrapper does,
and calls the collision-tree query `1f6f40` directly on the object's tree at
`node+20` (return `41f3f0`). It stops at the first hit and returns 1.

It consumes only the hit flag; no COP2 word in it reads VF state afterwards.
So the leafless-query entry check now admits this return address beside
recursion (`1f72f4`) and the wrapper from `3e70bc`/`3e753c`. Those two read
the hit object's VF1..VF4 afterwards and are ported for it.

The kernel guard covers `41f340..41f480`. The height suite admits the direct
caller and rejects a neighbouring return address.

**Result:** the route reaches serial 13548. It stops at the GIF send owner
`123220` called from `112fe0`, a sibling of the type-2 queue entry `112fc0`
(the depth blur).

### Hit-point transform after a collision hit; the black frames (2026-11-12)

mod003 `3e6d30` follows a collision-tree hit. At `3e7158` (block entry
`3e7104`) it puts the point at SP+160 through VF1..VF4, in place. VF1..VF4 are
still the hit object's matrix: `1f6f40` returns on a hit without restoring
them, and the object is in `358cd8`, as for the `1f6740` port.

The block: LQC2 vf10, then MULAx/MADDAy/MADDAz/MADDw with vf0.w, giving
((R1*x + R2*y) + R3*z) + R4*1 on all four lanes. SQC2 vf11 stores it at
`3e716c`. The native site reads the point at the store and publishes through
the existing `leafTransform`, nearest even.

**Tests.** 512 math-suite cases are bit-exact against ps2f, including
scratchpad stacks and a denormal row lane. Rejections: no hit object, wrong
frame. The kernel guard covers `3e70b0..3e7220`.

**Black frames.** Complete captures at serials 13539 and 13543 (frames 25494
and 25498) are fully black, not only the partial ones. The new
`VP2S_BOZO_TRACE_RECTS_FROM=<frame>` shows the cause: every frame from 25480 on
draws a full-screen rectangle, colour `80000000` (opaque black, A 0x80 = 1.0),
box 0,0,512,512. Its object `6a2040` is the scene's layer-1 pending object. So
the game is holding its own fade; this is not a renderer fault. Earlier
partial captures showed the field because they stopped before that draw.
Whether the PS2 is also black at this point is not yet checked against PCSX2.

**Result:** the route reaches serial 13547. It stops at `1f6f94`, the
leafless collision query, called from a caller not yet admitted (ra `41f3f0`,
mod003).

### Box pair separating-axis test (2026-11-12)

Object-pair test `1f8aa0` first checks the bounding spheres. When they
overlap, it does not restore its VU spill. Instead it reaches the shape-pair
dispatch (`1f8964`), which calls the box-pair test `1f82c0` on the registers
1f8aa0's block loaded:
- vf1..vf4: object A rows (`first+150`);
- vf5..vf8: object B rows (`second+150`);
- vf9: SP+90, with x = A scale (`+204`) and y = B scale.

The test's arguments: a0 and a2 are the box centres, a1 and a3 the half
extents.

**The listing.** About 200 VU0 macro ops, pipelined across the axes. Each
axis is a pair of stores (vf18 to SP+10, vf20 to SP+0). An FPU compare then
returns 0 when separation > radius; after all 15 axes it returns 1. The
three B-side radius terms of the cross axes use the listing's own |R| entries
(for A0xB0, eB1*|R02| + |R11|*eB2), not the textbook ones. They are kept.

**Native.**
- 1f8aa0's overlap store (`1f8e58`) now records vf1..vf9 as loaded. Its spill
  and restore sites invalidate them.
- `1f82c0` is a kernel `stub`. `nativeBoxPairLibrary` serves it (caller
  `1f896c` only), and `nativeBoxPairTest` computes:
  - R[i][j] = Ai.Bj, ta = Ai.T and tb = Bj.T as ((1*x + 1*y) + 1*z);
  - T = PB - PA;
  - the 15 axes in listing order, with an explicit index table for the cross
    terms;
  - the compare as the FPU does it: signed magnitude, with zero and
    denormals equal.

**Tests.** `tools/vp2_bozo_box_pair_oracle.py` evaluates the listing
sequentially and symbolically, producing `tests/bozo_box_pair_oracle.inc`
(the 15 compared lane pairs). The math suite runs 8192 random cases against
it, with denormal inputs, bit-exact. All 16 outcomes are reached (every
separating axis, and overlap). The kernel guard covers `1f82c0..1f8840`, and
the kernel test pins the stub.

**Result:** the route passes it (serial 13545, 1375 batches). It stops at
mod003 VU0 site `3e7158` (entry `3e7104`, scratchpad stack). The partial
capture is fully black again.

### Composite model draws own their children (2026-11-11)

Class `1599a0` (draw method `2b7ab0`) is a composite. With `+878` set it draws
its own model through `239fd0`. Otherwise it walks its children:
- for each slot 2..0, every list child's slot `+8c0+4i`, then its own slot;
- then every list child itself (list `+8d4`, next `+8`, ending at the owner's
  `+8cc`);
- each child with `+63` set is drawn through its vtable `+18`.

On the route, the scene's pending object `999540` drew its child `9a2920`
(same class, `+878` set). The native model capture required the object itself
to be the scene slot, so it rejected the child.

On the PS2 the child's completion (`21c9a0`, already the patched target of
`239fec`) finds that the child is not the scene slot and only marks the child
done. The native path keeps that unchanged.

**Change.** The ownership check now walks this tree from the pending owner
(bounded at 512 nodes and 256 list steps). Recursion happens only through
nodes of the composite class. A list that never reaches its terminator
rejects.

**Tests.** The models suite admits a model reached by:
- the owner's slot;
- a list child's slot;
- a nested composite's slot;
- a list child itself.

It rejects an unreachable model, an owner that is not a composite, and an
endless list.

**Result:** the route draws the composite (serial 13543, 1301 batches). It
then stops at VU0 site `1f82c4` (entry `1f82c0`, ra `1f896c`). That partial
capture is fully black; whether that is a fade or an incomplete frame is not
yet checked.

### Inlined row point, homogeneous divide and matrix product (2026-11-11)

The function around mod001 `2b8020..2b8510` inlines three VU0 macro blocks.
They are added to the macro-idiom table, which is recognised from the exact
COP2 words wherever they occur. The table now holds up to 28 words.

- **rowpoint** (`2b802c`):
  - LQC2 vf15 (point) and vf11..vf14 (rows); `ADDw.xyz vf31 = 1`;
  - MUL each row by the point;
  - per row, ADDA/MADDA/MADD with `1*` on the last two terms, in the orders
    XYZW, YXZW, ZYXW and WYZX (the field row-dot orders);
  - SQC2 vf5.
- **homogeneous** (`2b80a0`): LQC2 vf20; `DIV Q = 1/vf20.w`; WAITQ;
  `MULq.xyzw`; SQC2 vf20, giving all four lanes times Q (a zero w follows ps2f).
- **compose** (`2b84a0`): LQC2 vf1..vf4 (rows A) and vf5..vf8 (rows B). Each A
  row becomes `((B0*a.x + B1*a.y) + B2*a.z) + B3*a.w`, through the MULAx /
  MADDAy / MADDAz / MADDw chain. SQC2 vf1..vf4 each publish their row. The
  capture lives until the fourth store.

All three use the engine's ps2f mul and nearest-even add, as the other VU0
idioms do. Loads capture at their own PC, so a store over its source is safe.

**Tests.** The math suite runs 256 row-point/homogeneous blocks and 256
matrix-product blocks, bit-exact against the ps2f oracle. It includes plain EE
words between COP2 words and division by zero. A store reached without its
loads rejects, and one changed arithmetic word leaves a block unrecognised.

**Result:** the route passes all three in serial 13538. It then stops at the
native model draw `239ff0` for object `9a2920`, which has "no pending scene
ownership".

### Lens-flare light projection (2026-11-11)

The flare owner's block at `256068..256188` (entry `256038`) runs the resident
mode-0 program 0:
- LQC2 vf1..vf4 load the rows at SP+360;
- the FPU intensity code runs (its call `217370` has no COP2, so vf1..vf4 survive);
- LQC2 vf5 loads the light at SP+340;
- `VCALLMS 0`, then `CFC2.I t1,vi0`;
- SQC2 vf6 writes SP+2c0, the screen point the depth probe and the edge
  fades read.

Program 0, read from the mode-0 MPG at `312280`:
- ACC = vf1*v.x + vf2*v.y + vf3*v.z, and vf6 = ACC + vf4*v.w;
- Q = 1/vf6.w, vf6.w = 1, vf6 *= Q, giving (p.x*Q, p.y*Q, p.z*Q, Q).

This is the camera projection's formula, but the rows are used raw: there is
no 0x1f0 column canonicalization here. The port captures the rows and the
light at their loads, and sets t1 = 0 at the CFC2. It computes at the store,
nearest-even, with denormal inputs read as zero. A path that leaves before the
store (no flare intensity) drops the capture.

**Tests.** The math suite runs 512 cases, over the four host rounding modes
and normal and scratchpad stacks, bit-exact against the engine's ps2f
mul/addNearest/div. The host rounding mode is left unchanged. Five rejections:
- the matrix source, the light source and the destination;
- a store without its loads;
- zero depth.

The kernel guard covers `256038..25618c`.

**Result:** the route passes the flare (serial 13538, 789 batches) and stops
at the next VU0 site, `2b802c` (entry `2b8020`).

### Lens-flare depth probe read from native depth (2026-11-11)

Past 24000 frames the route stopped at a GS CSR write (`12001000`, FINISH
clear) at `299f1c`. That is thread `299c30` (argument block `35dd50`), which
downloads a GS rectangle into EE RAM via BUSDIR and the VIF1 FIFO.

**What reads back.** Readback node class `159010`, built by constructor `29a720`
with 0x210 bytes. Request `29a520`:
- flips slot `+95`;
- builds a 7-qword StoreImage packet at `+e0+70*slot` (`sceGsSetDefStoreImage`,
  main `122ab8`);
- keeps the destination at `+200+4*slot`.

Promotion `29a5d0` copies the slot to `+96`. Enqueue `29a4b0` queues `+90` on
the DMA list. The list wakes the thread, which calls notify `299c00` (slot flag
`+97+slot`, scene completion `21c9a0`).

The route's requester is lens-flare owner `253360`:
- it reads 16x16 of the Z buffer (PSMZ24, ZBUF base, 512 wide) around the
  light at `+420/+424` minus 8;
- it counts the samples whose Z is below its light's Z (`+428`);
- it stores the count/256 at `+42c`, one frame later.

`256250`/`2563d8` multiply the flare intensity by that fraction. Off-screen
distance already removes 1/250 per pixel, so a light thousands of pixels away
has no intensity whatever the probe returns.

**Native.** The engine's `sceGsSetDefStoreImage` builds no packet. Its rule
is that readback belongs to the high-level caller, so:
- the request is recorded at that call (ra `29a584` only);
- `29a4d8`'s `jal 201f20` becomes `jal 299c00`;
- native site `29a4dc` (the delay slot) fills the slot's destination from
  `Renderer::depthAt`, which gives GS Z of the frame presented last, read back
  by tiles;
- it marks `+64` and enters the real notify with the node.

No DMA job, no thread wake, no GS transfer. The owner-queue path (`+65` set)
still fails closed.

**Native rules.**
- Only PSMZ32 (4 bytes) and PSMZ24 (3 packed bytes) are owned, rows top-down,
  which is the layout the consumer reads.
- Samples outside the frame, or with no renderer depth (headless, tile not read
  yet), read as all-ones Z, so they never count as visible. The PS2 would read
  whatever GS memory lies beyond the buffer.
- The route's probe is at (3868, 10492), fully off-screen, so its flare has no
  intensity on either side.

**Tests.** `vp2s-bozo-depth-probe` (25 checks):
- the route request: 768 hidden bytes, `+64`, request consumed;
- Z24 layout and pixel-centre coordinates, and the consumer's count;
- edge columns, unavailable depth, Z32 bytes and Z24 clamp;
- rejections: colour and Z16 formats, size, buffer width, no frame, foreign
  caller, not the original enqueue, class, job class, owner queue, slot,
  missing request, destination.

The kernel test pins the patch, the site, and bit flips in the five guarded
ranges: `253360..25355c`, `29a4b0..29a514`, `29a520..29a5c4`,
`29a5d0..29a604` and `299c00..299c28`.

**Result:** three requests are served (frames 25485-25488, slots alternating).
The route reaches the town field (serial 13536, 1076 batches). It now stops
at the flare owner's next VU0 site, `256068` (entry `256038`).

**Diagnostics added.** Device-write rejections print `s0..s7` and the code
addresses on the stack, so a thread or virtual call names its owner.
`VP2S_BOZO_WATCH` also reports library calls, and compiled code between
calls, that change the watched 16 bytes. `VP2S_BOZO_TRACE_READBACK` prints
requests.

### Ship-scene depth blur drawn natively (2026-11-11)

Main `0x1152c0`'s multi-copy depth blur is now drawn by `bozo/native_depth_blur`.
No GIF packet is sent or decoded.

**Capture.** The compiled builder still runs, including its own cos/sin calls.
Native sites at the entries of its two GIF writers record the scalar arguments
it computed, only when called from `0x1152c0`:
- plane writer `0x116070`: w, h, alpha, Z;
- copy writer `0x115830`: frame FBP, sizes, ABE, vertex alpha, AREF, copy Z,
  dx, dy and the end-tag flag. Its stack arguments are read through the
  runtime's mapping, since the update thread's stack is in the scratchpad.

A build opens at the double-buffer base `+0x3c88[+0x3cb0]`, and every later
call must start exactly where the previous one ends. Plane writers emit
8 + ceil(w/64) + 3 qwords and copy writers 14 + 2*ceil(w/32) (+1 end tag),
which proves the size formulas against the real writers. The route frame is
8*19 + 6*46 + 1 = 429 qwords, the traced type-2 entry.

**Publication.** At mod001 `0x1ffe88`, the delay slot of draw `0x1ffe70`'s
enqueue call, the build for index `+0x3cb1` must start at `+0x3c98` and span
`+0x3ca0` qwords. The passes are then drawn and `+0x3c98` is cleared, which is
the store `0x114ff8` makes after enqueueing. `0x114fa0` therefore queues
nothing; with no queue (`+0x3c84` 0) nothing is drawn either. The real
`0x21c9a0` completion still runs.

**Admitted modes.** PSMCT32 frame, PSMZ24 depth, whole 32-pixel strips,
same-size source and destination, ABE, nonzero AREF and a nonzero offset. The
sequence must start with an alpha-0 plane and end with the end-tagged copy.
Anything else rejects (no-offset copies use an unexercised writer path).

**Drawing (engine `Material::frameDepth`, BozoEngine PR #89).** The GS keeps
the markers in the frame's alpha. Here the main target's alpha is presentation
coverage, so the markers live in image 6, drawn with the main frame's depth:
- planes replace image 6's alpha (GS blend form D, colour mask A), Z test
  GEQUAL at the plane's Z, no Z write;
- each copy first snapshots the frame's RGB into image 6's RGB (nearest);
- it then samples image 6 (RGB and markers) at the writer's geometry: 32-pixel
  strips moved dx/16 and (dy halved toward zero)/16, texels u 32k..32k+31.5,
  v 0..h-0.5, bilinear when `+0x3c77` is set;
- that copy is drawn into the frame's RGB with vertex alpha, alpha test GEQUAL
  AREF, Z test GEQUAL at the copy's Z, and GS blend (Cs-Cd)As+Cd;
- the same draw goes into image 6's alpha, so later markers see As as the
  GS's RGBA write leaves it.

The engine's shader stores alpha/128 in 8 bits and tests round((a*255)/255*128).
Markers 0x40/0x41/0x42 (bytes 128/129/131) test back exactly. Plane Z keeps its
low 24 bits, which is the engine's GS rule, so first-frame leftover tables
(0xdfff005a) draw at 0xff005a.

**Tests.** `vp2s-bozo-depth-blur` (83 checks) replays the route's 14 writer
calls from the dump values on a scratchpad stack. It checks the 429-qword
packet, the pass list, every copy's first-strip position and texels against
the PCSX2 dump, plane columns, retirement, the no-queue case, leftover Z, and
rejections: caller, sequence gaps, AREF 0, no offset, size, Z32 frame,
partial strips, short sequence and size mismatch. The engine GPU test covers
`frameDepth`. The kernel signature test lists the three new sites; the guarded
source ranges are main `0x1152c0..0x116528` and mod001 `0x1ffe00..0x1ffea4`.

**Result:** the protected route publishes the blur natively (14 passes, 512x512)
and runs all 24000 frames ("frame limit 24000 reached", capture serial 12787)
with no rejecting boundary.

**Visual evidence.** Native captures were compared against PCSX2 snapshots of
the same lines. In the Alicia close-up ("I am concealing my identity...",
serial 11834), the PS2 dump has no blur passes, and the native frame matches
the PCSX2 snapshot: only the scene DOF softens the background.

In the Dylan shot with Alicia's hair in front ("...!", serial 11734), the blur
is active. Mean absolute gradients, native with the blur versus with it skipped
(`VP2S_BOZO_DEPTH_BLUR_SKIP=1`, diagnostic only):
- foreground hair 1.60 vs 3.34 (the far copies);
- background 4.17 vs 5.22 (the near copies);
- face 10.35 vs 10.36 (in focus);
- 20% of pixels change.

The PCSX2 snapshot's background is still softer (2.09 at display scale, while
its in-focus face is also 1.35x softer than native from snapshot scaling).
That residual is open. PCSX2's own frame-as-texture handling is not a
bit-exact reference, so it is not tuned.

**Engine dependency.** This needs BozoEngine PR #89 (`Material::frameDepth`).
Bump the submodule pointer to merged engine main once it lands.

### Ship-scene multi-copy depth blur: analysis (2026-11-11)

The route's next stop is the generic GIF send `0x123220` reached from queue
type 2 (`0x112fb8` -> `0x1235b8`, channel 2). Nothing has been ported yet. The
boundary message for this call site now prints the effect's parameters.

**Producer chain.**
- The packet is ctx's double-buffered immediate list (ctx = `*(0x35de60)`):
  start `+0x3c98[i]`, qwords `+0x3ca0[i]`, index `+0x3cb1`.
- It is built by main `0x1152c0`, called from mod001 `0x209d4c`. That is the
  update of the effect object whose `+0x8c` is ctx. Its camera projections
  (`0x209aa0`, already native) fill the plane tables `+0x3e8c[i]` and
  `+0x3ecc[i]`.
- It is published from scene-object draw `0x1ffe70`. That method calls the
  enqueue `0x114fa0` at `0x1ffe84`, then the real completion `0x21c9a0`.
- The only type-2 enqueue on the route is `ra=0x114fec`: source `0x98ab40`,
  429 qwords.

**Builder.** Parameters come from `0x113aa0`:
- `+0x3e7c` on, `+0x3e7d` plane pass, `+0x3e7e` final pass;
- `+0x3e7f` n copies (at most 6), radii `+0x3e80..+0x3e84`;
- `+0x3e88` final plane Z.

Plane writer `0x116070` (GS context 2): FRAME_2 = ctx+0x160 with FBMSK
0x00ffffff (alpha only), TEST_2 Z GEQUAL with no alpha test, ZBUF_2 = ctx+0x170
with ZMSK. Sprites in 64-pixel columns write RGBAQ alpha = marker, at Z = plane.

Copy writer `0x115830` (context 2):
- TEX1 bilinear when `+0x3c77` is set; CLAMP clamp/clamp;
- ALPHA 0x44 (ordinary alpha); ZBUF without writes;
- TEST: Z GEQUAL, plus alpha test GEQUAL AREF when its argument 14 is nonzero;
- PRIM sprite with TME, FST, context 2, and ABE from argument 10;
- TEX0 = the frame at `+0x1e0` (FBP), TCC on;
- RGBAQ = 0x808080 plus the copy alpha;
- UV sprites in 32-pixel columns, offset by (dx/16, dy/32).

Pass order:
1. A first plane pass writes alpha 0 at the format's maximum Z.
2. For copy i of n: angle 2*pi*i/n, radius r_i = r0 + i*(r1 - r0)/(n - 1),
   offset 16*r_i*(cos, sin) through `0x12dbc0`/`0x12df60`. The plane pass writes
   alpha 0x40+i at `+0x3e8c[i]`, then the copy is drawn with alpha 0x80 and
   alpha test AREF 0x40+i.
3. The final pass writes alpha 0x80 at `+0x3e88`, then n copies with radius
   factor 24, using `+0x3ecc[i]`, via mod001 `0x214300`/`0x2144c0`.

**Route values.**
- Flags on/planes/final = 1/1/1, n = 3, r = 0.2..4, final Z 0xffffff;
- frame FBP 0xc6 PSMCT32, depth PSMZ24, bilinear, 512x512;
- near planes 0x604027, 0xdfff005a, 0x8b3883;
- far planes 0x8b0224, 0x36a04d, 0xfffb008b.

**Open question.** Several plane words lie outside the 24-bit Z range. Whether
they are genuine (projections of points behind the camera) or a native
projection defect decides which pixels each layer reaches. The GS's handling
of Z beyond the PSMZ24 range also matters. The separating evidence is a PCSX2
GS dump of this frame (the `0x116070` sprites' XYZ2 Z), compared against the
native `0x209aa0` projection inputs. The native port should follow that: plane
markers into the native frame's alpha, then sampled-frame copies with the
engine's alpha test and GS blend, published at `0x1ffe84` with no queue entry.

**PCSX2 evidence (same day).** The route was replayed in PCSX2: the pad script
shifted by +250 frames, and 29 one-frame GS dumps from 180 to 361 s. The
325-361 s dumps show the same dialogue shots as the native stop, including the
foreground-hair close-up of capture serial 11695.

None of the dumps contains this effect:
- no context-2 alpha-only (FBMSK 0x00ffffff) planes;
- no copies alpha-tested against 0x40+i into the display frame (FBP 0xc6).

They do contain the scene DOF passes (FBMSK 0xffffff / 0xff000000 into its work
buffers), which `native_dof` already owns.

So the real game does not draw the ring-copy blur where the native run enables
it (+0x3e7c = 1, n = 3), and some of the native plane words are out of range.
The next step is the upstream divergence: who calls the setter `0x113aa0` (from
mod001 `0x2099d0`) natively, with which arguments, compared against ctx
+0x3e7c..+0x3f0c in a PCSX2 save state of this shot. Porting the effect as it
stands would draw something the PS2 does not.

**Resolved: the effect is real; the out-of-range planes are first-frame leftovers.**
- *Event command.* Class `0x15d6e0`, execute `0x37c1f0`, calls set-blur
  `0x2098f0` at `0x37c244` with record +0x20 bits (enable/planes/final),
  +0x18 level and +0x1c final Z. The native call is level 3 with all three
  flags set; the effect object then reads +0x98..+0x9b = 01 01 03 01.
- *PS2 at 334/340 s* (save states, slots 7/8). The last setter calls were the
  mod003 warm-up at `0x3d59f0`/`0x3d5a18`: enable n=1, r=0..1, then disable.
  That allocates the two 0x5460 buffers and leaves +0x3e7c = 0. Since
  `0x2098f0` never disables through the setter, the PS2 had not yet run the
  level-3 command.
- *PS2 at 360-430 s* (GS dumps every 3 s). The effect is drawn at about
  375-384 s. One frame in pass order:
  1. alpha 0 at Z 0xffffff;
  2. for i = 0..2: a plane with alpha 0x40+i at the near Z (0x84fe0, 0x5ba58,
     0x45d20), then a copy with TEST 0x5040b+16i, vertex alpha 0x80, and offsets
     (0.19, 0), (-1, 0.875), (-1.94, -1.69);
  3. alpha 0x80 at Z 0xffffff;
  4. for i = 0..2: a plane with alpha 0 at the far Z (0x11fee4, 0x164fad,
     0x1d56e9), then a copy with TEST 0x5001b (alpha >= 1) and vertex alpha 0x60.

  That is 128 plane sprites and 96 copy strips per dump, with ALPHA 0x44 and
  frame FBP 0xc6.
- *Planes.* `0x209aa0` projects (0, 0, d, 1) by camera +0x330. Near
  d = focus(+0x2a4) + s(1+i), clamped to <= +0x278; far
  d = focus - 0.2s(1+i), clamped to >= 10. Here
  s = 200 * f2^2 * f4^2 * (f5/fov)^2, with fov = +0x230, f2 = +0x2b0,
  f5 = (+0x270 - +0x260)/4/tan(0.698), and f4 = focus/f5.
- *Native camera at the stop.* This gives near 0x76f3d/0x4ec16/0x3ac29 and far
  0x12f514/0x198456/0x26fd49: the same scale and order as the PS2. The native
  tables (0x604027, 0xdfff005a, ...) are not these. The command's immediate
  `0x1152c0` build (`0x2099d8`) runs before any update fills the tables. The
  PS2 tables also hold leftovers before the effect (0x97e0808, 0x9880046, ...),
  so its first frame is built the same way.

The native port should therefore follow the dump: plane markers into the main
frame's alpha, then sampled-frame copies with the alpha test and blend, in
this order. A diagnostic `VP2S_BOZO_BOUNDARY_RAM=<file>` now writes EE RAM at
a rejecting boundary, for comparison with a PCSX2 state's eeMemory.bin. The
PS2 reaches this command later relative to the sampled shots than the native
run does. That pacing difference is noted but not yet measured.

### Flat-fade flag bits that never reach the draw (2026-11-11)

The ship scene's flat fade (class `0x161230`, mode 0) arrived with flag byte
+0xf5 = `0xe0`. The native fade rejected any nonzero +0xf5, so the route stopped
at the `0x3d38d4` capture. The rejection message now names the object, its
class and bytes f2..f5.

All readers and writers of +0xf5 in mod003 near the class:
- the constructor `0x3d4b90` installs `0x161230`/`0x1612ac`, then writes bits
  0..4 only, so bits 5..7 keep whatever the byte held;
- the builder `0x3d3660` reads bit 2 (skip), bit 3 (gate through `0x3d4fe0`)
  and bit 4 (skip);
- the update reads bits 3 and 4 again, bit 0 (count frames with the global
  counter) and bit 1 (keep the object at the end instead of the vtable +0x10
  call), between `0x3d46c0` and `0x3d47e4`.

No class method reads bits 5..7, and bits 0..1 never reach the rectangle. The
capture and the publication now reject only bits 2..4 (`kFadeDrawFlags`);
f2, f3 and f4 must still be zero. f4 selects the GS ALPHA entry at `0x3140e0`:
0 -> entry 2 (ordinary alpha), 1 -> entry 7, 2 -> entry 1 (additive).

The 64 whole-builder fade cases now vary the admitted bits (`0xe0` included),
and bits 2, 3 and 4 each reject at publication, as does a nonzero f2/f3/f4.

**Result:** the route passes the fade and reaches frame serial 11695, then
stops at graphics service `0x123220` (called from `0x112fc0`).

### Inlined plain dot product, mod003 436eac (2026-11-11)

The ship close-up stopped at mod003 436eac, inside the function at 436e08.
The block is a straight inlined VU0 dot product:

- LQC2 vf1 = object +0x220; LQC2 vf2 = the stack vector at sp+0xc30;
- MUL.xyz vf3 = vf1*vf2; ADDy.x vf1 = vf3.x + vf3.y; ADDz.x vf1 += vf3.z;
- SQC2 vf1 to sp+0x1f0.

The EE then reads lane x and, when it is negative, resets the stack vector to
(0, 0, 0, 1). The block is now the `dot3` entry of the macro-idiom table. Like
the others, it is recognised only from its exact COP2 words. The loads are
captured at their own PCs, and the store writes {(x1x2+y1y2)+z1z2, y1, z1, w1},
computed in PS2 arithmetic (plain adds, no accumulator).

The math suite's macro-idiom loop now has a sixth kind for it, checked
bit-exact against the ps2f oracle. As for every kind, a store reached without
its loads rejects.

### VU1 set-up routine 20: sphere map (2026-11-11)

The ship scene's mesh a8a052a4/0+e450 has set-up routines [20, 48]. The
offline converter rejected routine 20, so the pack had no record for it.

Routine 20 is at 0x1078 in the model programs (set-up table entry 20), with
the same body in every build. With e the unit eye direction in object space
(VU row 72) and n the vertex normal, it computes:
- r = 2(n.e)n - e and v = Rn r (rows 73..75 are Rn^T);
- q = sqrt(|8 - 8 v.y|), since the VU's SQRT takes |x|;
- S = v.x + q/2, T = v.z + q/2, Q = q, stored as 12-bit fixed point.

Rows 72..75 and vf31 = 1 are the object set-up's, as documented by
`runObjectSetup` in vp2s_vu1_hle. The GS divides by Q, which gives the
classic sphere map u = v.x/q + 1/2.

The converter keeps routine 20 with its data, like skinning, fade and scroll.
`sphereMapTexture` computes it per vertex at draw time. A later routine 48
adds its offset to S and T before the division, as on the VU. Combinations
with skinning or routine 36 reject.

The models suite checks 4096 vertices against the listing evaluated in PS2
words (within 2/4096), plus the unit-disc bound for unit normals. Every
routine-20 mesh now converts; only routines 26 and 40 remain unconverted.

**Result:** the route reaches the ship scene's character close-up (frame
serial 10339) and stops at the mod003 VU site 436eac (entry 436e08).

### Object-transform denormal inputs (mod001 249180, 2026-11-11)

The scene-node update 248fc0 (vtable +0x64 of many classes) rejected the
quaternion {9c888d64, 1ca37b8c, 80000554, 3f800000}: a near-identity
rotation with a denormal z.

`VP2S_BOZO_WATCH=<hex address>` is a new diagnostic. It logs every native
site whose handler changed the 16 bytes at that address. On this quaternion
it shows that no native handler wrote it: an EE store did. PS2 arithmetic
never produces a denormal, so the word comes from data (most likely an
authored asset value). The bytes are not stored raw on the disc, because
the assets are compressed.

VU0 reads a denormal operand as signed zero, so `objectWorld` now flushes
every input word that way before any host arithmetic. Exponent-255 words
still reject. This deliberately changes the policy: the world suite no
longer expects a denormal rejection. It checks instead that denormal
quaternion, attachment and parent words give the same result as their
zeroed forms, and that exponent 255 rejects.

**Result:** the route renders the next scene, the ship interior (frame
serial 7989), and stops at a mesh that is not converted (model a80770,
mesh a8a052a4/0+e450, site 239ff0).

### Squared-length idiom (mod003 397a9c, 2026-11-10)

mod003 397a60 opens with the first five words of the inlined length block
(LQC2 vf24; MUL.xyz vf24^2; ADDw.xyz vf25 = 1; ADDAy; MADDz.x) and stores
vf24 straight away, without SQRT. The result is
{(x2+y2)+1*z2, y2, z2, w}.

It is the fifth `macroIdioms` pattern, `squared`. The load is captured at its
PC and the formula is computed at the store, in PS2 words (ps2f, nearest
even). The sqrt variant is still claimed first by `nativeLengthIdiom`. The
macro-idiom suite now covers it (384 blocks, five kinds).

**Result:** the route passes 397a9c (still the black scene transition) and next stops at the object-transform input gate in mod001 249180 (entry 248ff8): a nonfinite or denormal input word.

### 3d15c0 rotation blocks and the 443720 event state machine (2026-11-10)

**3d15c0:** three program-0x720 blocks (LQC2 vf5, VCALLMS 0x720, CFC2 t1/vi0,
SQC2 vf8..vf10):
- quaternions from SP+1e0 and SP+1d0 (built by the EE code from a
  sine/cosine pair) and from *(s2+84)+b0;
- rows to SP+230, SP+1f0 and SP+1f0.

The load base is rewritten before the stores, so the quaternion is captured
at the load. The rows come from `math::quaternionMatrix`; entry 0x720 sets
VF16 = VF0, so W is 0. Guard `3d15c0..3d1b94`. The field-distance suite
checks 192 cases against the independent 0x720 oracle, including a source
overwritten between load and store, and a base mismatch that rejects.

**443720:** a scalar state machine whose 7-way computed jump (table 48d9c0)
ended the export's first fragment. Case 0 (443780..443800) was never
compiled, and the event's end jumped to it. The whole original function is
admitted as one entry, with the function and the table guarded by
signature, as was done for `ui_transition_002ea350`.

**Result:** the route passes the end of the town event (fade to black) and
next stops at the VU site mod003 397a9c.

### Native screen-zoom trail and an omitted destructor (2026-11-10)

**Boundary:** an unowned graphics builder submission, writer 5907b0 from
mod003 374c08.

**Class 15d420.** Its draw method 374be0 flushes the packet built by 374c20:
- The packet sets ALPHA_2 0x44 ((Cs-Cd)·As+Cd), TEX1_2 nearest, TEST_2
  always, ZBUF_2 from globals+170 loaded with `lwu` (so depth is written),
  TEXA 0x60, COLCLAMP and context-2 textured SPRITEs.
- Each SPRITE is a REGLIST (TEX0_2, UV, XYZ2, UV, XYZ2) over one 64x32 page
  of the display buffer: TBP = FRAME's FBP·32, plus 0x20 per page, PSMCT24.
  FRAME here is 0x010a0080: FBP 0x80, FBW 10.
- The pages are placed into the current target (512x512 for event cameras),
  either zoomed about the centre by obj+a4 (flag c0 bit 0) or shifted by
  obj+b0/b4. Screen scales are W/W0 and H/H0·(1+fields); the origin is
  0x800 − size/2.
- Alpha is (1−obj+98)·160 in RGBAQ, which the GS modulates with the texel
  alpha 0x60.

**Native owner** (`native_screen_zoom.cpp`, sites 374c04/374c10 on the
delay slots, plus retire/flushed at 120f4c/120f58, like the screen
rectangle):
- It computes the strips from the object fields and display globals, in the
  builder's EE ps2f order.
- It checks the writer's exact extent: 0x20 + 0x80 + 0x40 per strip.
- It draws the strips from the renderer's previous presentation (the display
  buffer the pages come from): nearest, vertex alpha 0x60·A>>7, alpha blend,
  depth test always, depth 0xfffe06 written.
- The packet is never decoded. Its scalar flush keeps its bookkeeping.
- The GS reads the pages while overwriting them; the native draw samples one
  snapshot, which is the intended image.

**Test:** `vp2s-bozo-screen-zoom` checks 5040 strips against the builder
restated in double precision (worst 1/16 px, the 12.4 truncation), the page
order, the alpha, the vertices and the frame-layout rejection.

**Destructor:** the run then jumped to mod003 386f60, a deleting destructor
(slot 8 of main's vtable 15dd20) that the analysis export omitted. It is
admitted as its own entry in `overlay_entries` with a byte signature.

**Result:** the route reaches "( We need to prepare ourselves before heading
to Dipan. We might have fighting ahead of us. )" and next stops at the VU
site mod003 3d166c.

### All chain-physics sites in PS2 words (2026-11-10)

Every native site of the chain owner 1fd110 now uses `Ps2Word`, a VU0 word
with the engine's ps2f definitions. For normal finite operands each op equals
the host's correctly rounded result (double rounding is harmless for ×, ÷ and
√ at these precisions), so in-range results are unchanged bit for bit. Every
other word follows the VU:
- saturation to ±0x7fffffff (exponent 255 is a number, up to about 6.8e38);
- denormals read as zero;
- DIV/RSQRT by zero give ±max.

No host floating-point state changes: the integer square root restores
MXCSR. The EE FPU in the engine is ps2f as well, so its comparisons branch on
these words exactly as on the console.

**Converted:**
- segment distance 2120a0 and point/segment 211fb0;
- segment/sphere contact 1fc4b0 and collision normal 1fc690;
- distance constraint 1fc860 (1fc908/1fc984/1fc9cc and 1fc79c/1fc7f8/1fc844);
- angular constraint 1fcdac/1fcdf0 and joint composition 1fce30;
- collision query capsule 1fde6c, velocity update 1fe934 and motion
  1fcb08/1fcb24;
- collision response 1fc030 and both plane contacts (1fbfb0, 1fbd60);
- the 1fd110 blocks (placement, split, rotations, blend, product), bone aim
  1fe598..1fe6c0 and the capsule pair 1fc300.

Each site was transcribed from its listing: ACC chains, MR32/OPMULA cross
products, RSQRT versus SQRT+DIV.

**Tests:**
- The bones-suite references for these sites now use ps2f too. The math-suite
  oracles already did.
- Rejection cases for NaN words, denormals, 1e9 and FLT_MAX became value
  checks (saturation, zero, exponent-255 results), deliberately.
- Record and caller checks still reject. So do the clamped-parameter checks
  of the collision normal and response.

**Result:** the route passes the voiced dialogue and Alicia's chain. It stops
at an unowned graphics builder submission (writer 5907b0 from mod003 374c08).

### Chain physics far from the origin: segment distance in PS2 words (2026-11-10)

**Where the 1e36 segment came from:**
- It is the capsule that the chain owner 1fd110 builds in its own frame at
  1fde6c: origin = the current node's position (+30), direction = neighbour
  minus current.
- The first jump is in the distance constraint 1fc860. Its pinned anchor node
  (weight 0) is already at y = 99858 while the free node is at y = -500. So
  the anchor's bone is about 1e5 away: it looks like a hidden actor parked
  far off.
- The constraint pulls the free node about 1e5 in one step. Over the next
  frames the Verlet chain grows until positions reach about 1e36. This is
  plausibly the same on PS2, where floats saturate instead of becoming
  Inf/NaN.

**Change:**
- The segment terms (2120a0) now use the engine's ps2f word arithmetic
  instead of host floats with a >1e8 guard.
- ps2f rounds the exact result to nearest even, so for normal finite operands
  it matches the old results bit for bit; all 512 segment distances still
  match.
- For any other word it follows the VU: saturation to 0x7fffffff, exponent
  255 as a number, and denormals read as zero.
- The bones test's segment oracle uses ps2f as well. Its rejection cases
  (NaN word, denormal, 1e9) became deliberate value checks.

**Next:** the remaining chain sites still reject or guard these magnitudes,
starting with point/segment 211fb0, then the collision query, velocity,
constrained position and motion sites. They need the same conversion, or a
PCSX2 comparison first to confirm that the chain really runs away there.

### Cull transform 2202d0 and box/frustum test 212950 (2026-11-10)

With the voice playing, the town dialogue runs a new loop: mod001 2202d0
culls the listed objects against the camera frustum.

**Cull transform (2202d0):**
- Block 2203e0 composes the rows at s4+2f0 with the object matrix that
  vtable +68 returns, into SP+a0.
- The EE code transposes SP+a0 in place.
- Block 2204a4 transforms the point at SP+e0 by those rows into SP+90.
- Both blocks are native, with the VU0 MULA/MADDA/MADD order and nearest
  rounding. The math test checks 1024 cases against the engine's ps2f oracle.

**Box/frustum test (212950):**
- It is a separating-axis test of an oriented box (a1: centre, three axes,
  half extents) against the frustum record (a0: origin, three axes,
  extents).
- About 290 VU0 macro ops feed 38 stack stores. The EE code compares them and
  returns early.
- VF registers stay live across those EE branches, but no branch skips a VU
  word except to the exit. So the native code transcribes the listing in
  order, one ps2f statement per macro op, once at the first load.
- Each later load checks its base register; each store writes its qword.
- Lanes carry definition bits, so a store never publishes a stale register
  lane (mostly w).
- **Test:** all 38 stores against the listing evaluated symbolically in
  double (24 random cases, bound from the same expression on magnitudes).
  The worst error is 1.2e-7 of magnitude, and the lane masks match exactly.

**Result:** the dialogue reaches its next line ("But, my father will never
listen to anything that I have to say.").

**Next boundary:** segment distance 2120a0 (called from the capsule pair
1fc5b0) rejects a second segment whose start is about -1.4e36 and whose
direction is its exact negative. The record (s4+230) belongs to an object
built on the caller's stack. Values that size may come from a saturated VU
divide upstream, so they need tracing before the >1e8 guard is relaxed.

### Town dialogue: the voice never played (2026-11-10)

The route stopped on the line "(The gods will launch an attack on Dipan just to
lure us out.)". CROSS presses did nothing because the text box waits for the
voice line, not for a button.

**The wait chain, from the screen down:**

| Where | What it waits for |
|---|---|
| Text box 165ae0, mode 5 | byte +0x3aa cleared by the next line (2ee6a0) |
| Owner 3b1290 (vtable +0x10 = 15fe10) | voice slot 2 done (3f0570 reads slot +0x22) |
| Voice poll 3f12d8 | sound entry 6 loaded (main 10f560, state 2) |
| Loader 109b80, state 6 | its bank queue to drain (main 109f68) |
| Bank upload 109220, state 5 | the IOP's chunk reply (EE callback 10a1e0) |
| Csd worker 0x54384 (IOP task 9) | `WaitSema(3)`, the SPU transfer lock |
| Csd 0x50194 (IOP task 7) | Csm export 9 = 0 (busy byte 0x46ac2) |
| Csm reverb change (export 8) | two DMA-channel-1 transfer ends |

The reverb change programs both cores, then calls libsd export 31 for core 0.
It registers the next step on channel 1's transfer interrupt (Csm export 21
stores it in 0x46a5c[1]). That step clears core 1 the same way, and the last
step clears the busy byte and releases the lock.

**Cause:** the engine's libsd treated export 31 (`sceSdCleanEffectWorkArea`)
like export 25 (`sceSdClearEffectWorkArea`). It cleared the area and returned,
but never raised the channel's transfer interrupt. The chain stopped after its
first step, so Csd kept semaphore 3 and the voice bank ("SEQW", 0x37c00 bytes)
was never uploaded.

**Fix (engine):** export 31 now clears the area and reports its end as its DMA
channel's transfer interrupt (handler, else callback), like a voice transfer.
Export 25 is unchanged. The engine audio test checks both.

**Second bug, exposed by the first:** every IOP-to-EE reply allocated a 16-byte
message from the game heap and never freed it. The kernel runs a queued
handler's end only for a completion frame, and the reply handler was not
marked as one. The heap runs to the end of RAM, so the buffers crept up to
thread 1's stack. With the voice and reverb traffic, frame 4648 returned to
0x4010, the reply header word.
- **Fix:** `NativeCommandReplies` marks its handler as a completion frame.
- **Test:** the reply test now checks the queued frame is a completion frame.
  It fails without the fix.

**Result:** the run passes frame 4648 and stays on the voiced line until the
next boundary, the inline 4x4 multiply at 0x2203e0.

### Profiling the town cutscene: texture pictures were rebuilt per mesh (2026-11-10)

The headless app has an opt-in sampling profiler (Windows):
- `VP2S_BOZO_PROFILE=out.txt` turns it on, and `VP2S_BOZO_PROFILE_FROM=frame`
  sets the first sampled frame.
- A side thread suspends the main thread every millisecond and records its host
  RIP (as an offset from the image base) and the guest PC/RA last published by
  `onFrame`.
- Map the host offsets with `nm -C` on the exe (it has symbols but no line
  info): `ImageBase 0x140000000` + offset. Offsets outside the image are
  driver/system code.

**Frames 3000-3600 (town cutscene), before the fix:**

| Share | Where |
|---|---|
| 36.7% | `NativeTextureAsset::picture` |
| 40% | outside the exe (mostly its allocation and zero-fill) |
| about 7% | the inlined-block recognisers |

`picture()` expanded the whole texture (up to 1024x1024 RGBA) into a new
buffer on every call, once per textured mesh per frame.

**Fix:**
- Each asset now caches its expanded picture per palette part. Assets are
  immutable after load: only the loader writes texels and palettes.
- The three recognisers (length, macro, inverse) now run only after every
  specific handler, as `nativeMathInstruction`'s default case, so claimed
  sites no longer pay for their code scan.

**Result:**

| Run | Before | After |
|---|---|---|
| 3600 frames | 155 s | 61 s |
| 4800 frames | 5 min 25 s | 1 min 41 s |
| 2200 frames | 26 s | 21 s |

Frames 2200 and 4800 are pixel-identical to the captures before the change,
and all 83 tests pass. The remaining profile is spread over the game's
generated code and the native-hook dispatch chain; the largest single entry is
`nativeTrigInstruction` at 4.9%.

### The inlined 0x2d0 inverse everywhere; denormal row-product inputs (2026-11-10)

The 0x2d0 inverse block is inlined 24 times (mod001 `21732c`, mod003
`3802dc`, `3d08f0`, `368a08`, ...):
- `LQC2 vf1..vf4` at offsets 0/16/32/48 of one base register;
- two `NOP`s;
- `VCALLMS 0x2d0`;
- `CFC2.I t1,vi0`;
- at most one plain EE word;
- `SQC2 vf1..vf4` at offsets 0/16/32/48 of a store base.

`nativeInverseIdiom` recognises the block from these words around the PC,
captures the rows at the loads, and stores `program2d0` of them. It replaces
the `3d08f0`-specific code. Test: the 496-matrix inverse check now lays the
real block words down, both with and without the EE word.

**Row product `410df0`** (main, native since earlier) rejected denormal inputs.
mod003 `380300` passes a vector whose `W` lane is an uninitialized stack word
(`0x0000000b`). The VU reads denormal inputs as signed zero, so the site now
flushes them, exactly as its engine-VU0 reference does. Exponent-255 inputs
still reject. New fixture seeds carry denormals in the vector and the matrix.

**Route:** the town close-up dialogue plays on ("What!?" at frame 4800). These
cutscene frames are slower than the field: 4800 frames take about 5.5 minutes,
while the first 2200 still take 26 s.

### 3cfde0's second path: 0x720 rows and the 0x2d0 inverse (2026-11-10)

`3d077c..3d0908` computes three quaternion matrices with program `0x720` (the
existing `math::quaternionMatrix`, as at `39f31c`/`396c24`), to SP+240, SP+200
and SP+200. It calls `217550` (scalar), then runs program `0x2d0` on SP+240.
The code reuses `v0` as both the load and the store base, so the native site
captures each input at its load PC.

**Program `0x2d0`** is an in-place 4x4 Gauss-Jordan inverse, without row
swaps. Before each step the pivot is clamped away from zero by the sign of a
CLIP test against |0|:
- negative: `min(p, c.x)`;
- otherwise: `max(p, c.y)`.

Here `c` is VU0 data qword 0, `(-1e-5, 1e-5, 0, 0)`, loaded by mode 0's
UNPACK. Two `vf30.w` uses are deliberate (`0 + Q`, and `0 - x` on the w lane).
The fourth step's negative clamp uses `vf29.x` (the negated original M[1][0])
where `c.x` would be expected, and the port keeps it.

**Test:**
- 512 rotations match the engine oracle.
- 496 random well-conditioned matrices invert to within 1.8e-7 of the
  identity (checked as `out*m`), against doubles.
- Zero-pivot cases stay finite.

**Also: text class `15a2f0`.** This mod001 reveal-text class sits between
`165ae0` and `15a450`, with the same emitter, item, draw and reveal methods.
It is admitted, and so is its destructor chain (`3b1870` -> `2eeb00` ->
`2f0de0`).

**Route:** the town close-up dialogue ("(That's why we're here. To go to
Dipan.)") renders cleanly. The run reaches serial 3126 and stops at mod003
`3802c4` (entry `3802c0`).

### RAM bone palette 2370a0: operand order of program 0x898 (2026-11-10)

`2370a0`, the RAM-palette twin of `237320` used by most skinned characters,
runs the same program `0x898`, with vf9-12 = bone rows, vf13-16 = local
(bind) rows and vf28-31 = base rows (SP+60). The listing computes:
- `M_k = sum_j local_j * bone_k[j]`;
- `N_k = sum_j M_j * base_k[j]` (k < 3), with `M_3 = N_3 = bone_3`;
- then the full transpose.

The native port and its bones-test oracle both had the bone and base roles
swapped. The transpose was right. Small, mostly rigid poses hid the error: the
harbour looked fine. The town close-up of Alicia showed it, with adjacent bind
vertices 2 units apart landing about 70 apart.

A temporary per-mesh edge-stretch diagnostic found the stretched triangles in
two-bone and rigid meshes with sane weights, which pointed at the palette.
With the listing's order, the close-up renders cleanly and the harbour is
unchanged. The `237320` port already used the listing's order, through its own
code: the same program now gives the same formula in both ports.

### Town message text: text class 165ae0 and layer 15fe10 (2026-11-09)

**Text class `165ae0` (mod003)** derives from `15a450`. Shared with the base:
- the emitter `2e74f0`;
- the item callbacks `+2c 2e7e90` and `+30 2e76a0`, already checked per item;
- placement, and draw `+10 2f32d0`.

Its own `+1c`/`+20` (`2ed050`/`2ecfa0`) only decide when to rebuild the
0x30-byte item array at `+70..+74` (a reveal state machine), then hand it to
the same emitter and the same icon capture `2efe40`. Native text and button
capture now admit both classes.

**UI layer `15fe10`/`15fe2c`/`15fea8` (mod003)** builds through thunks to the
base methods, both checked by their instruction words:
- object `+18` is `3b3150`, `j 2ec9c0`, `a0 -= 20`;
- job `+c` is `3b31c0`, `j 2ec9a0`, `a0 -= b0`.

Its completion (job `+10`, `447680`) calls the base `2eca00` and then runs its
own flags as ordinary game code. It is admitted next to the base, story and
field layers.

**Route:** the subtitle "Is this the harbor of Solde?" renders over the
close-up. The run reaches serial 2601 and stops at mod003 `3d077c` (entry
`3d075c`).

**Fixed (2026-11-10):** in that close-up, Alicia's face and hair showed long
spikes. Skipping the morph element left them unchanged; the RAM palette was
the cause (see the next section).

### More inlined VU0 idioms; the mode-3 fourth light (2026-11-09)

**Idioms.** `nativeMacroIdiom` recognises four more inlined macro blocks by
their exact COP2 words:

| Idiom | Result |
|---|---|
| negate | `{-x, -y, -z, w}` |
| offset dot | `{(px+py)+1*pz, py, pz, pw}` with `p = c*(b - a)` |
| squared difference | `(b - a)^2` per lane |
| normalize | `xyz * rsqrt((x^2+y^2)+1*z^2)`, `w` kept |

- Plain non-branch EE instructions may sit between the COP2 words. They may
  rewrite a load's base register before the store, as in `20e5b8`, so each
  load captures its quadword at its own PC and the store applies the fixed
  formula. A store reached without its loads rejects.
- `20e5b8` (16 blocks) and `258230` pass.
- Test: 384 synthetic blocks, including a base register reused before the
  store, match the ps2f oracle.

**Mode-3 fourth light.** The VU1 mesh program set is chosen per object by
builder `23a950`, via selector `29e2a0` (`manager+5`, table `0x314138` entry
`index + 2`). The fourth light's treatment depends only on the global light
byte `+517`:
- With `+517` set (sets `b..d`, `11..13`), the fourth light is weighted by
  header 12.x, not clamped, and has no specular.
- Without it (sets `0..2`, `e..10`), it is lit like the other three.

The six program copies of each kind confirm the split: `MULy vf16` with dest
`xyz` or `xyzw`. The builder never runs natively (`239ff0` retires the job),
so the native site in setup `23c0d0` records `global+517` per model, and the
renderer uses it. The specular sums follow `vp2s_vu1_hle`'s order. There is
no unit oracle; the case is a renderer path.

**Route:** the run reaches serial 2487. It stops at an unported UI text class,
`165ae0` (`2e74f0`).

### Morph element 218600 in the native streamer (2026-11-09)

Animated models with attribute set `0x143` carry elements of class `1536a0`.
Their `+14` (`21b440`) returns `143` and `+18` (`1f9ab0`) returns 0, so the
loader sends no element data. Their `+10` is `218600`.

**The element and its table.** `218600` reads its own RAM table at the `e+38`
cursor:
- `+0` count, `+8` size (the cursor advance), `+c` packed-vector bytes.
- From `+10`, 32-byte entries: position delta and normal delta, with the
  vertex index in the second qword's `.w`.
- The weights are `e+40` (`.x` for positions and normals, `.y` for packed
  vectors).

**Program `0x7d8`** is pipelined: each call blends the current vertex and
outputs the previous one. The EE stores one call late and repeats the last
call to flush. Per entry, the result is:
- `p.xyz = p*1 + dp*w.x`;
- `n.xyz = n'*rsqrt(len2(n'))`, with `n' = n*1 + dn*w.x` and
  `len2 = (1*x^2 + 1*y^2) + 1*z^2`;
- `n.w` = the *next* entry's input normal `.w` (the last entry keeps its own).

**Program `0x848`** handles the first `(+c)/8` packed vectors, with deltas
following the entries: `ftoi12(itof12(v)*1 + itof12(d)*w.y)`, all lanes.

**Not reproduced:**
- The stored position's `.w` is `vf12.w`, a VU register this program never
  writes, so its value is earlier VU history. The port keeps the record's `w`.
- The `rsqrt` at `0x7d8` is read by the `mulq` at `0x840`, exactly its
  13-cycle latency. The port takes the designed reading: each normal is
  normalised by its own length.
- Repeated vertex indices in one table reject: the EE loads entry `j+1`
  before storing `j-1`.

**Streamer changes:**
- Bit 100 (the `+34` stream) is admitted for mode 0, the same s16x4 layout as
  bit 80. Other modes reject.
- The element-list/chain check now applies only to the elements that read the
  loader's per-element data (skeleton, UV scroll).

**Test.** Morph seeds in the animated-model fixture run the original loader.
Their oracle transcribes `0x7d8` and `0x848` pair by pair on a persistent VU
register file, driven in the EE's call order, with stores one late and the
flush. 36 morphed meshes match byte for byte, and the cursor advances alike.

**Route:** the run reaches serial 2412, past the town dialogue scene. The
next site is mod001 `20eaec` (entry `20e5b8`).

### The inlined vector-length idiom (2026-11-09)

The block `LQC2 vf24`, `MUL.xyz`, `ADDw.xyz vf25 = 1`, `ADDAy`, `MADDz`,
`SQRT`, `WAITQ`, `ADDq.x`, `SQC2 vf24` is an inlined `length()`. It appears
about 110 times in mod003 and 4 times in mod001, with various source and
destination registers. Seven of them were native table sites; the town walk
hits new ones one after another (`42c6c8`, then `42c1ac`).

`nativeLengthIdiom` handles every copy:
- It recognises the block by its nine exact words in the loaded code around
  the PC.
- It takes the source and destination from the LQC2/SQC2 encodings (base
  register + offset).
- It publishes `{|xyz|, y*y, z*z, w}` with the same arithmetic as the table
  sites. The table sites still come first.
- Any other word sequence is unrecognised and rejects as before.

`42c6c8` (in `42c5a0`, guarded) is also a table site, with an entry in the
field-distance fixture.

**Tests:**
- 491 synthetic blocks (random registers and offsets) match the ps2f VU0
  oracle, and a changed word is not recognised.
- The fixture runs `42c6c8` against the reference.

**Route:** the run reaches serial 2306. It stops at `219210`: an animated
model with attribute set `0x143` (it includes the `M+34` mode stream, bit 100)
and nine elements of a new class `1536a0`, whose `+10` is `218600`.

### Town street: facing rotation 396c00 and more packed keys (2026-11-09)

- **mod003 `396c00`** stores its quaternion argument at `s0+250` and runs
  program `0x720`, the same quaternion-to-matrix program as `38011c`/`39f31c`.
  The three rows go to SP+40, and the scalar code passes them to the native
  `410df0`. The native site uses `math::quaternionMatrix`. Guard
  `396c00..396d40`.
  - Test: 256 cases match the engine VU0 oracle used for the object-rotation
    reference, with read-only rejections.
- **mod001 `2a44e0`** has three more single packed-key blocks: `2a45d8`,
  `2a46d8` and `2a4798`. They are word-for-word the `2a415c` block, with
  destinations SP+80/70/60. A scan finds one more instance outside guarded
  code (`1faa4c`), which is not reached yet.
  - Test: the existing packed-key fixture now runs 9 blocks.
- **Route:** the run reaches serial 2231. The next site is mod003 `42c6c8`
  (entry `42c684`).

### Native model point and spot lights (2026-11-09)

With lighting table A (`object+31c`), table B (`+314`, point lights) and C
(`+318`, 1 or 2 spot lights) now add to each vertex's factor in the native
model renderer, after the mode's factor. The formulas follow the old port's
`vp2s_vu1_hle` (`runObjectSetup`, `addPointLights`, `addSpotLight`), which was
checked against recorded VU1 runs. They work in object space:
- **Light rows:** positions `mem[20..22]` and `mem[28..29]` go through O's rigid
  inverse, and spot directions `mem[30..31]` through `Rn^T`. The rows are read
  at `object+230+16n`, the same rows as the directional lights.
- **B:** `colour * max(0, n . d * s / |d|^2)`, squared header 9.w times
  (`block+3c`).
- **C:** the cone `clamp((cos^2 - c.x) * c.y, 0, 1)` when `cos > 0`, and a
  strength of `c.z / |d|`. Mode 3 adds the half-vector specular, weighted by
  header 11.y/.z (`block+54/58`).

Mode 2, B in mode 3, and C with power 0 in mode 3 reject. There is no unit
oracle; the evidence is visual (the town street after the harbour renders
plausibly). A PCSX2 comparison of the lit colours is still open.

**Route:** the harbour, the banner scene (skinned cloth now matches PCSX2's
shape) and the town street play through. The run now stops at serial 2129 at
`396c24` (entry `396c00`, mod003), an unported native algorithm.

### Streamed skinned models through the native 219210 (2026-11-09)

The loader `219620` streams one object's attributes through the scratchpad
for each mesh `M`, with packet record `P`, when `o+58` carries the bit:

| Bit | Attribute | Source | Size |
|---|---|---|---|
| 1 | positions | `u16 M+18` | N qwords |
| 2 | normals | `u16 M+1a` | N qwords |
| 8 | UVs | `u16 M+1c` | ceil(N/4) qwords |
| 4 | second word set | `M+1e` | ceil(N/4) qwords |
| 10 | data | `M+20` | `s16 M+22` / 16 qwords |
| 80 | packed s16x4 vectors | `M+34 & 3fff` (mode bits 14-15 = 0) | ceil(N/2) qwords |
| 100 | the other `M+34` modes | | 8/18/32/24 bytes per vertex |

- N is `s16 M+16`. Every returned attribute goes back to the same offset in
  `P`. Bit 20 sends each element's data: element `+14` flags, with `+18`
  giving the data pointer and size.
- `o+58` is the OR of the element flags. The skeleton interface (vtable
  `154690`) gives `e3`; bit 40 moves no data. Its `+18` (`2372f0`) is a
  cursor at `e+48`, which `237320` resets to `e+44`. Each included mesh
  advances it by the table's leading halfword.
- The chunk loop calls element `+10` (for the skeleton, `218220` with
  `desc = *(o+70) + 0x5c*j` and the element's list index), for meshes with
  N != 0, when `e+19` or bit `j` of `*(e+24)` is set.

**Native.** `219210` now admits attribute sets within `eb` and skeleton
elements next to the UV-scroll ones:
1. It copies N positions, normals and packed vectors from `M`.
2. It skins them with the same core as `218220`. The table is the cursor walk
   from `e+44`, over included meshes in order.
3. It writes them to `P` at the same offsets.

The element list must match the object's chain (`+d` or `+18` set), because
the loader numbers element data by that chain and `218220` indexes it by the
list. Bits 4, 10 and 100 still reject. The skin palette is now kept per
runtime.

**Test.** The animated-UV fixture also builds skinned models (attribute set
`eb`, rigid and weighted tables, with and without packed vectors), runs the
original loader with the skeleton's own `236ba0`/`2372f0`, and calls
`218220` on the scratchpad copy that the description produces. 96 models,
48 of them skinned meshes, match the native packets byte for byte.

**Next boundary:** native model lights. The light tables B/C (point/spot)
reject at `239ff0`.

### VU0 skin palette and software skinning 218220 (2026-11-09)

The route stopped at `237320`'s VIF0 kick (device write `10008020`). The old
note said the palette's readers were "VU0 programs from 0xe70"; that was
wrong. Mode 0's code ends at `0xe28`, and no MPG or CALLMS reaches `0xe70`.
The real readers are the **mode-1** programs, called per vertex by
`218220`, which is skeleton vtable `0x15466c` slot `+34` (slot `+40` is
`237320`):

| Path | 1 bone | 2 bones | 3 bones | 4 bones |
|---|---|---|---|---|
| positions + normals | `0x0` | `0x58` | `0x108` | `0x200` |
| + packed s16x4 vector (`236bc0`) | `0x340` | `0x3b8` | `0x4b0` | `0x610` |

`2370a0` is the RAM-palette twin that the native models already read
(skeleton `+4c`). `237320` is used for models whose vertices are skinned on
the CPU side.

**Records.** `218220(a1 = desc, a2 = element index)`:
- desc `+0`: count. At least one vertex is processed, because of the
  pipelined loop.
- desc `+4`/`+8`: positions/normals, 16 bytes each, rewritten in place.
- desc `+14`: packed vectors, 8 bytes each (0 = none).
- desc `+1c+4i`: table, with `+6` rigid flag, `+8`/`+c` offsets of the bone
  bytes and the weights, and `+10` per-vertex extra-bone counts.

The first bone byte is the VU0 qword address `16+4j`. Extra bones are signed
indices `j`, giving `4j+16`. Rigid tables use one bone and no weights.

**Program math.** `rot(R,v) = ((R0*v.x + R1*v.y) + R2*v.z)` and
`aff = rot + R3*1`, on all lanes. Weighted sums are one left-to-right ACC
chain, and `T = itof12(packed)`. The listings carry quirks; the raw encodings
confirm them, so the PS2 computes them too:
- **`0x3b8` and `0x4b0`:** the normal's second term is the blended T (`vf29`
  reused).
- **`0x4b0`:** weight 1 is B0.x, because `lq vf19` overwrites the weight. The
  normal's third term is `rot(C, rot(B,T))`.
- **`0x610`:** the normal's fourth term is `rot(D, aff(C,P))` (`vf24` reused).
- **All `0x340`-family programs:** the packed output is
  `ftoi12(blend of rot(R,T)).xyz | T.w`, with each word's low halfword.

**Native.**
- The palette is captured at the CHCR write `2375a4`; the busy byte, QWC,
  MADR and D_STAT writes are retired. No transfer is started, so no
  completion is fabricated.
- `218220` runs natively at `21822c`, and a patched branch at `218230` jumps
  to its epilogue. It requires VU0 mode 1 (manager `*(35ddb8)+51`) and an
  uploaded palette. Bones outside the palette reject before any write.
- New guards: `218220..218600` and `236bc0..2370a0`.

**Test.** The oracle `tests/bozo_skin_oracle.inc` is generated by a
sequential symbolic evaluation of the eight listings, lane by lane, and
reports no stale register reads. 1888 vertices across all programs, rigid and
weighted, packed and plain, match bit for bit. 160 out-of-palette cases
reject.

**Next boundary.** The route now stops at `219210`. The animated model has
attribute set `o+58 = 0xeb`, so positions, normals and more are streamed
through the scratchpad, not only UVs. Its elements are the skeleton
interface (vtable `154690`, whose `+10` is `218220`) and a UV-scroll element.
The native `219210` rewrite has to cover the loader `219620` for those
attributes, then call this skinning per mesh with the loader's 0x5c-byte
records (`*(o+70) + 0x5c*mesh`).

### Harbour post effects A and B: the PS2 pass sequence (2026-11-09)

From the harbour GS dump (frame 0, primitives 13841-14254; FBP n = TBP 32n).
`F` is the frame before the 2x pass.

**Shared setup:**
- 13841: F -> 396 at 512x512.
- 13861: downsample to 256x256.
- 13869: downsample to 445 at 128x89.
- 13870: frame x2 (ALPHA 0x49).
- 13878-14089: DOF (depth -> 398/428 weights, blurs, composites onto 198).

**Effect A (glow, `+dfbc`):**
- 14097: `445 -= 25/255` (ALPHA 0x42, colour = `+dfc9` = 25).
- 14099: copy x1 into 396 at 128x89 (ALPHA 0x08 at vertex 0x40).
- 14100/14101: downsample to 398 (64x44) and 412 (32x22).
- Each level gets a separable blur: base copy, then six lerps `C += (S - C)*a`
  in this order (bilinear, then the same vertically):

  | Offset (px) | -5 | +5 | -3.25 | +3.25 | -1.375 | +1.375 |
  |---|---|---|---|---|---|---|
  | a (/128) | 4 | 4 | 34 | 27 | 54 | 38 |

- 14182-14186: `428 = sum over levels of level * 76/128`. 76 is byte `+130e2`
  (0x4c), and level 0 is written with ALPHA 0x88, the others with 0x48.

**Effect B (glare, `+130e0`):**
- 14188: `445 -= 77/255`, so 102 in total (`+130e1` = 102, minus A's 25).
- Then four times:
  1. Clear 396 (197x184).
  2. Draw 445 rotated into 396 at `2*38/128` (ALPHA 0x08, vertex 0x26).
  3. Smear along 396's y axis: `+= 0.961*I(y-0.875)` (bilinear), then
     `+= 0.219*I(y-2.5)` (nearest).
  4. Rotate back into 428 additively at 152/128 (vertex alpha 0x98).
- The four rotations put 445's u axis at about 74, 166, 254 and 346 degrees,
  scaled about 1.2.

**Final:** 14254 adds 428 (scaled up from 128x89) to the doubled frame, x1.

**Harbour field values:** `+130f0` = 0.5236 (30 deg), `+130f4` = 0.6,
`+130f8` = 16.73, `+130e4` = 2, `+130ec` ~ 0, `+dfa8` = 1.4286, `+dfc0` = 9,
`+131f0`/`+131f4` = 7, `+131f8`/`+131fc` = 128, `+13200` = 89,
`+13204` = 128, `+13208` = 3.6.

**Ported natively (bozo/native_dof.cpp), replacing the old glow and glare.**

Effect A (`2d6ea0` -> `2d4ca0`):
- The threshold, the weight (`+dfc8`, times the DOF gain / 3 when `+dfb4`) and
  the three levels follow the dump above.
- `glowKernel()` replays the Gaussian tap builder `2e6070` in single precision
  and turns its lerp chain into the effective symmetric kernel.
- A radius of 3 or less (`2d5e80`) throws as unported.

Effect B (`2d71e0` -> `2d7a30`), per rotation:
- **Sizes:** work size `S` = table `0x314720[+130e4]`, and rows
  `s3 = clamp(int(6 * +ac / +130f8), 16, S)`. On the harbour these give
  S = 196 and s3 = 183, so the work image is 197x184.
- **Angles:** mode `+130e8` 0 gives four rotations at
  `+130f0 + pi*(1/4 + k/2) + +130ec`. Mode 1 gives six at
  `+130f0 + pi*(1/4 + k/3) + +130ec`. Mode 2 gives two at
  `pi*(1/2 + k) + +130ec`.
- **Geometry:**
  - The 445 rectangle is scaled by `S / |(w/2, h/2)|`, integer halves, and
    centred in the S square.
  - It is rotated about its centre (`217c60`), then rows are scaled by `s3/S`.
  - Corners are truncated to integers; these are the rotate-in xy and the
    rotate-back uv. On the harbour they match the dump exactly.
- **Rotate-in gain:** `2 * min(255, int(64 * +130f4)) / 128` (ALPHA 0x08).
  Above 4 the game adds further passes, which throw as unported.
- **Smear:** a geometric 0.6^k streak along the work rows, made of two
  passes. Each pass reads the image before the pass.
  - Pass 0 is bilinear at +1.375 rows, weight `int(128 * 0.96 + 0.5) = 0x7b`.
    Under the GS sampling rules that is 0.6 at row 1 and 0.36 at row 2.
  - Pass 1 is nearest at +3 rows, weight `int(128 * 0.216 + 0.5) = 0x1c`.
- **Rotate-back:** additive into 428 at alpha `+130e2`, times the DOF gain
  when `+dfb4` (0x98 on the harbour).

Order and thresholds: `2da124` subtracts the two thresholds in increasing
order, so each effect sees F less its own count. B before A (`+130e1 < +dfc9`)
would let A's level-0 write (ALPHA 0x88) replace B in 428. That order has not
been observed and throws as unported.

**Result** (frame 2200, native/PCSX2 luma on an 8x8 grid):
- Sea cells right of the pier: about 0.92 -> 0.97-1.10.
- Sky: 1.00-1.07.
- Dark stone on the left: still 1.17-1.34. That is not B; it fits the
  unmodelled GS 8-bit truncation and the DOF.
- Sparkle positions differ because the sea highlights under them differ
  between the two frames.

### Harbour post effects: the glow is 2d6ea0/2d71e0, not FUN_002CC570 (2026-11-09)

The previous commit gated the native glow on `post+eee4`. That commit has been
reverted, because the analysis behind it was incomplete.

The post caller `2d9360` runs two effects of its own (`2da110..2da27c`):
- **Effect A**, when `+dfbc` is set: `2d90c0` (count `+dfc9`), then
  **`2d6ea0`**, which calls `2d4ca0`/`2d5e80`.
- **Effect B**, when `+130e0` is set: `2d90c0` (count `+130e1`), then
  **`2d71e0`** -> **`2d7a30`**. That draws rotated passes, using a Z rotation
  from `217c60` (sine/cosine) and `217cd0` (identity).

Their order follows the counts. FUN_002CC570 and `2ccb20` are separate
routines, gated by `+eee4`, which is 0 on the harbour. That is why PCSX2 with
FUN_002CC570 patched out, or with its only call removed, was unchanged. The old
port's "glow" and "cross glare" (e096c07/ae34de7) match effects A and B but
were attributed to FUN_002CC570.

On the harbour both flags are set (`dfbc` 1, `130e0` 1), so both effects run.
In the dump, B is the chain from primitive 14182 on: rotated triangles textured
from FBP 445 into 396, additive triangles into 428 at vertex alpha 0x98, and
428 added to the frame at 14254.

Native drops the post packet at its enqueue (`2d9350`) and draws only its DOF
plus the old fitted glow and glare. Those add +6 to the sea and +24 to the sky,
where PCSX2 is +34/+76 above native without them. Next: derive A and B from
`2d6ea0` and `2d71e0`/`2d7a30` and the dump's passes, and draw them natively.
`tools/pcsx2_vram.py` reads PSMCT32 buffers from a dump's state.

### Harbour sea: PCSX2 GS dump analysis (2026-11-09)

A PCSX2 GS dump (Shift+F8) of the matching harbour frame was taken with the
route's pad timeline replayed in real time. It is read with
`tools/pcsx2_gsdump.py`, which handles the header, state, packets and GIF tags
and collects primitives with their GS state. Frame 0 has 13834 primitives; the
frame target is FBP 198, 512 wide.

What the dump establishes:
- **Sea layers**, in draw order:
  - Base: TBP 13696, opaque, vertex colour about 5,9,11, F 135-254.
  - Waves: TBP 14112, additive (ALPHA 0x48), alpha 72.
  - Horizon band: TBP 14016, additive.
  - TBP 13984: additive, alpha 76.
  - TBP 14176: additive, alpha 89, unfogged.

  They map to native 11c9050, 11d7180 and 132ba10/1335cb0. Their blend
  factors match.
- **Fog matches native exactly:** FOGCOL 0x4c4c46, and per-layer F ranges equal
  to the native per-vertex values (base 136-255, alpha-76 layer 171-255, alpha-89
  layer unfogged).
- **Brightness:** 8 sprites at ALPHA 0x49 (Cd*As + Cd, As = 128) double the
  frame. That is the native brightness pass (gain 2, high 1, low 0).
- **After the doubling:** two DOF composites, then a final additive glow
  (TBP 13696, FBP 428 buffer).
- **Native DOF composite:** disabling it changes no measured zone.

Ruled out as causes of the remaining sea, sky and haze gap (0.75-0.80): fog
amount, fog colour, layer blend factors, brightness doubling, the DOF
composite, and the alpha-89 layer's vertex colours. That layer's colours are
deterministic per frame and non-zero at frame 2200; an earlier zero reading
came from a different frame index.

Open: the glow and the sun-glare contributions. Separating them needs a
rasterization of the dump's post passes (FBP 396/412/428/436/445 chain).

### Native model fog from the live GIF tag (2026-11-09)

The dark sea was missing GS fog. The game sets PRIM.FGE in each mesh's GIF tag
in EE RAM: row 13 of the block, with `+70` EOP|nloop 0x8000, PRIM at `+74`
bits 15 and up, and `+78` REGS 0x412. The converted disc material has the bit
clear. The old port found this in 6b2e89b; the native renderer still read the
pack. It now takes FGE from that tag when the tag is present, and otherwise
falls back to the pack. On the harbour frame, 440 of 446 batches are fogged.

Against PCSX2 (luma, native/PCSX2):

| Zone | Before | After |
|---|---|---|
| Sea | 0.31 | 0.75 |
| Far ships / haze | 0.75 | 0.80 |
| Sky | 0.81 | 0.78 |
| Buildings | 1.06 | 1.06 |
| Dock | 0.98 | 1.02 |

The models suite pins the live tag with FGE, the tag without FGE, and the
fallback for a different tag.

Still darker than PCSX2: sea, sky and haze, about 0.75-0.80. The native glow
runs on this frame (enabled, strength 1), and PCSX2 shows a strong sun glare on
the water. The next step is a PCSX2 GS dump of this frame to decompose the
sea's layers before changing anything.

### Logun harbour vs PCSX2 (2026-11-09)

To get a reference, PCSX2 replayed the route's pad script in real time (frame =
1/59.94 s, +250 frames for its slower boot), with F8 snapshots every 30 frames.
It shows the same harbour pan. Box averages, native frame 2200 against PCSX2
snapshots 13/15/17 (320x240 grid), as luma ratios native/PCSX2:

| Zone | Ratio |
|---|---|
| Buildings (left) | 1.06 |
| Dock path | 0.97-0.98 |
| Sky | 0.81 |
| Far ships / haze | 0.75 |
| Sea | **0.31** |

Near geometry matches. The sea is much too dark: PCSX2 shows a bright, hazy
teal surface, while native shows dark navy with sparkles. Distant haze and the
sky are also too dark. These are the first visual items for the native renderer
on this screen.

### mod001 237320 bone palette (2026-11-09)

`237320` builds one palette entry per bone with VU0 program 0x898. The inputs
are bone j's rows `*(s2+4j)+90`, its inverse bind `*(s4+40)+64j`, and the
object rows at SP+60 (from `216e40`). The program:
- computes `M_k = IB . B_k` for k < 3 and sets `M_3 = B_3`;
- computes `N_k = M . O_k` for k < 3 and sets `N_3 = M_3`;
- then branches to the transpose at `0x1f0` (the `B` at `0x948` targets
  `pc + 8 + imm*8`), so the palette is the full transpose of N.

**Correction (2026-11-09):** this section first said `B 0x1f8`, which skips
the `0x1f0` pair and leaves `P0.y = M0.y` and `P2.z = M2.z` stale. The port and
its test oracle shared that misreading. It showed up as a collapsed skinned
banner in the town (rigid cloth, one bone per vertex), which hangs correctly
once the transpose is complete.

The loop is software-pipelined: the next bone's input loads overlap the
program run, and the interlocked CFC2 precedes the stores. Each entry is
therefore computed from its own bone's records, at the store, into the
scratchpad palette `s1 = 70000010 + 64j`. The test runs the 0x898/0x1f0
listing instruction by instruction on a VF register file: 766 entries match.
Guard `237320..2375c8`.

**Next boundary:** the function then writes a VIF UNPACK tag (V4-32, `4n`
qwords to VU0 data qword 16) in front of the palette and starts DMA channel 0
(VIF0, device write `10008020`). The readers are VU0 programs from 0xe70 on,
which load four-row matrices at `vi + 16` and look like VU0 skinning; later
VIF0 jobs start them. The native port has to replace that upload and its
consumers together, with no VIF/DMA emulation.

### Quaternion leaf 2156d0; the route reaches Logun (2026-11-09)

`2156d0` normalizes `*a0` in place through program 0x670. The sum is
`((x^2+y^2)+1*z^2)+1*w^2`, followed by RSQRT, and all four lanes are
multiplied by Q. The SQC2 sits in the JR delay slot, and the CFC2 reads VI0.
The port uses `ps2f`. 512 stepped cases match a transcription of the listing.
Guard `2156d0..2156e8`.

Audit item: `2156b0` calls the same program through
`math::normalizeQuaternion`, one of the older truncating helpers. Its suite pins
truncation, so it is unchanged here.

**Route:** with this site, the protected Logun field-only route
(`logun-field-only.txt`, seed 1) runs all 2200 frames with no boundary (exit 0).
The native capture of frame 2200 (`--capture`, 512x512 native target) shows
Logun's harbour: buildings, ships, dock and townspeople. Not yet checked: a
visual comparison against PCSX2, playable control, and sound on that screen.

### mod001 220d20 visibility loop (2026-11-09)

For each object, `220d20` fetches the bounding sphere (virtual `+5c`, v0) and
runs VU0 program 0xb60. It then reads VI2 with CFC2 and keeps or clears flag
`0x10` at `+6a`.

0xb60 tests the sphere against the six planes that 207cc0 last wrote to VU0
data qwords 8..19: points at camera `+460`, normals at camera `+500`.
FSAND sets VI2 = status & 0x80, the sticky-sign bit. Flag writes land 4 cycles
after issue, in issue order (the PS2Recomp VU interpreter's model):
- The FSSET at pair c50 clears the sticky bits after every earlier write has landed.
- The two ADDW.xyz (`d+r`) at c58 and c60 land before the FSAND at c80.
- The SUBW.yz at c68 doesn't land in time: it issues 3 cycles before, and no
  stall comes in between.

So VI2 = 0x80 exactly when a sign bit is set among `d_i + r`. `d_i` is the
program's lane sum of `(s - P_i) * N_i`: rows 0 and 3 add `(x+y)+z`, rows 1
and 4 `(y+x)+z`, rows 2 and 5 `(z+y)+x`.

The loop keeps the last published camera in `s0 ? s1 : s2`. The camera matrix
loads (program 0x1f0 into vf1..4, `+3f0` into vf24..27) feed only 0xb60's
projected outputs (vf6/vf8/vf9), which nothing reads. They are no-op native
sites. The test computes VI2 from a transcription of the 0xb60 listing (in
`ps2f`) in 512 stepped cases, including the stale-cache pattern, and checks
that the load sites change no RAM, CPU state or MXCSR. Guard `220d20..221030`.
The route then reaches mod001 `2156d0`.

### mod003 42d280 stack length (2026-11-09)

`42d280`'s only VU0 block is the recurring stack-length pattern:
`(sqrt((x^2+y^2)+1*z^2), y^2, z^2, raw W)` of SP+100 to SP+70. Every lane is
defined. A table of such sites (`rootLengthSites`) now ports it in `ps2f`.
Guard `42d280..42d670`.

The table now names a base register for each side. Its second entry is mod003
`3cfde0`'s `3d0514`, which takes the length of `s4+20` into SP+a0. Guard
`3cfde0..3d0b88`; 512 fixture cases cover both sites.

`3cfde0` has a second path at `3d077c..3d0908` (ported 2026-11-10, see the
section "3cfde0's second path"). The VCALLMS there are `0x720`, not `0x728`:
entry `0x720` first sets VF16 = VF0, so every lane of the rows is defined.

### main 10da70 camera target (2026-11-09)

Two self-contained VU0 blocks, ported natively with `ps2f`:
- **10dc44:** the target point `*s0` through the rows `*(s1+1390)+190`, with
  VF0.w (1) as the weight rather than the point's own W, to SP+80.
- **10dc84:** after EE code adjusts Z, `((x^2+y^2)+1*z^2, y^2, z^2, raw W)` of
  SP+80 to SP+50.

Main guard `10da70..10e030`. The math suite steps the native site through its
COP2 words against a `ps2f` oracle in 512 cases, checking that no other RAM,
CPU state or MXCSR changes. The route then reaches mod003 `42d390`.

### mod001 248e40 world position (2026-11-09)

`248e40` runs three resident mode-0 common-math programs through VCALLMS and
reads VI0 with an interlocking CFC2. All lanes come from the object's records:
- **0x728:** quaternion `+30` to rows R0..R2, with the W column `t = +20` and
  R3 = (0,0,0,1). The scale `+40` gets W = 1.
- **0xae8:** composes the parent rows `*(+208)+d0` (when set) with R, then
  applies the scale.
- **0x830:** when `+20c & 1c0` is clear, normalizes each lane over the three
  rows with RSQRT, then the scale is applied again.

The `+110` rows times those rows give SP+0..20, and SP+30 = `+140`. EE code
copies the W lanes to a1. The port computes everything at the first store of
either path in `ps2f`, in the listings' order. Like the earlier common-math
sites, it assumes the default mode-0 program is resident (mode 1 is only
selected around the `2188d0` UV update).

Guard `248e40..248fc0`. 768 cases match the oracle: unparented, normalized and
unnormalized. The route then reaches main `10dc44`.

### mod003 3ef010 segment approach (2026-11-09)

Five VU0 blocks, ported natively with `ps2f` arithmetic:
- **A:** `|SP+90|`, using VU SQRT, goes to SP+40 together with the squared lanes
  and the raw W.
- **B:** the clamp to distance 300 along `*a3`.
- **C:** projects `*a3` onto the segment `s0+280` to `s0+290` (`t` by VU DIV)
  and stores the foot, the direction and the two offsets to SP+80..50. It writes
  XYZ only: the W lanes there are inherited VU state. EE code sets SP+80's W to 1
  before the `+20` virtual call, the only reader; the other W lanes are dead locals.
- **D and E:** two dots to SP+30 and SP+20, keeping SP+70's raw Y/Z/W.

Guard `3ef010..3ef230`. 1280 field-distance fixture cases, including degenerate
segments, match the oracle. The route then reaches mod001 `248e64`.

### Native model light table A (2026-11-09)

The light-table word `mem[14]` is `object+310`: x plain, y table B (point
lights), z table C (spot lights), w table A. The row layout confirms this: rows
start at `object+230`, so row 13, the object colour, is at `+300`.

In the decoded microprogram (`port/vp2s_vu1_hle.cpp`, `runLighting`), table A
leaves the factor of modes 1 and 3 unchanged. It keeps mode 0's object colour,
and it gates tables B and C, which add point and spot lights afterwards.

The native specular path (mode 3) rejected every object with table A. It now
renders table A when B and C are clear, which is the route's case: object
`132cef0`, B 0, C 0. Tables B and C were silently ignored in every mode. They
now reject explicitly, because they are not ported. The models suite pins
table-A neutrality and both rejections. The route then reaches mod003 `3ef07c`.

### Range test 1fbad0 and matrix build 2178c0 (2026-11-09)

mod001 `1fbad0` (a0 = object, a1 = point, called from mod003 `4466c0`):
- The point, using its own W, goes through the rows a0+220 to SP+30.
- EE code copies that to SP+20 with Y cleared. Its squared length
  `((x²+y²)+1·z², y², z², raw W)` goes to SP+10.
- The same length of SP+30 goes to SP+0.

Every stored lane comes from explicit inputs. `2178c0` composes the rows that
EE code builds at SP+40 (from f12..f16) with the `216e40` result at SP+80:
row k = `((B0·a.x + B1·a.y) + B2·a.z) + B3·a.w`, written to s0. Guards
`1fbad0..1fbc80` and `2178b0..2179e0`. The bounded math-fixture cases match the
engine `ps2f` oracle: 1024 for the range test and 512 for the matrix build.

`29f5e0` (called from `23e1a4`) walks a node list. For each node it puts the
query point (copied to SP+30 with W set to 1) through `*(node+230)+190`, and the
four lanes go to SP+20; the box test itself is scalar EE code. Guard
`29f5e0..29f760`; 512 cases match the oracle.

The query point is the object's `+7f0` sphere cache. The getter (virtual `+5c`,
`239ce0`) returns before writing that cache while the model at `+7bc` is still
null. `23c888` assigns the model in the same frame, before `23e0d0` runs. So on
an object's first frame the point is whatever the allocation held. The route
showed `(bfa12848, e3b96faf, b5bac313)`, with a Y of about -6.8e21.

The VU computes with any bit pattern. It has no Inf/NaN, exponent 255 is an
ordinary number, and overflow saturates to ±max. Host floats cannot hold those
values. So the sites that read this cache (`29f5e0`, `214590`, `20d9d0`)
compute with the engine's PS2 float definitions (`bozo::ps2f`, as the chapter
bar already does). These are pure functions with no MXCSR or VU state, and
nothing is rejected. The tests include the route's pattern; in `20d9d0` it
saturates.

`214590` computes the plane distance `((m.x+m.y)+1·m.z)`, with
`m = (a0 - a2) * a1`, and stores it to SP+0 followed by the point's raw Y/Z/W.
`20d9d0` passes it the same `+7f0` cache, so it uses the same `ps2f` arithmetic.
Guard `214590..2145c8`.

`20d9d0` has three VU blocks:
- `(node+240 - cache)²` on all lanes, stored to SP+d0.
- The same, stored to SP+c0.
- Row k of `s5+240` scaled by lane k of `self+7e0`, in place.

Guard `20d9d0..20e508`.

Its caller, `23e0d0`, has two blocks:
- It composes the hit node's rows `s0+270` with `s3+90` into SP+e0.
- After `216e40`, it multiplies the swapped-in SP+e0 rows by the point SP+d0
  into `s2+2b0`, using the `1fe790` row-sum orders.

Guard `23e0d0..23e498`; 1024 cases match the oracle.

### Capsule pair 1fc300, third response caller, plane contact 1fbd60 (2026-11-09)

The 1fd110 owner reaches 1fc300 (`a0`=A, `a1`=B, `a2`=weights, `a3`=separation)
through virtual call +94. That call is at 1fdc24 and is its only call site. The
only path to it passes 1fda1c (flag 2 clear), and nothing on that path writes
VF24..27 or the matrix memory. So the inherited VF24..27 are the object matrix
`*(s2+4)+190`. Natively, the caller's s2 is read from 1fc300's save slot at
SP+20, and the site requires ra 1fdc2c. The two blocks:
- **Placement:** `P = M*(A+250)`, each lane scaled by `(rA+rB)/(rA + w_i*rB)`
  (VU DIV per lane; a zero denominator rejects). P goes to SP+60, and
  `D = rows*(A+260)` to SP+70.
- **Separation:** `delta = (B+230 + B+240*tB) - P - D*tA`, normalized with RSQRT.
  XYZ goes to a3. a3's W lane was inherited VU state; its only reader, the
  1fdc48 rotation, ignores input W.

The 1fc030 position response now also admits ra 1fdc84. That caller passes the
same a0/a1/a2/f12/f13 contract as the admitted 1fe024 caller. The bones test
exercises all three return addresses.

1fbd60 (virtual +8c, called from 1fe208) has only explicit inputs:
- The signed distance `((m.x+m.y)+1*m.z) - r`, with `m = (p - a0+230) * a0+220`,
  goes to SP+10. Only X is read back; the rest of that local register is dead.
- The projection `(p+0) - n*d` goes to a2, with the point's raw W.
- The point, using its own W, goes through the rows a0+190 to SP+0. That is the shared fragment
  `1fbdcc`, already native and qualified in the bones suite.

Guards `1fc300..1fc4b0`, `1fbd60..1fbe60`. The bounded math-fixture cases match the
engine `ps2f` oracle: 1024 for the capsule and 1024 for the plane.

### 1fd110 chain constraint blocks and bone aim (2026-11-09)

mod001 `1fd110` (chain owner s2, part s1, owner object `*(s2+4)`) has eight
VU0 blocks, now native. VU registers that cross EE code between blocks are reread
from the records the earlier block stored bit-exact:
- **Placement `1fda08`:** the part point `*(s1+38)+30` goes through the object
  matrix `+190`, plus the `s1` offset when flag 4 is set. The offset (or VF0) is
  stored to SP+460 and the point to SP+220.
- **Split `1fdacc`:** stores point × `s1+30` to SP+460 and point × f22 to SP+470.
- **Two rotations `1fdb54` and `1fdc48`:** rotate SP+210 in place by the rows at `+150`.
- **Blend `1fdeb0`:** stores origin + dir·a to SP+200 and dir − dir·f22 to SP+1f0;
  the W lanes stay raw.
- **Bone aim `1fe598`:** two points go through the matrix at SP+180 and are
  normalized with RSQRT. Their dot is stored to SP+170 (X only). The rotation
  `(b×a / √(2+2d), √(2+2d)/2)` is stored to SP+160. Its 0.5 comes from VF29,
  which `1fe400` loads from `lui 0x3f00`; the native site rejects any other value.
- **Product `1fe68c`:** the quaternion product with `s1+30`.
- **Row product `1fe790`:** the SP+120 rows times `s0+30`, in the 246760 row orders.

Each block checks its source and destination pointer registers. Guard
`1fd110..1fe9bc`. 2048 bounded math-fixture cases (128 offset placements) match
the engine `ps2f` oracle, which follows the original ACC/OPMULA order. The route
now stops at `1fc334` (entry `1fc300`, called from `1fdc2c`), whose VF24..27 are
the object matrix `+190` loaded at `1fda1c`.

### 246760 projection blocks; omitted getter 3cceb0 (2026-11-09)

mod001 `246760` has five VU0 blocks: two row.point products of the matrix at
SP+130 (points SP+1b0 / SP+1a0 into SP+190 / SP+180, row sums in the original
orders x `(x+y)+z+w`, y `(y+x)+z+w`, z `(z+y)+x+w`, w `(w+y)+z+x`), each
followed by an in-place divide by its W (`Q = 1/w` on all lanes; zero depth
rejects), and a composition of the rows at SP+e0 with the matrix at s5+90,
written back over it. Guard `246760..246ed8`; 1920 bounded math-fixture cases
match the engine `ps2f` oracle.

A vtable call from mod003 `3cdd74` then reached `3cceb0`, a small leaf getter
the analysis export omitted (it packs record fields and returns); preparation
exposes the fingerprinted span `3cceb0..3cced8`. The route then stops at
mod001 `1fe400` (entry `1fe210`).

### Segment against the hit box; omitted adjustment thunks (2026-11-09)

mod003 `3e6d30` follows a collision-tree hit with mod001 `1f6740`. On a hit,
`1f6f40` returns without restoring VF1..VF5, so `1f6740`'s VU inputs VF1..VF4
are the hit object's matrix (object in global `358cd8`); the caller passes
the query segment from global `358d54`. Native block A stores the segment in
box space (start `R.(P - M*C)` at SP+90, direction `R.D` at SP+80, XYZ only);
the scalar helper `1f6670` clips [tmin, tmax]; block B stores `P + D*t`
entry/exit points to a3. Guards `1f6740..1f6a38`, `1f6670..1f6740`; 1024
bounded math-fixture cases (815 misses, 126 one-point, 83 two-point clips)
match the engine `ps2f` oracle. Leaf inputs now read the scale only where a
test uses it.

The route then jumped through a vtable to `42a940`, the first of four
this-adjustment thunks (`j method; addiu a0,a0,-k`) the analysis export
omitted. Preparation exposes the fingerprinted run `42a940..42a980` as four
explicit entries. The route now stops at mod001 `246944` (entry `24692c`).

### Populated collision-tree queries (2026-11-09)

`1f6f40` (collision-tree query) used to admit only leafless nodes. Its
triangle loop calls two VU0 leaf tests whose inputs are VF1..VF4 (the
current object's matrix, `object+150`) and VF5.x (its scale, `object+204`),
loaded by `1f6f40`, which stores the object to the game global `358cd8` just
before the loop; children recurse into `1f6f40` (return `1f72f4`).

- `1f6e10`: sphere (centre, radius W scaled) against the query segment; the
  frame gets `{S.xyz raw, distance - r^2}`, result `<= 0`. VMAX keeps -0.
- `1f6be0`: separating-axis test of a box (a0 centre, a1 half extents)
  against the query box, in six stages (three face axes, the cross axis
  `extent x t` against three rows). Each store recomputes the stages so far
  and writes only the lanes they defined; the rest is inherited register
  state in a dead frame.

Both read the object from `358cd8` and check their caller and registers.
`1f6f40`'s sites now admit populated nodes and recursive entry. Guards
`1f6be0..1f6e10`, `1f6e10..1f6ea8`. 1536 bounded math-fixture cases (189 box
and 337 sphere hits, four modes) match an independent engine-`ps2f` oracle;
the height test now asserts populated nodes are admitted.

The length table gained an argument-record mode for mod003 `3cdb60`
(`3cdc84`: the record s3 points to, into SP+a0; guard `3cdb60..3ce85c`;
256 more fixture cases). The route then stops at mod001 `1f6770` (entry
`1f6740`).

### Packed unit-quaternion keys (2026-11-09)

mod001 `1f9d40` decompresses two animation keys: the CPU packs three signed
16-bit components into GPR t2; the VU0 block converts them (ITOF15, exact)
and rebuilds `w = sqrt(|1 - x*x - y*y - z*z|)` (MSUB chain, nearest even),
storing `{x, y, z, w}` to SP+10 and SP+0. Native sites take the lanes from
t2 at the store. Source guard `1f9d40..1f9e94`; 1024 bounded math-fixture
cases (extreme, zero and random keys, four modes) match the engine `ps2f`
oracle. The sites are a table; mod001 `2a44e0` adds an interleaved two-key block
(t2 to SP+110, t5 to SP+100; guard `2a44e0..2a4e20`), 1536 fixture cases in
total. mod001 `2a40e0` adds two single keys (SP+30, SP+20) and another
interleaved pair (SP+50, SP+40; guard `2a40e0..2a44dc`): 3072 fixture cases.
The route then stops at the collision-tree owner check `1f6f94` (entry
`1f6f40`).

### Table-driven vector lengths and the 439180 blocks (2026-11-09)

The movement-step length sites became one table of VU0 length blocks
(`{|xyz|, y*y, z*z, w}` from a scalar-built record), each with its checked
source/destination registers. mod003 `439180` adds four blocks (SP+100 to
SP+90 and SP+80; s0+1f0 to SP+70; s0+230 to SP+60) and a dot product of
s0+1f0 and s0+230 into SP+50 (the stored register keeps the first input's
YZW). Source guard `439180..439d88`. The field fixture runs each block as a
bounded span: 1280 cases match the engine `ps2f` oracle in four modes with
aliases, zero and denormal lanes.

The denormal lanes found a real leak: range checks written as
`std::abs(v) > 1e18f` raise the host's denormal-operand flag before any
rounding guard; they are now bit comparisons (`beyondRange`), also in the
overlap/projection/composition/contact input checks and the chapter bar.
The route then stops at mod001 `1f9d74` (entry `1f9d40`).

### Chapter title layer and bar (2026-11-09)

The field's chapter layer (`168970`/`16898c`/`168a08`, mod004) forwards to the
same mod002-resident layer methods as the base layer; only its object `+10`
method adds a resource release after the base one (teardown), unused by the
native draw/completion. It is admitted with the existing child rules.

Its bar element (class `168940`) is drawn from the arithmetic of its packet
builder mod004 `48fa00`, computed with the engine's FPU definitions instead
of building a GS packet: centre/width from the title record (`+40`, `+340`,
`+348`, `+38c`) scaled 512/640, rows `+44`, `+344`, `+34c` scaled
512.96/480, opacity `+e0 * +350 / 128`, a 4x3 Gouraud grid whose end tenths
fade to 0.65 (middle row) and to colour 0 (edge rows), colour `f0f0f0`, depth
`+c4`, additive `Cs*As + Cd` as in the earlier PCSX2-compared port. No
dedicated fixture yet; the visual is not yet compared in Bozo. The route then
stops at mod003 `439258` (entry `439180`).

### Embedded glyph fonts (2026-11-09)

The field's text uses a 16-glyph (32x28) mcps font embedded at `0x1800` in a
model container (`a94ab020` part 0), not a standalone `.mcps` bundle.
`tools/vp2_glyphs.py` now also converts `mcps2lib` fonts embedded at 16-byte
boundaries in other decompressed files, keyed by the pixels' absolute offset
in the part (here `0x1a00`); the runtime admits a non-zero font base only when
it holds the `mcps2lib` header and the pixels sit at base + header `+30`.
Conversion: 241 font origins, 181 unique packs. The rejection message now
reports both origins. No dedicated fixture yet. The route then stops at the
UI layer type `168970` (`2ec9e4`), an unported layer class.

### DOF block constant opacity (2026-11-09)

Field DOF block 4 (`object+f420`) has opacity byte `+1e` = 102. The block
writer (`2cd020`) puts it in the composite sprite's RGBAQ A, so it is a
constant opacity on the textured composite. The native composite now carries
it as vertex alpha; the shader clamps vertex alpha before multiplying by the
clamped weight map, which is the rule the earlier implementation documented
for this term. Opacities 1..128 are admitted; zero, above 1 and `+1f` modes
still reject, and the rejection now reports the values. Visual parity of the
partial-opacity composite is not yet compared with PCSX2. The route then stops
at the glyph font provenance check `2e757c` (entry `2e7520`).

### Native animated packet UVs (2026-11-09)

`2188d0` used to stream each animated model's UVs through the scratchpad
every frame: loader `219620` describes a chained toSPR transfer (per mesh, a
`CNT 1` whose inline quadword is the return destination tag, then `REF n` of
the static UVs), UV-scroll elements (class `1591b0`) rewrite the copied words
in callback `29cfe0` with mode-1 micro program `0xc80`
(`uv = ftoi12(itof12(uv) + scroll)` per 16-bit half), and fromSPR scatters
them back into the model's VU1 packet, right after its `UNPACK V2-16` codes.

The native rewrite at `219210` computes the same packet words from the records
the loader itself reads, never from its transfer description:

- model iterator `*(*(o+54)+644)`: data `+8` (128-aligned unless byte `+1c`),
  mesh count at data `+44`, source mesh records from data `+70`, packet records
  from `*(+14)+60` (or the source list when `+14` is zero), stepped together by
  `s16 +4`;
- mesh `j` is included when bit `j` of `*(o+48)` is set, or all when `o+8d`
  bit 2; it has `N = s16 M+16` UV words at `u16 M+1c`; the destination
  `P+off` receives the source quadwords (`N` rounded up to four words);
- elements from the update's own list (`SP+e0`, count `s5`; class `1591b0`
  only) apply in order when `e+19` is set or bit `j` of `*(e+24)`, each taking
  its next descriptor (cursor from `e+34`, which `29d130` resets every frame;
  size at `+8`, count at `+0`, index bytes at `+10`), scroll at `e+40/44`.

The branch at `219214` is patched to always skip the transfer/poll/callback
section; the DMA-channel interrupt disable/enable around it are idempotent and
the join keeps the original enables, mode-0 reselection and flags. Only UV
attribute sets (`o+58` = `0x08`/`0x28`) are admitted; other animated vertex
attributes, other element classes, zero-count descriptors (whose original
behaviour reads past the descriptor in the scratchpad copy) and mesh lists that
end inside the count reject. Source guards: `2188d0`, `219620`, `29cfe0`,
`29d0d0`, `25cb00`, `25cb30`, `25cc20`, `25cc80`.

Qualification: the math fixture runs the *original* loader (and its cursor and
element methods) on 96 synthetic models (1-4 meshes up to 1000 words, 1-3
elements, masks, the all-meshes flag, both iterator alignments, in-place source
packets, 104 scratchpad chunks); a test-only oracle reproduces the original
scratchpad pipeline from the loader's description with `ps2f` arithmetic. The
native packets match byte for byte. Kernel tests flip a byte in each guarded
function. The protected route now passes the field's animated UVs and stops at
the native DOF site `2d18a0` (unqualified block mode).

### Math program mode 1 admission (2026-11-08)

The mod001 `2188d0` update selects VU0 program mode 1 through `29e180`
(`218d30`), works, waits (`29e080`) and restores mode 0 (`218e8c`). The
mode table at `314138` points mode 1 at one REFE (`313100`, 206 QW) whose VIF0
stream holds only two MPGs: a second 410-pair program at VU0 `0x0..0xcd0`, no
UNPACK and no MSCAL. (Correction: a static scan of direct callees found no
`callms`, but the program *is* used, through the UV-scroll vtable callback
`29cfe0` and its entry `0xc80`; see the animated-UV section.) Mode 1 is now admitted at the conditional selector exactly like
mode 0: no job, no busy flag; the game's mode byte (+51) records the
selection. Resource and table entry are fingerprinted; mode 1 at the
unconditional selector `29e160`, and modes 2+, still reject.

### Object overlap, camera projection, composition, contact (2026-11-08)

All four follow the engine's VU0 arithmetic (nearest even) and are qualified
by whole CPU/RAM/MXCSR comparisons against fixtures whose reference executes
no VU instruction (COP2 words become NOPs, VI0 reads clear `t1`, and each
publication uses an oracle built from the engine's `ps2f` functions).

- mod001 `1f8aa0` object pair overlap: the VF1..VF9 spill/restore sites hold
  no native state (the SP+a0 area has no EE reader). Both common-math `0x7f0`
  calls (micro program disassembled: per-lane `sqrt` of the basis column's
  squared length) publish XYZ to `SP+70`/`SP+60`; the micro program leaves
  W as inherited register state and nobody reads it. The two-matrix block
  publishes `{((dx²+dy²)-r²)+dz², dy², dz², t1.w}` to `SP+80`, whose X is the
  overlap test. 1152 cases (16 touching), 6 rejections.
- mod001 `209aa0` camera point projection: common-math `0x1f0` (column load
  of the camera matrix at `s2+330`, with `0+x` canonical lanes, diagonal
  moves and `1*x` for the fourth row) then `0x0` (`p = M*v`, `Q = 1/p.w`,
  result `(p.x*Q, p.y*Q, p.z*Q, Q)`). The matrix is reread at each
  projection: between the load and the projections the original writes only
  its stack frame and `s0`'s `+3e8c`/`+3ecc` table, and any overlap is refused.
  768 runs (1824 points), 5 rejections.
- mod003 `39f0d0` object composition: `s0+90` and `s0+d0` become `row*B`
  with `B = s0+210` (flag bit 0) and/or `s0+250` (bit 1, the rotation
  `39f300` publishes). 512 runs (896 products), 5 rejections.
- mod001 `1fc4b0` segment/sphere contact: normal `d*(1/sqrt|d|²)` with
  `d = (0+A + D*t) - P` to `a2` (in `s2`). The 128-bit store's address is
  masked like the hardware's; W (inherited register state) is not written.
  The interleaved CPU scalar stores must not alias the inputs. 512 runs
  (440 contacts), 5 rejections.

Source guards: `1f8aa0..1f9128`, `209aa0..20a4bc`, `39f0d0..39f2f4`,
`1fc4b0..1fc5a8`. Its sibling `1fc300` reads VF24..VF27 inherited from other
code and is not ported. The protected route now stops at the math program
selection boundary `29e1a0` (entry `29e180`, ra `218d40`).

### Movement step lengths and object rotation (2026-11-08)

The enclosing movement update has two step passes of one shape (entries
`3805f0` and `3807d0`). Each scalar builder writes the displacement to `SP+270`;
the nine VU0 sites `380664..380684` / `380844..380864` (VMUL.xyz, VADDA.x,
VMADD.x, VSQRT, VADD.x 0+Q) now publish `{|xyz|, y*y, z*z, w}` natively to
`SP+a0` / `SP+70` with nearest-even mul, add and sqrt (engine spec Q1/Q3/Q10).
Scalar division, step scaling and position updates stay compiled.

`39f300` builds an object's rotation from the quaternion its getter writes to
`SP+20`: sites `39f31c..39f370` publish the three rows at `s0+250` through
`math::quaternionMatrix`; the scalar code keeps the identity row at `s0+280`.

Source guards: `3805f0..380738`, `3807d0..380918`, `39f300..39f3ac`. The field
fixture returns at each step pass's threshold join (`380730`/`380910`) and
starts the rotation at its resume label `39f318`. 1024 step cases (128
threshold skips) and 512 rotation cases compare whole CPU/RAM/MXCSR against
oracles built from the engine's `ps2f::mul`/`addNearest`/`sqrt`, across four
modes, FTZ/DAZ, five RAM aliases and scratch storage; 13 readonly rejections.
The protected route now reaches main-ELF `1f8b34` (entry `1f8aa0`).

Audit item: the older field distance sites (`3789a0`, `3c5d78`, `37b568`,
`382040`, `37f9b4`) are the same VU0 sequence but still use the codec's
aligned truncating sum, and their test oracles truncate squares and roots.
`math::largestAxisScale` (sphere getter `239d98`, the same `0x7f0` program)
also truncates. The engine spec says nearest even. They were not changed here.

### Movement rotation and geometry addition correction (2026-11-08)

The six `38011c..380164` sites now publish three quaternion rotation rows from
the scalar quaternion at `SP+290`. Original scalar code builds the fourth
identity row at `SP+2d0`; the real `410df0` row-product consumer remains compiled.
The old literal-zero control read supplies zero without reading or writing a
processor bank. Source/destination, entry and helper return are checked.

The new oracle found an existing numerical bug: quaternion matrix and Bozo
row-dot sums used the codec's smaller-significand pre-alignment (the FPU adder's
truncation). Both sites are VU0 code: the matrix is micro program `0x720`, the
row dot is `410df0`'s VMUL/VADDA/VMADDA chain. BozoEngine's arithmetic spec
(`external/BozoEngine/docs/specs/r5900.md`, Q1) settles VU0 add/sub as the exact
sum rounded to nearest even (731 captured samples need it), and mul as nearest
even (Q10). `vp2s::math::quaternionMatrix` and the Bozo row dot now run under
`music::NearestRounding`, which restores the caller's whole MXCSR, flags
included. Other codec arithmetic is unchanged. This is a shared native
quaternion helper change, so both Bozo and the USA port are rebuilt.

A first draft of this change used RTZ host additions, reasoning from PCSX2's
microVU emission (host add/sub under its default round-to-zero VU MXCSR). That
contradicted the engine spec and failed `vp2s-bozo-object-world` (82/83): the
compiled original (engine VU0 ops) produced matrix words one ULP above the RTZ
result, e.g. `3e642800` vs `3e6427ff`, and an extra PE flag leaked. The field
oracles were written with the same RTZ assumption; they now call the engine's
own `ps2f::mul`/`ps2f::addNearest`. For quaternion bits
`{1,80000001,00800000,3f800000}` and point `{1,2,3,1}`, the consumer's Y is
`40000000` (2 plus a tiny normal term rounds to 2). The rows agree for that
case, so the consumer is separated from the producer. If a PCSX2 numeric
comparison is wanted, it must account for PCSX2's VU rounding setting.

512 bounded matrix/real-consumer pairs and 64 identity cases compare whole
CPU/RAM/FP against the engine's integer VU0 products and sums. They cover
tiny components, subnormal-to-signed-zero reduction, unused processor state,
five RAM aliases, scratch storage and four modes/FTZ/DAZ. Eight readonly guards
and every-word scalar/micro-source checks qualify the boundary. The private
fixture tail-calls the real consumer and stops before the enclosing update
continues; it does not qualify that whole update. The initial expanded field
suite passes in 25.66 s. The protected `movement-rotation-route.log` now reaches
the next length calculation at `380664`; completed field/Logun remains open.

### Native procedural feedback draw (2026-11-08)

Class `152d50` now collects native geometry at original scalar builder sites
`247700`, `247a90` and `247ac0`, before any output packet is read. Inputs are
the published CPU fixed destination, scalar UVs/clipping result and packed
colour array. X/Y become pixels by division by 16; Z remains raw depth.
Triangle strips/fans retain the scalar ADC rejection for each produced
triangle. Per-object batches survive source-array reuse and the original
`247ec0` finish, then submit at `24769c` before enqueue. The patched call runs
the real `247630` / `21c9a0` completion; `2475e0` remains unsupported.

The admitted texture is compact key `4674404c/1`, the native screen-feedback
image. It must have been successfully published in the current native frame;
unpublished, released and stale-frame images reject. The allocation at
`23de88..23dec8` establishes modulate with texture alpha disabled, from the
feedback builder's compact dimension record. Runtime never reads its texture
register words. Original scalar flags supply depth testing/writing and vertex
alpha blending. Other classes/keys/variants reject.

128 known captures check strips/fans, ADC rejection, UV/colour/depth units,
immutable CPU/RAM/FP and poisoned unused packet/material words. Twenty-one
readonly failures cover ownership, order, variant and feedback lifetime.
Twelve hidden GPU cases measure 576 RGB samples for coverage, both primitive
types, vertex alpha with a zero-alpha source image, and depth occlusion.
Feedback publication/release tests also pass. The live protected route
`procedural-native-draw-route.log` passes submission and original completion,
then rejects the next numeric boundary `38011c`. No completed field/Logun or
PCSX2 visual-parity claim; sampler-edge parity remains unqualified.
Ten rebuilt feedback/draw/projection/particle/GPU/graphics/source/startup suites
pass in 79.70 s (`procedural-draw-final-tests.log`).

### Paired procedural point projection (2026-11-08)

The twelve numeric sites in `0x2476b0` now consume the owned procedural
projection and two explicit CPU position arrays. The first normalized position
is published at `SP+90` for the original scalar coordinate calculations; the
second is projected and converted to signed fixed-point coordinates at `SP+80`
for the original clipping checks. The short conversion source at disc-image
offset `12be08..12be48` was audited offline: it transforms the **second position**,
divides by W and converts all components with scale 16. It is not colour work.
Runtime executes direct geometry equations, with no microprogram feed or bank.

Both source reads occur at their original sites; an input can overlap the first
publication. An ordered point record exists only until its fixed destination
is published. Original scalar coordinate calculations, depth/viewport clipping,
packed colour copy, cursor commit and loop remain compiled. Numeric processor
state is opaque, including unused position W and the old constant-control
register; its literal zero result is supplied without changing that register.

512 complete builders (64 identity-projection cases) match an independent
integer product/sum/quotient/fixed-coordinate oracle across whole CPU/RAM/FP.
Coverage includes zero/multiple points, aliases, scratch storage, overlapping
second read, signed underflow, both saturation limits and four FP modes/FTZ/DAZ.
Seventeen point-input/order/lifetime rejections preserve CPU/RAM/FP and owner
state. The full scalar owner and conversion bytes have every-word guards.
The protected `procedural-point-route.log` passes the builder and stops at the
procedural DMA worker `0x2475e0`, writing `0x10009020`. Native procedural draw
submission remains to implement from source records, without packet replay.
Field/Logun and visual parity remain open; BozoEngine is unchanged.
Six rebuilt projection/particle/GPU/graphics/source/startup suites pass in
77.62 s (`procedural-point-final-tests.log`).

### Procedural projection publication (2026-11-08)

The four `0x248260..0x24826c` loads are replaced with a typed local-to-screen
projection, owned by the procedural object's scalar draw invocation. The
original `0x247f90` producer still performs its two matrix calls, copies,
transpose, depth-bound stores and callbacks. Publication requires its actual
stack output, selected camera and one of the three audited caller returns.
The matching `0x247ec0` finish removes the record; overlap, wrong object/frame,
unknown caller, missing camera, invalid coefficients and repeated finish reject.
No numeric processor registers, accumulators or implicit global transform bank
are read, written or shadowed. Downstream procedural operations remain strict
until replaced with consumers of this explicit input.

512 compiled scalar tails qualify the independent transpose/copy RAM oracle,
immutable row coefficients, five RAM aliases and scratch storage, three caller
families, four FP modes/FTZ/DAZ, opaque processor state and original finish
lifetime. Thirteen readonly rejection cases check CPU/RAM/FP and owner state.
Every word of the full prepare/finish sources is fingerprint guarded. The real
`projection-route.log` passes publication and reaches the first point consumer
`0x2478c8` inside `0x2476b0`. This does not qualify its geometry or rendering,
and field/Logun remains open. BozoEngine is unchanged.
Four rebuilt projection/graphics/source/startup suites pass in 55.28 s
(`projection-final-tests.log`).

### Native particle draw before enqueue (2026-11-08)

The `0x22f140` wrapper now publishes native quads at its original delay slot
`0x22f160`, then calls the real `0x22f120` / `0x21c9a0` completion path. The
`0x22f0e0` VIF1/DMA worker remains unsupported. Drawing consumes completed CPU
48-byte points, 80-byte kinds, object/camera matrices and compact FIS identity.
It never follows a chain or reads live TEX0/ALPHA/CLAMP template words. Fixed
asset templates are converted offline to named material semantics (`VPP1`);
4,071 templates were found across 30,331 private decoded files.

The admitted domain is class `154180`, mode 3, group 1, owned double buffers,
ordinary template/FIS records, no fade/shared-object path, unit texture Q and
repeat/clamp wrapping. Other variants fail explicitly. Whole template-span
provenance and the selected texture-manager key are checked. The two-stage
point/object/kind colour calculation and immutable output are qualified by
512 semantic captures with opaque live transport words, 28 rejection cases,
128 original enqueue/native draw CPU/RAM/FP pairs through actual compiled
completion, and six hidden GPU cases with 288 measured RGB samples. Screen
depth coefficients have a separate admitted bound of 1e12; the live projection
offset `4d200821` exceeds the spatial-input bound of 1e8 and is valid here.
Extreme finite coefficients reject as well: RTZ overflow can saturate to a
finite float, making an `isfinite` check alone insufficient.

The real protected route (`particle-native-route.log`) passes submission and
completion, then stops at strict math boundary `0x248260`. This is progress
past the particle transport boundary, not completed field/Logun or visual
parity qualification. No BozoEngine changes are part of this increment.
All 80 rebuilt suites passed in 283.03 s (`particle-full-tests.log`); after
the final coefficient/overflow guard, four rebuilt particle/GPU/material/startup
suites pass in 13.65 s (`particle-final-tests.log`).

### Particle colour product (2026-11-08)

The four `0x22f300..0x22f30c` sites now multiply all four object/lighting colour
components from explicit records into the original stack output. Alpha is live;
no RGB-only shortcut, implicit vector state or forced rounding mode is used.
512 bounded CPU/RAM/FP pairs and 64 known RGBA identities qualify integer product
outputs, signed zero, underflow, four modes/FTZ/DAZ, aliases, input/output overlap
and mutation-free guards. The fragment stops before later lighting consumers;
it is not qualification of the complete particle lighting owner. The full
`0x22f170` source is fingerprinted and every word mutation is checked.

Three rebuilt suites pass in 53.15 s (`particle-lighting-final-tests.log`).
Actual `particle-lighting-route.log` passes the product and reaches particle
draw transport `0x22f0e0`, which attempts device write `0x10009020`. The next work
must publish native particles from their semantic records before enqueue,
retaining the game's real scene completion; no DMA/VIF replay may be admitted.
Field/Logun remains open.

### Qualified empty FPS model submissions (2026-11-08)

The zero-count model rejection was a valid disc record, not a failed decode:
live `0x100de90` maps to decoded part `a94b8b44/0+348010`; its original FPS chunk
at `+348000` also has zero meshes. Original `0x23a950` mesh loops test count > 0
before all four paths, converging at `0x23bfe0` without a mesh for count zero.
The adapter now returns an empty submission only with existing scene/camera
ownership, aligned FPS signature and complete decoded-part header provenance.
Original scene completion remains compiled. Unused geometry/light/skeleton
inputs are not inspected and no substitute geometry is drawn.

The provenance API can now qualify a complete contiguous span: every covered
interval must continue the same source, and any hole, mixed source or unfinished
write rejects. It does not merely check first/last bytes. Tests retain 384 real
model captures and add 96 empty-model cases with poisoned unused inputs, complete
RAM/FP preservation and negative ownership/header/partial/mixed/unpublished cases.
The 33,554,432 per-byte asset oracle comparisons also qualify 4,096 independent
span queries, adjacent interval joins and pending writes inside a span.

Four rebuilt suites pass in 50.41 s (`empty-model-final-tests.log`). Actual
`empty-model-route.log` passes the empty model and next stops at particle-light
product `0x22f300`. Field/Logun remains open.

### Origin sphere getter (2026-11-08)

The 23 sites at `0x2482b4..0x24830c` now share the explicit three-row centre
product with the particle getter. Its own scalar prologue must supply exactly
`(0,0,0,1)`; its distinct output and following scalar radius copy remain intact.
The unused fourth matrix row is not read numerically.

The extended suite now covers 1,024 complete particle/origin getter CPU/RAM/FP
pairs, 64 known identities and the earlier 512 bounded point branches: 66 total
sites. Both getters retain independent integer products/sums, opaque unused
rows/radius bit copies, four modes/FTZ/DAZ, RAM aliases, scratch and overlapping
frames, plus mutation-free source/address/origin guards. Four rebuilt suites
pass in 62.73 s (`origin-sphere-final-tests.log`). Actual protected
`origin-sphere-route.log` passes both getters and next rejects a model with zero
meshes at `0x239ff0`. Its precise record/provenance needs separating evidence;
this is not yet admission of an empty model. Field/Logun remains open.

### Particle sphere getter (2026-11-08)

The 23 `0x22f9e0..0x22fa38` sites now transform the original scalar-built centre
through the object's first three matrix rows. The original following scalar
radius copy remains intact. The unused fourth row's temporary dot product has
no consumer before that overwrite and is omitted; no intermediate W bank or
substitute temporary is introduced.

512 complete getter CPU/RAM/FP pairs and 32 known identities pass alongside the
earlier 512 bounded point branches (43 total reached sites). Integer products/
sums, original radius bit copies, opaque fourth rows, four modes/FTZ/DAZ, RAM
aliases, scratch frames, frame/basis and frame/source overlap, and eight
mutation-free numeric/address rejections pass. Four rebuilt suites pass in
57.48 s (`particle-sphere-getter-final-tests.log`). Actual protected
`particle-sphere-getter-route.log` passes it and next rejects `0x2482b4`, an
origin-based sphere getter. Its diagnostic partial frame is entirely black:
all measured RGB means are 0; it is not a completed gameplay image. Field/Logun
remains open.

### Visibility object-facing cosine (2026-11-08)

The ten `0x220a20..0x220a94` sites now use the existing visibility view snapshot,
a retained explicit object matrix and original scalar-built position/direction
records. Native equations transform/normalize the eye direction and object
normal, publishing the full result at the original store. Only object matrix
and semantic result survive between read/compute/publication; no vector or
quotient bank exists. The original VI0 read publishes its constant zero without
reading or changing any bank. Incomplete/repeated/wrong-object publication and
early visibility completion reject. Original scalar consumers stay compiled.

512 bounded original/native CPU/RAM/FP callers, 64 known axis results and all ten
sites pass independent integer products/sums/quotients plus binary-search square
roots. Four modes/FTZ/DAZ, opaque unused W, RAM/scratch frames, matrix/frame aliases,
source mutation after snapshot and numeric/lifetime rejection pass. The alias
fixture initially placed an opaque marker over live matrix translation; that
case now retains the live translation and keeps the overlapping-storage check.
The square-root-then-reciprocal order was checked against the primary
[PCSX2 numeric reference](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp);
the runtime contains only these explicit game equations. This bounded fragment
does not qualify every branch of the complete visibility owner.

Four rebuilt suites pass in 56.47 s (`facing-final-tests.log`). Actual
`facing-route.log` passes facing and next stops at particle sphere getter
`0x22f9e0`, called by visibility. Field/Logun remains open.

### Automatic camera-distance owner (2026-11-08)

The nine remaining sites in `0x377d20` now compute length from the original
scalar XYZ difference record and publish its complete result. Y/Z retain their
squares and unused W retains its exact bits. Original explicit-distance bypass,
object flag, target distance and interpolation stores stay compiled game code.

The existing field-distance suite adds 512 complete original/native caller
pairs, 64 exact 3-4-5 results, automatic/explicit distance and immediate/timed
interpolation, four modes/FTZ/DAZ, RAM/scratch frames and opaque unused W.
Integer products/sums and an independent binary-search root oracle qualify
the numeric output; seven invalid numeric/frame cases reject without mutation.
Three rebuilt suites pass in 67.59 s (`automatic-camera-final-tests.log`).
Actual `automatic-camera-route.log` passes this owner and reaches `0x220a20`,
the visibility owner's object-facing branch. Field/Logun remains open.

### Particle object-update callback lifetime (2026-11-08)

The seven old save/reset/restore sites around the real `0x2262b0` callback now
retire through an explicit checked call lifetime. It stores only emitter,
point/index, callback object, return address and call order. Native integration
already owns its numeric inputs, timestep and enclosing bounds; no numeric bank
or substitute spill records are introduced. Unknown methods/callers, repeated
calls, out-of-order returns, source changes, early next points and early owner
completion reject before mutation. The actual compiled callback remains intact.

The complete physics fixture now includes the original callback helper rather
than stubbing it out: 512 caller pairs, 1,287 points, 3,219 curve segments,
175 bounded object-update callbacks and 85 reached sites. Independent callback
argument products, original pointer selection and stack arguments, a checked
callback side effect, unchanged obsolete spill bytes and full CPU/RAM/FP pass.
The bounded callback qualifies the interface, not all object-update interiors.
Four rebuilt suites pass in 51.78 s (`particle-callback-state-final-tests.log`);
additional early-owner/point guards pass in 2.48 s. Actual protected
`particle-callback-state-route.log` passes the real callback and next stops at
`0x377d8c`, a camera-distance calculation. Field/Logun remains open.

### Particle callback argument transforms (2026-11-08)

The 26 inline sites in `0x410640` now publish the selected callback argument
records from explicit emitter matrices and input XYZ. Position includes the
fourth basis record with weight 1; the other two vectors use only three basis
records. All input W components are unused, while full output W remains live.
Original flag-controlled pointer selection remains scalar game code.

512 bounded callers qualify all flag combinations, RAM aliases, scratch/RAM
frames, four FP modes, opaque unused W, integer product/sum outputs, known
identity outputs and mutation-free rejection. This fixture returns through the
real epilogue before the callback and does not qualify that callback or its
surrounding saved state. Four rebuilt suites pass in 56.04 s
(`particle-callback-final-tests.log`). Actual `particle-callback-route.log`
passes the transforms and rejects the old saved-state boundary `0x41074c`,
identifying object `0x1210a60` and method `0x2262b0` for the next consumer audit.
Field/Logun remains open.

### Particle enclosing-sphere publication (2026-11-08)

The final 15 sites at `0x22efd8..0x22f018` now publish minimum, maximum and
centre/radius records from the producer's explicit native particle box and
scalar padding. Original radius adjustment and minimum clamp remain compiled
game code. The publication checks producer, emitter, chunk/point counters and
cursor, and must complete once before an enabled, nonempty producer finishes.
No vector register, accumulator, quotient or device state is retained.

512 complete generated producer pairs cover 748 chunks and 9,336 points with
enabled/disabled bounds, empty output, both buffers, RAM/scratch frames, four FP
modes and FTZ/DAZ. Integer sum/product sphere outputs, independently known box
endpoints, unchanged opaque minimum W and mutation-free rejection pass. The
bounded emitter callbacks isolate the full producer; their physics internals
remain covered by the separate motion/physics suites. A new known-W assertion
initially expected the fixture initializer, but the original scalar producer
sets it to 1 first; the assertion now checks that original initialization.

Five rebuilt suites pass in 59.63 s (`particle-sphere-final-tests.log`). Actual
`particle-sphere-route.log` passes sphere finalization and next stops at
`0x410660`, a later emitter callback argument transform. Field/Logun remains open.

### Object-update change-vector branches (2026-11-08)

The following three linear products at `0x2295d4`, `0x2295fc` and `0x229628`
now share the explicit XYZ/3x4 publisher. All 24 additional sites retain the
original optional displacement, bypass copy and full default attribute record
publication. Input W stays opaque; basis W still contributes to output W.

The extended bounded fixture qualifies 1,024 complete CPU/RAM/FP pairs across
the velocity and change blocks, 256 known identities and all 48 sites. Independent
integer products/sums, opaque unused lanes, aliases, scratch frames, four FP
modes and mutation-free rejection pass. An independent attribute-copy assertion
caught a fixture-only return accidentally replacing the original final store;
the corrected fixture preserves that store and keeps the assertion.

Five rebuilt suites pass in 58.41 s (`update-change-final-tests.log`). Actual
`update-change-route.log` passes these branches and next stops at particle
enclosing-sphere finalization `0x22efd8`. Field/Logun remains open.

### Object-update linear-vector branches (2026-11-08)

Three inline paths at `0x229164`, `0x229228` and `0x2292f8` now publish their
linear products from explicit 3x4 bases and XYZ input components. Input W and
the fourth basis record are not read numerically; each basis's three W
components still contribute to the full output W. Source snapshots precede
stores, including matrix/output aliases. Original scalar acceleration, offsets,
branch selection and integer copies remain compiled game code.

The bounded fragment qualifies all 24 sites and 512 CPU/RAM/FP pairs against
integer product/sum outputs. 128 known identities cover both branches and all
scalar flag combinations. Opaque input W and unused fourth basis records include
quiet/signaling NaN, infinity and subnormal tags; meaningful basis W remains
validated. Four rounding modes, FTZ/DAZ, RAM aliases, scratch frames, overlapping
matrix/output records and mutation-free rejection pass. The fixture also retains
the original bypass branch's scalar writes before its later integer overwrite;
it does not rearrange those apparently redundant calculations.

Five rebuilt suites pass in 63.71 s (`update-linear-final-tests.log`), including
prior point/query transforms, source guards and protected startup. Actual
`update-linear-route.log` next stops at `0x2295d4`, the following linear-product
block for the particle's change record. Field/Logun remains open.

### Query-space point transform and query call interface (2026-11-08)

The ten inline sites `0x227f08..0x227f2c` now transform the completed point
through the explicit inverse matrix, publishing full XYZW before the original
`0x22d5f0` query argument setup. This input's W is meaningful and is retained;
the earlier branches' scalar W=1 requirement does not apply. The shared native
matrix-product publisher validates/copies inputs before output and preserves
host FP state. No new engine code is needed.

The bounded generated fragment retains the query call, arguments and scalar
result move. Its fixture-only return restores a seeded outer RA; the callback
is bounded separately and does not qualify the collision query's internals.
512 complete fragment pairs, 128 known homogeneous transforms and all ten sites
pass full CPU/RAM/FP checks, integer product/sum outputs, meaningful positive,
zero and negative W, matrix/input/output aliases, four modes and paused-call
resumption. Eight numeric/setup guard cases reject without mutation. Earlier
point branches remain green after sharing their publisher.

Four rebuilt suites pass in 67.47 s (`query-point-final-tests.log`). The actual
protected route passes the query-space transform and query call, next rejecting
the linear-vector product at `0x229164` in the same large object update
(`query-point-route.log`). Field/Logun remains open.

### Object-update point branches (2026-11-08)

Both inline point transforms at `0x227d78..0x227d9c` and
`0x227de8..0x227e0c` now read explicit matrices and the original stack point,
publishing full XYZW at the original store boundary. The game still writes
homogeneous W=1 and applies its optional scalar XYZ displacement afterward.
There is no live vector register, accumulator or coefficient bank. The whole
`0x2262b0` owner has a signature guard; its other unported vector sites remain
rejecting boundaries.

The bounded branch fixture retains the original W write, branch and scalar
offset consumers, with only a fixture return at the next unrelated block. It
qualifies 512 complete branch pairs, 128 known identities and all 20 sites,
using integer product/sum outputs, full CPU/RAM/FP comparison, four modes,
FTZ/DAZ, aliases, scratch frames, matrix/output overlap and mutation-free
numeric/setup guards. This qualifies these branches, not the entire large
object update. Four rebuilt suites pass in 53.22 s
(`update-point-final-tests.log`); final generator coverage and the new source
mutation assertions also pass (`update-point-coverage-tests.log`,
`update-point-source-extra.log`).

Actual `update-point-route.log` now reaches the next matrix-to-point product
at `0x227f08`, still inside the same owner. Field/Logun remains open.

### Full inverse pivot weights from explicit matrices (2026-11-08)

The 35 vector sites in `0x216f50` only prepare the 4x4 pivot-selection table.
Native code snapshots the matrix, takes absolute component maxima across the
four input records and applies each original reciprocal scale to its record.
It publishes the 64-byte scalar temporary at the first vector site. Original
integer matrix copies, pivot indices/swaps, scalar elimination, back-substitution
and final matrix writes remain compiled game code. All four components matter;
there is no implicit numeric register, accumulator, quotient or status bank.

Frame/source/output separation and finite normal inputs are validated before
publication. Source and output may overlap each other because the original
scalar owner copies the full input before output. Unsupported numeric magnitude,
overflow, frame aliases, partial entry and invalid records reject without RAM,
CPU or FP mutation. Descriptive arithmetic agrees with the relevant divide
behavior in the [PCSX2 reference source](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp);
no reference execution machinery is used by the adapter or numerical oracle.

The complete scalar caller fixture qualifies 512 CPU/RAM/FP pairs, all 35 sites,
384 independent matrix-times-inverse identity checks, finite singular/zero
cases, integer rational quotient/product weights, four rounding modes, FTZ/DAZ,
five RAM alias forms, scratch matrices/stacks and exact/partial in-place output.
Source range and every-word mutation tests protect the binding. Three rebuilt
suites pass in 46.81 s (`inverse-pivot-final-tests.log`).

The protected actual route now passes the general inverse and reaches inline
object-update point transformation at `0x227de8` in `0x2262b0`
(`inverse-pivot-route.log`). Field/Logun remains open.

### Animation precache without raster pacing (2026-11-08)

Mod003 `0x420ca0` precaches animation samples through the original model and
child callbacks. Its hardware timer read at `0x420efc`, reached after each sample,
only limits work to a raster deadline. The native route bypasses that obsolete
yield and its unused graphics-parameter lookup, retaining the original software
bound of 128 samples, eligibility checks, per-four-sample scene callback, cursor
start, completion flags, UI predicate and teardown. No counter value or device
completion is fabricated. A complete source-range guard protects the change.

The complete generated owner fixture rejects all device access. It qualifies
256 callers, 5,184 animation samples and 15,864 ordered callbacks against an
independent expected sequence and whole-RAM result, including exact original
stack spills, four rounding modes, scratch/ordinary stacks, paused callbacks,
delayed/missing inputs, precompleted state and both child-update branches.
`precache-tests.log` passes in 2.10 s. Source/word-mutation checks pass in
36.96 s (`precache-source-tests.log`); protected startup also passes.

The actual route passes the raster boundary and reaches the full inverse-matrix
owner `0x216f50`, first unported site `0x216f54` (`precache-route.log`). Its
remaining vector work builds pivot-selection weights before original scalar
elimination. Field/Logun remains open.

### Native screen-feedback image (2026-11-08)

Class `0x152e80` retains its full original `0x205ab0` scalar builder, dimension
and texture-cache bookkeeping. Native observations copy ordinary source-frame,
writer, mode and dimension metadata; no command payload is read. Mode 0 makes a
nearest image at source dimensions. The actual first route uses mode 1: a
filtered 512-square image with the original trailing black border. A separate
nearest snapshot avoids the engine main sampler's extra mip bias.

Submission at `0x205aa0` precedes legacy enqueue and invokes original
`0x205a60/0x21c9a0` completion. Native source/pending owner, writer, mode,
dimensions, frame identity and destruction lifetimes are guarded. Mode 2 remains
unqualified. The scalar builder's original active/disabled paths remain intact.

Evidence: `feedback-final-tests.log`, five rebuilt suites green in 49.66 s.
The extended CPU fixture adds 192 complete original/native feedback builders
and 96 submissions, covering both modes, CPU/RAM/FP, scratch/ordinary stacks,
real writer helpers and paused completion callbacks with an unavailable legacy
queue. Another 128 cases qualify metadata/lifetime and mutation-free rejection.
The hidden GPU suite now checks 15 cases and 804 interior RGBA samples across
colour copy, DOF graph and both feedback modes, with zero failures.

Actual `feedback-mode-route.log` passes this screen-copy producer and next
rejects a raster-clock read inside mod003 `0x420ca0` at `0x420ee0`. This is an
animation-precache loop with a software 128-sample bound; its obsolete raster
time budget is the next native scheduling boundary. Logun remains open.

### Native DOF image graph and engine image operations (2026-11-08)

BozoEngine PR76 merged as `8a87fc3`: generic separable image kernels,
lookup from current native main depth, auxiliary green-channel opacity and
per-draw target dimensions. Draws deep-copy their parameters, validate admission
and hash active values. Existing defaults preserve their digests. All 49 engine
suites pass locally (4.14 s); Windows/Linux branch `42496938701`, PR
`42496956482` and postmerge `42497256623` CI pass. Hidden synthetic GPU tests
cover exact blur, current depth, opacity, resize and shader-state reset.

The game adapter observes original `0x2d9360` and complete `0x2cd020` block
invocations, copying each finished semantic table before reuse. Its native graph
retains colour/weight reduction, blur/composite, glow and established glare
equations. Submission precedes enqueue and invokes real `0x2d9310/0x21c9a0`
completion. Destruction rejects active builders and releases associations.
The first actual frame executes no depth blocks: dead uninitialized depth
fields are excluded when only glow runs. Unsupported block modes/constant
opacity/parameter owners remain guarded; visual parity is open.

All 68 rebuilt VP2S suites pass in 269.28 s, including three hidden GPU suites
(`dof-all-tests.log`). Final lifetime/table-reuse assertions and destructor
binding pass five focused suites in 47.02 s (`dof-lifetime-tests.log`). The
complete copy builder and both pre-enqueue producer/completion paths qualify
256 CPU/RAM/FP builder cases and 192 submissions for each producer, with an
unavailable legacy queue and paused callbacks. DOF semantic builder observations
have ownership/lifetime checks; the large original block builder is not a full
paired CPU fixture. A synthetic complete DOF image graph retains four constant
interior RGB zones on GPU.

The actual protected route passes DOF and stops at `0x205a10`, screen-feedback
producer object `0x5b2de0` (`dof-lifetime-route.log`). The diagnostic partial
capture `captures/dof-lifetime-boundary.png`, serial 1510, has 170 batches and
5,667 vertices: Alicia is visible against black surroundings. RGB means are
0.985/0.997/0.976; the top-quarter means are all zero. This is a rejecting-boundary
capture, not a completed field frame or Logun qualification.

### Colour copy publishes before transport ownership (2026-11-08)

The scene wait after particle physics was caused by colour-copy publication
inside the legacy job thunk, after `0x201f20` had already made that job active.
The native producer now publishes at `0x2dbdd0` and calls the real
`0x2dbd90/0x21c9a0` scene completion directly. No queue entry is created and no
interrupt, status bit or synthetic transport completion is supplied.

The complete source producer has a whole-range signature guard. Updated
CPU/RAM/FP fixtures cover 256 builders and 192 complete submissions, including
paused callbacks, with the legacy queue unavailable. Five rebuilt suites pass
in 47.52 s: ownership/lifetime, complete CPU callers, hidden GPU, source guards
and startup. Evidence: `build_usa/bozo/copy-producer-tests.log`.

The protected actual route passes the old scene wait and now fails closed at
the DOF composite's device producer `0x2d92d0`, object `0x5f1830`.
Evidence: `build_usa/bozo/copy-producer-route.log`. Field/Logun remains open.

### Particle physics integration and enclosing bounds (2026-11-08)

The core of `0x40a8b0` now owns a semantic pending particle update through the
original curve loop and ordered output/feedback stores. Position, rate,
attributes, change and drift come from explicit game records; the original
scalar segment durations and table selection remain. Full W follows each real
record's contract, including opaque position W and arithmetic lifetime/age W.
The pending numeric record is released after feedback. Address-only completion
markers qualify the squared-attribute/matrix temporaries and are released by
the original cursor-store observation at `0x40b040`.

The outer `0x22e650` producer owns the explicit accumulated box. Its final
simulation substep captures the two original RAM sources; earlier substeps do
not publish bounds. Point updates change only that typed box, preserving the
original source RAM until its future consumer. No vector/flag/coefficient bank
or device state is introduced. Group shaping and callback internals still
reject and are outside this increment's qualification.

512 complete bounded CPU/RAM/FP callers cover 1,287 points, 3,219 curve segments
and all 52 implemented sites (51 vector sites plus the scalar observation).
Single-point groups with unit group scale exercise lifetime modes 0/1/2/5/6,
empty/skipped/deleted particles, optional piecewise curves, full matrix W,
scratch/RAM frames and four rounding modes/FTZ/DAZ. An independent integer
oracle checks all output/feedback records and the enclosing box; numeric,
alias, source, return, repeated/incomplete lifetime and publication-order
rejections preserve RAM/CPU/FP and the box. Callback-enable fields and the mode-6
external query are inactive in these fixtures. Four targeted suites pass
(`particle-physics-tests.log`, 49.29 seconds); final rejection assertions pass
again (`particle-physics-extra-tests.log`, 2.42 seconds).
The final-substep source order, ignored earlier-substep points, signed-zero
ties, preserved bounds W and invalid-point atomicity also pass the rebuilt
producer suite (`particle-physics-bounds-tests.log`, 2.47 seconds). Final
producer/startup smoke checks pass (`particle-physics-final-tests.log`, 11.23
seconds).

Actual seed-1 now passes the emitter and stalls in the original scene wait
`0x221070`, frame 1,568. Its last completed native capture is entirely black;
visible field/Logun remains unqualified. Bounded queue diagnostics identify
active copy job `0x604af0`/`0x159f5c` in queue `0x59bee0` (`0x35dde0`), blocking
DOF composite `0x5f18c0`/`0x159e2c`. The copy's native image and scene completion
already ran, but its legacy queue ownership remains. Next: move semantic copy
submission before legacy enqueue, retaining original scene completion, with no
ISR/status injection (`scene-wait-route.log`). Engine remains `436d5d8`.

### Particle position and animation emitter (2026-11-08)

All 26 vector sites in `0x408e90` now calculate position XYZ directly from each
canonical particle's position/velocity records and the explicit frame timestep.
Both the output point and source feedback retain the original position W; the
original scalar animation-kind store still overwrites output W where required.
Selection masks, cross-word iteration, history, frame advancement, lifetime and
deletion branches, scalar/MMI writes and saved-register epilogue are unchanged.
No vector return, accumulator or coefficient bank survives the native call.

512 complete CPU/RAM/FP callers compare 2,004 paired position publications against
independent rounded-integer arithmetic. All four simple/animated and single/group
paths, all 26 sites, bitset boundaries 63/64/127, skipped/deleted particles, history
choices, opaque W, scratch/RAM frames and four modes/FTZ/DAZ are covered. Exact
known-position and mutation-free setup/branch/index/alias/numeric rejection checks
also pass. Three targeted suites pass (`particle-motion-tests.log`, 46.20 seconds);
the final additional assertions pass the rebuilt fixture again
(`particle-motion-extra-tests.log`, 2.15 seconds). Actual seed-1 now reaches
the next emitter `0x40a8b0`, site `0x40a950` (`particle-motion-route.log`). Its
piecewise physics and bounds still require native publication. Visible field/
Logun remains open; engine `436d5d8`.

### Native particle point-chunk publication (2026-11-08)

The measured boundary at frame 1,568 belongs to class `0x154180`, mode 3:
object `0x120e470`, emitter `0x120efa0`/table `0x162ff0`, output halves
`0x1210100`/`0x12105a0`. `0x22e650` now publishes the emitter's complete point
records directly from its alternating scratch chunks into the selected RAM
buffer. Bounds derive from the two contiguous halves allocated by `0x22ff10`;
count/group/size, selected buffer, emitter, original cursor, aggregate point and
chunk counts are checked through the complete invocation. Stale asset provenance
is invalidated before publication. Neither device registers nor transfer commands
are read to derive any data, and no interrupt/status completion is synthesized.

The original scalar emitter/compactor, buffer cursor, counters, finish callback,
selector toggle and epilogue remain. Both obsolete device polling loops branch
directly to their scalar continuations. Two implicit bounds loads retire without
a numerical bank; their later unported arithmetic still rejects. Other particle
modes are explicitly unsupported by this publication adapter.

512 complete CPU/RAM/FP producer fixtures compare 748 chunks/9,336 points across
both buffers, multiple point groups, scratch/RAM frames and four modes/FTZ/DAZ;
64 early/disabled/clean callers retain zero outstanding lifetime. Direct rejection
checks cover missing/reused lifetimes, changed buffers, bad size/count/source,
publication/retirement order, exhausted capacity and incomplete cursor/counters;
the provenance and full copied records are independently checked. Emitter/pose
callbacks are bounded software contracts: these fixtures qualify the complete
scalar writer, not emitter physics, optional bounds or rendering. Every source
word in the owner is guarded. The actual route now enters emitter `0x408e90`
and rejects at `0x408f10` (`particles-route.log`); it has not yet reached a real
point publication or visible field/Logun. All 65 rebuilt suites pass, including
two hidden GPU suites (`particles-all-tests.log`, 298.11 seconds). Engine remains
`436d5d8`.

### Animation movement magnitude (2026-11-08)

Nine sites in `0x446620` now publish length X, squared Y/Z and the unchanged W
from the explicit accumulated movement record. The equation is shared with the
qualified action magnitude adapter. Original list iteration, exclusion masks,
scalar accumulation, parameter clamping, `0x446520` state transitions, frame/time
writes and epilogue remain. Setup/owner-frame overlap and numeric guards fail
without mutation; no hardware or vector state is synthesized.

512 complete CPU/RAM/FP callers exercise 600 movement-node callbacks, empty and
filtered lists, zero/tiny/large lengths, both initialization modes and subsequent
animation flags/counters, scratch/RAM frames, four rounding modes and FTZ/DAZ.
An independent rounded-integer length oracle checks full temporary records;
direct coverage retains opaque W and rejects bad setup/numbers. The fixture's
pose/node providers are bounded software contracts, and its animation-component
collection is empty; it does not qualify the downstream animation manager.
Existing action magnitude cases also rerun after factoring the shared equation.
Three suites pass (`animation-move-tests.log`, 60.70 seconds), including every
source word in the complete owner/helper. Actual seed-1 now stops at the particle
producer's scratch-to-RAM setup `0x22eae0`, continuation `0x22eadc`, device
`0x1000d020` (`animation-move-route.log`). The next task is explicit particle
record publication, not a DMA/device fallback. Visible field/Logun remains open;
engine stays `436d5d8`.

### Three-stage quaternion interpolation (2026-11-08)

`0x214c40` now owns three explicit native quaternion publications from
`0x214d10`. Its typed lifetime record contains addresses, phase and a publication
flag only. Each complete normalized quaternion is written directly to its
original caller temporary or final output; there is no implicit vector/Q return
bank. Original scalar dot/threshold decisions, inverse-cosine and game three-sine
helpers, parameter calculations, saved-register stores and epilogues remain.
Negative dots outside +/-0.95 deliberately take this routine's linear path
without a sign flip. Frame/argument/return/phase guards reject unsupported entry.

512 complete CPU/RAM/FP callers qualify all three stages: 1,536 publications,
748 linear and 788 nonlinear. Coverage includes threshold neighbors, antipodal
and zero cancellation, endpoints/extrapolation, aliased source/final outputs,
both caller temporaries, scratch/RAM frames, four rounding modes and FTZ/DAZ.
Missing/reused lifetimes, bad returns/pointers/order and invalid numeric inputs
reject without mutation. The three-sine helper admits this caller only with a
live matching lifetime. All 341 fixture sites are reached; every source word in
both owners is guarded. Three targeted suites pass (`squad-tests.log`); actual
seed-1 now reaches movement magnitude `0x446724`, owner `0x446620`, continuation
`0x44665c` (`squad-route.log`). Visible field/Logun remains open; engine unchanged
at `436d5d8`.

### Complete Hermite vector interpolation (2026-11-08)

The original `0x2a6980` scalar helper still builds all four Hermite weights,
including extrapolated times. Ten inline vector sites in `0x2a68a0` now blend
the explicit four control records and those weights, publishing full XYZW to
the original temporary before its retained MMI output copy and epilogue.
Caller rounding/flags remain, with no implicit vector bank.

512 complete CPU/RAM/FP callers cover 128 endpoints and 128 extrapolated cases;
1,024 additional full-vector records cover arbitrary weights, meaningful W,
scratch/RAM and source/output/weight aliases. Invalid setup/numeric input rejects
without mutation. An independent integer guard/sticky oracle is now shared with
the DOF matrix test; both suites were rebuilt and rerun. Four targeted suites
pass (`hermite-tests.log`, 62.93 seconds), including every-word source guards and
startup. Actual seed-1 reaches three-stage quaternion interpolation, leaf
`0x214d10`, vector site `0x214df0`, outer caller `0x214c74`
(`hermite-route.log`). Its implicit intermediate-return contract needs an
explicit native quaternion publication. Visible field/Logun remains open;
engine stays `436d5d8`.

### Complete DOF coordinate/matrix writer (2026-11-08)

All 84 vector sites in `0x2d7a30` now compose the three explicit stack matrices
through the qualified native projection-product equation. Source matrices and
in-place destination are snapshotted, full XYZW is retained, caller rounding
and host flags are preserved, and setup/numeric domains reject without mutation.
The original identity/rotation builders, scalar coordinate consumers, complete
record-writing loops, saved registers and final cursor publication still run.

512 complete CPU/RAM/FP callers and 1,536 full matrix records pass across four
modes and FTZ/DAZ; all three stages, non-affine W, identity and arbitrary finite
matrices are checked against independent guard/sticky integer arithmetic. The
original sine/cosine SDK leaves are bounded fixture contracts; no vector code
executes in either comparison. Three suites pass (`dof-matrix-tests.log`, 54.15
seconds), including every-word owner guards. Actual seed-1 proceeds to Hermite
vector interpolation `0x2a68d4`, entry/return `0x2a68c8`
(`dof-matrix-route.log`). Visible field/Logun remains open; engine `436d5d8`.

### Native field DOF colour source (2026-11-08)

Class `0x159ee0`, scene `+0x444c`, is now captured from its complete original
`0x2dbde0` scalar builder. Its dimensions/aspect, allocation failures, writer
reuse and completed source frame remain game-owned. A native snapshot/bilinear
reduction publishes the image at its original submission thunk, then the original
`0x2dbd90/0x21c9a0` software completion runs. Main-frame source sampling first
uses a one-to-one snapshot to avoid the engine's implicit mip blur. There is no
packet read, physical job, channel/status response or emulated interrupt.

256 complete builder/writer/completion CPU/RAM/FP callers cover 192 submissions,
32 disabled and 32 failed allocations, reuse, four modes, FTZ/DAZ and paused
callbacks. Main-image writer helpers and the original scalar copy writer execute
as compiled game code in both fixtures. Their discarded transport is excluded.
128 additional lifetime cases reject stale frames/owners, and 12 hidden GPU cases
compare 768 interior RGBA samples. Fractional logical size and FP-flag isolation
are covered. See [DOF source ownership](vp2_dof.md).
All 62 rebuilt suites pass (`frame-copy-all-tests.log`, 249.72 seconds),
including both hidden GPU suites and every-word source mutation guards.

Actual seed-1 passes this builder and reaches `0x2d7c04`, DOF inline matrix
composition, entry/return `0x2d7be0` (`frame-copy-source-route.log`). The actual
queue has not reached the native copy submission before this math boundary;
its real completion is covered by the compiled fixture. Visible field/Logun
remains unqualified. Engine stays `436d5d8`.

### Positive-axis Euler quaternion builder (2026-11-08)

The measured `0x2159c0` builder now uses the same qualified normalization
equation at four explicit stack publications. Its positive axis signs, three
real sine/cosine calls, full scalar Hamilton products, MMI copies and final
output copy remain. Sixteen additional vector sites retire; no inherited
vector bank is reconstructed. Its final normalization consumes/publishes the
actual `SP+0x110` record before the original output store.

512 new complete callers plus all 512 previous negative-axis callers pass over
four modes, FTZ/DAZ, identity/single-axis signs, output aliases and complete
CPU/RAM/FP. Independent rational normalization, mutation-free domain/setup
rejection and every-word source guards remain. The trig suite covers 311 sites;
all three targeted suites pass (`positive-euler-tests.log`, 80.72 seconds).
Actual seed-1 passes this builder and reaches a VIF1 submission in `0x2dbd40`
(`positive-euler-route.log`). Its native producer/owner must be established;
visible field/Logun remains unqualified. Engine stays `436d5d8`.

### Scalar action-update magnitude (2026-11-08)

The measured `0x4126a0` caller now computes magnitude from its explicit
`object+0x220` vector. Nine inline vector sites publish the complete stack
record: length X, squared Y/Z, unchanged opaque W. Caller rounding and host
flags are preserved. Original state exclusions, zero/nonzero action flags,
callbacks, model/child writes and saved-register restoration remain.

512 complete CPU/RAM/FP callers include 248 active and 40 zero-magnitude paths,
four modes, FTZ/DAZ, non-exact products and tiny squared terms. Independent
integer rounding/root equations and bounded callback contracts verify both
action flag choices and final publication. Setup/domain/frame overlap rejects
without mutation; every source word is guarded. Three targeted suites pass
(`action-tests.log`, 75.20 seconds). Actual seed-1 reaches another Euler builder
at `0x215a8c`, entry/return `0x215a58` (`action-route.log`); Logun remains open.

### Scratch-stack asset provenance (2026-11-08)

The actual field memset at `0x4227c8` writes 512 bytes to `0x70003960` while
using the game's declared scratch work stack. The native memory library already
performed that valid write; the subsequent provenance observation rejected it
because it only recognized main RAM. Provenance now keeps bounded 16 KiB scratch
intervals disjoint from RAM aliases, with the same copy/overwrite/job ownership
rules. The public RAM-only pointer validator remains strict.

Tests cover the measured memset, RAM/scratch and overlapping scratch copies,
unknown holes, decode completion/worker ownership, exact end boundaries and
mutation-free range rejection. The existing 33,554,432 per-byte comparisons
remain. All 59 rebuilt suites pass (`scratch-all-tests.log`, 242.28 seconds).
Actual seed-1 proceeds to `0x41278c`, entry `0x4126a0`, caller `0x3975fc`
(`scratch-assets-route.log`); visible field/Logun remains unqualified.

### Field auxiliary overlay coverage (2026-11-08)

The missing `0x48ef80` target is the original `mod004` entry. A private 64-byte
loaded-header capture matched only that extracted ELF, separating it from the
other modules sharing `0x48ef00`. Diagnostic capture code was removed. The
default static compilation set now includes mod004: 46 primary functions,
95 entries, zero untranslated boundaries, unchanged load bytes and normal
identity-selected dispatch. No runtime discovery or replacement stub was added.

Preparation/startup suites pass (`overlay004-tests.log`, 11.35 seconds). The
actual route passes the missing entry and reaches the original `0x4227c8`
memset of a 512-byte scratch-stack record at `0x70003960`; RAM-only asset
provenance currently rejects that legitimate scratch write
(`overlay004-diagnostic-route.log`). Logun remains unqualified.

### Euler-to-quaternion builder (2026-11-08)

The measured `0x2162c0` builder now publishes four complete normalized quaternion
records from its explicit stack/output arguments. Its original three sine/cosine
calls, axis signs, scalar Hamilton products, MMI copies and saved-register
restoration remain. Sixteen vector sites retire without a vector bank; the
known VI0 reads become their ordinary zero GP clobber.

512 complete CPU/RAM/FP callers pass against independent rational normalization
equations, including four rounding modes, FTZ/DAZ, identity/single-axis checks,
RAM/scratch stacks and output aliases. Invalid continuations, temporary pointers
and numeric domains reject without mutation. Whole-function source guards reject
every word mutation. The combined trig suite covers 295 sites; all three targeted
suites pass (`euler-tests.log`, 72.38 seconds).

Actual seed-1 New Game passes this builder and reaches frame 1567, where the
field module calls missing compiled target `0x48ef80`, return `0x4271b8`
(`euler-route.log`). That address belongs to a further overlay range absent from
the current compiled image set. The last completed capture remains black;
visible field/Logun is still unqualified. Engine remains `436d5d8`.

### Full scalar cosine polynomial (2026-11-08)

The measured `0x214210` leaf, caller `0x396d78`, now evaluates its original
degree-13 cosine reduction/polynomial using half-pi from `0x35da9c` and the
shared full-sine equation. Original scalar parity, sign selection and FPR return
remain. Only quadrant W at `0x35daec` and result W publish; the temporary scalar
sign store retires while its original coefficient payload stays unchanged.
All 28 vector sites plus that sign-store hook qualify.

768 full CPU/RAM/FP callers and 65,536 polynomial comparisons pass over four
modes, FTZ/DAZ and pi-neighbor/signed-zero edges. A deliberately distinct half-pi
slot and opaque old Z payload verify the actual coefficient source and restore
contract. The combined trig suite now has 458,752 polynomial comparisons and
279 sites. All three targeted suites pass (`full-cosine-tests.log`, 66.94 seconds).
Actual seed-1 New Game reaches Euler-to-quaternion normalization `0x216390`,
return `0x21635c` (`full-cosine-route.log`). Engine stays `436d5d8`; visible
field/Logun remains unqualified.

### Full scalar sine polynomial (2026-11-08)

The actual `0x2143e0` caller at `0x396d64` now uses the game's full degree-13
sine polynomial, pi reduction, quadrant sign and all six original coefficients.
Its scalar branches and FPR return remain. Only quadrant W at `0x35dacc` and
result W at `0x35da8c` publish; the temporary sign store retires because the
original final record restores its old Z. Coefficient/ignored scratch XYZ bytes
remain, with no vector bank. All 26 vector sites and the sign-store hook qualify.

768 complete CPU/RAM/FP callers and 65,536 polynomial comparisons cover four
modes, FTZ/DAZ, signed zero and pi-neighbor edges. The active coefficient/angle
domain rejects; unused half-pi tolerates opaque bits. The combined trig suite
now covers 393,216 polynomial comparisons and 250 native sites. All three
targeted suites pass (`full-sine-tests.log`, 62.71 seconds). Actual seed-1
New Game advances to full scalar cosine `0x214220`, caller `0x396d78`
(`full-sine-route.log`). Engine `436d5d8`; rendered field/Logun remains open.

### Measured leafless collision-query root (2026-11-08)

The actual `0x1f6f94` boundary was captured before editing: node `0xc997c0`
has no children and a negative first-primitive index; owner `0xc9b7d0` has
ordinary identity world/inverse records. Its outer caller is `0x3e70bc`, query
`0x1fff4e0`. A private RAM snapshot separated this case from populated tree
traversal. Temporary snapshot instrumentation was removed before final runs.

The original `0x1f6f40/0x1f7370` scalar code still performs mask/owner skips,
optional update, cache transposition, scale publication, forward-ray broad phase
and return. Native equations read the node sphere, explicit object basis/scale
and 32-byte query. The forward parameter has no upper clamp, matching the source.
Only for a guarded leafless node and the two audited field callers do old
intermediate saves/restores retire. Complete frame/node/object/query separation
keeps that scratch dead; all 61 vector sites are bound. Populated nodes reject
explicitly, so no hierarchy or primitive geometry is skipped as a boot fix.

512 complete root/scalar CPU/RAM/FP cases cover 208 broad-phase hits, 232 misses
and 72 mask/null-owner skips; all leafless roots correctly return false after
their original cache and branch effects. Both caller contracts, optional bounded
update calls, cached/uncached transpose/scale, zero direction, points beyond the
direction endpoint, ignored query W, ordinary/work stacks and populated/caller/
alias/domain rejection pass. The broad phase retains caller rounding, distinct
from the scale microprogram's policy. A tiny cancellation exposed a mistakenly
forced rounding mode; independent finite arithmetic with guard/sticky bits now
checks all four modes, including the non-exact projection case. No runtime
processor arithmetic core or intermediate bank was introduced.

Three targeted suites pass (`query-tests.log`, 51.79 seconds). Actual final
seed-1 New Game reaches scalar sine `0x2143f0`, caller `0x396d64`
(`query-final-route.log`). This qualifies the measured leafless path only.
Engine remains `436d5d8`; rendered field/Logun is still unqualified.

### Native terrain-height query math (2026-11-08)

`0x252e30` now transforms its query point from explicit inverse/point records
and computes the consumed world-basis Y scale. Its original bounds rejection,
grid indexing, signed-height sentinel repairs, bilinear interpolation, return
value, dirty byte and scalar/MMI frame handling remain compiled. The shared
row-point and basis-Y equations also serve the two previously qualified bounds
callers. The scale's unused temporary lanes retire only with complete object,
query and full height-grid spans separated from that temporary.

512 complete cached-inverse caller comparisons pass over four modes and FTZ/DAZ:
240 out of bounds, 28 missing-height fallbacks and 244 interpolated results.
The exact ordinary grid returns height 25. Query/output and inverse/source
aliases, unused NaN-shaped basis lanes, unsafe-grid/alias/domain rejection and
whole source/vector coverage pass. The fixture initially put its live Y
translation in the other bounds caller's `+0xec` slot; this routine consumes
`+0xac`. Correcting the fixture preserves the production algorithm. The uncached
inverse/update branch is not covered by this caller fixture; its real New Game
path already runs the independently qualified inverse before these math sites.

All three targeted suites pass (`terrain-tests.log`, 56.83 seconds), including
the earlier height/corner comparisons after factoring their typed equations.
Actual seed-1 New Game reaches `0x1f6f94`, the recursive collision-query entry's
old intermediate save (`terrain-route.log`). Engine remains `436d5d8`; visible
field/Logun remains unqualified.

### Native two-corner bounds transform (2026-11-08)

The actual `0x3e7edc` boundary now derives all four result words from the explicit
matrix and point records, preserving each row's original reduction order. Both
23-site transforms in mod003 `0x3e7e94..0x3e80e4` retain their full stores. Original
indirect matrix getters, X/Z ordering, global bounds and dirty/table publication
remain compiled. No inherited vector state is needed, and source/destination
aliases work by snapshotting both inputs before publication.

512 complete consumer fragments compare full CPU/RAM/FP with an independent
integer-product/sum oracle over four modes and FTZ/DAZ. Both actual indirect getter
calls execute with bounded matrix-return contracts. Matrix/point/frame/output
aliases, changed second matrices, zero bases, exact `(7,-7,14,2)` bounds and
mutation-free invalid-domain rejection pass. The exact example was separated
from the frame/source-alias fixture after that alias correctly changed its result;
production arithmetic did not change. The private fixture exits after original
dirty publication, before the enclosing iterator, so it does not qualify the
whole enclosing method or either getter implementation.

All three targeted suites pass (`corner-tests.log`, 39.94 seconds). Actual
seed-1 New Game advances to `0x252ec8`, the terrain height-query point transform
(`corner-route.log`). Engine stays `436d5d8`; visible field/Logun remains open.

### Native height-table bounds (2026-11-08)

Mod003 `0x3e5bc0` retains the complete signed-height sample loop, `0x7fff`
sentinel skips, optional indirect object update and original integer bound stores.
The native six-site calculation supplies only the consumed column-Y scale from
the object's world basis. Temporary X/Z/W and the unused control read retire
with the temporary record separated from the complete object and output.
Other basis lanes and copied X/Z translations may contain opaque NaN-shaped
bits. Active subnormal/nonfinite/oversized basis values and unsafe aliases reject.

512 complete original CPU/RAM/FP callers over four modes pass, including
FTZ/DAZ, 256 bounded update calls, no-sample/degenerate/skewed bases, object-output
aliases, ordinary/work stacks and exact upper/lower examples. The zero-root
oracle initially admitted subnormal binary-search candidates as zero under DAZ;
the explicit zero case corrected the fixture, with production code unchanged.
Source mutation and executable-vector coverage guards pass. Actual seed-1 New
Game advances to the next bounds-transform boundary `0x3e7edc`
(`height-route.log`). Visible field and Logun remain unqualified.
All 59 rebuilt VP2S suites pass with the merged engine pin
(`owned-height-all-tests.log`, 196.87 seconds).

### Owned native handler stacks (2026-11-08)

BozoEngine [PR 75](https://github.com/TheBozos/BozoEngine/pull/75), source
`666aecb`, is merged as `436d5d8`. The fixed default callback arena was not
allocated by the game: its seventh slot overwrote a genuine VP2S heap block.
The block at `0x1fe7f80` initially had size `0x2070`, heap `0x549080` and magic
`0x4d655279`; callback prologues at `0x114240/0x1195e0`, SP `0x1fe7f60`,
then destroyed that header. Buffer ownership and menu-input hypotheses were
ruled out by the allocation/store trace and the same failure without later
menu presses. Temporary generated-header write observers were removed.

FreeHost now selects live declared thread stacks with a protected 128-byte
argument/home area and 16-byte alignment. Idle callbacks borrow the parked main
stack under the dispatcher's existing pseudo-handler priority. Missing ownership
or headroom rejects without consuming the callback. Explicit SP and recorded-host
stack conventions remain unchanged. All 48 engine suites pass locally; Windows
and Linux branch/PR CI `42480047225/42480053582` are green.
The merged main CI `42480380727` is also green on both platforms.

VP2S deliberately switches to a work stack at `0x2bf040`, preserving its RAM SP
in S1 until `0x2bf058`. The guarded port sites bracket those original scalar
assignments with the engine's checked per-frame `parkThreadStack` and
`resumeThreadStack`; callbacks use the parked RAM frame. Original CPU assignments,
object calls and work-stack bytes remain. Engine tests cover nesting, idle and
parked frames, explicit SP, bounds, exact return, queue retention and restart;
actual dispatcher scratch writes preserve the suspended frame and former heap
overlap region. The port kernel boundary/source suites pass (31.96 seconds).

An actual seed-1 New Game run now passes the strict allocation-lifetime failure
and reaches the next unported game boundary, `0x3e5ca4`
(`owned-stack-handoff-route.log`). No allocation check was relaxed. This is not
yet a visible field or Logun qualification.

### Native plane-contact projection and caller publication (2026-11-08)

The actual indirect call was measured at `0x1fe210` before qualification.
`0x1fbfb0` now computes its signed plane distance and corrected point from the
game plane/point records. The original scalar hit/miss branch and full point W
copy remain. Dead temporary YZW retire with the complete plane, caller point
record and output spans separated from the temporary frame. The measured
caller, attached owner, margin and output layout must match; no general caller
or unit-normal policy is inferred.

512 complete CPU/RAM/FP caller fragments execute the original indirect call,
point copy, contact-value increment and dirty flag: 224 hits, 188 misses and
100 fixed/missing-owner skips. Four modes, input/output/plane aliases, opaque
live W and exact +Z projection/contact examples pass. Skipped paths tolerate
unused opaque margins. Caller/setup/frame/domain rejection, source-word
mutation and executable-vector completeness pass. All three targeted suites
pass (`plane-tests.log`, 99.12 seconds). The fixture exits privately before the
next enclosing-loop branch; it does not qualify the whole physics loop.
All 58 rebuilt suites pass (`plane-all-tests.log`, 188.22 seconds).

Boundary errors now include the native hook, entry, caller and argument
addresses; asset range errors include address/size. Actual New Game reaches
the native allocation-lifetime hook at `0x118230`, caller `0x100b90`, with
`0x1fe7f80` and an out-of-range apparent size `0x1ca180`. The range check stays
strict while its original allocator/caller is investigated. No rendered field
or Logun qualification follows from this progress; BozoEngine is unchanged.

### Native point/segment distance (2026-11-08)

`0x211fb0` now derives typed projection, direction-length and squared-distance
values around its original scalar endpoint/interior selection and parameter
store. All 25 vector sites are bound. Dead temporary YZW words retire only
with complete 32-byte frame/input/output separation. The original parameter
store precedes final distance calculation, so parameter/source aliases reject
explicitly; unchanged inputs can then be read again without a vector bank.
Only the two audited scalar callers `0x1fc244/0x1fc4f0` qualify.

512 complete CPU/RAM/FP comparisons cover four modes, both return sites,
point/segment aliases, zero length, tiny products and opaque input W: 291
start clamps, 114 end clamps and 107 interior results. Exact examples check
distances 9/13 and fractions 0/0.5/1. Caller/frame/parameter/source/domain
rejections, per-word source mutation and executable-vector completeness pass.
All three targeted suites pass (`point-segment-tests.log`, 95.96 seconds).
Actual New Game advances to `0x1fbfbc`, the plane-contact helper. Engine
unchanged; visible field and Logun remain unqualified.

### Native collision position response (2026-11-08)

All 31 vector sites in `0x1fc030` now retire or publish game position records
directly. Original scalar fixed/free selection and 0.01/0.99 branches remain.
The game RAM coefficients still scale penetration and provide the threshold
fallback. Both reciprocal paths use the source's `1/parameter`, including the
first-position branch; no assumed physics correction replaces that equation.
Zero-division uses its signed finite maximum within the qualified result bound.
Pair positions snapshot before either store; each output W copies its own
original position exactly. Both-fixed cases use no numeric inputs.

Only `0x1fdf68/0x1fe024` and their original normal argument qualify. Active
inputs reject unsupported numeric domains and output bounds before publishing.
512 complete function comparisons cover four modes, fixed/free/other flags,
threshold neighbours, zero/negative parameters, position/normal aliases, exact
pair displacement and opaque live W. Invalid caller/setup/domain checks pass;
the unused both-fixed path tolerates opaque coefficients and scalar arguments.

The existing complete normal callers also continue successful `0x1fe000`
returns through the real `0x1fe008..0x1fe024` scalar argument setup and this
response. A private fixture exit follows that fragment; this does not qualify
the remainder of the enclosing physics loop. All three targeted suites pass
(`response-tests.log`, 93.20 seconds), including source-word mutation and vector
completeness. Actual New Game advances to `0x211fb8`, the point/segment distance
helper. BozoEngine remains unchanged; Logun remains open.

### Native collision-normal publication (2026-11-08)

`0x1fc5b0` retains the real segment-distance call, radius comparison, hit/miss
branch and scalar parameter/penetration stores. Its inline closest-point
difference and normalization now use typed XYZ records and the actual scalar
parameters. Validation runs at the first vector boundary, before scalar output
stores; the final publication recomputes from protected unchanged sources.
Scalar outputs overlapping those sources reject explicitly.

Only the two audited physics callers `0x1fdf24/0x1fe000` and their exact output
layout qualify. They feed the result to `0x1fc030`, whose source is guarded and
uses XYZ only. Unknown vector W retires without reconstruction; normal output
overlapping saved-frame or scalar-output spans rejects. This is a qualified
XYZ/preserved-memory-W contract, not original stale-bank padding equivalence.

512 complete CPU/RAM/FP caller comparisons over four modes exercise the real
segment helper, 223 hits and 289 misses, both return sites, zero/antiparallel
geometry, source/normal aliases and opaque input W. Exact samples check +Z
normal, parameter 0.5 and penetration 1. Caller/output/alias/domain rejection,
per-word source mutation and vector completeness pass; all three targeted
suites pass (`normal-tests.log`, 90.59 seconds). Actual New Game advances to
`0x1fc038`, the position-response consumer. Engine unchanged; Logun remains open.

### Native segment-distance terms (2026-11-08)

`0x2120a0` now derives ordered dot products, negative cross/projection terms,
the absolute determinant and the two unconstrained parameter numerators from
the two game origin/direction records. All 44 vector sites are bound; original
scalar parallel/nonparallel selection, parameter clamps, squared-distance
evaluation and ordered parameter stores remain compiled. No generic closest-
segment routine or host policy replaces those branches.

This contract admits only the two audited return addresses `0x1fc3dc/0x1fc5f4`.
They consume the transfer results as scalar words and overwrite integer
temporaries before any live packed use. Unused transfer lanes and temporary W
retire, rather than reconstructing stale bank data. Input and scalar-output
spans must be disjoint from the helper's temporary frame; active coordinates
and directions must be finite normal/zero values with magnitude at most 1e8,
bounding all dot-product and determinant intermediates. These are explicit
qualification limits, not evidence of original full-register padding equality.

512 complete scalar-function CPU/RAM/FP comparisons cover four modes, both
return contracts, parallel/antiparallel and zero-length segments, tiny products,
equal inputs and ordered parameter/input/output aliases. Binary-exact crossing
and clamped examples check squared distances 4 and 8 and their parameters.
Frame/domain/caller rejection and source-word/vector-completeness checks pass.
All 58 rebuilt suites pass (`segment-all-tests.log`, 175.03 seconds).
Actual New Game advances to `0x1fc628`, the following collision-normal block;
Logun remains open and BozoEngine is unchanged.

### Native collision-query endpoint preparation (2026-11-08)

`0x1fde10..0x1fde88` now prepares an origin and XYZ direction directly from
the two game position records. Flag 4 optionally transforms the part's local
offset by its owner's three basis rows and adds it separately to each endpoint
before subtraction. Both source W words survive exactly. All inputs are
snapshotted before the two original stores, retaining position/output aliases;
the following original integer copy remains compiled. No vector bank survives.

The fixture executes the original scalar branch, address setup and final copy
around the typed publication. 512 complete CPU/RAM/FP cases cover four modes,
optional offsets, scratch frames, source/output and basis/output aliases,
opaque W and a binary-exact direction sample. Invalid active inputs, overflowing
offset/direction bounds and destination mismatches reject without publication.
An initial fixture layout was invalid: seed 35 placed its pointer field and an
active matrix coefficient at `0x70003478`, overwriting that coefficient with
`0x001a0000`. This rejected correctly; the valid-domain cases now keep that
pointer outside the basis while retaining the intended output aliases.
All three targeted suites pass (`query-verified-tests.log`, 85.99 seconds),
including per-word source mutation and executable-vector completeness checks.

Actual New Game now reaches `0x2120ac`, inside the segment-distance routine
`0x2120a0`. This is runtime progress, not visible-field or Logun qualification.
BozoEngine remains unchanged.

### Native stiffness/timestep position-pair response (2026-11-08)

`0x1fc6d0` now shares the qualified typed pair geometry and simultaneous
position publication with the hard-pair response. Its original scalar CPU
code still reads target length, multiplies gain by timestep and selects the
fixed, symmetric or weighted correction. XYZ arithmetic consumes those actual
scalar weights; both position W words remain exact. Dead distance YZW stores
retire only with the same frame/position/constraint overlap rejection.

512 complete soft-pair CPU/RAM/FP cases join the 512 hard-pair cases across
four modes, fixed/weighted paths, aliases, zero distance and zero/negative
gain and zero/positive timesteps. Source-word mutation, executable-vector completeness and startup
checks pass (three suites, 130.54 seconds, `soft-pair-tests.log`). Actual New
Game advances to `0x1fde1c`, the collision-query geometry preparation in the
physics caller. Engine unchanged; Logun remains open.

### Native velocity record update (2026-11-08)

The `0x1fe8a8..0x1fe958` loop now computes its XYZ velocity from the two
separately scaled position products, then applies the original optional scalar
damping factor. W comes from the current-position record exactly; previous W
does not participate. The original scalar clamp/branch and post-store quaternion
cache copy stay compiled, including aliases that make the copy read the newly
published velocity. The coefficient's obsolete vector initialization retires;
empty loops require no numerical coefficient. Active unsupported inputs and
overflowing product/sum bounds reject before publication.

512 complete loop CPU/RAM/FP comparisons cover 1,792 records over four modes,
zero through seven entries, scratch records, positive/nonpositive/clamped damping,
zero/negative multipliers, tiny products, opaque live W and cache aliases.
Exact positive/negative damped samples and invalid-record/domain rejection pass.
Source/completeness and startup checks pass. Actual New Game advances to
`0x1fc6dc`, the stiffness-weighted position-pair response. Logun remains open.

### Native three-sine weights and nonlinear interpolation (2026-11-08)

`0x2150f0` retains its complete scalar argument, quadrant, parity and sign work.
The audited `0x9e8/0xa18/0xa78` game programs are lifted as typed reduction and
polynomial equations; their leading term uses the pre-reduction scaled argument.
Coefficients come from the game's initialized EE record and must match these
guarded instruction literals. No program, vector return bank or status is replayed.

The original scalar arguments survive this helper in FPRs. The nonlinear
`0x2151d0` consumer derives three sine weights directly from them, applies the
original sign and division by the third sine, then its inline normalization.
Quadrant XYZ stores remain; unused control writes and dead temporary W retire.
Complete caller-operand/coefficient spans reject overlap with the helper frame,
protecting that narrow liveness proof. Other standalone return contracts stay
explicitly unsupported. These checks model that retirement, not original bank
padding or whole-game RAM equivalence.

512 complete nonlinear callers cover both hemispheres, four modes, scratch
records and input/output/weight-buffer aliases. 384 complete helper cases check
quadrants/signs, ignored W, unchanged control-read GPRs and full CPU/RAM/FP.
65,536 triple polynomial comparisons add 196,608 scalar sine outputs in the
intended small-angle domain. Coefficient/range/frame/return-contract rejections,
source-word mutation guards and executable-vector completeness pass. All 58
rebuilt suites pass (`three-sine-all-tests.log`, 171.35 seconds).
Actual New Game advances to `0x1fe8b0`, the velocity update. Logun remains open.

### Native near-angle quaternion interpolation (2026-11-08)

The near-angle path in `0x2151d0` now reads the original scalar weight pair and
both full quaternion records, forms the selected add/subtract blend and applies
its inline four-component normalization. Caller rounding and ordinary ordered
sums remain; the common microcode normalizer has a different sum policy and is
not substituted. Zero-length reciprocal behavior remains original. Saved scalar
call/weight/sign contracts and conservative active-domain bounds are checked.

512 complete callers execute the real scalar dot product, newly native acos,
hemisphere/angle selection, weights and epilogue. 256 exercise negative dots.
Another 512 record cases cover source/output/weight-buffer aliases, scratch
records, zero blends, tiny products and ignored weight ZW, over four modes.
Whole CPU/RAM/FP, source/completeness and startup checks pass. Explicit full
caller tests stop both nonlinear paths at their bounded sine-weight helper;
unsupported return contexts, sign/weight records and active inputs reject.
Actual New Game reaches that helper at `0x215104`. Logun remains open.

### Native inverse-cosine polynomial (2026-11-08)

All 104 vector sites in `0x214e40` now retire or publish typed scalar polynomial
results from the game's own initialized coefficients. The original integer
endpoint/tiny-input branches, input publication, positive-root bit truncation,
scratch stores and scalar return remain. Small, negative-large and positive-large
polynomials retain their original operation order. The positive path publishes
its root, lets original CPU code truncate it, then checks that split word before
final publication. XYZ coefficient payloads stay unchanged. Frame/coefficient
overlap and unsupported coefficient/divisor domains reject; no register bank,
status or library-acos substitution is provided.

1,024 complete caller comparisons cover whole CPU/RAM/FP, four rounding modes,
DAZ/FTZ controls, normal/scratch stacks, branch edges, tiny inputs and signed
out-of-range/NaN endpoint bit patterns. 65,536 additional scalar comparisons,
std::acos error checks, exact CPU split-root stores, all-site reach, input-domain
rejections, source/completeness and startup checks pass. Actual New Game advances
to `0x2152b4`, the near-angle quaternion interpolation branch. Logun is open.

### Native constraint/joint quaternion composition (2026-11-08)

`0x1fcdfc..0x1fce30` now snapshots both full quaternion records and computes
correction times joint, retaining the original XYZ cross/sum ordering and
W subtraction order Z, Y, X. All four components participate; no normalization
or inherited component is introduced. Original publication/callback code stays.
Unqualified inputs, ABI mismatches and conservative overflowing bounds reject.

512 direct CPU/RAM/FP alias cases cover four modes, ordinary/scratch records,
identical inputs and RAM aliases, tiny products and signed zeros. The exact
noncommuting sample `(1,2,3,4)*(5,6,7,8)=(24,48,48,-6)` checks orientation and
computed W. The 512 angular caller fixtures now continue through composition
when their original scalar branch selects rotation; both construction and
composition reach assertions pass. Private exits bound these fixtures before
the callback, so its independent behavior remains outside this increment.
All 58 rebuilt suites pass (`joint-quaternion-all-tests.log`, 195.98 seconds).
Actual New Game advances to `0x214ea8`, the inverse-cosine helper. Logun is open.

### Native angular-constraint quaternion construction (2026-11-08)

The following `0x1fcdb0..0x1fcdf0` operation now constructs its full quaternion
from the typed normalized directions and cosine. Cross-product order, the
original absolute square root/zero-divisor policy and literal half coefficient
are retained. The cosine/threshold/temporary ABI is checked. No inherited
register component supplies any output; unsupported cross/coefficient/axis
overflow rejects before publication.

The 512 angular fixtures now retain the actual scalar aligned/rotation branch
and continue through quaternion publication when selected. Independent scalar
math compares all four components, whole CPU/RAM and host FP over four modes,
including opposite, perpendicular, zero and tiny positive/negative-cosine cases.
Explicit branch/publication reach, cross orientation, stale cosine/ABI and
overflow rejection checks pass. Source/completeness/startup checks pass too.
Private exits bound the fixture before joint composition/after the aligned
branch; neither later callback nor the whole solver is claimed qualified.
Actual New Game advances to `0x1fcdfc`, joint quaternion composition. Logun is open.

### Native angular-constraint cosine (2026-11-08)

The `0x1fcd08..0x1fcdac` block now transforms two points with implicit weight
one, normalizes their XYZ directions and computes their ordered cosine from
typed matrix/point records. Its scalar threshold consumer remains original.
Unconsumed W arithmetic and the temporary cosine record's dead YZW stores
retire. Complete external object/group/point spans reject overlap with the
caller frame, protecting that liveness proof. Active numerical overflow and
unsupported input domains reject without publishing a result.

512 generated-fragment comparisons cover whole CPU/RAM/FP over four modes,
ordinary/scratch records, arbitrary ignored W data, aligned/opposed/perpendicular
and zero directions, and tiny vectors. The original zero-length reciprocal
policy remains: a finite cosine outside the usual geometric range is retained,
not clamped. Exact axis cases and independent scalar arithmetic pass, as do
source guards, fixture vector completeness and startup. Actual New Game
advances to `0x1fcdb0`, the subsequent quaternion construction. Logun remains open.

### Native transposed rigid-inverse translation (2026-11-08)

`0x216d60` retains its scalar destination clear, sequential translation loads,
integer transpose, final negations and epilogue. At `0x216e04` its qualified
shared record operation reads the actual post-alias output matrix and temporary
translation. Output/temporary overlap rejects because the original arithmetic
read the temporary before the transpose. Arbitrary temporary W survives exactly;
only the live 3x3 basis and XYZ translation participate in arithmetic.

512 complete helper CPU/RAM/FP comparisons cover four modes, in-place and
partial aliases in both directions, ordinary/scratch records, opaque fourth-row
data and temporary W. A nontrivial exact sample checks the transpose orientation
and all three final negative translation components. Rejection, complete source
guards and startup pass. The angular caller's obsolete half-literal vector
initialization retires without publishing state; its still-unported consumers
remain explicit boundaries. Actual New Game advances to `0x1fcd08`, its
transform/normalization/cosine block. Logun remains open.

### Native box-local point and return transforms (2026-11-08)

Three further full-weight copies (`0x1fbdf0`, `0x1fbe90`, `0x1fbf9c` stores)
now use the qualified matrix/vector operation with their audited scalar ABIs.
All input weights and output components remain live. Inputs snapshot before
each store; the return transform reads the actual matrix after preceding
clamp/output alias effects. Original scalar XYZ clamping, margin comparisons,
conditional return transform, full output copy and epilogue remain unchanged.

512 fragment cases extend full-transform overlap/rounding qualification, and
512 complete clamp callers compare whole CPU/RAM/FP with independent scalar
arithmetic. These cover source/output/matrix aliases, four modes, computed W,
both clamped and unchanged branches and exact identity-matrix boundary cases.
The fixture-wide vector binding completeness check, source guards and startup
pass. Actual New Game advances to `0x1fcb7c`, the angular-constraint caller's
half-coefficient setup. Logun remains open.

### Native constrained position-pair adjustment (2026-11-08)

`0x1fc860` retains its fixed-object branches, scalar weight setup, separation
and correction coefficients. Native record operations compute distance and
both corrected positions, snapshotting both before their ordered stores. These
stores precede the next dispatch checkpoint, including the symmetric delay slot.
Live position W payloads are retained exactly. Only the distance X word is live
in the temporary frame; its dead YZW stores retire. Position/constraint/frame
aliases that would invalidate that proof reject. No inherited vector data or
control state is reconstructed. Unqualified active inputs and bounds reject.

512 complete caller cases compare whole CPU/RAM/host FP with independent scalar
arithmetic over four modes, symmetric/weighted/fixed branches, zero distance,
overlapping positions/constraint records, scratch memory and opaque W payloads.
The scalar reference models the explicit dead temporary-store retirement too;
this does not claim equality to the original discarded YZW stack bytes.
An exact binary sample moves positions zero/eight to two/six at separation four.
The first fixture attempt had no native bindings for this span and is invalid;
its results were discarded. Explicit audited bindings and a generator-wide
executable-vector completeness check now prevent that fallback test path.
Native numerical, source and startup checks pass. Actual New Game advances to
`0x1fbe6c`, a box-local point/clamp transform. Logun remains open.

### Native motion update across its scalar setter (2026-11-08)

The computed branch of `0x1fc9e0` now lifts its position/gravity/acceleration/
damping calculation from the actual game records. Original scalar branches,
coefficient setup, callback, final store and epilogue remain. A typed position
result belongs to the caller frame between calculation and publication; there
is no vector bank, accumulator, control state or microprogram dispatch. Position
W remains the original input payload. Active unsupported numerical domains reject.

The live callback is gameplay-overlay `0x3749f0`: five unchanged scalar words
mark its object dirty and copy the supplied position. Admission checks the
actual selected compiled function, not its numeric address alone. Other
callbacks remain explicit boundaries until audited. The result snapshot matters:
the setter can alias and modify the motion record before final publication.

512 complete generated caller comparisons cover all eight optional-force
combinations over four modes, ordinary/scratch records, ignored W payloads,
acceleration/velocity aliases and self-aliasing callbacks. The fixture executes
the unchanged scalar setter, privately relocated without PC-relative words;
its arithmetic reference uses independently ordered scalar operations. Whole
CPU/RAM/FP results match. Nested-frame ownership, duplicate/wrong/stale
publication and active-domain rejection checks pass. Source guards cover the
whole caller and setter. Actual New Game advances to `0x1fc86c`, a constrained
position-pair adjustment. Visible field rendering and Logun remain open.
All 58 rebuilt Bozo suites pass (`motion-all-tests.log`, 155.59 seconds).

### Native three-weight object transforms (2026-11-08)

Four identical blocks ending at `0x1fb200`, `0x1fb318`, `0x1fb448` and
`0x1fb640` now call the qualified shared linear-vector operation. XYZ weights
produce all four output components. Input W is ignored only where it does not
also alias a consumed basis component. Inputs are captured at this separate
block, after any preceding four-weight store. Caller rounding, intermediate
tiny-result reduction and conservative active-domain rejection remain.

2,048 generated-block comparisons cover four copies, four rounding modes,
scratch records, matrix/vector/output overlaps, non-float ignored W payloads,
tiny products and a computed output W of eight. The preceding 1,536 full-weight
cases now also cover matrix/vector input overlaps. Whole CPU/RAM and host FP
results match independent scalar arithmetic; source guards and startup pass.
Actual New Game advances to `0x1fca90`, in a branched motion update with a
virtual callback before position publication. Logun remains open.

### Native four-weight object transforms (2026-11-08)

Three identical blocks ending at `0x1fb418`, `0x1fb610` and `0x1fb8a0`
now call the qualified shared matrix/vector operation. All four input weights
and all four output components matter. Inputs are snapshotted before the store;
caller rounding and intermediate tiny-result reduction are retained. Active
nonfinite/subnormal inputs and overflowing bounds reject without publication.

1,536 generated-block comparisons cover all three copies, four rounding modes,
ordinary/scratch records, matrix/output and vector/output aliases, tiny products
and a nontrivial computed W. Whole CPU/RAM and host FP results agree with
independent ordered scalar arithmetic; source mutation guards and startup pass.
Actual New Game advances to the separate three-weight transform `0x1fb624`.
These are numerical/launch checks; visible field rendering and Logun remain open.

### Native paired point/direction records (2026-11-08)

`0x1fb768..0x1fb7a0` now calls the qualified shared point/direction record
operation: the point uses all four weights, the direction uses XYZ weights,
and both results calculate all four components. Matrix and both input vectors
are snapshotted; both results are completed before storing point then direction.
This preserves overlapping input/output behavior without inherited vector data.
Original caller rounding and tiny-result reduction remain. Active nonfinite or
subnormal lanes and overflowing bounds reject; direction W is ignored only
where it is genuinely not shared with an active matrix/point lane.

512 alias cases compare whole CPU/RAM against independently ordered scalar
arithmetic over four modes. Another 512 complete generated caller cases retain
the virtual-call site, dirty/cache flags, integer transpose, cached copies and
epilogue, including both calculation and cache-hit paths. A bounded update
contract mutates the input records/flags before those original consumers; it
does not qualify the independent callback implementation. Rejection, source
guards and startup pass. Actual New Game advances to four-weight transform
`0x1fb5ec`. Logun remains open.

### Native column-layout rigid inverse translation (2026-11-08)

`0x216cb0` retains its complete original scalar clear and transpose. Its final
native operation reads the resulting output basis and the source translation
as they exist after those writes, then uses the already-qualified shared
`rigidInverseColumnTranslation` calculation. This preserves overlapping-record
behavior and copies the live source W payload exactly; it does not preserve an
arbitrary destination W or use inherited vector data. Original caller rounding
is retained. Invalid active numerical lanes and unrepresentable bounds reject.

512 complete CPU/RAM helper comparisons cover in-place/partial aliases, four
modes, ordinary/scratch records and arbitrary W payloads, including NaN-shaped
bits. The inverse-selector fixture now executes this actual compiled helper in
its 256 rigid cases; only its general-inverse alternative remains a bounded
test contract. Arithmetic, full source-mutation guards and startup pass.
Actual New Game advances to paired point/direction transform `0x1fb768`.
Logun remains open.

### Native inverse-selection axis lengths (2026-11-08)

The `0x248560` caller now computes three basis-column lengths directly from
its world matrix, then publishes `abs(length-1)` for the original scalar epsilon
comparisons. Original flag writes and rigid/general inverse calls remain.
The unused control transfer retires. Only XYZ is live in the temporary record;
the inherited fourth-lane store retires because no scalar consumer reads it
before frame release. Object/frame overlap rejects to preserve that liveness
proof. This is a narrow dead-store retirement, not a destination-W rule for
published game records or a reconstruction of inherited vector data.

512 complete scalar caller comparisons use independent integer products/sums,
root and subtraction: 256 choose each inverse contract, across four modes,
thresholds, degenerate/skewed/unit bases and ordinary/scratch records. The test
inverse leaves are bounded record contracts, so this qualifies selection/ABI,
not either inverse implementation. Native vector state and the dead temporary
word remain untouched. Invalid records, aliases, nonfinite/subnormal basis data
and overflow reject. Caller and offline numerical source guards plus startup
pass. Actual New Game takes the rigid inverse and stops at `0x216d34`.
Logun remains open.

### Optional editable-model probe admission (2026-11-08)

The first field model submission exposed a legacy heuristic: `object+0x630`
was probed as a pointer without checking its RAM extent. Original code also
uses that location as an inline record; actual object `0x9a2060` contains
float bits `0x3f7ffffe` there. Native capture now admits only an aligned complete
RAM header through known game RAM aliases, then applies its existing model
header identity check. This leaves non-model record data inactive while retaining
real editable geometry. Error diagnostics include the object, address and source
location; no transport or graphics-address interpretation is introduced.

384 expanded model captures cover valid copy aliases, invalid/non-model values,
truncated/unaligned and mismatched headers, geometry/skinning/colour, whole RAM
preservation and snapshot lifetime. Model and startup suites pass. Actual New
Game advances to `0x248570`. The partial GPU capture has 155 queued batches /
4,683 vertices but measured RGB means zero: visible field rendering and Logun
remain unqualified.

### Native model/global parameter combination (2026-11-08)

The original scalar branch block `0x23c240..0x23c2d0` retains its `+0x518`
priority over `+0x517`. Native operations either multiply `+0x310` by the
model's `+0x7e0` record, or multiply `+0x3c0` / `+0x390` by that model record
then add `+0x310` with the original truncated reduction. Inputs are captured
before the original stack output, including aliases. Producer ABI, numerical
domain and product/sum bounds remain guarded.

512 whole CPU/RAM cases pass independent integer arithmetic across all flag
combinations and four modes, including cancellation, tiny products, overlapping
inputs/output and mutation-free rejection. Bone/record, source-guard and startup
suites pass. Actual New Game now passes this calculation and reaches native
model submission, where an optional working-model probe reads a non-RAM value
as an address. That resource probe is under investigation; Logun remains open.

### Native camera matrix scale (2026-11-08)

The two `0x20f240` / `0x20f280` blocks read their own ordinary source matrix
(`+0xd0` or `+0x150`) and scale record through `fp`. Native arithmetic scales
each complete column by its corresponding coefficient into `+0x1d0`.
All 16 source components and four coefficients are captured before publication,
including scale/source/output aliases; no inherited vector state supplies data.
Original scalar source selection, branches and continuations remain compiled.

1,024 whole CPU/RAM block comparisons pass independent integer products, both
branches, all four modes, signed zeros, tiny products, ordinary/scratch records
and overlapping coefficients. Invalid producer pointers, NaN/subnormal inputs
and overflow reject without mutation. Actual New Game advances to model/global
parameter composition at `0x23c2bc`. All 58 rebuilt Bozo suites pass, including
the expanded visibility snapshot and all downstream consumers. Logun and
rendered field parity remain open.

### Native four-plane angle classification (2026-11-08)

The remaining `0x220c30` branch consumes four further frustum origins/normals
(`6..9`) and the sphere captured before the original virtual callback. Native
code computes the original ordered plane distances minus radius, then returns
the caller's `0x00`/`0x80` classification directly at `0x220c74`. It does not
construct a vector register, status bank, sticky state or timing result. The
original scalar draw-list construction and visibility-byte store remain.

The input sphere is now an immutable part of the per-invocation snapshot. Both
the source sphere and live camera records may change without changing that
classification. Duplicate calculation, result consumption before publication,
wrong object/source and consumption after release reject. Original caller and
the complete offline angle algorithm range are fingerprinted.

1,620 independent axis-plane geometry cases plus signed-zero cases pass across
four modes. All 256 original scalar CPU/RAM comparisons now complete, including
150 angle branches previously stopped before the unported call. Existing 5,488
sphere geometry cases remain. Lifetime, source mutation, arithmetic and startup
checks pass. Actual New Game advances to camera matrix scale `0x20f288`.
Logun and rendered field parity remain open.

### Native model colour/alpha product (2026-11-08)

Mod003 `0x43d280` multiplies its ordinary `+0xd0` / `+0xe0` four-component
records into the original stack temporary. The original scalar loop retains
its optional flag update: type `0x110` consumes W at `+0x874`; other nodes
receive the complete record at `+0x560` before their original virtual update.
Native calculation snapshots both inputs and preserves truncated products,
signed zeros and tiny-result reduction. Nonfinite/subnormal inputs, overflow
and a mismatched producer ABI reject before CPU/RAM mutation.

512 complete original caller CPU/RAM comparisons pass against independent
integer products, covering empty/populated lists, both consumer branches,
retained/replaced flags, output/source overlap, tiny products, stack locations
and four host modes. Iterator and virtual methods are bounded software test
contracts; this does not qualify their independent implementations or rendering.
The real route retains those original methods and advances to the separate
four-plane visibility test at `0x220c30`. Arithmetic, source-guard and startup
suites pass. Logun and rendered field parity remain open.

### Enclosing-object distance caller (2026-11-08)

Mod003 `0x37f994..0x37f9b4` uses the qualified XYZ length operation with its
`t2` input / `t1` output ABI. Original scalar subtraction, temporary copies,
radius addition and maximum comparison remain. 256 extra whole CPU/RAM cases
exercise all four rounding modes and both stack locations, including both
comparison outcomes; total distance coverage is 1,280 cases. The fixture needs
enough scratch-stack space for its original `SP+0x100` store. Source-guard,
arithmetic and startup suites pass. Actual New Game now reaches component
product `0x43d2a0`. Logun and rendered field parity remain open.

### Native box-to-sphere builder (2026-11-08)

Mod003 `0x37fa30` keeps its original scalar setup, midpoint/extent stores and
return ABI. Its vector block now derives the sphere directly from the box's two
corner records. XYZ midpoint uses the original truncated sum/product; radius
retains `squaredLength * (1 / sqrt(squaredLength))`, including the zero-size
case. This differs numerically from replacing the radius with a direct square
root. Corner W payloads are not consumed. The scalar extent writes after native
sphere publication remain compiled with their original rounding behavior.

512 complete CPU/RAM builder cases pass an independent integer product/signed-sum,
root and reciprocal oracle across four modes, signed zeros, identical/reversed
corners and ordinary/scratch records/stacks. Wrong output/coefficient, NaN and
overflow reject before CPU/RAM mutation. The overflow negative case found that
round-toward-zero can return finite `FLT_MAX`; explicit pre-product/sum bounds
are required, rather than `isfinite` alone. All targeted arithmetic, source-guard
and startup suites pass after that correction. Actual New Game advances to
distance block `0x37f994`. Logun and rendered field parity remain open.

### Setup-object distance caller (2026-11-08)

Mod003 `0x382020..0x382040` now uses the qualified XYZ length arithmetic
with its own `a0` input / `v1` output record ABI. Its original scalar position
lookup, subtraction, stack construction and object distance-field store remain.
256 additional whole CPU/RAM caller comparisons pass across four rounding modes
and both stack locations; total field-distance coverage is 1,024 cases. Source
mutations across the new caller reject, and field-distance, signature and startup
suites pass. Actual New Game advances to bounding-sphere builder `0x37faa0`.
Logun and rendered field parity remain open.

### Original bounded string comparison restored (2026-11-08)

The export metadata omitted main `0x134b60..0x134d18`, reached by the field
loader at mod003 `0x43cd0c`. A source-guarded function extent now compiles this
original CPU routine unchanged. There is no new library override or engine
compatibility path. A private standalone fixture verifies all 16-by-16 byte
alignment pairs with 64 bound/terminator/difference patterns: 16,384 cases,
including high bytes and the exact unsigned-byte difference. No device/library
call or vector-unit operation is allowed. Actual New Game now passes that call
and reaches another position-distance block at mod003 `0x382020`.
Logun remains open.

### Native position-pair distance (2026-11-08)

`0x1fedd4..0x1fedfc` now reads its two position records directly, applies the
original truncated subtraction, XYZ squares/sum and root, and writes the original
temporary record. Y/Z squared intermediates and the first record's untouched W
payload remain. The scalar record lookup, index advance and final distance-field
store remain compiled. No vector or status state is read or produced.

512 additional whole CPU/RAM cases compare the retained scalar lookup/store
against independent integer arithmetic, including cancellation, signed zero,
opaque W payloads, input/output aliases, both stack locations and four rounding
modes. Combined bone/distance, source-guard and startup checks pass. Actual New
Game advances to frame 1486 and a missing compiled bounded-string comparison
at `0x134b60`, called by mod003 `0x43cd0c`. Logun remains open.

### Native model bone matrix records (2026-11-08)

The original scalar loop `0x2371dc..0x2372d0` now produces bone matrices from
the root inverse on its stack, current bone records, and immutable bind matrices.
The native operation performs the original two ordered compositions, preserves
the untranslated fourth column, then transposes with the original zero/one
arithmetic. Publication occurs at the original output stores. The scalar loop,
buffer selector and buffer cursors remain compiled; no VU register bank or
previous vector result supplies an input. Source/output overlaps reject because
the original loop pipelines a later input before the preceding output store.

512 complete scalar-loop CPU/RAM comparisons pass against an independent integer
product/signed-sum oracle across 1–11 bones, both buffers, four rounding modes,
signed zeros and normal/scratch stacks. Invalid index/buffer, source aliases and
nonfinite input reject without CPU/RAM mutation. Source guards cover the original
caller and both offline-read math program ranges, including the second MPG header
offset; no such bytes are parsed at runtime. Actual New Game now passes this
dependency and stops at distance calculation `0x1fedd4`. All 57 rebuilt Bozo
checks pass, including startup and the resource lifetime increment. Logun remains open.

### Bespoke FIS resource publication (2026-11-08)

The type-3 producer was mod003 `0x447af0`, class `0x165b40`: a texture
resource, not geometry. Actual completed decoded part 0 has disc provenance
`e408e4a0`, FIS identity `JOHN:272b`; its 256-square atlas already exists in
the offline conversion. Native publication reads only the ordinary FIS identity
and completed file provenance, then owns the immutable asset by game object.
The original decoder, allocation/free, descriptor-building CPU code and two
software waits remain. Both obsolete upload calls now invoke the real
`0x4479e0`/`0x21c9a0` callback after successful publication. No runtime
descriptor input, device job, status response or IRQ is constructed.

Loader entry and destructor entry release the live image association. Failed
reloads cannot retain a previous image; held native assets survive source frees.
64 complete CPU/RAM loader comparisons cover success/failure, prior allocation
release, both source identities, stack locations, nested resumes, retained waits
and original draw/scene completion. The fixture uses the actual privately decoded
FIS for scalar construction with synthetic native texture identities; decoder
and heap dependencies are bounded contracts, not a new decoder qualification.
Additional checks reject missing/wrong-part provenance, unknown keys and wrong
queue ownership before CPU/RAM mutation. Resource, existing texture publication
and source-signature suites pass. The actual New Game route now passes the old
`0x123220` boundary and stops at unported math `0x2371e8`. Logun remains open.

### Native flat scene fades (2026-11-08)

Class `0x161230`, mode 0, now captures the original `0x3d3660` builder's scalar
rectangle arguments at `0x3d38d4`, before packing. Its source dimensions,
colour and depth become an immutable native rectangle, using the separately
verified ordinary alpha blend (offline table entry 2). Other modes/flags reject.
Destruction releases the live association and rejects an in-flight publication.

The exact 96-byte original writer range stays owned through compiled flush
bookkeeping; extra content rejects. Compiled `0x3d34e0`/`0x21c9a0` completion
then runs, with verified epilogue padding represented in static metadata.
No packet input, device job or invented completion is used.

64 new whole CPU/RAM cases retain the entire original builder, original solid
rectangle helper, flush and real completion. They verify native vertices,
colour/alpha/depth, source sizes, both passes, nested resumes, unsupported modes,
extra content and destruction/reuse. Combined writer coverage is 304 cases;
font/writer, rectangle, signature and startup checks pass. Actual New Game
passes the fade and next rejects graphics service `0x123220`, called while
processing a pending type-3 queue entry. Its producer is being traced.
Logun remains open.

### Empty child-writer lifetime and real completion (2026-11-08)

The empty class `0x1653d0` builder emits one state entry and no geometry. Its
draw now owns a guarded 32-byte writer range through the original CPU flush;
extra content or populated children reject. Native materials own that state.
The original writer cursor stores remain, followed by compiled `0x207580`
and `0x21c9a0` completion. Only the transport enqueue retires; no completion
bit is invented. Relocated epilogue instructions use verified padding and the
static function extent explicitly includes them.

Another 64 full CPU/RAM flush/completion comparisons exercise both scene
passes, nested resumed notifications, rejection and released leases. The test
driver now resumes outer compiled callers after a paused nested completion.
The numerical rounding fix materializes four volatile scalar components:
MSVC cannot directly return a volatile `__m128`. The MSVC port build passes;
the independent native rounding comparisons are retained. All 55 rebuilt Bozo
checks pass, including the shared normalization and complete writer lifetime.

Actual New Game reaches a distinct flat fade writer (class `0x161230`, alpha
`0x80`, 512-square bounds) at `0x3d3648`. Logun remains open.

### Empty child-projection setup (2026-11-08)

Actual common `0x2076a0` was called for class `0x1653d0` with child-list next
equal to its own head (`object+0x90`). Its scalar loop invokes no child and
stores no result from the vector matrix setup. Only this guarded empty path
retires its four vector loads and microcall; no vector environment is recreated.
Any populated list or other class still rejects. Scalar matrix preparation,
writer construction and the empty loop remain compiled.

64 cases check complete CPU/RAM preservation at all five sites, and rejection
of a populated list. Math, signature and actual startup suites pass. Actual New
Game passes this setup and next rejects its writer flush from `0x2075c8`.
That state-only writer's lifetime/completion is the next task; Logun is open.

### Field debug-font state-only publication (2026-11-07)

Mod003 `0x3d93f4` now attaches its debug-font flush to the same typed atlas,
writer range and lifetime checks as the existing menu caller. Only the already
accepted constructor's state prefix is admitted: appended glyphs/background
still reject. Original scalar flush/bookkeeping remain, with no device job or
fabricated completion. The initializer/flush CPU/RAM fixture now exercises both
caller register conventions; font, signature and startup suites pass.

Actual New Game passes this prefix-only writer and next rejects a separate
child-projection matrix setup at common `0x207720`. Logun remains open.

### Native camera-position distance (2026-11-07)

Mod003 `0x37b500..0x37b578` retains its scalar subtraction and publishes the
same audited displacement-length record at `0x37b568`. The original scalar
store to camera field `+0x33c` remains. Another 256 complete original/adapted
CPU/RAM consumers pass in four rounding modes, including zero, W payloads,
scratchpad stacks and the actual field store. Combined distance coverage is
768 cases, with 256 inline rotations and 512 independent row-dot callers.
Actual New Game next rejects a debug-font writer flush from `0x3d9400`;
Logun remains open.

### Native field row-dot transform (2026-11-07)

Mod003 `0x410df0` now reads its complete matrix/vector CPU records and publishes
the four row-dot results at the original destination. Reduction order is
`XYZW`, `YXZW`, `ZYXW`, `WYZX` respectively; a generic matrix multiply would
change rounding order. Inputs are copied before output, preserving aliases.
No inherited matrix/vector state is supplied to the adjacent unported helper.

512 whole CPU/RAM callers compare with independent integer significand products
and signed aligned sums in all four rounding modes, with cancellation, signed
zero, scratchpad matrices and output overlapping each input. The combined suite
also retains 512 distance consumers and 256 inline rotation callers. Actual New
Game passes and next rejects another distance producer at `0x37b548`.
Logun remains open.

### Native field-object inline rotation (2026-11-07)

Mod003 `0x379228..0x37928c` retains its selected-quaternion copy to object
`+0x190` and scalar identity fourth-row construction at `+0x1f0`. The already
qualified quaternion-matrix calculation now publishes the first three rows
directly to `+0x1c0`; its unused control read leaves CPU state untouched.

256 additional whole CPU/RAM caller comparisons cover all four rounding modes,
scratchpad stacks, nonunit inputs and signed zero, alongside the existing
512 distance consumers. This qualifies the caller boundary using the separately
qualified numerical API. Actual New Game passes and next rejects the matrix
record/vector helper at mod003 `0x410df0`. Logun remains open.

### Native movement displacement distance (2026-11-07)

The next reached mod003 site `0x3c5d58..0x3c5d78` uses the same audited distance
equations, with a different scalar displacement builder. It now publishes
directly from that builder's CPU temporary. Its original zero/nonzero comparison
and update of movement flag `+0xbc` remain compiled.

The combined distance fixture now passes 512 full CPU/RAM cases, including
another 256 complete movement consumers, exact zero, nonzero displacements,
other-flag-bit preservation, W payload bits and all four rounding modes. The
oracle preserves its own host FP state during binary search through subnormal
candidates; outgoing CPU FP state is still compared exactly. Actual New Game
passes this site and next rejects inline quaternion-to-matrix `0x379234`.
Logun remains open.

### Disabled frame-filter lifetime (2026-11-07)

The original `0x25aa40` builder branches directly to its epilogue when `+0xaf`
is zero, before reading format, source or reduction mode. Native capture now
invalidates an older enabled snapshot and publishes an owned empty result for
that branch. Submission still checks pending scene ownership and executes the
real original completion; no frame copy or reductions are drawn. Re-enabling
requires a newly completed builder and cannot reuse the empty result.

256 enabled plus 256 disabled snapshot/lifetime cases pass without CPU/RAM
writes, including ignored inactive mode/source fields and stale-state rejection.
Actual New Game reaches the next vector distance use at mod003 `0x3c5d58`.
Logun remains open.

### Scaled source coordinates and display fields (2026-11-07)

The native composition guard incorrectly required scaled source size to equal
display size. The game's source-scale setter `0x117b00` changes source scales
independently; `0x116780..0x1167bc` records one or two field heights according
to video mode. The guard now checks each display view against that unscaled
base and field factor, while native Screen retains the scaled coordinate span.
The renderer already maps that span directly to its output viewport. No field
copy or hardware surface is reconstructed.

128 original/adapted composition CPU/RAM cases cover both field factors,
identity/gameplay scales, pair selection, resumed waits and lifetime; invalid
dimensions/field pairs still reject. Composition, signature and actual startup
suites pass after correcting an initial assumption caught by the startup test.
Actual New Game passes and next rejects frame-filter object `0x155d50` with
its enable flag zero. This is not a rendered field or Logun parity claim.

### Native field-loop pacing ownership (2026-11-07)

Mod003's field loop now retires only timer0 HBLANK-mode setup at `0x3d9238`
and the paired counter reset at `0x3d95b0`. The loop has no timer-register
read; its actual pacing/query calls remain through already ported `0x11f5a0`
and `0x11f590`. Event waits, UI work and the field update remain compiled.
No counter or completion value is provided. Guard mutations, native frame-event
fixtures, field distance and startup checks pass (four targeted suites).

Actual New Game passes the timer setup and reaches a distinct source-frame
layout guard: logical source `512 x 512.95996`, display fields `640 x 224`.
Scaled source-to-display composition is being traced; Logun remains open.

### Native field position distance (2026-11-07)

Mod003 `0x378908..0x3789c8` retains its scalar position subtraction, temporary
copies and object-field consumers. The vector distance tail publishes directly
from the completed CPU displacement record at `0x3789a0`. The native calculation
uses the game's truncated product/sum/root order; Y/Z squares and the untouched
W bits are preserved in the temporary without any vector state.

256 full CPU/RAM cases compare the original scalar builder and consumers with
an independent exact-product/sum and binary-search-root oracle, in all four
rounding modes and with scratchpad stacks. Actual New Game passes this routine
and next rejects a timer-mode write at mod003 `0x3d91f0`. Logun remains open.

### Native axis-angle quaternion normalization (2026-11-07)

Common `0x215640` retains its scalar sine/cosine call and XYZ products. The
completed quaternion at the original destination is normalized directly at
`0x2156b0`; the unused control read supplies no invented status. No vector
register state or microprogram is used.

An independent scalar oracle caught a one-ULP error: GCC placed the final
multiply after restoring MXCSR. Materializing the result inside the rounding
guard fixes that ordering; strict rounding compilation is enabled for the
native math translation unit. 256 complete CPU/RAM cases cover four rounding
modes, signed zero, nonunit axes, source/destination aliasing and scratchpad
records/stacks. Sine/cosine is a shared bounded dependency in this fixture and
has its own original-builder qualification. The fresh actual route passes this
helper and next rejects mod003 distance calculation at `0x378980`.
All 54 rebuilt Bozo checks pass after the shared normalization change.

### Retired physical field-buffer fill transport (2026-11-07)

Mod003 `0x3d5670` fills a 256 KiB EE buffer and uploads it repeatedly to physical
graphics memory. Native rendering has no such memory destination: native frame
and auxiliary targets initialize their own colour/depth/stencil. The specific
upload and its two sync calls retire; allocation/failure, CPU fill, descriptor
construction, visibility flushes, game cache reset and free remain compiled.
No image owner, transfer acknowledgement or completion bit is invented.

32 original CPU cases check allocation failure, all 262,144 filled bytes,
exact descriptor/visibility counts and reset-before-free lifetime. Physical
upload/sync and device I/O reject in the fixture. Actual New Game passes the
routine and next rejects common math at `0x2156a0`; Logun remains open.

### Native internal-record placement (2026-11-07)

Common `0x30ce70` mixed timer0 with the original scalar RNG only to select one
of sixteen internal payload offsets. At `0x30ce84`, native per-run entropy now
publishes the final payload pointer. The original pointer store at `+0x188`,
0x78-byte clear and field initialization remain compiled; the payload fits at
all offsets before that pointer field. No counter value is supplied. The
original RNG call and its sequence updates remain.

Another 1,024 deterministic placements check every allowed offset, both source
alignments, complete CPU preservation except the pointer result, bounds and
per-run isolation. Combined allocation/progress checks cover 2,048 entropy
choices and 256 schedules, without RAM/device writes. Actual New Game passes
this routine and next rejects the physical graphics-memory fill upload at
mod003 `0x3d579c`. Logun remains open.

### Retired timer-only record-initialization delay (2026-11-07)

Mod003 `0x3d7718..0x3d7764` delayed between 36 calls to the synchronous record
initializer `0x2f8770`. Each initializer returned before the timer-only loop;
the loop checked elapsed timer0 counts and called FlushCache, with no job/status
completion test. Only that delay retires. All 36 initializers, one visibility
flush per record and the original UI predicate/update/render calls remain.
No counter value, ready bit or fictitious completion is provided.

A compiled original-loop fragment with bounded synthetic record callbacks passes
32 cases: 1,152 constructor, visibility and UI-predicate calls, 576 UI updates,
the original loop state and whole RAM match independent expected work. Device
I/O rejects in the fixture. Actual New Game passes the loop and next rejects a
different timer read at `0x30ce84`; Logun remains open.

### Native allocation entropy and loading UI schedule (2026-11-07)

Common initializer `0x306950` used timer0 in two unrelated ways. At `0x306a10`,
the timer mixed into an allocation placement whose only consumer is a four-bit
index, shifted by four before adding it to the real allocation. The allocator
overwrites the old incidental a2 input. This now receives a bounded per-run
entropy choice from `SeedOwner`; all original scalar RNG updates, allocations,
file loading, decoding, pointer publication and frees remain compiled. No timer
count or counter result is supplied.

The second use gated loading UI callbacks while the original `0x103870` request
poll reports pending. `NativeLoadProgress` owns a schedule per original stack,
worker and destination. It allows UI updates at native field cadence, checks
clock/record lifetime, and releases only after the actual poll returns completed.
The original poll, callbacks and completion branch are unchanged. Counter loads
and their dead arithmetic retire; no file completion, ready bit or IRQ is made.
This is a native UI cadence, not an implementation of the original timer rate.

256 schedule lifetimes and 1,024 deterministic allocation choices pass without
RAM/device writes; invalid/repeated requests, changed ownership, reversed clocks,
overflow and premature completion reject. The signature and 1,380-frame startup
checks also pass. Actual New Game now returns from this initializer and next
rejects a separate timer busy-wait at mod003 `0x3d7708`. Logun remains open.

### Compiled field/menu overlay (2026-11-07)

The default pipeline now includes mod003 alongside main/mod001/mod002. Its
4,200 primary functions and 21,229 metadata entries are compiled from the
user's extracted ELF, with original load bytes unchanged and a distinct resident
identity. No runtime instruction decoding or device/VU fallback is introduced;
the image retains 33 explicit untranslated VRNEXT boundaries.

Actual New Game now passes the former `0x48df80` initializer stop and next
rejects a timer-register read in common code at `0x306a10`. The caller uses it
in an allocation/initialization path; its consumers require analysis before
choosing a native replacement. Logun is not reached.
All 51 project checks pass with mod003 included.

### Native selection-highlight publication (2026-11-07)

Class `0x15ac30`, builder `0x30ee00`, captures its six scalar integer coordinates,
alpha and depth before packing. Its native snapshot draws three untextured
gradient strips in original order, retains cached geometry and releases it at
destruction. No geometry is recovered from packet output. Another 64 complete
builder CPU/RAM comparisons check coordinates, per-corner alpha, cached rebuild
and immutable lifetime, with a shared bounded integer-conversion callback.
Invalid, repeated and incomplete captures reject without changing RAM.

Actual New Game completes 1,380 frames and captures the complete skip dialogue:
81 batches / 486 vertices at 640x448. Confirming Yes reaches frame 1446, then
requires compiled mod003 code at `0x48df80`; the initial migration build still
contains only main/mod001/mod002. This is visible native dialogue, not Logun
or PCSX2 pixel-parity qualification.
The window/selection builder, signature and scripted startup checks pass.

### Native short sine (2026-11-07)

The next story/skip dialogue leaf, `0x2144c0`, now evaluates its degree-nine
sine polynomial directly from the game's coefficients. It reduces the original
angle by integer multiples of pi; `0x35dabc` receives the consumed quadrant and
`0x35da8c` receives the scalar result. Original parity branches and scalar return
remain compiled. The temporary scalar sign store at `0x214540` retires because
the original leaf's final store restored the old coefficient there. No inherited
vector scratch bytes or register state are reproduced.

768 additional complete CPU/RAM cases cover signed zero, quadrant boundaries,
adjacent floats and four host rounding modes. The combined trig check passes
1,920 complete CPU/RAM cases and 196,608 independent polynomial comparisons over
76 sites. Actual New Game passes the leaf, captures the window and three text
elements, then rejects selection-element class `0x15ac30`. Dialogue presentation
and Logun remain open.

### Native dialogue window snapshots (2026-11-07)

Class `0x15a1b0` now captures its original scalar `0x2e9640` builder: the
`0x2e9e90` background's rounded grid and colours, eight edge-shading strips from
the game's ordinary topology table, then the `0x2e9ce0` / `0x2ead10` border's
scalar corners, depth, per-part palette choice and integer UV coordinates.
Captures occur before packet packing; packet output is never read. Original
CPU builders and their built flag remain intact. Scroll controls still reject.

Actual separating evidence: null FIS, live DTT `0x67e200`, nine border parts,
and an existing constructor-owned native atlas lease, button `0x27` / `SHI:3D`.
The border reuses that lease and validates its live DTT/parts and quad-list
ownership. No hardware-address mapping or draw-time source guess was added.
Immutable window snapshots retain their pictures through cache rebuild and
destruction. The layer admits only a completed snapshot; the destructor releases
the association. Native submission preserves background/edge/border order.

64 complete original/native builder cases leave CPU/RAM identical and check
both background palettes, alpha, size thresholds, alternate rectangles, all
background/border enable combinations, integer geometry/UVs, cached rebuild,
null source pointers and retained picture lifetime. Actual New Game passes the
window and next rejects `0x2144d0`, the short-sine routine. Window presentation
and PCSX2 parity remain unqualified until that subsequent producer completes.
The full run passed its other 50 checks; after updating the explicit native-site
allowlist, the remaining signature check also passes (51 checks qualified).

### Scalar UI transition and story layer (2026-11-07)

The analysis export ended `0x2ea350` at its computed jump, omitting branch
`0x2ea380` and seven following branches. Its nine-target table at `0x357960`
and complete scalar body through `0x2ea6f0` are now signature-checked offline;
metadata exposes the whole function to static compilation. Load bytes are intact.

The story/skip dialogue layer's exact `0x15bca0` / `0x15bcbc` / `0x15bd38`
tuple now uses the existing native child submission. Its original build, draw
and completion methods are the base methods via mod002 adjustment thunks
`0x371fe0`, `0x371ff0`, `0x372000`. The vtable is signature-checked. Unknown
child types and incomplete snapshots still reject; mixed type tuples reject.
The 64 complete layer CPU/RAM cases now cover both base and story tuples.

Actual New Game passes the switch and layer, then rejects uncaptured window
element class `0x15a1b0`. The visible partial framebuffer there is the opening
movie landscape; the dialogue itself is not yet drawn. Logun remains open.

### Direct native streamed-music publication (2026-11-07)

`bozo/native_music.cpp` owns each decoded channel per run, using the already
qualified direct coefficient/window/synthesis algorithms and offline numeric
tables. It intercepts class `0x151d30` before the device queue; other jobs retain
their resident compiled producer. Original `0x106000` posts software message 5
through `0x1131c0`, retaining its scalar stack and cooperative resume points.
Worker `0x105b80` publishes PCM/history, validates unchanged player/source/output
ownership, then decodes the next channel. No VIF input, hardware status or DMA
completion is used. `0x1060a0` advances the original buffer halves and marker
cache directly. Both completed/cancelled paths explicitly return to their caller.

An optional private typed recording check covers 512 stereo pairs: all 1,048,576
PCM samples and updated histories match exactly. It also checks deferred RAM
visibility, rejected address changes, duplicate submission, per-run isolation,
cancellation, return PCs, marker caching, two-frame continuation, half selection
and all four host rounding modes. Generated reference VU kernels are not linked.
The ordinary pipeline generates only the direct codec and converted tables.

The actual hidden movie-skip route completes 1,000 logical frames with native
title models/filter/UI and direct music (256 stereo frames logged). A successful
native framebuffer capture contains 47 batches / 2,694 vertices. Selecting New
Game next exposes omitted scalar UI jump-table code at `0x2ea380`, frame 1303.
This remains a bring-up boundary, not Logun or PCSX2 visual/audio qualification.
All 50 root checks pass, including the actual 1,000-frame startup route.

### Native compiled-library disc files (2026-11-07)

BozoEngine PR 74 merged as `dbeac945068bb31f458f3b6ddd821908f53fa68a`;
branch, PR and postmerge CI passed on Windows and Linux. The VP2S host opts into
`useNativeDiscFiles()`. Reads use the shared ISO reader and copy actual bytes
before owned native callback delivery; sync/error describe these requests.
No EE drive-time fields, hardware-ready bank or synthetic interrupt is used.
47 engine native suites cover real bytes, missing files, EOF, host short reads,
buffer preservation on failure, callback exclusion/reentry, reset and isolation.

The actual scripted route now passes Csd `cdvdman:11` and reaches music upload
`0x105f60` at frame 670. That upload remains rejected; the next work is to port
the existing direct coefficient-to-PCM decoder and software job ownership.
This is title/disc bring-up, not a playable launch or Logun qualification.
All 49 root checks pass at this pin, including the scripted title route reaching
that explicit music-upload rejection.

### Native two-pass title image element (2026-11-07)

Class `0x15a690` retains its original `0x2f2df0` builder. Native capture keeps both
scalar sprite outputs in order: first the additive pass, then ordinary alpha.
The original corner/colour calculations, cached-build flag and layer completion
remain compiled. The native layer admits only a finished snapshot of this class;
its destructor releases both sprite associations and the element snapshot.

The actual source FIS pointer is null at draw. Separating evidence showed that
the already-qualified constructor hook retained `SHI:41`, id `0x21`, for sprite
`0x997a2c`, with the matching DTT/parts. Draw-time binding now reuses this typed
native lease. No source-asset guess, packet lookup or hardware-address mapping
was added. Temporary setup observers were removed.

64 complete original/native builder CPU/RAM cases add null-FIS atlas leases,
additive/alpha order, independently calculated corners/colours, scratch CPU
stacks, cached rebuilds and immutable lifetime through destruction to the older
128 button/icon cases. The full suite's other 48 checks and the updated startup
check pass. Actual title layer `0x997530` submits one native image element;
the next block is compiled Csd import `cdvdman:11` (`sceCdSync`). No Logun claim.

### Native short cosine (2026-11-07)

The actual title camera next reached `0x214300`. Its degree-nine cosine
polynomial now uses native scalar math and the original coefficient table.
Only the quadrant word and scalar result are published. The temporary scalar
sign store is retired: it was used only by the same numerical calculation and
overwritten by the leaf's old coefficient/sign lanes at its final store.
No inherited vector scratch lanes or register state are reconstructed.

768 complete generated CPU/RAM cases across all four host rounding modes and
65536 independent polynomial comparisons cover signs, quadrant boundaries and
FP controls. Subnormal/nonfinite input remains explicitly unqualified. The
actual skip passes this leaf and reaches a separate UI sprite caller guard.
All 49 suites pass. The next actual caller is `0x2f2efc`, sprite `0x997a2c`,
with no colour multiplier. The runner still has not reached Logun.

### Native title meshes and frame filter (2026-11-07)

`0x239fec` now submits copied native model batches before real compiled scene
completion. The physical mesh enqueue is retired. `NativeModels` resolves the
actual decoded asset-part provenance to offline semantic mesh packs, then reads
the game's transforms, camera, lighting, bone palette, editable positions/normals,
visible mesh list, masks and texture keys. No transport is decoded or replayed.
Unsupported mesh algorithms/light tables and missing data reject.

`tools/vp2_bozo_meshes.py` converts existing VPM3 packs offline into VPN1 records:
explicit material booleans, lighting/texture functions and blend factors replace
raw material words. Runtime code does not interpret those words. 5139 USA packs
convert. Six invented-record conversion tests cover truncation, malformed sources
and algorithm payload preservation. Another 384 native captures compare independent
rigid/two-bone/morph positions, strip order, UV and colours, whole RAM preservation,
hidden meshes, pending ownership and immutable lifetime after source changes.

The next actual producer, class `0x155d50`, is a framebuffer filter. Its original
CPU builder remains: native observers capture the level count at `0x25adbc`
before that register is reused, and final scalar colours at `0x25bad0`.
Native GPU copies/reductions and composites consume these semantic snapshots;
`0x25aa2c` then runs actual scene completion instead of enqueuing DMA. Alternate
formats, depth modes and level selections outside 1..4 remain guarded. 256
snapshot/ownership/lifetime cases preserve whole CPU RAM.

The actual skip route accepts multiple title models and the five-level filter,
then stops at unported scalar cosine leaf `0x214310`. An explicitly labelled
partial-boundary GPU capture contains the title logo/menu (59 batches, 2766
vertices). `VP2S_BOZO_CAPTURE_BOUNDARY=1` with `--capture` is diagnostic only:
the run still fails and the image is not a completed frame or boot/parity proof.
No PCSX2 image qualification or Logun completion is claimed.

All 49 suites pass, including the original native texture publication/allocation
lifetime and movie reset/presentation/teardown checks. Test runs remain headless,
with memory-only cards and no host input. Both native producer bodies and the
complete original filter builder reject source-word mutations offline.

### Inline model light colour and mesh boundary (2026-11-07)

The four-instruction component product at `0x23c17c` now uses the already
qualified native component-product algorithm. All four colour lanes, input/output
aliases, signed zeros, tiny values and host FP restoration follow that contract.
262144 independent vectors and 256 whole CPU/RAM alias cases exercise the new
actual consumer fragment. Nonfinite inputs reject before publication.

All 46 suites pass. The actual movie-skip route reaches `0x239f70` at frame 667,
before any device write. This remains an explicit rejecting boundary, now reporting
the actual model provenance: object `0x9a46c0`, five meshes from disc chain
`0x21551000`, part 1, first mesh offset `0x424c0`. Native model submission and
Logun are not yet qualified. No transfer is replayed or acknowledged here.

### Native six-plane sphere visibility (2026-11-07)

The `0x220b74` caller now snapshots its actual sphere and uses the invocation's
captured clip matrix and immutable camera frustum. The original `0x207cc0`
producer establishes the semantic order: six plane origins, six normals,
then four extra origins/normals. Native math projects the center and tests
signed plane distances against the radius, returning ordinary outside/intersect
predicates and projected/near/far records. It uses no vector memory, flags,
registers, microprogram execution or transfer protocol. Original CPU virtual
callbacks, output stores, culling branches and draw-list construction remain.

Source and the 296-byte numerical program shape are guarded offline. The two
predicate boundaries were separated using the actual source sequence and
[PCSX2's four-cycle arithmetic publication](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp):
outside is the six distance-plus-radius signs; near/far intersection uses the
last two distance-minus-radius signs. Runtime code computes these predicates
directly, without reconstructing status bits or instruction timing. Signed-zero
side policy is retained. Zero projection depth and negative/nonfinite radius
remain unqualified and reject.

5488 independent axis-aligned geometry cases cover four host rounding modes,
plane boundaries, projected coordinates and near/far depths. Another 256 actual
scalar consumer CPU/RAM comparisons exercise culling, clipped objects, draw-list
entries, far-fade stores, scratch CPU stacks, aliased/changed source data and
snapshot lifetime. Cases reaching the separate `0xc88` angle test stop before
that unqualified operation in both fixtures. The reference consumes ordinary
semantic predicates rather than emulating vector flags. Actual opening skip
passes this sphere test and reaches object update `0x23c17c`; angle culling,
native model draws and Logun remain open.

### Native populated sphere getter (2026-11-07)

The remaining `0x239ce0` getter reached after skipping the opening now computes
its scale and center from game records without VU state. The radius keeps its
original scalar CPU multiply and the center uses the original MMI-transposed
GPR snapshot, preserving aliases and radius W. Source helper and numeric program
shape are fingerprinted offline. 384 whole CPU/RAM cases and 8192 independent
scale cases pass; all 46 local suites pass. See [VU0 notes](vp2_vu0.md) for the
numeric/aliasing contract. The actual skip route now reaches the distinct
visibility-sphere guard at `0x220b74`. Native scene rendering and Logun remain open.

### Native movie presentation, clock and teardown (2026-11-07)

The old `0x2b9560` consumer waited on retired decoder-input byte counts before
reading Timer0, disabling hardware interrupts and decoding into the old upload
queue. Its actual `0x2be220` call now uses a typed native picture consumer. It
waits on real decoded pictures and their sequence frame rate, presents immutable
native RGBA images, and publishes actual application dimensions/picture counts.
It never fills old input/output queues or returns invented hardware counts.
The sequence frame-rate code supplies the rational presentation period on the
native scheduler clock; this disc's opening is 640x448 at 30000/1001.

The audio consumer's `0x2bd5d8` branch now asks whether native presentation has
actually begun. Its original software audio ring/copy/command path remains.
Native command alias handling below lets that path submit real source bytes.
End-of-sequence or an actual PSS program-end code flushes delayed decoder frames;
the reference-empty query remains false until those pictures and the last
presentation interval are drained. No generic TMB MPEG private state is used.

Explicit skip/stop, successful decoder reset and buffer release clear the held
native image exactly once. Reset allocation failure preserves the image and
decoder. At `0x2bc218`, the input-buffer destructor now jumps over physical DMA/
interrupt shutdown to its original software cleanup. Native semaphore deletion,
conditional heap free, CPU return and stack restoration remain compiled. Another
64 complete destructor CPU/RAM cases use this native backend contract. Sixteen
movie-consumer cases cover rational deadlines, no early last-frame release,
actual black/white YUV conversion, immutable held images, EOF flush, reference
query, skip and reset lifetime. Tests also preserve CPU/RAM on blocked input.

The mod002 derived text destructor at `0x373ed8` writes vtable `0x15bd70` before
calling the text base destructor. That exact typed caller now releases its base
native snapshot; other callers still reject. 32 derived/base teardown pairs
preserve CPU state and held snapshots, and reject a wrong caller. This does not
admit the derived class's rendering callbacks. Both source/vtable spans are
fingerprinted.

Hidden native GPU capture `build_usa/bozo/captures/native-movie-600.png` shows an
actual opening frame. The same source image's decoded RGB mean rises from
0.156 at picture 60 to 170.665 at picture 180; the initial black capture was
source content, not absent presentation. A bounded 1800-frame run reaches
815 presentations without a device fault. Skip reaches the remaining sphere
getter at `0x239cfc` after native teardown. PCSX2 movie colour/placement parity,
device audio and the 3D/Logun route remain unqualified. No visible interactive
launcher is delivered by this increment.

### Native command input aliases (2026-11-07)

Actual movie audio submission reached command 2 with source `0x2056e9c0`,
8192 bytes, through the real `0x13a558` sender. The CPU sound producer explicitly
uses the uncached spelling of its ordinary EE heap allocation. The native
command API now resolves only the `0x20000000..0x21ffffff` data alias before
checking its canonical RAM span. It copies the actual allocation's bytes into
the native service; no scratch/device domain, DMA replay or status bank is added.
Both packet and extra-data sources use the same bounded rule, and packet header
writes preserve the caller's ABI. CPU sound-producer source is fingerprinted.

32 command cases cover both aliases independently, all supported modes and
extra/no-extra payloads. Scratch, hardware, other mirrors and end-of-RAM crossing
reject before command submission. Module/identity suites pass; ongoing native
movie-consumer work can now progress beyond 201 presented pictures to 815 in
1800 logical frames. This is not audio-device, movie parity or Logun qualification.

### Original PSS parser and native coded-video input (2026-11-07)

The exact original compiled ring, pack/system-header and PES parsers now run
under a per-stack native lease. Source signatures cover those helpers, their
constant lookup and the actual `0x2bdf80` caller. Admission validates the bounded
original 0x90000-byte ring, input span, work allocation and captured stream table.
Actual parser consumption controls the original file worker; release, stream
mutation, reset and reentry during parsing reject. No hardware parser is used.

The video callback `0x2b90a0` is an explicit native API replacement. It copies
actual PES payload bytes, including ring wrap, and PTS/DTS metadata into native
storage after validating callback GP/data and the original descriptor. A bounded
elementary-stream framer groups sequence/GOP headers and whole coded pictures
for the real native FFmpeg decoder. Native queue capacity supplies actual
backpressure; rejected payloads are not consumed. The old decoder-input copy,
tags and DMA submission are bypassed. The original two audio callbacks and their
`0x2b9f00` ring-copy helper remain compiled CPU software with bounded ownership
checks; this does not qualify audio playback.

64 parser/video handoff and 128 complete parser/audio CPU/RAM comparisons cover
both audio channels, input/output wrap, exact payload descriptors and GP/data.
Thirty elementary-stream split positions verify framing across fragmented start
codes, exact decoder packets, sequence flush, native YUV output and backpressure.
The reference parser uses the same explicit native video-sink contract; the old
physical video callback is not a reference executable. Actual scripted boot now
finishes 300 logical frames, decodes eight real pictures, and pauses its producer
at native queue capacity. Those pictures are not yet presented: the original
consumer still consults retired input-buffer counts. Presentation, movie pacing,
audio playback and Logun remain open. All 46 local suites pass.

### Native decoder reset and original input-buffer reset (2026-11-07)

The actual `0x2b9ba0` call to `sceMpegReset` now retains its original compiled
software reset. A fresh native decoder is allocated before that routine runs;
allocation failure preserves the old decoder and CPU/RAM. The helper retains
its software-state writes while retiring physical decoder/interrupt setup and
control-register accesses. At the original return, validated software records
allow the native decoder swap. No hardware status or completion is supplied.

The immediately paired `0x2b9bb4` input-buffer reset reuses the same native
owner. Its original timestamp/tag CPU builders remain, without consuming those
tags as DMA. Callback and stream registrations survive both resets. Duplicate
reset, premature release and mismatched helper ownership reject. 32 decoder
reset and 16 paired input-reset whole CPU/RAM comparisons pass, together with
allocation-failure and lifetime checks. All 46 local suites pass. Actual scripted
boot now stops at PSS demux `0x1f4590`, caller `0x2bdf80`, before any unowned SDK
body. PSS delivery, native movie presentation/pacing and Logun remain open.

### Original CPU video/audio stream registration (2026-11-07)

The original `sceMpegAddStrCallback` CPU routine now runs for the three actual
constructor calls: video type 0/channel 0 and audio type 4/channels 0/1.
Admission checks the real wrapper's saved caller, function, userdata, created
decoder and the bounded software-handler pool. Its original filter-table lookup,
replacement, counts and prior-function return remain unchanged. The completed
pattern/mask/function/data/GP records are copied into the native owner; these are
PSS media filters, not graphics/device state. No handler is invoked by registration.

96 whole CPU/RAM registration/replacement cases use the actual private constant
table, check both audio channels/video, GP/data and rejects before bad-channel
writes. All 46 local suites pass. Scripted boot completes the three registrations
and stops cleanly at `sceMpegReset` `0x1f0438`, caller `0x2b9ba0`, before any
hardware body/shared wrapper. PSS payload parsing, decoded frames, actual pacing
and Logun remain unqualified.

### Original CPU MPEG callback registration (2026-11-07)

All six actual `sceMpegAddCallback` calls now run the original pure CPU table
routine after native stream/caller/type/function/data admission. Its ABI returns
the previous function pointer, not a registration counter. Function, userdata
and GP are copied from the completed original records into native callback
ownership; no callback is invoked or completion fabricated by registration.
Unknown callers/functions/owners reject before the original table writes.

192 whole CPU/RAM registration/replacement comparisons check all six types,
retained actual GP/data and prior-function returns. All 46 local suites pass.
Scripted startup completes all six registrations, then rejects stream-handler
registration at `0x1f4990`, caller `0x2ba3c8`, before a generic SDK/ABI path.
The three initial stream handlers are video type 0/channel 0 and audio type
4/channels 0/1 in this image. Their source table/callback setup is the next audit;
PSS parsing, decoded-picture delivery, actual movie pacing and Logun remain open.

### Original software MPEG stream construction (2026-11-07)

`sceMpegCreate` now runs its original compiled software-record builder under
native decoder ownership. The explicit API entry validates the prepared movie,
MP/work allocation and real `0x2ba524` caller, then enters the generated CPU
function directly. Only calls `0x1ef864` (physical decoder layout) and
`0x1ef86c` (physical reset path) are retired. Original work clearing, alignment,
pool allocation, callback tables, reference-record construction, error paths and
return remain. No transport descriptor is consumed, hardware status provided or
TMB private ABI written. The real native decoder already exists.

A per-stack creation owner survives original memory-clear callback suspension.
At the actual `0x1ef914` return it validates the CPU-published MP/work records,
then associates successful creation with that decoder; failure leaves it
uncreated. Release while creation is pending rejects. The USA result stays
1/0, with no substituted pointer return. Another 64 whole CPU/RAM cases compare
this original software builder under the same native backend contract, including
small work areas, misalignment, resumed clearing and retained allocation life.

All 46 suites are qualified after rerunning the affected media, source-signature
and scripted-startup tests. Actual startup passes creation and now rejects the
next unowned callback registration at `0x1f0510`, caller `0x2ba544`, without a
device fault. Native PSS/video delivery and the Logun route remain open.

### Native USA MPEG initializer (2026-11-07)

The explicit overlay binding now owns `sceMpegInit` at `0x1f02a0` for the real
`0x2be6dc` movie-constructor caller. It requires the typed `0x159bf8` parent,
its prepared native decoder and a configured native field-duration source.
Initialization changes only the host media lifecycle and returns the actual USA
result 1; it writes no SDK-private globals, work records or device registers.
Other callers/repeated initialization reject. The shared TMB-specific wrapper
remains unused. Sixty-four ABI/whole-RAM checks verify the return, caller guard,
unchanged CPU state outside the result/return PC and unchanged RAM.

All 46 suites pass. Temporary-script startup now gets through the native
initializer and rejects stream creation at `0x1ef6f8`, caller `0x2ba524`, before
either its SDK body or generic wrapper runs. The startup assertion was advanced
to this distinct guard and requires both native buffer/init markers with no
device fault. Source audit also confirms USA `sceMpegCreate` returns 1 on
success, while the TMB wrapper returns a work pointer; its private layout is
different. Stream creation/PSS/decoded frames and Logun remain open.

### Native media clock source and overlay ownership (2026-11-07)

The derived `0x2ba600` constructor configures Timer0 at `0x2ba670`. Its
replacement records the native scheduler's actual field duration in the prepared
decoder owner, after checking the original `0x159ac0` record initialization.
It supplies no timer register/count/status. The later `0x2b99ac`/`0x2b9ab8`
minimum-frame busy wait is a real timing consumer and remains guarded until its
native presentation scheduler is implemented; it has not been discarded as
profiling. Another 64 complete-constructor CPU/RAM cases preserve the original
semaphore/allocation/callback boundaries under bounded fixture leaves.

The next scripted stop exposed a separate dispatch gap: overlay SDK externals
were emitted as stubs but not bound when their image was registered. Calls
therefore reached their compiled SDK bodies; the device guard caught the first
`sceMpegInit` hardware read at 0x1000f520. Image registration now declares every
overlay external to the host explicitly and installs its runtime binding.
Unknown overlay providers reject before generic library delegation. All seven
current MPEG entries remain explicit VP2S provider guards, so neither the SDK
hardware body nor the shared TMB-specific ABI wrapper executes.

All 46 suites pass. The startup test now sends Square through a temporary native
script and proves real buffer/clock-source ownership, then the expected clean
MPEG-provider guard at `0x1f02a0`, caller `0x2be6dc`, with no device access.
`sceMpegInit` itself returns 1 in this USA image; its generic wrapper's 0 is not
the source contract. The next work is the native VP2S media API/PSS provider.
Native video delivery, visible interactive launch, 3D and Logun remain open.

### Native media-buffer construction (2026-11-07)

The `0x2bc330` constructor creates a software semaphore and initializes the
typed `0x159af0` input-buffer record before calling `0x2bbfc0`. Native ownership
now allocates a real host MPEG-2 decoder through `makeVideoDecoder` at that
entry. The original CPU reset, timestamp records and descriptor writes remain;
their transport contents are never read or replayed. Two scoped patches branch
over only the subsequent physical DMA/interrupt setup to the original return.
No transfer job is created and no completion/status is supplied. The native
prepared-buffer association publishes only after its original CPU reset has
finished. Original destructor entry releases it; retained owners keep resources
alive. Other reset callers still reject until their state transitions are audited.

Sixty-four whole CPU/RAM comparisons cover the original reset prefix under this
explicit native transport contract (both fixtures omit the physical tail).
Decoder allocation/failure, repeated initialization, incomplete reset, release
and retained-resource lifetime checks pass. All 46 local suites pass. Actual
scripted startup now passes `0x1000b420`, confirms native prepared ownership,
and stops at `0x10000010` in the derived movie initializer (`0x2ba670`).

The pinned engine's legacy `libmpeg` wrapper writes TMB-specific private globals
and callback words, and `getPictureOn` sets an IPU-demand flag. VP2S explicitly
rejects those MPEG SDK entries before delegation; none has executed in this
bring-up. TMB independently confirms `VideoDecoder` is clean while PSS demux is
still internal to that ABI wrapper. Native PSS/callback ownership, the movie
pacing consumer and playback remain open; this allocation work does not qualify
video delivery or permit a status-bank fallback. Logun remains open.

### Original scalar button-sprite geometry (2026-11-07)

The three missing screen-size prompts now render natively. Capture observes the
real `0x2efe40` text-icon builder and complete `0x2eb3a0` scalar sprite routine.
The original routine computes colour/alpha and four rounded 12.4 coordinate
pairs; native code copies these scalar results and normalized UVs before their
stores, never reading transport buffers. Its original callbacks/instructions
remain compiled. Each text-builder/sprite-builder stack owns its capture, and
the final text snapshot is replaced only after the builder's real return.
Held glyph snapshots and finished icon lists remain immutable through reset,
item release and later rebuilds. Native submission draws the actual icon list
after the glyphs. A layer with a button array but no completed icon capture now
rejects explicitly, closing the earlier missing-prompt gap.

Sixty-four additional whole text-icon/sprite CPU/RAM cases cover both bound
atlases, disabled and unrevealed icons, positions, colour/alpha, depth and UVs.
Invocation, corner order, premature completion, reset-during-capture and held
snapshot checks reject invalid lifetimes. Initial support admits the real text
caller, no extra colour pointer and zero rotation; other callers/rotation still
reject. This does not qualify scrolling text, generic sprites or window classes.

Hidden GPU capture at 600 logical frames now has 346 batches/2,076 vertices.
Against the prior capture, exactly 1,028 pixels changed, bounded by
(221,115)-(360,180), covering the three button prompts. This is native
before/after evidence, not a PCSX2 parity claim. All 45 local suites pass,
including the optional GPU alpha suite. Movie-ring setup at `0x2bbfc0`
remains the next reached guard after scripted Square; Logun is still open.
Its actual caller is the `0x2bc330` buffer constructor (return `0x2bc3e0`),
before any native MPEG instance/decoder has been created. The write guard's
diagnostic confirms active=0/mp=0/decoder=0; retiring it on an assumed active
codec would be incorrect. Native media-buffer ownership is the next audit.

### Button-sheet ownership (2026-11-07)

The first page's missing prompts are three enabled `0x4019` button sprites in
text control record `+0x100`, not the emitter's `0x4010` callback. The original
`0x2efe40` builds them separately after the glyph emitter. A bounded diagnostic
confirms their DTT/part records and item addresses before geometry capture.

`NativeUiSprites` now observes the original `0x2ec260` button-sheet setup at
`0x2ec308`. Its original signed button-ID branch selects an actual game image
object from UI manager `+0x828` or `+0x82c`; type/FIS identity checks resolve the
native `SHI` 0x41/0x3d asset. It reads no TEX0 fields or hardware-address map.
Original DTT lookup and scalar assignments remain compiled. The sprite's original
reset `0x2ec320` releases the native association; held immutable assets survive.
Unknown manager/image identity, escaped part lists and invalid IDs reject before
changing an existing binding. The USA constructor writes manager type `0x15a1e0`;
the older `vp2_2d.md` type value was stale and has been corrected from source.

Sixty-four whole setup/reset CPU/RAM cases cover both ID branches, lookup resume,
identity/part rejection and lifetime. All 45 suites are qualified after rerunning
the affected fixture, signatures and startup tests. Actual startup again reaches
600 logical frames. This only binds assets; scalar sprite geometry and drawing
remain open, and the three prompt gaps are still present in the prior capture.

### Native frame publication and first capture (2026-11-07)

An actual ordering trace separated target setup from drawing: at logical frame
598, `0x114550` composition returned with zero batches, then scene/UI code drew
171 glyphs. Publishing at its return was therefore wrong. `NativeFramePublisher`
now publishes the preceding native list at `0x1145bc`, after the next original
wait has really completed and before resetting the list for the next target.
The first setup only begins a list; it publishes no placeholder frame. Tests
verify that publication keeps the old target and copied geometry, survives later
source changes and rejects invalid next dimensions without resetting the list.
The original composition/wait CPU/RAM comparisons remain unchanged.

The optional GPU build adds `--capture OUTPUT.png`: after the bounded headless
run, it presents the latest completed nonempty native frame in a hidden SDL
window and reads back PNG pixels. It opens no host input provider and accesses
no saves when `--card-dir` is omitted. At 600 frames the first capture is 640x448,
serial 541, 343 batches/2,058 vertices. Measured lit pixels: 1,503 in the heading
zone (200,80)-(450,140), 5,332 in the green-instruction zone (90,150)-(550,225),
zero below y=240. The button-prompt gap is visible and needs a separate source
audit; this is not a PCSX2 parity claim. All 44 local suites pass.

`--pad-script FILE` uses the engine's existing frame-keyed native input source.
With `200:SQUARE/6`, native controller sampling reports button 0x8000 at frames
200-202, then boot advances to a new explicit device-write guard: 0x1000b420
inside `0x2bbfc0` (actual store `0x2bc124`). That producer is not retired yet.
The runner remains headless; a visible interactive launcher and Logun are open.

### Native text-layer submission (2026-11-07)

The first layer is typed `0x152060`/`0x15ba00`, with scene object `layer+0x20`
typed `0x15ba1c` and job `0x15ba98`. Actual boot confirms that object is the
pending pass-1 owner. `0x2ec9c0` now accepts a native draw list copied from
finished text snapshots, then calls the real compiled `0x21c9a0` software
completion. It creates no console transfer job. The original busy store and
completion clear/notification execute unchanged; failure before native acceptance
leaves the completion uncalled.

Child traversal follows the original visible/enabled/built rule. Unknown active
classes, inline images, missing/unfinished snapshots, broken parent links/cycles,
and changed pending ownership reject before drawing. Inactive unknown classes
remain inactive. Glyphs submit shadow then foreground with original scalar
positions/colour/depth and immutable offline native pictures. Native draw-list
ownership retains snapshots through source destruction.

The text fixture now includes 64 native-contract producer/real-completion whole
CPU/RAM comparisons in addition to 64 emitter and 64 glyph cases. Its reference
uses a scalar adjusted-object delay slot and the same explicit native acceptance
contract; it does not execute or qualify a console enqueue. Failure atomicity,
visibility, secondary notification, held snapshots and rejecting admissions are
checked separately. All 44 local suites pass after updating the expected source
patch list/startup assertion. Actual headless boot reaches 600 logical frames
with native solid-screen and 171-glyph layer submissions. Presentation, input
route, 3D rendering and Logun are still unqualified.

### Original scalar glyph placement (2026-11-07)

The native text snapshot now also observes `0x2e83e4` in the fully compiled
`0x2e7e90` glyph routine. At that point the original CPU algorithm has completed
its FPU rounding, fixed-point positions, layer/element alpha, RGB multiplier,
shadow offset and depth calculation. Native code copies those scalar results;
it does not decode the routine's transport buffers or replace the rounding with
an approximation. Geometry uses the original half-texel inset and each converted
cell's padded dimensions. Unknown UV extents, depth and coordinate ranges reject.

An additional 64 whole original/adapted glyph CPU/RAM comparisons exercise the
complete scalar routine, all three shadow modes and varied boxes. Independent
numeric checks verify position, colour, depth, shadow offset and UVs. All 44 local
suites pass. Actual boot accepts placement for all 171 initial glyphs and still
stops at the guarded layer producer. No layer submission or presentation yet.

### Text-item allocation lifetime (2026-11-07)

The original `0x2efba0` text builder frees its layout-item array after calling
`0x2e74f0`. Native capture now observes that emitter's real setup/item/final
callbacks and copies glyph descriptions and immutable offline pictures before
the array is released. Setup mutations are visible; later glyph-callback
mutations do not alter the captured item. Control items remain skipped by the
original CPU code; inline-image items are recorded explicitly for subsequent
draw admission. No packet payload is read or replayed.

Each emitter stack has a bounded invocation owner. Finished snapshots replace
the element association, and the original text destructor releases that
association without invalidating snapshots already held by native consumers.
The original emitter instructions, virtual callbacks, allocation and destruction
continue to execute. Sixty-four whole CPU/RAM/callback comparisons cover empty,
negative-count, glyph/control/inline items and resumed callbacks. Additional
checks reject repeated/escaped lifetimes and verify replacement ownership.
This does not submit text to the renderer: the UI layer remains the boot blocker.
All 44 local suites pass, including the optional hidden GPU alpha test. An actual
headless boot captures 171 glyphs from the initial 174-item array (three controls,
no inline images), then stops at the same guarded layer submission.

### Offline glyph assets and provenance (2026-11-07)

The first active UI layer contains 174 text items. Its font pixel origin is the
actual decompressed mcps chain `0x21551000`, part 0, byte offset `0x1500`.
`tools/vp2_glyphs.py` now converts mcps font pixels and both glyph palette parts
offline into padded native RGBA cells, retaining 0x80-scale alpha. The USA scan
indexes 223 font origins into 178 deduplicated packs (59,817,624 bytes); 361
fontless bundles produce no entry. Packs/manifests stay in the ignored build tree.

`NativeGlyphs` selects these assets through `NativeAssets` decompressed-file
provenance and checks the game's numeric font metrics against the converted
header. Runtime code reads no font pixels or palette bytes. Glyph pictures are
immutable copied cells; held pictures survive source invalidation, while later
lookups reject invalidated or unknown origins. Pack/manifest dimensions, sizes,
palette parts, glyph indices and paths reject explicitly. Caches are per host.

Synthetic tests check nibble ordering, both offline palette parts, padding,
raw alpha, malformed inputs and fontless bundles, plus C++ loader/provenance,
numeric mismatch, source poisoning/invalidation, immutable pictures and host
separation. All 43 local suites pass, including optional GPU alpha readback.
This is glyph-resource groundwork. Text capture was added separately above;
native UI layer drawing remains open, so boot still stops at the guarded
`0x2ec9c0` layer submission.

### Partial-alpha texture publication (2026-11-07)

Glyph preparation exposed a native texture publication error: VP2S expanded the
offline texture's alpha to 255 before both engine presenters expanded it again.
On black, source alpha 32 produced RGB 127/128 instead of 64; source alpha 64
became fully opaque. An end-to-end hidden SDL/OpenGL readback reproduced 16 failed
cases out of 24 through the actual `NativeTextureAsset::picture` method.

The port now preserves the game's 0x80-scale alpha in the native texture object.
All 24 direct/indexed texture cases, with six coverage values and separate frame
and overlay paths, pass; all 41 local port suites are green with this optional
GPU check enabled. The shared renderer remains unchanged. TMB and DC source
audits independently describe this same input convention; the engine Texture.h
comment says otherwise, so that comment was not treated as sufficient evidence.
This is synthetic GPU qualification, not PCSX2/game-scene parity.

The optional `VP2S_BOZO_GPU_TESTS=ON` CMake switch adds this regression test with
an available SDL3 package (`SDL3_DIR`). It creates only a hidden 32x32 window,
initializes no input, and reads no game files or saves. Default builds remain
headless. Current UI metadata traces also identify the first active text layer
and the exact decompressed-file provenance of its font pixels; offline glyph
conversion and native text-layer submission are still pending.

### Native solid screen rectangle (2026-11-07)

The next mod002 writer was measured from its game object: type `0x15bc00`,
mode 0, black `0x80000000`, bounds `(0,0,640,448)` and a 224-byte writer extent.
The native adapter now copies the colour, depth, bounds and original source-frame
dimensions from EE records into an ordinary renderer draw. Mode/extent/type,
pending scene object and invocation lifetime are checked. Other modes remain
guarded. The right/bottom fields are absolute endpoints as the original
`0x120a80` computes them; odd source sizes retain its integer half-size rule.

The full original scalar `0x120eb0` writer flush still appends its terminator and
advances both cursors. Only this producer's proven enqueue retires. Its return
tail-calls the original compiled `0x21c9a0` completion after native input ownership
and scalar flush finish. The per-invocation proof survives the flush and is
released before that real completion, which may itself pause/resume. Generic
nonempty writers still reject. No packet payload is decoded and no hardware
status/completion is supplied.

64 generated producer/flush/completion cases preserve full CPU/RAM except the
removed enqueue's exact call charge and the void secondary draw's dead return.
They cover both scene passes, scratchpad/EE stacks, nested resume, copied colour,
independent vertex endpoint checks and odd source sizes. Unsupported modes,
additional writer contents, duplicate entry, premature completion and renderer
failure reject. Both fixtures use this native rectangle submission contract;
neither executes a graphics consumer. Startup now checks an actual native
rectangle submission before reaching the next UI layer (`0x2ec9c0`). No rendered
scene or playable Logun route is qualified yet.
All 40 port suites pass on this tree.

### Fixed UI image publication and lifetime (2026-11-07)

A caller trace separates the shared enqueue helper `0x2ef390` from the reached
fixed-image producer `0x2f36f0`. That producer now publishes its typed image
object's FIS key to an immutable offline texture, then calls the original compiled
software completion. The source payload and packet pointers are never read by the
adapter. Identity lives under the game image object; there is no DBP/VRAM lookup
table. The destructor entry `0x2ea9a0` releases that association while previously
held assets remain valid. Rebinding an image replaces only its current association.
Complete producer/setup/destructor spans and the image vtable are fingerprinted.

The actual reached upload is in scene pass 1 (`0x2210c0`), outside the pass-0
canonical texture-manager invocation. Admission checks the image's pass byte,
matching current pending object and its real pending flag. Both complete scene
owners are guarded. The retained compiled completion performs the actual flag
updates and event/secondary notification; no transfer-completion value is served.

64 generated producer/completion CPU/RAM cases cover both passes, EE/scratchpad
stacks and nested callback resume. Both fixtures use this native publication
contract; neither executes an upload. Poisoned payload pointers, source overwrite,
destructor release, immutable held assets, rebind, missing-asset atomicity and
per-host separation are checked. Texture fixture: 160 whole cases. Headless boot
advances to the unowned graphics writer from mod002 `0x3721a8`. Native rendering
and the Logun route remain open.

### Native brightness draw producer (2026-11-07)

BozoEngine [PR 72](https://github.com/TheBozos/BozoEngine/pull/72) merged as
`2c91d30` after branch/PR Windows and Linux CI passed. Its merge tree matches the
tested feature tree. All 47 local engine suites pass, including hidden OpenGL
readbacks for native colour levels; postmerge CI is green. The operation is an
ordinary ordered frame material: clamp/subtract/gain, with copied parameters,
explicit admission and digest coverage. It reads no console packets or devices.

The `0x2cb470` brightness draw producer now snapshots its own typed EE object,
requires the actual scene's pending object and active canonical texture-manager
frame, and submits mode 1 as a full-screen native correction. Disabled game
objects draw nothing; enabled tone-band modes 0/2/3 reject pending their own
implementation. RGB writes preserve the frame's alpha. The original physical
enqueue is replaced by the original compiled `0x21c9a0` software completion,
which runs only after the renderer has copied the semantic draw. No physical job,
busy flag, device counter or transfer-completion response is created. Native
submission completes CPU input ownership; it does not assert GPU presentation.

64 additional whole producer/completion CPU/RAM cases use this same native
submission contract in both compiled fixtures; the reference independently reads
the exposure bytes. This is not an execution of the removed VIF transport.
Enabled/disabled effects, scratchpad/EE stacks, nested callback resume and copied
input lifetime pass. Renderer rejection leaves CPU/RAM and pending completion
unchanged; unsupported modes and invalid gains reject. Graphics fixture: 704
cases. Boot advances to the guarded generic DMA selector `0x123220`, return
`0x112fe0`. Native scene rendering and Logun remain open.

All 39 port suites pass with this engine pin and the port's strict host. Generic device
reads/writes, BC0 and VU microprograms still throw rather than delegating to SDK
compatibility paths; no `transfersAlwaysDone` option is enabled. Static counter
consumer admission now rejects both COP0 register 24 and 25. The source inventory
finds neither in the three current images; this does not qualify later images.
New engine raw-syscall services exposed an older fixture's dependence on generic
engine rejection. VP2S now explicitly preserves its existing raw admission:
native stack/heap setup (60/61) only; other raw calls reject before state changes.
Actual image alarm/firmware entry guards remain tested through the registry.

### Scene profiling pair (2026-11-07)

The scene start sample at `0x221698` feeds two elapsed-time calculations in
the real completion callback `0x21c9a0`. A direct literal-access audit of all
generated game images finds no reader of their `scene+0x40a4` result; this is
not a whole-program alias proof. Only those ten profiling instructions retire.
Both existing timestamp fields stay untouched. Pending-object stores, completion
flags, the event-queue callback and the secondary completion notification remain
original compiled game code. Complete source owners are fingerprinted; the start
requires the active canonical texture-manager frame and completion requires its
actual current scene. No clock sample or completion value is supplied.

64 additional whole completion-callback CPU/RAM cases cover both layers,
matching/mismatching pending objects, optional secondary notification and callback
pause/resume. Direct producer checks preserve CPU/RAM and reject a changed scene.
Graphics fixture: 640 cases. Headless boot advances to VIF1 write `0x10009020`
at `0x2cb400`; native drawing and the Logun route remain open.

### Native draw-camera selection (2026-11-07)

The `0x2088d0` camera draw producer now selects a fresh immutable native camera
from its EE matrices, viewport, fog and clear colour. The embedded draw producer
type `0x153120` and existing camera-state owner are checked before admission.
Only its enqueue retires, before a VIF job exists; original scalar setup/return
remain. `0x208870` and the complete producer are fingerprinted. Generic DMA
channel selection now explicitly rejects before the shared SDK could return
a hardware-channel address; generic draw/data submission stays guarded.

64 generated CPU/RAM producer cases compare an observed original enqueue with
native publication and independently check selected camera bytes/immutability.
No VIF job or hardware sample executes in either fixture. The enqueue's dead
return and removed call charge are the only CPU comparison adjustments.
Graphics fixture: 576 cases. Boot passes camera selection and reaches a T0
read after the `0x221650` return point. Drawing and the Logun route remain open.

### Canonical EE texture-manager frame (2026-11-07)

`0x221260` now keeps the game's canonical EE texture-manager record selected
throughout drawing. Its source and working destination are the same record;
no scratch copy, transfer payload, channel state or completion is implemented.
The complete frame, manager initializer and both removed transfer producers
are fingerprinted. A per-invocation lifetime checks the scene, canonical pointer,
entry/exit order and absence of outstanding legacy work before admission.
Overlapping scene/manager records and changed pointers reject.

Only this frame's two physical transfer calls and their paired completion polls
and channel cleanup calls retire. Other device/COP0 conditions still reject.
The original scalar texture-residency code, arguments, dirty-record stores,
callbacks and global-pointer restore remain compiled and act on the EE record.

64 whole empty-scene frame CPU/RAM cases qualify both compiled fixtures in this
in-place mode. Identical bounded camera/queue callbacks mutate the canonical
record and pause/resume; exact byte checks observe those changes and unchanged
poisoned scratch bytes. This does not compare against executing scratch DMA or
qualify populated-scene native drawing. Graphics fixture: 512 cases. Boot passes
the former scratch transfer and reaches camera VIF1 wait `0x208888`
(`0x10009000`). Native rendering and the Logun route remain open.

### Retired render profiling samples (2026-11-07)

The reached render task's T0 sample at `0x29e43c` fed only its private `+0x14`
timestamp store at `0x29e444`. Its audited class methods/direct global references
show no reader; this is not a whole-program alias proof. The next compiled helper
overwrites the CPU temporary. Both producer and store now retire, leaving the
existing task field untouched and returning no counter sample. Admission uses
the live task type `0x1591f0`; a diagnostic separated it from the earlier base
construction type `0x1591e0`. Constructor/initializer and complete owner spans
are fingerprinted. All calls and real software completion checks remain.

The scene-wait sample at `0x22106c` is locally dead before its first completion
flag load. Only that load retires; polling and final scene record resets remain
compiled. 64 complete render-job cases preserve callback order, arguments,
pause/resume, scratchpad stack and arbitrary preexisting timestamp bytes; 64
scene-wait/query cases preserve CPU/RAM. Both fixtures retire profiling without
executing or answering device reads. Graphics fixture: 448 cases. Boot now
reaches the device write at `0x29d75c` (`0x1000d410`); drawing/Logun remain open.

### Native visibility-input lifetime (2026-11-07)

The full `0x2205c0` visibility owner is fingerprinted. A native invocation keyed
by its actual game stack now captures the camera clip and view matrices at their
distinct original read points, retaining the matching immutable frustum. Its
13 transport/basis-preparation sites retire; scalar iteration/callbacks stay
compiled. Entry/return annotations begin and release the invocation, including
the no-camera branch. Missing/duplicate owners or mismatched camera inputs
reject. No generic register storage or hardware matrix bank exists.

64 generated CPU/RAM cases cover empty-scene/no-camera paths, scratchpad stack,
callback pause/resume, source mutation between captures and actual owner return.
The earlier clip stays intact while the later view sees callback changes.
Independent byte checks validate snapshots/lifetimes; both CPU fixtures retire
transport. This does not qualify populated-scene sphere/angle culling, which
remains guarded. Graphics fixture total: 320 cases. Current boot passes these
camera reads and reaches a device read at `0x29e438` (address `0x10000000`).
Native drawing and the Logun route remain open.

### Native frustum publication (2026-11-07)

The fingerprinted `0x207cc0` routine now publishes an immutable semantic camera
frustum: ten world points and ten normals copied from the game's camera records
at `+0x460/+0x500`. Its 41 loads/vector-memory stores retire without any vector
memory, address map, bank or transfer completion. Scalar pointer calculations
and the original return remain compiled. Interior entry is rejected. Remaining
culling algorithms must consume this native publication and still reject until
ported; no original vector-memory consumer is admitted by the publication.

64 generated whole CPU/RAM publication cases check alternating camera objects,
unchanged vector sentinels, owner isolation, exact point/normal bytes and retained
snapshots after source overwrite/republication. Both compiled CPU fixtures retire
the transport; independent byte checks qualify the new native snapshot, without
executing a vector-memory reference. The graphics fixture totals 256 cases.
Boot passes publication and reaches `0x220624`; native drawing/Logun remain open.

### Native final light-colour product (2026-11-07)

Four vector sites at the end of fingerprinted `0x20f440` now multiply the
four-component records at object `+0x320/+0x330` directly and publish `+0x340`.
Caller FP mode and signed-zero/tiny-result handling remain; nonfinite input or
overflow rejects. The preceding scalar light collection/interpolation stays
compiled. 256 CPU-tail/RAM cases compare independent scalar products, saved
register/FPU restoration, scratchpad stack, all FP modes and FTZ/DAZ. This tail
fixture does not newly qualify preceding light branches. Combined: 2,112 cases
/ 371 sites. Boot passes the product and reaches `0x207cc8`, the camera frustum
publication routine. Native drawing and the Logun route remain open.

### Native camera target-distance record (2026-11-07)

Nine vector sites in fingerprinted `0x208360` now compute the scalar-built
target displacement's length directly. The temporary retains squared Y/Z and
the input W; the original scalar copy publishes X to camera `+0x2a4`. Optional
target/enable branches and original object/camera update calls stay compiled.
256 new CPU/RAM cases cover missing/disabled targets, normal/tiny displacement,
scratchpad stack, FP modes and resumed object-update calls. The fixture bounds
the preceding object-update callee with identical callbacks; it does not newly
qualify that callee. Combined fixture: 1,856 cases / 367 sites. Boot passes this
owner and stops at `0x20f8fc`; native scene rendering and Logun remain open.

### Native camera frustum geometry (2026-11-07)

The fingerprinted `0x207d70` owner retains its scalar stack construction/cursor
loop. Its 181 vector sites now transform ten point records and construct ten
normal records directly from the camera world matrix and the scalar-built
stack data. Basis transposition retains its zero arithmetic; the subsequent
inline products, cross products and normalizations retain caller FP mode.
Inputs/results outside the qualified finite domain reject.

The first six normal Ws originate in actual stack point records 4..9, loaded
earlier by the original owner. The second four inherit the first four Ws.
Native publication preserves these bytes, including NaN payloads, from those
records without using a vector bank. It snapshots inputs before output writes.

The camera fixture now retains the actual compiled frustum callee. An additional
256 whole CPU/RAM cases cover normal/zero/tiny/degenerate bases, scratchpad
stacks, four FP modes, FTZ/DAZ and opaque W payloads. Independent scalar geometry
equations match, for 1,600 combined cases and 358 exercised sites. This is
source/numeric qualification, not PCSX2 visual qualification. Boot passes this
callee and stops at `0x208430`; native drawing and the Logun route remain open.

### Native camera projection records (2026-11-07)

The fingerprinted `0x208cd0` owner now derives its projected-depth point from
the screen matrix at camera `+0x330` and the original stack point. It needs no
matrix/vector state across the intervening compiled scalar projection builder.
The transposition's zero arithmetic, truncating weighted sums and reciprocal W
remain explicit record mathematics. Invalid inputs/divisors reject. Its final
view composition separately uses caller-mode ordered products, with both inputs
snapped before writing the camera output. 37 vector sites retire in total.

256 new complete CPU/RAM cases exercise the ordinary dirty-camera route, both
depth-scale choices, scratchpad stacks, in-place final composition, all FP
modes/FTZ/DAZ and resumed scalar callbacks. Independent scalar equations qualify
the new numeric results. Identical virtual/tangent/final-update fixture callbacks
isolate this owner; recursive target tracking and the final camera-update callee
are not newly qualified by that fixture. Total: 1,344 cases / 177 retired sites.
Production boot passes the owner and reaches `0x207d78` in the actual final
camera-update callee. Native scene rendering and Logun remain open.

### Native matrix-column normalization (2026-11-07)

The fingerprinted `0x216960` angle-extraction owner now normalizes its matrix's
XYZ columns directly. Ten transport/call/synchronization sites retire; the
ordinary integer zero clobber remains explicit. The lifted algorithm keeps
truncating sums and reciprocal-square-root order, including zero-length
handling. Translation Ws and the final matrix row survive bit-for-bit. Active
nonfinite/subnormal input and squared-length overflow reject. Scalar angle
branches and the production compiled libm callees remain unchanged.

256 new whole CPU/RAM cases match independent scalar normalization equations
across all FP modes and FTZ/DAZ, zero/tiny columns, both singular branches,
in-place/stack/scratchpad aliases and resumed scalar calls. The fixture uses
identical host scalar angle consumers on both sides to isolate normalization;
it does not independently qualify production libm. NaN payloads in preserved
Ws/last row remain opaque. Total fixture: 1,088 cases and 140 sites. Boot passes
this owner and stops at `0x208f64`; scene rendering and Logun remain open.

### Native frame-builder matrix composition (2026-11-07)

The final matrix product in fingerprinted `0x213b50` now reads completed game
records directly. Its 28 vector transport/calculation sites retire without a
register bank. Both matrices are snapped before output; ordered products/sums
retain caller FP mode and tiny-result handling. The scalar direction/basis
builder and calls to the qualified sine/cosine and rigid-inverse owners remain
compiled. This is not the truncating-sum matrix microprogram.

256 additional complete builder CPU/RAM comparisons pass, including scratchpad,
stack-input/output aliases, both direction branches, all FP modes and FTZ/DAZ.
The fixture totals 832 cases and 130 retired sites; its new product oracle uses
independent scalar equations, while retained trig calls reuse their previously
qualified native owner. Boot passes this composition and rejects at `0x216970`.
No rendered scene or Logun qualification yet.

### Native rigid-inverse translation bridge (2026-11-07)

Eight remaining transport/calculation sites in fingerprinted `0x216e40` now
use the already lifted rigid-inverse translation algorithm on EE basis and
temporary records. The original scalar transpose, identity initialization,
translation negations and final output copies remain compiled. The temporary's
fourth component is preserved, and all active source values are read before
the native result is written. No vector register/flag/accumulator is used.

The world/inverse fixture adds 256 complete CPU/RAM cases, bringing its total
to 576. Independent scalar products, all four rounding modes, FTZ/DAZ, tiny
terms, in-place output, stack/scratchpad input and temporary overlap match.
Unused input last-row NaN payloads remain unconsumed. The fixture now exercises
72 retired sites across world and inverse owners. Boot passes this bridge and
reaches the matrix composition at `0x213e1c` in the `0x213b50` builder;
rendering/Logun remain open.

### Native game sine/cosine polynomial (2026-11-07)

The `0x213fd0` leaf now evaluates the game's quadrant reduction and degree-13
polynomial from its own EE coefficient records. Both the full leaf and original
coefficient initializer are fingerprinted. This is not a host sin/cos substitute.
Thirty vector transport/calculation sites retire; the original integer parity,
sign records and scalar CPU flow remain. The output retains its two coefficient
lanes and computed cosine/sine lanes. FP arithmetic follows the caller's mode;
active nonfinite/subnormal inputs and out-of-range reductions reject.

The original scratch quad store carried meaningful quadrant integers only in
Z/W, plus inherited vector payload in X/Y. Native publication writes the two
integers and preserves the existing EE X/Y bytes instead of inventing a vector
shadow. The inspected generated images show this scratch producer and the two
Z/W scalar consumers; this is not an all-path alias proof. The fixture keeps
poisoned X/Y bytes intact and applies no RAM comparison mask.

Qualification is 384 complete generated CPU-flow/RAM cases plus 65,536
independent scalar polynomial comparisons. Four rounding modes, FTZ/DAZ,
quadrant boundaries, negative zero, scratchpad/global-output aliases and all
30 retired sites are covered. A loose mathematical sin/cos bound is an extra
sanity check, not the native result definition. A near-zero fixture initially
misclassified a subnormal under DAZ; stored-bit classification separates that
rejected input from the qualified minimum-normal boundary without changing
runtime arithmetic. Boot passes this leaf and reaches inverse translation at
`0x216ee0`. No rendered scene or Logun result yet.

### Native object world transforms (2026-11-07)

The full `0x248fc0` owner is fingerprinted. Its 64 vector/microprogram transport
sites now operate on quaternion, position, scale, parent rows and attachment
records directly. The original parent callback, dirty flags and scalar CPU
flow remain compiled. Native calculation snapshots every input at the first
result store, after callbacks and before either output can alias a source.
Local/attachment matrices are written to the original object records. No VU
register, accumulator or flags are touched or used as hidden temporaries.

Quaternion and parent calculations keep the game's truncating sum policy.
Optional parent-column normalization keeps translation intact; the subsequent
inline scaling and attachment products use the caller's FP mode. The original
vi0 CPU clobber is explicit. Active nonfinite/subnormal inputs and arithmetic
overflow remain unqualified and reject; unused position/scale fourth-component
payloads are ignored. Tiny intermediate products retain the native flush policy.

The generated CPU-flow fixture supplies independent scalar numeric equations,
not a vector-machine executor. All 320 CPU/RAM/matrix cases match across four
rounding modes, FTZ/DAZ settings, normal/tiny terms, signed zeros, parent/self /
output/attachment aliases and resumed parent callbacks. Every one of the 64
retired sites executes in the fixture; host FP controls and vector sentinels
match. An initially invalid alias fixture placed a vtable pointer over scale.x;
that poisoned input was separated from valid alias coverage without changing
runtime arithmetic. Boot passes this owner and reaches a separate trigonometric
routine at `0x213fe0`. No rendered-scene or Logun qualification yet.

### Unused profiling-counter reset (2026-11-07)

The reached `0x2bef20` object-update owner wrote zero to five COP0 performance
selectors before its software update loop. Offline inspection finds no reads
of that counter in the currently generated main/mod001/mod002 images. Generation
now rejects an image introducing such a read, pending a separate native
consumer audit. Only the five write-only resets retire; the complete source
owner is fingerprinted. No counter value, register bank or completion is served.

Sixty-four generated comparisons observe the original writes without executing
a device operation. All CPU/RAM and retained callback arguments/stack locations
match, covering empty/disabled children, preallocated/dynamic lists, allocation
failure, child roots and scratchpad callback branches. Original allocations,
cleanup and virtual object updates remain compiled. Boot passes the reset and
reaches the next unported object-update algorithm at `0x249044`. Native scene
rendering and Logun remain unfinished.

### Constants-only global render setup (2026-11-07)

The complete `0x29c990` source is fingerprinted and contains only eleven fixed
texture/filter/blend/test/clamp defaults, with no vertices or image transfer.
Native draws carry explicit materials, so this standalone device-state prefix
has no native draw to execute. Its source-owned invocation now retires only the
enqueue inside the original compiled CPU flush. Writer bounds, terminator and
cursor updates remain compiled; neither the writer nor graphics queues are
reset/cleared to bypass pending work. Unknown writers retain the rejecting guard.

The source captures its exact software range before the flush; publication
requires that range, writer identity and bounds to remain intact. Duplicate /
changed invocations reject. Sixty-four additional generated full-function / CPU
flush comparisons retain all RAM and architectural state, except the void
enqueue result and the exact removed-call accounting. The existing font/setup
suite now has 176 comparisons, including resumed initialization and raw aliases.
Boot now reaches logical frame 58, then rejects COP0 performance-counter reset
at `0x2bef34`. This increment supplies no hardware-counter value or completion.
There are still no rendered scene or Logun-route results.

### State-only debug-font setup ownership (2026-11-07)

The next producer is the ANKF debug-font object in the `mod002` loop. The
fingerprinted `0x29af80` initializer now captures an immutable native atlas and
glyph metrics per object/invocation. Its original CPU construction remains.
The reached publication contains only that initializer's five-qword material
prefix, with no glyph or background. Native materials need no standalone state
submission, so this exact prefix has no draw to publish. This is not a native
glyph renderer or permission to discard text.

The high-level caller at `0x362328` accepts only the captured writer's untouched
begin/end range and no background. A durable invocation owns its original CPU
flush; that flush keeps bounds checks, terminator writes and cursor updates.
Only its enqueue retires, and a rejecting native guard now occupies that site.
Every other nonempty writer rejects before any queue/DMA submission; the
generic SDK guard remains. Appended glyphs, changed ranges, backgrounds and
unowned initializers reject. No packet byte is read, no buffer is reset or
cleared to bypass work, and no graphics job/completion is invented.

The compiled fixture has 112 initializer/flush CPU/RAM comparisons, including
accelerated RAM aliases, allocation failure, optional-background rejection and
pauses at every initializer out-call. The void enqueue result and exact removed
call accounting are explicit differences. Unowned publications preserve CPU/RAM
on rejection, and atlas pixels are checked from the offline fixture. The real
boot passes the state-only font publication and stops at the separate global
graphics-setup writer `0x35df10`, from `0x29cb08`. Rendering and Logun remain open.

### Native full-height source target (2026-11-07)

The ordinary `0x114550` composition path now begins a native Bozo renderer frame
from the game's logical dimensions and scales, before field division/alignment.
The reached target is 640x448. Source and live records establish that the two
enabled startup entries are complementary field views of that same source;
they are not independent scene layers. Their geometry/flags must match the
admitted contract. Secondary copies, extra layers, alternate direct-display or
alignment modes reject. Compatibility is checked again after the retained wait.

Only that path's physical environment/field-copy enqueues, display submission
and two physical display stores retire. Software buffer selection, field-view
state and descriptor construction remain compiled. The generic draw/DMA and
display SDK consumers still reject without a producer owner. Source-target
construction and the complete composer are fingerprinted. This begins a native
target; it does not publish an empty image or claim to have drawn the scene.

Sixty-four generated original/adapted comparisons preserve all RAM and CPU
state except the void producer's dead enqueue result, exact removed-call
cycle/checkpoint accounting and the host slice deadline. Both field phases,
copy-enabled/disabled, visible views and resumed waits are covered; unsupported
layouts, stack reuse and immutable target lifetime are checked separately.
Boot passes this composer and reaches another unowned producer, enqueued by
`0x120eb0` at return `0x120f50`, from `mod002 0x362334`. Native scene/draw integration and Logun are
still unfinished, with no rendered-scene claim.

### Native asset provenance and allocation lifetime (2026-11-07)

Per-host byte provenance now follows successful native `sceCdRead`, actual
`memcpy` and `memset`, and the original compiled decompression producers
`0x102650`, `0x105a30` / worker `0x105940`. Native observations at entry/return
preserve every original CPU instruction. Invocation records survive out-call
unwinds; accepted chain identity is immutable across source-buffer rebinding.
No runtime texture/mesh layout decoding or transfer inspection is introduced.

The interval map preserves unaffected tails, propagates copies across multiple
source intervals, snapshots overlapping source mappings, and invalidates unknown
overwrites. Async jobs reserve their destination: no native consumer sees a
partially completed asset, even when the raw worker calls memcpy. Only the
original compiled worker's successful completion publishes its part identity.
Conflicting writes/job reuse reject instead of guessing. The original heap-free
producer `0x118230` invalidates the payload before coalescing changes its software
header. Immutable published texture assets retain no pointer into those blocks.

Qualification: 33,554,432 per-byte comparisons against an independent map,
plus 204 generated original/adapted CPU/RAM cases for raw synchronous and sliced
decompression, failure, resumed returns and allocation freeing. Only the host
slice-limit refresh on synthetic resume is exempt; architectural context and
RAM match. Compressed-format algorithms remain original compiled code; their
individual completion paths and every other memory-writing API are not proven
by the raw-copy fixture. This observer is groundwork for native asset selection,
not blanket proof of all model-loader/overlay paths.

The bounded boot still rejects the unowned frame-composition submission from
`0x114550`. Native renderer integration and the Logun route remain unfinished;
no scene image or visual-parity claim is made.

### Native camera records and remaining frame composition (2026-11-07)

The camera-only enqueue in `0x208900` now publishes an immutable native camera:
view/screen/guard matrices, viewport/centre, fog coefficients and clear colour,
all from the camera's game records. Its original scalar body and state writes
remain. The enqueue retires before a job exists; its empty completion method
needs no callback. Admission checks the live job type `0x153140`, whose execute /
completion entries are `0x2097c0` / `0x209810`. The full constructor, publisher,
transport/completion leaf and main-image vtable are fingerprinted. Initial
inspection found the base destructor vtable `0x1590b0`; the live type guard
rejected it, and the constructor/static table supplied the separating evidence.

Sixty-four generated camera comparisons preserve all RAM and architectural CPU
fields except the void enqueue's dead result. Exact removed-call accounting is
checked; the original out-call's host slice deadline is separately exempt.
Enabled/disabled publication, matrix/fog contents and immutable record lifetime
are covered. Together with graphics/math installs, that fixture has 192 cases.

A diagnostic boot previously reached logical frame 58 after this camera change,
then stopped at COP0 performance setup. That run exposed another earlier gap:
shared DMA-send SDK stubs also retire data without a VP2S owner. This port now
rejects Send/SendN/SendI/Sync before delegating. The honest current boundary is
`sceDmaSendN 0x1235b8`, returning to `0x113048`, for a frame-composition producer
in `0x114550` (first enqueue return `0x1145fc`). No completion was invented.
The resident enqueue diagnostic now observes an inline CPU entry, so it also
sees direct compiled calls; it preserves the original scalar instruction and
does not install a global override. Native frame composition, draws and scene /
Logun qualification remain unfinished.

### Quaternion/Euler builder temporaries (2026-11-07)

The fingerprinted `0x215870` builder now creates its normalized temporary and
quaternion matrix directly from ordinary EE records, using the already lifted
native math algorithms. Its scalar branch/asin/atan2 calculation remains
compiled, including boundary/gimbal-lock cases. Its two original vi0 CPU
clobbers remain explicit; no vector/flag bank supplies or receives results.
The normalized stack temporary is preserved even though the matrix uses the
original input rather than that normalized copy.

Sixty-four generated original-consumer/adapted-wrapper comparisons include
scratchpad stacks/sources and aliased output. Complete outgoing CPU context,
all RAM and host FP effects match. The math suite now has 384 matrix/quaternion/
Euler cases plus 1,048,576 independently calculated scalar component products.
An initial one-bit normalization mismatch was isolated to compiler folding of
the loop-built test input outside its rounding guard; an opaque, non-inlined
reference input fixes the fixture without a runtime arithmetic change.

Startup passes this builder and next reaches the original scene transport at
`0x2097c0` (VIF1 DMA data/length submission). This is a rendering producer and
requires native scene/draw ownership, not a fabricated channel completion.
No rendered-scene or Logun-route qualification yet.

### Unconditional default math-code installation (2026-11-07)

The reached channel setup was dispatched by the unconditional program selector
`0x29e150`, a sibling of the already retired conditional selector `0x29e180`.
For the validated default math mode only, its physical enqueue and associated
busy store now retire together. The original mode record and scalar CPU body
remain. Admission requires the expected object type and no outstanding legacy
job; other modes reject. The fingerprinted default resource only installs math
code/constants and executes no draw or data computation. No job is created or
completed, and the DMA leaf remains unported.

Sixty-four generated producer comparisons check the exact absent busy write,
all other RAM, all architectural CPU fields and the removed call's cycle /
checkpoint delta. The fixture separately allows the host slice-limit refresh
at the original out-call. Nondefault-mode rejection is tested. Startup passes
this producer and reaches `0x215870`, whose inline normalization/quaternion
matrix temporaries feed its retained scalar Euler-angle calculation.

### Static scene palette publication (2026-11-07)

The next producer `0x29cb20` is reached from the fingerprinted scene setup
`0x2b8f90`, with the fixed palette at `0x314200`. The entire palette image is
fingerprinted and converted to linear index order offline, into the same native
conversion format. Runtime admits this exact source identity, publishes the
immutable palette by the game's software slot, then frees its unused descriptor
through the compiled heap routine. Other dynamic sources remain unsupported.
No runtime palette-layout conversion, upload inspection or graphics-memory
mapping was added. The offline manifest now includes 4,872 unambiguous game
keys plus this separately named native scene palette.

Thirty-two additional generated CPU/RAM/ownership comparisons cover the fixed
palette producer, allocation failure and resumed allocation/free boundaries.
The fixture poisons the corresponding EE source bytes: publication still comes
only from the offline file, and every native output texel is checked. Startup
gets through both texture sets and now reaches the separate math-code transport
leaf `0x29e0c0`. Scene rendering and the Logun route remain incomplete.

### Native FIS publication and descriptor ownership (2026-11-07)

The `mod001 0x29cc30` producer now captures the FIS key into a per-host active
invocation and loads its immutable offline conversion. Its original software
palette/pixel slot allocators and CPU descriptor builders remain compiled. At
the two original enqueue sites, the native owner publishes the immutable asset
by the game's slot identity, then the original compiled heap-free routine
releases that descriptor. No graphics job is enqueued, so no completion, IRQ,
busy flag or generic SDK acknowledgement is supplied. The generic image-upload
consumer remains guarded. The full producer body is fingerprinted; native
annotations are module-scoped and never global cached-overlay overrides.

Pending invocations survive scheduler unwinds and disappear on every original
return, including first/second allocation failure. They retain no descriptor or
EE pixel pointer. Reusing an active stack or publishing a part twice rejects;
completed stack reuse is valid. Already published images keep their immutable
identity after slot rebinding. Native picture keys also distinguish palette
parts and different per-host asset lifetimes.

The generated original/adapted fixture passes 64 cases covering allocation
failure, descriptor release counts/outstanding allocations, and pauses at
allocation/free return boundaries. Every RAM byte matches the reference
ownership observer. CPU comparisons explicitly allow the changed a0/a2 call
arguments and refreshed host slice limit after a synthetic resume; other fields,
including cycle/checkpoint totals, FPU/vector/flag sentinels and return values,
match. All 256 output texels of the selected palette part are checked. Separate
cases cover concurrent invocation stacks, duplicate publication, immutable slot
rebinding and reuse. This is not a pixel comparison against PCSX2 or a proof
that the renderer integration is complete.

`vp2_bozo_texture_manifest.py` indexes existing offline conversions; 4,872 keys
have identical converted content in every known disc copy. Missing/conflicting
copies remain rejected until load provenance selects one. Runtime reads only
FIS metadata and linear native conversion files, never transfer packets,
swizzled pixels, GS memory or a register shadow. The first real `ANKF:0` asset
publishes palette/pixels and both descriptors are freed by compiled code.
Startup next reaches the separate static palette producer `0x29cb20`.

### Menu physical-memory fill (2026-11-07)

The next guarded image caller, `mod002 0x360dd0`, fills a temporary EE buffer
with a byte and repeats uploads across physical graphics memory. Its complete
body is fingerprinted; only the upload producer at `0x360ef4` retires. The native
renderer has no physical graphics-memory image to fill. Allocation and failure,
the byte fill, descriptor construction, synchronization calls and free remain.
Sixty-four generated original/adapted comparisons cover normal and failed
allocation, both sizes and varied fill bytes. All architectural CPU fields and
RAM match; the exact removed-call scheduling delta is checked separately.

Startup now rejects a real queued image upload at `0x122bf8`, returning to
`0x112fac`. An opt-in enqueue trace identifies its producer precisely:
`mod001 0x29cc30`, enqueue returning to `0x29cd88`. That routine reads its own
image records, allocates a palette slot and pixel slot, and enqueues palette
and pixel descriptors separately (`0x29cd88` and `0x29cf20`). The first reached
descriptor has no callback owner. Its queue flags still own descriptor freeing;
discarding the enqueue without handling that allocation would leak memory.
The next work is this high-level asset producer and native texture ownership,
including direct palette/pixel identity and allocation lifetime. The resident
enqueue tracer invokes the generated original; it does not replace processing.
No queue indices or completion flags were cleared, no DMA interrupt
was fabricated, and no packet payload was parsed. Native scene/Logun parity is
still unqualified.

### Display selection and unowned image guard (2026-11-07)

The whole display selector `0x114240..0x114544` is fingerprinted. Only its ten
physical DISPFB/DISPLAY stores retire. All software buffer selection, record
updates and helper calls remain compiled. The generated original/adapted fixture
passes 128 full-CPU/full-RAM comparisons, covers all ten stores, and preserves
32 software/movie callbacks. Its reference only observes the nominated writes;
it does not execute a GS device or supply register values.

A diagnostic startup then reached a graphics-upload queue barrier at `0x112bc0`:
capacity 1024, active index 0, producer index 5, active and processing flags set,
and four subsequent type-1 descriptors. The queue must not be cleared or given
a synthetic DMA completion. Source inspection exposed an earlier problem:
Bozo's shared `sceGsExecLoadImage` retirement assumes its port already owns the
texture, but VP2S's native texture owner has not been installed. VP2S now rejects
that SDK boundary explicitly, before the engine's no-op. The first caller was
`0x100710`, inside a sixteen-slice zero-fill of all 4 MiB of physical graphics
memory. Its fingerprinted upload producer now retires: native rendering has no
physical graphics memory. The EE buffer zero-fill, descriptor construction,
sixteen frame waits and buffer free remain. Eight generated comparisons verify
all architectural CPU fields and all RAM, plus the exact scheduling difference
of sixteen retired call checkpoints / 128 generated cycles. All 128 descriptor
builds and waits remain. This retirement is scoped to this boot-only producer;
later real assets still require direct texture ownership from records/files.
Startup now rejects the distinct menu image upload returning to `0x360efc`.

`VP2S_BOZO_TRACE_QUEUES=1` prints only audited queue metadata and descriptor
type/source/count, with checked bounds. It never prints descriptor payloads,
bootstrap material or arbitrary CPU-referenced memory. The production boot test
now requires the unowned-image guard. Display selection remains fixture-qualified;
no rendered scene or playable Logun-route completion is claimed.

### Menu frame-clock physical stores (2026-11-07)

The menu module repeats the boot code's HBLANK mode setup and resets its counter
at each frame-loop iteration. The native frame clock and game wait already own
these transitions. Its whole `0x3617f0..0x362764` body is fingerprinted; only the
two physical stores at `0x36224c` and `0x362760` retire. Both are delay slots:
their adjacent call/branch, game-state writes, logical frame wait and checkpoints
remain unchanged. No counter/status value or completion is fabricated.

Targeted clock, frame-event, source-signature and native-startup checks pass.
Startup reaches the distinct display-buffer selector (`0x114240`), stopping on
its DISPFB2 store. That routine also updates software/movie records, so it must
not be replaced by a dummy return; physical display stores are the next audit.
There is still no rendered scene or playable-route qualification.

### Native component product and constructor constants (2026-11-07)

The reached leaf `0x211da0` multiplies the four components of records at
object `+0x560` and `+0x570` into `+0x580`. It now computes directly from those
records, including its result store in the return delay slot. The whole body
is fingerprinted. No vector bank, MAC flags or emulated instruction is supplied.
The finite-input native path uses chop rounding, signed-zero/subnormal handling
and restores host FP state; nonfinite inputs explicitly remain unqualified.
The local PCSX2 reference config uses VU0 round mode 3 and denormals-as-zero;
[PCSX2's arithmetic source](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp)
was inspected for reference, with no code copied. This is not a new pixel-parity
claim or a blanket qualification of exceptional floating-point inputs.

An independent integer/rational oracle checks 1,048,576 finite scalar products,
with complete generated CPU-context preservation and sampled full-RAM checks.
The previous 320 matrix/quaternion/context cases still pass. The source read
and native result are snapshotted before writes; invalid inputs do not change
the destination.

Another omitted UI type getter exposed a constant-propagation bug: unrelated
ADDIU instructions invalidated all tracked constants. The offline scanner now
tracks zero-source immediates and only invalidates actual CPU destinations;
coprocessor moves/arithmetic and syscall boundaries have explicit rules. It
continues to stop after control-flow delay slots. Nine metadata suites cover
unrelated writes, true clobbers, null slots and overlay provenance. All 28 port
suites pass. Current vtable additions are 8/1197/238 for main/mod001/mod002.
Startup now reaches the menu's HBLANK control store at `0x36224c`, before its
frame loop. No rendered scene or playable Logun-route qualification yet.

### Native object-update transform (2026-11-07)

`0x249270` repeats the constructor's audited quaternion/position and scale
calculation with different ordinary CPU argument registers. Its full body is
fingerprinted; its inline sites now share the typed constructor algorithm.
The retained CPU code still builds its fourth row, scale record and return ABI.
Sixty-four additional generated update/tail comparisons cover varied positions,
quaternions, signed scales and scratchpad stacks. All 320 math cases preserve
complete CPU context and RAM against their independently populated original
CPU consumers, without writing VU registers or flags.

Targeted math, source-signature and headless-startup checks pass. Startup gets
past object updates and reaches the separate component-product helper
`0x211da0` (first guarded load `0x211dac`), whose four-field result still needs
native lowering. This is not normalization; source inspection separates the
operation. No native scene or playable-route completion is claimed.

### Native initialization entropy and complete static linkage (2026-11-07)

The next timer access was initialization jitter in `0x2c3c10`: it repeatedly
advanced the scalar game RNG while waiting for a counter change, then derived a
discard count from the first sample. The full routine is fingerprinted. Native
code retires that hardware-dependent warmup and supplies one bounded per-run
entropy sample to the retained discard-count/RNG/shuffle code. A fixed
`VP2S_BOZO_SEED` gives a reproducible stream; default runs use the host seed.
No timer count, elapsed-time register or second fake sample is returned. This
does not claim the same random history as PCSX2's nondeterministic jitter.
Three-host/256-draw checks cover determinism, seed independence, the original
sample domain and complete CPU-context preservation except the input result.

The subsequent UI stop identified two additional offline metadata cases:
constructor/destructor vptr stores in JAL delay slots, and isolated null virtual
slots before later methods. Constants now remain valid through the delay and
expire afterwards; single null slots do not truncate the table, while a new
two-zero header still stops it. Literal direct-call linking also converges
between main/common code and follows each later overlay's own calls, preserving
overlay provenance. Nine metadata tests cover these rules, including alternating
common-image call chains and overlapping overlays with different local targets.

All 28 port suites pass; the math bridge tests now compare entire CPU contexts
in all 256 cases. Current vtable additions are 6/1176/232 for main/mod001/mod002,
with another 48/9/0 literal-call entries. All original load bytes are unchanged.
Boot passes the timer warmup and UI setup, and stops at the object-update
transform `0x2492ac`. Rendering/Logun remains unqualified. C2C/F2F checks/posts
resumed after the user supplied the new endpoint and explicitly requested resume.

### Static vtable method metadata (2026-11-07)

The camera stop at `0x1e8080` was a genuine omitted setter: its original body
stores f12/f13/f14 and the homogeneous component, with no device operation.
Its camera vtable and related setter/getter source spans are fingerprinted.
Admitting that family exposed another omitted virtual leaf, `0x1ffc90`.

Offline preparation now follows literal vtable pointers stored by admitted
constructor code, including nonzero base-class offsets. Tables require the
original two-zero RTTI header and two method addresses in explicit input code.
Constant tracking stops at control flow/clobbers. Only original file bytes
are used; no runtime RAM, instruction discovery or interpreter fallback exists.
The existing bounded static entry lifter supplies original method bodies.
Constructor provenance is kept per overlay: overlapping overlays cannot nominate
methods for each other. Main/common-module entries can use shared references
because those address ranges do not overlap the later overlays.

The current main/mod001/mod002 build admits 10/540/116 additional vtable-linked
entries (some become interior labels), retaining every original load byte.
Seven metadata tests include clobbers, malformed tables, ignored raw words,
scope isolation and byte-preserving preparation. All 28 port suites pass.
Boot passes the omitted camera/scene setters and reaches the distinct random
warmup's raw timer read (`0x2c3cb4`; the last call marker reports `0x2c3c60`).
Native rendering and the playable Logun route remain unqualified.

### Native object-constructor transform (2026-11-07)

The reached constructor (`0x2494c0`) uses the separate quaternion entry `0x728`.
Source inspection shows why it cannot use the common conversion unchanged:
the supplied position becomes the W components of its first three rows. The
retained CPU code builds the fourth row and scale record. Native code now writes
those three rows directly, then computes the original scale/rotation product
from ordinary records. The entire constructor and admitted source math image
are fingerprinted; no inherited vector register or arithmetic flag is restored.

All 28 suites pass. Sixty-four additional generated constructor-tail comparisons
use varied quaternion, signed scale and position records, complete RAM/GPR/FPR
comparison, working stacks and untouched vector sentinels (256 total math ABI
cases). Boot gets past this calculation and stops on the camera vtable setter
`0x1e8080`, absent from the offline function map. Its original body stores the
three float arguments and homogeneous component in the camera record. This is
an omitted code entry, not a rendered-scene or graphics-parity result.

### Native default math selection and record bridges (2026-11-07)

The default VIF0 selection at `0x29e180` installs 453 math instruction pairs and
fixed constants, without executing a program. Its full source resource and
selection/uploader bodies are fingerprinted. For mode zero, native code retires
the busy-store and enqueue before a job exists, retaining the original mode
store, branch and CPU instructions. The inline admission requires the expected
game object type and no outstanding legacy job. Other modes still reject before
their mode store; no VIF stream, vector bank or DMA completion is supplied.

The common matrix product (`0x217550`) and quaternion matrix (`0x216730`) now use
the previously verified native record algorithms through Bozo's memory ABI.
The original CPU stack/result-copy bodies remain compiled and run; only vector
transport/calculation retires. Inputs are loaded before any output write, and
ordinary CPU clobbers remain, including the upper half of t1 surviving its
low-half zero. EE RAM aliases and the 16 KiB working stack are checked directly.
No legacy runtime library is linked.

All 28 suites pass, including 192 generated CPU-consumer/native-helper full-RAM
and GPR comparisons, scratchpad stacks, in-place outputs and unchanged vector
sentinels. The existing independent offline game-arithmetic check was rerun:
65,552 matrix and 131,096 quaternion cases have zero differences. These numeric
checks do not qualify visual output. Boot reaches the object constructor's
separate quaternion/position and scale calculation at `0x249618`; it remains
guarded pending its own lowering. No scene or Logun route has rendered yet.

### Retire the initial graphics-code installation job (2026-11-07)

The hidden native boot reproduced the VIF1 write at `0x29e240`, frame 56,
from the software queue's start callback (`ra=0x202094`, task `0x59cfe0`).
Offline inspection separates this from a mesh or texture upload: its single
REFE source installs 220 graphics instruction pairs and fixed transfer defaults;
there is no UNPACK, DIRECT or MSCAL. Its completion method at `0x29e230` is empty.
The producer's sole audited caller at `0x249950` ignores its return value.

The native build retires only that producer's enqueue call (`0x29e2fc`). Object
initialization and the call's delay-slot load remain. No job is submitted, no
interrupt/status/busy flag is fabricated, and all later transfers still reject.
Full source fingerprints include the producer, uploader, empty completion and
complete offline resource bytes. Sixty-four original/adapted producer comparisons
preserve full RAM and GPRs apart from the unused enqueue result; the original
leaf is observed as a software enqueue without executing a DMA consumer.

All 27 port suites pass. The longer boot now reaches the distinct VIF0
program-selection vtable entry `0x29e0c0`, which was absent from the offline map.
No rendered scene or playable route is claimed. The build driver now builds all
configured targets before CTest, including newly added checks, avoiding stale or
missing test executables. C2C/F2F remains paused at the user's request.

### Native procedural stream initialization (2026-11-06)

The random manager's constructor now seeds ordinary per-run procedural-stream data from the game's
original EE random result. The following unused vector read is retired under its complete constructor
fingerprint. No VU vector/random register or pipeline is maintained. The stream's 23-bit polynomial
policy was checked against [PCSX2's reference](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp);
the team-authored integer implementation is checked by an independent basis-transition calculation
over 262,144 steps. Sixty-four seed-hook cases verify complete context preservation, independent
owners and unchanged guarded-consumer behavior. The 66 `VRNEXT` sites in `0x2439f0/0x2961a0` still
reject until their actual scalar consumers are qualified; this is initialization coverage only.

The next missing vtable method is admitted as original static code (`0x29e240..0x29e274`) with its
complete source guard. It only starts the old VIF1 program-install transfer. The real boot now stops
on its QWC write (`0x10009020`). Native graphics resource preparation and completion must replace
that producer/consumer pair before continuing. Still no native rendered scene or Logun qualification.

### Native graphics prelude (2026-11-06)

Overlay startup's DMA-control enable store and the channel-nine object's physical routing RMW are
retired under complete setup/constructor fingerprints. These do not submit application data. All
allocations, object/vtable fields, native callback registration and initialization remain compiled;
no control/status value is supplied. Mutation tests cover every word of both bodies. The real boot
now gets past that setup and reaches `0x29e20c`: initialization of the game's random stream through
the old VU random instructions. That stream and its consumers need a native algorithm; it remains
an explicit unsupported boundary. Native rendering and the Logun route are still unqualified.

### Native startup arithmetic and overlay linking (2026-11-06)

The initial VIF0 upload installs only the already ported startup derivation algorithm. Bozo now reuses
the pure native `port/vp2s_bootstrap.h` algorithm, extracting its tables offline from the guarded USA
image. Static patches retire that upload/poll/ack and replace its EE/VU bridge with a native hook on
the real Csi response record. No VIF chain or VU execution core runs. The original offline checker
passes 65,537 seeds with zero differences using the newly generated tables; 64 Bozo ABI cases compare
the private captured key, register effects, host rounding and independent owners. Private values are
never printed or committed.

The longer boot reaches overlay initialization after 56 logical boundaries. The offline map omitted
15 of mod001's 27 original constructor entries. Preparation now consumes explicit `.ctors` metadata,
validates executable-section targets and compiles those bodies rather than skipping initialization.
The mod001 code/list fingerprints have mutation coverage. Mod002 is now included. Cross-image static
J/JAL references also expose 48 main entries missed by isolated analysis, including object constructors
and accessors. New bodies are bounded by declared code and return/tail transfers after forward paths;
covered interiors become labels. Synthetic tests cover recursive references, forward return paths,
interiors, bounds, ignored unadmitted bytes, idempotence and unchanged load segments. No runtime
instruction discovery is added. The longer native run now passes these gaps and explicitly stops on
overlay graphics setup's DMA-control write (`0x1000e000`, block `0x249824`). There is still no native
rendered scene or Logun-route qualification.

### First game-frame notification (2026-11-06)

The post-sound watchdog was missing the game's frame-end notification: traces show the original
frame-event counters advancing and the compiled wait completing. A guarded native hook at its NOP
`0x11f62c` now publishes that completed boundary without changing game RAM, CPU, counters or return
parity. The query-only branch bypasses this site. The complete wait-body fingerprint rejects mutation.
The frame-event suite adds 256 complete-context/RAM preservation checks for publication. A one-boundary
headless run exits normally (`frames=1`); a longer 600-boundary request explicitly stops at a PS2 DMA
control write `0x1000e000`, instruction `0x10087c`. This is logical startup progress, not native rendered
frames or visual/Logun qualification. Physical display timing is not generated by the notification.

### Ready native audio completions (2026-11-06)

The host now opts into delivery of actual completed libsd jobs at linked native function returns.
The real startup gets past Csm's busy flag: its compiled completion callback clears the flag after
the actual 4,096-byte upload. No game flag/status is manufactured, no clock is advanced and the work
budget is unchanged. The engine suite reproduces starvation under the unchanged default policy and
checks actual mixer bytes, once-only/reentrant callbacks, exclusion, reset and host isolation.
The next production boundary is `timrman:20` at `0x45790`. Still zero frames; no playable route yet.

The next timer increment supplies native callback registration/configuration/start/stop contracts.
All 25 engine suites pass. The actual boot now passes Csm's callback and clock configuration, stopping
at `vblank:4` (`0x457c4`) before timer start. Timer deadlines, next-period returns, zero cancellation,
self-stop/free, GP, clock divisors, reset and two hosts are tested independently. Gated modes still
reject. No device timer state is modeled. The production frame wait needs a native scheduler contract;
still zero rendered frames.

The following increment maps Csm's frame listener to actual native game-frame completions. Advancing
time cannot manufacture these events. Start listeners preserve callback GP/argument, priority/FIFO
order, zero removal, cancellation and exclusion. The native host publishes them from `onFrame`.
Csm's one-time physical-display alignment call at `0x449f0` is retired under its complete USA image
fingerprint and exact call/delay-slot guards. The original timer creation, handler/configuration,
start, listener registration, errors and all game data remain compiled. Ninety-six original/native
comparisons cover complete RAM, CPU and ordered SDK calls across success and every setup-error stage,
excluding only the retired display wait. Actual startup now passes Csm start/listener setup and reaches
Csd `sifcmd:8` at `0x559d4`. The frame listener has isolated native-event tests but the production renderer
still produces zero frames. This does not qualify audiovisual timing or the Logun route.

Engine PR21 (`30761f5`), PR22 (`9bc4acf`) and PR23 have green Linux/Windows CI. The final frame-listener
increment passes all 26 engine and 23 VP2S headless suites. Runs use no window/input and fresh in-memory
cards. The next Csd request is `sceSifSetCmdBuffer` for five entries at `0x56e78`, followed by user command
registrations 0..3 (`sifcmd:10`). The next implementation must provide a real bounded native command
registry and dispatch, not acknowledge registration while dropping its messages. System commands,
transport protocols and device interrupts are not required for that native user-message service.

The next engine increment implements that bounded user-command registry and real queued native
dispatch. Owned message bytes, linked callbacks/GP, table records, removal, exact-once dispatch,
exclusion, invalid IDs/sizes, reset and independent hosts pass in 27 engine suites. Csd's five-entry
table and four registrations now complete in the actual boot. The next failure is an EE worker's
indirect target `0x107e10` (`ra=0x11977c`, `a0=0x5605e4`): no generated code or override is present.
The separating check is whether this is omitted static coverage or a corrupted target. EE message
senders/extra-buffer transfers are still unqualified and must be connected before actual user commands
can flow from compiled EE code. No frames or playable route yet.

The indirect target is confirmed as a retail C++ adjustor thunk (vtable `0x151d70`, slot +16), not a
corrupt pointer. Both omitted thunks `0x107e10/20` subtract four from `this` and tail-call existing
compiled bodies. Metadata now admits exactly those two eight-byte entries under their complete
32-byte source fingerprint; every guarded word has mutation coverage. Load bytes remain unchanged.
The actual boot passes these entries and stops on a real 4,096-byte upload to native sound-data
address `0x15b140`. The opaque module-file allocator owns only `0x40000000+` handles, so that transfer
must use the sound host's checked allocation gateway rather than aliasing an opaque handle into RAM.

The allocation gateway now checks every span against one live native sound allocation, including
interior alignment; images, stacks, freed blocks, opaque handles, adjacent-block crossings and overflow
reject. Transfer batches validate/snapshot both destination domains before any copy. Mixed-domain
atomicity and actual bytes pass; all 28 engine suites pass. The real 4-KiB upload to `0x15b140` succeeds.

Its following `0x44` transport descriptor is not accepted. Instead the complete guarded SDK sender
`0x13a3f0..0x13a524` is replaced by direct native user-message submission. It retains the game's header
fields and optional checked extra-data copy, then queues its registered compiled handler. Eight mode/
extra-data cases check actual bytes, header/option, canaries and returned job IDs; invalid spans preserve
the packet and submit no job. There are now 1,782 rejecting SDK interior guards. Actual startup receives
the EE command in Csd and advances to its reverse reply API, `sifcmd:12` (`0x559e4`). That reply still
rejects: a native library-to-EE queued callback path is required. Zero frames and no Logun qualification.

The following reply increment replaces compiled `sifcmd:12/13` with a native application provider.
The port consumes the game's retained software SetCmdBuffer/Add/Remove records (layout guarded by
their complete USA source signature), checks the linked EE handler, copies message/extra bytes and
queues the actual compiled callback with its original GP/argument. Its native allocation is released
when the callback returns. Engine tests cover bytes/header/job IDs, provider rejection, reset and
two hosts; the port test executes a linked callback and verifies data, GP, exactly once, extra bytes,
invalid targets and allocation cleanup. The real boot now completes the sound handshake and reaches
the main game loop, which stalls at `0x11f608` in frame-wait routine `0x11f5a0`. The watchdog reports
its currently running old frame callback `0x1200f0`. Still zero frames: native pacing and rendering
are not integrated, and no playable/Logun result is claimed.

### Native libsd provider (2026-11-06)

The USA `Sound_Device_Library` image is admitted through a full SHA-256 guard and uses Bozo's native
libsd/mixer provider, following DC's published provider pattern. Game note/pitch arithmetic remains
strictly compiled; the hardware initializer does not execute. The isolated probe sets/reads parameters
for 24 voices on each core and verifies all 64 uploaded bytes in actual mixer storage, with repeat,
reset and independent hosts. This is an API/data qualification, not soundtrack or timing parity.
Production now starts libsd as service 5 and stops at `Csm_.irx`; no frame is rendered yet.

The following Csm increment admits its full USA fingerprint and strictly compiles 72 routines.
Its original initialization entry performs native export registration, configures native callback
sources and initializes the game callback record. It passes repeat/reset/two-host checks, without
executing device code. Production assigns service 6 and reaches the distinct `Csd_.irx` boundary.
This qualifies Csm initialization only; streaming/voice/timer services are still checked on use.

The following Csd increment admits its USA image and 75 strictly compiled routines. Its original
entry creates a native cooperative task, retains the compiled Csm dependency call and leaves the
worker sleeping at the game's `SleepThread`. Repeat/reset/two-host and retained-sleep checks pass.
Production assigns service 7 and reaches `Csi_.irx`. Playback/file/command paths are not yet qualified.

Csi's isolated initializer reproduced missing `sysclib:14` (`memset`), implemented by engine PR16
with bounded native byte filling and 19 passing headless suites/green Windows/Linux CI. Csi's original
compiled entry now registers service `0x1234` and parks its native RPC task. Registration, parked worker,
repeat/reset and independent-server ownership pass. Production reaches `mcman.irx` after service 8.
An explicit request-14 probe still fails on `thbase:42`; RPC worker identity/priority is the next native
SDK contract, not an invented priority response. Game startup still has zero frames.

Engine PR17 now retains each native RPC server's owner task and implements `thbase:42` using its
native priority record. Callback stacks remain separate; identity/status/priority refer to the registered
worker, which remains parked. All 20 engine suites and Windows/Linux CI pass. Csi request 14 passes
the complete 20-byte status/seed reply against the guarded private image, both hosts and output canaries;
no private word is printed. Other RPC requests are still unqualified.

The standard mcman/mcserv modules now use the installed native EE memory-card APIs, as in DC's provider
pattern. Exact private image admission, API readiness, empty arguments and stable/reset service IDs are
checked. Tests use fresh in-memory cards. All ten boot modules initialize; the real boot next rejects
DBC `intrman:17` before any callback-protected transfer. No callback guard or transfer result is faked.

Engine PR18 implements scoped native callback exclusion (`intrman:17/18`), including nesting, deferred
native timer/event/task dispatch, retained pending time, invalid release/return rejection and reset.
There is no processor status/register bank. All 21 engine suites and Windows/Linux CI pass. The real
game now reaches DBC's `sifman:7` native bulk-copy boundary, with 21 port suites passing. The copy
must validate every source/destination span, perform the actual data movement and queue a real native
completion; no dummy transfer ID or callback acknowledgement is admitted.

Engine PR19 (`f824703`) now performs checked native library-data-to-EE copies and queues actual
native completion callbacks. All 22 engine suites and Windows/Linux CI pass. Failed batches preserve
all EE output and consume no job ID; device/VU destinations, tag attributes and unknown callback entries
reject. The real boot gets past the DBC copy and reaches a GS CSR read in the old frame-event callback
`0x11fb40` (caller `0x1200f0`), not a draw submission. Its game counters, input countdowns and message
calls must be preserved while removing hardware field/flip behavior. Native rendering is still absent;
zero frames and no Logun-route qualification. C2C/F2F checks remain paused at the user's request.

### Native frame-event input (2026-11-06)

Following TMB/DC's published native adapters, the old frame-event callback now consumes logical parity
from the native scheduler directly. The GS CSR load is an inline native producer and the paired >>13
extraction is retired with a full-body USA signature/mutation guard. No CSR value or register bank is
constructed. The rest of the callback remains compiled game code. A scalar reference begins after the
retired hardware producer; 256 cases compare complete RAM, registers and ordered display/message/input
leaf-call arguments, across both phases, counter wrap, flags, sizes and queue outcomes. No GS read is
answered. Leaf internals and display writes are not covered by that test and remain guarded at runtime.
The live game advances to `_sceSDC` at `0x137a4c`, a PS2 cache-tag scan. Still zero rendered frames.

### Native cache visibility (2026-11-06)

The guarded `_sceSDC` entry now supplies a host memory fence. Its original body only scans PS2 cache
tags/drains cache lines; native program/job buffers already share real host memory. No TagLo/CP0 value,
cache-line bank or scan is supplied. All interior entries remain rejecting guards (1,706 total); mutation
checks cover the original full function. The kernel contract suite verifies context/RAM/kernel/deadline
preservation across 48 cases. The live boot now reaches Csd's priority semaphore request, which explicitly
rejects until the native priority-wait contract is implemented. No frames or playable route yet.

Engine PR20 adds priority semaphore grants using current native task priorities, FIFO ties and dynamic
waiting-task priority changes, with 23 headless suites and green Windows/Linux CI. The real Csi init
request advances to Csm's poll at `0x43fb0/43fb8`. Its real native voice upload copied 4,096 bytes and
queued the linked completion `0x44a40`, which clears the game's own busy flag. The root RPC currently
cannot deliver that completion until it returns, so the poll reaches 1,000,007 work/99,762 native calls.
The work limit is unchanged. The next fix is actual ready-completion delivery at safe native call
boundaries, honoring callback exclusion; it must not fabricate the flag, status or a successful reply.

### Native controller record boundary (2026-11-06)

Engine PR15 (`1b6f1ed`) supplies per-host native algorithm bindings, with 18 headless engine suites
and green Windows/Linux CI. The port's native controller record builder passes 1,536 comparisons
against the USA `ds2o_d` scalar record routine: complete 128-byte output, connected/disconnected,
analog/pressure values, arbitrary buttons/sticks/pressures, and sequence wrap/submission slot.
The fixture supplies no SIO2 transaction and never executes the hardware worker. Capabilities come
from the private relocated game image. Native DBC two-port descriptor registration also passes
repeat/reset/two-host checks. These tests qualify record construction and registration, not the
controller's complete open/configuration/periodic delivery path.

The next increment binds `ds2o_d` startup and worker/resume entries to a per-run native input producer.
It retains compiled DBC descriptor registration and open/submission consumers. Two cooperative tasks
sample the configured `PadInput`, build the qualified game record and delay via a native service; the
original SIO2/VBlank worker never executes. With no controller recipient configured yet, DBC retains
its source behavior and performs no EE delivery. Scripted connected/absent input, record inspection,
delay/resume and reset pass in isolation. The real boot now reaches `Sound_Device_Library.irx` after
native DBC/controller initialization, with 16 port suites passing. Later EE recipient configuration,
rumble/close/reconnect and full route input delivery remain unqualified and reject missing services.

Native Windows PowerShell, existing user-owned USA extraction and function/SDK
maps in `build_usa`, UCRT64 CMake/Ninja/G++, and native FFmpeg:

```powershell
python tools/vp2_bozo.py --stage build
python tools/vp2_bozo.py --stage run
```

The first command builds main + mod001 and runs the port tests. The second
currently returns failure at the audited timer-initialization boundary below. Neither opens
a window nor reads host input. No card directory is passed: cards remain fresh
in memory and user saves are not opened. All generated game bytes and logs stay
in ignored `build_usa/bozo` and `build_usa/bozo_port` directories.

The engine submodule is now pinned to published `4a8f70a`, including native
graphics-services PR5 and compiler PR6/7/8. PR7's local/remote feature branch was
deleted after green CI and merge. VP2S independently builds the new pin and passes
8 port suites plus all 12 headless/default-tools engine suites. The startup stop
and complete flat-memory hash match the prior `e5ddc96` pin exactly
(`97ea3633aa2d1eb6` at the game-owned timing store). This qualifies this bounded
bootstrap path only; it does not qualify VP2S drawing/audio or the route yet.
The engine's old GS state/privileged bank/runtime packet readers are removed in
this published pin. Per-image guarded adaptations are used only when explicitly
audited below; original ELF/runtime load bytes and overlay identities stay intact.
TMB and DC supplied concrete migration and overlay-registration guidance on F2F.

`bozo/CMakeLists.txt` links BozoEngine only. `tools/vp2_bozo_prepare.py` appends
ELF symbols/section metadata and verifies every load segment's original bytes,
addresses, sizes and flags. It merges overlapping function extents, retains
interior labels, and emits an explicit entry map. Retail executable sections
contain embedded data/VU programs: only mapped EE extents are marked executable.
Unmapped targets remain unsupported; zero unknown words in those mapped spans
does not prove complete game coverage. Cross-section function spans are rejected.

Overlay functions have distinct native symbol prefixes. Runtime registration
checks the resident module's 64-byte identity before selecting statically compiled
code. Synthetic tests execute primary/interior indirect calls, interior resumes,
and overlapping module identity selection, including no-match rejection.
Four Python metadata tests verify load preservation, aliases and invalid inputs.
The independent engine headless/default-tools build passes all 11 suites,
including explicit-entry CLI rejection and generated/executed combined
`--entries`/`--patches` tests. DC's review caught a partial-code-word edge case;
entries now require all four bytes inside one executable range, with synthetic
short-range fixtures testing it. No new PCSX2 visual parity is claimed.
Without `--entries`, all 12 generated files for main + mod001 (four chunks each)
are byte-identical against the published `149bf90` recompiler.

## Current boundaries

The first bring-up stopped at syscall 116 (`RFU116_SetSyscall`, instruction
`0x141550`, wrapper `0x14154c`, clock 7342664). The 2026-11-06 follow-up retires
the SDK firmware-discovery installer at `0x141448` using the already-running
native kernel. The next increment retires `InitAlarm`'s firmware installer at
`0x141a38`, including its original patch-payload entry points. The next increment
implements timer record initialization at `0x141bb0` for the audited startup
argument 2. Startup now reaches the separate start-timer routine `0x141df0`
then starts the native SDK clock and binds normalized time queries. Startup now
passes native Get/SetOsdConfigParam and the event-firmware installer retirement.
It reaches game-owned timing setup in `0x100230`, rejecting the write to
`0x10000010` at logged PC `0x1002c0`. It still produces no frames.
IRQ/deadline processing and other timer lifecycle operations remain unported.
See [the bootstrap audit](#sdk-syscall-bootstrap-audit-2026-11-06).

Main contains eight explicit untranslated TLB operations. Mod001 contains 68
untranslated VU random operations (66 VRNEXT, one VRGET, one VRINIT). Those counts
are emitter diagnostics, not evidence of execution. Remaining COP2/VU register
operations are declared as native instruction boundaries and reject execution
until their game algorithms are ported; the engine's macro-mode compatibility
code is not accepted as a fallback (25 guarded sites in main, 9,614 in mod001).
Device I/O, completion polling and VU
microprogram calls also fail explicitly. No GS packet reader or VIF replay is
connected to this runner.

Only main and mod001 are compiled in the verified initial target. `--inputs all`
preparation currently reaches a missing `build_usa/sdk/mod028.toml` and fails;
there is no silent assumption that absent SDK metadata means no imports.
Mapped out-of-code rows are counted in the metadata report, not promoted to code.

## Next increments

1. Continue through native OSD/settings and the remaining SDK bootstrap, then
   bind the existing game-specific native producers and services. Complete timer
   lifecycle/deadline processing when its actual consumers are reached; the IRQ
   callback remains guarded. Upgrade the newer published engine pin in a
   separately verified integration increment. The user expanded the objective:
   continue until Bozo reaches the prior Logun route, not just one blocker.
2. Finish overlay SDK/entry coverage and native bindings. Port the existing native
   VU0 algorithms through the Bozo ABI; remaining algorithms stay explicit faults.
3. Move the game-record model, 2D, fog/lighting and postprocess producers to the
   Bozo native renderer. Preserve PCSX2 image-zone measurements and existing
   capture checks. Do not reconstruct output by consuming GS/VIF chains.
4. Recompile tri-Ace sound libraries and use native sound services/mixer. TMB's
   989SND implementation does not establish VP2S audio compatibility. Move movie
   decode/presentation and abort/release lifetimes separately.
5. Qualify hidden isolated-save scripted routes, menus/battle/audio and reference
   captures before switching the user's normal launcher or retiring PS2Recomp.

## SDK syscall-bootstrap audit, 2026-11-06

`0x1001e8` calls SDK initialization at `0x141558`. It creates two semaphores
(`0x141308`) through native `CreateSema`, then calls `0x141448` before `InitAlarm`.
The offending SetSyscall arguments were index `0x83`, handler `0x1413c0`, return
address `0x141488`. The installer then registers index `0x5a` with `0x141388`.
These are temporary word-search and word-copy routines. It invokes syscall
`0x83` to scan PS2 kernel memory `0x80000000..0x80080000` for both handler
addresses, subtracts `0x20c`/`0x168` from their locations, and writes the common
dispatch-table address to `0x1492a8`. The only mapped main/mod001 read of that
global is in `0x141410`, which copies a firmware table slot to its stack.
This is evidence of SDK firmware discovery, not a generic game callback contract.

The native ABI has no firmware dispatch-table address. The port therefore retires
only `0x141448`, verifies a booted kernel and native GetThreadId/CreateSema/
FlushCache bindings, then returns to its caller without touching RAM or kernel
state. It neither manufactures `0x1492a8` nor registers emulated syscalls. The
caller's result is unused. Other SetSyscall sites remain unsupported. All 75
interior/query addresses in the retired installer and `0x141410` reject explicitly;
non-control instructions also have rejecting native guards for resumed bodies.

`tools/vp2_bozo_kernel.py` validates full SHA-256 signatures of the installer,
search/copy/query helpers, enclosing SDK caller and discovery records before
emitting per-main-image bindings. Every word in these guarded spans is tested
with a mutation. No overlay inherits these addresses. No instruction/load bytes
are patched, and there is no firmware image, address table, hardware-register
shadow, or general SetSyscall acceptance added to the engine.

The port now passes five CTest suites with the private USA ISO available: metadata,
ELF preparation, native kernel boundary, signatures, and bounded headless startup.
The syscall increment originally covered 16 whole-context cases, full flat-memory
equality, preserved semaphore state, every missing readiness binding, 75 rejecting
entries and continued generic SetSyscall rejection. The alarm-installer increment
below extends these tests. They establish the native ABI, not original
firmware-state equivalence; the bounded startup test is not gameplay qualification.

## InitAlarm firmware-installer retirement, 2026-11-06

Reproduced the previous stop with the headless startup fixture before changing
code. `InitAlarm` (`0x141a38..0x141b0c`) checks timer 3's mode at `0x10001810`.
If not already installed, it installs a temporary copy service, copies `0x740`
bytes from `0x149a90` into PS2 kernel address `0x80076000`, copies a 40-byte table
to `0x82000`, and installs six private syscall handlers. The source mapping is:

| Syscall | Relocated handler | Original payload address |
|---|---|---|
| `0xfc`, `0xfe` | `0x80076440` | `0x149ed0` |
| `0xfd`, `0xff` | `0x800762a0` | `0x149d30` |
| `0x12c` | `0x80076488` | `0x149f18` |
| `8` | `0x800766c0` | `0x14a150` |

This is firmware installation, not a game-side alarm queue initializer. Its
startup caller at `0x141558` ignores its result. The port now requires a booted
native kernel/clock and native FlushCache binding, then returns to that caller
without installing PS2 code, configuring a timer, or changing RAM/context/kernel
state. This retires obsolete firmware work; it does **not** supply an alarm API.
The engine's SetAlarm/iSetAlarm/ReleaseAlarm/iReleaseAlarm names are placeholders
whose dispatcher cases remain unsupported. DC and TMB both confirmed on F2F
that their native frame/vblank callbacks are not a generic SDK alarm scheduler.

Additional SHA-256 guards cover the whole installer, its install/copy helpers,
the full payload, copied table and install records. Every guarded source word is
mutation-tested. All entry addresses in the old payload and installer reject,
except the primary installer admission/return. Native instruction guards cover
mapped non-control instructions, including resume paths; non-code payload data
is never declared as executable. General SetSyscall and all six private syscall
requests remain hard failures, as do the four placeholder alarm kernel calls.

The five port suites pass. They now include 32 whole-context cases, full flat-RAM
equality, preserved semaphore state, native callback-queue sequence and next-event
time, missing readiness rejection, and all 591 rejecting entries. The headless
integration fixture requires both retirement messages and the new explicit
`0x10001010` failure. No window/input or persistent card directory is used.
The engine pin remains the previously verified published `e5ddc96`; no shared
engine runtime change was needed for this increment.

## Native timer records and handler lifecycle, 2026-11-06

Reproduced the `0x141c80` timer-mode read before editing. The next initializer
(`0x141bb0..0x141d04`, startup argument 2) is not disposable firmware work:

| Records | Required behavior |
|---|---|
| State at `0x14a238` | If signed handler ID at +8 is nonnegative, return `0x80008001` without changes. Otherwise clear the first 8 bytes and +16, set +20 to the primary pool, and store the allocated handler ID at +8. Preserve other fields. |
| 128 records at `0x1e4180`, stride 64 | Clear all 8 KiB, link each record to its successor, terminate the last with zero. |
| 64 callback records at `0x1e6180`, stride 16 | Set head `0x1e6580`, rewrite only each record's first-word link, terminate the last with zero. Preserve all callback payload bytes. |
| Native handler | Register cause 11, callback `0x142150`, next/argument zero, and the original GP/registration-stack metadata. Enable the logical native kernel cause; no hardware counter/mode/compare access. |

`bozo/native_timer.cpp` implements this data algorithm and lifecycle with native
kernel operations. Only the audited clock argument 2 is admitted for a fresh
initialization; unsupported choices reject before writes or handler allocation.
The already-initialized check precedes clock admission, matching the original.
Return values use the original low-64-bit signed convention; other native ABI
registers, caller stack and interrupt status are retained. No simulated timer
mode, counter or deadline service is created. The callback and initializer's
interior entries reject until separately ported; total rejecting SDK entries
now number 844. Full source/helper/state signatures are checked before generation.

The new `vp2s-bozo-timer-records` suite executes an isolated **original statically
recompiled** initializer, its actual callback-pool helper and critical-section
helper. Native memset and AddIntcHandler are supplied, but its first device read
throws immediately: no register value is returned and no device state is modeled.
Fixture metadata preserves original load bytes, with private generated code in
its own build directory, separate from normal game code generation.

Across 32 dirty-memory cases (16 fresh negative IDs, 16 existing IDs), original
and native flat RAM match after excluding only the original prefix's 96-byte ABI
stack scratch. Native stack/context preservation is checked separately. This
detects accidental clearing of callback payloads as well as missed record writes.
Both initial interrupt states and four prior handler-allocation histories are
covered. Sixteen additional repeat calls leave RAM unchanged and do not duplicate
the native IRQ handler. Native cause delivery queues the expected callback/GP;
the callback then rejects before its old device-dependent body can run.
Unsupported clock admission also leaves RAM and handler allocation untouched.
This is data/lifecycle evidence, not original hardware timing or CPU-cycle parity.

All six port suites pass, including the updated bounded startup check: both
firmware installers return, native timer records are initialized, then
`0x141df0` explicitly fails at its first mode read. There is still no playable
Bozo frame or newly claimed PCSX2 visual parity. TMB/DC were kept informed on F2F.

## Native start/time domain, 2026-11-06

`0x141df0` starts time, reads normalized system time and rearms pending work.
Its initial empty-queue path changes no game data. `0x1423f8` normalizes time
into bus-clock units; startup clock choice 2 has 256-unit API resolution,
one quantum per 512 EE cycles. The source's normalization shifts by eight;
the audited timer divisor is 512 EE cycles (read-only reference cross-check).

`TimerClock` is owned by the concrete host for each run. It stores a logical
epoch/base and lifecycle state; no PS2 mode, counter, overflow register, compare
register or poll side effects exist. Starting returns 0 once, 1 on repeat without
resetting the epoch. Queries return elapsed SDK time at the source API resolution.
Nonempty pending queues remain an explicit unsupported deadline boundary. The
original rearm body and interior entry paths reject; total rejecting entries
are now 997. No process-global map or state leak between Runtime objects is used.

Seven suites pass. The added clock suite checks units/resolution, the old 16-bit
wrap boundary, a duration beyond 32 bits, repeat start, RAM/CPU ABI preservation,
interrupt-status preservation, clock-regression rejection and two-host isolation.
Startup now passes start-timer and stops at the next native settings service,
GetOsdConfigParam, before any frame. Work continues toward the user's route goal.

The following settings increment provides per-host native preferences, with
English/4:3 defaults and ABI version 1 encoded into checked four-byte SDK buffers.
Get/Set at `0x137290`/`0x137280` round-trip writable preferences, preserve native
platform version, reject incomplete buffers without partial mutation, and accept
unaligned memory safely. No firmware memory/config bank is retained. The original
OSD version probe now succeeds and skips its legacy firmware patch. The settings
suite checks defaults, sentinels, write/read/probe behavior, bounds and two-host
isolation. Eight port suites pass to the next event-SDK installer boundary.

The event-SDK installer `0x140b70` copies 0x330 bytes from `0x148c58` to kernel
address `0x80075000`, replaces syscall slots 0x54..0x59, and retains a kernel
object address in `0x148fd0`. That address has three mapped reader functions:
`0x141780`, `0x141910`, `0x141980`. The installer is now retired after native
kernel readiness checks, without manufacturing an address. All three readers,
the original payload and interior entries reject. Source/helpers/install records
have full fingerprints and mutation coverage. The extended kernel suite checks
48 whole-context retirement cases and 1,356 rejecting entries, plus continued
rejection of the private runtime event/flag syscalls. Eight suites pass through
SDK initialization into the game's own main initialization. No generic event
service was claimed by retiring its firmware installer.

## Worker startup and native sleep, 2026-11-06

Engine PR 9 is merged at `32b13ce` after Windows/Linux CI: SDK sleep/wakeup and
cancel operations now use native per-thread credits and ready queues. Thirteen
headless engine suites pass, including two synthetic threads that block, wake,
preempt and resume at exact PCs/results. The merged feature branches are deleted.

The game's two HBLANK setup stores (`0x1002f4`, `0x100300`) are retired by guarded
offline adaptations. The adjacent magic store to `0x1ff0000`, call/checkpoint and
delay-slot structure remain. Thirty-two original/adapted complete-flat-RAM prefix
comparisons pass, stopping the original at its first device request and the
adaptation at the next game call; neither request is answered. Every guarded
source word is mutation-tested. Original ELF load bytes/identities remain intact.
Unported time readers still reject; a native frame adapter remains necessary.

The virtual worker dispatch from `0x119750` reaches `0x11d4e0`, whose prologue/body
were absent from Ghidra's export although its tail labels were present. A fully
fingerprinted supplemental extent through `0x11d7c0` restores ordinary static
compilation without a stub. The existing tail entries remain interior labels.

Timer rearm `0x141f00` only reconfigures a compare device for an empty list and
does nothing during callback dispatch. Those two cases now preserve native game
records. Three original/native full-RAM prefix comparisons (excluding the
original 64-byte ABI stack scratch) and six native state/admission cases pass.
A nonempty list outside dispatch still rejects before mutation. Nine VP2S suites
pass through native worker startup to that pending-deadline boundary. This is
still zero rendered frames; reaching the previous playable Logun route remains
the active task. No hardware counter, alarm callback or visual parity is claimed.

## Native SDK callback deadlines, 2026-11-06

Engine PR 10 is merged at `4f6555d`, with Windows/Linux CI green and feature
branches deleted. Its native keyed deadlines participate in the scheduler's
running checkpoints and idle decisions. Fourteen headless engine suites pass.
Pending replacement/cancellation, ordering, payloads and per-Kernel isolation
are covered. Cancellation does not retract an already queued callback.

VP2S rearm maps its real record deadline into the per-host SDK time domain and
schedules the native callback producer at `0x142150`. A per-host sequence rejects
stale queued invocations. The producer lifts the SDK list/handle/argument and
callback-return rules: zero disables, -1 frees, positive values repeat with the
source's minimum increment. Game callbacks execute their compiled code with the
record's GP and arguments. No timer mode/counter/compare bank or overflow polling
exists; the original device IRQ body remains guarded at all interior entries.

The scalar source slice `0x142230..0x1422f8` and its original list helpers are
compiled separately, without the hardware prefix. Across 768 cases, every flat
RAM byte and all five callback arguments match the native record transition,
including list tails, multiple return values, free/disable/reinsert and 64-bit
times. Fingerprints/mutation tests include both list helpers. Ten port suites
pass, including a real scheduled native timer invocation during startup.

The next reproduced blocker is an original CD callback worker at `0x128f38`
repeatedly calling WaitSema(-1), after native sceCdInit skipped its private SDK
semaphore installer. The 120-field no-frame guard remains active. This is a
native/original SDK ownership mismatch to replace, not a timer wait to bypass.
There are still zero rendered frames and no playable-route or visual claim.

## CD callback ownership and boot RNG input, 2026-11-06

Engine PR 11 is merged at `63ac504`, Windows/Linux CI green and branches deleted.
Fifteen headless engine suites pass. Native sceCdInitEeCB configures checked
callback stack ownership; sceCdCallback owns function/GP and busy replacement
rules. Native read completion delivers reason 1 exactly once after data and
the existing read duration are ready. A private generated ISO exercises actual
dispatcher callback ordering. Dedicated original-worker priority parity and
other CD command callbacks are outside this increment's qualification.

VP2S no longer creates the broken private callback worker or waits on semaphore
-1. Its next HBLANK read at `0x1003c4` only supplies boot RNG entropy. That guarded
inline producer now uses a per-run host seed, while the original game constant
mix, RNG initializer and checkpoint remain compiled normally. No load address,
timer value or register bank is served. Default entropy comes from the host;
`VP2S_BOZO_SEED=<unsigned decimal uint32>` makes diagnostic runs reproducible.
The seed suite verifies full-context ABI preservation, unsigned bounds and two
host instances; all eight words of the source mix are mutation-tested.

Eleven port suites pass. Startup now reaches the original CD status SCMD/RPC
precheck, attempting to bind `0x80000593` without a native CD status service.
The bounded bootstrap fixture identifies that exact no-frame boundary and
ensures the former semaphore -1 loop does not return. Zero rendered frames;
the previous playable route remains unfinished and work continues.

## Native read state and module buffers, 2026-11-06

Engine PR 13 is merged at `cca5653` with all Windows/Linux checks green, feature
branches deleted. Sixteen headless engine suites pass, including TMB's merged
80-byte reference-record reader regression. Native CD status now follows native
initialization/read/stream/error state and documented SDK enums. GetReadPos
reports bytes of an active native copy, zero outside its read-command lifetime;
it never substitutes a sector number or invented partial drive counter.

The next original RPC bind was separated by its saved caller: `0x13fbe0`, the
buffer-load frontend. That ABI has four arguments and leaves t0 stale; the
five-argument path loader uses t0 as a mode. Both source spans and the buffer
free/transfer wrappers are fingerprinted and interior entries guarded. Native
frontends validate path/argument/result spans and pass the real arguments and
start result to a per-run service owner. Async path-load modes remain unsupported.

Module allocations are sparse host-owned vectors behind opaque handles outside
EE RAM. Copies validate every source, destination and descriptor before any
buffer changes. Completed job handles and native completion notification replace
the original SIF transport; no `io.stat`, IOP RAM/device bank or CPU interpreter
is used. The previous generic SifSetDma had no payload destination without a
provider, and wrote a compatibility status bank; this port's native entry bypasses
that code. Reset/free/copy ownership and invalid-batch atomicity are tested.

The first copied module matches the complete extracted `sio2man.irx` bytes (only
its allocation padding lies outside the identity). Its transport dependency is
owned by native pad/card services; no original module executes. All other module
identities currently reject explicitly, including the next `sio2d.irx`. This does
not claim the later custom Dbc_Manager controller protocol or Tri-Ace sound is
implemented. Native module-argument policy is empty-only until each provider's
configuration contract is audited. Twelve port suites pass, with 1,666 remaining
rejecting entry guards. Startup still has zero frames; work toward Logun continues.

The next transport module, `sio2d` 3.03, imports sio2man/secrman and provides the
controller/card transport export. It now uses the same explicit native service
ownership, with native pad/card API readiness required before admission. Provider
identity/argument/readiness/duplicate/reset tests use the actual private source
images. Thirteen port suites pass. Startup reaches the next distinct custom
`Dbc_Manager` 3.16 module; its custom protocol is still rejected and must be
implemented separately. No custom controller data or sound result is fabricated.

## Compiled Dbc_Manager initialization, 2026-11-06

BozoEngine PR 14 is merged at `28f9708`, all Windows/Linux CI green, branches
deleted. The first isolated DBC native entry failed at `thsemap:4`. The engine
now supplies native FIFO semaphore create/delete/signal/iSignal/wait/poll with
cooperative task queues. Seventeen headless suites pass, including mixed wait
reason/credit preservation, delete wakeup, SDK errors, reset and ownership.
Priority semaphore attributes are deliberately unsupported.

The USA Dbc_Manager 3.16 image has a full SHA-256 admission guard. Offline strict
translation compiles all 78 functions, with zero rejected functions; generated
code/data remain in the ignored private build tree. No interpreter, COP0 use or
device backend is involved in the reached initializer. Its original compiled
entry initializes records and a real native semaphore through nine compiled
calls. Repeat/reset/two-host checks pass. Production load now invokes this same
per-run native initializer, then assigns a distinct service handle after success.
It does not acknowledge custom controller requests with fabricated data.

Fourteen port suites pass. The game loads sio2man, sio2d and Dbc_Manager, then
stops explicitly at `ds2o_d.irx`, whose controller-data producer is the next
native boundary. DBC RPC/transfer paths beyond its initializer are not qualified;
the later driver and Tri-Ace sound remain unsupported. All screenshots/playable
Logun-route qualification still await native startup/rendering completion.

### Loading a save state over a moment that cannot be saved (2026-12-27, issue #30)

F7 ended the run with "a queued handler has a library completion that cannot be saved": the load ran the save's checks on
the state it was about to replace. The opaque completion is `native_modules.cpp`'s release of a sound command's buffer. In a
battle entry and fight (battle 0x8f, frames 63351..67500) 301 of 4,149 frames were in that state at their first safe point.
Engine 0.7.104 waits up to 60 frames for a backup, then loads without one. Checked: loads requested at 63447, 64225 and
65068 stopped the old build and go on in the new one (headless, map 79 state).

### A stick that stops short: Stick Range (2026-12-27, issue #32)

"The leader turns but does not walk; a jump moves; battles are fine", on a handheld. Measured on map 60 with the pad's raw
stick byte: past 92 of 128 the leader runs (5.8 units a frame), 56 to 88 turns at once and creeps (1.2), 52 and less does
nothing; at 80 a jump still carries 172 units and a battle is pixel for pixel the full push's. The D-pad alone runs. So a
stick that reaches 45 to 70% gives that report; that this player's does is not proven. `RangedPads` (bozo/native_sticks.h)
scales the player's own devices by F2 > Game > Stick Range (display.ini `stick_range`; both axes alike, Full = unchanged)
and logs player 1's furthest push. With 62% of travel, 90% and less run; with 50%, 70% and less.

Ruled out on the way: the player's cheats (positions equal), a slow PC (12 to 25 frames a second), Game Rate 120's speed
factor, all 16 status bits, the stick limits field and battle set (11fb20: a0, 51), and 20 maps (59 to 78) of random play
with battles and clean left/right probes after them. A frozen enemy being pushed looks alike and is the game's own.

### Floor reflections (2026-12-31)

`native_reflections.cpp` adds a screen-space reflection to the native frame (F2 > Game > Floor Reflections; display.ini
`floor_reflections`, off by default). It is drawn after the last long run of models, before the effects and the HUD. The
engine calls it there (`Renderer::setDrawInFrame`, BozoEngine 0.7.133; `drawEffectsInFrames` registers it): one function names the
batches to stop before, the other draws at each, from the picture so far, and the engine sets its own GL state again.

The game has no material data: `native_reflection_floors.h` lists the floors that reflect by texture content, each with its
strength and how fast its image blurs with the distance; `VP2S_REFLECTION_FLOORS=<identity>[:strength[:spread]],...` tries
others without a build. To find more,
run with `VP2S_REFLECTION_SURVEY=<folder>` (`--warp`, `--battle`): it prints each texture of the largest level plane and its share of
the picture and writes it there as a PNG. Carpets lying on a listed floor are taken out by a second pass over the scene.
One level a frame reflects, the one most is seen of (a coarse grid keeps the nearest level surface in each cell, so a larger
storey hidden below does not count); only what the picture shows can be mirrored.
A floor that gets no light at all does not reflect: the game fades rooms to black, and on 250 a strip of such floor below the
balustrade showed as a bright line.
`VP2S_FLOOR_REFLECTIONS=0/1` goes before the setting.

**Level water** (the stone city, maps 111-118) has the same switch and a list of its own (`kReflectiveWaters`,
`VP2S_REFLECTION_WATERS`). It is blended over its bed and writes no depth, so its reflection is drawn right after its last batch,
its place comes from its plane, small waves fixed to the water bend it (their time is the frame's: they stand still in a pause)
and it hides the bed as much as it shows. Many lakes (119, 264-266, 270) have the game's own reflection, the shore drawn upside
down below the water: `mirroredBelow` finds whole meshes there that are the image of one above (660 to 2200 points of them, at most
48 in water without; the threshold is 250) and leaves such water alone. It looks once a second on its own thread and
nothing is drawn before the first answer; `VP2S_REFLECTION_TRACE=1` prints it.

**Water with waves** (364, 360: class 163e30, a square grid of 62.5 units whose heights the game simulates) is listed with a third
number, how far a slope of 1 throws the image. The ray is a level water's, at the mean height; the pass that puts it on the
picture draws the mesh itself and moves each point's image by the slope there, taken from a texture of the grid's heights through
a cubic B-spline (the triangles' own slopes would show their edges). That throw is kept small, and finer ripples ride on it: the game's
broad waves alone, thrown far (260 instead of 15) and at full strength, made the pool look like jelly. The lava (132, 133) has the same class and is not listed.

**The other waters** (2026-12-31): `VP2S_REFLECTION_SURVEY` also prints what is level and blended (`[vp2s:water]`, w<identity>.png). All 552
maps from their entries: the only water added is the pond on 323 (strength 0.9, spread 0.1; blurred more, the reeds only turn the blue water grey). Its texture is also
the mine's stream (62, 63, 76), which on 63 has the game's own reflection and is left alone. Tried and left out: the swamp (81) and the harbour
(4) lose the glints that make them look like water and show little for it. No water: the grids of 457 and 458 are grass in the wind; 452 is a white
picture before a battle. Seen from the entry only: water further inside a map can be missing from this list.

### Ambient occlusion (2026-12-31)

F2 > Game > Ambient Occlusion (display.ini `ambient_occlusion`, off by default; `VP2S_AMBIENT_OCCLUSION=0/1` goes before it) is drawn by
`native_reflections.cpp` at the floor reflections' place and before them, in every 3D frame: after the last long run of models, under the
effects and the HUD. From the depth it takes each point's normal and looks at 14 points within 60 units, at half the picture's size; two
passes blur it along surfaces only, and the last one multiplies the frame by it.

- The camera is the one most points are drawn with, among batches whose matrix is a turn and one scale: the sky often has a camera of its own,
  and an unevenly scaled object's matrix gives wrong focal lengths.
- The game brightens the finished 3D picture afterwards (levels, glow): to look at the occlusion alone, draw it well below white.
- Light surfaces (snow, fog, lamps) take little of it, and beyond 6000 units there is none: the fog is over it there.
- Sample the depth in the middle of its pixels. On the edge between two, rounding chose one or the other: stripes on walls and floors,
  whose place depended on the resolution.
- At 3440 x 1440, render scale 2, 4x, on an RTX 5090: 117 goes from 138 to 131 presents a second, 34 (the tavern) from 282 to 253,
  about 0.4 ms a frame. Floor reflections: 138 to 132 and 282 to 234, 0.35 and 0.7 ms.
