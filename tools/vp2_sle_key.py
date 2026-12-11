#!/usr/bin/env python3
"""Recovers the 16-byte SLE key from the player's own disc, so a build needs nothing that is not on it.

The disc's SLE chunks (TOC files whose data starts with "SLE") are encrypted p = (c - k) ^ key[i % 16], k = 3 + 3i;
their plaintext is mostly zero bytes, so the most common (c - k) of each residue class is that key byte. The key is
accepted only when every SLE chain on the disc then decompresses to its exact size. It is written to --out (32 hex
digits, never printed); tools read it from VP2S_SLE_KEY or <repo>/build/sle_key.txt (tools/slz.py).

  tools/vp2_sle_key.py <disc image> --out <build>/sle_key.txt
"""
import argparse
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import slz  # noqa: E402
import vp2_archives  # noqa: E402


def sle_chains(disc):
    """(lba, bytes) for each TOC file whose data is an SLE chain."""
    out = []
    for lba, sectors in vp2_archives.read_toc(disc):
        if not lba or not sectors:
            continue
        disc.seek(lba * vp2_archives.SECTOR)
        if disc.read(4)[:3] != b'SLE':
            continue
        disc.seek(lba * vp2_archives.SECTOR)
        out.append((lba, disc.read(sectors * vp2_archives.SECTOR)))
    return out


def guess(chains):
    counts = [Counter() for _ in range(16)]
    for _, data in chains:
        off = 0
        while True:
            magic, _, comp, _, nxt = slz.parse_header(data, off)
            if magic == b'SLE':
                payload = data[off + 16:off + 16 + comp]
                for i, c in enumerate(payload):
                    counts[i & 15][(c - 3 - 3 * i) & 0xFF] += 1
            if not nxt:
                break
            off += nxt
    return bytes(c.most_common(1)[0][0] for c in counts)


def recover(iso: Path) -> bytes:
    with open(iso, 'rb') as disc:
        chains = sle_chains(disc)
    if not chains:
        raise SystemExit('no SLE chunk on this disc: not Valkyrie Profile 2 (USA)?')
    key = guess(chains)
    for lba, data in chains:
        try:
            slz.decompress_chain(data, 0, key)
        except slz.SlzError as e:
            raise SystemExit(f'the recovered key does not decrypt the chain at LBA {lba}: {e}')
    return key


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('iso', type=Path)
    ap.add_argument('--out', type=Path, required=True)
    a = ap.parse_args()
    key = recover(a.iso)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_text(key.hex() + '\n')
    print(f'SLE key recovered and checked: {a.out}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
