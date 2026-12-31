"""Lifts whole modules (bozo/decomp/modules/<module>.txt: the routines the step lists leave) into the decomp build's
folder: <decomp>/lifted/<module>_NNN.cpp, some routines a file, and links.cpp, whose linkLiftedModules() keeps them all
in the static library. The drafts are built, not committed: the lists are the source. A file is written only when its
text changes, so a lift that changes nothing rebuilds nothing, and is lifted again only when what it is made from
changed (its list, its module's generated files, the hand-written routines, the lifter): <name>.stamp.

    vp2_decomp_modules.py <generated dir> --decomp <dir> [--jobs 4]
"""
import os
import argparse
import contextlib
import hashlib
import io
import multiprocessing
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import vp2_decomp_lift  # noqa: E402
import vp2_vu0_programs  # noqa: E402

REPO = Path(os.path.abspath(__file__)).parent.parent
PER_FILE = 120


def lift_file(job):
    generated, decomp, part, name, lines, stamp = job
    listed = part / f'{name}.txt'
    listed.write_text('\n'.join(lines) + '\n')
    fresh = part / f'{name}.new'
    log = io.StringIO()
    argv, sys.argv = sys.argv, ['lift', generated, '--decomp', decomp, '--list', str(listed), '--skip-ported',
                                '--link', f'linkLifted_{name}', '-o', str(fresh),
                                *(['--overlays'] if name.startswith('overlays_') else [])]
    try:
        with contextlib.redirect_stderr(log):
            vp2_decomp_lift.main()
    except SystemExit as e:
        if e.code:
            return name, f'{log.getvalue()}{e.code}', 0, True
    finally:
        sys.argv = argv
        listed.unlink()
    out = part / f'{name}.cpp'
    text = fresh.read_bytes()
    if not out.exists() or out.read_bytes() != text:
        out.write_bytes(text)
    fresh.unlink()
    lifted = len(re.findall(rb'^VP2S_(?:RESUMABLE|ROUTINE)(?:_GUARD_AT)?\(', text, re.M))
    (part / f'{name}.stamp').write_text(f'{stamp} {lifted}')
    return name, log.getvalue(), lifted, False


def digest(paths):
    h = hashlib.sha256()
    for path in paths:
        h.update(path.name.encode() + b'\0' + path.read_bytes())
    return h.hexdigest()


_modules = {}


def digest_module(a, name):
    if name not in _modules:
        _modules[name] = digest([*sorted((a.generated / name).glob('*.cpp')), *sorted((a.decomp / name).glob('*.cpp'))])
    return _modules[name]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('generated', type=Path)
    p.add_argument('--decomp', type=Path, required=True)
    p.add_argument('--jobs', type=int, default=4)
    a = p.parse_args()
    part = a.decomp / 'lifted'
    part.mkdir(parents=True, exist_ok=True)
    jobs, names, kept = [], [], 0
    common = digest([*sorted((REPO / 'tools').glob('vp2_decomp_*.py')), REPO / 'bozo/decomp/names.txt',
                     *sorted(p for p in (REPO / 'bozo/decomp').glob('*.cpp') if not p.name.startswith('lifted')
                             and p.name not in ('moved.cpp', 'install.cpp'))])
    for path in sorted((REPO / 'bozo/decomp/modules').glob('*.txt')):
        lines = [x for x in path.read_text().splitlines() if x.strip() and not x.startswith('#') and '=' not in x]
        for i in range(0, len(lines), PER_FILE):
            name, own = f'{path.stem}_{i // PER_FILE:03d}', lines[i:i + PER_FILE]
            module = ' '.join(digest_module(a, m) for m in sorted({x.split()[0] for x in own}))
            names.append(name)
            stamp = hashlib.sha256('\n'.join([common, module, *own]).encode()).hexdigest()
            old = part / f'{name}.stamp'
            was = old.read_text().split() if old.exists() and (part / f'{name}.cpp').exists() else ['', '0']
            if was[0] == stamp:
                kept += int(was[1])
            else:
                jobs.append((str(a.generated), str(a.decomp), part, name, own, stamp))
    with multiprocessing.Pool(a.jobs) as pool:
        results = pool.map(lift_file, jobs, chunksize=1)
    for name, log, lifted, failed in results:
        for line in log.splitlines():
            if 'by hand' in line and not line.startswith(f'{lifted} lifted, 0') and ' lifted, ' not in line or failed:
                print(f'{name}: {line}')
    for old in part.glob('*.cpp'):
        if old.stem not in ('links', 'vu0_programs') and old.stem not in names:
            old.unlink()
            (part / f'{old.stem}.stamp').unlink(missing_ok=True)
    vp2_vu0_programs.write(a.generated.parent / 'images' / 'mod001.elf', part / 'vu0_programs.cpp')
    links = ('// Written by tools/vp2_decomp_modules.py.\nnamespace vp2s::decomp {\n'
             + ''.join(f'void linkLifted_{n}();\n' for n in names) + 'void linkLiftedModules(){'
             + ''.join(f'linkLifted_{n}();' for n in names) + '}\n}\n')
    out = part / 'links.cpp'
    if not out.exists() or out.read_text() != links:
        out.write_text(links)
    print(f'{sum(r[2] for r in results)} routines of whole modules lifted, {kept} unchanged, {len(names)} files')
    return any(r[3] for r in results)


if __name__ == '__main__':
    sys.exit(main())
