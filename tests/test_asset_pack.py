#!/usr/bin/env python3
"""tools/vp2_asset_pack.py: the layout bozo/native_asset_pack.cpp reads, and an up-to-date pack left alone."""
import os
import struct
import sys
import tempfile
import time
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
import vp2_asset_pack  # noqa: E402


def read(path):
    data = path.read_bytes()
    magic, version, count = struct.unpack_from('<4sII', data)
    at, files = 12, {}
    for _ in range(count):
        (length,) = struct.unpack_from('<I', data, at)
        name = data[at + 4:at + 4 + length].decode()
        offset, size = struct.unpack_from('<QQ', data, at + 4 + length)
        files[name] = data[offset:offset + size]
        at += 4 + length + 16
    return magic, version, files


class AssetPackTest(unittest.TestCase):
    def test_layout_and_refresh(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)/'meshes'
            d.mkdir()
            (d/'b.mesh').write_bytes(b'second')
            (d/'a.mesh').write_bytes(b'first')
            (d/'empty').write_bytes(b'')
            out, count, _ = vp2_asset_pack.pack(d)
            self.assertEqual(out, Path(tmp)/'meshes.pack')
            self.assertEqual(count, 3)
            magic, version, files = read(out)
            self.assertEqual((magic, version), (b'VPAK', 1))
            self.assertEqual(list(files), ['a.mesh', 'b.mesh', 'empty'])  # sorted
            self.assertEqual(files, {'a.mesh': b'first', 'b.mesh': b'second', 'empty': b''})

            # Up to date: not rewritten.
            stamp = out.stat().st_mtime_ns
            time.sleep(0.05)
            vp2_asset_pack.pack(d)
            self.assertEqual(out.stat().st_mtime_ns, stamp)

            # A file written after the pack, of the same size: rewritten.
            later = stamp + 10**9
            (d/'a.mesh').write_bytes(b'FIRST')
            os.utime(d/'a.mesh', ns=(later, later))
            vp2_asset_pack.pack(d)
            self.assertEqual(read(out)[2]['a.mesh'], b'FIRST')

            # A file added: rewritten with it.
            (d/'c.tex').write_bytes(b'third')
            vp2_asset_pack.pack(d)
            self.assertEqual(read(out)[2]['c.tex'], b'third')
            self.assertFalse(out.with_name('meshes.pack.part').exists())


if __name__ == '__main__':
    unittest.main()
