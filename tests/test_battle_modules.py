"""tools/battle_modules.py: a module the disc scan lists too is still written; a missing one is named (report 236339)."""
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import battle_modules  # noqa: E402


def module(ident, load, text=0x80, data=0x40):
    end = load + 0x40 + text + data
    return struct.pack('<8I', 0, ident, load, text, data, 0, end - 4, end) + bytes(0x20 + text + data)


class BattleModules(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.build = Path(self.folder.name)
        assets = self.build / 'extract' / 'assets'
        assets.mkdir(parents=True)
        (assets / 'a.bin').write_bytes(module(28, 0x36d900))
        (assets / 'b.bin').write_bytes(module(40, 0x514080))
        self.out = self.build / 'captured_modules'

    def tearDown(self):
        self.folder.cleanup()

    def run_tool(self, listed):
        (self.build / 'extract' / 'modules.json').write_text(json.dumps([{'id': i} for i in listed]))
        env = {k: v for k, v in os.environ.items() if k != 'VP2S_PACKED_ASSETS'}
        subprocess.run([sys.executable, str(ROOT / 'tools' / 'battle_modules.py'), '--build', str(self.build)], check=True,
                       env=env, stdout=subprocess.DEVNULL)

    def test_module_the_disc_scan_lists_too(self):
        self.run_tool([1, 28])
        self.assertTrue((self.out / '0036d900_028.bin').is_file())
        self.assertTrue((self.out / '00514080_040.bin').is_file())

    def test_missing(self):
        self.run_tool([1])
        self.assertEqual(battle_modules.missing(self.out), ['0035ec80_027.bin'])
        (self.out / '0035ec80_027.bin').write_bytes(b'x')
        self.assertEqual(battle_modules.missing(self.out), [])
        (self.out / battle_modules.LIST).write_text('00514080_040.bin\n')
        (self.out / '00514080_040.bin').unlink()
        (self.out / '0036d900_028.bin').write_bytes(b'')
        self.assertEqual(battle_modules.missing(self.out), ['0036d900_028.bin', '00514080_040.bin'])


if __name__ == '__main__':
    unittest.main()
