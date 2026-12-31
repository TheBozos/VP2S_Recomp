<div align="center">

<img src="docs/branding/vp2s_banner.png" alt="Valkyrie Profile 2: Silmeria, native PC port by The Bozos" width="100%">

# VP2S_Recomp

**A native Windows and Linux port of *Valkyrie Profile 2: Silmeria*, made by statically recompiling the game's PlayStation 2 code to C++.**<br>
The game's own MIPS R5900 and IOP code, rebuilt as a Windows program, drawing natively: no GS, no VU0 or VU1 microcode, and no SPU2 emulation.

![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-1b8cff)
![Engine](https://img.shields.io/badge/engine-BozoEngine-17a35b)
![Based on](https://img.shields.io/badge/based%20on-PS2Recomp-17a35b)
![Disc](https://img.shields.io/badge/disc-SLUS--21452%20(USA)-8a2be2)
![Renderer](https://img.shields.io/badge/renderer-native-17a35b)
![Status](https://img.shields.io/badge/status-in%20development-e3a21a)

</div>

> [!IMPORTANT]
> No game files are included: no ELF, overlay modules, IOP modules, decryption key, textures, meshes, or code
> generated from them. You need **your own copy** of the game. The port targets the **USA release, `SLUS-21452`**:
>
> | Release | File | SHA-1 |
> |---|---|---|
> | USA (target) | `SLUS_214.52` | `0534bfe1a7e6877b4430f2221ea7ce614fea4afd` |
> | PAL (former target, dropped) | `SLES_546.45` | `541fa8d563b2834350fd0a635a4d3631574ad778` |

## Play it

Download `VP2S_Recomp-<version>.zip` from the [releases](https://github.com/TheBozos/VP2S_Recomp/releases): code and
build tools only. Your PC builds the game from **your own USA disc image** (SLUS-21452), offline, with the bundled kit:
- unzip anywhere except Program Files and double-click **VP2S Launcher.exe**: pick your disc image, Prepare (once),
  Play. The launcher (`launcher/`, The Bozos' launcher from our other ports) also finds and installs updates;
- or with [RecompLauncher](https://recomplauncher.com): add the game, pick your disc image, let it prepare, play;
- or without any launcher: double-click `Build VP2S.cmd`, give it your disc image, then start `game\Play VP2S.cmd`.

| | |
|:---:|:---:|
| ![VP2S Launcher building the game](docs/screenshots/launcher_build.jpg) | ![VP2S Launcher, ready to play](docs/screenshots/launcher_play.jpg) |
| VP2S Launcher: preparing the game from your disc | Ready to play |

It needs Windows 10 or 11 (64-bit), an AVX2 CPU, OpenGL 3.3 and about 20 GB free for the build. The zip's
`README.txt` has the details; `tools/vp2s_build.py` is the build it runs.

**Linux.** Download `VP2S_Recomp-<version>-linux.tar.gz` and check it (`sha256sum`). It holds the same launcher
(`vp2s-launcher`), our code and the SDL3 and Dear ImGui sources, but no compiler: the game is built with your
system's. Install GCC, CMake, Ninja, pkg-config, Python 3, FFmpeg (`libavcodec`, `libavutil`), and the X11 or Wayland,
OpenGL and audio development files; on Debian or Ubuntu:

```bash
sudo apt install build-essential cmake ninja-build pkg-config python3 libavcodec-dev libavutil-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxss-dev libxtst-dev libxfixes-dev libxkbcommon-dev libwayland-dev libdecor-0-dev libegl-dev libgl-dev libpipewire-0.3-dev libpulse-dev libasound2-dev libudev-dev
```

On Fedora, Arch or openSUSE, **Prepare the game** names the packages when one is missing. Then `tar xzf` it anywhere,
run `VP2S_Recomp/vp2s-launcher`, select your disc image, **Prepare the game** and **Play**. Without the launcher:
`python3 source/tools/vp2s_build.py --disc <image> --out build --game game`, then `game/play_vp2s.sh`. Saves and
settings are in `~/.local/share/vp2s-bozoengine`.

**Steam Deck, or Linux without installing packages.** Download `VP2S_Recomp-<version>-x86_64.AppImage` instead: the
same Linux version with the compiler and every library the build needs inside. Put it in a folder with about 20 GB free
(on a Steam Deck, in Desktop Mode), make it executable (`chmod +x`, or its Properties) and open it: it unpacks
`VP2S_Recomp/` beside itself, once, and starts the launcher. For Gaming Mode, add the AppImage to Steam as a non-Steam
game with `--play` as its launch options.

## Screenshots

Captured from the BozoEngine runner (`vp2s-bozo-headless`, USA disc) at the game's own 576 × 416 frame, shown at 4:3.

| | |
|:---:|:---:|
| ![Title screen](docs/screenshots/title.jpg) | ![Logun](docs/screenshots/logun.jpg) |
| Title screen | The port town of Logun |
| ![Event scene](docs/screenshots/event.jpg) | ![Solde](docs/screenshots/solde.jpg) |
| An event scene: Alicia | The town of Solde |
| ![Camp menu](docs/screenshots/camp_menu.jpg) | ![Lost Forest](docs/screenshots/lost_forest.jpg) |
| Camp menu | The Lost Forest: photons and the minimap |

### Battle

| | |
|:---:|:---:|
| ![Battle intro](docs/screenshots/battle_intro.jpg) | ![Battle](docs/screenshots/battle.jpg) |
| The Ballistic Rhino appears | Movement mode: party HUD, target and minimap |
| ![Attack](docs/screenshots/battle_attack.jpg) | ![Guard break](docs/screenshots/guard_break.jpg) |
| An attack turn's hit effects | GUARD BREAK |

### The story, played past the route

Chapters 1 and 2 played through on the runner (2026-12-01), from the Lost Forest to the world map and Coriander; chapter 3 through the Serdberg Mountain Ruins to Villnore, the Audoula Temple, Kalstad, the Surts Volcano Caverns, Crell Monferaigne, the Crawsus Forest Ruins, the Dragonscrypt and the Palace of the Venerated Dragon (chapter 3 complete); chapter 4 through the fall of Dipan to its end; chapter 5 through Asgard (Heimdall, Odin, Rufus) and Valhalla to the Water Mirror; chapter 6 through the Twisted World Tree, Lenneth's return, the final battle against Lezard, the ending, the credits and the epilogue in Solde (2026-12-02). **The whole story runs natively, start to end.**

| | |
|:---:|:---:|
| ![Mithra](docs/screenshots/mithra.jpg) | ![Chapter 2](docs/screenshots/chapter2.jpg) |
| Freeing Mithra (chapter 1) | Chapter 2: Darkness in Dipan |
| ![Postern Gate](docs/screenshots/postern_gate.jpg) | ![Castle hall](docs/screenshots/castle_hall.jpg) |
| Dipan's Postern Gate | Dipan castle: the hall |
| ![Castle stairs](docs/screenshots/castle_stairs.jpg) | ![Creature](docs/screenshots/castle_creature.jpg) |
| The castle's lower hall | Under the castle |
| ![Lab](docs/screenshots/castle_lab.jpg) | ![Hrist](docs/screenshots/hrist.jpg) |
| The Three Mages' laboratory | Hrist |
| ![Dragon Orb](docs/screenshots/dragon_orb.jpg) | ![Kythena Plains](docs/screenshots/kythena.jpg) |
| The Dragon Orb | The Kythena Plains |
| ![World map](docs/screenshots/world_map.jpg) | ![Chapter 3](docs/screenshots/chapter3.jpg) |
| The world map: on to Coriander | Chapter 3: Ulterior Motives |
| ![Shop](docs/screenshots/shop.jpg) | ![Save menu](docs/screenshots/save_menu.jpg) |
| Coriander's general store | Saving at a save point |
| ![Serdberg arrival](docs/screenshots/serdberg_arrival.jpg) | ![Serdberg Mountain Ruins](docs/screenshots/serdberg.jpg) |
| Arriving at the Serdberg ruins | Serdberg Mountain Ruins |
| ![Spring](docs/screenshots/spring.jpg) | ![Wyvern](docs/screenshots/wyvern.jpg) |
| A Spring: the Sealstone page | The Wyvern atop Serdberg |
| ![Villnore](docs/screenshots/villnore.jpg) | ![Kraken](docs/screenshots/kraken.jpg) |
| Arriving in Villnore | The Kraken, Audoula Temple |
| ![Evolver](docs/screenshots/evolver.jpg) | ![Crell Monferaigne](docs/screenshots/crell.jpg) |
| The Evolver, Surts Volcano Caverns | Crell Monferaigne |
| ![Hydra](docs/screenshots/hydra.jpg) | ![Dragon Zombie](docs/screenshots/dragon_zombie.jpg) |
| The Hydra, Crawsus Forest Ruins | The Dragon Zombie, Palace of the Venerated Dragon |
| ![Dragon Orb](docs/screenshots/dragon_orb_palace.jpg) | ![Valhalla](docs/screenshots/valhalla.jpg) |
| The Dragon Orb's altar (end of chapter 3) | Chapter 4 opens in Valhalla |
| ![Magic circle](docs/screenshots/ch4_circle.jpg) | ![Crystal](docs/screenshots/ch4_crystal.jpg) |
| Chapter 4's climax | Two valkyries cannot coexist (end of chapter 4) |
| ![Heimdall](docs/screenshots/heimdall.jpg) | ![Odin](docs/screenshots/odin.jpg) |
| Heimdall, at the gates of Asgard (chapter 5) | Odin's throne room, Asgard |
| ![Odin at the crystal](docs/screenshots/odin_crystal.jpg) | ![Lezard and Odin](docs/screenshots/lezard_odin.jpg) |
| Odin at the crystal | Lezard's spell (the Odin battle) |
| ![Water Mirror](docs/screenshots/water_mirror.jpg) | ![Chapter 6](docs/screenshots/chapter6.jpg) |
| Hrist joins at the Water Mirror | Chapter 6: The Twisted World Tree |
| ![World Tree](docs/screenshots/world_tree_plain.jpg) | ![Lenneth](docs/screenshots/lenneth.jpg) |
| Below the Twisted World Tree | Lenneth returns |
| ![Valkyries](docs/screenshots/three_valkyries.jpg) | ![Valkyrie Alicia](docs/screenshots/valkyrie_alicia.jpg) |
| The valkyries against Lezard | The final battle |
| ![Ending](docs/screenshots/ending.jpg) | ![Epilogue](docs/screenshots/epilogue.jpg) |
| The ending | The epilogue in Solde |
| ![Einherjar crystal](docs/screenshots/einherjar_crystal.jpg) | ![Cheats: Einherjar](docs/screenshots/cheats_einherjar.jpg) |
| An einherjar crystal: Sylphide joins (all 20 crystals run natively) | Cheats > Einherjar: any of the 40 joins, shown on the party cards |

## Goal: a PC port, not an emulator

The end state has **zero PS2 hardware emulation**. Only the game's own code runs: the recompiled EE code and its
recompiled IOP modules. Everything that code produces goes to native PC paths: a renderer with its own targets and
textures built from the game's data, an audio mixer on the PC's clock, and frames paced by the host with the real frame
time. No GS (VRAM, swizzling, CLUTs), no VU microcode, no VIF/GIF packets, no SPU2.

Emulation is never the fix: where a native path is wrong, the native path gets fixed. Every VU0 instruction the game
runs is ported as the algorithm it computes (with the VU's own rounding), and an instruction that is not ported yet
stops the run with its address instead of being emulated. The reference for how things should look and sound is the
real game on [PCSX2](https://pcsx2.net/), compared screen by screen (and PCSX2 GS dumps to read the exact draw order
when a screen differs).

## Status

The port has two runners. Work now goes into the second.

| Runner | Base | State |
|---|---|---|
| `vp2s.exe` | [PS2Recomp](https://github.com/TheBozos/PS2Recomp) fork | Playable through the start of chapter 1. Frozen since early November 2026. |
| `vp2s-bozo` / `vp2s-bozo-headless` | [BozoEngine](https://github.com/TheBozos/BozoEngine) | Fully native, with no emulation fallback at all. `vp2s-bozo --window` plays in a window with your controller and sound; `vp2s-bozo-headless` runs hidden from pad scripts and saved states, for tests. |

**BozoEngine runner:**

| | |
|---|:---:|
| Main ELF and 23 overlay modules recompiled, including the battle modules (from the game's encrypted archives, or captured at load) | ✅ |
| The game's IOP modules (DBC manager, controller, sound device library, CSM, CSD, CSI) recompiled from their `.irx` files | ✅ |
| No GS, VIF or VU1: models, interface, particles, shadows and post effects drawn natively from the game's records | ✅ |
| VU0 code replaced by native algorithms; an unported site stops the run with its address | ✅ |
| Movies decoded natively; music decoded natively from the game's own buffers | ✅ |
| Boot, opening movies, title screen | ✅ |
| Logun's harbour, the town of Solde: streets, houses, camp menu | ✅ |
| Leaving town, the world map, the Lost Forest (haze, particles, minimap) | ✅ |
| First battle (Ballistic Rhino, started with the `--battle` debug launcher): HUD, attack turns, effects, 16 000+ frames with no unported site | 🔧 |
| Game window, controllers and keyboard, sound, memory cards, save states (`vp2s-bozo --window`) | ✅ |
| Full speed: boot, movies, menus, the field and the first battle at 60 frames a second | ✅ |
| Rest of the game | ⏳ |

✅ works · 🔧 in progress · ⏳ not reached yet

These documents record the work:
- [docs/BOZO_MIGRATION.md](docs/BOZO_MIGRATION.md) is the BozoEngine port's log, newest first: every native algorithm with its evidence.
- [docs/RECOMPILER.md](docs/RECOMPILER.md) is the PS2Recomp-era log.
- [docs/vp2_models.md](docs/vp2_models.md) and [docs/vp2_dof.md](docs/vp2_dof.md) document the model format and the post effects.
- [docs/AUDIT.md](docs/AUDIT.md) is the initial feasibility audit: disc layout, modules, compression and encryption.

## How it works

```
your disc ──► tools/extract.py ──► main ELF + overlay modules (decrypted, decompressed) + IOP modules + asset files
                    │                          │
                    │                          ├─► BozoEngine's bozo-recomp (EE) and native_irx (IOP) ──► C++ ──┐
                    │                          │                                                               │
                    │                          └─► Ghidra + ps2_recomp (PS2Recomp, the older runner) ──► C++    │
                    │                                                                                          ▼
                    └─► offline conversions (textures, meshes, glyphs, music tables) ──► BozoEngine runtime + bozo/ ──► vp2s-bozo, vp2s-bozo-headless
```

- Most of the game's code is loaded at run time as overlay modules, stored encrypted (SLE) and compressed (SLZ).
  `tools/extract.py` unpacks them; `tools/vp2_archives.py` opens the encrypted `p@Ck` archives, where the battle modules
  live. Modules that no archive holds are saved the first time the game loads them (`<build>/captured_modules/`, never
  committed) and recompiled by the next build.
- `tools/vp2_bozo.py` prepares the images, has BozoEngine recompile each module to C++, and builds the runner. Each
  remaining COP2 (VU0) instruction is compiled as a guarded native site. `bozo/` holds the port's native side:
  - the VU0 algorithms (`native_math.cpp`, `native_random.cpp`, ...);
  - the kernel bindings;
  - the readers that turn the game's model, interface, particle and effect records into native draws.
- The game's textures and meshes are converted once, offline, from your disc (`tools/vp2_textures.py`,
  `tools/vp2_meshes.py`, then `tools/vp2_bozo_meshes.py`). The running game is matched to them by the keys it passes its
  own loaders.

The engine is [BozoEngine](https://github.com/TheBozos/BozoEngine), shared with the team's other ports. The port builds on
one of its releases, pinned by version and SHA-256 in `cmake/bozo_engine.json`; configuring fetches it into
`external/BozoEngine` (`cmake/bozo_engine_fetch.cmake`, or on its own `cmake -P cmake/bozo_engine_fetch.cmake`). To work on
the engine and the port together, point `VP2S_BOZO_ENGINE_ROOT` (or `tools/vp2_bozo.py --engine`) at a BozoEngine
checkout; an engine bump moves the pin to a newer release. The older runner's PS2Recomp fork is still in `external/PS2Recomp`.

## Requirements

- Windows 10 or 11, Python 3.10 or later
- Your own disc image of `SLUS-21452` (check the hash above)
- The 16-byte SLE key, in `VP2S_SLE_KEY` or `<build>/sle_key.txt` (32 hex digits). It is not distributed: the game
  computes it at boot; see `load_sle_key` in `tools/slz.py`.
- For the BozoEngine runner:
  - MSYS2 UCRT64 (`C:\msys64\ucrt64`: g++, CMake, Ninja);
  - an FFmpeg development tree (`BOZO_FFMPEG_ROOT` or `--ffmpeg`).
  - for the windowed runner, SDL3 and Dear ImGui: the first configure downloads them (pinned versions), or
    `FETCHCONTENT_SOURCE_DIR_SDL3` / `FETCHCONTENT_SOURCE_DIR_IMGUI` name local copies.
- For the extraction pipeline and the older runner:
  - Visual Studio 2022 Build Tools ("Desktop development with C++": MSVC, CMake, Ninja);
  - Ghidra (`GHIDRA_INSTALL_DIR`) with the Emotion Engine extension zip (`VP2S_GHIDRA_EE_ZIP`).

## Build

```powershell
git clone --recurse-submodules https://github.com/TheBozos/VP2S_Recomp.git
cd VP2S_Recomp
$env:VP2S_BUILD = "build_usa"; $env:VP2S_ISO = "Valkyrie Profile 2 - Silmeria (USA).iso"
python tools/pipeline.py
```

The pipeline extracts the disc and builds the older runner:
- `VP2S_BUILD` picks the build tree;
- `VP2S_ISO` picks the disc image (else the first `.iso` in the project root);
- the stages are `extract`, `wrap`, `ghidra`, `tool`, `sdk`, `entries`, `recomp`, `vu`, `report`, `port`, `test`;
- each stage skips work whose outputs are up to date (`--only <stage>`, `--from <stage>`, `--force`).

Then run the offline conversions, once (they read the asset files `extract.py --assets` wrote):

```powershell
python tools/vp2_archives.py "<disc image>" --out build_usa/extract/assets
python tools/vp2_texture_keys.py --assets build_usa/extract/assets --index build_usa/vp2_texture_index.json
python tools/vp2_textures.py --assets build_usa/extract/assets --index build_usa/vp2_texture_index.json --out build_usa/vp2_textures
python tools/vp2_meshes.py --assets build_usa/extract/assets --out build_usa/vp2_meshes
```

Then the BozoEngine runner:

```powershell
python tools/vp2_bozo.py --stage build --jobs 4
```

This builds the engine's tools and generates the C++ for main and the 23 overlay modules (`--inputs`). It also
converts particle materials, meshes, glyphs and music tables into `build_usa/bozo`, then builds
`build_usa/bozo_port/vp2s-bozo.exe` (windowed) and `vp2s-bozo-headless.exe` (tests) and runs its 95 unit checks (`ctest`). `--stage generate` stops after the
generated code. After changing only `bozo/` sources, `cmake --build build_usa/bozo_port` is enough.

[tools/README.md](tools/README.md) documents every stage and tool.

## Run

### BozoEngine runner: play

```powershell
build_usa\bozo_port\vp2s-bozo.exe --window --iso "Valkyrie Profile 2 - Silmeria (USA).iso"
```

(or set `VP2S_ISO` and pass `--window` alone). The game opens in a window, with:
- your controller, or the keyboard (the same keys as the older runner's, below; `input.ini` in the user folder
  changes them);
- sound;
- its memory cards in `%APPDATA%\VP2S_BozoEngine\cards` (never the older runner's), and its log in `logs\`
  beside them.

| Key | What it does |
|---|---|
| F11 or Alt+Enter | Fullscreen |
| F2 / F3 | Settings window / frame counter |
| F5 / F7, F6 | Save / load a state, choose its slot (0-9) |
| F8 | Screenshot |

The game stops with a message when it reaches code that is not native yet (see Status).

### BozoEngine runner: tests


```powershell
build_usa\bozo_port\vp2s-bozo-headless.exe --iso "Valkyrie Profile 2 - Silmeria (USA).iso" --frames 40000 `
    --pad-script tools\pad_scripts\bozo_logun_armory.txt --capture shots\c.png
```

The runner has no window or live input yet. It plays the game for `--frames` frames from a pad script and saves the
frames it draws. A site the port has not made native yet ends the run with its address, the function it is in, and
the CPU registers.

| Option | Effect |
|---|---|
| `--iso <file>` | Your USA disc image (required) |
| `--frames <n>` | Frames to run |
| `--pad-script <file>` | Button presses as `frame:BUTTON/frames,…`; `tools/pad_scripts/` has the boot-to-Logun-to-forest route and a battle |
| `--capture <file.png>` | Save frames as `<file>_<frame>.png`; `VP2S_BOZO_CAPTURE_FROM` and `VP2S_BOZO_CAPTURE_EVERY` choose which ones |
| `--save-state <file> --save-state-at <frame>`, `--load-state <file>` | Save the whole machine at a frame, and start from it later |
| `--card-dir <dir>` | Memory cards in a folder. Without it, the cards are fresh, formatted and kept in memory, so your saves are never opened |
| `--warp <map>[,x,y,z[,facing[,entry]]]` | Debug: the next event-script step changes to that map |
| `--battle <id>[,stage[,flags]]` | Debug: the next event-script step starts that battle (event op 0x38) |

`VP2S_BOZO_SEED` fixes the game's random seed, so runs repeat frame for frame. `VP2S_BOZO_BOUNDARY_RAM=<file>` saves
EE memory when a run stops at an unported site.

### Older runner (`vp2s.exe`)

```powershell
build_usa\port\vp2s.exe build_usa\extract\iso\SLUS_214.52
```

or set `[game] elf` in `vp2s.ini` and start `vp2s.exe` alone. The disc image is found through `VP2S_ISO`, or by
searching upward from the ELF's folder (an image named `(USA)` first).

#### Settings: `vp2s.ini`

Written next to `vp2s.exe`, with comments, the first time it starts. An environment variable with the same meaning wins
over the file, so test scripts and diagnostics keep working.

| Section | Key | Effect |
|---|---|---|
| `[game]` | `elf` | The `SLUS_214.52` to start when none is given on the command line |
| `[display]` | `window_size` | Window size at start, `WIDTHxHEIGHT` |
| | `show_fps` | The frame counter at the top right (F3 toggles it) |
| | `interpolate` | Frames in between the game's own (smoother motion, one frame later) |
| `[audio]` | `mute` | No sound |
| `[input]` | `start_analog` | The pad starts in analog mode (the party moves with the left stick in battles) |
| `[env]` | `NAME = value` | Any other runtime variable (testing, diagnostics) |

#### Controls

A controller is used when one is connected; otherwise the keyboard (US key positions):

| PS2 button | Keyboard |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross / Circle / Square / Triangle | X or Space / C or Esc / Z or Numpad 0 / V or Numpad 1 |
| L1 / R1 / L2 / R2 | Q / E / Left Shift / Right Shift |
| Start / Select | Enter / Tab |

In the field, Start pauses and Select opens the camp menu.

| Key | What it does |
|---|---|
| F3 | Show or hide the counter at the top right: frames shown per second and EE speed |
| F9 | Screenshot of the game screen (`vp2s_shot_N.png`) |
| F1 | Runtime debugger (builds with `VP2S_DEBUG_UI`) |

<details>
<summary><b>Diagnostic and comparison options</b> (environment variables)</summary>

| Variable | Effect |
|---|---|
| `VP2S_ISO=<path>` | Disc image to read |
| `VP2S_GS=1` | The old GS path, to compare only |
| `PS2X_NATIVE_AUDIO=0` | The emulated SPU2 instead of the native mixer, to compare only |
| `PS2X_AUDIO_MUTE=1` | No sound (test runs) |
| `VP2S_DIAG=1` | Every 5 s: PC, resident modules, guest threads, IOP state, and a screenshot (`vp2s_diag_N.png`) |
| `VP2S_PROFILE=<seconds>` | Sampling profiler: where the busiest host threads spend their time |
| `VP2S_HANG_DUMP=<seconds>` | If the display freezes that long, write every host thread's stack to `vp2s_hang.txt` |
| `PS2X_PAD_SCRIPT=t:BUTTON[/ms],…` | Scripted button presses (seconds from start), for unattended runs |
| `PS2X_PAD_NO_HOST=1`, `PS2X_WINDOW_NO_FOCUS=1` | Test runs that never read your pad or take the focus |
| `PS2X_MPEG_SKIP=<n>` | End every movie after n pictures (tests; use 30) |
| `PS2X_CAPTURE_WINDOW_DIR=<dir>`, `PS2X_CAPTURE_INTERVAL=<n>` | Save the displayed frame every n frames |
| `VP2S_DRAW_ORDER_LOG=1` | Now and then, every model drawn with its batches, the post passes among them |
| `VP2S_POST_LOG=1`, `VP2S_UI_TREE_LOG=1`, `VP2S_UI_SPRITE_LOG=1` | The post effects' parameters, the interface's layer tree and its sprites |
| `VP2S_MODELS_SKIP=<i>,…` | Leave out the frame's i-th model (bisecting a picture) |

</details>

## Known issues

- **BozoEngine runner:** a scene the route has not visited may stop at a site that is not native yet. Battles start by
  playing: the map's own script starts them (checked 2026-12-01 with the Lost Forest tutorial battle, played through
  its lessons with real hits, won, back to the forest, and on into the next battle). `--battle` remains a debug launcher that starts any battle directly.
- **Older runner:** frozen in early November 2026. Its field pause screen loses the town, and Logun's far distance
  is less blurred and a little brighter than on PCSX2.

## Repository layout

| Path | Contents |
|---|---|
| `tools/` | Pipelines (`pipeline.py`, `vp2_bozo.py`), disc extractor, SLZ/SLE library, archive / texture / mesh / glyph converters, pad scripts |
| `cmake/` | `bozo_engine.json` (the BozoEngine release pin) and `bozo_engine_fetch.cmake` (its download and check) |
| `bozo/` | The BozoEngine runner: entry point, kernel bindings, native VU0 algorithms, native models / interface / particles / effects |
| `tests/` | The runner's unit checks (`vp2s-bozo-*-check`): each native algorithm against a VU0 reference or recorded game values |
| `port/` | The older runner's front end (PS2Recomp): entry point, settings, game overrides, native models / interface / textures; `port/app/` the window's icon |
| `ghidra_scripts/` | Headless Ghidra scripts |
| `scripts/` | One-off analysis and check scripts |
| `docs/` | BozoEngine port log, recompilation log, model and post-effect notes, feasibility audit; `docs/branding/` the logo and banner |
| `external/BozoEngine` | BozoEngine, the release `cmake/bozo_engine.json` pins (fetched, not committed): recompiler, IOP recompiler, runtime, renderer |
| `external/PS2Recomp` | PS2Recomp fork (submodule), for the older runner |

Everything derived from the game (`build*/`, `extracted/`, `out/`, `work/`, `ghidra/`, disc images) is git-ignored.
Never commit or redistribute it.

**Logo.** VP2S's variant of The Bozos' logo: the team clown (console shapes: cross and triangle eyes, a red circle nose,
square teeth, on the PS2 BIOS blue with boot towers) in a winged Valkyrie helmet, drawn by `docs/branding/make_logo.py
vp2s` (the generator comes from TMB_Recomp). No game art.

## Credits

- [The Bozos](https://github.com/TheBozos) (boubou666, Arzaroth): this port, and the team's other PS2 recompilations it shares its fork with.
- [BozoEngine](https://github.com/TheBozos/BozoEngine), The Bozos' recompiler and native runtime, which the port now runs on.
- [PS2Recomp](https://github.com/ran-j/PS2Recomp) by ran-j and contributors (GPL), the recompiler and runtime the port was first built on.
- The Drakengard recompilation and the team's other ports (TMB, JC2, TTA), developed alongside this port on the same engines; many runtime fixes are shared.
- [PCSX2](https://pcsx2.net/), the reference every screen is compared against.
- *Valkyrie Profile 2: Silmeria* © tri-Ace / Square Enix. This is an unofficial fan project, not affiliated with or endorsed by them.
