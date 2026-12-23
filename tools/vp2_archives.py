#!/usr/bin/env python3
"""VP2's encrypted archives ('p@Ck', the battle data among them) unpacked offline, beside tools/extract.py's assets.

329 files of the game's archive are packs whose member table and members are encrypted with a per-file key k
(mod027 FUN_00366A00 / FUN_00365F70): extract.py's scan for SLZ chains cannot see inside them, so the battle's models and
textures had no asset. This finds each pack's k from its own table, decrypts the members the game decrypts, and writes
every SLZ part found in them as build/extract/assets/<nibble>/<chain disc offset:010x>_<part:03d>.<ext>, the name the
port computes at run time from the game's own reads (port/vp2s_loads.cpp). Game data: build tree only, never committed.

File 2592 (the victory models) holds 54 such packs as items at sector starts inside it, each behind an outer layer
over its first 13 words (LAYERED_FILES, outer_layer): the header is then masked by one of 39 pairs the game builds at
run time, which is not needed here since the table alone identifies the key. Each item is a voice sequence ('SEQW')
and a model chain.

  tools/vp2_archives.py <game.iso> [--out build/extract/assets] [--jobs N]

Formats (docs/vp2_models.md):
  TOC: 0x9000 bytes at disc 0x200000 (sector 0x400), three tables of 0xC00 u32 (start sector, sectors, other), XOR'd
       by a stream seeded 0x49287491 (FUN_0011EBC0).
  Pack: entry table at +8 of {u32 offset | 0x80000000 encrypted, u32 id}, ending {end, 0}, each word XOR'd by
       a = a * 2053 + 0x3619 from a = (k ^ 0x5E) * 29. Encrypted members, in order, through one word stream:
       A = (k ^ 0xF3) * 0x2AB7D + 0x33E, V = (k ^ 0xC7) * 3, P = A * 129 + 0x1CBC; per word sh = (V >> 16) & 31,
       out = (w ^ P ^ (A << sh)) - (V >> 1), A += 0x718331, V = V * 1056777 + 0x40001, P = out.
"""
import argparse
import functools
import os
import re
import struct
import sys
from multiprocessing import Pool

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slz  # noqa: E402
import vp2_native  # noqa: E402
import vp2_asset_store  # noqa: E402

M = 0xFFFFFFFF
SECTOR = 2048


def s32(x):
    x &= M
    return x - (1 << 32) if x & 0x80000000 else x


