"""Check every resumable decompiled routine's Site list (bozo/decomp/*.cpp, VP2S_RESUMABLE) against its generated
body: the sites must be exactly the places the thread can run it on from, that is every call's return address (the
`BZ_D(31) = 0x...ull;` before a call) and every checkpoint target that is a label of the function itself (a loop
head). A missed site would send a stop's run-on into the recompiled original mid-way (still correct, but no longer the
C++); an extra one is a typo. Also checks each site's callee against the call made there, and its `direct` flag:
a call the generated code makes as a C++ call (same module, no override) is direct, one through the table is not.
With --decomp, a module the decomp build regenerated is read from there (VP2S_DECOMP_GENERATED): a work-list
routine is called through the table there, directly in the shared tree. (Dark Cloud's decomp/tools/resumes.py, the
same idea.)

    vp2_decomp_sites.py <generated dir> <decomp source dir> [--decomp <dir>]
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from vp2_decomp_lift import JUMP_REGISTER, WHOLE, jump_table, whole_lines  # noqa: E402
from vp2_decomp_skeleton import image_word  # noqa: E402

ROUTINE = re.compile(r'VP2S_RESUMABLE(?:_GUARD_AT)?\((0x[0-9a-fA-F]+),"[^"]*",(?:0x[0-9a-fA-F]+,)?(0x[0-9a-fA-F]+|0)u?,(\w+)\)')
SITE = re.compile(r'\{(0x[0-9a-fA-F]+),(0x[0-9a-fA-F]+|0)(?:,(true|false))?\}')


# A generated function's header, of any kind the recompiler names.
HEAD = re.compile(r'^// [A-Za-z_]\w* \[0x', re.M)

def sources(generated, decomp):
    regenerated = {p.name for p in decomp.iterdir() if p.is_dir()} if decomp and decomp.is_dir() else set()
    paths = [p for p in sorted(generated.glob('*/*.cpp')) if p.parent.name not in regenerated]
    if regenerated:
        paths += sorted(decomp.glob('*/*.cpp'))
    return paths


_BODIES = {}


def _index(paths):
    """Every generated body by address, read once: (path, text, start, header start)."""
    key = tuple(paths)
    if key not in _BODIES:
        index = {}
        for path in paths:
            text = path.read_text(errors='replace')
            head = -1
            heads = [h.start() for h in HEAD.finditer(text)]
            k = 0
            for m in re.finditer(r'^static void body_0x([0-9a-f]+)\(', text, re.M):
                while k < len(heads) and heads[k] < m.start():
                    head = heads[k]
                    k += 1
                index.setdefault(int(m[1], 16), []).append((path, text, m.start(), head))
        _BODIES[key] = index
    return _BODIES[key]


def generated_body(paths, address):
    for path, text, start, head in _index(paths).get(address, []):
        rng = re.match(r'// [A-Za-z_]\w* \[0x([0-9a-f]+), 0x([0-9a-f]+)\)', text[head:]) if head >= 0 else None
        end = text.find('\n}\n', start)
        yield path, text[start:end], (int(rng[1], 16), int(rng[2], 16)) if rng else None


def expected_sites(body, span, direct, read_word=None):
    sites, table_targets = {}, set()
    lines = body.splitlines()
    for index, line in enumerate(lines):
        # A jump through a table (vp2_decomp_lift.jump_table): the thread may run on from any of its targets.
        if read_word and span and JUMP_REGISTER.match(line):
            table = jump_table(lines, index, read_word, span[0], span[1])
            if table:
                for t in table[1]:
                    table_targets.add(t)
        ra = re.search(r'BZ_D\(31\) = 0x([0-9a-f]+)ull;', line)
        if ra and 'checkpoint' in line:
            call = re.search(r'checkpoint\(rdram, ctx, rt, 8, (0x[0-9a-f]+u|target)\)', line)
            target = 0 if not call or call[1] == 'target' else int(call[1][:-1], 16)
            sites[int(ra[1], 16)] = target
            if re.search(r'return; vp2_\w+\(rdram, ctx, rt\);', line):
                direct.add(int(ra[1], 16))
        for loop in re.finditer(r'checkpoint\(rdram, ctx, rt, 32, 0x([0-9a-f]+)u\)\) return; goto L_', line):
            pc = int(loop[1], 16)
            if span and span[0] <= pc < span[1]:
                sites.setdefault(pc, 0)   # a loop head may also be a call's return address: that call's callee stands
    for t in table_targets:
        sites.setdefault(t, 0)   # a case label may also be a call's return address: that call's callee stands
    return sites


def main():
    args = sys.argv[1:]
    decomp = None
    if '--decomp' in args:
        i = args.index('--decomp')
        decomp = Path(args[i + 1]) if args[i + 1] else None
        del args[i:i + 2]
    generated, source = Path(args[0]), Path(args[1])
    paths = sources(generated, decomp)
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
            declared_direct = {int(s[1], 16) for s in SITE.finditer(table[1]) if s[3] == 'true'}
            bodies = list(generated_body(paths, address))
            # Overlays share addresses: the routine's module is the one whose first instruction is the guard word's.
            match = [b for b in bodies if f'0x{address:x}' in b[1]]
            if not match:
                print(f'0x{address:06x}: no generated body')
                failed += 1
                continue
            problems = None
            for gpath, body, span in match:
                direct = set()
                module = gpath.parent.name
                if (module, address) in WHOLE:          # cut by the recompiler, lifted as the one function it is
                    lines, end = whole_lines(gpath.parent.parent, module, address)
                    body, span = '\n'.join(lines), (address, end)
                expected = expected_sites(body, span, direct,
                                          lambda a, module=module: image_word(generated.parent / 'images', module, a))
                # A loop back to the routine's first instruction (a jump to its entry, prologue and all): resuming
                # there is running it from the top, which every routine does; no site to declare.
                if address in expected and address not in declared:
                    del expected[address]
                if expected == declared and direct == declared_direct:
                    problems = []
                    break
                if expected == declared:
                    found = [f'{gpath.parent.name}: direct flag differs at '
                             f'{[hex(x) for x in sorted(direct ^ declared_direct)]} (direct here: {[hex(x) for x in sorted(direct & set(declared))]})']
                    problems = found if problems is None else problems + found
                    continue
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
