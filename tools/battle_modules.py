#!/usr/bin/env python3
"""Every overlay module inside VP2's encrypted packs, written as build_usa/captured_modules/<load:08x>_<id:03d>.bin.

The battle / map overlays (slots 0x514080..0x547700, the AUDIT's "mode B") live in the 'p@Ck' packs that
tools/vp2_archives.py unpacks into build_usa/extract/assets. The game loads them on demand (an einherjar's skills, an
enemy, a stage), so capturing them from memory one crash at a time missed most of them (user crash 2026-12-03: the
tutorial battle after an einherjar joined). Each part whose first words are a module header (0, id, load, text size,
data, bss, ctor range) becomes a captured module, cut at its ctor end like a memory capture; the memory captures made so
far match these bytes word for word. Modules the extractor already finds on the disc (modules.json) are skipped.
Game data: build tree only, never committed.

  tools/battle_modules.py [--build build_usa]
"""
import argparse
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SLOTS = (0x514000, 0x550000)


def module_parts(assets: Path):
    """(id, load, image) for each module-shaped part, one per id."""
    found = {}
    for dirpath, _, files in os.walk(assets):
        for name in sorted(files):
            with open(os.path.join(dirpath, name), 'rb') as f:
                data = f.read()
            if len(data) < 32:
                continue
            zero, ident, load, text, _, _, ctor_lo, ctor_hi = struct.unpack_from('<8I', data)
            if zero or not SLOTS[0] <= load < SLOTS[1] or load & 0x7F or not 0 < ident < 1000:
                continue
            if text < 0x80 or not load < ctor_hi <= load + len(data) or ctor_lo > ctor_hi:
                continue
            image = data[:ctor_hi - load]
            old = found.get(ident)
            if old and old[2] != image:
                raise SystemExit(f'module {ident}: two different images ({old[1]:x}, {load:x})')
            found[ident] = (ident, load, image)
    return [found[i] for i in sorted(found)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', type=Path, default=ROOT / 'build_usa')
    a = ap.parse_args()
    assets = a.build / 'extract' / 'assets'
    out = a.build / 'captured_modules'
    known = {m['id'] for m in json.loads((a.build / 'extract' / 'modules.json').read_text())}
    out.mkdir(exist_ok=True)
    have = {int(p.stem.split('_')[1]) for p in out.glob('*.bin')}
    added = 0
    for ident, load, image in module_parts(assets):
        if ident in known or ident in have:
            continue
        (out / f'{load:08x}_{ident:03d}.bin').write_bytes(image)
        added += 1
    print(f'modules added: {added}, captured now: {len(list(out.glob("*.bin")))}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
