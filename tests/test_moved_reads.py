"""Port code reads and writes game data through vp2s::guestBytes (bozo/decomp/guest_bytes.h): the game's records and heap
objects live outside guest RAM, and Runtime::memory.hostPointer sees only filler where they were. Code written for `main`
does not know that (issue #32's cloth, merged on 2026-12-28, read filler). A line that means guest RAM itself says "raw RAM".
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
bad = [f'{f.relative_to(ROOT).as_posix()}:{n}: {line.strip()[:150]}'
       for f in sorted([*(ROOT / 'bozo').glob('*.cpp'), *(ROOT / 'bozo').glob('*.h')])
       for n, line in enumerate(f.read_text(encoding='utf-8').splitlines(), 1)
       if 'hostPointer(' in line and 'raw RAM' not in line]
print('\n'.join(bad) or 'every read goes through guestBytes')
sys.exit(bool(bad))
