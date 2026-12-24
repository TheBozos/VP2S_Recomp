#!/usr/bin/env python3
"""Packs a directory of converted assets into ONE file, <directory>.pack (bozo/native_asset_pack.h reads it).

Windows' real-time protection scans every file on its first open (6-15 ms each). The port read each mesh, texture and
particle material as its own file, on the game thread, the first time a map used it: a map change then stalled for a
second or more. The pack is opened once, at start.

Format (little endian): "VPAK", u32 version 1, u32 count; per entry u32 name length, the name (UTF-8), u64 offset,
u64 size; then the files' bytes. The tools that write these directories call pack() when they finish, so the pack
never lags its directory; run this by hand after changing a directory any other way.

  tools/vp2_asset_pack.py build_usa/bozo/meshes build_usa/vp2_textures build_usa/bozo/particle_materials
"""
import argparse
import os
import struct
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path


def packed_names(path):
    """The entry names and sizes of an existing pack, or None if it is not a version 1 pack."""
    try:
        with path.open('rb') as f:
            magic, version, count = struct.unpack('<4sII', f.read(12))
            if magic != b'VPAK' or version != 1:
                return None
            entries = {}
            for _ in range(count):
                (length,) = struct.unpack('<I', f.read(4))
                name = f.read(length).decode('utf-8')
                _, size = struct.unpack('<QQ', f.read(16))
                entries[name] = size
            return entries
    except (OSError, struct.error, UnicodeDecodeError):
        return None


def pack(directory):
    directory = Path(directory)
    # os.scandir: the listing's own sizes and times (Path.stat opens every file on Windows).
    files = sorted((e for e in os.scandir(directory) if e.is_file()), key=lambda e: e.name)
    names = [e.name for e in files]
    stats = [e.stat() for e in files]
    encoded = [n.encode('utf-8') for n in names]
    for n in encoded:
        if not 0 < len(n) <= 255:
            raise SystemExit(f'{directory}: name length outside 1..255: {n!r}')
    sizes = [s.st_size for s in stats]
    index = 12 + sum(4 + len(n) + 16 for n in encoded)
    out = directory.with_name(directory.name + '.pack')
    # Up to date: the same names and sizes, and no file written since the pack.
    if out.is_file() and packed_names(out) == dict(zip(names, sizes)) and \
            max((s.st_mtime_ns for s in stats), default=0) <= out.stat().st_mtime_ns:
        return out, len(names), out.stat().st_size
    part = out.with_name(out.name + '.part')
    with part.open('wb') as f:
        f.write(b'VPAK' + struct.pack('<II', 1, len(names)))
        at = index
        for n, size in zip(encoded, sizes):
            f.write(struct.pack('<I', len(n)) + n + struct.pack('<QQ', at, size))
            at += size
        # A first open of each file waits on the real-time protection's scan: 16 at a time (in groups: bounded memory).
        with ThreadPoolExecutor(16) as readers:
            for i in range(0, len(names), 128):
                group = names[i:i + 128]
                for name, size, data in zip(group, sizes[i:], readers.map(lambda n: (directory/n).read_bytes(), group)):
                    if len(data) != size:
                        raise SystemExit(f'{directory/name} changed while packing')
                    f.write(data)
    os.replace(part, out)
    return out, len(names), at


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('directories', nargs='+', type=Path)
    for directory in ap.parse_args().directories:
        if not directory.is_dir():
            raise SystemExit(f'not a directory: {directory}')
        out, count, size = pack(directory)
        print(f'{out}: {count} files, {size / 2**20:.0f} MB')


if __name__ == '__main__':
    sys.exit(main())
