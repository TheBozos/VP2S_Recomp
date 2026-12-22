"""Writes bozo/decomp/modules/overlays.txt: every routine of the overlay modules that no other list has. The overlays
share addresses and often code: a routine another module has byte for byte at the same address (with the same jump
tables) is listed as `module 0xADDR = that module`: overridden there too, but lifted once, its guard telling the group.

    vp2_decomp_overlays.py <generated dir>
"""
import hashlib
import re
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from vp2_decomp_lift import JUMP_REGISTER, jump_table  # noqa: E402
from vp2_decomp_skeleton import _module_bodies, ends_in_return, function_end, guard_pair, guard_place, image_word, image_words  # noqa: E402

REPO = Path(__file__).resolve().parent.parent
OUT = REPO / 'bozo/decomp/modules/overlays.txt'


def main():
    generated = Path(sys.argv[1])
    images = generated.parent / 'images'
    have = defaultdict(set)
    for path in [*(REPO / 'bozo/decomp').glob('*.txt'), *(REPO / 'bozo/decomp/modules').glob('*.txt')]:
        if path != OUT and path.name != 'names.txt':
            for line in path.read_text(encoding='utf-8').splitlines():
                if m := re.match(r'(main|mod\d+)\s+0x([0-9a-f]+)', line):
                    have[m[1]].add(int(m[2], 16))
    whole = {p.stem for p in OUT.parent.glob('*.txt')}

    def key(module, address):
        lines, end = _module_bodies(generated / module)[address]
        tables = [jump_table(lines, i, lambda a: image_word(images, module, a), address, end)
                  for i, line in enumerate(lines) if JUMP_REGISTER.match(line)]
        text = re.sub(r'\bvp2_\w+?_(0x[0-9a-f]+)\(', r'\1(', '\n'.join(lines[1:]))
        return ((address, end, image_words(images, module, address, end)),
                hashlib.sha256((text + repr(tables)).encode()).digest())

    first = {}   # the bytes -> (module, the generated code)
    for module in sorted(have):
        if module != 'main' and (generated / module).is_dir():
            for address in sorted(have[module]):
                if address in _module_bodies(generated / module):
                    code, text = key(module, address)
                    first.setdefault(code, (module, text))
    modules = sorted(p.stem for p in images.glob('*.elf') if (generated / p.stem).is_dir())
    out, left, lifted, copies = [], [], 0, 0
    for folder in sorted(p for p in generated.iterdir() if p.is_dir() and p.name not in whole):
        module = folder.name
        for address in sorted(_module_bodies(folder)):
            if address in have[module]:
                continue
            code, text = key(module, address)
            if code in first:
                other, seen = first[code]
                if seen != text:
                    left.append(f'# {module} 0x{address:x}: the bytes of {other}\'s, but not its jump tables')
                else:
                    out.append(f'{module} 0x{address:x} = {other}')
                    copies += 1
                continue
            words = code[2]
            if not any(words):
                left.append(f'# {module} 0x{address:x}: padding, no code')
                continue
            # A longer routine that starts with these very words cannot be told from this one.
            longer = [] if ends_in_return(words) else [m for m in modules if m != module and image_word(images, m, address) == words[0]
                      and image_words(images, m, address, code[1]) == words
                      and function_end(generated, m, address) != code[1]]
            if longer:
                left.append(f'# {module} 0x{address:x}: the first words of a longer routine of {longer[0]}')
                continue
            try:
                guard_place(images, module, address, code[1])
            except SystemExit:
                try:
                    guard_pair(images, module, address, code[1])
                except SystemExit:
                    left.append(f'# {module} 0x{address:x}: no two of its words tell it from the other modules')
                    continue
            first[code] = (module, text)
            out.append(f'{module} 0x{address:x}')
            lifted += 1
    OUT.write_text('\n'.join(['# The overlay modules (tools/vp2_decomp_overlays.py): every routine the other lists leave; `= module`: a copy.',
                              *left, *out]) + '\n', newline='\n')
    print(f'{lifted} to lift, {copies} copies, {len(left)} left recompiled')


if __name__ == '__main__':
    main()
