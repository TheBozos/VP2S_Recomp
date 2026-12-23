#!/usr/bin/env python3
"""VP2's meshes converted offline to a native format, for the native renderer to load by where the game loaded them.

VP2 keeps its geometry only as prebuilt VIF packets inside its model files ('FPS\\0' chunks: first mesh at model + 0x60,
each mesh one packet whose size is the s16 at +4; docs/vp2_models.md): the unpack codes put a header, the strip
lengths and the vertices (4 qwords each: normal, UV, colour, position) into VU memory, and a material block (rows
7..21) when the mesh carries one. Those packets are read here, once, from the user's own disc (tools/extract.py
--assets); while the game runs nothing reads them: the renderer takes the files this writes (rule decision
2026-10-31, as for the textures). The set-up routines that only change the format (6, 8: fixed point to float) are
applied here; the others (skinning 2 / 4, sphere map 20, fade 44, UV scroll 48) depend on the frame and are kept with their data;
12, 14, 18, 28, 32 and 46 do nothing (their table entries only return).

  tools/vp2_meshes.py [--assets build/extract/assets] [--out build/vp2_meshes]

Output (game data: build tree only, never committed): <out>/<asset part>.msh (the asset file's name without its
extension), a list of meshes:
  u32 magic 'VPM5', u32 mesh count, then per mesh:
    u32 offset of the mesh in the asset file, u32 vertex count, u32 strip count, u32 flags (header 2.x),
    i32 group mask (header 6.y), i32 routines[4], i32 routine data offsets[4] (rows from the mesh's top),
    f32 bounding centre[3], u32 has material, u32 header rows 8..12[20] (8.y the lighting mode),
    material (16 u32 words when it has one: ALPHA lo/hi, TEX0 lo/hi, strip tag PRIM, cull flag, texture index, then
      the raw rows' x lanes 7..15 for what is not decoded yet),
    u16 strip lengths[strip count] (padded to 4 bytes),
    vertices: f32 position[4] (w: the bone's VU address for routine 2), f32 normal[3], f32 uv[2], u8 rgba[4],
    for routine 4: per vertex i32 bone a, f32 weight a, i32 bone b, f32 weight b.
    for routine 48 (texture scrolling): i32 the offset's row index (the UV offset is .zw of object row 38 + index).
    for routine 50 (table B: a second pass with scrolled UVs): i32 its offset row index (data .x, as 48's).
    for routines 12 and 14 (table B: shell redraws), each present: its data rows 0 and 1 as written (8 u32: push .x,
      count .y, jitter scale .z, seed .w; the colour step).
    for routine 18 (table B: a second pass with listed UVs): per vertex i32 u, v (its data rows' .xy, 12-bit fixed point).
    for routine 28 (table B: a second pass with routine 26's reflection map): its data row as 26's (f32 .x, i32 .y, f32 .w).
    for routine 26 (eye-position reflection map): its data row: f32 alpha base (.x), i32 alpha on (.y), f32 alpha
      scale (.w); the native renderer computes the UV (and the alpha when on) per frame from the eye.
    for routine 40 (screen-projected texture): f32 offset x, y, push along the normal (data row .xyz), f32 scale x, y
      (the next row's .xy); the native renderer projects each vertex through the guard matrix per frame.
    u32 source mesh byte size, then per vertex u32 normal offset, u32 position offset (relative to the source mesh;
      0xFFFFFFFF when xyz are not three consecutive raw 32-bit words). These locate the game's animated work copy
      directly; no VIF commands are read at runtime.
"""
import argparse
import hashlib
import os
import struct
import sys
from collections import Counter, defaultdict
from multiprocessing import Pool

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vp2_asset_store  # noqa: E402


NO_SOURCE = (0xFFFFFFFF,) * 4


class Vu:
    """The 1024 quadwords one mesh's unpack codes write (lanes as raw 32-bit words), TOPS = 0."""

    def __init__(self):
        # Rows a packet never writes read as zero (sources: none); only the written rows are made.
        self.mem = defaultdict(lambda: [0, 0, 0, 0])
        self.sources = defaultdict(lambda: NO_SOURCE)
        self.cl, self.wl = 1, 1
        self.mask = 0
        self.row = [0, 0, 0, 0]

    def i(self, qw, lane):
        v = self.mem[qw % 1024][lane] & 0xFFFFFFFF
        return v - (1 << 32) if v & 0x80000000 else v

    def f(self, qw, lane):
        return struct.unpack('<f', struct.pack('<I', self.mem[qw % 1024][lane] & 0xFFFFFFFF))[0]

    def setf(self, qw, lane, value):
        self.mem[qw % 1024][lane] = struct.unpack('<I', struct.pack('<f', value))[0]


