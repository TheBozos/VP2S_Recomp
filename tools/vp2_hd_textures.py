#!/usr/bin/env python3
"""Turn a PCSX2 texture-replacement pack for VP2 Silmeria (USA, SLUS-21452) into the engine's replacement folder.

    python tools/vp2_hd_textures.py "<pack>.zip" [--out hd_textures] [--jobs 3]

The pack is the player's own download (for example the fan "Valkyrie Profile 2 4K Remastered" pack); nothing of it is
in this repository. Its files are read from the zip as they are (no extraction) and every one this port can use is
written as <identity>.png into the output folder (git-ignored: keep it out of commits). Point the window at it with
`texture_pack = <folder>` in the video settings, or PS2X_TEXTURE_PACK=<folder>.

How a pack file is found for one of our textures (build_usa/vp2_textures.pack + build_usa/bozo/textures.manifest):
- PCSX2 names a replacement <texture hash>-<palette hash>-<TEX0 bits>.dds (the palette hash only for indexed formats;
  hex without leading zeros). The texture hash is XXH3-64 (seed 0) over the texture's raw GS memory, 256-byte blocks
  in block rows (Y outer, X inner); our textures are laid back into GS blocks for it (CT32, T8 and T4; T4's odd columns
  also swap the nibble of each byte, columnTable4). The palette hash is XXH3-64 of the 16 (T4, the part CSA selects) or
  256 (T8) 32-bit entries: our .tex palette as it is stored.
- The engine names a replacement by textureIdentity: XXH64 of the picture's RGBA (R in the low byte, the GS's 0x80
  alpha) seeded with XXH64 of {width, height} (bozo/render/texture_replace.h). The picture is the one
  NativeTextureAsset::picture(csa) makes, so a T4 texture gets one file per palette part the pack has.
- Each image is checked: shrunk back to the texture's size its colours must be within a few levels of ours (a pack made
  for another disc or a wrong match is refused and counted). Its size must be 1, 2, 4 or 8 times ours each way.
- DXT5 (BC3) images are decoded here; alpha stays in the GS's scale (as the pack has it), clamped to 0x80.

Needs the `xxhash` module (pip install xxhash) for XXH3 and XXH64, numpy and Pillow.
"""
import argparse
import os
import re
import struct
import sys
import zipfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import pcsx2_gsrender as gs  # noqa: E402  (GS block tables)

MAX_COLOUR_DIFF = 24.0   # mean |difference| of a shrunk image against ours, 0..255 a channel


class Hashes:
    def __init__(self):
        try:
            import xxhash
        except ImportError:
            raise SystemExit('this tool needs the xxhash module: pip install xxhash')
        self.xxh3 = lambda b: xxhash.xxh3_64_intdigest(b)
        self.xxh64 = lambda b, seed=0: xxhash.xxh64_intdigest(b, seed)


def addr4(bw, x, y):
    """PSMT4 nibble address with the odd-column nibble swap (pcsx2_gsrender.addr4 leaves it out: it only shows when
    memory written in one format is read in another, which a texture hash does)."""
    x = np.asarray(x, np.int64); y = np.asarray(y, np.int64)
    page = (y >> 7) * max(bw >> 1, 1) + (x >> 7); blk = gs.B4[((y >> 4) & 7) * 4 + ((x >> 5) & 3)]
    col = (y >> 2) & 3; row = (y & 3) ^ ((col & 1) * 2)
    return page * 16384 + blk * 512 + col * 128 + (gs.C4[row, x & 31] ^ (col & 1))


