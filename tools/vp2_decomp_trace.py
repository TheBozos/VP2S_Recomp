"""Compare two decomp traces (VP2S_DECOMP_RECORD, bozo/decomp/install.cpp): one recorded with the recompiled originals
(VP2S_DECOMP=off), one with the decompiled routines. A resumable routine's entries, exits and guest calls are
recorded in order with a hash of the register file (the whole file with VP2S_DECOMP_RECORD_FULL=1), the EE time and (at sampled records) a hash of all memory; the two
runs are deterministic, so every record must be equal. Prints the first difference and exits 1 on one.

    vp2_decomp_trace.py original.bin decompiled.bin [--names routine=name ...]
"""
import argparse
import struct
import sys

FORMAT = '<4I4Q64Q32I2I4Q'
SIZE = struct.calcsize(FORMAT)
KINDS = {1: 'entry', 2: 'run on', 3: 'exit', 4: 'call'}


COMPACT = '<4I5Q'
COMPACT_SIZE = struct.calcsize(COMPACT)
MAGIC = b'VP2DTRC2'


def records(path):
    # Streamed in 4 MB chunks (never the whole file in RAM). A compact trace (the default) starts with MAGIC and holds a
    # hash of the registers; a full one (VP2S_DECOMP_RECORD_FULL=1) the whole register file.
    with open(path, 'rb') as f:
        compact = f.read(len(MAGIC)) == MAGIC
        if not compact:
            f.seek(0)
        fmt, size = (COMPACT, COMPACT_SIZE) if compact else (FORMAT, SIZE)
        chunk = size * max(1, (4 << 20) // size)
        while True:
            data = f.read(chunk)
            if not data:
                break
            if len(data) % size:
                sys.exit(f'{path}: not a whole number of {size}-byte records')
            for v in struct.iter_unpack(fmt, data):
                yield _compact(v) if compact else _record(v)


def _compact(v):
    return {'kind': v[0], 'pc': v[1], 'target': v[2], 'routine': v[3], 'index': v[4], 'cycles': v[5],
            'checkpoints': v[6], 'memory': v[7], 'registers': v[8]}


def _record(v):
    return {'kind': v[0], 'pc': v[1], 'target': v[2], 'routine': v[3], 'index': v[4], 'cycles': v[5],
            'checkpoints': v[6], 'memory': v[7], 'gpr': v[8:72], 'fpr': v[72:104], 'fcr31': v[104],
            'hilo': v[106:110]}


def describe(r):
    where = f'0x{r["pc"]:06x}' + (f' -> 0x{r["target"]:06x}' if r['target'] else '')
    return f'record {r["index"]} {KINDS.get(r["kind"], r["kind"])} of 0x{r["routine"]:06x} at {where}'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('original')
    p.add_argument('decompiled')
    a = p.parse_args()
    count, hashed = 0, 0
    per = {}
    a_it, b_it = records(a.original), records(a.decompiled)
    while True:
        x, y = next(a_it, None), next(b_it, None)
        if x is None and y is None:
            break
        if x is None or y is None:
            print(f'the traces end apart after {count} records ({"original" if x is None else "decompiled"} ends first)')
            return 1
        diffs = []
        for key in ('kind', 'pc', 'target', 'routine', 'cycles', 'checkpoints', 'fcr31', 'registers'):
            if key in x and key in y and x[key] != y[key]:
                diffs.append(f'{key}: original 0x{x[key]:x} decompiled 0x{y[key]:x}')
        if 'registers' in x or 'registers' in y:
            if ('registers' in x) != ('registers' in y):
                sys.exit('one trace is compact and the other full: record both the same way')
            if x['registers'] != y['registers']:
                diffs.append('(rerun both with VP2S_DECOMP_RECORD_FULL=1 to see which register)')
        else:
          for i in range(64):
            if i // 2 in (26, 27):
                continue
            if x['gpr'][i] != y['gpr'][i]:
                diffs.append(f'r{i // 2}.ud[{i % 2}]: original 0x{x["gpr"][i]:x} decompiled 0x{y["gpr"][i]:x}')
          for i in range(32):
            if x['fpr'][i] != y['fpr'][i]:
                diffs.append(f'f{i}: original 0x{x["fpr"][i]:08x} decompiled 0x{y["fpr"][i]:08x}')
          if x['hilo'] != y['hilo']:
            diffs.append('hi/lo')
        if x['memory'] != y['memory']:
            diffs.append(f'memory hash: original 0x{x["memory"]:x} decompiled 0x{y["memory"]:x}')
        if diffs:
            print(f'MISMATCH at {describe(x)}')
            for d in diffs[:24]:
                print('  ' + d)
            if x.get('gpr'):   # a full record: where the routine was called from
                print('  ' + ' '.join(f'{n} {x["gpr"][2 * i] & 0xffffffff:x}' for n, i in (('ra', 31), ('sp', 29), ('t9', 25), ('a0', 4), ('v0', 2))))
            return 1
        count += 1
        hashed += x['memory'] != 0
        per[x['routine'], x['kind']] = per.get((x['routine'], x['kind']), 0) + 1
    for (routine, kind), n in sorted(per.items()):
        print(f'  0x{routine:06x} {KINDS.get(kind, kind):7} {n}')
    print(f'trace: {count} records equal ({hashed} with a memory hash)')
    return 0 if count else 1


if __name__ == '__main__':
    sys.exit(main())
