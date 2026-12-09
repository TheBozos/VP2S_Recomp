"""Which disc files the language discs change the text of: bozo/native_language_files.h.

For each European disc given, every file that differs from the USA disc's is compared chain by chain (SLZ/SLE chains as
tools/extract.py finds them). A file is a text file when every chain that has no identical chain on the USA disc
decompresses to an mcps2lib text block, or when the file itself is a raw mcps2lib block. Those files are served from
the player's disc at run time (bozo/native_language.cpp); the other differing files (pictures, models, tables) are not.
Only file numbers are written: no game data.

    python tools/language_text_files.py USA.iso OTHER.iso [OTHER.iso ...]
"""
import argparse
import hashlib
import struct
import sys
from multiprocessing import Pool
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from extract import iso_root_files, plausible_header  # noqa: E402
from vp2_archives import read_toc  # noqa: E402
import slz  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'bozo' / 'native_language_files.h'
USA, OTHER, TU, TO = '', '', [], []


def read(path, toc, i):
    with open(path, 'rb') as f:
        f.seek(toc[i][0] * 2048)
        return f.read(toc[i][1] * 2048)


def chains(buf):
    out, p = [], 0
    while True:
        p = buf.find(b'SL', p)
        if p < 0:
            return out
        if buf[p + 2:p + 3] in (b'Z', b'E') and plausible_header(buf, p):
            q, ok = p, True
            while True:
                try:
                    m, _, c, _, nx = slz.HEADER.unpack_from(buf, q)
                except struct.error:
                    ok = False
                    break
                if m not in (b'SLZ', b'SLE') or q + 16 + c > len(buf):
                    ok = False
                    break
                if not nx:
                    break
                q += nx
            if ok:
                out.append((p, q + 16 + c))
                p = q + 16 + c
                continue
        p += 1


def chunk_sizes(buf, a):
    """Each chunk of the chain at a: (offset, 16 + compressed bytes)."""
    out, q = [], a
    while True:
        _, _, c, _, nx = slz.HEADER.unpack_from(buf, q)
        out.append((q, 16 + c))
        if not nx:
            return out
        q += nx


def text_file(i):
    """(file, [(chain, usa chain, mask), ...]) when the other disc changes file i's text (else None). Each triple names
    one of the other disc's chains that is not text and the USA chain that takes its place: the USA chain with the same
    parts (kinds, and sizes where they can be matched; discs order some chains differently: French file 1481 has its
    text before a picture the USA disc has after it). mask 0: the whole chain; else the chain is rebuilt from the other
    disc's mcps chunks and the USA chunks of the parts in mask (bit = part). The USA bytes must fit in the other disc's
    chain slot (up to the next chain), so the file keeps its layout; a file where one does not stays English."""
    if i >= len(TU) or i >= len(TO) or not TO[i][1]:
        return None
    u, o = read(USA, TU, i), read(OTHER, TO, i)
    if u == o:
        return None
    if o[:8] == b'mcps2lib':
        return i, []
    co = chains(o)
    if not co:
        return None
    cu = chains(u)
    mine_known = {hashlib.md5(o[a:b]).digest() for a, b in co}
    known = {hashlib.md5(u[a:b]).digest() for a, b in cu}
    free = [r for r, (a, b) in enumerate(cu) if hashlib.md5(u[a:b]).digest() not in mine_known]
    usa_parts = {}

    def parts_of(r):
        if r not in usa_parts:
            try:
                usa_parts[r] = slz.decompress_chain(u, cu[r][0], slz.SLE_KEY)
            except Exception:
                usa_parts[r] = None
        return usa_parts[r]

    swaps, text = [], False
    for k, (a, b) in enumerate(co):
        if hashlib.md5(o[a:b]).digest() in known:
            continue
        try:
            parts = slz.decompress_chain(o, a, slz.SLE_KEY)
        except Exception:
            return None
        if parts and all(p[:8] == b'mcps2lib' for p in parts):
            text = True
            continue
        if len(parts) > 16:
            return None
        # The USA chain with the same parts: mcps where this one has mcps, the same kind (first 4 bytes) elsewhere;
        # the most part sizes alike first, then the nearest rank.
        best = None
        for r in free:
            theirs = parts_of(r)
            if theirs is None or len(theirs) != len(parts):
                continue
            if any((x[:8] == b'mcps2lib') != (y[:8] == b'mcps2lib') or (x[:8] != b'mcps2lib' and x[:4] != y[:4])
                   for x, y in zip(parts, theirs)):
                continue
            alike = sum(len(x) == len(y) for x, y in zip(parts, theirs) if x[:8] != b'mcps2lib')
            score = (-alike, abs(r - k))
            if best is None or score < best[0]:
                best = (score, r)
        if best is None:
            return None
        r = best[1]
        free.remove(r)
        slot = (co[k + 1][0] if k + 1 < len(co) else len(o)) - a
        ua, ub = cu[r]
        if not any(p[:8] == b'mcps2lib' for p in parts):
            if ub - ua > slot:
                return None
            swaps.append((k, r, 0))
            continue
        text = True
        mask, size = 0, 0
        for j, (mine, theirs) in enumerate(zip(chunk_sizes(o, a), chunk_sizes(u, ua))):
            if parts[j][:8] != b'mcps2lib':
                mask |= 1 << j
            size = (size + (mine if not mask >> j & 1 else theirs)[1] + 3) & ~3
        if size > slot:
            return None
        swaps.append((k, r, mask))
    return (i, swaps) if text else None


