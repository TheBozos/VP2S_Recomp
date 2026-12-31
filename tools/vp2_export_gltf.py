#!/usr/bin/env python3
"""VP2's models, skeletons and motions as glTF 2.0 (.glb), from the player's own extracted disc.

  tools/vp2_export_gltf.py --list                                  the packs that hold a skeleton with a mesh
  tools/vp2_export_gltf.py 10/01004ab0e0_000.pack [--out DIR]       one .glb for each model of the pack
  tools/vp2_export_gltf.py PACK --motions OTHER [OTHER...]          with the motions of other packs too (by bone name)

The launcher's Models tab, over the whole disc (tools/vp2_model_list.py: a name's versions and all of their motions):
  tools/vp2_export_gltf.py --catalog LIST                           makes the list
  tools/vp2_export_gltf.py --from LIST --take NAME [NAME...]        exports names of it (@FILE: a file with a name a line)
  tools/vp2_export_gltf.py --from LIST --preview NAME --out FILE    a small picture: "RGBA", width, height, the pixels

A model's nodes (chunk 'FSS'): +18 how many, then from +4c one record each: u16 size, u16 name's offset, i32 parent's row,
u32 body's offset (in the model pack), kind in the last byte at +f; +24 rotation (x y z w), +34 position, +44 scale;
+54 / +64 / +74 the same for the node's own offset, which moves what is drawn there but not its children. Rotations turn
the other way round than glTF's (conjugated here). [V] on the inverse bind matrices of the skins.

A body: 'FPS' a mesh (tools/vp2_meshes.py), 'IDOM' what changes the mesh above it: the skin when the node's kind is 64,
a face's shape when it is 65 (68 and 69 effects: not exported). A skin: +14 how many bones, +18 offset (from
+10) of the weights, +20 the bones' rows, right after them an inverse bind matrix a bone (3 columns and the translation,
12 floats). A mesh's weights: u16 size, +6 rigid, +8 / +c offsets of the bones and the weights, +10 how many
more bones each vertex has; its first bone is 16 + 4 * bone, the others are plain numbers. Meshes the VU1 skins (routine
2 or 4) carry their bones themselves.

A face's shape (a smile, a closed mouth: what the event scripts turn on, morphMesh in bozo/native_math.cpp draws): +10 its
number, +18 how many meshes it changes, +28 / +2c the least and the most it can be on, in percent; from +40 a block a
mesh: how many vertices, the mesh's number, the block's size, bytes of packed vectors (0 all over the disc), then for each
vertex 32 bytes: what its position and its normal change by for each percent, the vertex's number in the last word.

A motion ('FAS', its index 'HFAS' = SAFH): the moved nodes by name, each with its tracks. Track: +3 what it moves (0
position, 1 rotation, 2 scale, 22 a shape of the face the node draws), +4 the format of its keys, +6 how many, +8 the next
track's offset, keys from +10. A shape's track: the shape's number, then from +20 keys of time, percent and two tangents.
"""
import argparse
import bisect
import itertools
import json
import math
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vp2_asset_store
import vp2_meshes
import vp2_textures

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.environ.get('VP2S_BOZO_ENGINE_ROOT') or os.path.join(ROOT, 'external', 'BozoEngine'), 'tools'))
try:
    from native_pack import gltf  # the engine's glTF writer
except ImportError:
    sys.exit('BozoEngine 0.7.120 or later is needed: run "cmake -P cmake/bozo_engine_fetch.cmake", or set VP2S_BOZO_ENGINE_ROOT')
FRAME_RATE = 60.0   # a motion's times count the game's ticks
SKIN, SHAPE = 64, 65   # kinds of nodes that change the mesh above them
CASTER = re.compile(r'SHADOW|(?i:[a-z]{2}\d{3}.*_shado)')   # nodes that only cast the model's shadow: never seen
SHAPE_TRACK = 22       # what a track moves: how much of a face's shape is on


def u16(d, at):
    return struct.unpack_from('<H', d, at)[0]


def u32(d, at):
    return struct.unpack_from('<I', d, at)[0]


def floats(d, at, n):
    return struct.unpack_from(f'<{n}f', d, at)


