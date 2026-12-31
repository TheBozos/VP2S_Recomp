"""Which disc files the language discs change the text of: bozo/native_language_files.h.

For each European disc given, every file that differs from the USA disc's is compared chain by chain (SLZ/SLE chains as
tools/extract.py finds them). A file is a text file when every chain that has no identical chain on the USA disc
decompresses to an mcps2lib text block, or when the file itself is a raw mcps2lib block. Those files are served from
the player's disc at run time (bozo/native_language.cpp); the other differing files (pictures, models, tables) are not.
Only file numbers are written: no game data.

    python tools/language_text_files.py USA.iso OTHER.iso [OTHER.iso ...]
"""
import argparse
import difflib
import hashlib
import math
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


def is_text(p):
    """An mcps2lib block with strings, or a font alone holding at least the USA system font's 95 glyphs (the European
    one: 224, with accents). The Japanese system font in file 8 has 13 glyphs where the USA code draws numbers and
    names with the 95 of ASCII: the USA one is kept."""
    if p[:8] != b'mcps2lib' or len(p) < 0x58:
        return False
    return struct.unpack_from('<I', p, 0x54)[0] > 0 or struct.unpack_from('<I', p, 0x34)[0] >= 95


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
        if parts and all(is_text(p) for p in parts):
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
        # A fan translation built on the USA disc (--list) keeps its other changed parts too where they keep their size
        # (chapter files 545..569: the place name in their area record), except map records (they carry a check of the
        # executable the fan build changed) and module packs (code: the USA code runs).
        keep = [is_text(x) or (x != y and r == k and (x[:4] == b"FIS\0" and picture(x) or x[:4] == b'RMAC' and model(x)
                                                      or FAN and len(x) == len(y) and x[:4] not in (b'MWo3', b'\0\0\0\0')))
                for x, y in pairs]
        if any(k_ and x[:4] == b'RMAC' for k_, (x, _) in zip(keep, pairs)):
            keep = [k_ or (x[:4] == b'FAS\0' and x != y) for k_, (x, y) in zip(keep, pairs)]
        # The mask has 16 bits: bit 15 stands for every part from 15 on (the title menu file 641 has 56), so those
        # are all from the USA; text there could not be kept.
        if not all(keep):
            if any(is_text(x) for x in parts[15:]):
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
    text chains (all parts mcps) laid over the USA one of the same rank among them, when every one fits in it or holds
    one part (bozo/native_language.cpp fitTextChain makes a longer one fit; the USA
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
            if parts and all(is_text(p) for p in parts):
                # one chunk of type 2: the game side can pack it tighter or lay it whole after the decode (fitTextChain),
                # which takes its unpacked size in memory
                out.append((k, e - a, len(parts), len(parts[0]) if len(parts) == 1 and b[a:a + 4] == b'SLZ\x02' else 0))
        return out
    tu, to = texts(u, cu), texts(o, co)
    if not tu or tu is None or to is None or len(tu) != len(to):
        return None
    triples = []
    for (r, ulen, un, usize), (k, olen, on, size) in zip(tu, to):
        # A longer one: at most half as much memory again (the Japanese save screen, file 652, takes 6 times the USA's).
        if un != on or (olen > ulen and not 0 < size <= usize * 3 // 2):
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


def mcps_strings(p):
    """An mcps2lib block's strings in id order: (control codes from 0x4000, bytes up to the closing 0). The id table at
    0x80 holds (id, offset) pairs, offsets from the string area at header +0x28; it ends at a zero pair or there."""
    base = struct.unpack_from('<I', p, 0x28)[0]
    table, at = [], 0x80
    while at + 8 <= base:
        k, off = struct.unpack_from('<II', p, at)
        if k == 0 and off == 0 and table:
            break
        table.append(off)
        at += 8
    out = []
    for off in table:
        s, j, codes = p[base + off:base + off + 4096], 0, []
        while j < len(s):
            b = s[j]
            if b & 0x80:
                if j + 1 >= len(s):
                    break
                c = (b & 0x7f) | (s[j + 1] << 7)
                j += 2
                if c >= 0x4000:
                    codes.append(c)
            else:
                j += 1
                if b == 0:
                    break
        out.append((tuple(codes), s[:j]))
    return out


def string_score(a, b):
    """How alike a USA string and the other disc's are: equal bytes (names left untranslated), equal control codes
    (line breaks aside: each language wraps its own), equal first code, then length (European text runs ~15% longer)."""
    if a[1] == b[1]:
        return 5
    ca, cb = tuple(c for c in a[0] if c != 0x4000), tuple(c for c in b[0] if c != 0x4000)
    base = 2 if ca == cb else 0 if (a[0][:1] == b[0][:1]) else -2
    return base - min(2, abs(math.log((len(b[1]) + 4) / (len(a[1]) + 4) / 1.15)))


REMOVED = 0x8000   # a block's count flag: USA strings the other disc lacks (else: other disc strings the USA lacks)


def id_blocks(u, o):
    """Where the other disc's strings stop pairing with the USA ids, or None when they pair already: [(USA id, other
    id, count | REMOVED?, stretch), ...]. The game's code (USA modules) asks for strings by id: French file 652 (the save
    screen) adds 5 memory card messages after id 21, so every later id named the string 5 before it ('Chapter' showed
    a message); French file 89 (Villnore) has no 'Lady' (USA id 122), so the names after it named the next one.
    Strings with equal bytes (names left untranslated, empty ones) pair first; each stretch between them whose two
    sides differ in count holds one block, placed where the strings on both sides of it pair best; in a stretch of
    strings that all have one shape (Villnore's name labels: the lengths of Girl / Boy / Lady against Fille / Garcon say
    nothing) the block goes last, before the string that pairs again. stretch: how many strings the stretch held (the
    European discs share one layout: the language whose stretch is the shortest places it for all, see main)."""
    U, O = mcps_strings(u), mcps_strings(o)
    if len(U) == len(O):
        return None
    blocks = []
    ops = difflib.SequenceMatcher(None, [s for _, s in U], [s for _, s in O], autojunk=False).get_opcodes()
    for tag, a0, a1, b0, b1 in ops:
        n, m = a1 - a0, b1 - b0
        if tag == 'equal' or n == m:
            continue
        shapes = {tuple(c for c in x[0] if c != 0x4000) for x in U[a0:a1] + O[b0:b1]}
        last = len(shapes) == 1
        if n < m:   # added: other strings b0+p .. b0+p+d-1
            d = m - n
            pre, suf = [0.0] * (n + 1), [0.0] * (n + 2)
            for k in range(n):
                pre[k + 1] = pre[k] + string_score(U[a0 + k], O[b0 + k])
            for k in range(n - 1, -1, -1):
                suf[k] = suf[k + 1] + string_score(U[a0 + k], O[b0 + k + d])
            p = n if last else max(range(n + 1), key=lambda q: (round(pre[q] + suf[q], 6), q))
            blocks.append((a0 + p + 1, b0 + p + 1, d, n + m))
        else:       # removed: USA strings a0+p .. a0+p+d-1
            d = n - m
            pre, suf = [0.0] * (m + 1), [0.0] * (m + 2)
            for k in range(m):
                pre[k + 1] = pre[k] + string_score(U[a0 + k], O[b0 + k])
            for k in range(m - 1, -1, -1):
                suf[k] = suf[k + 1] + string_score(U[a0 + k + d], O[b0 + k])
            p = m if last else max(range(m + 1), key=lambda q: (round(pre[q] + suf[q], 6), q))
            blocks.append((a0 + p + 1, b0 + p + 1, d | REMOVED, n + m))
    return blocks


def table_room(p):
    """How many (id, offset) entries the block's table area holds (0x80 up to the string area)."""
    return (struct.unpack_from('<I', p, 0x28)[0] - 0x80) // 8


def renumbered(i):
    """[(chain rank, part, other disc's string count, blocks), ...]: the text blocks of served file i whose ids are
    laid out again in USA order (bozo/native_language.cpp renumberLanguageText); None when one cannot be (its table has
    no room for the USA ids: file 31, the staff roll, lacks 224 of the USA's names). The other disc's mcps parts pair
    with the USA's in file order."""
    u, o = read(USA, TU, i), read(OTHER, TO, i)

    def texts(b):
        if b[:8] == b'mcps2lib':
            return [(0, 0, b)]
        out = []
        for k, (a, _) in enumerate(chains(b)):
            try:
                parts = slz.decompress_chain(b, a, slz.SLE_KEY)
            except Exception:
                continue
            out += [(k, j, p) for j, p in enumerate(parts) if p[:8] == b'mcps2lib']
        return out
    tu, to = texts(u), texts(o)
    if len(tu) != len(to):
        print(f'file {i}: {len(tu)} USA text blocks, {len(to)} on the other disc: kept English', flush=True)
        return None
    out = []
    for (_, _, x), (k, j, y) in zip(tu, to):
        if not (ids_in_order(x) and ids_in_order(y)):
            # Sparse ids (file 89, Villnore's labels: 1, 2, 3, 5...): looked up by id, which both discs give alike. A
            # USA id with text that the other disc lacks keeps the file English (file 31, the staff roll: 152..228
            # names fewer); one of control codes alone does not (file 89's 2893 on three discs).
            ux, oy = id_texts(x), id_texts(y)
            lacking = [i for i, s in ux.items() if i not in oy and has_text(s)]
            if lacking:
                print(f'file {i} chain {k} part {j}: {len(lacking)} USA ids with text missing: kept English', flush=True)
                return None
            continue
        blocks = id_blocks(x, y)
        if not blocks:
            continue
        n_usa, n_other = len(mcps_strings(x)), len(mcps_strings(y))
        added = sum(c for _, _, c, _ in blocks if not c & REMOVED)
        if n_usa + added > table_room(y):
            print(f'file {i} chain {k} part {j}: {n_usa} USA strings, {n_other} here, no room for the USA ids: kept English',
                  flush=True)
            return None
        out.append((k, j, n_usa, n_other, blocks))
    return out


PACK_MEMBERS = 0xfffe  # a triple (PACK_MEMBERS, members, 0xffff): the USA pack with those members from the other disc
WHOLE_USA = 0xffff     # a triple (WHOLE_USA, WHOLE_USA, 0xffff): the USA file as it is
# Files the game reads in one span with a served pack, before it: served as the USA's so the span stays whole (the
# battle reads file 1780, the battle core, and 1781, the battle interface, in one read from 1780's first sector).
SPAN_BEFORE = {1781: 1780}


def pack_members(d):
    """An encrypted pack's members in the clear (tools/vp2_archives.py), or None."""
    from vp2_archives import entry_table, Stream
    k = next((k for k in range(256) if entry_table(d[:0x10000], k, len(d))), None)
    entries = entry_table(d, k) if k is not None else None
    if not entries:
        return None
    s, out = Stream(k), []
    for j, (o, _) in enumerate(entries[:-1]):
        m = d[o & 0x7FFFFFFF:entries[j + 1][0] & 0x7FFFFFFF]
        out.append(s.decrypt(m) if o & 0x80000000 else m)
    return [e[1] for e in entries[:-1]], out


def member_texts(m):
    """The text blocks in a pack member: in its chains' parts, or among a clear pack's members there; a nested pack's
    members are opened first (the battle interface: member 5, a clear pack whose first chain is a clear pack)."""
    from vp2_archives import nested, Stream, chains as pack_chains
    pieces = [m]
    sub = nested(m)
    if sub:
        k, entries = sub
        s, pieces = Stream(k), []
        for j, (o, _) in enumerate(entries[:-1]):
            p = m[o & 0x7FFFFFFF:entries[j + 1][0] & 0x7FFFFFFF]
            pieces.append(s.decrypt(p) if o & 0x80000000 else p)
    texts = []
    for p in pieces:
        for _, parts in pack_chains(p):
            for q in parts:
                if q[:8] == b'mcps2lib':
                    texts.append(q)
                elif q[:4] == b'p@Ck' and q[5] == 0:
                    count, = struct.unpack_from('<H', q, 6)
                    offs = [struct.unpack_from('<I', q, 8 + 8 * n)[0] & 0x7FFFFFFF for n in range(count + 1)]
                    texts += [q[a:b] for a, b in zip(offs, offs[1:]) if q[a:a + 8] == b'mcps2lib']
    return texts


def id_texts(p):
    """{id: string bytes up to the closing 0} of an mcps block."""
    base = struct.unpack_from('<I', p, 0x28)[0]
    ids = []
    for at in range(0x80, base, 8):
        k, off = struct.unpack_from('<II', p, at)
        if k == 0 and off == 0 and ids:
            break
        ids.append(k)
    return {k: s for k, (_, s) in zip(ids, mcps_strings(p)) if k}


def has_text(s):
    """True when a string holds a character (a byte from 0x10 outside the two-byte control codes)."""
    j = 0
    while j < len(s):
        if s[j] & 0x80:
            j += 2
            continue
        if s[j] >= 0x10:
            return True
        j += 1
    return False


def ids_in_order(p):
    """True when the block's id table holds ids 1..n in order (the layout renumbered() lays out again)."""
    base = struct.unpack_from('<I', p, 0x28)[0]
    for n, at in enumerate(range(0x80, base, 8)):
        k, off = struct.unpack_from('<II', p, at)
        if k == 0 and off == 0 and n:
            return True
        if k != n + 1:
            return False
    return True


def packed_text(i):
    """((i, [(PACK_MEMBERS, members, 0xffff)]), ids) for an encrypted pack whose differing members hold text, or None.
    Only the members with text come from the other disc (the battle interface's: the game's own code, member 0, stays
    the USA's); ids: the first such member's text blocks, laid out again as renumbered() does."""
    u, o = read(USA, TU, i), read(OTHER, TO, i)
    if u == o or not TU[i][1] or TU[i][1] > 0x8000:
        return None
    pu = pack_members(u)
    po = pack_members(o) if pu else None
    if not po or pu[0] != po[0]:
        return None
    take = [j for j, (x, y) in enumerate(zip(pu[1], po[1])) if x != y and member_texts(y)]
    if not take:
        return None
    ids = []
    tu, to = member_texts(pu[1][take[0]]), member_texts(po[1][take[0]])
    if len(tu) != len(to):
        return None
    for j, (x, y) in enumerate(zip(tu, to)):
        if not ids_in_order(y):
            # Sparse ids (the battle interface's: 19..14052), looked up by id: the other disc's block answers every id
            # the USA code asks; the ids only one disc has are the block's own glyph strings, which its strings call.
            continue
        blocks = id_blocks(x, y)
        if not blocks:
            continue
        n_usa, n_other = len(mcps_strings(x)), len(mcps_strings(y))
        if n_usa + sum(c for _, _, c, _ in blocks if not c & REMOVED) > table_room(y):
            print(f'file {i}: no room for the USA ids: kept English', flush=True)
            return None
        ids.append((PACK_MEMBERS, j, n_usa, n_other, blocks))
    return (i, [(PACK_MEMBERS, sum(1 << min(j, 15) for j in take), 0xFFFF)]), ids


BATTLE_MODULE = (b'', b'')
BATTLE_FILE, BATTLE_LOAD = 1781, 0x36D900   # the battle interface pack; member 0 is the battle core module (mod028)


def battle_module_edits():
    """(data runs, code runs) where a fan translation's battle core module differs from the USA one: (address, USA
    bytes, its bytes). The port keeps the USA module (its compiled code), so the data runs are laid in memory while the
    module is resident; the code runs (its own drawing and the anti-cheat it turns off) are only counted."""
    pu, po = pack_members(read(USA, TU, BATTLE_FILE)), pack_members(read(OTHER, TO, BATTLE_FILE))
    if not pu or not po or not pu[1] or not po[1] or pu[1][0] == po[1][0]:
        return [], []
    # (by the header's size: a fan build's compressor may end its stream without the end mark the disc's have)
    a, b = (slz.decompress_chunk(m, 0, slz.SLE_KEY, peek=slz.parse_header(m)[3]) for m in (pu[1][0], po[1][0]))
    if len(a) != len(b) or a[:0x40] != b[:0x40] or struct.unpack_from('<I', a, 8)[0] != BATTLE_LOAD:
        print('battle core module: another layout, kept English', flush=True)
        return [], []
    global BATTLE_MODULE
    BATTLE_MODULE = (a, b)
    text_end = 0x40 + struct.unpack_from('<I', a, 12)[0]
    data, code, i = [], [], 0
    while i < len(a):
        if a[i] == b[i]:
            i += 1
            continue
        j = i
        while j < len(a) and (a[j] != b[j] or (j + 4 < len(a) and a[j + 1:j + 4] != b[j + 1:j + 4])):
            j += 1
        (code if i < text_end else data).append((BATTLE_LOAD + i, a[i:j], b[i:j]))
        i = j
    return data, code


def text_and_ids(i):
    found = text_file(i)
    if not found:
        return packed_text(i)
    ids = renumbered(found[0])
    return (found, ids) if ids is not None else None


def executable(path):
    with open(path, 'rb') as f:
        for name, lba, size in iso_root_files(f):
            if name == 'SYSTEM.CNF':
                f.seek(lba * 2048)
                text = f.read(size).decode('ascii', 'replace')
                boot = next(line for line in text.splitlines() if line.startswith('BOOT2'))
                return boot.split('\\')[-1].split(';')[0].strip()
    raise ValueError(f'{path}: no SYSTEM.CNF')


FAN = False


def init(usa, other, fan=False):
    global USA, OTHER, TU, TO, FAN
    USA, OTHER, FAN = usa, other, fan
    with open(usa, 'rb') as f:
        TU = read_toc(f)
    with open(other, 'rb') as f:
        TO = read_toc(f)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('usa')
    ap.add_argument('others', nargs='+')
    ap.add_argument('--jobs', type=int, default=3)
    ap.add_argument('--list', metavar='FILE',
                    help='write the one disc given (a fan translation built on the USA disc) to FILE, which the game '
                         'reads at start (<user>/languages/*.txt), instead of bozo/native_language_files.h')
    ap.add_argument('--code', default='pt', help='with --list: the language code (pt, sv, ...)')
    ap.add_argument('--name', default='Português', help='with --list: the name the menus show')
    args = ap.parse_args()
    if args.list and len(args.others) != 1:
        sys.exit('--list takes one disc')
    if slz.SLE_KEY is None:
        sys.exit('the SLE key is needed (VP2S_SLE_KEY or build/sle_key.txt)')
    rows = []
    for other in args.others:
        exe = executable(other)
        init(args.usa, other, bool(args.list))
        with Pool(args.jobs, initializer=init, initargs=(args.usa, other, bool(args.list))) as pool:
            found = sorted((f for f in pool.imap(text_and_ids, range(1, len(TO)), chunksize=8) if f), key=lambda x: x[0][0])
        files = [f for f, _ in found]
        served = {f for f, _ in files}
        files = sorted(files + [(SPAN_BEFORE[f], [(WHOLE_USA, WHOLE_USA, 0xFFFF)]) for f in served
                                if f in SPAN_BEFORE and SPAN_BEFORE[f] not in served])
        ids = [(f[0], r) for f, rs in found for r in rs]
        rows.append((exe, files, ids))
    # One layout for the European discs: a text block whose string counts are alike on several discs takes the blocks
    # of the one whose stretches are the shortest (a stretch where a block's place is unclear is shorter on the disc
    # that leaves more strings untranslated).
    best = {}
    for _, _, ids in rows:
        for f, (k, j, n_usa, n_other, blocks) in ids:
            key = (f, k, j, n_usa, n_other, len(blocks))
            span = sum(b[3] for b in blocks)
            if key not in best or span < best[key][0]:
                best[key] = (span, blocks)
    for n, (exe, files, ids) in enumerate(rows):
        ids = [(f, (k, j, n_usa, n_other, [b[:3] for b in best[(f, k, j, n_usa, n_other, len(blocks))][1]]))
               for f, (k, j, n_usa, n_other, blocks) in ids]
        rows[n] = (exe, files, ids)
        print(f'{exe}: {len(files)} text files, {sum(1 for _, s in files if s)} with USA chains slotted in, '
              f'{len(ids)} text blocks renumbered')
        for f, (k, j, _, _, blocks) in ids:
            for at, other, c in blocks:
                what = f'USA ids {at}..{at + (c & ~REMOVED) - 1} missing' if c & REMOVED else f'ids {other}..{other + c - 1} added'
                print(f'  file {f} chain {k} part {j}: {what}')
    if args.list:
        _, files, ids = rows[0]
        words_files = [w for f, swaps in files for w in [f, len(swaps)] + [x for sw in swaps for x in sw]]
        idw = [w for f, (k, j, _, n_other, blocks) in ids for w in [f, k, j, n_other, len(blocks)] + [x for b in blocks for x in b]]
        out = Path(args.list)
        out.parent.mkdir(parents=True, exist_ok=True)
        tmp = out.with_suffix(out.suffix + '.tmp')
        data, code = battle_module_edits()
        print(f'battle core module: {len(data)} data runs laid in memory, {len(code)} code runs not taken')
        battle = ';'.join(f'{at:x}:{u.hex()}:{o.hex()}' for at, u, o in data)
        # The code words it changes (address:USA word:its word): the port runs a few of them at native sites (the target
        # label's length and place, the label font's accented letters: bozo/native_language.cpp fanInstruction).
        words = sorted({at & ~3 for at, u, _ in code for at in range(at, at + len(u))})
        a, b = BATTLE_MODULE
        coded = ';'.join(f'{w:x}:{struct.unpack_from("<I", a, w - BATTLE_LOAD)[0]:08x}:{struct.unpack_from("<I", b, w - BATTLE_LOAD)[0]:08x}'
                         for w in words)
        tmp.write_text('# A fan translation laid over the USA game (tools/language_text_files.py --list): file numbers only.\n'
                       f'code={args.code}\nname={args.name}\nimage={Path(args.others[0]).resolve()}\n'
                       f'size={Path(args.others[0]).stat().st_size}\n'
                       f'files={",".join(map(str, words_files))}\nids={",".join(map(str, idw))}\nbattle={battle}\nbattle_code={coded}\n', encoding='utf-8', newline='\n')
        tmp.replace(out)
        print('wrote', out)
        return
    lines = ['// Generated by tools/language_text_files.py: the disc files whose text each language disc changes, and which of',
             '// their chains take the USA chain instead (file numbers and chain ranks only). Do not edit.',
             '// Each file: file, n, then n triples (chain rank, USA chain rank, part mask: 0 the whole chain, else the parts from the USA; bit 15: parts 15 on; 0xffff: the USA file with the other disc text chain laid over the USA chain; (0xfffe, members, 0xffff): the USA pack with those members from the other disc; (0xffff, 0xffff, 0xffff): the USA file as it is).',
             '// Renumbered (text blocks whose ids are laid out again in USA order): file, chain rank (0xfffe: in the first member taken into a pack), part, the other disc\'s string',
             '// count, n, then n blocks (USA id, other id, count; count | 0x8000: USA strings the other disc lacks, else other',
             '// disc strings the USA lacks).',
             '#pragma once', '#include <cstdint>', '', 'namespace vp2s {',
             'struct LanguageTextFiles{const char *executable;const uint16_t *files;uint32_t count;const uint16_t *renumbered;uint32_t renumberedCount;};']
    counts = []
    for exe, files, ids in rows:
        name = 'k' + exe.replace('_', '').replace('.', '')
        words = []
        for f, swaps in files:
            words += [f, len(swaps)]
            for k, r, mask in swaps:
                words += [k, r, mask]
        body = ','.join(map(str, words))
        lines.append(f'inline constexpr uint16_t {name}[]={{{body}}};')
        words = []
        for f, (k, j, _, n_other, blocks) in ids:
            words += [f, k, j, n_other, len(blocks)] + [w for b in blocks for w in b]
        lines.append(f'inline constexpr uint16_t {name}Ids[]={{{",".join(map(str, words)) or "0"}}};')
        counts.append(len(words))
    entries = ','.join('{"%s",k%s,%d,k%sIds,%d}' % (exe, exe.replace('_', '').replace('.', ''), sum(2 + 3 * len(s) for _, s in files),
                                                exe.replace('_', '').replace('.', ''), n)
                       for (exe, files, ids), n in zip(rows, counts))
    lines += [f'inline constexpr LanguageTextFiles kLanguageTextFiles[]={{{entries}}};', '}', '']
    OUT.write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    print('wrote', OUT)


if __name__ == '__main__':
    main()
