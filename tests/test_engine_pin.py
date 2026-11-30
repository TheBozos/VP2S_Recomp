"""BozoEngine comes from its releases (cmake/bozo_engine.json, fetched by cmake/bozo_engine_fetch.cmake), not a submodule."""
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class EnginePin(unittest.TestCase):
    def test_engine_is_a_pinned_release(self):
        modules = (ROOT / '.gitmodules').read_text(encoding='utf-8') if (ROOT / '.gitmodules').exists() else ''
        self.assertNotIn('BozoEngine', modules)
        pin = json.loads((ROOT / 'cmake/bozo_engine.json').read_text(encoding='utf-8'))
        self.assertEqual(set(pin), {'version', 'sha256'})
        self.assertRegex(pin['version'], r'^[0-9]+\.[0-9]+\.[0-9]+$')
        self.assertRegex(pin['sha256'], r'^[0-9a-f]{64}$')
        fetch = (ROOT / 'cmake/bozo_engine_fetch.cmake').read_text(encoding='utf-8')
        self.assertIn('EXPECTED_HASH SHA256=${bozo_engine_sha256}', fetch)
        self.assertIn('TLS_VERIFY ON', fetch)
        self.assertIn('/external/BozoEngine/', (ROOT / '.gitignore').read_text(encoding='utf-8').splitlines())


if __name__ == '__main__':
    unittest.main()
