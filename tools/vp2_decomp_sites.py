"""Check every resumable decompiled routine's Site list (bozo/decomp/*.cpp, VP2S_RESUMABLE) against its generated
body: the sites must be exactly the places the thread can run it on from, that is every call's return address (the
`BZ_D(31) = 0x...ull;` before a call) and every checkpoint target that is a label of the function itself (a loop
head). A missed site would send a stop's run-on into the recompiled original mid-way (still correct, but no longer the
C++); an extra one is a typo. Also checks each site's callee against the call made there. (Dark Cloud's
decomp/tools/resumes.py, the same idea.)

    vp2_decomp_sites.py <generated dir> <decomp source dir>
"""
import re
import sys
from pathlib import Path

ROUTINE = re.compile(r'VP2S_RESUMABLE\((0x[0-9a-fA-F]+),"[^"]*",(0x[0-9a-fA-F]+|0)u?,(\w+)\)')
SITE = re.compile(r'\{(0x[0-9a-fA-F]+),(0x[0-9a-fA-F]+|0)(?:,(true|false))?\}')


def generated_body(generated, address):
    pattern = re.compile(rf'^static void body_0x{address:x}\(', re.M)
    for path in sorted(generated.glob('*/*.cpp')):
        text = path.read_text(errors='replace')
        m = pattern.search(text)
        if not m:
            continue
        head = text.rfind('// FUN_', 0, m.start())
        rng = re.match(r'// FUN_[0-9a-f]+ \[0x([0-9a-f]+), 0x([0-9a-f]+)\)', text[head:])
        end = text.find('\n}\n', m.start())
        yield path, text[m.start():end], (int(rng[1], 16), int(rng[2], 16)) if rng else None


def expected_sites(body, span):
    sites = {}
    for line in body.splitlines():
        ra = re.search(r'BZ_D\(31\) = 0x([0-9a-f]+)ull;', line)
        if ra and 'checkpoint' in line:
            call = re.search(r'checkpoint\(rdram, ctx, rt, 8, (0x[0-9a-f]+u|target)\)', line)
            target = 0 if not call or call[1] == 'target' else int(call[1][:-1], 16)
            sites[int(ra[1], 16)] = target
        for loop in re.finditer(r'checkpoint\(rdram, ctx, rt, 32, 0x([0-9a-f]+)u\)\) return; goto L_', line):
            pc = int(loop[1], 16)
            if span and span[0] <= pc < span[1]:
                sites[pc] = 0
    return sites


def main():
    generated, source = Path(sys.argv[1]), Path(sys.argv[2])
    failed = checked = 0
    for path in sorted(source.glob('*.cpp')):
        text = path.read_text(encoding='utf-8')
        for m in ROUTINE.finditer(text):
            address, guard, name = int(m[1], 16), int(m[2], 16), m[3]
            table = re.search(rf'{name}\[\]=\{{(.*?)\}};', text, re.S)
            if not table:
                print(f'{path.name}: no table {name}')
                failed += 1
                continue
            declared = {int(s[1], 16): int(s[2], 16) for s in SITE.finditer(table[1])}
            bodies = list(generated_body(generated, address))
            # Overlays share addresses: the routine's module is the one whose first instruction is the guard word's.
            match = [b for b in bodies if f'0x{address:x}' in b[1]]
            if not match:
                print(f'0x{address:06x}: no generated body')
                failed += 1
                continue
            problems = None
            for gpath, body, span in match:
                expected = expected_sites(body, span)
                if expected == declared:
                    problems = []
                    break
                missing = sorted(set(expected) - set(declared))
                extra = sorted(set(declared) - set(expected))
                wrong = sorted(pc for pc in set(expected) & set(declared) if expected[pc] != declared[pc])
                found = [f'{gpath.parent.name}: missing {[hex(x) for x in missing]} extra {[hex(x) for x in extra]}'
                         f' callee differs at {[hex(x) for x in wrong]}']
                problems = found if problems is None else problems + found
            checked += 1
            if problems:
                failed += 1
                print(f'0x{address:06x} {name}: ' + '; '.join(problems))
            else:
                print(f'0x{address:06x} {name}: {len(declared)} sites match')
    print(f'{checked} resumable routines, {failed} with site problems')
    return 1 if failed or not checked else 0


if __name__ == '__main__':
    sys.exit(main())
