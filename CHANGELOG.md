# Changelog

All notable changes to VP2S_Recomp's player builds. The format follows [Keep a Changelog](https://keepachangelog.com/),
and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- **Keep my cheats** in F2 > Cheats: the cheats you turn on, there or in the camp menu, are on again the next time you
  play (#9). Off by default.
- Two cheats (#9): the special attack gauge is full after one hit, and a won battle masters the skills your equipment gives.
- F2 > Video: **Glow** (Normal, Half, Off) for the halo around bright things, and **Soft Focus** (On, Off) for the blur
  some places lay over the whole picture, such as the first cave (#48). Less is sharper and easier on the graphics card.
- F2 > Video: pixelated textures, the unfiltered look of a PS1 game. Off by default.
- Floor Reflections (F2 > Game, off by default): smooth floors (marble, cut and carved stone, wooden floors indoors) and some
  waters mirror the characters and the room (#48). Not on the PS2. Only on the floors and waters chosen for it so far.
- Ambient Occlusion (F2 > Game, off by default): corners, and what is under or behind things, are a little darker (#48). Not on
  the PS2. Shows most indoors.

### Changed
- BozoEngine 0.7.133 (from 0.7.125). It lets the game draw its own effects inside the 3D picture, for floor reflections and
  ambient occlusion (#48).

### Fixed
- Widescreen: the white glare of the sun stopped short of the right edge of the picture and left a darker strip there, for
  example in the cutscene over the forest. It now covers the whole picture.

## [0.1.26] - 2027-01-01

### Fixed
- After a long session a cutscene could stand still for ever, and skipping it left a black screen (seen
  after the wyvern in the Serdberg ruins). The game keeps a list of its sleeping threads; the port could let a timer in while
  the list was being changed, and the thread that reads the disc was then never woken.
- With a fan translation the game could stop some seconds after an area loads, on a still picture (#30). The game checks the
  disc's program and stops itself on purpose when it was changed; that check no longer stops it.
- Movies inside the story, such as the king's execution: the subtitles show with the picture (#32). None showed during the
  movie, and they all ran after it over a black screen, in every language.
- The opening movie of a new game shows its staff credits, as on the PS2. They were never drawn.
- Movies have their right shape: they fill a widescreen picture, and stand between black bars on a 4:3 one, as on the PS2.
  They were drawn too narrow in widescreen and too tall on 4:3.
- The glass bridge to Valhalla (#32) is clear again, with what is behind it bent in the glass. It was drawn as blurred solid
  blocks, and flickered between the two.
- Widescreen: the "Skip" button during a Soul Crush stays on its plate as it slides in. It jumped off and back.
- Widescreen: on the overall map (R2), how much of the map is explored stands beside its icon again, and the place's name is at
  the screen's left side. The map's panel no longer jumps to the middle as it opens and closes.

## [0.1.25] - 2027-01-01

### Fixed
- Flat orange triangles on the floor and walls around glowing orbs in some battles (#32): the orbs' light
  was drawn as solid colour over the stone.
- The game stopped with "unported native UI text class 15a8f0" when a read from the disc image took longer than five
  seconds (#32): it shows its "Reading disc." sign then, which was not drawn. It is now, and the game goes on.
- Battles could stop with "procedural mesh has no screen feedback texture" (#30): a shimmer that bends the picture behind it
  was drawn before the first copy of that picture existed.
- Battles: party members appeared and disappeared at once when you take control of the leader; they fade, as on the PS2.
- The same fault in cutscenes and on the field: characters who should fade stayed solid, helmet feathers were missing, light
  covered the trees in front of it, a palace wall in shadow was lit, and snowy trees hid the branches behind them.
- Battles in a meadow: the grass has soft edges, as on the PS2.
- German and Spanish text: "Skip this sequence?", the pause screen's controls and chapter, and other prompts were still in
  English. A few more places now follow the text language in French, German, Italian and Spanish, among them the opening of
  chapter 4.
- Japanese text: battles stopped the game while loading, and so did three scenes later in the story.
- The game could stop during a Soul Crush with "native particle kinds lack allocation provenance". The game frees an
  effect's data when a Soul Crush starts and ends, and a particle could still be drawn from it a moment later. It is now
  drawn as on the PS2, and left out if the memory is already used for something else.
- A state loaded while a movie played, such as the opening one after the title: the movie's last picture stayed behind the
  game and showed through the light, the walls and the ground until the next movie, and no state could be saved ("a movie
  is playing").
- Now and then, no input after loading a state: one loaded at the moment a controller sample was on its way left the game
  without input, in every state loaded after it too, until it was started again.
- Widescreen: a sealstone's effects ("Party Effect", "Area Effect", on entering a place or when a stone is moved): the
  titles' bars stood further in than the lines under them, and the right one ended short of the screen's side.

## [0.1.24] - 2026-12-31

### Added
- The launcher has a "3D models" tab (#21): it lists the disc's characters, monsters, objects and effects, shows a picture of
  the selected one, and exports one or many as .glb files for Blender and other 3D programs, with their skeletons,
  animations and textures. The cutscene faces come with their shapes: closed eyes, mouth positions and expressions.
- An AppImage for the Steam Deck and other Linux systems (#41), `VP2S_Recomp-<version>-x86_64.AppImage`: the Linux version
  with the compiler and everything else the build needs inside, so nothing has to be installed. It unpacks beside itself
  once, then opens the launcher; with `--play` it starts the game, for Steam's Gaming Mode.

### Fixed
- Widescreen: the characters' portraits in the menu and in battle, and the target's, were a quarter too narrow. They now
  have the same proportions as in 4:3.
- Widescreen, in shops: the character's portrait was stretched to the sides, the category icons were drawn wider than high,
  and the texts under the item list changed sides while it scrolled. The list and the icons now always stay in the middle.
- Widescreen: on the equipment page, the level and the HP stood far from their labels.
- Widescreen: in the camp menu's pages (items, equipment, skills, status) the pointer stood beside its list. It now goes
  with the window it points at.
- Widescreen, in battle: the command menu (items, magic, change weapon) of the first and fourth character went to the
  screen's side, away from their plate; on the Pause page, the four attack buttons, L1 and L2 were drawn far from their
  text; on the result page the money's unit stood far from the amount and the title jumped as it came in; the words over
  a character ("Target", "Stun") left it near the screen's side.
- Widescreen: on the Free Soul page the equipment stood apart from the rest of the page.
- Cutscenes with several characters close together, such as the talk between Leone and Arngrim, could drop well below 60
  frames a second (#32). They, and battles, now need much less of the processor, and the game keeps its pace better while
  other programs work in the background.
- "nonfinite native component-product input": the game could stop with this in Serdberg Mountain Ruins, when a heavy object
  was thrown. It now goes on, as on the console.
- In the scene after the battle with Odin the game stopped with "unqualified native DOF block mode" when Alicia's ring falls
  (#34): the blur there can be completely transparent for a moment. The same scenes also ran at about half speed.
- The game stopped with "unported native destination alpha test" in a scene after a boss battle (#32).
- The game stopped with "nonfinite native model input/result" (#32), in the Palace of the Venerated Dragon among others: a
  moving part of a model, such as cloth, can fly infinitely far away for a moment. It is then not drawn, as on the console.
- On a snowy field the trees and the distance flickered pale when the game skipped a picture, for example after a pause (#44).
- With the Portuguese text, opening Language in the game's own Settings stopped the game with "native glyph index/palette
  part outside converted font" (#46).
- The title screen starts on LOAD GAME when the memory card holds a save, as on the PS2.
- Sound: after a stall or a loading, the sound no longer stays close to running dry (short cuts) for several seconds.
- Game Rate above 60: the scenery no longer flickers between the game's own frames.

### Changed
- BozoEngine 0.7.125 (from 0.7.120).

## [0.1.23] - 2026-12-29

### Fixed
- In Chateau Obsession, photons bounced off the barred gate in front of the enemy (#34). They go through the bars again, as
  in the original game, so the enemy behind can be frozen and used to change places.
- In the Palace of the Venerated Dragon the game stopped with "native mesh texture not registered" (#34): the arm that comes
  off a Muscular Stalker names pictures that are nowhere on the disc. Five enemies have such pieces, 30 in all; they now use
  the enemy's own pictures.
- The game stopped with "unqualified inverse pivot matrix input" when something in the scene was thrown impossibly far away
  (#32). It now goes on, as on the console.

## [0.1.22] - 2026-12-29

### Fixed
- When the drive with the disc image dropped out while playing (a handheld's memory card after sleep, a USB drive), the
  game could read nothing more until it was closed: no new music, voices or rooms. It now opens the image again and goes on.
- In Coriander the game could stop with "native mesh samples offscreen target ... with another layout": the glow had
  taken the memory of the town's reflections. They now keep their own picture.
- Changing the render scale left the images of the old one in memory, over 1 GB after a few changes, until the game was
  closed; turning anti-aliasing off left its images too.
- With HD textures, Hrist's sword turned plain purple in her scene in Dipan Castle and disappeared up close (#32). In the
  4K Remastered pack some 250 images have lost faint parts of their transparency, which the game reads as shine and as
  what to draw. The game now puts those back while it loads them: a pack already converted needs nothing done.

### Changed
- With Frame Rate above 60, heavy scenes take up to 30 % less of the processor's time: the scene with Hrist in Dipan
  Castle fell below 60 on a fast PC and now holds it.

## [0.1.21] - 2026-12-28

### Fixed
- The game closed at the start of every battle when the same attack was in several attack slots (#34), which the cheat
  **Same attack set more than once** allows: the game itself stops on that. The battle now starts, with the cheat on or off.
- Water ripples and the shimmer of hot air were drawn over what stands in front of them: in Solde's scene with Alicia and
  Silmeria the shoes and the ground looked doubled and distorted (#32).
- Preparing the game could stop with "cannot open output file bozo-externals.exe: Permission denied" (#36): Windows does
  not let the build replace a program that still runs or that a security program is checking. The build now moves the old
  file away and tries again, and says what to do when Windows keeps refusing.
- The glow in the caves and some other places took more than half of the graphics card's time at a high render scale
  (#37). The first cave's rooms now need a quarter to a third less, with the same picture.

## [0.1.20] - 2026-12-28

### Added
- **F2 > Game > Stick Range:** how far a stick must be pushed to count as a full push. On a stick that stops short (some
  handhelds, worn sticks, a shortened range in Steam's controller settings) the leader turned but hardly walked outside
  battle, while battles and jumps felt normal (#32). The log now also says how far the left stick was pushed.

### Fixed
- Cloth trembled in cutscenes and while walking: the light blue cloth at Alicia's side and the hem of her cloak jumped
  between two places every frame (#32). The game computes cloth and hair 30 times a second; at 60 (and 120) steps a
  second they now move smoothly from one computed pose to the next.
- The game stopped in Serdberg's ruins when the heavy stone fell on the loose floor and broke through it (#34). The game
  gives some pieces of that floor impossible speeds; they are now computed the way the PS2 does it, far out of sight.

## [0.1.19] - 2026-12-27

### Fixed
- The game could stop at its very first battle, the tutorial's included ("jump to 0x511800: no generated code"): the build
  had left out the battle's code without saying so. The build now always takes it from the disc, extracts it again when its
  files are gone, and stops with a clear message if it still cannot find them.

## [0.1.18] - 2026-12-27

### Fixed
- The game stopped with "unported native frame filter alpha during a spell-cast trail", for example when a heavy block fell
  in the Serdberg Mountain Ruins (#34). It happened after an enemy's spell followed by loading an earlier save state: the
  port took the spell's afterimage for still running. The glow and the afterimage can now also run at the same time.
- Loading a save state (F7) could end the game with "a queued handler has a library completion that cannot be saved",
  mostly in battles and while one was loading (#30). The load now waits for a safe moment, a second at most.

## [0.1.17] - 2026-12-26

### Fixed
- **Japanese voices: the battles still spoke English** (#25). Every fighter's and enemy's voice in battle, and the lines
  before, during and after a fight, now come from your Japanese disc too, not only the story scenes. The voices are read
  from the disc image when they are needed instead of being kept in memory.
- The game stopped when START (Controls) was pressed on the overall map (R2) (#25).
- Widescreen: the game could stop in or after a battle ("jump to 0x0"). The port marked a camera the game had already freed,
  and the mark landed in the data of something else.
- Progressive scan: the "BREAK MODE" banner showed the picture behind it squashed in strips (#25).

## [0.1.16] - 2026-12-26

### Fixed
- The game could stop when a battle began ("native column capture ... request differs"), after several battles in one
  session (#32). The port kept a record of an earlier battle's opening effect and mistook it for the new one's.

## [0.1.15] - 2026-12-25

### Added
- **HD textures from the launcher**: a new HD textures tab takes a texture pack made for PCSX2 and the USA disc (your own
  download, as a .zip), converts it on your PC (a few minutes, about 4 GB) and turns it on. It can be turned off there or
  in the game (F2 > Video), stopped and resumed, or removed. No pack comes with this port.

### Fixed
- **Brazilian Portuguese text: the game stopped when the red orb in Dipan Castle was hit** (#30). Where a text is shorter or
  longer than the English one, the port worked out the place and size of some of the room's other blocks wrongly. All of
  them are now found by their own headers, for every text language. Save states made before are repaired when loaded.
- Two story scenes could stop ("unqualified object-transform arithmetic overflow") when an invisible strand of hair ran away
  to very large numbers, as it does on the console; seen with the French text. The numbers now saturate as the console's do.

## [0.1.14] - 2026-12-25

### Fixed
- **0.1.13 with a 4:3 screen: the game stopped ("no game frame ended") at the first cutscene shot without a subtitle.** The
  black bars of 4:3 cutscenes, drawn again since 0.1.13, never reported that they were done.
- 4:3 cutscenes were drawn a third too tall and cut off at the top and bottom of the shot. They now show the same shot as
  16:9, between the console's black bars.
- Widescreen 16:9 cutscenes blurred the background, and often the characters, far more than the game does; seen when Alicia
  stops by the water in Solde (#29).

## [0.1.13] - 2026-12-24

### Fixed
- Music that keeps playing from one area to the next skipped ahead during the change (#26). The game waits two or three
  screen refreshes in some frames there; the port waited one and cut the rest of their sound. Such a frame now lasts as
  long as on the console and keeps its sound. An area change takes up to 0.1 s longer for it.
- Game Rate 120: less sound is lost when the PC cannot hold 120 updates a second.
- With the "No other shadows" cheat on, the game stopped in the chapter 1 cave scene about the einherjar ("unqualified
  native collision leaf input", #29).
- Characters who stand off camera in a cutscene no longer fall through the floor. In the tavern where you meet Rufus, one
  came back down from the ceiling (#29). Running cutscenes at 60 pictures a second had also cleared the game's own mark
  that a cutscene is running; the mark now stays, and the cutscenes still run at 60.

## [0.1.12] - 2026-12-23

### Fixed
- Game Rate 120: after one late frame, such as a load, the game could stay at 45 pictures a second until the next map,
  and the music stretched and skipped (#26). The game's own frame skip made the port drop to 60 updates and back in every
  picture, which made it skip again.

### Changed
- Preparing the game from the disc is much faster: about 12 minutes on an 8-core PC, where it took 45 or more. Reading the
  disc, converting its models and textures and compiling the game all do less work, and share it between processor
  cores. The converted files are the same as before.

## [0.1.11] - 2026-12-23

### Fixed
- The end of a battle had no black wipe from right to left: the scene cut to a white picture instead (#27). The wipe was
  drawn behind the scene. The screen now also stays black until the field's own wipe, as on the console, which turns its
  video output off there.
- The sound skipped and stuttered for a second or two around long frames, such as a map load (#26). After each one the
  sound recovered only in part, so the next one ran it dry, and what it did recover came in one jump, which the music
  could not follow. It now recovers fully, a little each frame (BozoEngine 0.7.98).

## [0.1.10] - 2026-12-22

### Fixed
- Frame rates above 60: trees and other scenery flickered out of step while the camera turned (#24). When the camera
  turned quickly, the pictures between two game frames took pieces of the scenery for things that had jumped elsewhere,
  and drew them ahead of the rest.
- Widescreen, battles: the marker over the enemy jumped outwards near the sides of the screen (#24). It was taken for a
  part of the display that belongs at the side. It now stays over the enemy, as do the arrow at the leader's feet and the
  damage numbers, and all three are also drawn in the wider part of the picture, where the game hid them.

## [0.1.9] - 2026-12-22

### Fixed
- A stop when a map loads while the screen is still fading out (seen on map 320). The game changes its picture size
  during the fade, and the port only knew fades that keep one size.
- Frame rates above 60: characters juddered against the scenery when they or the camera moved (#24). The pictures drawn
  between two game frames moved the camera but kept each character's last pose; the pose is now drawn in between too.
  When a part of an object left the view, its other parts could also be drawn between the wrong positions.
- The game closing after a "Yes" to "Enable progressive scan?" (Triangle + Cross held at start-up, #25). It plays on, with
  the same picture as the normal mode, which already shows whole frames.
- Widescreen drew everything in 3D a third too tall: characters too thin, spheres as eggs, an oval emblem on the title
  (#25). The game has a second camera shape for its own 16:9 mode, made to be stretched by a television, and Widescreen
  used it without the stretch. It now has the 4:3 proportions, with the same height of view and more at the sides.
  Changing Screen Size during a game also changes the shape at once, instead of at the next map.
  Name plates and markers made narrower for that mode are at their full width too.
- Widescreen's world map wrote the names of places near a side away from them, at the edge of the picture.

### Changed
- The build takes 6.5 GB less (#25): about 14 GB when it is done, the disc image included. It no longer copies the
  disc's two data files out of the image, nor keeps the models twice. The next build over an older one frees them too.

## [0.1.8] - 2026-12-22

### Fixed
- Stops in the Serdberg ruins when a breakable floor block drops (#20). The port's contact code did not know two of the
  game's paths to it, and refused the numbers they carried.
- Stops on very small numbers (denormals), which the PS2 reads as zero: in particles, model rotations (the reported crash
  on Soul Crush, #23), distances and other native code. All of it reads them as zero now, as the PS2 does. A distance
  to a point very far away no longer stops the game either.
- Battles at 1 to 3 frames a second early in the story with a party member at level 17 or more (#22). It is a stall the
  game itself runs on purpose, taking such a level for a cheat; extra fights reach it honestly. It no longer runs.
- A stop on map 45, at an object's shadow ("unported native destination alpha test"). It draws as on the PS2 now.

## [0.1.7] - 2026-12-17

### Added
- Party copies (F2 > Cheats > Party copies, and Copy Leader / Remove Copies in the camp menu's Cheats entry): the same
  character more than once in the battle party, four Alicias for example. A copy is a whole copy of the member's roster
  record, so it keeps its own HP, EXP, level, equipment and status from then on; what the game looks up by character
  (model, portrait, voice) is the same for all copies. F2 places the copy in a party slot or among the reserves; the
  camp row puts a copy of the leader among the reserves, for Party > Configure. The game stops a battle that holds one
  character twice (an endless loop at its start) and its party banter looked for two speakers it could not find: both
  are native now and only act when the party holds a copy. A save made with copies loads with them. A copy starts with
  the equipment of the member copied, so unequipping copies can give extra items. Remove Copies takes every copy out of
  the roster (refused in battle).
- Fan translations made from your USA disc (#6): give the translated image (.iso) to Languages > Add a disc image in
  VP2S Launcher. It is read once (a few minutes) and its language joins the text choices (Brazilian Portuguese tested,
  made with the community's translation tools from the USA disc). Story, menus, place names, chapter files and battles
  (enemy names, labels, the target label with its own letters) use the translation; the game's
  code stays the port's own. Start a new game or load a save after choosing it: a save state made in another
  language keeps that language's battle text.

### Changed
- The crash log says more when the game jumps to code the build does not have (a module whose header in memory differs
  from the disc's): which module covers that address and how its header differs. Two players reported such a crash at
  their first battle; this log tells us why.
- Linux: when the build tools are all missing, the build says where it looked for them and why.

## [0.1.6] - 2026-12-15

### Added
- Stick Dead Zone (F2 > Game, saved in display.ini as stick_dead_zone): how far a stick moves before it counts, for
  both sticks (#18). The game ignores the first quarter of each stick's travel, as on the PS2 (its own code, made for
  a PS2 pad's drift), and the window a further 10%; that is the lag felt turning the battle camera. 15%, 10%, 5% and
  Off now set both: a small push moves the camera at once, and a stick pushed all the way gives what it gave.
- Frame rates above 60: Settings > Graphics > Frame Rate offers 60, Monitor, 120, 144, 240 and Unlimited (F2 > Video
  too). 120, 144, 240 and Unlimited run without vsync, so they are not tied to the monitor's refresh. The game still
  runs its own 60 steps a second (its speed, timers and sound unchanged); the pictures between them are drawn with
  every 3D model between its place in the two game frames, so the camera and characters move smoothly. Unlimited
  reached 180 to 270 pictures a second here (RTX 5070 Ti, 1920x1080, 4x anti-aliasing) in the town, the field and a
  battle. Before, the extra pictures repeated the last game frame: the models carried nothing to match them by.
- Game Rate 120 (F2 > Game): the game itself runs 120 steps a second while you walk on the field and in towns, each
  step moving the world half as far, so walking, text and fades keep the speed they have at 60. Battles, menus,
  cutscenes, scripted scenes and map changes stay at 60: the game counts their actions, waits, cursor and screen
  effects in steps, so they would run twice as fast. Sound and music keep real time. Set Frame Rate to 120 or more to
  see every step.

### Fixed
- The game stopped with "native settings page over the panel's 13 choices" as soon as the cursor reached Video in the
  game's Settings menu, on monitors offering six or more sizes of the picture's shape (#16, #17). The Resolution row
  now lists five: the size in use and the largest others. A frame rate set in video.ini that the Graphics page does
  not list takes the place of the nearest listed one instead of adding a 14th choice.
- With text or voices from another disc (Settings > Language), the game stopped for 2 to 4 seconds at the first map
  after loading a saved state: the other disc's text and voice banks were laid in then, on the game's thread. They
  are now prepared in the background from the start.
- Battles with French text (Settings > Language):
  - A row of digits ("0123456789-0123456789-...") hung over the target cursor. The cursor's label is spelled with
    an italic alphabet the French text keeps under other numbers, so the game found nothing and drew its fallback.
    The label now reads "Target" in its own letters (the word is spelled by the game's USA code).
  - The red "ACHARNEMENT" (Guard Break) text was cut off and doubled, "Assaut éclair !" showed as "Direct Assault!",
    and "TARGET", "Enemy Advantage", "Leader Defeated!" stayed in English. The French sprite tables now come with the
    French pictures, and the French page of labels replaces the English one. French text in battles uses the French
    font.
- Loading a saved state (F7) made with French text failed with "native texture ... requires offline conversion/load
  provenance" and left the game as it was. A picture only the French disc has was asked for before the state's
  French pictures were read; it is now filled in once they are.

### Changed
- Building the game from the launcher is faster: the texture and mesh conversions took 13 to 24 minutes here and
  now take 2 to 7 (meshes run on every core and reuse the models repeated across files; textures read their texels
  through one table instead of texel by texel), the battle archives are unpacked on every core (274 s to 56 s), and
  the game's code is compiled from 812 files instead of 1803 (a third less compiler time: small modules were split in
  four). The built game is the same. The build log gives each command's time.
- The disc's extracted files (30,577 of them, 3.5 GB) are kept in one file, build/extract/assets.vas, instead of
  loose files: Windows' real-time protection scanned each new file when it was written and again on its first read
  (139 s and 91 s here, against 3 s and 1.4 s for one file), so reading the disc and converting its files take about
  half the time. A build from an older release drops its loose files and writes the store once.

## [0.1.5] - 2026-12-14

### Fixed
- The game stopped on a black screen at start in 0.1.4: the Xbox button icons' check of player 1's controller took
  the controls' lock twice on the same thread, so the game's first frame never ended and the window waited on it.
  Only a visible window runs that check, which is why the tests (a hidden window) did not see it.

## [0.1.4] - 2026-12-14

### Added
- More cheats, from Trulio's PCSX2 codes ([#6](https://github.com/TheBozos/VP2S_Recomp/issues/6)), in F2 > Cheats and in the
  camp menu's Cheats list (which now scrolls): infinite AP and attacks, attacks and spells cost 1 AP, Heavenly
  Punishment costs 15 AP, dashing costs no AP, battle menu always available, auto attack, 40000 crystals per battle,
  late-game characters allowed early, no encounters, no photon limit, 36 characters, everyone equips everything, the
  same attack set more than once, 36 skill points, no limit on sealstone withdrawals, restoring a sealstone restores
  them all, the story keeps characters in the party, hold Circle to float, Trulio's legendary weapon changes; and
  graphics switches: Alicia's shadow, other shadows, the bright sky and blur, the sun, the screen overlay, the Lost
  Forest's purple filter and foliage shadows. The game's code is never changed in memory, so its anti-cheat checks
  need no code to turn them off.
- Stretched 16:9 ([#12](https://github.com/TheBozos/VP2S_Recomp/issues/12),
  [#13](https://github.com/TheBozos/VP2S_Recomp/issues/13)): a third Screen Size choice in the game's Settings > Video
  shows 16:9 as the PS2 does on a TV or in PCSX2: the game's own zoomed-out 4:3 picture stretched to the width, so
  everything is a third wider. Widescreen stays the default: it shows more at the sides and keeps the true proportions
  (a 16:9 picture that looked squeezed next to PCSX2's is that difference). Kept in display.ini in the user folder.
- Xbox button icons: with an Xbox controller the game shows A / B / X / Y in place of cross / circle / square /
  triangle, in the Xbox colours, and LB / RB / LT / RT and BACK in place of L1 / R1 / L2 / R2 and SELECT: the help
  lines and the Controls page, the camp menu's party cards, the battle HUD and Soul Crush. Settings > Graphics >
  Button Icons: Auto (as the controller in use), PlayStation or Xbox; kept in display.ini. L3 / R3 show as LS / RS.

### Fixed
- Two controllers: with a second controller plugged in (an Xbox pad as player 2 in report 205271) the game stopped at
  start with "native controller delivery yielded". The second port's input was sent while the first port's send was
  still finishing; it now waits for it.
- HDR desktops: full screen and borderless showed the picture wrong (only a window looked right). On Windows the
  game now presents through a DXGI swap chain, as Direct3D games do, so Windows shows the picture correctly in every
  mode (and Auto HDR / RTX HDR can apply); OpenGL's own swap stays as the fallback, and with ReShade (engine 0.7.63).
- Full screen at a size the monitor does not list (one saved from a resized window, 3840x1984 on a 4K screen) took a
  wider mode, 4096x2160, cropping the picture; now the monitor's own mode holding that size, at the desktop's refresh
  (engine 0.7.62).
- Stutter at high render scales, worst with anti-aliasing: the town took 47 ms of GPU time a frame at render scale 3
  with 8x anti-aliasing (12 to 25 pictures a second on a Radeon RX 6600 XT), now 7 ms. A copy of the picture was
  remade at full size twice a frame, and every shadow copied the whole picture to test it (engine 0.7.61).
- Green wedges at the sides of the title screen in 16:9 with a European disc's text
  ([#13](https://github.com/TheBozos/VP2S_Recomp/issues/13)): that disc's title screen was not stretched to the width.
- Starting with Widescreen off (4:3) no longer stops the game at the "CHAPTER ONE" scene
  ([#13](https://github.com/TheBozos/VP2S_Recomp/issues/13)): the black bars the game draws over its own 4:3 picture
  are drawn natively.
- Music and sound effects sound as on the console: voices are resampled with the SPU2's own Gaussian filter, as on
  PCSX2. The smoother curve used until now let high-pitched instruments alias, heard as distorted, off-pitch notes
  ([#11](https://github.com/TheBozos/VP2S_Recomp/issues/11)).
- A line through the combo gauge in battle, plain at higher render scales
  ([#11](https://github.com/TheBozos/VP2S_Recomp/issues/11)): two of its slices put their shared edge one pixel apart;
  a chain of slices that shares an edge is now drawn with one position for it.
- Preparing the game: finding the battle modules read all 3.5 GB of extracted files, with no output, which can look
  stuck on a slow disk; it now reads each file's header first and reports its progress (43 s to 1.5 s here, the same
  modules).
- The game's anti-cheat no longer marks saves ([#10](https://github.com/TheBozos/VP2S_Recomp/issues/10)): its code
  checks never set the cheat flag (a bit in the saved game data, which players report leads to a crash in chapter 5), and the flag is
  cleared where the game reads it, so a save marked on a PS2 or in PCSX2 is clean once it is saved again here.
- The game crashed at start on processors without AVX2 (Intel Ivy Bridge and older, such as Xeon E5 v2): its math and
  music code is now built for SSE4.1, with the same results.

### Changed
- BozoEngine 0.7.63 (from 0.7.44): the settings window (F2) is made for a controller (the port's Cheats and Languages
  tabs use its rows), and the presenter, full-screen and stutter fixes above.

## [0.1.3] - 2026-12-12

### Added
- Cheats (#9): **100% drop rate** (every enemy drop roll and the battle's bonus item succeed) and **90 of every item
  you own** (key items left alone; items that stack to 1 stay at 1). In F2 > Cheats and in the camp menu's Cheats list.

## [0.1.2] - 2026-12-12

### Fixed
- The game stopped on Equip > an item's list > Triangle ("Check unlearned skills") once a skill had learning
  progress ("unported native UI text class 168910"): the skill's progress gauge is drawn natively now.

## [0.1.1] - 2026-12-12

### Added
- **Linux**: `VP2S_Recomp-<version>-linux.tar.gz` with the same launcher built for Linux (`vp2s-launcher`), the code
  and the SDL3 / Dear ImGui sources. The game is built with your system's GCC, CMake, Ninja, Python and FFmpeg;
  "Prepare the game" names the packages to install when one is missing (Debian/Ubuntu, Fedora, Arch, openSUSE).
  Saves and settings are in `~/.local/share/vp2s-bozoengine`. RecompLauncher installs the Linux download too.
  Checked under WSL2 (Ubuntu 26.04, GCC 15): the same game memory as Windows over the bench scenes, 60 frames a
  second. Not yet on Linux: a crash report when the game crashes (the launcher shows the exit code and the log).

### Fixed
- The build failed at about 65 % ("preparing" stops at the same spot) when the install folder's path had a space,
  such as `F:\decomps and recomps\vp2s-recomp` ([#7](https://github.com/TheBozos/VP2S_Recomp/issues/7)): the kit's
  resource compiler cannot run from such a path. The build now goes through plain-named links, as it already did for
  folders with accented letters. A build that failed this way starts over once.
- When a build step fails, its error names the tool that failed (it said "-X failed").

## [0.1.0] - 2026-12-11

The first release: Valkyrie Profile 2: Silmeria (USA, SLUS-21452) as a native PC game, built on your PC from your own
disc image. Nothing of the game is in the download; the build reads everything it needs from your disc, the module
decryption key included.

### The game
- The whole story plays natively, from the opening to the epilogue: every field map, every battle, every event.
- No PS2 hardware emulation: the game's own code is recompiled to C++ (BozoEngine), and everything it draws, plays
  and loads goes through native PC paths (renderer, audio mixer, movie decoder, disc reads).
- Holds 60 frames a second, with optional frame interpolation above 60 (frame rate: monitor's refresh, 120, 144).
- Widescreen 16:9 with the interface anchored to the sides, render scale up to 4x, MSAA, texture smoothing.
- Controllers and keyboard, memory cards (two slots), save states, fast forward.
- Japanese voices and European text from your other discs: the launcher's Languages tab asks for each disc's image
  (.iso) when you pick its language (or put the images in the game folder, or in `discs\` in the saves folder).
- F2 opens the settings: controls, video, languages and cheats (HP, money, items, EXP, Einherjar, Soul Crush gauge).

### Building it
- **VP2S Launcher.exe**, The Bozos' launcher (the one our other ports ship): checks your disc image, builds the game
  with progress and time left, plays it, sets the window, adds your other discs' text and voices (Languages tab),
  and finds and installs updates. English and French.
- `tools/vp2s_build.py` builds the game from the disc image with the bundled kit (GCC, CMake, Ninja, FFmpeg, Python),
  offline, resumable; the launcher runs it, RecompLauncher runs it through `recomplauncher.json`, and `Build VP2S.cmd`
  runs it without a launcher.
- The function maps the recompiler needs are in the repository (`recomp/maps`), so no Ghidra or other analysis tool is
  needed on the player's PC; the battle core modules (27 and 28) are now read from the disc too.

[Unreleased]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.26...HEAD
[0.1.26]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.25...v0.1.26
[0.1.25]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.24...v0.1.25
[0.1.24]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.23...v0.1.24
[0.1.23]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.22...v0.1.23
[0.1.22]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.21...v0.1.22
[0.1.21]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.20...v0.1.21
[0.1.20]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.19...v0.1.20
[0.1.19]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.18...v0.1.19
[0.1.18]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.17...v0.1.18
[0.1.17]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.16...v0.1.17
[0.1.16]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.15...v0.1.16
[0.1.15]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.14...v0.1.15
[0.1.14]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.13...v0.1.14
[0.1.13]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.12...v0.1.13
[0.1.12]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.11...v0.1.12
[0.1.11]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.10...v0.1.11
[0.1.10]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.9...v0.1.10
[0.1.9]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.8...v0.1.9
[0.1.8]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.7...v0.1.8
[0.1.7]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.6...v0.1.7
[0.1.6]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.5...v0.1.6
[0.1.5]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.4...v0.1.5
[0.1.4]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.3...v0.1.4
[0.1.3]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.2...v0.1.3
[0.1.2]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/TheBozos/VP2S_Recomp/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/TheBozos/VP2S_Recomp/releases/tag/v0.1.0
