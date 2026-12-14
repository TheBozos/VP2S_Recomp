#!/usr/bin/env python3
"""Extract VP2's stream-encrypted disc files (the battle core's loader keys) as ordinary asset parts.

Some battle resources are stored encrypted on the disc. The battle loader (mod028 3936f0) reads a file, looks its
first word up in a six-entry table at 0x50fca0 (pairs of state, tag) and calls the battle core's decrypt job
(mod027 3698f0) with that state, multiplier 0xceb3, increment 0x1c7b, shift 5 and mode 2 (16-bit lanes): for each
halfword k, s = 0xceb3 * s + 0x1c7b (mod 2^32) and the halfword is XORed with (s >> 5) & 0xffff. The decrypted
file is an ordinary SLZ/SLE chain, which the game then decodes part by part. tools/extract.py finds chains by their
plain headers, so it never sees these.

This tool scans every sector start for the six tags, decrypts, requires a plausible SLZ/SLE chain, and writes each
decoded part as <assets>/<offset >> 28 in hex>/<offset:010x>_<part:03d>.<ext>, the extractor's naming (the offset is
the file's disc byte offset, the origin the port records for it). Game data: build tree only, never committed.

  python -I tools/vp2_encrypted_assets.py <game.iso> <mod028.elf> <assets dir>

Word streams. The other callers of the decrypt job run it in mode 4 (32-bit lanes, shift 0): each word is XORed with
the state, then s = a * s + c. Their parameters: mod028 36e32c / 3b7058 (a 0x323bd, c 0x75bb, state from 36bb60),
3ce700 (a 0x12487, c 0x175d9b, state from a table filled at run time; or a 0x5f43, c 0x1682d3 when the file's first
halfword is one of eight tags) and mod030 514294 (a 0x2f4b1, c 0xc4b93). With no shift, one known plaintext word gives
the state: every TOC file the other extractors do not open is tried as an SLZ/SLE chain under each parameter pair, the
state solved from the chain's header, and kept only when the whole chain decodes to its stated sizes. On the USA disc
this finds the results screen's texture pack (00eaf9d800), the frame-75120 mesh pack (00eafa2800) and a stage's font
and texture pack (01054e3000), which the development tree had only from RAM captures (VP2S_BOZO_CAPTURE_ASSETS).
"""
import argparse
import array
import hashlib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slz  # noqa: E402
from extract import EXT, classify  # noqa: E402
from vp2_archives import read_toc  # noqa: E402
import vp2_asset_store  # noqa: E402

SECTOR = 2048
TABLE, ENTRIES = 0x50fca0, 6
MULTIPLIER, INCREMENT, SHIFT = 0xceb3, 0x1c7b, 5
BLOCK = 1 << 16       # halfwords per keystream block


def key_table(elf: bytes):
    ph = struct.unpack_from('<I', elf, 0x1c)[0]
    for i in range(struct.unpack_from('<H', elf, 0x2c)[0]):
        t, o, v, _, fs, _ = struct.unpack_from('<6I', elf, ph + 32 * i)
        if t == 1 and v <= TABLE and TABLE + 8 * ENTRIES <= v + fs:
            raw = elf[o + TABLE - v:o + TABLE - v + 8 * ENTRIES]
            words = struct.unpack(f'<{2 * ENTRIES}I', raw)
            return {words[2 * k + 1]: words[2 * k] for k in range(ENTRIES)}, hashlib.sha256(raw).hexdigest()
    raise SystemExit('mod028 image has no key table at 0x50fca0')


# One keystream per key state (six tags), extended on demand and shared by every file under that tag: no numpy, so
# the build kit's Python runs it.
_streams = {}


