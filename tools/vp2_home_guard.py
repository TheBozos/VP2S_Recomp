#!/usr/bin/env python3
"""Names the report of VP2S_DECOMP_HOME_GUARD (bozo/decomp/home_guard.cpp): which host functions still touch guest RAM
where a moved heap block used to be.

    vp2_home_guard.py --exe <vp2s-bozo-headless.exe> <report>...

One line per function chain (the access, then its callers), most accesses first.
"""
import argparse, bisect, collections, re, subprocess

NM, FILT = 'C:/msys64/ucrt64/bin/nm', 'C:/msys64/ucrt64/bin/c++filt'


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--exe', required=True)
    p.add_argument('--base', type=lambda v: int(v, 0), default=0x140000000)
    p.add_argument('reports', nargs='+')
    a = p.parse_args()
    symbols = []
    for line in subprocess.run([NM, a.exe], capture_output=True, text=True).stdout.splitlines():
        f = line.split()
        if len(f) >= 3 and f[1] in 'tT':
            symbols.append((int(f[0], 16) - a.base, f[2]))
    symbols.sort()
    starts = [s[0] for s in symbols]

    def name(offset):
        i = bisect.bisect_right(starts, offset) - 1
        return symbols[i][1] if offset and i >= 0 else ''
    total, info = collections.Counter(), {}
    for path in a.reports:
        for line in open(path, encoding='utf-8'):
            if line[0] == '#':
                continue
            rw, count, lo, hi, home, first, *rips = line.split()
            chain = (rw,) + tuple(name(int(r, 16)) for r in rips if int(r, 16))
            total[chain] += int(count)
            info.setdefault(chain, f'home {home} +{lo}..{hi} first word {first}')
    names = sorted({n for c in total for n in c[1:]})
    plain = subprocess.run([FILT], input='\n'.join(names), capture_output=True, text=True).stdout.splitlines()
    nice = {n: re.sub(r'\(.*', '', q)[-70:] for n, q in zip(names, plain)}
    for chain, n in total.most_common():
        print(chain[0], n, ' < '.join(nice[c] for c in chain[1:]), '|', info[chain])


if __name__ == '__main__':
    main()