def gs_blocks(fmt, w, h, texels):
    """The texture's GS memory, block by block in PCSX2's hashing order."""
    ys, xs = np.mgrid[0:h, 0:w]
    if fmt == 0x14:
        bw_, bh_, bw = 32, 16, max(w // 64, 2)
        a = addr4(bw, xs, ys).ravel(); v = (texels.reshape(h, w) & 15).ravel().astype(np.uint8)
        mem = np.zeros(int(a.max()) // 2 + 256, np.uint8)
        np.add.at(mem, a >> 1, (v << ((a & 1) * 4).astype(np.uint8)).astype(np.uint8))
        base = lambda x, y: int(addr4(bw, x, y)) >> 1
    elif fmt == 0x13:
        bw_, bh_, bw = 16, 16, max(w // 64, 2)
        a = gs.addr8(0, bw, xs, ys); mem = np.zeros(int(a.max()) + 256, np.uint8); mem[a] = texels.reshape(h, w)
        base = lambda x, y: int(gs.addr8(0, bw, x, y))
    else:
        bw_, bh_, bw = 8, 8, max(w // 64, 1)
        a = gs.addr32(0, bw, xs, ys); mem32 = np.zeros(int(a.max()) + 64, np.uint32)
        mem32[a] = np.frombuffer(texels.tobytes(), np.uint32).reshape(h, w); mem = mem32.view(np.uint8)
        base = lambda x, y: int(gs.addr32(0, bw, x, y)) * 4
    out = bytearray()
    for by in range(0, h, bh_):
        for bx in range(0, w, bw_):
            b = base(bx, by) & ~255
            out += mem[b:b + 256].tobytes()
    return bytes(out)


def bc3(data, w, h):
    """DXT5 blocks -> RGBA8 (h, w, 4)."""
    bw, bh = max(1, (w + 3) // 4), max(1, (h + 3) // 4)
    b = np.frombuffer(data[:bw * bh * 16], np.uint8).reshape(bh * bw, 16)
    a0 = b[:, 0].astype(np.int32); a1 = b[:, 1].astype(np.int32)
    abits = np.zeros(len(b), np.uint64)
    for k in range(6):
        abits |= b[:, 2 + k].astype(np.uint64) << np.uint64(8 * k)
    ai = ((abits[:, None] >> (np.arange(16, dtype=np.uint64) * np.uint64(3))) & np.uint64(7)).astype(np.int64)
    pal8 = np.stack([a0, a1] + [((7 - k) * a0 + k * a1) // 7 for k in range(1, 7)], 1)
    pal6 = np.stack([a0, a1] + [((5 - k) * a0 + k * a1) // 5 for k in range(1, 5)] + [np.zeros_like(a0), np.full_like(a0, 255)], 1)
    alpha = np.take_along_axis(np.where((a0 > a1)[:, None], pal8, pal6), ai, 1)
    c0 = b[:, 8].astype(np.int32) | b[:, 9].astype(np.int32) << 8
    c1 = b[:, 10].astype(np.int32) | b[:, 11].astype(np.int32) << 8

    def rgb(c):
        return np.stack([((c >> 11) & 31) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31], 1)
    r0, r1 = rgb(c0), rgb(c1)
    cp = np.stack([r0, r1, (2 * r0 + r1) // 3, (r0 + 2 * r1) // 3], 1)
    bits = b[:, 12].astype(np.uint32) | b[:, 13].astype(np.uint32) << 8 | b[:, 14].astype(np.uint32) << 16 | b[:, 15].astype(np.uint32) << 24
    ci = ((bits[:, None] >> (np.arange(16, dtype=np.uint32) * 2)) & 3).astype(np.int64)
    col = np.take_along_axis(cp, ci[:, :, None].repeat(3, 2), 1)
    px = np.concatenate([col, alpha[:, :, None]], 2).reshape(bh, bw, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(bh * 4, bw * 4, 4)
    return px[:h, :w].astype(np.uint8)


def dds_image(data):
    if data[:4] != b'DDS ':
        return None, 'not a DDS file'
    h, w = struct.unpack('<II', data[12:20]); fourcc = data[84:88]
    if fourcc != b'DXT5':
        return None, f'DDS {fourcc!r} (only DXT5 is read)'
    return bc3(data[128:], w, h), None


def read_textures():
    pack = ROOT / 'build_usa' / 'vp2_textures.pack'
    with open(pack, 'rb') as f:
        magic, version, count = struct.unpack('<4sII', f.read(12))
        if magic != b'VPAK':
            raise SystemExit(f'{pack}: not an asset pack')
        index = {}
        for _ in range(count):
            n, = struct.unpack('<I', f.read(4)); name = f.read(n).decode(); o, s = struct.unpack('<QQ', f.read(16))
            index[name] = (o, s)
    names = set()
    for line in open(ROOT / 'build_usa' / 'bozo' / 'textures.manifest', encoding='ascii'):
        parts = line.split()
        if len(parts) >= 3 and parts[2].startswith('c_'):
            names.add(parts[2])
    return pack, index, sorted(names)


def pack_index(zip_path):
    files = {}
    with zipfile.ZipFile(zip_path) as z:
        for i in z.infolist():
            m = re.search(r'replacements/([0-9a-f]+)-(?:([0-9a-f]+)-)?(?:r\d+x\d+-)?([0-9a-f]{8})\.dds$', i.filename, re.I)
            if m:
                files[(int(m.group(1), 16), int(m.group(2), 16) if m.group(2) else None)] = i.filename
    return files


_state = {}


def _init(zip_path, pack, out):
    _state['zip'] = zipfile.ZipFile(zip_path)
    _state['pack'] = open(pack, 'rb')
    _state['out'] = Path(out)
    _state['hash'] = Hashes()
    _state['files'] = pack_index(zip_path)


def convert(job):
    """One of our textures: every pack image that fits it -> <identity>.png. Returns (counts, notes)."""
    name, offset, size = job
    files = _state['files']
    H = _state['hash']; f = _state['pack']; f.seek(offset); raw = f.read(size)
    w, h, fmt = struct.unpack('<III', raw[:12])
    counts = {}; notes = []

    def count(k):
        counts[k] = counts.get(k, 0) + 1
    if w & (w - 1) or h & (h - 1) or w < 8 or h < 8:
        count('size not a power of two'); return counts, notes
    n = w * h * (4 if fmt == 0 else 1)
    texels = np.frombuffer(raw[12:12 + n], np.uint8)
    palette = np.frombuffer(raw[12 + n:12 + n + 1024], np.uint32)
    texture_hash = H.xxh3(gs_blocks(fmt, w, h, texels))
    if fmt == 0x14:
        parts = [(csa, H.xxh3(palette[csa * 16:csa * 16 + 16].tobytes())) for csa in range(16)]
    elif fmt == 0x13:
        parts = [(0, H.xxh3(palette.tobytes()))]
    else:
        parts = [(0, None)]
    found = False
    for csa, palette_hash in parts:
        member = files.get((texture_hash, palette_hash))
        if not member:
            continue
        found = True
        if fmt == 0:
            picture = np.frombuffer(texels.tobytes(), np.uint32)
        else:
            picture = palette[csa * 16 + texels.astype(np.int64)] if fmt == 0x14 else palette[texels.astype(np.int64)]
        picture = picture.astype(np.uint32)
        identity = H.xxh64(picture.tobytes(), H.xxh64(struct.pack('<II', w, h)))
        path = _state['out'] / f'{identity:016x}.png'
        if path.exists():
            count('already written'); continue
        image, why = dds_image(_state['zip'].read(member))
        if image is None:
            count('refused: ' + why); continue
        H_, W_ = image.shape[:2]; factor = W_ // w
        if factor not in (1, 2, 4, 8) or W_ != w * factor or H_ != h * factor:
            count('refused: size'); notes.append(f'{name} part {csa}: {W_}x{H_} for {w}x{h}'); continue
        ours = picture.view(np.uint8).reshape(h, w, 4).astype(np.float64)
        small = image.reshape(h, factor, w, factor, 4).astype(np.float64).mean((1, 3))
        seen = ours[..., 3] > 0   # colours under zero alpha are not shown
        diff = float(np.abs(small[..., :3] - ours[..., :3])[seen].mean()) if seen.any() else 0.0
        if diff > MAX_COLOUR_DIFF:
            count('refused: colours differ'); notes.append(f'{name} part {csa}: colour difference {diff:.1f}'); continue
        image = image.copy(); np.minimum(image[..., 3], 0x80, out=image[..., 3])
        from PIL import Image
        tmp = path.with_suffix('.tmp')
        Image.fromarray(image, 'RGBA').save(tmp, format='PNG', compress_level=1)
        os.replace(tmp, path)
        count('written')
    if not found:
        count('no image in the pack')
    return counts, notes


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('zip', help='the PCSX2 texture pack, as downloaded (.zip)')
    ap.add_argument('--out', default=str(ROOT / 'hd_textures'), help='the replacement folder to write (default hd_textures)')
    ap.add_argument('--jobs', type=int, default=3, help='worker processes (default 3: leave cores free)')
    a = ap.parse_args()
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    files = pack_index(a.zip)
    pack, index, names = read_textures()
    print(f'pack: {len(files)} images; our textures: {len(names)}', flush=True)
    jobs = [(n, *index[n]) for n in names if n in index]
    totals = {}; notes = []
    with ProcessPoolExecutor(a.jobs, initializer=_init, initargs=(a.zip, str(pack), str(out))) as pool:
        for k, (counts, more) in enumerate(pool.map(convert, jobs, chunksize=8)):
            for key, v in counts.items():
                totals[key] = totals.get(key, 0) + v
            notes += more
            if (k + 1) % 250 == 0:
                print(f'{k + 1}/{len(jobs)} textures: {totals}', flush=True)
    print('done:', totals)
    for line in notes[:40]:
        print('  ' + line)
    if len(notes) > 40:
        print(f'  ... {len(notes) - 40} more')


if __name__ == '__main__':
    main()