def keystream(state: int, halves: int) -> bytes:
    have = _streams.get(state)
    if have is None or len(have[0]) < 2 * halves:
        out, s = (bytearray(have[0]), have[1]) if have else (bytearray(), state)
        a, c, m = MULTIPLIER, INCREMENT, 0xffffffff
        for _ in range(halves - len(out) // 2):
            s = (a * s + c) & m
            out += ((s >> SHIFT) & 0xffff).to_bytes(2, 'little')
        _streams[state] = have = (bytes(out), s)
    return have[0][:2 * halves]


def decrypt(data: bytes, state: int) -> bytes:
    """Mode 2, shift 5, from the start of the file (an odd final byte is left as is)."""
    n = len(data) & ~1
    if not n:
        return bytes(data)
    stream = keystream(state, n // 2)
    out = (int.from_bytes(data[:n], 'little') ^ int.from_bytes(stream, 'little')).to_bytes(n, 'little')
    return out + data[n:]


WORD_STREAMS = ((0x323bd, 0x75bb), (0x12487, 0x175d9b), (0x5f43, 0x1682d3), (0x2f4b1, 0xc4b93))


def word_decrypt(data: bytes, state: int, a: int, c: int) -> bytes:
    n = len(data) // 4
    out = array.array('I', data[:4 * n])
    for i in range(n):
        out[i] ^= state
        state = (a * state + c) & 0xffffffff
    return out.tobytes()


def word_chain(f, at: int, size: int):
    """(buffer, member offsets) of a word-stream file at disc offset at, or None."""
    f.seek(at)
    head = f.read(16)
    if len(head) < 16 or head[:3] in (b'SLZ', b'SLE') or head[:4] == b'p@Ck':
        return None
    w = struct.unpack('<4I', head)
    for a, c in WORD_STREAMS:
        for magic in (b'SLZ', b'SLE'):
            for typ in range(4):
                state = w[0] ^ struct.unpack('<I', magic + bytes([typ]))[0]
                s1 = (a * state + c) & 0xffffffff
                s2 = (a * s1 + c) & 0xffffffff
                comp, decomp = w[1] ^ s1, w[2] ^ s2
                if not (0 < comp <= decomp + 64 and decomp <= 64 << 20 and 16 + comp <= size):
                    continue
                f.seek(at)
                buf = word_decrypt(f.read(size), state, a, c)
                members = [0]
                while True:
                    m = members[-1]
                    if m + 16 > len(buf):
                        members = None
                        break
                    mg, t, cp, dc, nxt = slz.HEADER.unpack_from(buf, m)
                    if mg not in (b'SLZ', b'SLE') or t > 3 or not (0 < cp <= dc + 64) or m + 16 + cp > len(buf):
                        members = None
                        break
                    if not nxt:
                        break
                    if not (16 + cp <= nxt <= 16 + cp + 4096):
                        members = None
                        break
                    members.append(m + nxt)
                if members:
                    try:
                        parts = [slz.decompress_chunk(buf, m, slz.SLE_KEY) for m in members]
                    except Exception:
                        continue
                    return parts
    return None


def chain(read, state: int):
    """The decrypted file's chain: (buffer, member offsets) or None when it is not one."""
    size = 1 << 16
    while True:
        buf = decrypt(read(size), state)
        members = [0]
        while True:
            at = members[-1]
            if at + 16 > len(buf):
                break
            magic, typ, comp, decomp, nxt = slz.HEADER.unpack_from(buf, at)
            if magic not in (b'SLZ', b'SLE') or typ > 3 or not (0 < comp <= 16 << 20 and 0 < decomp <= 64 << 20) or comp > decomp + 64:
                return None
            if at + 16 + comp > len(buf):
                break
            if not nxt:
                return buf, members
            if not (16 + comp <= nxt <= 16 + comp + 4096):
                return None
            members.append(at + nxt)
        if size >= 256 << 20:
            return None
        size *= 4


def write_parts(assets, at: int, parts) -> int:
    """Each decoded part under the extractor's naming (assets: a vp2_asset_store.Assets); returns how many were
    new."""
    written = 0
    for n, data in enumerate(parts):
        kind, _ = classify(data, set())
        # 'p@Ck' packs are named as tools/vp2_archives.py names them.
        ext = 'pack' if data[:4] == b'p@Ck' else EXT.get(kind, kind[4:].strip().lower() or 'bin')
        name = f'{at >> 28:x}/{at:010x}_{n:03d}.{ext}'
        if name in assets:
            if assets.read(name) != data:
                raise SystemExit(f'{assets.display(name)} exists with other content')
            continue
        assets.write(name, data)
        written += 1
    return written


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('iso')
    ap.add_argument('module', help='the USA mod028 ELF (its key table)')
    ap.add_argument('assets')
    a = ap.parse_args()
    keys, digest = key_table(open(a.module, 'rb').read())
    a.assets = vp2_asset_store.Assets(a.assets, write=True)
    print(f'key table {digest[:16]}: {len(keys)} tags')
    size = os.path.getsize(a.iso)
    found = written = 0
    with open(a.iso, 'rb') as f:
        step = 64 << 20
        for base in range(0, size, step):
            f.seek(base)
            block = f.read(min(step, size - base))
            heads = memoryview(block[:len(block) - len(block) % SECTOR]).cast('I')[::SECTOR // 4]
            for k in [k for k, head in enumerate(heads) if head in keys]:
                at = base + k * SECTOR
                tag = heads[k]

                def read(n, at=at):
                    f.seek(at)
                    return f.read(min(n, size - at))
                result = chain(read, keys[tag])
                if not result:
                    continue
                buf, members = result
                found += 1
                written += write_parts(a.assets, at, [slz.decompress_chunk(buf, m, slz.SLE_KEY) for m in members])
                print(f'{at:010x}: tag {tag:08x} state {keys[tag]:x}, {len(members)} parts')
    print(f'{found} encrypted files, {written} parts written')
    streams = streamed = 0
    with open(a.iso, 'rb') as f:
        for sector, sectors in read_toc(f):
            at = sector * SECTOR
            if not sectors or at + sectors * SECTOR > size:
                continue
            parts = word_chain(f, at, sectors * SECTOR)
            if parts:
                streams += 1
                streamed += write_parts(a.assets, at, parts)
                print(f'{at:010x}: word stream, {len(parts)} parts')
    print(f'{streams} word-stream files, {streamed} parts written')
    a.assets.close()


if __name__ == '__main__':
    main()
