#!/usr/bin/env python3
"""What differs between two runs of the same scene, by object and field (co-op on the decompiled game, step 11 of
docs/DECOMP_PLAN.md): the same buttons played with another screen shape, camera or language tell which of the game's
state is a machine's own presentation and which is the world, that every player's machine must agree on.

    vp2_world_compare.py --elf main.elf --lifted FOLDER... A.bin.inplace B.bin.inplace [--same C.bin.inplace] [-n ROWS]

The images are VP2S_BOZO_END_RAM's with the moved records in place. --same: another run like A; what differs there too is
noise and left out. An address goes by the nearest class table before it that its type can hold; what no table explains is
listed by the program's fixed data, or by its 4 KB of the heap.
"""
import argparse, bisect, collections, pathlib, re, struct, sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import vp2_decomp_clean
from vp2_clean_names import Names

FAR = 0x4000        # the largest object that a table is looked for in front of


def names_of(elf, folders):
    there, makers = collections.defaultdict(list), collections.defaultdict(set)
    for folder in folders:
        for f in pathlib.Path(folder).glob('*.cpp'):
            module = None
            for line in f.open(encoding='utf-8'):
                if m := re.match(r'// \S+ \((mod\d+|main) ([0-9a-f]+)\): lifted', line):
                    module = m[1]
                    there[int(m[2], 16)].append(module)
                elif module and '= 0x1' in line:
                    for c in re.findall(r'= 0x(1[5-9][0-9a-f]{4});', line):
                        makers[int(c, 16)].add(module)
    return Names(dict(vp2_decomp_clean.image_words(pathlib.Path(elf))), {k: tuple(v) for k, v in there.items()}, makers)


def kinds():
    """A class's table -> what it is for (state, view, ui, engine, sound), its parent's unless it says otherwise."""
    out, up = {}, []
    for line in open(HERE.parent / 'docs/DECOMP_CLASSES.md', encoding='utf-8'):
        if m := re.match(r'( *)([0-9a-f]{6})(?: (state|view|ui|engine|sound)\b)?', line):
            del up[len(m[1]) // 2:]
            kind = m[3] or (up[-1] if up else None)
            up += [kind] * (len(m[1]) // 2 + 1 - len(up))
            out[int(m[2], 16)] = kind
    return out


def size_of(t):
    while t:
        if t.size:
            return t.size
        t = t.parent
    return 0


def field_of(t, at):
    """The name of what lies at an offset of a type, through the objects inside."""
    if got := t.held(at):
        of, name, record, start = got
        inner = (at - start) % record.size if record.size else at - start
        return f'{name}{"[" + str((at - start) // record.size) + "]" if record.size and at - start >= record.size else ""}.{field_of(record, inner)}'
    for a in (at, at & ~1, at & ~3, at & ~7, at & ~15):
        if got := t.field(a):
            return got[1]
    return f'+{at & ~0xff:x}..'         # (nameless: by 256 bytes)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--elf', required=True)
    p.add_argument('--lifted', nargs='+', required=True)
    p.add_argument('--same')
    p.add_argument('-n', type=int, default=60)
    p.add_argument('images', nargs=2)
    a = p.parse_args()
    one, two = (open(f, 'rb').read() for f in a.images)
    like = open(a.same, 'rb').read() if a.same else one
    words = [memoryview(x).cast('I') for x in (one, two, like)]
    names, kind = names_of(a.elf, a.lifted), kinds()
    tables = [(i * 4, w) for i, w in enumerate(words[0]) if w in names.made]
    at = [t[0] for t in tables]
    count, noise, example = collections.Counter(), 0, {}
    for page in range(0, len(one), 4096):
        if one[page:page + 4096] == two[page:page + 4096]:
            continue
        for i in range(page // 4, page // 4 + 1024):
            if words[0][i] == words[1][i]:
                continue
            if words[0][i] != words[2][i]:
                noise += 1
                continue
            d, key = i * 4, None
            j = bisect.bisect_right(at, d) - 1
            while j >= 0 and at[j] > d - FAR:
                deep, name, lies = names.made[tables[j][1]]
                start = at[j] - (lies or 0)
                t = names.types.get(name)
                if t and start <= d and (not size_of(t) or d < start + size_of(t)):
                    key = kind.get(tables[j][1]) or '-', name, field_of(t, d - start)
                    break
                j -= 1
            if not key:
                before = max((g for g in names.pointers if g <= d), default=0)
                key = ('fixed', '', f'{names.pointers[before][0]}+{d - before:x}') if d - before < 0x400 else ('?', '', f'{d & ~0xfff:x}')
            count[key] += 1
            example.setdefault(key, (d, words[0][i], words[1][i]))
    print(f'{sum(count.values())} words differ, {noise} more that differ between like runs')
    by = collections.Counter()
    for (k, _, _), n in count.items():
        by[k] += n
    print(', '.join(f'{k} {n}' for k, n in by.most_common()))
    for key, n in count.most_common(a.n):
        d, x, y = example[key]
        print(f'{n:6} {key[0]:6} {key[1]}::{key[2]}   {d:x}: {x:08x} {y:08x}')


main()
