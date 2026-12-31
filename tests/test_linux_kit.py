"""The AppImage's kit (BozoEngine's tools/appimage): vp2s_build.py builds with its compiler and nothing of the system's."""
import os
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
import make_release  # noqa: E402
import vp2s_build  # noqa: E402


def build(folder, bundled):
    kit = Path(folder)/'kit'
    (kit/'deps').mkdir(parents=True)
    (kit/'kit_manifest.json').write_text('{"platform": "linux"}')
    if bundled:
        (kit/'ffmpeg').mkdir()
        (kit/'toolchain/bin').mkdir(parents=True)
        (kit/'toolchain'/vp2s_build.LINUX_KIT_CMAKE).write_text('')
    args = SimpleNamespace(out=str(Path(folder)/'out'), game=None, toolchain=None, fetch_cache=None, ffmpeg=None,
                           kit=str(kit), no_kit=False)
    with patch.dict(os.environ, {'CXXFLAGS': '-O0', 'CPATH': '/x', 'PKG_CONFIG_PATH': '/y'}):
        return kit, args, vp2s_build.Build(args)


class LinuxKit(unittest.TestCase):
    @unittest.skipIf(os.name == 'nt', 'the AppImage is for Linux')
    def test_the_kits_compiler_is_used_alone(self):
        with tempfile.TemporaryDirectory() as folder:
            kit, args, made = build(folder, True)
            self.assertEqual(made.linux_kit, str(kit/'toolchain'))
            self.assertEqual(args.toolchain, made.linux_kit)
            self.assertEqual(made.ffmpeg_root, str(kit/'ffmpeg'))
            for name in ('CXXFLAGS', 'CPATH', 'PKG_CONFIG_PATH'):
                self.assertNotIn(name, made.env)

    def test_without_it_the_systems_compiler_stays(self):
        with tempfile.TemporaryDirectory() as folder:
            _kit, args, made = build(folder, False)
            self.assertIsNone(made.linux_kit)
            self.assertIsNone(args.toolchain)
            self.assertEqual(made.env['CXXFLAGS'], '-O0')

    def test_only_this_games_libraries_are_shipped(self):
        self.assertEqual(sorted(make_release.own_deps({'sdl3': {}, 'imgui': {}, 'wyrmyon': {}})), ['imgui', 'sdl3'])


if __name__ == '__main__':
    unittest.main()