def turned(q):
    """The game's quaternion as glTF's: conjugated, unit length."""
    return gltf.unit((-q[0], -q[1], -q[2], q[3]))


# --- nodes ---

class Node:
    def __init__(self, d, h, row):
        size, name = u16(d, h), u16(d, h + 2)
        self.name = d[h + name:h + name + 16].split(b'\0')[0].decode('ascii', 'replace') or f'node{row}'
        self.row, self.parent, self.body = row, struct.unpack_from('<i', d, h + 4)[0], u32(d, h + 8)
        self.kind, self.size = d[h + 0xf], size
        if row == 0:
            self.rotation, self.position, self.scale = (0.0, 0.0, 0.0, 1.0), (0.0, 0.0, 0.0), (1.0, 1.0, 1.0)
            self.offset = gltf.matrix(self.rotation, self.position)
            return
        self.rotation, self.position, self.scale = turned(floats(d, h + 0x24, 4)), floats(d, h + 0x34, 3), floats(d, h + 0x44, 3)
        self.offset = gltf.matrix(turned(floats(d, h + 0x54, 4)), floats(d, h + 0x64, 3), floats(d, h + 0x74, 3))


class Model:
    """One node tree and the start its bodies' offsets count from."""

    def __init__(self, d, at):
        self.data, self.at, self.nodes = d, at, []
        count, h = u32(d, at + 0x18), at + 0x4c
        if not 0 < count < 4096:
            raise ValueError('node count')
        for row in range(count):
            if h + 0x90 > len(d) or not 0x80 <= u16(d, h + 2) <= u16(d, h):
                raise ValueError('node record')
            self.nodes.append(Node(d, h, row))
            h += self.nodes[-1].size
            if not -1 <= self.nodes[-1].parent <= max(row - 1, 0):
                raise ValueError('parent row')
        self.base = self.find_base()

    def find_base(self):
        d = self.data
        bodies = {n.body for n in self.nodes if n.kind == 1}
        if not bodies:
            return None
        first = min(bodies)
        starts = [self.at - u32(d, self.at + 8), 0]
        found = d.rfind(b'FPS\0', 0, self.at)
        while found >= 0:
            starts.append(found - first)
            found = d.rfind(b'FPS\0', 0, found)
        return next((b for b in starts if b >= 0 and all(self.magic(b + x) in (b'FPS\0', b'LCTP', b'LFVW') for x in bodies)
                     and any(self.magic(b + x) == b'FPS\0' for x in bodies)), None)

    def magic(self, at):
        return bytes(self.data[at:at + 4])

    def body(self, node):
        return self.base + node.body

    def meshes(self):
        """(node, its skin node or None) for every node that draws a mesh."""
        if self.base is None:
            return []
        out = []
        for n in self.nodes:
            if n.kind == 1 and self.magic(self.body(n)) == b'FPS\0':
                skin = next((c for c in self.nodes if c.parent == n.row and c.kind == SKIN and self.magic(self.body(c)) == b'IDOM'), None)
                out.append((n, skin))
        return out

    def shapes(self, node):
        """[(the shape's number, {mesh number: {vertex: (position's change, normal's change)}})] of the face a node draws."""
        return sorted((read_shape(self.data, self.body(c)) for c in self.nodes
                       if c.parent == node.row and c.kind == SHAPE and self.magic(self.body(c)) == b'IDOM'), key=lambda s: s[0])


def models(d):
    at = d.find(b'FSS\0')
    while at >= 0:
        if at + 0x60 < len(d):
            try:
                yield Model(d, at)
            except (ValueError, struct.error):
                pass
        at = d.find(b'FSS\0', at + 4)


# --- meshes ---