def executable(path):
    with open(path, 'rb') as f:
        for name, lba, size in iso_root_files(f):
            if name == 'SYSTEM.CNF':
                f.seek(lba * 2048)
                text = f.read(size).decode('ascii', 'replace')
                boot = next(line for line in text.splitlines() if line.startswith('BOOT2'))
                return boot.split('\\')[-1].split(';')[0].strip()
    raise ValueError(f'{path}: no SYSTEM.CNF')


def init(usa, other):
    global USA, OTHER, TU, TO
    USA, OTHER = usa, other
    with open(usa, 'rb') as f:
        TU = read_toc(f)
    with open(other, 'rb') as f:
        TO = read_toc(f)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('usa')
    ap.add_argument('others', nargs='+')
    ap.add_argument('--jobs', type=int, default=3)
    args = ap.parse_args()
    if slz.SLE_KEY is None:
        sys.exit('the SLE key is needed (VP2S_SLE_KEY or build/sle_key.txt)')
    rows = []
    for other in args.others:
        exe = executable(other)
        init(args.usa, other)
        with Pool(args.jobs, initializer=init, initargs=(args.usa, other)) as pool:
            files = sorted(f for f in pool.imap(text_file, range(1, len(TO)), chunksize=8) if f)
        print(f'{exe}: {len(files)} text files, {sum(1 for _, s in files if s)} with USA chains slotted in')
        rows.append((exe, files))
    lines = ['// Generated by tools/language_text_files.py: the disc files whose text each language disc changes, and which of',
             '// their chains take the USA chain instead (file numbers and chain ranks only). Do not edit.',
             '// Each file: file, n, then n triples (chain rank, USA chain rank, part mask: 0 the whole chain, else the parts from the USA).',
             '#pragma once', '#include <cstdint>', '', 'namespace vp2s {',
             'struct LanguageTextFiles{const char *executable;const uint16_t *files;uint32_t count;};']
    for exe, files in rows:
        name = 'k' + exe.replace('_', '').replace('.', '')
        words = []
        for f, swaps in files:
            words += [f, len(swaps)]
            for k, r, mask in swaps:
                words += [k, r, mask]
        body = ','.join(map(str, words))
        lines.append(f'inline constexpr uint16_t {name}[]={{{body}}};')
    entries = ','.join('{"%s",k%s,%d}' % (exe, exe.replace('_', '').replace('.', ''), sum(2 + 3 * len(s) for _, s in files))
                       for exe, files in rows)
    lines += [f'inline constexpr LanguageTextFiles kLanguageTextFiles[]={{{entries}}};', '}', '']
    OUT.write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    print('wrote', OUT)


if __name__ == '__main__':
    main()
