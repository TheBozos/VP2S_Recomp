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
4. Commit, push, then:

   ```powershell
   python tools/make_release.py --version <version> --kit D:\tmb_kit_bozo\kit --out D:\BozoScratch\VP2S\release --with-sources
   python tools/make_release.py --verify-zip D:\BozoScratch\VP2S\release\VP2S_Recomp-<version>.zip
   ```

   The kit is the team's BozoEngine kit (TMB_Recomp's `tools/make_build_kit.py`); its SDL3 and Dear ImGui sources
   must be the archives the pinned engine fetches (checked).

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
- An update over the previous version (from the second release on): unzipped over it, rebuilt, played, saves kept.

## Publish

`--publish` (after `--dry-run`) creates the draft with both zips, their `.sha256` and `RELEASE_NOTES.md`. The owner
reviews the draft and publishes it.

## Releases

- 0.1.0 (2026-12-11, pre-release): the first release, with VP2S Launcher; tag v0.1.0 at 17bd645.
