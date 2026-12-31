"""The decompiled game's code, made from the generated code of the player's own disc: every step in order, into one folder.

    vp2_bozo_decomp.py --data build_usa/bozo --recomp <bozo-recomp> --out build_usa/bozo_decomp_gen [--jobs 4]

1. overrides: the modules with decompiled routines, generated again with those calls through the call table;
2. lists:     the drafts (the generated code as resumable C++ routines) of the work lists (bozo/decomp/*.txt), in <out>/lists/decomp
              beside a copy of the routines written by hand, and in <out>/pieces to compile;
   modules:   those of whole modules;
3. clean:     the drafts as plain C++ with the names of tools/vp2_clean_*.txt and bozo/decomp/*.txt;
4. records:   the same with the game's records as structures: what a build compiles (VP2S_DECOMP_GENERATED=<out>).

tools/vp2_bozo.py runs it in a player's build. Steps are left out while nothing they read has changed (<out>/build.stamp).
Beside a development tree (relifting some modules, caches between runs) the steps' own tools are run instead."""
import os
import argparse
import hashlib
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

# A work list, the file of its drafts, its link function (bozo/decomp/install.cpp).
LISTS = [('field_manager', 'lifted_field', 'linkLiftedField'), ('event_ops', 'lifted_events', 'linkLiftedEvents'),
         ('block_readers', 'lifted_readers', 'linkLiftedReaders'), ('story_accessors', 'lifted_story', 'linkLiftedStory'),
         ('moved_accessors', 'lifted_moved', 'linkLiftedMoved'), ('battle_core', 'lifted_battle_core', 'linkLiftedBattleCore'),
         ('battle_enemies', 'lifted_battle_enemies', 'linkLiftedBattleEnemies')]
# abspath, not resolve(): see tools/vp2_bozo.py (folders with accents are built through junctions with plain names).
ROOT = Path(os.path.abspath(__file__)).parents[1]
TOOLS = ROOT / 'tools'


def inputs(data, recomp):
    """All the steps read: the tools and their lists, the hand-written routines, the images and the recompiler."""
    yield from sorted(p for p in TOOLS.glob('vp2_*') if p.suffix in ('.py', '.txt') and p.is_file())
    yield from sorted(p for p in (ROOT / 'bozo').rglob('*') if p.suffix in ('.cpp', '.h', '.txt') and p.is_file())
    yield from sorted(p for p in (data / 'images').iterdir() if p.is_file())
    yield recomp


def lift_lists(data, out, jobs):
    """The drafts of the work lists, several at a time (each a process of its own)."""
    into = out / 'lists/decomp'         # (the folder's name says which drafts are by hand: vp2_decomp_clean.py by_hand)
    into.mkdir(parents=True)
    for p in (ROOT / 'bozo/decomp').glob('*.cpp'):
        if not p.name.startswith('lifted'):
            shutil.copyfile(p, into / p.name)

    def lift(entry):
        words, name, link = entry
        return subprocess.run([sys.executable, str(TOOLS / 'vp2_decomp_lift.py'), str(data / 'generated'), '--decomp', str(out), '--list',
                               str(ROOT / f'bozo/decomp/{words}.txt'), '--skip-ported', '--link', link, '-o', str(into / f'{name}.cpp'),
                               '--pieces', str(out / 'pieces')]).returncode
    with ThreadPoolExecutor(jobs) as pool:
        return max(pool.map(lift, LISTS))


def stamp(data, recomp):
    h = hashlib.sha256()
    for p in inputs(data, recomp):
        h.update(p.name.encode() + b'\0' + hashlib.sha256(p.read_bytes()).digest())
    return h.hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--data', type=Path, required=True)
    p.add_argument('--recomp', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--jobs', type=int, default=4)
    a = p.parse_args()
    data, recomp, out = (Path(os.path.abspath(p)) for p in (a.data, a.recomp, a.out))
    mark = out / 'build.stamp'
    now = stamp(data, recomp)
    if mark.is_file() and mark.read_text() == now and (out / 'typed/records.h').is_file():
        print('decompiled code: unchanged')
        return
    # From nothing: a folder half made by a stopped build, or by an older version, leaves no file behind.
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    drafts = out / 'lifted'
    clean = ['vp2_decomp_clean.py', drafts, out / 'lists/decomp', '--images', data / 'images', '--cache', out / 'callers.pickle']
    steps = [('overrides', ['vp2_decomp_generate.py', '--data', data, '--out', out, '--recomp', recomp]),
             ('lists', None),
             ('modules', ['vp2_decomp_modules.py', data / 'generated', '--decomp', out, '--jobs', a.jobs]),
             # What callers read, in a process of its own: it takes 3.6 GB, given back before the next step's processes start.
             ('callers', [*clean, '--callers-only']),
             ('clean', [*clean, '-j', a.jobs, '-o', out / 'clean']),
             ('records', ['vp2_clean_records.py', out / 'clean', out / 'typed'])]
    for n, (name, command) in enumerate(steps):
        print(f'decompiled code: {name} ({n + 1}/{len(steps)})', flush=True)
        began = time.monotonic()
        if done := subprocess.run([sys.executable, TOOLS / command[0], *map(str, command[1:])]).returncode if command else \
                lift_lists(data, out, a.jobs):
            sys.exit(f'decompiled code: the step "{name}" failed ({done})')
        print(f'decompiled code: {name} took {time.monotonic() - began:.0f} s', flush=True)
    mark.write_text(now)


if __name__ == '__main__':
    main()