def read_toc(iso):
    iso.seek(0x200000)
    raw = iso.read(0x9000)
    t = list(struct.unpack('<%dI' % (0x9000 // 4), raw))
    seed = 0x49287491
    x = seed
    for i in range(0xC00):
        t[i] ^= x
        x = (x ^ (x << 1)) & M
        t[0xC00 + i] ^= x
        y = (~x ^ seed) & M
        t[0x1800 + i] ^= y
        x = (y ^ (y << 2) ^ seed) & M
    t[0] = 0x400
    return [(t[i] & 0xFFFFFF, t[0xC00 + i] & 0xFFFFFF) for i in range(0xC00)]


@functools.lru_cache(maxsize=256)
def key_words(a0):
    """The first 512 words a table is XOR'd by."""
    out, a = [], a0
    for _ in range(512):
        a = (a * 2053 + 0x3619) & M
        out.append(a)
    return out


def terminated(d, a0, size):
    """The number of table words up to and with the terminator {end, 0} (end within 2 sectors of size), its other
    entries' offsets increasing, or None."""
    n = max(0, min(512, (len(d) - 8) // 4))
    words, keys = struct.unpack_from('<%dI' % n, d, 8), key_words(a0)
    # Tried for every key on every file: only the odd words that decode to 0 are looked at further.
    for i in [2 * j + 3 for j, (x, a) in enumerate(zip(words[3::2], keys[3::2])) if x == a]:
        if abs(((words[i - 1] ^ keys[i - 1]) & 0x7FFFFFFF) - size) <= 2 * SECTOR:
            offsets = [(words[j] ^ keys[j]) & 0x7FFFFFFF for j in range(2, i, 2)]
            if all(b > c for c, b in zip(offsets, offsets[1:])) and offsets and offsets[0] >= 8 + 4 * (i + 1):
                return i + 1
            return None
    return None


def entry_table(d, k, size=None):
    a0 = ((k ^ 0x5E) * 29) & M
    x = (a0 * 2053 + 0x3619) & M
    if len(d) < 16:
        return None
    first = (struct.unpack_from('<I', d, 8)[0] ^ x) & 0x7FFFFFFF
    n = first // 4 - 2
    if not (2 <= n < 4096) or n & 1 or 8 + 4 * n > len(d):
        # Some packs' first word does not decode (the battle's file 1781: 0x73F33D7D where 0x80000038 belongs, the
        # other entries fine): the table found by its terminator {end of the file, 0} instead.
        n = terminated(d, a0, size or len(d))
        if n is None:
            return None
        first = 0x80000000 | (8 + 4 * n)  # encrypted: the stream must go through it for the next members to decrypt
    w = list(struct.unpack_from('<%dI' % n, d, 8))
    a = a0
    for i in range(n):
        a = (a * 2053 + 0x3619) & M
        w[i] ^= a
    if (w[0] & 0x7FFFFFFF) != 8 + 4 * n:
        w[0] = first
    entries = [(w[2 * i], w[2 * i + 1]) for i in range(n // 2)]
    while len(entries) > 2 and entries[-1] == (0, 0):  # the table padded to its size after the terminator
        entries.pop()
    offsets = [e[0] & 0x7FFFFFFF for e in entries]
    if offsets[0] != 8 + 4 * n or offsets[0] < 0x18 or any(b < a for a, b in zip(offsets, offsets[1:])):
        return None
    if entries[-1][1] != 0 or abs(offsets[-1] - (size or len(d))) > 2 * SECTOR:
        return None
    return entries


def nested(member):
    """A nested pack's (key, entries): an encrypted table (its key found as for a file), or 'p@Ck' with key byte 0 and
    the table in the clear (+6 the entry count), or None."""
    inner = next((k for k in range(256) if entry_table(member, k, len(member))), None)
    if inner is not None:
        return inner, entry_table(member, inner, len(member))
    if member[:4] == b'p@Ck' and member[5] == 0:
        count, = struct.unpack_from('<H', member, 6)
        if 1 <= count < 4096 and 8 + 8 * (count + 1) <= len(member):
            entries = [struct.unpack_from('<II', member, 8 + 8 * i) for i in range(count + 1)]
            offsets = [e[0] & 0x7FFFFFFF for e in entries]
            if entries[-1][1] == 0 and offsets[-1] <= len(member) and all(b >= a for a, b in zip(offsets, offsets[1:])):
                return 0, entries
    return None


class Stream:
    def __init__(self, k):
        self.A = ((k ^ 0xF3) * 0x2AB7D + 0x33E) & M
        self.V = ((k ^ 0xC7) * 3) & M
        self.P = (self.A * 129 + 0x1CBC) & M

    def decrypt(self, data):
        if vp2_native.LIB:
            (self.A, self.V, self.P), out = vp2_native.stream(vp2_native.LIB, (self.A, self.V, self.P), bytes(data))
            return out
        n = len(data) // 4
        w = struct.unpack('<%dI' % n, data[:4 * n])
        out = []
        A, V, P = self.A, self.V, self.P
        for x in w:
            sh = (s32(V) >> 16) & 0x1F
            t4 = (A << sh) & M
            A = (A + 0x718331) & M
            o = ((x ^ P ^ t4) - (s32(V) >> 1)) & M
            V = (V * 1056777 + 0x40001) & M
            out.append(o)
            P = o
        self.A, self.V, self.P = A, V, P
        return struct.pack('<%dI' % n, *out) + data[4 * n:]


CHAIN = re.compile(rb'S(LZ|LE)[\x00-\x03]')


def chains(data):
    """Every SLZ chain in data: (offset, [decompressed parts])."""
    pos = 0
    while True:
        m = CHAIN.search(data, pos)
        if not m:
            return
        p = m.start()
        _, typ, comp, dsz, nxt = struct.unpack_from('<3sB3I', data, p)
        if not (0 < comp < 16 << 20 and 0 < dsz < 64 << 20):
            pos = p + 1
            continue
        parts, q = [], p
        try:
            while True:
                parts.append(slz.decompress_chunk(data, q, slz.SLE_KEY))
                n = struct.unpack_from('<I', data, q + 12)[0]
                if not n:
                    break
                q += n
        except Exception:
            pos = p + 1
            continue
        yield p, parts
        pos = q + 16


# Files holding packs behind an outer layer, one pack per item at a sector start inside the file (file 2592: 54
# items, each a voice sequence 'SEQW' and a victory model chain).
LAYERED_FILES = (2592,)


def outer_layer(data):
    """Undo the layer over an item's first 13 words (mod030 4e9ba0, before 366A30 unmasks the header): each word XOR'd
    by s = s * 0x10C7A5 + 0x561F from s = 0x176A."""
    b = bytearray(data[:0x34])
    s = 0x176A
    for i in range(len(b) // 4):
        s = (s * 0x10C7A5 + 0x561F) & M
        struct.pack_into('<I', b, 4 * i, struct.unpack_from('<I', b, 4 * i)[0] ^ s)
    return bytes(b) + data[0x34:]


def layered_items(d):
    """(offset, key, entries) of every pack item in d at a sector start: the outer layer undone, its table decoded with
    a key found as for a file (the header itself is masked by one of 39 run-time pairs; the table identifies the key)."""
    a0s = [((k ^ 0x5E) * 29) & M for k in range(256)]
    firsts = [(a * 2053 + 0x3619) & M for a in a0s]
    for o in range(0, len(d) - 0x40, SECTOR):
        w0 = struct.unpack_from('<I', outer_layer(d[o:o + 0x34]), 8)[0]
        for k in range(256):
            f = (w0 ^ firsts[k]) & 0x7FFFFFFF
            if not (0x18 <= f < 0x1000 and f % 8 == 0):
                continue
            head = outer_layer(d[o:o + f + 8])
            n = f // 4 - 2
            a, w = a0s[k], []
            for i in range(n):
                a = (a * 2053 + 0x3619) & M
                w.append(struct.unpack_from('<I', head, 8 + 4 * i)[0] ^ a)
            entries = [(w[2 * i], w[2 * i + 1]) for i in range(n // 2)]
            while len(entries) > 2 and entries[-1] == (0, 0):
                entries.pop()
            offsets = [e[0] & 0x7FFFFFFF for e in entries]
            if entries[-1][1] == 0 and offsets[0] == f and all(c > b for b, c in zip(offsets, offsets[1:])) \
                    and o + offsets[-1] <= len(d):
                yield o, k, entries
                break


def pack_parts(d, key, entries, disc0, out):
    """Write every SLZ part of the pack d (key, its decoded entry table) found in its members, named by disc offset
    (disc0: the pack's own disc byte offset); a member without a chain is kept as <offset>_raw.bin, a sequence
    ('SEQW', voice and lip data) is not. The (path, bytes) to write, in order."""
    files = []
    stream = Stream(key)
    for i, (offset, ident) in enumerate(entries[:-1]):
        start, end = offset & 0x7FFFFFFF, entries[i + 1][0] & 0x7FFFFFFF
        member = d[start:end]
        pieces = []  # (offset in the file, bytes) to scan for chains
        if offset & 0x80000000:
            member = stream.decrypt(member)
        sub = nested(member) if (ident & 0xFF00) == 0x5000 else None
        if sub:
            # A member of type 0x5000 is a nested pack (mod028 FUN_003B6E30's slots 3..6): its own key, a fresh
            # stream, its members holding the chains (the battle characters; the battle interface's sheets in
            # file 1781, whose nested pack is itself an encrypted member with a plain table).
            inner, sub = sub
            s2 = Stream(inner)
            for j, (soffset, _) in enumerate(sub[:-1]):
                sstart, send = soffset & 0x7FFFFFFF, sub[j + 1][0] & 0x7FFFFFFF
                piece = member[sstart:send]
                if soffset & 0x80000000:
                    piece = s2.decrypt(piece)
                pieces.append((start + sstart, piece))
        else:
            pieces.append((start, member))
        for base, piece in pieces:
          found = False
          for at, parts in chains(piece):
            found = True
            disc = disc0 + base + at
            folder = os.path.join(out, '%x' % (disc >> 28))
            for n, part in enumerate(parts):
                ext = 'pack' if part[:4] == b'p@Ck' else 'bin'
                files.append((os.path.join(folder, '%010x_%03d.%s' % (disc, n, ext)), part))
          if not found and len(piece) >= 0x40 and piece[:4] != b'SEQW':
              # A member stored without compression (the battle interface's textures among them): kept as it is,
              # <disc offset of the member:010x>_raw.bin, for the texture and mesh conversions to find.
              disc = disc0 + base
              folder = os.path.join(out, '%x' % (disc >> 28))
              files.append((os.path.join(folder, '%010x_raw.bin' % disc), piece))
    return files


def write_files(store, out, files):
    """Writes the files not there yet (the first copy of a name wins); the number written."""
    written = 0
    for path, data in files:
        name = os.path.relpath(path, out).replace(os.sep, '/')
        if name not in store:
            store.write(name, data)
            written += 1
    return written


def toc_pack(job):
    """One TOC file's parts if it is a pack (run in a worker process): (packs found, files to write)."""
    iso_path, lba, sectors, out = job
    with open(iso_path, 'rb') as iso:
        iso.seek(lba * SECTOR)
        head = iso.read(min(sectors * SECTOR, 0x10000))
        key = next((k for k in range(256) if entry_table(head, k, sectors * SECTOR)), None)
        if key is None:
            return 0, []
        iso.seek(lba * SECTOR)
        d = iso.read(sectors * SECTOR)
    entries = entry_table(d, key)
    if not entries:
        return 0, []
    return 1, pack_parts(d, key, entries, lba * SECTOR, out)




def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap.add_argument('iso')
    ap.add_argument('--out', default=os.path.join(root, 'build', 'extract', 'assets'))
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 1, help='processes (default: one per CPU)')
    a = ap.parse_args()
    if slz.SLE_KEY is None:
        print('no SLE key (VP2S_SLE_KEY or build/sle_key.txt)')
        return 1
    store = vp2_asset_store.Assets(a.out, write=True)
    iso = open(a.iso, 'rb')
    toc = read_toc(iso)
    packs = written = 0
    # Each file's key search and decryption in parallel; the files written in TOC order, as one process did.
    jobs = [(a.iso, lba, sectors, a.out) for fid, (lba, sectors) in enumerate(toc)
            if fid != 0 and 0 < sectors <= 0x8000]
    with Pool(max(1, a.jobs)) as pool:
        for found, files in pool.imap(toc_pack, jobs, chunksize=4):
            packs += found
            written += write_files(store, a.out, files)
    for fid in LAYERED_FILES:
        lba, sectors = toc[fid]
        iso.seek(lba * SECTOR)
        d = iso.read(sectors * SECTOR)
        for o, key, entries in layered_items(d):
            packs += 1
            item = outer_layer(d[o:o + (entries[-1][0] & 0x7FFFFFFF)])
            written += write_files(store, a.out, pack_parts(item, key, entries, lba * SECTOR + o, a.out))
    store.close()
    print(f'packs: {packs}, parts written: {written}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
