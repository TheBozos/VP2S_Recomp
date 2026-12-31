# Release checklist

A release is a zip of code and tools only: the player's PC builds the game from their own USA disc
(`tools/vp2s_build.py`). Nothing of the game goes into Git or a release: no ELF, IRX, ISO, generated code, converted
data or SLE key. `tools/make_release.py` audits every file for those and refuses the zip otherwise. A release is
published by the owner only: the script makes a **draft**.

## Make it

1. `CHANGELOG.md`: move the Unreleased entries under `## [<version>] - <date>` and update the links.
2. The engine: `cmake/bozo_engine.json` pins a BozoEngine release (version and SHA-256).
3. The function maps: after any change to how modules are extracted, `python tools/vp2_function_maps.py export`
   then `check`, and commit `recomp/maps`. `install` refuses module images the maps were not made for.
4. Commit, push, then **Actions > Release > Run workflow** on that branch, with the version and "draft" ticked
   (`.github/workflows/release.yml`). It makes the zip, the sources zip, the Linux archive and the AppImage with its
   sources, checks them without game data, and puts them in a draft release. Without "draft" it is a test build: the
   files are the run's artifacts. Then the checks below, on the files of the draft.

   Steps 5 and 6 make the same on a PC instead.

5. The Windows zip:

   ```powershell
   python tools/make_release.py --version <version> --kit D:\bozo_kit\kit --out D:\BozoScratch\VP2S\release --with-sources
   python tools/make_release.py --verify-zip D:\BozoScratch\VP2S\release\VP2S_Recomp-<version>.zip
   ```

   The kit is the team's BozoEngine kit (TMB_Recomp's `tools/make_build_kit.py`); its SDL3 and Dear ImGui sources
   must be the archives the pinned engine fetches (checked).

