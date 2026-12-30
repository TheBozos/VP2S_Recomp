#!/usr/bin/env python3
"""Which slot of a class table each call through one asks for, and in which slots each method lies, for the proof of the
cleaned routines (VP2S_DECOMP_PROVE_SLOTS). The proof makes objects up: one can be of a class whose method in that slot takes
quite other arguments, or a word that only happens to be a routine's address. Such a method does not run there: both forms get the same made-up answer.
Written to the build folder only: it is the game's data.

    vp2_method_slots.py main.elf OUT --drafts FOLDER... --clean FOLDER [--calls FILE]

Where the text tells the object's type, the site also asks for a method of that type's own classes ("family"): of a listing
with the types of nameless places in it, that is known for nearly every call. The other calls by an address in memory are
"loose": what a made-up object leads to there cannot be told from what the game's would.

--calls writes the same for the converter (tools/vp2_clean_call_classes.txt), by the module of the routine that calls: the
methods that a call can reach, so that it passes on the arguments that these read and no others.
"""
import argparse, collections, pathlib, re, struct, sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import vp2_decomp_clean
from vp2_clean_names import Names


def tables(elf):
    data = pathlib.Path(elf).read_bytes()
    word = lambda a: struct.unpack_from('<I', data, a - 0x100000 + 0x2e00)[0]
    slots = {}
    for a in range(0x151c80, 0x1c8000, 4):
        t = word(a)
        if t & 3 or not 0x100000 <= t < 0x600000:
            continue
        b = a                                  # back to the table's head: two words, the second nothing
        while b > a - 0x400 and word(b - 4):
            b -= 4
        slots.setdefault(t, set()).add(a - (b - 8))
    return slots


def sites(folders, clean):
    """The calls whose address the cleaned text reads out of an object's class table, with the slot the draft reads."""
    through, types = set(), {}
    for f in pathlib.Path(clean).glob('*.cpp'):
        for m in re.finditer(r'callAt\w*\(I32\[I32\[[^;\n]*?classTable\] \+ [^\]\n]*\], (0x[0-9a-f]+)', f.read_text(encoding='utf-8')):
            through.add(int(m[1], 16))
            if t := re.search(r'classTable\] \+ (?:(\w+)::\w+|\w+/\*table of (\w+)\*/)\], 0x', m[0]):
                types.setdefault(int(m[1], 16), set()).add(t[1] or t[2])
    got, loose, straight = {}, set(), set()
    for folder in folders:
        for f in pathlib.Path(folder).glob('lifted*.cpp' if 'bozo_decomp_gen' not in str(folder) else '*.cpp'):
            slot = {}
            for line in f.open(encoding='utf-8'):
                if line.startswith('VP2S_R'):
                    slot = {}
                elif m := re.match(r'\s*(\w+) = lw\(u32\(\w+\)(?: \+ (\w+))?\);', line):
                    slot[m[1]] = int(m[2] or '0', 0)
                elif m := re.search(r'call\.guest\(u32\((\w+)\),(0x[0-9a-f]+)\)', line):
                    site = int(m[2], 16)
                    loose.add(site)
                    if site in through and m[1] in slot:
                        got.setdefault(site, set()).add(slot[m[1]])
                elif m := re.search(r'call\.\w+\((0x[0-9a-f]+),(0x[0-9a-f]+)', line):
                    straight.add((int(m[2], 16), int(m[1], 16)))
    # (at a site's address another overlay can have a call to a fixed place: that one is always right)
    return got, through, types, loose, sorted(p for p in straight if p[0] in got or p[0] in loose)


def families(elf, folders):
    """type -> slot -> the methods that its classes have there."""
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
    names = Names(dict(vp2_decomp_clean.image_words(pathlib.Path(elf))), {k: tuple(v) for k, v in there.items()}, makers)
    out, own = (collections.defaultdict(lambda: collections.defaultdict(set)) for _ in range(2))
    for at, t in names.classes(HERE.parent).items():
        # (the types that the class goes by are in the tree that Names has filled: found again by the class's table)
        deep = names.made.get(at)
        for name in names.above(deep[1]) if deep and deep[1] else ():
            for slot, to in names.slots.get(at, {}).items():
                out[name][slot].add(to)
                # (many modules have routines at one address: the class's are those of the module that makes its objects)
                own[name][slot] |= {(m, to) for m in makers.get(at, ('',))} if len(set(there.get(to, ()))) > 1 else {('', to)}
    return out, own


