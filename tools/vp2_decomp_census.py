"""Census of the game-data blocks' readers (decomp step 4): every function in the generated code that looks a block up
by id (BlockTable::find, main 1012b0, with a1 a constant), by module and block id. A block moves out of guest RAM
only once each of these functions is ported (DECOMP_PLAN.md "Method", stage 3), so this is the step's work list.

    vp2_decomp_census.py <generated dir> [--markdown]
"""
import argparse
import collections
import re
from pathlib import Path

FIND = 0x1012b0
CALL = re.compile(r'BZ_D\(31\) = 0x([0-9a-f]+)ull;(.*?)if \(bozo::checkpoint\(rdram, ctx, rt, 8, 0x([0-9a-f]+)u\)\)')
A1 = re.compile(r'BZ_D\(5\) = (?:bozo::sx32\(BZ_W\(0\) \+ 0x([0-9a-f]+)u\)|0x([0-9a-f]+)ull|BZ_D\(0\) \+ 0x([0-9a-f]+)ull)')
A1_ANY = re.compile(r'BZ_D\(5\) =')
FUNCTION = re.compile(r'^// FUN_([0-9a-f]+) \[0x([0-9a-f]+), 0x([0-9a-f]+)\)')


def scan(generated):
    found = collections.defaultdict(set)    # block id -> {(module, function)}
    unknown = set()
    for path in sorted(generated.glob('*/*.cpp')):
        module = path.parent.name
        function = None
        recent = []
        for line in path.read_text(errors='replace').splitlines():
            if m := FUNCTION.match(line):
                function, recent = int(m[2], 16), []
                continue
            call = CALL.search(line)
            if call and int(call[3], 16) == FIND and function is not None:
                # a1: the delay slot (the same line) or the last write before it in this block of code.
                block = None
                for text in [call[2]] + recent[::-1]:
                    if A1_ANY.search(text):
                        if a := A1.search(text):
                            block = int(next(g for g in a.groups() if g), 16)
                        break
                (found[block] if block is not None else unknown).add((module, function)) if block is not None \
                    else unknown.add((module, function))
            if call or line.lstrip().startswith('L_'):
                recent = []
            else:
                recent.append(line)
    return found, unknown


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('generated', type=Path)
    p.add_argument('--markdown', action='store_true')
    p.add_argument('--overrides', type=Path, help='write "module 0xADDR" lines (vp2_decomp_generate.py --extra)')
    a = p.parse_args()
    found, unknown = scan(a.generated)
    total = set().union(*found.values(), unknown) if found else unknown
    if a.overrides:
        a.overrides.write_text(''.join(f'{m} 0x{f:x}\n' for m, f in sorted(total)))
    if a.markdown:
        print('| Block | Readers | Functions |')
        print('|---|---|---|')
    for block in sorted(found):
        fns = sorted(found[block])
        names = ', '.join(f'{m} {f:06x}' for m, f in fns)
        print(f'| {block} | {len(fns)} | {names} |' if a.markdown else f'block {block:3}: {len(fns):3} functions  {names}')
    if unknown:
        names = ', '.join(f'{m} {f:06x}' for m, f in sorted(unknown))
        print(f'| ? | {len(unknown)} | {names} |' if a.markdown else f'id not constant: {len(unknown)} functions  {names}')
    print(f'{len(total)} functions look blocks up')


if __name__ == '__main__':
    main()
