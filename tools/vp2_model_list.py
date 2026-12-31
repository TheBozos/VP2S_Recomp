#!/usr/bin/env python3
"""The list of every model on the disc, for VP2S Launcher's Models tab; run through tools/vp2_export_gltf.py (--catalog,
--take, --preview).

The disc holds about 9,000 models in its packs, most of them many times over: a character is in every scene it plays in.
The list has one line a name (what its first part is called: cp001_e01a_01). A name has versions (other detail, other
colours), each once, with the motions that are its own: those beside it in any pack that has it, and those in packs of
their own (a scene's acting) that move parts named like its own.

LIST: "vp2s models <FORMAT>", then a line a name, tab separated:
  name, group (character, monster, scenery, effect), who it is (or empty), versions, motions, face shapes, bones,
  [[pack, number in the pack, [[pack, number in the pack], ... motions]], ... versions] as JSON
Lines for the launcher on stdout: PROGRESS <done> <of>, RESULT <files made> <not made>, ERROR <code> <message> (code: game,
name, write).
"""
import collections
import json
import multiprocessing
import os
import re
import struct
import sys
import zlib

import vp2_asset_store
import vp2_export_gltf as models

FORMAT = 1
CODE = re.compile(r'[a-z]{2}\d{3}')   # a part named after its model
# Seen in tools/vp2_export_gltf.py's previews and in the game.
WHO = {'cp001': 'Alicia', 'cp002': 'Dylan', 'cp003': 'Rufus', 'cp004': 'Lezard', 'cp005': 'Leone', 'cp006': 'Lenneth', 'cp007': 'Silmeria',
       'cp008': 'Brahms', 'cp009': 'Hrist', 'cp010': 'Arngrim', 'cp107': 'Freya', 'cn107': 'Freya'}


def say(*parts):
    print(*parts, flush=True)


def group_of(name):
    kind = name[:2] if CODE.match(name) else ''
    return {'cp': 'character', 'cn': 'character', 'cm': 'monster', 'em': 'monster', 'so': 'scenery', 'eo': 'scenery'}.get(kind, 'effect')


def title(parts):
    """What the list calls a model: its first part that is named after a model, else its first that is no shadow."""
    name = next((n for n in parts if CODE.match(n) and not models.CASTER.match(n)), next((n for n in parts if not models.CASTER.match(n)), parts[0]))
    return re.sub(r'[^A-Za-z0-9_\-]+', '_', name).strip('_') or 'model'


# --- one pack (in a worker) ---

STORE = None


def store_of(assets):
    global STORE
    if STORE is None:
        STORE = vp2_asset_store.Assets(assets)
    return STORE


def look(job):
    """(pack, [model], [motion]): model (number, parts, node names, crc of its meshes, shapes, bones), motion (number,
    crc, node names)."""
    assets, name = job
    d, found, moving = store_of(assets).read(name), [], []
    if d.find(b'HFAS') >= 0:
        for number, (_, start, at, places) in enumerate(models.motion_files(d)):
            moving.append((number, zlib.crc32(d[start + 0x10:at]), frozenset(models.node_name(d, n) for n in places)))
    for number, model in enumerate(models.models(d)):
        drawn = model.meshes()
        if not drawn:
            continue
        crc, bones = 0, 0
        for node, skin in drawn:
            at = model.body(node)
            crc = zlib.crc32(d[at + 0x10:at + 0x10 + models.u32(d, at + 4)], crc)
            bones += models.u32(d, model.body(skin) + 0x14) if skin else 0
        found.append((number, tuple(n.name for n, _ in drawn), frozenset(n.name for n in model.nodes), crc,
                      sum(1 for n in model.nodes if n.kind == models.SHAPE), bones))
    return name, found, moving


# --- the list ---

