"""Names the places that touched a watched game-data block (bozo/decomp/access_watch.cpp, VP2S_DECOMP_WATCH_BLOCK):
each recorded host address is mapped to its function with nm, and each access is put on the first guest function in
its chain (the place itself, or the generated function that called the native helper that touched the block).

    vp2_decomp_accessors.py <exe> <watch table>... [--layout]

Prints every guest function that read or wrote the block, with its counts and offsets, marked `decompiled` (a
vp2s::decomp routine: bozo/decomp) or `GUEST` (still recompiled code: it must be decompiled before the block moves).
Exits 1 if any GUEST place is left. --layout also prints which offsets each function touched.
"""
import bisect
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

NM = 'C:/msys64/ucrt64/bin/nm'
BASE = 0x140000000


def symbols(exe):
    out = subprocess.run([NM, '-C', '--defined-only', exe], capture_output=True, text=True, errors='replace').stdout
    table = []
    for line in out.splitlines():
        parts = line.split(' ', 2)
        if len(parts) == 3 and parts[1] in 'Tt':
            table.append((int(parts[0], 16) - BASE, parts[2]))
    table.sort()
    return table


def describe(table, starts, offset):
    """(kind, name): kind 'guest' (module, address), 'decomp' (address) or 'native' (symbol)."""
    i = bisect.bisect_right(starts, offset) - 1
    if i < 0:
        return 'native', '?'
    name = table[i][1]
    m = re.match(r'vp2s_routine_0x([0-9a-f]+)', name)
    if m:
        return 'decomp', int(m[1], 16)
    m = re.match(r'(?:vp2_(\w+?)_(?:FUN|entry|linked_entry)_[0-9a-f]+_0x([0-9a-f]+)|body_0x([0-9a-f]+))\(', name)
    if m:
        module, address = m[1], int(m[2] or m[3], 16)
        if not module:   # a body: its module is the public wrapper's that follows it
            for _, after in table[i + 1:i + 40]:
                w = re.match(r'vp2_(\w+?)_(?:FUN|entry|linked_entry)_[0-9a-f]+_0x([0-9a-f]+)\(', after)
                if w and int(w[2], 16) == address:
                    module = w[1]
                    break
        return 'guest', (module or '?', address)
    if 'vp2s::decomp' in name:
        return 'decomp', name.split('(')[0]
    return 'native', name.split('(')[0]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    layout = '--layout' in sys.argv
    table = symbols(args[0])
    starts = [s for s, _ in table]
    places = defaultdict(lambda: {'r': 0, 'w': 0, 'lo': 1 << 30, 'hi': 0, 'via': set(), 'offsets': set()})
    for path in args[1:]:
        for line in Path(path).read_text().splitlines():
            if line.startswith('#') or not line.strip():
                continue
            rw, count, lo, hi, *chain = line.split()
            guest = None
            if len(chain) == 6:   # the guest pc and ra (a library call: pc is the library, ra its guest caller)
                guest = (int(chain[4], 16), int(chain[5], 16))
                chain = chain[:4]
            chain = [int(c, 16) for c in chain if int(c, 16)]
            described = [describe(table, starts, c) for c in chain]
            # The place: the first guest or decompiled function in the chain (a native helper's caller).
            owner = next((d for d in described if d[0] != 'native'), None)
            via = described[0][1] if described[0][0] == 'native' else ''
            port = next((d for d in described if d[0] == 'native' and d[1].startswith('vp2s::')), None)
            if owner is None and port:
                # Port code (cheats, co-op, ...) reading the record itself, between the guest's frames: it goes
                # through vp2s::guestBytes (decomp/guest_bytes.h), not a guest accessor.
                owner = ('port', port[1])
            elif owner is None and guest:
                # Native all the way down: a library call (memcpy, memset ...) made by guest code. Its caller is the
                # guest ra; the function around it is listed by address (tools/vp2_decomp_static_refs.py names none).
                owner = ('guest', ('ra', guest[1]))
                via = f'library at {guest[0]:x}'
            elif owner is None:
                owner = described[0]
            p = places[owner]
            p[rw] += int(count)
            p['lo'] = min(p['lo'], int(lo, 16))
            p['hi'] = max(p['hi'], int(hi, 16))
            p['offsets'].add((int(lo, 16), int(hi, 16)))
            if via:
                p['via'].add(via)
    left = 0
    for (kind, name), p in sorted(places.items(), key=lambda kv: (kv[0][0] != 'guest', -(kv[1]['r'] + kv[1]['w']))):
        if kind == 'guest' and name[0] == 'ra':
            label, mark = f'called from {name[1]:06x}', 'GUEST'
            left += 1
        elif kind == 'guest':
            label, mark = f'{name[0]} {name[1]:06x}', 'GUEST'
            left += 1
        elif kind == 'port':
            label, mark = name, 'port'
        elif kind == 'decomp':
            label, mark = (f'{name:06x}' if isinstance(name, int) else name), 'decompiled'
        else:
            label, mark = name, 'native'
        via = f'  via {", ".join(sorted(p["via"]))}' if p['via'] else ''
        print(f'{mark:10} {label:28} r {p["r"]:8} w {p["w"]:8}  +{p["lo"]:x}..+{p["hi"]:x}{via}')
        if layout:
            print('           ' + ' '.join(f'+{lo:x}' + (f'..{hi:x}' if hi != lo else '') for lo, hi in sorted(p['offsets'])))
    print(f'{len(places)} places, {left} still recompiled')
    sys.exit(1 if left else 0)


if __name__ == '__main__':
    main()
