#!/usr/bin/env python3
"""The exits of the map the game has loaded, from an EE RAM dump (VP2S_BOZO_END_RAM), as --warp arguments.

Every area script carries one event-script op 0x3a (map change) per exit (tools/vp2_warps.py); the scripts of the
current map sit in EE RAM while it runs. Taking an exit with the runner's debug teleport runs that same instruction
through the game's own handler, so a route can skip a map's platforming / puzzles but not its map change:

  VP2S_BOZO_END_RAM=ram.bin vp2s-bozo-headless --load-state S.state --frames <state frame + 10>
  tools/vp2_exits.py ram.bin
  vp2s-bozo-headless --load-state S.state --warp <a printed MAP,X,Y,Z,FACING,ENTRY> ...

Story events inside the skipped map do not run: a gate later on may need them (VP2S_BOZO_WARP_FLAGS).
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vp2_warps  # noqa: E402

# Below the game's image: the runner's own injected snippet (bozo/native_warp.cpp kSnippet), not a map script.
GAME_IMAGE = 0x100000
LAST_WARP = 0x58c60c  # the map the last op 0x3a went to (map, entry)


def exits(ram):
    seen = set()
    for at, map_, entry, x, y, z, facing in vp2_warps.instructions(ram):
        key = (map_, entry, x, y, z, facing)
        if at >= GAME_IMAGE and key not in seen:
            seen.add(key)
            yield at, key


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('ram', help='EE RAM dump (32 MB, VP2S_BOZO_END_RAM)')
    a = ap.parse_args()
    ram = open(a.ram, 'rb').read()
    if len(ram) != 0x2000000:
        raise SystemExit(f'{a.ram}: not a 32 MB EE RAM dump')
    map_, entry = struct.unpack_from('<2i', ram, LAST_WARP)
    print(f'last map change: map {map_} entry {entry}')
    rows = list(exits(ram))
    if not rows:
        print('no map-change instruction in RAM (event or battle running?)')
    for at, (m, e, x, y, z, f) in rows:
        print(f'exit at {at:07x} -> map {m}: --warp {m},{x},{y},{z},{f},{e}')


if __name__ == '__main__':
    main()