def make(assets, path, jobs):
    store = vp2_asset_store.Assets(assets)
    names, packs = store.names(), []
    if not names:
        say('ERROR', 'game', f'no files in {assets}')
        return 1
    with multiprocessing.Pool(jobs) as pool:
        for i, seen in enumerate(pool.imap(look, [(assets, n) for n in names], 64)):
            if seen[1] or seen[2]:
                packs.append(seen)
            if i % 256 == 0:
                say('PROGRESS', i, len(names))
    versions, by_part = {}, collections.defaultdict(set)
    for pack, found, moving in packs:
        for number, parts, nodes, crc, shapes, bones in found:
            v = versions.setdefault((parts, crc), {'at': (pack, number), 'nodes': nodes, 'motions': {}, 'shapes': shapes, 'bones': bones})
            for part in parts:
                if CODE.match(part):
                    by_part[part].add((parts, crc))
            for n, motion, moved in moving:   # beside it: enough that it moves half of what it names
                if 2 * len(moved & nodes) > len(moved):
                    v['motions'].setdefault(motion, (pack, n))
    for pack, _, moving in packs:
        for n, motion, moved in moving:
            for key in {k for part in moved for k in by_part.get(part, ())}:
                if len(moved & versions[key]['nodes']) >= 0.95 * len(moved):
                    versions[key]['motions'].setdefault(motion, (pack, n))
    rows = collections.defaultdict(list)
    for (parts, _), v in versions.items():
        rows[title(parts)].append(v)
    lines = [f'vp2s models {FORMAT}']
    order = ('character', 'monster', 'scenery', 'effect')
    taken = set()
    for name in sorted(rows, key=lambda n: (order.index(group_of(n)), n)):
        listed = rows[name]
        code = CODE.match(name)
        group = group_of(name)
        while name.lower() in taken:   # e_obj and e_Obj would be one file on Windows
            name += '-b'
        taken.add(name.lower())
        motions = {m for v in listed for m in v['motions']}
        lines.append('\t'.join([name, group, WHO.get(code.group(), '') if code else '', str(len(listed)), str(len(motions)),
                                str(max(v['shapes'] for v in listed)), str(max(v['bones'] for v in listed)),
                                json.dumps([[*v['at'], sorted(v['motions'].values())] for v in listed], separators=(',', ':'))]))
    with open(path + '.new', 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    os.replace(path + '.new', path)
    say('RESULT', len(lines) - 1, 0)
    return 0


def read(path):
    with open(path, encoding='utf-8') as f:
        if f.readline().split() != ['vp2s', 'models', str(FORMAT)]:
            raise ValueError('a list of another version')
        rows = [line.rstrip('\n').split('\t') for line in f]
    return {r[0]: (r[1], json.loads(r[7])) for r in rows}


# --- taking from it ---

KEYED = None


def keyed_of(assets, index):
    global KEYED
    if KEYED is None:
        KEYED = models.Keyed(store_of(assets), index)
    return KEYED


def tracks_of(store, pack, listed):
    """The motions of a version, each pack read once; one from another pack carries that pack's name."""
    wanted, out = collections.OrderedDict(), []
    for other, number in listed:
        wanted.setdefault(other, set()).add(number)
    for other, numbers in wanted.items():
        stem = '' if other == pack else os.path.basename(other).split('.')[0] + '_'
        out += [(stem + name, moved, length) for i, (name, moved, length) in enumerate(models.motions(store.read(other))) if i in numbers]
    return out


def take(job):
    """Writes one version: (made, what went wrong or '', whether writing itself failed)."""
    assets, index, path, pack, number, listed = job
    store = store_of(assets)
    try:
        model = next(m for i, m in enumerate(models.models(store.read(pack))) if i == number)
        return models.export(model, path, tracks_of(store, pack, listed), keyed_of(assets, index), pack) is not None, '', False
    except OSError as error:
        return False, f'{path}: {error}', True
    except (ValueError, struct.error, IndexError, KeyError, StopIteration) as error:
        return False, f'{os.path.basename(path)}: {type(error).__name__} {error}', False


def main(a, index):
    if a.catalog:
        return make(a.assets, a.catalog, a.jobs)
    try:
        listed = read(a.source or '')
    except (OSError, ValueError, IndexError) as error:
        say('ERROR', 'game', f'{a.source}: {error}')
        return 1
    if a.preview:
        return preview(a, index, listed)
    names = []
    for name in a.take:
        if name.startswith('@'):
            with open(name[1:], encoding='utf-8') as f:
                names += f.read().split()
        else:
            names.append(name)
    unknown = [n for n in names if n not in listed]
    if unknown:
        say('ERROR', 'name', ' '.join(unknown[:5]))
        return 1
    jobs = []
    try:
        for name in dict.fromkeys(names):
            group, versions = listed[name]
            os.makedirs(os.path.join(a.out, group), exist_ok=True)
            for i, (pack, number, motions) in enumerate(versions):
                file = name + (f'_{i + 1}' if len(versions) > 1 else '') + '.glb'
                jobs.append((a.assets, index, os.path.join(a.out, group, file), pack, number, [] if a.no_motions else motions))
    except OSError as error:
        say('ERROR', 'write', error)
        return 1
    made = failed = 0
    say('PROGRESS', 0, len(jobs))
    with multiprocessing.Pool(min(a.jobs, len(jobs))) as pool:
        for i, (done, wrong, full) in enumerate(pool.imap_unordered(take, jobs)):
            made += done
            if wrong:
                failed += 1
                say('ERROR write' if full else 'NOTE', wrong)
            if full:
                pool.terminate()
                return 1
            say('PROGRESS', i + 1, len(jobs))
    say('RESULT', made, failed)
    return 0


def preview(a, index, listed):
    from native_pack import gltf_preview
    size = 320
    if a.preview not in listed:
        say('ERROR', 'name', a.preview)
        return 1
    rgba = None
    for pack, number, _ in listed[a.preview][1]:
        model = next(m for i, m in enumerate(models.models(store_of(a.assets).read(pack))) if i == number)
        g, _, _ = models.build(model, [], keyed_of(a.assets, index), pack)
        rgba = g and gltf_preview.draw(g, size, size)
        if rgba:
            break
    if not rgba:
        say('ERROR', 'empty', a.preview)
        return 1
    with open(a.out + '.new', 'wb') as f:
        f.write(b'RGBA' + struct.pack('<2I', size, size) + rgba)
    os.replace(a.out + '.new', a.out)
    say('RESULT', 1, 0)
    return 0