def calls(clean, drafts, family, path):
    """module, the call's return address -> the methods of the classes that the cleaned text names there."""
    typed = collections.defaultdict(set)
    for f in sorted(pathlib.Path(clean).glob('*.cpp')):
        module = None
        for line in f.open(encoding='utf-8'):
            if m := re.match(r'// (\w+) ([0-9a-f]{6}) ', line):
                module = m[1]
            if module and 'callAt' in line:
                for m in re.finditer(r'callAt\w*\((?:I32\[I32\[[^;\n]*?classTable\] \+ ([^\]\n]*)\]|[^;\n]*?), (0x[0-9a-f]+)', line):
                    t = re.fullmatch(r'(?:(\w+)::\w+|\w+/\*table of (\w+)\*/)', m[1] or '')
                    typed[module, int(m[2], 16)].add(t and (t[1] or t[2]))
    place = collections.defaultdict(set)           # module, return address -> the places in the table that its draft reads
    for folder in drafts:
        for f in sorted(pathlib.Path(folder).glob('*.cpp')):
            module, slot = None, {}
            for line in f.open(encoding='utf-8'):
                if m := re.match(r'// \S+ \((mod\d+|main) [0-9a-f]+\): lifted', line):
                    module, slot = m[1], {}
                elif m := re.match(r'\s*(\w+) = lw\(u32\(\w+\)(?: \+ (\w+))?\);', line):
                    slot[m[1]] = int(m[2] or '0', 0)
                elif m := re.search(r'call\.guest\(u32\((\w+)\),(0x[0-9a-f]+)\)', line):
                    place[module, int(m[2], 16)].add(slot.get(m[1]))
    groups, lines = {}, []
    for key, names in sorted(typed.items()):
        fit = [family[n][x] if n in family and x in family[n] else () for n in names for x in place.get(key, (None,))]
        if fit and all(fit):
            group = tuple(sorted(set().union(*fit)))
            lines.append(f'{key[0]} {key[1]:x} {groups.setdefault(group, len(groups))}\n')
    with open(path, 'w', encoding='utf-8', newline='\n') as out:
        out.write('# Written by tools/vp2_method_slots.py --calls: the methods a call through a class table can reach.\n')
        out.writelines(f'methods {n} {" ".join(f"{m}:{x:x}" if m else f"{x:x}" for m, x in g)}\n' for g, n in groups.items())
        out.writelines(lines)
    print(f'{len(lines)} of {len(typed)} calls through a pointer have a class, {len(groups)} groups of methods')


P = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
P.add_argument('elf'); P.add_argument('out'); P.add_argument('--drafts', nargs='+', required=True); P.add_argument('--clean', required=True); P.add_argument('--calls')
A = P.parse_args()
slots = tables(A.elf)
got, through, types, loose, straight = sites(A.drafts, A.clean)
(family, own), close = families(A.elf, A.drafts), 0
with open(A.out, 'w', encoding='utf-8', newline='\n') as out:
    for t, s in sorted(slots.items()):
        out.writelines(f'method {t:x} {x:x}\n' for x in sorted(s))
    for t, s in sorted(got.items()):
        out.writelines(f'site {t:x} {x:x}\n' for x in sorted(s))
        fit = [family[name][x] for name in types.get(t, ()) if name in family for x in s]
        if fit and all(fit):
            close += 1
            loose.discard(t)
            out.writelines(f'family {t:x} {x:x}\n' for x in sorted(set().union(*fit)))
with open(A.out, 'a', encoding='utf-8', newline='\n') as out:
    out.writelines(f'loose {t:x} 0\n' for t in sorted(loose))
    out.writelines(f'fixed {t:x} {to:x}\n' for t, to in straight)
print(f'{len(slots)} methods, {len(got)} of {len(through)} calls through a class table, {close} with a type, {len(loose)} loose')
if A.calls:
    calls(A.clean, A.drafts, own, A.calls)
