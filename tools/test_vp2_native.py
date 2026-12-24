"""tools/vp2_native.c gives what the Python loops give, on made-up streams (valid, cut short and random bytes).
Skipped without a C compiler."""
import os
import random
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slz  # noqa: E402
import vp2_archives  # noqa: E402
import vp2_native  # noqa: E402


def outcome(f, *args):
    try:
        return f(*args)
    except (IndexError, slz.struct.error):
        return 'error'


@unittest.skipUnless(shutil.which('gcc'), 'no gcc')
class NativeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.mkdtemp()
        path = os.path.join(cls.folder, 'native.dll' if os.name == 'nt' else 'native.so')
        r = vp2_native.compile_library(path)
        assert r.returncode == 0, r.stderr
        cls.lib = vp2_native.load(path)
        assert cls.lib

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder, ignore_errors=True)  # Windows keeps a loaded library: the system clears its folder

    def test_streams(self):
        rng, good = random.Random(7), 0
        python = {1: slz._type1, 2: slz._type2, 3: slz._type3}
        for n in range(30000):
            typ = 1 + n % 3
            # Mostly literals first, so that copies have something behind them; short distances.
            data = bytearray()
            for _ in range(rng.randrange(1, 12)):
                flags = rng.getrandbits(16) | (0xFFFF if not data else 0)
                data += flags.to_bytes(2, 'little')[:1 if typ < 3 else 2]
                for bit in range(8 if typ < 3 else 16):
                    if flags >> bit & 1:
                        data += rng.randbytes(1 if typ < 3 else 2)
                    else:
                        dist = rng.choice((0, 1, 2, 5, 7, 8, 0x100, 0x234)) if rng.random() < 0.2 else rng.randrange(1, 8)
                        data += (dist | rng.randrange(16) << 12).to_bytes(2, 'little')
            data = bytes(data[:rng.randrange(1, len(data) + 1)])
            limit = rng.randrange(0, 400)
            want = outcome(python[typ], data, limit)
            got = outcome(vp2_native.slz, self.lib, typ, data, limit)
            if typ == 2 and got != 'error':
                got = got[:limit]
            self.assertEqual(got, want, (typ, limit, data.hex()))
            good += want != 'error'
        self.assertGreater(good, 5000)

    def test_ciphers(self):
        rng = random.Random(8)
        native, vp2_native.LIB = vp2_native.LIB, None
        try:
            for n in range(300):
                data, key = rng.randbytes(rng.randrange(0, 900)), rng.randbytes(16)
                self.assertEqual(vp2_native.sle(self.lib, data, key), slz.decrypt_sle(data, key))
                stream = vp2_archives.Stream(n & 0xFF)
                for _ in range(2):  # the state goes on from one member to the next
                    state = stream.A, stream.V, stream.P
                    want = stream.decrypt(data)
                    state, got = vp2_native.stream(self.lib, state, data)
                    self.assertEqual((got, state), (want, (stream.A, stream.V, stream.P)))
        finally:
            vp2_native.LIB = native


if __name__ == '__main__':
    unittest.main()