def unpack(vu, data, at, end):
    """Runs a mesh packet's VIF codes into vu. False on a code this tool does not know."""
    p = at
    while p + 4 <= end:
        w, = struct.unpack_from('<I', data, p)
        cmd, num, imm = (w >> 24) & 0x7F, (w >> 16) & 0xFF, w & 0xFFFF
        p += 4
        if (cmd & 0x60) == 0x60:
            vn, vl = (cmd >> 2) & 3, cmd & 3
            n = num or 256
            unsigned = (imm >> 14) & 1
            masked = (cmd >> 4) & 1
            addr = imm & 0x3FF
            comps = vn + 1
            if vl == 3:  # V4-5
                nbytes = 2 * n
            else:
                nbytes = comps * (32 >> vl) // 8 * n
            # All the values at once (this loop is most of the converter's time), as words, sign extended.
            if vl == 3:
                words = [x for v in struct.unpack_from(f'<{n}H', data, p)
                         for x in ((v & 0x1F) << 3, ((v >> 5) & 0x1F) << 3, ((v >> 10) & 0x1F) << 3, ((v >> 15) & 1) << 7)]
                comps = 4
            else:
                words = struct.unpack_from(f'<{n * comps}' + ('IHB' if unsigned else 'Ihb')[vl], data, p)
                if vl and not unsigned:
                    words = [x & 0xFFFFFFFF for x in words]
            mem, src, cl, wl = vu.mem, vu.sources, vu.cl, vu.wl
            offset = p - at if vl == 0 else -1  # only whole words can be edited in place
            # Masked writes: per row of a write cycle, the lanes written and whether from the data or from STROW.
            lanes = [[(c, m) for c in range(4) for m in [(vu.mask >> (2 * c + 8 * r)) & 3] if m < 2]
                     for r in range(4)] if masked else None
            for k in range(n):
                qw = (addr + (k // wl) * cl + k % wl) % 1024
                j = k * comps
                if comps == 4:
                    row = [words[j], words[j + 1], words[j + 2], words[j + 3]]
                elif comps == 1:  # S: one value to every lane
                    row = [words[j]] * 4
                elif comps == 3:
                    row = [words[j], words[j + 1], words[j + 2], mem[qw][3]]
                else:
                    row = [words[j], words[j + 1], *mem[qw][2:]]
                if offset < 0:
                    source = NO_SOURCE if comps in (1, 4) else (*NO_SOURCE[:comps], *src[qw][comps:])
                else:
                    o = offset + 4 * j
                    source = (o,) * 4 if comps == 1 else (o, o + 4, o + 8, o + 12)
                    if comps in (2, 3):
                        source = (*source[:comps], *src[qw][comps:])
                if lanes:
                    kept, kept_source = list(mem[qw]), list(src[qw])
                    for c, m in lanes[min(k % wl, 3)]:
                        kept[c] = vu.row[c] if m else row[c]
                        kept_source[c] = 0xFFFFFFFF if m else source[c]
                    row, source = kept, kept_source
                mem[qw] = row
                src[qw] = source
            p += (nbytes + 3) // 4 * 4
            continue
        if cmd == 0x01:  # STCYCL
            vu.cl, vu.wl = imm & 0xFF, (imm >> 8) & 0xFF
            if vu.wl == 0:
                vu.wl = 1
        elif cmd == 0x20:  # STMASK
            vu.mask, = struct.unpack_from('<I', data, p)
            p += 4
        elif cmd == 0x30:  # STROW
            vu.row = list(struct.unpack_from('<4I', data, p))
            p += 16
        elif cmd == 0x31:  # STCOL
            p += 16
        elif cmd in (0x00, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x10, 0x11, 0x13):
            pass
        else:
            return False
    return True


def source_row(vu, row):
    """Offset of an editable float xyz, excluding packed, replicated and constant lanes."""
    x, y, z, _ = vu.sources[row % 1024]
    return x if x != 0xFFFFFFFF and y == x + 4 and z == x + 8 else 0xFFFFFFFF


def material(vu):
    """The material block (rows 7..21) the mesh carries: blend, texture template, strip PRIM, cull, texture index."""
    alpha = (vu.mem[8][0], vu.mem[8][1])
    tex0 = (vu.mem[9][0], vu.mem[9][1])
    prim = (vu.mem[13][1] >> 15) & 0x7FF  # the strip tag's PRIM (PRE set)
    cull = vu.mem[15][0]
    texture = vu.mem[15][2]
    rest = [vu.mem[r][0] for r in range(7, 16)]
    return [alpha[0], alpha[1], tex0[0], tex0[1], prim, cull, texture] + rest


def convert(data, at, size):
    vu = Vu()
    if not unpack(vu, data, at, at + size):
        return None, 'unknown VIF code'
    top = 0
    vertices = top + vu.i(top, 1)
    strips = vu.i(top, 2)
    lengths = top + vu.i(top, 3)
    count = vu.i(top + 2, 1)
    flags = vu.i(top + 2, 0)
    group = vu.i(top + 6, 1)
    if not (0 < count < 1024 and 0 < strips < 1024):
        return None, 'bad header'
    routines = [vu.i(top + 5, r) for r in range(4)]
    bases = [vu.i(top + 4, r) for r in range(4)]
    for r in routines:  # the format conversions
        if r == 8:
            for k in range(count):
                v = vertices + 4 * k
                for c in range(3):
                    vu.setf(v, c, vu.i(v, c) / 4096.0)
                    vu.setf(v + 3, c, vu.i(v + 3, c) / 16.0)
        elif r == 6:
            for k in range(count):
                v = vertices + 4 * k
                for c in range(3):
                    vu.setf(v, c, vu.i(v, c) / 4096.0)
        # 12..54 except 20, 26, 30, 36, 40, 44, 48: their set-up table entries only return (JR) in every build of the microcode.
        elif r not in (0, 12, 14, 16, 18, 22, 24, 28, 32, 34, 38, 42, 46, 50, 52, 54, 2, 4, 20, 26, 36, 40, 44, 48):
            return None, f'routine {r}'
    out = bytearray()
    has_material = 1 if flags & 1 else 0
    out += struct.pack('<IIIIi4i4i3fI', at, count, strips, flags & 0xFFFFFFFF, group, *routines, *bases,
                       vu.f(top + 1, 0), vu.f(top + 1, 1), vu.f(top + 1, 2), has_material)
    # Header rows 8..12 as written (8.y the lighting mode, 9.w the specular power, 12 the mode-3 weights).
    out += struct.pack('<20I', *[vu.mem[(top + r) % 1024][c] & 0xFFFFFFFF for r in range(8, 13) for c in range(4)])
    if has_material:
        out += struct.pack('<16I', *[x & 0xFFFFFFFF for x in material(vu)])
    lens = [vu.i(lengths + s, 0) & 0xFFFF for s in range(strips)]
    out += struct.pack(f'<{strips}H', *lens)
    if strips & 1:
        out += b'\0\0'
    mem = vu.mem
    pack_vertex = struct.Struct('<3If3I2f4B').pack
    for k in range(count):
        v = vertices + 4 * k
        nx, ny, nz, _ = mem[v % 1024]
        u, w, _, _ = mem[(v + 1) % 1024]
        r, g, b, a = mem[(v + 2) % 1024]
        x, y, z, bone = mem[(v + 3) % 1024]
        # Positions and normals are floats already: their words as they are. The rest are signed integers.
        out += pack_vertex(x, y, z, bone - ((bone & 0x80000000) << 1), nx, ny, nz,
                           (u - ((u & 0x80000000) << 1)) / 4096.0, (w - ((w & 0x80000000) << 1)) / 4096.0,
                           r if r < 256 else 0 if r & 0x80000000 else 255, g if g < 256 else 0 if g & 0x80000000 else 255,
                           b if b < 256 else 0 if b & 0x80000000 else 255, a if a < 256 else 0 if a & 0x80000000 else 255)
    if 4 in routines:
        base = top + bases[routines.index(4)]
        for k in range(count):
            e = base + k
            out += struct.pack('<ifif', vu.i(e, 0), vu.f(e, 1), vu.i(e, 2), vu.f(e, 3))
    if 26 in routines:
        base = top + bases[routines.index(26)]
        out += struct.pack('<fif', vu.f(base, 0), vu.i(base, 1), vu.f(base, 3))
    if 40 in routines:
        base = top + bases[routines.index(40)]
        out += struct.pack('<5f', vu.f(base, 0), vu.f(base, 1), vu.f(base, 2), vu.f(base + 1, 0), vu.f(base + 1, 1))
    if 48 in routines:
        out += struct.pack('<i', vu.i(top + bases[routines.index(48)], 0))
    if 50 in routines:
        out += struct.pack('<i', vu.i(top + bases[routines.index(50)], 0))
    for r in (12, 14):
        if r in routines:
            base = top + bases[routines.index(r)]
            out += struct.pack('<8I', *[vu.mem[(base + j) % 1024][c] & 0xFFFFFFFF for j in range(2) for c in range(4)])
    if 18 in routines:
        base = top + bases[routines.index(18)]
        for k in range(count):
            out += struct.pack('<ii', vu.i(base + k, 0), vu.i(base + k, 1))
    if 28 in routines:
        base = top + bases[routines.index(28)]
        out += struct.pack('<fif', vu.f(base, 0), vu.i(base, 1), vu.f(base, 3))
    out += struct.pack('<I', size)
    out += struct.pack(f'<{2 * count}I', *[source_row(vu, vertices + 4 * k + r) for k in range(count) for r in (0, 3)])
    return bytes(out), None


_store = None


def open_store(assets):
    global _store
    _store = vp2_asset_store.Assets(assets)


def find_meshes(data):
    """One asset's meshes: ([(offset, size)], how many of its models end in something else)."""
    meshes, others = [], 0
    found = data.find(b'FPS\x00')
    while found >= 0:
        model = found + 0x10
        if model + 0x60 > len(data):
            break
        n, = struct.unpack_from('<I', data, model + 0x34)
        at = model + 0x60
        for _ in range(min(n, 4096)):
            if at + 8 > len(data):
                break
            w0, = struct.unpack_from('<I', data, at)
            size, = struct.unpack_from('<h', data, at + 4)
            if (w0 >> 24) & 0x6F != 0x6D or size <= 0:
                others += 1
                break
            meshes.append((at, size))
            at += size
        found = data.find(b'FPS\x00', found + 4)
    return meshes, others


def convert_new(job):
    """The asset's meshes no earlier asset had: per (offset, size), the record without its offset word, and why not."""
    name, wanted = job
    if not wanted:
        return []
    data = _store.read(name)
    done = [convert(data, at, size) for at, size in wanted]
    return [(record[4:] if record is not None else None, why) for record, why in done]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap.add_argument('--assets', default=os.path.join(root, 'build', 'extract', 'assets'))
    ap.add_argument('--out', default=os.path.join(root, 'build', 'vp2_meshes'))
    ap.add_argument('--limit', type=int, default=0, help='stop after this many asset files (a quick check)')
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 1, help='processes (default: one per CPU)')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    # The files in the store's order (a later file of the same name replaces an earlier one), those with no model
    # skipped. Models are shared by many assets (the party is in every battle's): each different packet is converted
    # once, by the first asset that has it, and its record kept until the last one is written.
    open_store(a.assets)
    results = Counter()
    ids, uses, files, jobs = {}, [], [], []
    for name in _store.names():
        data = _store.read(name)
        if data.find(b'FPS\x00') < 0:
            continue
        found, others = find_meshes(data)
        if others:
            results['not a mesh'] += others
        meshes, wanted = [], []
        for at, size in found:
            key = hashlib.blake2b(data[at:at + size], digest_size=16).digest()
            i = ids.setdefault(key, len(uses))
            if i == len(uses):
                uses.append(0)
                wanted.append((at, size))
            uses[i] += 1
            meshes.append((at, i))
        files.append((name, meshes))
        jobs.append((name, wanted))
        if a.limit and len(files) >= a.limit:
            break
    ids.clear()
    records, made = {}, 0

    def write(name, meshes, new):
        nonlocal made
        for entry in new:
            records[made] = entry
            made += 1
        parts = []
        for at, i in meshes:
            record, why = records[i]
            uses[i] -= 1
            if not uses[i]:
                del records[i]
            if record is None:
                results[why] += 1
            else:
                parts += (struct.pack('<I', at), record)
        if parts:
            count = len(parts) // 2
            results['converted'] += count
            with open(os.path.join(a.out, os.path.splitext(name.rsplit('/', 1)[-1])[0] + '.msh'), 'wb') as f:
                f.write(struct.pack('<4sI', b'VPM5', count) + b''.join(parts))

    if a.jobs > 1 and len(files) > 1:
        with Pool(a.jobs, initializer=open_store, initargs=(a.assets,)) as pool:
            for (name, meshes), new in zip(files, pool.imap(convert_new, jobs, chunksize=4)):
                write(name, meshes, new)
    else:
        for (name, meshes), job in zip(files, jobs):
            write(name, meshes, convert_new(job))
    for k, v in results.most_common():
        print(f'{k}: {v}')


if __name__ == '__main__':
    sys.exit(main())
