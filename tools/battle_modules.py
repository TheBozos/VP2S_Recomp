#!/usr/bin/env python3
"""Every overlay module inside VP2's encrypted packs, written as build_usa/captured_modules/<load:08x>_<id:03d>.bin.

The battle / map overlays (slots 0x514080..0x547700, the AUDIT's "mode B") live in the 'p@Ck' packs that
tools/vp2_archives.py unpacks into build_usa/extract/assets. The game loads them on demand (an einherjar's skills, an
enemy, a stage), so capturing them from memory one crash at a time missed most of them (user crash 2026-12-03: the
tutorial battle after an einherjar joined). Each part whose first words are a module header (0, id, load, text size,
data, bss, ctor range) becomes a captured module, cut at the header's end (0x40 + text + data, where the game's own
copy ends; the ctor range can end before it: mod147). The old memory captures match these bytes word for word, 47 of
them were 0x40 bytes short (they saved text + data) and are replaced. Modules the extractor already finds on the disc
(modules.json) are skipped.

The battle core comes from the disc too, so a player's build needs no capture:
  mod028 (0x36d900) is an ordinary part of the archive (its slot is outside the overlays');
  mod027 (0x35ec80, in place of the field's mod003) is TOC file 1780: its first 0x2c0 halfwords are masked by
          s = s * 0x2844f + 0x7fff + 0xaa2 from 0x19347, h ^= (s >> 12) & 0xffff (mod003 3d95e8, before 100d20 loads
          it), the rest is an SLE chain like the disc's other modules.
Game data: build tree only, never committed.

  tools/battle_modules.py [--build build_usa] [--iso <disc image>]
"""
import argparse
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SLOTS = (0x514000, 0x550000)
BATTLE_CORE = 0x36d900                 # mod028's slot
MOD027_FILE = 1780


def module_parts(assets: Path):
    """(id, load, image) for each module-shaped part, one per id."""
    found = {}
    # Only a file whose first 32 bytes are a module header is read whole: reading all 30 000 parts (3.5 GB) took
    # minutes on a player's PC with no output (report 201578: "stuck at 3%").
    seen = 0
    for dirpath, _, files in os.walk(assets):
        for name in sorted(files):
            path = os.path.join(dirpath, name)
            seen += 1
            if seen % 5000 == 0:
                print(f'  {seen} parts looked at', flush=True)
            with open(path, 'rb') as f:
                head = f.read(32)
                if len(head) < 32:
                    continue
                zero, ident, load, text, _, _, ctor_lo, ctor_hi = struct.unpack_from('<8I', head)
                if zero or not (SLOTS[0] <= load < SLOTS[1] or load == BATTLE_CORE) or load & 0x7F or not 0 < ident < 1000:
                    continue
                data = head + f.read()
            if text < 0x80 or not load < ctor_hi <= load + len(data) or ctor_lo > ctor_hi:
                continue
            end = 0x40 + text + struct.unpack_from('<I', data, 16)[0]
            if end > len(data):
                continue
            image = data[:end]
            old = found.get(ident)
            if old and old[2] != image:
                raise SystemExit(f'module {ident}: two different images ({old[1]:x}, {load:x})')
            found[ident] = (ident, load, image)
    return [found[i] for i in sorted(found)]


def mod027(iso: Path):
    """Module 27 (the battle's core at 0x35ec80) from TOC file 1780: unmasked, then the SLE chain decompressed."""
    sys.path.insert(0, str(ROOT / 'tools'))
    import slz
    import vp2_archives
    if slz.SLE_KEY is None:
        raise SystemExit('no SLE key (VP2S_SLE_KEY or build/sle_key.txt)')
    with open(iso, 'rb') as disc:
        lba, sectors = vp2_archives.read_toc(disc)[MOD027_FILE]
        disc.seek(lba * vp2_archives.SECTOR)
        data = bytearray(disc.read(sectors * vp2_archives.SECTOR))
    s = 0x19347
    for i in range(0x2c0):
        s = (s * 0x2844f + 0x7fff + 0xaa2) & 0xFFFFFFFF
        struct.pack_into('<H', data, 2 * i, struct.unpack_from('<H', data, 2 * i)[0] ^ ((s >> 12) & 0xFFFF))
    image = b''.join(slz.decompress_chain(bytes(data), 0, slz.SLE_KEY))
    zero, ident, load, text, size = struct.unpack_from('<5I', image)
    if zero or ident != 27 or load != 0x35ec80 or 0x40 + text + size > len(image):
        raise SystemExit('file 1780 is not module 27')
    return ident, load, image[:0x40 + text + size]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--build', type=Path, default=ROOT / 'build_usa')
    ap.add_argument('--iso', type=Path, help='the disc image (module 27 is read from it; else it is left out)')
    a = ap.parse_args()
    assets = a.build / 'extract' / 'assets'
    out = a.build / 'captured_modules'
    known = {m['id'] for m in json.loads((a.build / 'extract' / 'modules.json').read_text())}
    out.mkdir(exist_ok=True)
    added = replaced = 0
    for ident, load, image in module_parts(assets) + ([mod027(a.iso)] if a.iso else []):
        if ident in known:
            continue
        path = out / f'{load:08x}_{ident:03d}.bin'
        if path.exists():
            if path.read_bytes() == image:
                continue
            replaced += 1
        else:
            added += 1
        path.write_bytes(image)
    print(f'modules added: {added}, replaced: {replaced}, captured now: {len(list(out.glob("*.bin")))}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
