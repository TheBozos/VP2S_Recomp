#!/usr/bin/env python3
"""The function maps the BozoEngine build reads, kept in the repository (recomp/maps/<module>.map) so a player's build
from their own disc needs no Ghidra and no PS2Recomp analyser.

They are addresses and names only (no byte of the game): for each module, Ghidra's function list (start, end, its
size column, its name when not FUN_/entry_ + the start), the SDK functions' names (the analyser's stub list) and the
old entry finder's extra entry points. tools/vp2_bozo_prepare.py reads them as the files the old pipeline wrote:
<build>/ghidra/export/<module>_functions.csv, <build>/sdk/<module>.toml (its stubs list only) and
<build>/entries/<module>.txt, which "install" writes byte for byte as they were.

Each map names the SHA-256 of the wrapped module (<build>/elf/<module>.elf) it was made for; "install" refuses a module
whose image differs (another disc, or a module extracted differently).

  tools/vp2_function_maps.py export  [--build build_usa] [--out recomp/maps]      (developer: from the old pipeline)
  tools/vp2_function_maps.py install [--build <build>]   [--maps recomp/maps]    (player build, before prepare)
  tools/vp2_function_maps.py check   [--build build_usa] [--maps recomp/maps]    (install into a scratch tree, compare)
"""
import argparse
import csv
import hashlib
import io
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STUBS = re.compile(r'^stubs\s*=\s*\[(.*?)\]', re.M | re.S)
STUB = re.compile(r'"([^"@]+)@(0x[0-9a-fA-F]+)"')


def implicit(prefix, start):
    return f'{prefix}{start:08x}'


def export_one(build: Path, name: str) -> str:
    image = (build / 'elf' / f'{name}.elf').read_bytes()
    lines = [f'# VP2S function map {name}: elf sha256 {hashlib.sha256(image).hexdigest()}']
    with (build / 'ghidra' / 'export' / f'{name}_functions.csv').open(newline='') as stream:
        rows = list(csv.reader(stream))
    if rows[0] != ['Name', 'Start', 'End', 'Size']:
        raise SystemExit(f'{name}: unexpected CSV header {rows[0]}')
    for fn, start, end, size in rows[1:]:
        s, e = int(start, 16), int(end, 16)
        if start != f'0x{s:08X}' or end != f'0x{e:08X}':
            raise SystemExit(f'{name}: unexpected address format {start} {end}')
        tag = '' if fn == implicit('FUN_', s) else '@' if fn == implicit('entry_', s) else ' ' + fn
        if tag and tag != '@' and (' ' in fn or not fn):
            raise SystemExit(f'{name}: name with a space: {fn!r}')
        lines.append(f'f {s:x} {e:x} {size}{" @" if tag == "@" else tag}')
    toml = (build / 'sdk' / f'{name}.toml').read_text()
    match = STUBS.search(toml)
    for stub, address in STUB.findall(match[1] if match else ''):
        if address != f'0x{int(address, 16):08X}':
            raise SystemExit(f'{name}: unexpected stub address {address}')
        lines.append(f's {int(address, 16):x} {stub}')
    entries = build / 'entries' / f'{name}.txt'
    if entries.exists():
        lines.append('entries')
        text = entries.read_text()
        for line in text.splitlines():
            lines.append(f'e {int(line, 16):x}')
        if text and not text.endswith('\n'):
            raise SystemExit(f'{name}: entries without a final newline')
    return '\n'.join(lines) + '\n'