class Skin:
    def __init__(self, d, at):
        bones, weights = u32(d, at + 0x14), u32(d, at + 0x18)
        self.data, self.rows = d, struct.unpack_from(f'<{bones}I', d, at + 0x20)
        self.cursor = at + 0x10 + weights
        self.binds = []
        for k in range(bones):
            v = floats(d, at + 0x20 + 4 * bones + 48 * k, 12)
            self.binds.append([[v[i], v[3 + i], v[6 + i], v[9 + i]] for i in range(3)])

    def weights(self, count):
        """The next mesh's (bone, weight) lists, one a vertex."""
        d, table = self.data, self.cursor
        self.cursor += u16(d, table)
        bone, weight, more = table + u32(d, table + 8), table + u32(d, table + 0xc), table + 0x10
        rigid, out = d[table + 6] != 0, []
        for k in range(count):
            n = 1 if rigid else min(d[more + k], 3) + 1
            rows = [(d[bone] - 16) // 4] + list(d[bone + 1:bone + n])
            bone += n
            if rigid:
                out.append([(rows[0], 1.0)])
                continue
            out.append(list(zip(rows, floats(d, weight, n))))
            weight += 4 * n
        if any(not 0 <= r < len(self.rows) for v in out for r, _ in v):
            raise ValueError('skin weight outside the skeleton')
        return out


def read_shape(d, at):
    number, blocks, most, moved = u32(d, at + 0x10), u32(d, at + 0x18), floats(d, at + 0x2c, 1)[0], {}
    p, end = at + 0x40, at + 0x10 + u32(d, at + 4)
    for _ in range(blocks):
        count, mesh, size, packed = struct.unpack_from('<4I', d, p)
        if packed or size != 16 + 32 * count or p + size > end:
            raise ValueError(f'shape {number}: not a block of vertices')
        for e in range(p + 16, p + size, 32):
            v = floats(d, e, 7)
            moved.setdefault(mesh, {})[u32(d, e + 28)] = (tuple(c * most for c in v[0:3]), tuple(c * most for c in v[4:7]))
        p += size
    if p != end:
        raise ValueError(f'shape {number}: {end - p} bytes left')
    return number, moved


def read_meshes(d, at, skin):
    """The mesh packets of the model at `at`: dicts of positions, normals, uvs, colours, triangles, weights, material."""
    model, out, block = at + 0x10, [], None
    p = model + 0x60
    for index in range(u32(d, model + 0x34)):
        size = struct.unpack_from('<h', d, p + 4)[0]
        vu = vp2_meshes.Vu()
        if size <= 0 or not vp2_meshes.unpack(vu, d, p, p + size):
            raise ValueError(f'mesh {index}: not a mesh packet')
        p += size
        base, strips, lengths, count = vu.i(0, 1), vu.i(0, 2), vu.i(0, 3), vu.i(2, 1)
        routines, data = [vu.i(5, r) for r in range(4)], [vu.i(4, r) for r in range(4)]
        if vu.i(2, 0) & 1:   # its own material block; without one the last one goes on
            block = {'prim': (vu.mem[13][1] >> 15) & 0x7ff, 'cull': vu.mem[15][0], 'slot': vu.mem[15][2], 'csa': vu.mem[15][3],
                     'adds': vu.mem[8][0] & 0xcf == 0x48}   # the GS's blend: source x alpha + what is there
        whole = 8 in routines
        mesh = {'material': dict(block or {'prim': 0, 'cull': 0, 'slot': 0xffff, 'csa': 0, 'adds': False}), 'positions': [], 'normals': [], 'uvs': [],
                'colours': [], 'weights': None, 'triangles': [], 'index': index}
        own = []
        for k in range(count):
            v = base + 4 * k
            mesh['positions'].append(tuple(vu.i(v + 3, c) / 16.0 if whole else vu.f(v + 3, c) for c in range(3)))
            n = [vu.i(v, c) / 4096.0 if whole or 6 in routines else vu.f(v, c) for c in range(3)]
            length = math.sqrt(sum(c * c for c in n))
            mesh['normals'].append(tuple(c / length for c in n) if 1e-6 < length < 1e6 else (0.0, 1.0, 0.0))
            mesh['uvs'].append((vu.i(v + 1, 0) / 4096.0, vu.i(v + 1, 1) / 4096.0))
            mesh['colours'].append(tuple(min(255, max(0, 2 * vu.i(v + 2, c))) for c in range(4)))
            if 2 in routines:
                own.append([((vu.i(v + 3, 3) - 0x290) // 4, 1.0)])
            elif 4 in routines:
                e = data[routines.index(4)] + k
                own.append([((b - 0x290) // 4, w) for b, w in ((vu.i(e, 0), vu.f(e, 1)), (vu.i(e, 2), vu.f(e, 3))) if w])
        if skin:
            listed = skin.weights(count)
            mesh['weights'] = own or listed
            mesh['listed'] = listed
            if any(not 0 <= r < len(skin.rows) for v in mesh['weights'] for r, _ in v):
                raise ValueError(f'mesh {index}: bone outside the skeleton')
        first = 0
        for s in range(strips):
            length = vu.i(lengths + s, 0) & 0xffff
            for k in range(first, first + length - 2):
                a, b, c = (k, k + 1, k + 2)
                pa, pb, pc = (mesh['positions'][i] for i in (a, b, c))
                if pa == pb or pb == pc or pa == pc:
                    continue
                e, f = [pb[i] - pa[i] for i in range(3)], [pc[i] - pa[i] for i in range(3)]
                face = (e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0])
                out_of = sum(face[i] * (mesh['normals'][a][i] + mesh['normals'][b][i] + mesh['normals'][c][i]) for i in range(3))
                mesh['triangles'].append((a, b, c) if out_of >= 0 else (a, c, b))   # the front is where the normals point
            first += length
        if mesh['triangles']:
            out.append(mesh)
    return out


def pictures(d, at):
    """slot -> offset of the picture's header, or its key (tag, index) when another model has it."""
    model, out = at + 0x10, {}
    p, seen = u32(d, model + 8), set()
    while p and p not in seen and model + p + 0x50 < len(d):
        seen.add(p)
        r = model + p
        kind, slot = u16(d, r + 4), u16(d, r + 6)
        if d[r + 0x30:r + 0x34] == b'FIS\0' and kind == 0:
            out[slot] = r + 0x40 + u32(d, r + 0x4c)
        elif kind == 4:   # a picture of another model in the pack, by the way to its information
            info = r + struct.unpack_from('<i', d, r + 0x28)[0]
            if 0x10 <= info < len(d) and d[info - 0x10:info - 0xc] == b'FIS\0':
                out[slot] = info + u32(d, info + 0xc)
        elif kind == 1:
            out[slot] = (u32(d, r + 8), u32(d, r + 0xc))
        p = u32(d, r)
    return out


class Keyed:
    """The pictures a model names by key (tag, index), wherever they are on the disc: tools/vp2_texture_keys.py's index."""

    def __init__(self, store, index):
        self.store, self.places = store, {}
        if os.path.exists(index):
            with open(index, encoding='utf-8') as f:
                for e in json.load(f):
                    self.places.setdefault((e['tag'], e['index']), []).append((e['file'].replace('\\', '/'), e['at']))

    def get(self, key, name):
        """(data, offset of the picture's header), the pack's own first; None when the disc does not have it."""
        places = self.places.get(key)
        if not places:
            return None
        file, at = next((p for p in places if p[0] == name), places[0])
        return self.store.read(file), at


def picture_rgba(d, at, csa):
    """(width, height, RGBA, the least alpha in it)"""
    image, why = vp2_textures.convert(d, at)
    if image is None:
        raise ValueError(why)
    w, h, psm, texels, table = image
    if psm in (0x13, 0x14):
        shift = 16 * csa if psm == 0x14 else 0
        colours = [bytes(table[4 * ((i + shift) & 255):4 * ((i + shift) & 255) + 3]) + bytes((min(255, 2 * table[4 * ((i + shift) & 255) + 3]),))
                   for i in range(256)]
        rgba = b''.join([colours[t] for t in texels])
    else:
        out = bytearray(texels)
        out[3::4] = bytes(min(255, 2 * a) for a in out[3::4])
        rgba = bytes(out)
    return w, h, rgba, min(rgba[3::4])


def light_as_alpha(rgba):
    """A picture whose colours are added to what is behind (glTF has no such mode) as one laid over it: the darker a texel, the
    clearer."""
    out = bytearray(rgba)
    for i in range(0, len(out), 4):
        most = max(out[i:i + 3])
        out[i + 3] = out[i + 3] * most // 255
        if most:
            out[i:i + 3] = bytes(c * 255 // most for c in out[i:i + 3])
    return bytes(out), min(out[3::4])


# --- motions ---

def signed(d, at, n):
    return int.from_bytes(d[at:at + n], 'little', signed=True)


def read_track(d, t):
    """(what, times, values, before, after): before / after the tangents of a spline key (a segment long), or None."""
    what, form, count = d[t + 3], struct.unpack_from('<h', d, t + 4)[0], u16(d, t + 6)
    k = t + 0x10
    if what == 1 and form in (0x135, 0x150):
        size, wide = (8, 2) if form == 0x135 else (12, 3)
        times, values = [], []
        for i in range(count):
            at = k + size * i
            v = [signed(d, at + wide * c, wide) / (1 << (8 * wide - 1)) for c in range(3)]
            values.append((*v, math.sqrt(max(0.0, 1.0 - sum(c * c for c in v)))))
            times.append(float(u16(d, at + 6) if wide == 2 else signed(d, at + 9, 3)))
        return what, times, values, None, None
    if what == 1 and form in (3, 4, 5, 6):
        size = 48 if form in (3, 6) and count > 1 else 32
        keys = [floats(d, k + size * i, size // 4) for i in range(count)]
        squad = form == 6 and count > 1
        return what, [q[0] for q in keys], [q[4:8] for q in keys], [q[8:12] for q in keys] if squad else None, None
    if (what, form) in ((0, 0), (0, 2), (2, 7), (2, 9)):
        keys = [floats(d, k + 48 * i, 12) for i in range(count)]
        spline = form in (2, 9) and count > 1
        return what, [q[3] for q in keys], [q[0:3] for q in keys], [q[4:7] for q in keys] if spline else None, [q[8:11] for q in keys]
    if what == SHAPE_TRACK:   # 0x3e, a single key, is 0 all over the disc: the shape stays off
        if form != 0x40 or count < 2:
            return None
        keys = [floats(d, k + 16 + 16 * i, 4) for i in range(count)]
        return (what, u32(d, k)), [q[0] for q in keys], [q[1:2] for q in keys], [q[2:3] for q in keys], [q[3:4] for q in keys]
    if (what, form) in ((0, 1), (2, 8)):
        keys = [floats(d, k + 16 * i, 4) for i in range(count)]
        return what, [q[3] for q in keys], [q[0:3] for q in keys], None, None
    return None


def motion_files(d):
    """(name, start, offset of the index, offsets of its nodes) of every motion file in a pack."""
    names = {}
    if d[:4] == b'p@Ck':
        for i in range(u16(d, 6)):
            names[u32(d, 8 + 8 * i)] = u32(d, 12 + 8 * i)
    at = d.find(b'HFAS')
    while at >= 0:
        start = at - u32(d, at + 8)
        if at % 16 == 0 and at + 0x30 <= len(d) and u32(d, at + 0x18) == 9 and start >= 0 and d[start:start + 4] == b'FAS\0':
            kind = names.get(start)
            yield (f'motion_{(kind & 0xff):02x}' if kind is not None else f'motion_{start:x}'), start, at, \
                [start + u32(d, at + 0x30 + 4 * i) for i in range(u32(d, at + 0x10))]
        at = d.find(b'HFAS', at + 4)


def node_name(d, at):
    return d[at:at + 16].split(b'\0')[0].decode('ascii', 'replace')


def motions(d):
    """(name, {node name: [tracks]}, length in ticks) of every motion file in a pack."""
    for name, _, at, places in motion_files(d):
        nodes = {}
        for n in places:
            t, tracks = n + 0x20, []
            for _ in range(u16(d, n + 0x14)):
                # a track of something else than the node's own place (+d) or of another thing is left out
                track = read_track(d, t) if d[t + 3] < 3 and not d[t + 0xd] or d[t + 3] == SHAPE_TRACK else None
                if track and track[1]:
                    tracks.append(track)
                if not u32(d, t + 8):
                    break
                t += u32(d, t + 8)
            nodes.setdefault(node_name(d, n), []).extend(tracks)
        yield name, nodes, floats(d, at + 0x1c, 1)[0]


# --- glTF ---

def spline(times, values, before, after, tick):
    """The value at a tick of a curve whose tangents are a segment long."""
    i = min(max(bisect.bisect_right(times, tick) - 1, 0), len(times) - 2)
    f = min(max((tick - times[i]) / ((times[i + 1] - times[i]) or 1.0), 0.0), 1.0)
    return (values[i] * (2 * f ** 3 - 3 * f * f + 1) + after[i] * (f ** 3 - 2 * f * f + f) +
            values[i + 1] * (3 * f * f - 2 * f ** 3) + before[i + 1] * (f ** 3 - f * f))


def add_shapes(motion, face, tracks):
    """The amounts of a face's shapes. glTF moves all of them together: drawn out to a key a tick, as each has its own keys."""
    placed, numbers = face
    curves = {what[1]: track for what, *track in reversed(tracks) if what[1] in numbers}
    if not curves:
        return
    ticks = range(math.floor(min(c[0][0] for c in curves.values())), math.ceil(max(c[0][-1] for c in curves.values())) + 1)
    rows = [[min(max(spline(c[0], *([v[0] for v in part] for part in c[1:]), tick) / 100.0, 0.0), 1.0) if c else 0.0
             for c in map(curves.get, numbers)] for tick in ticks]
    motion.track(placed, 'weights', [t / FRAME_RATE for t in ticks], rows)


def add_motion(g, name, moved, node_index, faces):
    paths = ('translation', 'rotation', 'scale')
    motion, notes = g.motion(name), []
    for node, listed in moved.items():
        target, done = node_index.get(node), set()
        if node in faces:
            add_shapes(motion, faces[node], [t for t in listed if isinstance(t[0], tuple)])
        for what, times, values, before, after in listed:
            if target is None or what in done or isinstance(what, tuple):
                continue
            done.add(what)
            if len(times) > 1 and times[0] > times[1]:   # a stray first key, later than the second (motion 910a0 of 00fe9f4130)
                times, values = times[1:], values[1:]
                before, after = before and before[1:], after and after[1:]
            seconds, tangents = [t / FRAME_RATE for t in times], None
            if times[0] < 0 or any(b < a for a, b in zip(times, times[1:])):
                notes.append(f'{name}: times of {node} do not rise')
                continue
            if not all(map(math.isfinite, itertools.chain(times, *values))):
                notes.append(f'{name}: {node} has a key that is no number')
                continue
            if before is not None:   # the disc has a last key whose way out is no number (00afd9ed48): nothing follows it
                before, after = (part and [v if all(map(math.isfinite, v)) else values[i] if what == 1 else (0.0,) * len(v)
                                  for i, v in enumerate(part)] for part in (before, after))
            if what == 1:
                if before is not None and times[0] < times[-1]:   # squad: drawn out to a key a tick
                    drawn, at = [], []
                    for tick in range(math.ceil(times[0]), math.floor(times[-1]) + 1):
                        i = min(max(bisect.bisect_right(times, tick) - 1, 0), len(times) - 2)
                        f = (tick - times[i]) / ((times[i + 1] - times[i]) or 1.0)
                        drawn.append(gltf.slerp(gltf.slerp(values[i], values[i + 1], f), gltf.slerp(before[i], before[i + 1], f), 2 * f * (1 - f)))
                        at.append(tick / FRAME_RATE)
                    if at:
                        seconds, values = at, drawn
                values = [turned(v) for v in values]
            elif before is not None and len(times) > 1:   # the game's tangents are a segment long, glTF's a second
                tangents = []
                for i in range(len(times)):
                    back = (seconds[i] - seconds[i - 1]) if i else 0.0
                    on = (seconds[i + 1] - seconds[i]) if i + 1 < len(times) else 0.0
                    tangents.append((tuple(c / back if back else 0.0 for c in before[i]), tuple(c / on if on else 0.0 for c in after[i])))
            motion.track(target, paths[what], seconds, values, tangents)
    return bool(motion.channels), notes


def build(model, tracks, keyed=None, name=''):
    """(gltf.Gltf, totals, notes) of a model, (None, ...) when it draws nothing. keyed: a Keyed for the pictures of other
    packs; name: the pack the model is of."""
    d, g = model.data, gltf.Gltf('VP2S_Recomp tools/vp2_export_gltf.py')
    top = g.node('model', rotation=(0.0, 0.0, 1.0, 0.0), scale=(0.01, 0.01, 0.01))   # Y down, centimetres
    at_row, node_index = [], {}
    for n in model.nodes:
        at_row.append(g.node(n.name, at_row[n.parent] if n.row and n.parent >= 0 else top, n.rotation, n.position, n.scale))
        node_index.setdefault(n.name, at_row[-1])
    images, materials, notes, bones = {}, {}, [], 0
    totals, faces = {'triangles': 0, 'pictures': 0, 'missing pictures': 0, 'shapes': 0}, {}
    drawn = []
    for node, skin_node in model.meshes():
        if not CASTER.match(node.name):
            skin = Skin(d, model.body(skin_node)) if skin_node else None
            drawn.append((node, skin_node, skin, read_meshes(d, model.body(node), skin)))
    # What the game's lights shine on is stored at half its colour, the lights make up the rest: brought up to its own here.
    shades = [max(c[:3]) for *_, listed in drawn for mesh in listed for c in mesh['colours']]
    gain = 2 if 2 * sum(v <= 128 for v in shades) > len(shades) else 1
    for node, skin_node, skin, found in drawn:
        slots, parts_of, shapes = pictures(d, model.body(node)), {}, model.shapes(node)
        for mesh in found:
            m = mesh['material']
            key = (m['slot'], m['csa'], bool(m['cull']), bool(m['prim'] & 0x40), bool(m['prim'] & 0x10),
                   bool(m['prim'] & 0x40 and m['adds']))
            if any(c[3] for c in mesh['colours']):   # else it is not there to be seen
                parts_of.setdefault(key, []).append(mesh)
        listed = []
        for (slot, csa, both, blended, textured, adds), parts in parts_of.items():
            source, picture, least = slots.get(slot) if textured else None, None, 255
            if source is not None:
                where = (d, source) if not isinstance(source, tuple) else keyed.get(source, name) if keyed else None
                if (source, csa, adds) not in images and where:
                    try:
                        w, h, rgba, least = picture_rgba(*where, csa)
                        if adds:
                            rgba, least = light_as_alpha(rgba)
                        images[source, csa, adds] = (g.picture(f'{node.name}_{slot}', w, h, rgba), least)
                        totals['pictures'] += 1
                    except (ValueError, struct.error, IndexError) as error:
                        notes.append(f'{node.name} slot {slot}: {error}')
                picture, least = images.get((source, csa, adds), (None, 255))
            if textured and picture is None:
                totals['missing pictures'] += 1
                notes.append(f'{node.name}: no picture for slot {slot}')
            # Without blending the alpha is how much a part shines, and only 0 is a hole (the GS's alpha test: greater 0).
            clear = least < 250 or any(c[3] < 250 for mesh in parts for c in mesh['colours']) if blended else least == 0
            material = (picture, both, blended, clear)
            if material not in materials:
                materials[material] = g.material(f'{node.name}_{slot}', picture, 'BLEND' if blended and clear else 'MASK' if clear else 'OPAQUE',
                                                 both, cutoff=0.004)
            whole = gltf.Primitive([], [], [], [], [], [] if skin else None, materials[material], [{} for _ in shapes])
            for mesh in parts:
                first = len(whole.positions)
                whole.positions += mesh['positions']
                whole.normals += mesh['normals']
                whole.uvs += mesh['uvs']
                whole.colours += [(*(min(255, gain * v) for v in c[:3]), c[3] if blended else 255) for c in mesh['colours']]
                if skin:
                    whole.weights += mesh['weights']
                whole.triangles += [tuple(i + first for i in t) for t in mesh['triangles']]
                for on, (_, moved) in zip(whole.shapes, shapes):
                    on.update({first + v: change for v, change in moved.get(mesh['index'], {}).items()})
            totals['triangles'] += len(whole.triangles)
            listed.append(whole)
        if not listed:
            continue
        number = g.mesh(node.name, listed, [f'shape {n}' for n, _ in shapes])
        totals['shapes'] += len(shapes)
        if skin:
            # A bone's offset is part of what the skin follows and not of what its children do: it goes into the bind.
            binds = [gltf.product(model.nodes[r].offset, b) for r, b in zip(skin.rows, skin.binds)]
            placed = g.place(node.name + '_skin', number, skin=g.skin(skin_node.name, [at_row[r] for r in skin.rows], binds))
            bones += len(skin.rows)
        else:
            placed = g.place(node.name + '_mesh', number, at_row[node.row], node.offset)
        if shapes:
            faces.setdefault(node.name, (placed, [n for n, _ in shapes]))
    if not g.meshes:
        return None, totals, notes
    moving = 0
    for motion, moved, _ in tracks:
        moves, said = add_motion(g, motion, moved, node_index, faces)
        moving += moves
        notes += said
    return g, {**totals, 'meshes': len(g.meshes), 'bones': bones, 'motions': moving}, notes


def export(model, path, tracks, keyed=None, name='', check=False):
    """Writes a model (see build); what is in it, or None when it draws nothing."""
    g, totals, notes = build(model, tracks, keyed, name)
    if g is None:
        return None
    if check:
        notes += ['torn: ' + p for p in g.skin_problems()]
    g.write(path)
    return {**totals, 'notes': notes}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('packs', nargs='*', help='assets as --list names them')
    ap.add_argument('--assets', default=os.path.join(ROOT, 'build', 'extract', 'assets'))
    ap.add_argument('--index', help="tools/vp2_texture_keys.py's index, for pictures of other packs (default: beside the assets' build)")
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'vp2_gltf'))
    ap.add_argument('--motions', nargs='+', default=[], help='more packs whose motions the models take, by bone name')
    ap.add_argument('--no-motions', action='store_true')
    ap.add_argument('--catalog', metavar='LIST', help='make the list of every model on the disc')
    ap.add_argument('--from', dest='source', metavar='LIST', help='the list --take and --preview read')
    ap.add_argument('--take', nargs='+', default=[], metavar='NAME', help='export these names of the list')
    ap.add_argument('--preview', metavar='NAME', help='a small picture of a name of the list, into the file --out')
    ap.add_argument('--jobs', type=int, default=max(1, min(4, (os.cpu_count() or 2) // 2)), help='--catalog and --take: processes')
    ap.add_argument('--list', action='store_true', help='the packs with a skinned model: how many bones, and motions')
    a = ap.parse_args()
    index = a.index or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(a.assets))), 'vp2_texture_index.json')
    if a.catalog or a.take or a.preview:
        import vp2_model_list
        return vp2_model_list.main(a, index)
    store = vp2_asset_store.Assets(a.assets)
    if a.list:
        for name in store.names():
            d = store.read(name)
            if d.find(b'IDOM') < 0:
                continue
            for i, model in enumerate(models(d)):
                skinned = [n.name for n, skin in model.meshes() if skin]
                if skinned:
                    print(f"{name} model {i}: {', '.join(skinned)}; {len(model.nodes)} nodes, {sum(1 for _ in motions(d))} motions", flush=True)
        return 0
    if not a.packs:
        ap.error('name a pack, or --list')
    os.makedirs(a.out, exist_ok=True)
    keyed = Keyed(store, index)
    if not keyed.places:
        print(f'no {index}: pictures of other packs will be missing (tools/vp2_texture_keys.py makes it)')
    failed = 0
    for name in a.packs:
        d = store.read(name)
        tracks = [] if a.no_motions else list(motions(d))
        for other in a.motions:
            stem = os.path.splitext(os.path.basename(other))[0]
            tracks += [(f'{stem}_{n}', moved, length) for n, moved, length in motions(store.read(other))]
        stem, made = os.path.splitext(os.path.basename(name))[0], 0
        for i, model in enumerate(models(d)):
            path = os.path.join(a.out, f'{stem}_{i}.glb')
            try:
                result = export(model, path, tracks, keyed, name)
            except (ValueError, struct.error, IndexError) as error:
                print(f'{name} model {i}: not exported: {error}')
                failed += 1
                continue
            if result:
                made += 1
                notes = result.pop('notes')
                print(f"{path}: " + ', '.join(f'{v} {k}' for k, v in result.items()))
                for note in dict.fromkeys(notes):
                    print('   ' + note)
        if not made:
            print(f'{name}: no model')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
