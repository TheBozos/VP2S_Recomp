# HD textures

The window can draw the game's textures from a folder of larger copies: the engine's texture replacements
(`texture_pack` in the video settings). VP2S makes such a folder from a PCSX2 texture-replacement pack made for the
USA disc (SLUS-21452), for example the fan "Valkyrie Profile 2 4K Remastered" pack. The pack is your own download;
nothing of it belongs in this repository.

## In the launcher

VP2S Launcher's HD textures tab does it for a player: it runs the game's own program on the .zip,

```
vp2s-bozo --convert-textures <pack>.zip --textures-out <user folder>/texture_pack [--texture-jobs N]
vp2s-bozo --remove-textures <user folder>/texture_pack
```

(`bozo/native_texture_pack.cpp`: nothing to install; the same files as the tool below, about a minute on 4 threads for the
4K Remastered v2 pack: 3,794 written, 22 refused, 3.4 GB). The engine uses the user folder's `texture_pack` by itself when
`texture_pack` is not set in `video.ini`. `vp2s_texture_pack.txt` in it names the pack and the files written: a stopped
conversion goes on from there, another pack replaces them, and Remove takes only those (a player's own files stay).
DDS images in DXT5 or DXT1 are read. Test: `"VP2S Launcher.exe" --offscreen --selftest x --screens --texture-pack <zip>`.

## Making the folder with the Python tool

```
pip install xxhash
python tools/vp2_hd_textures.py "Valkyrie Profile 2 4K Remastered v2.zip" --out hd_textures
```

- The zip is read as it is (no extraction). Each pack image that matches one of the port's textures is checked
  (shrunk back to the texture's size, its colours must be close to the original's) and written as
  `<identity>.png`. Writing takes 20-30 minutes with 3 worker processes (`--jobs`).
- `hd_textures/` is ignored by git through `.git/info/exclude`; keep it out of commits.

## Using it

In `%APPDATA%\VP2S_BozoEngine\video.ini`:

```
texture_pack = D:/VP2S_Recomp/hd_textures
```

(`texture_pack = off` turns it off; `PS2X_TEXTURE_PACK=<folder>` sets it for one run.) Images are read by worker
threads when a texture is first drawn: until one is ready the texture is drawn as before, so nothing waits on the
game's thread.

## How a pack file is matched

PCSX2 names a replacement `<texture hash>-<palette hash>-<TEX0 bits>.dds`. The texture hash is XXH3-64 over the
texture's raw GS memory blocks (256 bytes each, in block rows); the palette hash is XXH3-64 of the 16 (4-bit, the
part CSA selects) or 256 (8-bit) palette entries. The tool lays each of the port's offline textures back into GS
blocks to compute it; 4-bit textures need the odd-column nibble swap of the GS layout. The engine names a
replacement by `textureIdentity` (XXH64 of the decoded picture), which the tool computes for each palette part.

Coverage with the 4K Remastered v2 pack: about 80% of the port's textures (3,761 of 4,672), 84% of those drawn in
the map-13 warp. Textures whose live palette changes (the hit flash crossfade) are drawn as before for that moment.

`PS2X_TEXTURE_DUMP=<folder>` writes the port's textures as `<identity>.png` (with `index.tsv` naming each texture and
palette part): the start of a pack of your own.
