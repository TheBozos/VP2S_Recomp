"""Regenerate only the modules that have decompiled-routine overrides (tools/vp2_bozo.py DECOMP_OVERRIDES) into a
private folder, beside a shared generated tree (build_usa/bozo) that other builds use and that is left as it is.

    vp2_decomp_generate.py --data build_usa/bozo --out build_usa/bozo_decomp_gen --recomp <bozo-recomp>

Writes <out>/<module>/ (same file names and count as the shared tree) and <out>/vp2_bozo_images.h (the shared header,
with kind-2 externals left to the port). A build takes them with -DVP2S_DECOMP_GENERATED=<out>. Each module is first
regenerated without the overrides and compared with the shared tree: a different recompiler would change more than
the call sites, and is refused.
"""
import os
import argparse
import filecmp
import re
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(os.path.abspath(__file__)).parent))
from vp2_bozo import decomp_overrides  # noqa: E402

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--data', type=Path, required=True)
p.add_argument('--out', type=Path, required=True)
p.add_argument('--recomp', type=Path, required=True)
p.add_argument('--extra', type=Path, help='more overrides, lines "module 0xADDR" (a census probe build, '
               'tools/vp2_decomp_census.py --overrides)')
a = p.parse_args()

images, shared = a.data / 'images', a.data / 'generated'
a.out.mkdir(parents=True, exist_ok=True)


# Routines of mod001 that stay drafts (their handler feeds the renderer, or rounds its own way): first address to the next
# routine's. The handler does their vector work, so their retired sites stay out as in the shared tree: with them in, the
# work was done twice, and it showed in the frame's time (town, battles).
DRAFTS_WITH_HANDLER = ((0x1fbe60, 0x1fc030), (0x1fc9e0, 0x1fe9c0), (0x2120a0, 0x212950), (0x2151d0, 0x2153a0),
                       (0x2370a0, 0x2372f0), (0x239ce0, 0x239e00), (0x248fc0, 0x249270))


def generate(name, externals, target, whole=False):
    count = len(list((shared / name).glob(f'vp2_{name}_[0-9][0-9][0-9].cpp')))
    cmd = [str(a.recomp), str(images / f'{name}.elf'), str(target), '--prefix', f'vp2_{name}',
           '--symbol-prefix', f'vp2_{name}_', '--files', str(count), '--externals', str(externals),
           '--entries', str(images / f'{name}.entries'), '--no-comments']
    # The patches the shared tree was generated with: <module>.native.patches (the main image's adaptations plus
    # retired sites, or an overlay's), else main.patches.
    patches = images / f'{name}.native.patches'
    if not patches.exists():
        patches = images / f'{name}.patches'
    if whole and name == 'mod001':
        # The shared tree leaves out the retired sites (vp2_bozo.py retire_sites: vector instructions whose native
        # handlers only skipped them). A routine lifted from that would lack them for good, so here they stay.
        text = (Path(os.path.abspath(__file__)).parents[1] / 'bozo/native_retired_sites.h').read_text(encoding='utf-8')
        retired = {int(v, 16) for v in re.findall(r'0x([0-9a-f]+)', text[text.index('kRetiredSites[]={'):])}
        retired = {x for x in retired if not any(a <= x < b for a, b in DRAFTS_WITH_HANDLER)}
        kept = [l for l in patches.read_text().splitlines() if int(l.split()[0], 16) not in retired]
        # The first 353 (before '// trigSite') run as the instructions they are: their routines were proven that way.
        # The later ones stay native sites, as they were: a handler beside them reads what it left in the context (its
        # c->pc), which the vector instruction itself would write over (21510c, 216398).
        # (...but not in DRAFTS_WITH_HANDLER: see there.)
        again = {int(v, 16) for v in re.findall(r'0x([0-9a-f]+)', text[text.index('// trigSite'):])} & retired
        listed = externals.read_text()
        have = {int(l.split()[1], 16) for l in listed.splitlines() if l.startswith('native ')}
        externals.write_text(listed + ''.join(f'native 0x{x:x}\n' for x in sorted(again - have)))
        patches = a.out / f'{name}.patches'
        patches.write_text(''.join(l + '\n' for l in kept))
        if not kept:
            patches.unlink()
    if patches.exists():
        cmd += ['--patches', str(patches)]
    run = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if run.returncode:
        sys.exit(f'{name}: bozo-recomp failed\n' + run.stdout.decode(errors='replace')[-3000:])


def same_tree(x, y):
    c = filecmp.dircmp(x, y)
    return not (c.left_only or c.right_only or c.diff_files or c.funny_files)


overrides = decomp_overrides()
if a.extra:
    for line in a.extra.read_text().split('\n'):
        if line.strip():
            module, address = line.split()[:2]
            overrides.setdefault(module, [])
            if int(address, 16) not in overrides[module]:
                overrides[module].append(int(address, 16))

for name in sorted(overrides):
    plain = a.out / '_plain' / name
    shutil.rmtree(plain, ignore_errors=True)
    generate(name, images / f'{name}.externals', plain)
    if not same_tree(plain, shared / name):
        sys.exit(f'{name}: this recompiler does not reproduce the shared generated code; regenerate the whole tree')
    externals = a.out / f'{name}.externals'
    externals.write_text((images / f'{name}.externals').read_text() +
                         ''.join(f'override 0x{x:x}\n' for x in overrides[name]))
    generate(name, externals, a.out / name, whole=True)
    # The recompiler sends a call (jal) of an overridden routine through the call table, but a run on into it (a jump,
    # a fall through: a this-adjusting thunk, a split-off piece) stays a direct C++ call, which skips the override (the
    # thunk gap_entry 44a710 ran the recompiled 44a540 over the moved field manager). Those go through the table too.
    wanted = set(overrides[name])
    run_on = re.compile(rf'\bvp2_{name}_\w+?_0x([0-9a-f]+)\(rdram, ctx, rt\);')
    rewritten = [0]
    for path in (a.out / name).glob('*.cpp'):
        text = path.read_text()
        def table(m):
            if int(m[1], 16) not in wanted:
                return m[0]
            rewritten[0] += 1
            return f'bozo_call_indirect(rdram, ctx, rt, 0x{m[1]}u);'
        new = run_on.sub(table, text)
        if new != text:
            path.write_text(new)
    print(f'{name}: regenerated with {len(overrides[name])} overrides, {rewritten[0]} run-ons through the table')
shutil.rmtree(a.out / '_plain', ignore_errors=True)

header = (shared / 'vp2_bozo_images.h').read_text()
old = 'if(externals[i].kind!=1)throw'
if 'kind==2)continue' not in header:
    if header.count(old) != 1:
        sys.exit('vp2_bozo_images.h: its external check is not the expected one')
    header = header.replace(old, 'if(externals[i].kind==2)continue;   // a decompiled routine (bozo/decomp/): the port binds it\n'
                                 '            ' + old)
(a.out / 'vp2_bozo_images.h').write_text(header)
# The regenerated modules: CMake picks their files at configure time, and reconfigures when this list changes (a new
# work list brings new modules: the enemy overlays came in with the battle lists and were built from the shared tree
# until a reconfigure). Written only when it changes, so an unchanged set does not reconfigure.
listing = ''.join(f'{name}\n' for name in sorted(overrides))
if not (a.out / 'modules.txt').exists() or (a.out / 'modules.txt').read_text() != listing:
    (a.out / 'modules.txt').write_text(listing)
print(f'wrote {a.out}')
