#!/usr/bin/env python3
"""The arguments that a run gave a routine wider than the i32 it declares (VP2S_DECOMP_NOT_WORDS=FILE; bozo/decomp/clean.cpp, noteWide).

    vp2_check_wide.py CLEAN_NUMBERS_FOLDER FILES...

Each is either a register that some earlier work left over, which the routine passes on or never needs whole, or an argument
that has to be 64 bits: then "MODULE ADDRESS REGISTER seen" goes into tools/vp2_clean_wide.txt. Those declared i64 are counted only."""
import collections, pathlib, re, sys

REGS = ('a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3')
names, unread = {}, set()       # (an argument without a name: there because later ones are, and not read)
for f in pathlib.Path(sys.argv[1]).glob('*.cpp'):
    text = f.read_text(encoding='utf-8')
    for m in re.finditer(r'^\w+ fn_(\w+?)_([0-9a-f]+)\((.+)\)$', text, re.M):
        ints = [x for x in m[3].split(', ') if not x.startswith('f32')]
        unread |= {(m[1], m[2], r) for x, r in zip(ints, REGS) if ' ' not in x}
    for m in re.finditer(r'^VP2S_CLEAN\(0x([0-9a-f]+),\w+,(\w+),(\w+),.*,fn_(\w+?)_[0-9a-f]+\)', text, re.M):
        names[int(m[1], 16), int(m[2].rstrip('u'), 0), int(m[3].rstrip('u'), 0)] = m[4]
seen, whole, results = collections.defaultdict(set), set(), set()
for f in sys.argv[2:]:
    for line in open(f, encoding='utf-8', errors='replace'):
        p = line.split()
        if len(p) != 7:
            continue        # (two runs wrote at once)
        if p[3] == '8':
            results.add((p[6], p[0], p[5]))
            continue
        at = (names.get((int(p[0], 16), int(p[1], 16), int(p[2], 16)), '?'), p[0], REGS[int(p[3])])
        if at in unread:
            continue
        if p[4] == 'i32':
            seen[at].add((p[5], p[6]))
        else:
            whole.add(at)
print(f'{len(whole)} arguments declared i64 were given more than a word; {len(seen)} declared i32 were')
for at, how in sorted(seen.items()):
    print(*at, ' '.join(f'{v} from {ra}' for v, ra in sorted(how)[:4]))
print(f'{len(results)} results taken for words were none')
for site, to, v in sorted(results):
    print(f'site {site} v0: {to} gave {v}')
sys.exit(bool(seen or results))