def install_one(build: Path, name: str, text: str, check_image=True):
    lines = text.splitlines()
    head = re.fullmatch(r'# VP2S function map (\S+): elf sha256 ([0-9a-f]{64})', lines[0])
    if not head or head[1] != name:
        raise SystemExit(f'{name}: not a function map')
    if check_image:
        image = (build / 'elf' / f'{name}.elf').read_bytes()
        if hashlib.sha256(image).hexdigest() != head[2]:
            raise SystemExit(f'{name}: this module differs from the one the map was made for (another disc?)')
    rows, stubs, entries, has_entries = [['Name', 'Start', 'End', 'Size']], [], [], False
    for line in lines[1:]:
        if line == 'entries':
            has_entries = True
            continue
        kind, rest = line.split(' ', 1)
        if kind == 'f':
            parts = rest.split(' ', 3)
            s, e, size = int(parts[0], 16), int(parts[1], 16), parts[2]
            fn = implicit('FUN_', s) if len(parts) == 3 else implicit('entry_', s) if parts[3] == '@' else parts[3]
            rows.append([fn, f'0x{s:08X}', f'0x{e:08X}', size])
        elif kind == 's':
            address, stub = rest.split(' ', 1)
            stubs.append(f'  "{stub}@0x{int(address, 16):08X}",')
        elif kind == 'e':
            entries.append(f'0x{int(rest, 16):08x}\n')
        else:
            raise SystemExit(f'{name}: unknown map line {line!r}')
    out = io.StringIO(newline='')
    csv.writer(out).writerows(rows)
    (build / 'ghidra' / 'export').mkdir(parents=True, exist_ok=True)
    (build / 'ghidra' / 'export' / f'{name}_functions.csv').write_bytes(out.getvalue().encode())
    (build / 'sdk').mkdir(parents=True, exist_ok=True)
    (build / 'sdk' / f'{name}.toml').write_text('# SDK names from recomp/maps (tools/vp2_function_maps.py)\nstubs = [\n'
                                               + ''.join(s + '\n' for s in stubs) + ']\n')
    if has_entries:
        (build / 'entries').mkdir(parents=True, exist_ok=True)
        (build / 'entries' / f'{name}.txt').write_text(''.join(entries))


def modules(build: Path):
    return sorted(p.stem for p in (build / 'elf').glob('*.elf'))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('command', choices=['export', 'install', 'check'])
    ap.add_argument('--build', type=Path, default=ROOT / 'build_usa')
    ap.add_argument('--maps', '--out', dest='maps', type=Path, default=ROOT / 'recomp' / 'maps')
    a = ap.parse_args()
    if a.command == 'export':
        a.maps.mkdir(parents=True, exist_ok=True)
        names = modules(a.build)
        for name in names:
            (a.maps / f'{name}.map').write_text(export_one(a.build, name), newline='\n')
        stale = {p.stem for p in a.maps.glob('*.map')} - set(names)
        for name in stale:
            (a.maps / f'{name}.map').unlink()
        print(f'{len(names)} maps written to {a.maps}, {len(stale)} removed')
    elif a.command == 'install':
        names = modules(a.build)
        missing = [n for n in names if not (a.maps / f'{n}.map').exists()]
        if missing:
            raise SystemExit(f'no function map for {", ".join(missing[:8])}')
        for name in names:
            install_one(a.build, name, (a.maps / f'{name}.map').read_text())
        print(f'{len(names)} function maps installed')
    else:
        bad = 0
        with tempfile.TemporaryDirectory() as tmp:
            scratch = Path(tmp)
            for name in modules(a.build):
                install_one(scratch, name, (a.maps / f'{name}.map').read_text(), check_image=False)
                pairs = [(f'ghidra/export/{name}_functions.csv', None), (f'entries/{name}.txt', None)]
                for rel, _ in pairs:
                    mine, theirs = scratch / rel, a.build / rel
                    if mine.exists() != theirs.exists() or (mine.exists() and mine.read_bytes() != theirs.read_bytes()):
                        print(f'{name}: {rel} differs'); bad += 1
                want = STUB.findall((STUBS.search((a.build / 'sdk' / f'{name}.toml').read_text()) or [None, ''])[1])
                got = STUB.findall(STUBS.search((scratch / 'sdk' / f'{name}.toml').read_text())[1])
                if want != got:
                    print(f'{name}: SDK stubs differ'); bad += 1
        print('maps reproduce the old pipeline\'s files' if not bad else f'{bad} differences')
        return 1 if bad else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())
