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


def picture(data):
    """Whether the port converts this FIS file's texture from RAM: the formats bozo/native_fis_convert.cpp reads."""
    import vp2_textures
    at = 0x10 + struct.unpack_from('<I', data, 0x1c)[0]
    try:
        result, _ = vp2_textures.convert(data, at)
    except Exception:
        return False
    return result is not None and result[2] in (0, 0x13, 0x14)


def model(data):
    """Whether the port converts this RMAC model from RAM (bozo/native_mesh_convert.cpp: the meshes as
    tools/vp2_meshes.py reads them, every one; bozo/native_fis_convert.cpp: each picture it holds)."""
    import vp2_meshes
    found, meshes = data.find(b'FPS\0'), 0
    while found >= 0:
        model = found + 0x10
        if model + 0x60 > len(data):
            return False
        n, = struct.unpack_from('<I', data, model + 0x34)
        at = model + 0x60
        for _ in range(min(n, 4096)):
            w0, = struct.unpack_from('<I', data, at)
            size, = struct.unpack_from('<h', data, at + 4)
            if (w0 >> 24) & 0x6F != 0x6D or size <= 0:
                break
            if vp2_meshes.convert(data, at, size)[0] is None:
                return False
            meshes += 1
            at += size
        found = data.find(b'FPS\0', found + 4)
    pictures = [p for p in range(len(data)) if data.startswith(b'FIS\0', p)] if b'FIS\0' in data else []
    return meshes > 0 and all(picture(data[p:]) for p in pictures)


def other_based(i):
    """(file, [(chain, usa chain, mask), ...]) when the other disc changes file i's text (else None). Each triple names
    one of the other disc's chains that is not text and the USA chain that takes its place: the USA chain with the same
    parts (kinds, and sizes where they can be matched; discs order some chains differently: French file 1481 has its
    text before a picture the USA disc has after it). mask 0: the whole chain; else the chain is rebuilt from the other
    disc's mcps chunks and the USA chunks of the parts in mask (bit = part; bit 15: every part from 15 on). The USA bytes must fit in the other disc's
    chain slot (up to the next chain), so the file keeps its layout; a file where one does not takes usa_based()."""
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
        # Parts kept from the other disc: its text, and its pictures that differ from the USA ones (title menu, chapter
        # titles, place cards; the port converts them from RAM, bozo/native_fis_convert.cpp), only where the chain keeps
        # its USA place (file 1481 orders its chains differently: kept French, the chapter 2 opening scene hung).
        # The title menu's words are pictures inside its model (file 10's RMAC, and the FAS that animates it): a
        # differing RMAC is kept when the port converts all of it, with its FAS.
        pairs = list(zip(parts, parts_of(r)))
        keep = [x[:8] == b'mcps2lib' or (x != y and r == k and (x[:4] == b"FIS\0" and picture(x) or x[:4] == b'RMAC' and model(x)))
                for x, y in pairs]
        if any(k_ and x[:4] == b'RMAC' for k_, (x, _) in zip(keep, pairs)):
            keep = [k_ or (x[:4] == b'FAS\0' and x != y) for k_, (x, y) in zip(keep, pairs)]
        # The mask has 16 bits: bit 15 stands for every part from 15 on (the title menu file 641 has 56), so those
        # are all from the USA; text there could not be kept.
        if not all(keep):
            if any(x[:8] == b'mcps2lib' for x in parts[15:]):
                return None
            keep = keep[:15] + [False] * len(keep[15:])
        if all(keep):
            text = True
            continue
        if not any(keep):
            if ub - ua > slot:
                return None
            swaps.append((k, r, 0))
            continue
        text = True
        mask, size = 0, 0
        for j, (mine, theirs) in enumerate(zip(chunk_sizes(o, a), chunk_sizes(u, ua))):
            if not keep[j]:
                mask |= 1 << min(j, 15)
            size = (size + (mine if keep[j] else theirs)[1] + 3) & ~3
        if size > slot:
            return None
        swaps.append((k, r, mask))
    return (i, swaps) if text else None


USA_BASED = 0xffff   # mask of a triple whose file is the USA one with the other disc's text chain laid in


def usa_based(i, u, o):
    """The USA file with the other disc's text: (file, [(chain, usa chain, USA_BASED), ...]), each of the other disc's
    text chains (all parts mcps) laid over the USA one of the same rank among them, when every one fits in it (the USA
    file's layout, pictures and offsets stay). For files whose chains the discs order differently (French file 1481
    keeps its 'CHAPITRE' title text before a picture the USA disc has after it: served whole, the chapter 2 opening
    scene hung)."""
    cu, co = chains(u), chains(o)

    def texts(b, c):
        out = []
        for k, (a, e) in enumerate(c):
            try:
                parts = slz.decompress_chain(b, a, slz.SLE_KEY)
            except Exception:
                return None
            if parts and all(p[:8] == b'mcps2lib' for p in parts):
                out.append((k, e - a, len(parts)))
        return out
    tu, to = texts(u, cu), texts(o, co)
    if not tu or tu is None or to is None or len(tu) != len(to):
        return None
    triples = []
    for (r, ulen, un), (k, olen, on) in zip(tu, to):
        if un != on or olen > ulen:
            return None
        if u[cu[r][0]:cu[r][1]] != o[co[k][0]:co[k][1]]:
            triples.append((k, r, USA_BASED))
    return (i, triples) if triples else None


def text_file(i):
    """other_based(i), else usa_based(i) (see both)."""
    found = other_based(i)
    if found is not None or i >= len(TU) or i >= len(TO) or not TO[i][1]:
        return found
    u, o = read(USA, TU, i), read(OTHER, TO, i)
    return usa_based(i, u, o) if u != o else None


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
             '// Each file: file, n, then n triples (chain rank, USA chain rank, part mask: 0 the whole chain, else the parts from the USA; bit 15: parts 15 on; 0xffff: the USA file with the other disc text chain laid over the USA chain).',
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