6. The Linux download, on Linux (WSL2 Ubuntu here, its files on D:), into the same `--out` before `--publish`:

   ```bash
   python3 tools/make_release.py --linux --version <version> --kit /mnt/d/bozo_kit/kit --out /mnt/d/BozoScratch/VP2S/release
   python3 tools/make_release.py --verify-tar /mnt/d/BozoScratch/VP2S/release/VP2S_Recomp-<version>-linux.tar.gz
   ```

   Only the kit's `deps/` is shipped (SDL3, Dear ImGui sources); the launcher is built with the system's GCC and must
   need only libc. A Windows run with `--publish` attaches the archive and adds the Linux section to the notes.

   The AppImage, from that archive (BozoEngine's `docs/appimage.md`; `tools/appimage.json` names the commit to use):

   ```bash
   <BozoEngine>/tools/appimage/toolset.sh /var/tmp/bozo-appimage
   python3 <BozoEngine>/tools/appimage/appimage.py --release <out>/VP2S_Recomp-<version>-linux.tar.gz \
       --toolset /var/tmp/bozo-appimage --port tools/appimage.json --out <out> --sources
   ```

   `--publish` attaches it with its sources, which its licences ask for.

## Check it before the draft

- A fresh unzip into a path with spaces and accents, offline, with only the bundled kit: `Build VP2S.cmd` (and
  RecompLauncher's prepare: `kit\python\python.exe -X utf8 source\tools\vp2s_build.py --disc=<iso> --out build
  --game game --progress-lines`) builds the game; stopped once and resumed; run again it says "Already built".
- The built game: boot, title, load a save, a field map, a battle, a movie, sound; exit normally. Use a scratch
  `PS2X_USER_DIR` (never the owner's saves).
- The launcher's self-test on the fresh unzip, its windows off the screen and the game hidden (it builds the game,
  stops and resumes it, plays, closes it, crashes it on purpose; a screenshot of every screen):

  ```bat
  set PS2X_USER_DIR=<scratch>& set PS2X_PAD_NO_HOST=1& set VP2S_BUILD_JOBS=3
  "VP2S Launcher.exe" --offscreen --selftest <USA iso> --wrong <European iso> --error-demo --cancel --play-seconds 25 --crash-seconds 15 --shots <dir>
  ```

  `selftest.log` in the shots folder must end with "selftest done" and no FAIL line.
- The game folder runs on its own: `game\vp2s-bozo.exe --window` finds `data\` and `disc.iso` next to it.
- A VISIBLE window boots past the title from the built game (`game\vp2s-bozo.exe --window` with a controller
  plugged in, PS2X_PAD_NO_HOST=1 PS2X_WINDOW_NO_FOCUS=1 so it takes no input): code behind `!hiddenWindow` (the
  button icons' check) never runs in the self-test or the tests, and 0.1.4 shipped with every such window stuck on a
  black screen. The log's `[window] t=` lines must show game frames counting up.
- Linux: the archive extracted into a path with spaces, `source/tools/vp2s_build.py` builds with the system's tools
  (TMPDIR in RAM under WSL: /mnt/d refuses sockets), the bench scenes' end-RAM hashes match Windows', and the
  launcher's self-test runs with `SDL_VIDEODRIVER=offscreen SDL_AUDIO_DRIVER=dummy` (no window on the desktop, no
  sound) and Mesa's software GL (`GALLIUM_DRIVER=llvmpipe`): under WSL's D3D12 GL the launcher hung once starting the
  build (fork with the driver's threads). llvmpipe draws a few left-edge artifacts the GPU drivers do not; compare
  pictures with `GALLIUM_DRIVER=d3d12` (they match Windows'). Scripts: D:\BozoScratch\VP2S\linux\*.sh.
- The AppImage: on a system without a compiler (or with it hidden), it unpacks, the launcher builds the game, `--play`
  starts it; the next version's AppImage put beside it updates the folder and rebuilds.
- The AppImage as RecompLauncher installs it: unpacked (`--appimage-extract`), never run, `recomplauncher.json` at its
  top. `tools/check_recomplauncher.py` checks that its prepare step starts there without the system's compiler.
- An update over the previous version (from the second release on): unzipped over it, rebuilt, played, saves kept.

## Publish

`--publish` (after `--dry-run`) creates the draft with both zips, their `.sha256` and `RELEASE_NOTES.md`. The owner
reviews the draft and publishes it.

## Releases

- All are releases (marked so 2026-12-12; they were pre-releases at first, which left the repository with no latest
  release for the launchers' update check).
- 0.1.0 (2026-12-11): the first release, with VP2S Launcher; tag v0.1.0 at 17bd645.
- 0.1.1 (2026-12-12): the Linux download; builds from paths with spaces (#7); tag v0.1.1 at 94df1c4.
- 0.1.2 (2026-12-12): the Equip skill gauge (Check unlearned skills no longer stops); tag v0.1.2 at 0065d3e.
- 0.1.3 (2026-12-12): cheats 100% drop rate and 90 of every item (#9); tag v0.1.3 at 858389b.
- 0.1.4 (2026-12-14, tag v0.1.4 at 3478935): Trulio's cheats (#6), stretched 16:9, Xbox button icons, two controllers, HDR full screen,
  high render scale stutter, SPU2 Gaussian resampling, saves no longer marked by the anti-cheat (#10), no-AVX2 CPUs.
- 0.1.5 (2026-12-14, tag v0.1.5 at 0da1513, branch release/0.1.5 from v0.1.4): hotfix only, the black screen at start
  (input lock taken twice by the button icons' check, visible windows only). Checked by an update over the 0.1.4
  install and a VISIBLE window boot of its build (the offscreen self-test cannot see a visible-window-only path).
- 0.1.6 (2026-12-15, draft from 40efb6b): frame rates above 60, Game Rate 120, Stick Dead Zone (#18, engine 0.7.66),
  French battle interface and French state loads, no pause after a state load with another disc's text, the Settings
  Video page crash (#16, #17). Checked by updates over the 0.1.5 install (then over the first 0.1.6 build), VISIBLE
  boots at 120 (the last with the dead zone Off, sound queue steady), and the launcher self-test on a fresh unzip under
  an accented path (on ce6ebac). WSL refused to start with 11.7 GB free (it asks for half the RAM): close big programs
  before the Linux archive.
