"""Checks the routines' guard words (bozo/decomp, routine.h): a routine is run only while its module is resident, which
install.cpp tells by the guard, the instruction word at the routine's address in its module. The overlays take the
same addresses at different times, so a guard must be found at its place (the entry, or +guardAt:
VP2S_RESUMABLE_GUARD_AT) in exactly one module image: otherwise another module's code could pass for it. The one
exception: modules with the routine byte for byte and end for end (battle effect overlays: mod037 / mod039 5153e0), for
which one lifted routine is right; --generated gives the routines' ends to tell those.

    vp2_decomp_guards.py <images dir> <decomp dir> [--generated <generated dir>]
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
    generated = Path(sys.argv[sys.argv.index('--generated') + 1]) if '--generated' in sys.argv else None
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
            routines.append((int(m[1], 16), m[2], int(m[3], 16), 0))
        for m in re.finditer(r'VP2S_RESUMABLE_GUARD_AT\((0x[0-9a-f]+),"([^"]+)",(0x[0-9a-f]+),(0x[0-9a-f]+)u?', text):
            routines.append((int(m[1], 16), m[2], int(m[4], 16), int(m[3], 16)))
        for m in re.finditer(r'VP2S_ROUTINE\((0x[0-9a-f]+),"([^"]+)",\w+,\w+,(0x[0-9a-f]+|0)u?\)', text):
            routines.append((int(m[1], 16), m[2], int(m[3], 16), 0))
        for m in re.finditer(r'VP2S_ROUTINE_GUARD_AT\((0x[0-9a-f]+),"([^"]+)",\w+,\w+,(0x[0-9a-f]+),(0x[0-9a-f]+)u?\)', text):
            routines.append((int(m[1], 16), m[2], int(m[4], 16), int(m[3], 16)))
    second = {}   # VP2S_GUARD2: a second (offset, word) the module must have too
    for src in sorted(decomp.glob('*.cpp')):
        for m in re.finditer(r'VP2S_GUARD2\((0x[0-9a-f]+),(0x[0-9a-f]+),(0x[0-9a-f]+)u?\)', src.read_text(encoding='utf-8')):
            second.setdefault(int(m[1], 16), []).append((int(m[2], 16), int(m[3], 16)))
    bad = 0
    for a, symbol, guard, at in routines:
        if symbol.split('::')[0] == 'main' or not guard and not at and symbol.split('::')[0] not in mods:
            continue   # the main image: always resident
        if not guard and not at and a not in second:
            bad += 1
            print(f'0x{a:06x} {symbol}: a guard of 0 at the entry reads as unguarded')
            continue
        # Resident when the word at a + at is the guard: of the modules with code at a, exactly one may have it.
        owners = [m for m in mods if word(m, a + at) == guard and word(m, a) is not None]
        mine = symbol.split('::')[0]
        pairs = [p for p in second.get(a, []) if word(mine, a + p[0]) == p[1]] if mine in mods else []
        if pairs:
            owners = [m for m in owners if all(word(m, a + o) == w for o, w in pairs)]
        if len(owners) > 1 and generated and mine in owners:
            sys.path.insert(0, str(Path(__file__).parent))
            from vp2_decomp_skeleton import ends_in_return, function_end
            end = function_end(generated, mine, a)
            whole = ends_in_return([word(mine, x) for x in range(a, end, 4)])
            # The same routine only when it ends at the same place: mod112's 533230 is the first four instructions of
            # mod138's, and run there it went on at 533240, inside mod138's.
            owners = [m for m in owners if m == mine or not whole and function_end(generated, m, a) != end
                      or any(word(m, x) != word(mine, x) for x in range(a, end, 4))]
        if len(owners) != 1:
            bad += 1
            print(f'0x{a:06x} {symbol}: guard 0x{guard:08x} at +{at:x} found in {owners or "no module"}')
    print(f'{len(routines)} routines, {bad} with a guard that does not name one module')
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
