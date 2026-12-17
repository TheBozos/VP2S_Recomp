"""Checks the routines' guard words (bozo/decomp, routine.h): a routine is run only while its module is resident, which
install.cpp tells by the guard, the instruction word at the routine's address in its module. The overlays take the
same addresses at different times, so a guard must be found at its address in exactly one module image: otherwise
another module's code could pass for it.

    vp2_decomp_guards.py <images dir> <decomp dir>
"""
import re
import struct
import sys
from pathlib import Path


def segments(path):
    raw = path.read_bytes()
    ph = struct.unpack_from('<I', raw, 0x1c)[0]
    out = []
    for i in range(struct.unpack_from('<H', raw, 0x2c)[0]):
        t, off, va, _, fs, *_ = struct.unpack_from('<8I', raw, ph + i * 32)
        if t == 1:
            out.append((va, fs, off))
    return raw, out


def main():
    images, decomp = Path(sys.argv[1]), Path(sys.argv[2])
    mods = {p.stem: segments(p) for p in images.glob('*.elf')}

    def word(mod, a):
        raw, segs = mods[mod]
        for va, fs, off in segs:
            if va <= a < va + fs - 3:
                return struct.unpack_from('<I', raw, off + a - va)[0]
        return None

    routines = []
    for src in sorted(decomp.glob('*.cpp')):
        text = src.read_text(encoding='utf-8')
        for m in re.finditer(r'VP2S_RESUMABLE\((0x[0-9a-f]+),"([^"]+)",(0x[0-9a-f]+|0)u?', text):
            routines.append((int(m[1], 16), m[2], int(m[3], 16)))
        for m in re.finditer(r'VP2S_ROUTINE\((0x[0-9a-f]+),"([^"]+)",\w+,\w+,(0x[0-9a-f]+|0)u?\)', text):
            routines.append((int(m[1], 16), m[2], int(m[3], 16)))
    bad = 0
    for a, symbol, guard in routines:
        if not guard:
            continue   # the main image: always resident
        owners = [m for m in mods if word(m, a) == guard]
        if len(owners) != 1:
            bad += 1
            print(f'0x{a:06x} {symbol}: guard 0x{guard:08x} found in {owners or "no module"}')
    print(f'{len(routines)} routines, {bad} with a guard that does not name one module')
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
