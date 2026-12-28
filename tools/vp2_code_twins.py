#!/usr/bin/env python3
"""Routines whose machine code is the same, several copies of one: what the compiler put into each program part that uses it.

A name given to one of them by hand holds for the others (tools/vp2_clean_names.py). Two are the same when every word is, and
where a word is a jump out of the routine, when what it goes to is the same too, or itself a pair of copies. Those of fewer
than four instructions do not count: a plain field's reader looks the same whatever the field is.

    python tools/vp2_code_twins.py --elf build_usa/elf build_usa/bozo_decomp_gen/lifted bozo/decomp

Writes tools/vp2_clean_twins.txt, a line for each group: module:address ..."""
import argparse
import bisect
import collections
import re
import struct
from pathlib import Path

HEAD = re.compile(r'VP2S_(?:ROUTINE|RESUMABLE)(?:_GUARD_AT)?\(0x[0-9a-f]+,"(main|mod\d+)::fn_([0-9a-f]+)"')
RETURN = 0x03e00008


def segments(path):
    d = path.read_bytes()
    at, n = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
    for i in range(n):
        t, o, v, _, f = struct.unpack_from('<5I', d, at + 32 * i)
        if t == 1 and f:
            yield v, d[o:o + f]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--elf', required=True, type=Path)
    p.add_argument('drafts', nargs='+', type=Path)
    p.add_argument('-o', type=Path, default=Path(__file__).with_name('vp2_clean_twins.txt'))
    args = p.parse_args()
    starts, at = collections.defaultdict(set), collections.defaultdict(set)
    for d in args.drafts:
        for f in sorted(d.glob('*.cpp')):
            for module, address in HEAD.findall(f.read_text(encoding='utf-8')):
                starts[module].add(int(address, 16))
                at[int(address, 16)].add(module)
    code = {}
    for module, addresses in starts.items():
        parts, addresses = list(segments(args.elf / f'{module}.elf')), sorted(addresses)
        for a in addresses:
            i = bisect.bisect_right(addresses, a)
            end = min(addresses[i] if i < len(addresses) else a + 0x400, a + 0x4000)
            for v, d in parts:
                if v <= a < v + len(d):
                    w = struct.unpack_from(f'<{(min(end, v + len(d)) - a) // 4}I', d, a - v)
                    last = max((i for i, x in enumerate(w) if x == RETURN), default=len(w) - 2)
                    code[module, a] = w[:last + 2]
                    break

    def goes(module, word):
        to = (word & 0x3ffffff) << 2
        there = at.get(to, ())
        return (module, to) if module in there else (next(iter(there)), to) if len(there) == 1 else to

    outward = {k: [goes(k[0], x) for x in w if x >> 26 in (2, 3)] for k, w in code.items()}
    kind = {k: tuple(0 if x >> 26 in (2, 3) else x for x in w) for k, w in code.items()}
    many = 0
    while len(set(kind.values())) != many:
        many = len(set(kind.values()))
        numbers = {x: n for n, x in enumerate(dict.fromkeys(kind.values()))}
        kind = {k: (numbers[kind[k]], tuple(('kind', numbers[kind[t]]) if t in kind else t for t in outward[k])) for k in kind}
    groups = collections.defaultdict(list)
    for k, x in kind.items():
        if sum(w not in (0, RETURN) for w in code[k]) >= 4:
            groups[x].append(k)
    lines = sorted(' '.join(f'{m}:{a:x}' for m, a in sorted(g)) for g in groups.values() if len(g) > 1)
    args.o.write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')
    print(f'{len(lines)} groups of the same code, {sum(len(x.split()) for x in lines)} routines')


if __name__ == '__main__':
    main()
