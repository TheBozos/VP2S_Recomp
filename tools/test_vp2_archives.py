"""tools/vp2_archives.py: a layered pack item (file 2592's format) is found at its sector with its key and entries."""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vp2_archives as va  # noqa: E402

M = 0xffffffff


def item(key, entries, size):
    """A pack item as on the disc: a masked header (any 8 bytes), the table padded to its first member offset and
    XOR'd by the table stream, then the 13-word outer layer."""
    first = entries[0][0] & 0x7fffffff
    words = [w for e in entries for w in e] + [0] * ((first - 8) // 4 - 2 * len(entries))
    a = ((key ^ 0x5E) * 29) & M
    table = []
    for w in words:
        a = (a * 2053 + 0x3619) & M
        table.append(w ^ a)
    body = b'\x5a\xa5\x13\x37\xc0\xde\xfa\xce' + struct.pack('<%dI' % len(table), *table)
    body += bytes((i * 29 + 7) & 0xff for i in range(size - len(body)))
    return va.outer_layer(body)   # the layer is an XOR: applying it lays it on


class Layered(unittest.TestCase):
    def test_outer_layer_is_its_own_inverse(self):
        data = bytes(range(0x60))
        self.assertEqual(va.outer_layer(va.outer_layer(data)), data)
        self.assertEqual(va.outer_layer(data)[0x34:], data[0x34:])   # only the first 13 words

    def test_item_found_at_its_sector(self):
        entries = [(0x80000080, 0x7200), (0x80000400, 0x6000), (0x1000, 0)]
        noise = bytes((i * 131 + 17) & 0xff for i in range(va.SECTOR))
        d = noise + item(0x6b, entries, 0x1000) + noise
        found = list(va.layered_items(d))
        self.assertEqual(found, [(va.SECTOR, 0x6b, entries)])


if __name__ == '__main__':
    unittest.main()
