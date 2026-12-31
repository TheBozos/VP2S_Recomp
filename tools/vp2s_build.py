#!/usr/bin/env python3
"""Builds Valkyrie Profile 2: Silmeria (USA, SLUS-21452) as a native PC game from the player's own disc image.

  python tools/vp2s_build.py --disc "<your disc image>" [--out vp2s_build] [--game <folder>] [--kit <kit>]

Nothing of the game comes with the code: every step reads the player's disc.
  verify    the disc boots SLUS_214.52 with the SHA-1 this port is made for (.iso, or .bin/.cue: converted);
  disc      <game>/disc.iso: the game reads the disc itself (a hard link to the player's .iso on the same drive, else a
            copy); every later step reads this image;
  extract   the SLE key recovered from the disc (tools/vp2_sle_key.py, never printed), the ELF, the overlay and IOP
            modules and the asset files (tools/extract.py, vp2_archives.py, battle_modules.py, vp2_encrypted_assets.py), the modules wrapped as
            ELF images (tools/pipeline.py wrap), and the committed function maps installed for them
            (tools/vp2_function_maps.py: the module images must be the ones the maps were made for);
  convert   textures, meshes and the warp table (tools/vp2_texture_keys.py, vp2_textures.py, vp2_meshes.py,
            vp2_warps.py);
  build     BozoEngine recompiles every module to C++, the converted data is written, and the game is compiled
            (tools/vp2_bozo.py --player: the kit's GCC, CMake, Ninja, FFmpeg and SDL3 / ImGui sources, offline; on
            Linux the system's compiler and FFmpeg, checked first, with the kit's SDL3 / ImGui sources);
  stage     <game>: vp2s-bozo.exe, data\\ (the converted data, hard links into the work folder), disc.iso,
            "Play VP2S.cmd" (Linux: vp2s-bozo, play_vp2s.sh), built_from.ini and built_<version>.ini.
Each step is skipped when an earlier run finished it with the same inputs; --redo <step> runs it and the later ones
again. The work folder <out> keeps the extracted files and the build (about 10 GB); the game folder about 7 GB more
when it is on another drive (else links).

Output for a launcher, one line each on stdout (everything else goes to <out>/logs/<step>.log):
  PROGRESS <step> <i>/<n> <message>     a step starts
  PERCENT <step> <0-100>                within the build step
  SKIP <step> <i>/<n>                   finished by an earlier run
  DONE <step> <i>/<n> <seconds>
  ERROR <step> <message>                then exit code 1
  RESULT <game folder> <launcher>       all done
--progress-lines adds RecompLauncher's "progress <0 to 1> <text>" lines. --check only checks the disc: OK <message>,
or ERROR verify <message> and exit code 1.

Standard library only (Python 3.10+): runs on the build kit's embeddable Python (its python*._pth lists source\\tools).
"""
import argparse
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import battle_modules  # noqa: E402
import vp2_native  # noqa: E402

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
TOOLS = os.path.join(ROOT, 'tools')
ENGINE = os.path.join(ROOT, 'external', 'BozoEngine')
ps2_disc = None  # BozoEngine's tools/native_pack/ps2_disc.py, imported by load_engine()

ELF_NAME = 'SLUS_214.52'
ELF_SHA1 = '0534bfe1a7e6877b4430f2221ea7ce614fea4afd'
OTHER_RELEASES = {
    'SLES_546.45': 'the European release (SLES-54645)',
    'SLPM_666.80': 'the Japanese release (SLPM-66680)',
}
STEPS = ['verify', 'disc', 'extract', 'convert', 'build', 'stage']
STEP_TITLES = {
    'verify': 'Checking the disc',
    'disc': 'Copying the disc image',
    'extract': 'Reading the disc\'s files',
    'convert': 'Converting textures and models',
    'build': 'Recompiling and compiling the game (this takes a while)',
    'stage': 'Assembling the game folder',
}
# Each step's share of the progress bar: its usual minutes on a first build.
STEP_WEIGHTS = {'verify': 1, 'disc': 1, 'extract': 7, 'convert': 14, 'build': 60, 'stage': 1}
GAME_EXE = 'vp2s-bozo'
EXE = '.exe' if os.name == 'nt' else ''
KIT_MANIFEST = 'kit_manifest.json'
# The converted data the game reads, relative to the build tree (bozo/main.cpp, through bozo/native_paths.h): staged
# under <game>/data with the same layout. A directory whose files are in its .pack is staged as the pack and an empty
# directory (bozo/native_asset_pack.h reads <directory>.pack).
DATA_DIRS = ['bozo/images', 'extract/iop']
DATA_FILES = ['bozo/textures.manifest', 'bozo/item_names.txt', 'bozo/warps.tsv', 'native_music/tables.bin',
              'bozo/glyphs/manifest.txt']  # read loose, beside glyphs.pack (bozo/native_glyphs.cpp)
DATA_PACKS = ['bozo/meshes', 'bozo/glyphs', 'bozo/particle_materials', 'vp2_textures']
PROGRESS_LINES = False


class BuildError(Exception):
    pass


def emit(*parts):
    print(' '.join(str(p) for p in parts), flush=True)
    if PROGRESS_LINES:
        line = progress_line(parts)
        if line:
            print(line, flush=True)


def progress_line(parts):
    if len(parts) < 3 or parts[0] not in ('PROGRESS', 'PERCENT') or parts[1] not in STEP_WEIGHTS:
        return None
    step = parts[1]
    pct = int(parts[2]) if parts[0] == 'PERCENT' else 0
    before = sum(STEP_WEIGHTS[s] for s in STEPS[:STEPS.index(step)])
    done = (before + STEP_WEIGHTS[step] * min(max(pct, 0), 100) / 100) / sum(STEP_WEIGHTS.values())
    return 'progress %.3f %s%s' % (min(done, 0.999), STEP_TITLES[step], ' (%d%%)' % pct if parts[0] == 'PERCENT' else '')


def load_engine(path=None):
    """BozoEngine's tree (--engine, else the pinned release in external/BozoEngine: shipped with a release, fetched by
    cmake/bozo_engine_fetch.cmake in a checkout) and its disc reader."""
    global ENGINE, ps2_disc
    if path:
        ENGINE = os.path.abspath(path)
    tools = os.path.join(ENGINE, 'tools', 'native_pack')
    if not path and os.path.exists(os.path.join(ROOT, '.git')) and shutil.which('cmake'):
        subprocess.run([shutil.which('cmake'), '-P', os.path.join(ROOT, 'cmake', 'bozo_engine_fetch.cmake')], check=False)
    if not os.path.isfile(os.path.join(tools, 'ps2_disc.py')):
        raise SystemExit('ERROR verify BozoEngine is missing (%s): the release is incomplete, or in a git checkout run '
                         '"cmake -P cmake/bozo_engine_fetch.cmake"' % ENGINE)
    sys.path.insert(0, tools)
    import ps2_disc as module  # noqa: E402
    ps2_disc = module


def configure_gcc_paths(env, compiler_bin):
    """MinGW's linker paths on the given (ASCII) folder, even if GCC resolves its executable's junction."""
    prefix = os.path.dirname(os.path.abspath(compiler_bin))
    gcc = os.path.join(prefix, 'lib', 'gcc')
    versions = sorted(p for p in glob.glob(os.path.join(gcc, '*', '*')) if os.path.isdir(p))
    if os.name != 'nt' or not versions:
        return
    env['GCC_EXEC_PREFIX'] = gcc.replace('\\', '/') + '/'
    libraries = versions + [os.path.join(prefix, 'x86_64-w64-mingw32', 'lib'), os.path.join(prefix, 'lib')]
    env['LIBRARY_PATH'] = os.pathsep.join(p.replace('\\', '/') for p in libraries if os.path.isdir(p))


LINUX_KIT_CMAKE = 'bozo_toolchain.cmake'  # in the AppImage's kit/toolchain (BozoEngine's tools/appimage)


def use_linux_kit(env):
    """The compiler set an AppImage brings (kit/toolchain) finds its own headers and libraries: none of the player's
    settings may point it at others."""
    for name in ('CC', 'CXX', 'CFLAGS', 'CXXFLAGS', 'CPPFLAGS', 'LDFLAGS', 'CPATH', 'C_INCLUDE_PATH', 'CPLUS_INCLUDE_PATH',
                 'LIBRARY_PATH', 'LD_LIBRARY_PATH', 'LD_PRELOAD', 'GCC_EXEC_PREFIX', 'COMPILER_PATH', 'PKG_CONFIG_PATH',
                 'PKG_CONFIG_LIBDIR', 'PKG_CONFIG_SYSROOT_DIR', 'CMAKE_PREFIX_PATH', 'CMAKE_TOOLCHAIN_FILE',
                 'CMAKE_GENERATOR'):
        env.pop(name, None)


def sha1_file(path):
    h = hashlib.sha1()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def fingerprint(*items):
    return hashlib.sha1(json.dumps(items, sort_keys=True, default=str).encode()).hexdigest()[:16]


def file_stamp(path):
    try:
        st = os.stat(path)
        return [os.path.normcase(os.path.abspath(path)), st.st_size, int(st.st_mtime)]
    except OSError:
        return [path, None]


def tree_stamp(folder, exts=None):
    out = []
    for dirpath, dirnames, filenames in os.walk(folder):
        dirnames[:] = sorted(d for d in dirnames if not d.startswith('.') and d not in ('build', '__pycache__'))
        for name in sorted(filenames):
            if exts and not name.lower().endswith(exts):
                continue
            p = os.path.join(dirpath, name)
            st = os.stat(p)
            out.append((os.path.relpath(p, folder), st.st_size, int(st.st_mtime)))
    return fingerprint(out)


def built_stamp_name():
    """game/built_<version>.ini: the file recomplauncher.json's prepare waits for. The version is the release's
    (release.ini, written by tools/make_release.py), else dev."""
    try:
        with open(os.path.join(ROOT, 'release.ini'), encoding='utf-8') as f:
            found = re.search(r'^version\s*=\s*(\S+)', f.read(), re.M)
    except OSError:
        found = None
    return 'built_%s.ini' % (found.group(1) if found else 'dev')


def link_or_copy(src, dst):
    if os.path.lexists(dst):
        os.remove(dst)
    try:
        os.link(src, dst)
    except OSError:
        shutil.copy2(src, dst)


class Build:
    def __init__(self, args):
        self.args = args
        self.out = os.path.abspath(args.out)
        self.game = os.path.abspath(args.game) if args.game else os.path.join(self.out, 'VP2S')
        self.tree = os.path.join(self.out, 'build')  # the build tree (tools' --build / VP2S_BUILD)
        self.logs = os.path.join(self.out, 'logs')
        self.state_path = os.path.join(self.out, 'vp2s_build_state.json')
        os.makedirs(self.logs, exist_ok=True)
        try:
            with open(self.state_path) as f:
                self.state = json.load(f)
        except (OSError, ValueError):
            self.state = {}
        self.env = dict(os.environ)
        self.step = None
        self.toolchain_bin = None
        self.kit = find_kit(args)
        self.ffmpeg_root = None
        self.linux_kit = None  # the AppImage's compiler set (kit/toolchain)
        if self.kit:
            bundled = os.path.join(self.kit, 'toolchain')
            if os.name != 'nt' and not args.toolchain and os.path.isfile(os.path.join(bundled, LINUX_KIT_CMAKE)):
                self.linux_kit = args.toolchain = bundled
                use_linux_kit(self.env)
            if os.path.isdir(os.path.join(self.kit, 'ucrt64')):
                args.toolchain = args.toolchain or os.path.join(self.kit, 'ucrt64')
            args.fetch_cache = args.fetch_cache or os.path.join(self.kit, 'deps')
            if os.path.isdir(os.path.join(self.kit, 'ffmpeg')):
                self.ffmpeg_root = os.path.join(self.kit, 'ffmpeg')
        if args.ffmpeg:
            self.ffmpeg_root = os.path.abspath(args.ffmpeg)

    def save_state(self):
        tmp = self.state_path + '.tmp'
        with open(tmp, 'w') as f:
            json.dump(self.state, f, indent=1)
        os.replace(tmp, self.state_path)

    def log_path(self):
        return os.path.join(self.logs, self.step + '.log')

    def run(self, cmd, env=None, percent=None, append=True):
        with open(self.log_path(), 'a' if append else 'w', encoding='utf-8', errors='replace') as log:
            log.write('$ %s\n' % subprocess.list2cmdline(cmd))
            log.flush()
            try:
                p = subprocess.Popen(cmd, cwd=ROOT, env=env or self.env, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, bufsize=1, universal_newlines=True,
                                     encoding='utf-8', errors='replace')
            except OSError as e:
                raise BuildError('cannot start %s: %s' % (cmd[0], e.strerror))
            last = -1
            started = time.time()
            for line in p.stdout:
                log.write(line)
                if percent:
                    v = percent(line)
                    if v is not None and v != last:
                        last = v
                        emit('PERCENT', self.step, v)
            code = p.wait()
            log.write('# %.1f s, exit %d\n' % (time.time() - started, code))
        if code != 0:
            with open(self.log_path(), encoding='utf-8', errors='replace') as f:
                tail = f.readlines()[-25:]
            sys.stderr.write(''.join(tail))
            reason = next((t[8:].strip() for t in reversed(tail) if t.startswith('REASON: ')), None)
            if reason:  # the tool knows what the player can do about it
                raise BuildError(reason)
            raise BuildError('%s failed (exit %d); the full output is in %s'
                             % (os.path.basename(next((c for c in cmd if str(c).endswith('.py')), cmd[0])), code,
                                self.log_path()))

    def py(self, tool, *args, env=None, percent=None):
        self.run([sys.executable, '-X', 'utf8', os.path.join(TOOLS, tool)] + [str(a) for a in args],
                 env=env, percent=percent)

    # -- inputs

    def find_toolchain(self):
        if self.toolchain_bin:
            return self.toolchain_bin
        cands = []
        if self.args.toolchain:
            t = os.path.abspath(self.args.toolchain)
            cands.append(t if os.path.isfile(os.path.join(t, 'g++' + EXE)) else os.path.join(t, 'bin'))
        else:
            gxx = shutil.which('g++')
            if gxx:
                cands.append(os.path.dirname(gxx))
            if os.name == 'nt':
                cands.append('C:/msys64/ucrt64/bin')
        for c in cands:
            if all(os.path.isfile(os.path.join(c, t + EXE)) for t in ('g++', 'gcc', 'cmake', 'ninja')):
                self.toolchain_bin = os.path.normpath(c)
                break
        else:
            raise BuildError('no compiler toolchain found (looked in %s): use the build kit, or pass --toolchain <dir> '
                             'with g++, gcc, cmake and ninja (an MSYS2 UCRT64 prefix)' % (', '.join(cands) or 'PATH'))
        self.env['PATH'] = self.toolchain_bin + os.pathsep + self.env.get('PATH', '')
        configure_gcc_paths(self.env, self.toolchain_bin)
        return self.toolchain_bin

    def disc_input(self):
        src = os.path.abspath(self.args.disc)
        if not os.path.exists(src):
            raise BuildError('%s does not exist' % src)
        return src

    def image(self):
        return os.path.join(self.game, 'disc.iso')

    def key_env(self):
        """The tools' environment with the SLE key (tools/slz.py reads VP2S_SLE_KEY) and the build tree."""
        env = dict(self.env)
        with open(os.path.join(self.out, 'sle_key.txt'), encoding='utf-8') as f:
            env['VP2S_SLE_KEY'] = f.read().strip()
        env['VP2S_BUILD'] = self.tree
        env['VP2S_ISO'] = self.image()
        # The extracted files go into one store file (tools/vp2_asset_store.py): ~30,600 loose files cost minutes of
        # real-time-protection scans to write and read back.
        env['VP2S_PACKED_ASSETS'] = '1'
        return env

    def key(self, step):
        prev = lambda s: self.state.get(s, {}).get('key')  # noqa: E731
        tools = lambda *names: [file_stamp(os.path.join(TOOLS, n)) for n in names]  # noqa: E731
        if step == 'verify':
            return fingerprint(file_stamp(self.disc_input()))
        if step == 'disc':
            return fingerprint(prev('verify'), self.game)
        if step == 'extract':
            return fingerprint(prev('disc'), tools('vp2_sle_key.py', 'extract.py', 'vp2_archives.py', 'vp2_encrypted_assets.py', 'slz.py',
                                                    'vp2_native.py', 'vp2_native.c',
                                                    'vp2_asset_store.py',
                                                    'battle_modules.py', 'pipeline.py', 'vp2_function_maps.py'),
                               tree_stamp(os.path.join(ROOT, 'recomp', 'maps')))
        if step == 'convert':
            return fingerprint(prev('extract'), tools('vp2_texture_keys.py', 'vp2_textures.py', 'vp2_meshes.py',
                                                      'vp2_warps.py', 'vp2_asset_pack.py', 'vp2_asset_store.py'))
        if step == 'build':
            return fingerprint(prev('convert'), self.find_toolchain(), self.ffmpeg_root, self.args.fetch_cache,
                               sha1_file(os.path.join(self.linux_kit, '.id')) if self.linux_kit else None,
                               tree_stamp(TOOLS, ('.py',)), tree_stamp(os.path.join(ROOT, 'bozo')),
                               tree_stamp(os.path.join(ROOT, 'port')), tree_stamp(os.path.join(ENGINE, 'runtime')),
                               tree_stamp(os.path.join(ENGINE, 'recompiler')), file_stamp(os.path.join(ROOT, 'cmake',
                                                                                                    'bozo_engine.json')))
        if step == 'stage':
            return fingerprint(prev('build'), self.game)
        raise AssertionError(step)

    # -- steps

    def step_verify(self):
        src = self.disc_input()
        try:
            disc = ps2_disc.Disc(src)
        except ps2_disc.DiscError as e:
            raise BuildError('%s: %s' % (os.path.basename(src), e))
        try:
            boot = disc.boot_elf()
            if not boot or boot.upper() != ELF_NAME:
                raise BuildError(wrong_disc(boot, src))
            digest = hashlib.sha1(disc.read(ELF_NAME)).hexdigest()
        finally:
            disc.close()
        if digest != ELF_SHA1:
            raise BuildError('%s on this disc is not the one VP2S_Recomp supports (SHA-1 %s, expected %s): a different '
                             'printing or a modified or damaged image. Make a fresh 1:1 copy of the USA disc '
                             '(SLUS-21452).' % (ELF_NAME, digest, ELF_SHA1))
        emit('INFO', 'verify', 'USA disc (SLUS-21452), %s SHA-1 ok' % ELF_NAME)

    def step_disc(self):
        """<game>/disc.iso: a hard link to the player's .iso when it is on the same drive, else a copy (a .bin/.cue
        converted to 2048-byte sectors)."""
        src = self.disc_input()
        dest = self.image()
        os.makedirs(self.game, exist_ok=True)
        disc = ps2_disc.Disc(src)
        try:
            img = disc.image
            total = img.size // img.sector_size
            if os.path.exists(dest) and os.path.getsize(dest) == total * 2048 and \
                    os.path.normcase(os.path.abspath(src)) != os.path.normcase(dest):
                os.remove(dest)
            if os.path.normcase(os.path.abspath(src)) == os.path.normcase(dest):
                return
            if img.sector_size == 2048:
                try:
                    os.link(src, dest)
                    return
                except OSError:
                    pass
            free = shutil.disk_usage(self.game).free
            if free < total * 2048 + (2 << 30):
                raise BuildError('not enough free space on %s for the disc image: %.1f GB free, about %.1f GB needed'
                                 % (self.game, free / 2**30, (total * 2048 + (2 << 30)) / 2**30))
            tmp = dest + '.part'
            with open(tmp, 'wb') as f:
                lba = 0
                while lba < total:
                    n = min(4096, total - lba)
                    f.write(img.read_sectors(lba, n))
                    lba += n
                    emit('PERCENT', 'disc', lba * 100 // total)
            os.replace(tmp, dest)
        finally:
            disc.close()

    def step_extract(self):
        free = shutil.disk_usage(self.out).free
        if free < (15 << 30):
            raise BuildError('not enough free space on %s: %.1f GB free, about 15 GB needed (the disc\'s files, the '
                             'converted data and the build)' % (self.out, free / 2**30))
        iso = self.image()
        self.py('vp2_sle_key.py', iso, '--out', os.path.join(self.out, 'sle_key.txt'))
        env = self.key_env()
        env['VP2S_NATIVE_LIB'] = self.native_tools()
        jobs = str(max(1, min(self.args.jobs, 8)))
        extract = os.path.join(self.tree, 'extract')
        # An older build's loose files (before the store): written again into the store now, so dropped.
        shutil.rmtree(os.path.join(extract, 'assets'), ignore_errors=True)
        self.py('extract.py', iso, extract, '--assets', '--jobs', jobs, env=env)
        self.py('vp2_archives.py', iso, '--out', os.path.join(extract, 'assets'), '--jobs', jobs, env=env)
        self.py('battle_modules.py', '--build', self.tree, '--iso', iso, env=env)
        self.py('pipeline.py', '--only', 'wrap', env=env)
        # The battle's encrypted files, after the wrap: their keys come from mod028's image.
        self.py('vp2_encrypted_assets.py', iso, os.path.join(self.tree, 'elf', 'mod028.elf'),
                os.path.join(extract, 'assets'), env=env)
        self.py('vp2_function_maps.py', 'install', '--build', self.tree, env=env)

    def native_tools(self):
        """The extraction's inner loops compiled (tools/vp2_native.c: 40 s instead of 10 minutes at 3 jobs); '' when that
        fails: the tools have the same loops in Python."""
        lib = os.path.join(self.tree, 'vp2_native' + ('.dll' if os.name == 'nt' else '.so'))
        try:
            os.makedirs(self.tree, exist_ok=True)
            gcc = os.path.join(self.find_toolchain(), 'gcc' + EXE)
            r = vp2_native.compile_library(lib, gcc, self.env)
            if r.returncode == 0 and vp2_native.load(lib) is not None:
                return lib
            why = r.stderr.strip()[-300:] or 'the library does not load'
        except OSError as e:
            why = str(e)
        emit('INFO', 'extract', 'the compiled extraction loops are not usable (%s): the slower Python ones are used' % why)
        return ''

    def step_convert(self):
        env = self.key_env()
        assets = os.path.join(self.tree, 'extract', 'assets')
        index = os.path.join(self.tree, 'vp2_texture_index.json')
        self.py('vp2_texture_keys.py', '--assets', assets, '--index', index, env=env)
        self.py('vp2_textures.py', '--assets', assets, '--index', index, '--out', os.path.join(self.tree, 'vp2_textures'),
                '--jobs', str(max(1, self.args.jobs)), env=env)
        self.py('vp2_meshes.py', '--assets', assets, '--out', os.path.join(self.tree, 'vp2_meshes'),
                '--jobs', str(max(1, self.args.jobs)), env=env)
        os.makedirs(os.path.join(self.tree, 'bozo'), exist_ok=True)
        self.py('vp2_warps.py', '--assets', assets, '--out', os.path.join(self.tree, 'bozo', 'warps.tsv'), env=env)

    def missing_modules(self):
        return battle_modules.missing(os.path.join(self.tree, 'captured_modules'))

    def step_build(self):
        gone = self.missing_modules()
        if gone:
            raise BuildError('extracted module files are missing: %s%s in %s. If a security program removed them, allow '
                             'this folder and prepare the game again.' % (', '.join(gone[:4]), ' ...' if len(gone) > 4
                                                                          else '', os.path.join(self.tree, 'captured_modules')))
        env = self.key_env()
        bin_dir = self.find_toolchain()
        env['PATH'] = self.env['PATH']
        cmd = ['vp2_bozo.py', '--build', self.tree, '--stage', 'build', '--player', '--jobs',
               str(max(1, min(self.args.jobs, 16))), '--iso', self.image(), '--toolchain', bin_dir,
               '--engine', ENGINE]
        if self.linux_kit:
            cmd += ['--toolchain-file', os.path.join(self.linux_kit, LINUX_KIT_CMAKE)]
        if self.ffmpeg_root:
            cmd += ['--ffmpeg', self.ffmpeg_root.replace('\\', '/')]
        if self.args.fetch_cache:
            cmd += ['--fetch-cache', os.path.abspath(self.args.fetch_cache)]
        self.py(*cmd, env=env, percent=build_percent)
        if not os.path.isfile(self.exe_path()):
            raise BuildError('the build made no %s' % self.exe_path())

    def exe_path(self):
        return os.path.join(self.tree, 'bozo_port', GAME_EXE + EXE)

    def step_stage(self):
        os.makedirs(self.game, exist_ok=True)
        exe = self.exe_path()
        dest = os.path.join(self.game, GAME_EXE + EXE)
        strip = os.path.join(self.find_toolchain(), 'strip' + EXE)
        if os.path.exists(dest):
            os.remove(dest)
        if os.path.isfile(strip):
            self.run([strip, '--strip-debug', '-o', dest, exe])
        else:
            shutil.copy2(exe, dest)
        data = os.path.join(self.game, 'data')
        if os.path.isdir(data):
            shutil.rmtree(data)  # links only: the work folder keeps the files
        for rel in DATA_DIRS:
            src = os.path.join(self.tree, *rel.split('/'))
            for dirpath, _dirs, names in os.walk(src):
                out = os.path.join(data, rel, os.path.relpath(dirpath, src))
                os.makedirs(out, exist_ok=True)
                for n in names:
                    link_or_copy(os.path.join(dirpath, n), os.path.join(out, n))
        for rel in DATA_PACKS:
            src = os.path.join(self.tree, *rel.split('/')) + '.pack'
            if not os.path.isfile(src):
                raise BuildError('the build made no %s' % src)
            os.makedirs(os.path.join(data, rel), exist_ok=True)
            link_or_copy(src, os.path.join(data, rel) + '.pack')
        for rel in DATA_FILES:
            src = os.path.join(self.tree, *rel.split('/'))
            if not os.path.isfile(src):
                raise BuildError('the build made no %s' % src)
            os.makedirs(os.path.dirname(os.path.join(data, rel)), exist_ok=True)
            link_or_copy(src, os.path.join(data, rel))
        self.drop_copies()
        if os.name == 'nt':
            lines = ['@echo off', 'rem Made by tools/vp2s_build.py: Valkyrie Profile 2: Silmeria, native PC port '
                     '(BozoEngine).', 'cd /d "%~dp0"',
                     'start "" "%%~dp0%s" --window --iso "%%~dp0disc.iso" %%*' % (GAME_EXE + EXE), '']
            with open(os.path.join(self.game, 'Play VP2S.cmd'), 'w', newline='\r\n') as f:
                f.write('\n'.join(lines))
        else:
            sh = os.path.join(self.game, 'play_vp2s.sh')
            with open(sh, 'w', newline='\n') as f:
                f.write('#!/bin/sh\n# Made by tools/vp2s_build.py: Valkyrie Profile 2: Silmeria, native PC port (BozoEngine).\n'
                        'cd "$(dirname "$0")"\nexec ./%s --window --iso "$PWD/disc.iso" "$@"\n' % GAME_EXE)
            os.chmod(sh, 0o755)
        with open(os.path.join(self.game, 'vp2s_build.json'), 'w') as f:
            json.dump({'built': time.strftime('%Y-%m-%d %H:%M:%S'), 'engine': 'BozoEngine', 'elf_sha1': ELF_SHA1,
                       'toolchain': self.find_toolchain(), 'kit': self.kit, 'exe': GAME_EXE + EXE}, f, indent=1)
        emit('INFO', 'stage', '%s, %.1f MB, data staged' % (GAME_EXE + EXE, os.path.getsize(dest) / 1e6))

    def drop_copies(self):
        """What the work folder holds twice (6.5 GB, #25): the loose meshes, now in meshes.pack (a later build makes them
        again from vp2_meshes), and the disc's two data files an older version copied out of the image."""
        shutil.rmtree(os.path.join(self.tree, 'bozo', 'meshes'), ignore_errors=True)
        copies = os.path.join(self.tree, 'extract', 'iso')
        for e in os.scandir(copies) if os.path.isdir(copies) else ():
            if e.is_file(follow_symlinks=False) and e.stat().st_size > 64 << 20:
                os.remove(e.path)

    def write_built_from(self):
        """<game>/built_from.ini and built_<version>.ini: the release (release.ini) this game folder was built from.
        RecompLauncher's prepare waits for the second: after an update it is missing and the game is built again."""
        stamp = os.path.join(ROOT, 'release.ini')
        if os.path.isfile(stamp):
            with open(stamp, encoding='utf-8') as f:
                text = f.read()
        else:
            commit = ''
            try:
                commit = subprocess.run(['git', '-C', ROOT, 'rev-parse', 'HEAD'], stdout=subprocess.PIPE,
                                        stderr=subprocess.DEVNULL, universal_newlines=True).stdout.strip()
            except OSError:
                pass
            text = 'version = dev\ncommit = %s\n' % commit
        body = '\n'.join(l for l in text.splitlines() if l and not l.startswith('#')) + '\n'
        with open(os.path.join(self.game, 'built_from.ini'), 'w', encoding='utf-8', newline='\n') as f:
            f.write('# The VP2S_Recomp code this game folder was built from (tools/vp2s_build.py writes this file).\n')
            f.write(body)
        name = built_stamp_name()
        for old in os.listdir(self.game):
            if re.fullmatch(r'built_\d[\w.\-]*\.ini', old) and old != name:
                os.remove(os.path.join(self.game, old))
        with open(os.path.join(self.game, name), 'w', encoding='utf-8', newline='\n') as f:
            f.write('# The game folder is built from this version (RecompLauncher waits for this file).\n')
            f.write(body)

    def main(self):
        if os.name != 'nt':
            missing = [] if self.linux_kit else linux_missing(self.args.toolchain)
            if missing:
                emit('ERROR', 'verify', linux_missing_message(missing))
                return 1
        redo_from = STEPS.index(self.args.redo) if self.args.redo else len(STEPS)
        n = len(STEPS)
        # Module files gone since the extraction (a security program, a cleaned folder): extracted again. Built without
        # them, the game stopped at its first battle.
        if self.state.get('extract', {}).get('done') and (gone := self.missing_modules()):
            emit('INFO', 'extract', '%d extracted module files are missing (%s): extracting again' % (len(gone), gone[0]))
            redo_from = min(redo_from, STEPS.index('extract'))
        dirty = ran = False
        total_start = time.time()
        for i, step in enumerate(STEPS, 1):
            self.step = step
            try:
                key = self.key(step)
                st = self.state.get(step, {})
                if not dirty and i - 1 < redo_from and st.get('done') and st.get('key') == key:
                    emit('SKIP', step, '%d/%d' % (i, n))
                    if step == self.args.stop_after:
                        return 0
                    continue
                dirty = ran = True
                emit('PROGRESS', step, '%d/%d' % (i, n), STEP_TITLES[step])
                t = time.time()
                self.state[step] = {'done': False}
                self.save_state()
                with open(self.log_path(), 'w', encoding='utf-8') as log:
                    log.write('# %s, %s\n' % (step, time.strftime('%Y-%m-%d %H:%M:%S')))
                getattr(self, 'step_' + step)()
                secs = round(time.time() - t, 1)
                self.state[step] = {'done': True, 'key': self.key(step), 'seconds': secs}
                self.save_state()
                emit('DONE', step, '%d/%d' % (i, n), secs)
                if step == self.args.stop_after:
                    return 0
            except BuildError as e:
                emit('ERROR', step, e)
                return 1
            except KeyboardInterrupt:
                emit('ERROR', step, 'interrupted (run again to resume)')
                return 1
            except Exception as e:  # noqa: BLE001 (one clear line, details in the log)
                import traceback
                with open(os.path.join(self.logs, step + '.log'), 'a') as log:
                    traceback.print_exc(file=log)
                emit('ERROR', step, '%s: %s (details in %s)' % (type(e).__name__, e, self.log_path()))
                return 1
        self.write_built_from()
        launcher = os.path.join(self.game, 'Play VP2S.cmd' if os.name == 'nt' else 'play_vp2s.sh')
        emit('INFO', 'total', '%.1f s' % (time.time() - total_start))
        emit('RESULT', self.game, launcher)
        if PROGRESS_LINES:
            print('progress 1 %s' % ('Ready to play' if ran else 'Already built'), flush=True)
        return 0


# Linux: without the AppImage's kit the build uses the system's compiler and libraries; before anything, what is missing is
# named with the distribution's install command (the launcher shows it). The same list as DC_Recomp's dc_build.py.
LINUX_TOOLS = ('gcc', 'g++', 'cmake', 'ninja', 'pkg-config')
LINUX_MODULES = (('FFmpeg', ('libavcodec', 'libavutil')),
                 ('X11 or Wayland', ('x11|wayland-client',)),
                 ('OpenGL', ('gl|egl',)),
                 ('PipeWire, PulseAudio or ALSA', ('libpipewire-0.3|libpulse|alsa',)))
LINUX_X11_EXTENSIONS = ('xext', 'xcursor', 'xi', 'xfixes', 'xrandr', 'xscrnsaver', 'xtst')
LINUX_PACKAGES = {
    'debian': 'sudo apt install build-essential cmake ninja-build pkg-config python3 libavcodec-dev libavutil-dev '
              'libx11-dev libxext-dev libxrandr-dev libxcursor-dev '
              'libxi-dev libxss-dev libxtst-dev libxfixes-dev libxkbcommon-dev libwayland-dev libdecor-0-dev libegl-dev libgl-dev '
              'libpipewire-0.3-dev libpulse-dev libasound2-dev libudev-dev',
    'fedora': 'sudo dnf install gcc-c++ cmake ninja-build pkgconf python3 ffmpeg-free-devel libX11-devel libXext-devel '
              'libXrandr-devel libXcursor-devel libXi-devel libXScrnSaver-devel libXtst-devel libXfixes-devel libxkbcommon-devel wayland-devel '
              'libdecor-devel mesa-libEGL-devel mesa-libGL-devel pipewire-devel pulseaudio-libs-devel alsa-lib-devel '
              'systemd-devel',
    'arch': 'sudo pacman -S --needed base-devel cmake ninja pkgconf python ffmpeg libx11 libxext libxrandr libxcursor '
            'libxi libxss libxtst libxfixes libxkbcommon wayland libdecor mesa libpipewire libpulse alsa-lib',
    'suse': 'sudo zypper install gcc-c++ cmake ninja pkg-config python3 ffmpeg-7-libavcodec-devel '
            'ffmpeg-7-libavutil-devel '
            'libX11-devel libXext-devel libXrandr-devel libXcursor-devel libXi-devel libXss-devel libXtst-devel libXfixes-devel libxkbcommon-devel '
            'wayland-devel libdecor-devel Mesa-libEGL-devel Mesa-libGL-devel pipewire-devel libpulse-devel '
            'alsa-devel systemd-devel',
}


def linux_family():
    try:
        with open('/etc/os-release', encoding='utf-8') as f:
            fields = dict(l.rstrip('\n').split('=', 1) for l in f if '=' in l)
    except OSError:
        return None
    ids = ' '.join(fields.get(k, '').strip('"') for k in ('ID', 'ID_LIKE')).split()
    for family, names in (('debian', ('debian', 'ubuntu')), ('fedora', ('fedora', 'rhel', 'centos')),
                          ('arch', ('arch', 'archlinux')), ('suse', ('suse', 'opensuse'))):
        if any(i in names or i.startswith('opensuse') and family == 'suse' for i in ids):
            return family
    return None


def linux_missing(toolchain=None):
    """What the Linux build needs and this system lacks: tools on the PATH and pkg-config modules."""
    missing = []
    if not toolchain:
        missing += [t for t in LINUX_TOOLS if not shutil.which(t)]
    elif not shutil.which('pkg-config'):
        missing.append('pkg-config')
    if shutil.which('pkg-config'):
        for what, modules in LINUX_MODULES:
            lacking = [m for m in modules if not any(
                subprocess.run(['pkg-config', '--exists', alt]).returncode == 0 for alt in m.split('|'))]
            if lacking:
                missing.append('%s (%s)' % (what, ', '.join(m.replace('|', ' or ') for m in lacking)))
        if subprocess.run(['pkg-config', '--exists', 'x11']).returncode == 0:
            lacking = [m for m in LINUX_X11_EXTENSIONS if subprocess.run(['pkg-config', '--exists', m]).returncode != 0]
            if lacking:
                missing.append('X11 extensions (%s)' % ', '.join(lacking))
    return missing


def linux_sandbox():
    """The container this build runs in, if any: there the system's own programs are not seen."""
    if os.path.exists('/.flatpak-info'):
        return 'a Flatpak sandbox'
    if os.environ.get('PRESSURE_VESSEL_RUNTIME') or os.environ.get('STEAM_RUNTIME_CONTAINER') or \
            os.path.exists('/run/pressure-vessel'):
        return "Steam's Linux runtime container"
    return None


def linux_steamos():
    try:
        with open('/etc/os-release', encoding='utf-8') as f:
            return any(l.strip() in ('ID=steamos', 'ID="steamos"') for l in f)
    except OSError:
        return False


def linux_missing_message(missing):
    family = linux_family()
    install = LINUX_PACKAGES.get(family)
    text = ('the build needs %s. %s' % (', '.join(missing),
            'Install them with: %s' % install if install else
            'Install your distribution\'s packages for them (GCC, CMake, Ninja, pkg-config, the FFmpeg, X11, Wayland, '
            'OpenGL and audio development files); on Debian or Ubuntu: %s' % LINUX_PACKAGES['debian']))
    # Every tool missing at once (report 206202, SteamOS: "already installed"): most often the build does not see the
    # system's programs at all. Say where it looked, and why it may not see them.
    if all(t in missing for t in LINUX_TOOLS):
        text += '\nNone of them was found on this program\'s PATH: %s' % os.environ.get('PATH', '(empty)')
        sandbox = linux_sandbox()
        if sandbox:
            text += ('\nThe build runs inside %s, which hides the system\'s programs: start the launcher outside it '
                     '(as a normal program, not through Steam or a Flatpak).' % sandbox)
        if linux_steamos():
            text += ('\nSteamOS: its system is read-only and a SteamOS update removes packages installed with pacman. '
                     'The simplest way is a distrobox (for example an Arch box), with the packages above installed '
                     'in it and the launcher started from inside it.')
    return text


def wrong_disc(boot, src):
    if boot and boot.upper() in OTHER_RELEASES:
        return ('%s is %s of Valkyrie Profile 2: Silmeria; VP2S_Recomp only supports the USA disc (SLUS-21452).'
                % (os.path.basename(src), OTHER_RELEASES[boot.upper()]))
    if boot:
        return ('%s boots %s: not Valkyrie Profile 2: Silmeria (USA, SLUS-21452), the only disc VP2S_Recomp supports.'
                % (os.path.basename(src), boot))
    return ('%s: no %s found: not the Valkyrie Profile 2: Silmeria USA disc (SLUS-21452), or not a PS2 disc image.'
            % (os.path.basename(src), ELF_NAME))


def find_kit(args):
    """The build kit: --kit, else <VP2S_Recomp>/kit or <its parent>/kit when it has kit_manifest.json."""
    if args.no_kit:
        return None
    if args.kit:
        kit = os.path.abspath(args.kit)
        if not os.path.isfile(os.path.join(kit, KIT_MANIFEST)):
            raise SystemExit('ERROR kit %s has no %s' % (kit, KIT_MANIFEST))
        return kit
    for kit in (os.path.join(ROOT, 'kit'), os.path.join(os.path.dirname(ROOT), 'kit')):
        if os.path.isfile(os.path.join(kit, KIT_MANIFEST)):
            return kit
    return None


NINJA_RE = re.compile(r'^NINJA (tools|port) (\d+) (\d+)')
GENERATED_RE = re.compile(r'^(main|mod\d+): generated ')
MODULES = 60  # the "generated" lines a build prints: main and 59 modules


class BuildPercent:
    """The build step's share, from vp2_bozo.py's output: the recompiler's own build to 5 %, generating the code
    (one line per module) to 30 %, then compiling the game (ninja's i of n, NINJA lines) to 100 %."""
    def __init__(self):
        self.modules = 0

    def __call__(self, line):
        if GENERATED_RE.match(line):
            self.modules += 1
            return 5 + min(25, self.modules * 25 // MODULES)
        m = NINJA_RE.match(line)
        if m and int(m.group(3)):
            share = int(m.group(2)) / int(m.group(3))
            return int(share * 5) if m.group(1) == 'tools' else 30 + min(70, int(share * 70))
        return None


build_percent = BuildPercent()


def check_disc(path):
    b = Build.__new__(Build)
    b.args = argparse.Namespace(disc=path)
    try:
        b.step_verify()
    except BuildError as e:
        emit('ERROR', 'verify', e)
        return 1
    except Exception as e:  # noqa: BLE001
        emit('ERROR', 'verify', '%s: %s' % (os.path.basename(path), e))
        return 1
    emit('OK', 'USA disc (SLUS-21452)')
    return 0


def make_translation_list(usa, image, out, listing, jobs):
    """A fan translation built on the USA disc (the launcher's Languages tab): tools/language_text_files.py --list
    writes the files it changes to <user>/languages/<code>.txt, which the game reads at start (file numbers only, nothing
    of the disc). The SLE key comes from the build (<out>/sle_key.txt)."""
    key = os.path.join(out, 'sle_key.txt')
    if not os.path.isfile(key):
        emit('ERROR', 'translation', 'build the game first: the translation is read with what the build found on your disc')
        return 1
    if os.path.normcase(os.path.abspath(image)) == os.path.normcase(os.path.abspath(usa)):
        emit('ERROR', 'translation', 'this is your USA disc itself, not a translation of it')
        return 1
    env = dict(os.environ)
    with open(key, encoding='utf-8') as f:
        env['VP2S_SLE_KEY'] = f.read().strip()
    emit('INFO', 'reading the translation (a few minutes)')
    r = subprocess.run([sys.executable, '-X', 'utf8', os.path.join(TOOLS, 'language_text_files.py'), usa, image, '--list',
                        listing, '--jobs', str(jobs)], env=env, capture_output=True, text=True, encoding='utf-8',
                       errors='replace')
    if r.returncode != 0 or not os.path.isfile(listing):
        emit('ERROR', 'translation', (r.stderr.strip().splitlines() or ['the translation could not be read'])[-1])
        return 1
    first = next((l for l in r.stdout.splitlines() if 'text files' in l), '')
    if ': 0 text files' in first:
        os.remove(listing)
        emit('ERROR', 'translation', 'this image changes no text of the USA disc')
        return 1
    emit('OK', 'translation', first.split(': ', 1)[-1])
    return 0


def remove_stale_sources():
    """A release's source folder lists its files (release_files.txt, tools/make_release.py). A newer release unzipped
    over an older one leaves the files it no longer has; CMake globs some folders, so they are removed: regular files
    under the source folder only, never through a link, never Python's caches; then the folders left empty."""
    listing = os.path.join(ROOT, 'release_files.txt')
    if not os.path.isfile(listing):
        return
    with open(listing, encoding='utf-8') as f:
        keep = set(l.strip() for l in f if l.strip())
    removed = 0
    tops = sorted(set(rel.split('/', 1)[0] for rel in keep if '/' in rel))
    linked = lambda p: os.path.islink(p) or (hasattr(os.path, 'isjunction') and os.path.isjunction(p))  # noqa: E731
    for top in tops:
        if top in ('', '.', '..') or os.path.isabs(top) or '\\' in top or ':' in top:
            raise BuildError('invalid source manifest directory: %r' % top)
        base = os.path.abspath(os.path.join(ROOT, top))
        if linked(base):
            continue
        visited = []
        for dirpath, dirs, names in os.walk(base, topdown=True, followlinks=False):
            visited.append(dirpath)
            dirs[:] = [d for d in dirs if d != '__pycache__' and not linked(os.path.join(dirpath, d))]
            for n in names:
                p = os.path.join(dirpath, n)
                rel = os.path.relpath(p, ROOT).replace('\\', '/')
                if rel not in keep and not linked(p) and os.path.isfile(p):
                    os.remove(p)
                    removed += 1
        for dirpath in reversed(visited):
            if not os.listdir(dirpath):
                os.rmdir(dirpath)
    if removed:
        emit('INFO', 'update', '%d files of an earlier release removed from %s' % (removed, ROOT))


SOURCE_TIMES = 'source_times.json'


def settle_source_times(out, kit, now_ns=None):
    """A release zip dates every file at its commit's time, which an unzip takes as local time: ninja (which only
    compares times) then sees files in the future, or a changed file older than its object. The release's source files
    (release_files.txt) and the kit's library sources are re-dated from <out>/source_times.json: a changed or new
    file is dated now, an unchanged one gets its last time back, nothing stays in the future (TMB_Recomp's scheme)."""
    listing = os.path.join(ROOT, 'release_files.txt')
    if not os.path.isfile(listing):
        return
    now = now_ns if now_ns is not None else time.time_ns()
    future = 0
    if kit and os.path.isdir(kit):
        for dirpath, _dirs, names in os.walk(kit):
            for n in names:
                p = os.path.join(dirpath, n)
                try:
                    if os.stat(p).st_mtime_ns > now:
                        os.utime(p, ns=(now, now))
                        future += 1
                except OSError:
                    pass
    files = []
    with open(listing, encoding='utf-8') as f:
        files += [('source/' + l.strip(), os.path.join(ROOT, *l.strip().split('/'))) for l in f if l.strip()]
    deps = os.path.join(kit, 'deps') if kit else None
    if deps and os.path.isdir(deps):
        for dirpath, dirs, names in os.walk(deps):
            dirs.sort()
            for n in sorted(names):
                p = os.path.join(dirpath, n)
                files.append(('deps/' + os.path.relpath(p, deps).replace('\\', '/'), p))
    record_path = os.path.join(out, SOURCE_TIMES)
    try:
        with open(record_path, encoding='utf-8') as f:
            old = json.load(f)
        if not isinstance(old, dict):
            old = None
    except (OSError, ValueError):
        old = None
    built_before = os.path.isfile(os.path.join(out, 'build', 'bozo_port', 'build.ninja'))
    record, changed = {}, 0
    for key, path in files:
        try:
            st = os.stat(path)
        except OSError:
            continue
        mtime = st.st_mtime_ns
        rec = old.get(key) if old else None
        if rec and rec[0] == st.st_size and rec[1] == mtime:
            digest, target = rec[2], mtime
        else:
            digest = sha1_file(path)
            if rec and rec[2] == digest:
                target = rec[1]
            elif rec or old is not None or built_before:
                target = now
                changed += 1
            else:
                target = mtime
        if target > now:
            target = now
            future += 1
        if target != mtime:
            os.utime(path, ns=(target, target))
        record[key] = [st.st_size, target, digest]
    tmp = record_path + '.tmp'
    with open(tmp, 'w', encoding='utf-8') as f:
        json.dump(record, f, separators=(',', ':'))
    os.replace(tmp, record_path)
    if changed or future:
        emit('INFO', 'update', '%d source files dated now (%d changed or new, %d were dated in the future)'
             % (changed + future, changed, future))


# ---- folders whose path is not plain: not ASCII, or with a space (Windows) ----
# MSYS2's binutils open files in the ANSI code page: ld cannot open an object whose path has a character that page
# lacks. And windres runs its preprocessor through cmd.exe with its own path unquoted: under "F:\decomps and recomps"
# it fails ("'F:\decomps' is not recognized", issue #7). So when the code, the work folder, the game folder or the kit
# has a path that is not ASCII or holds a space, the build runs itself
# again through directory junctions with plain names (%ProgramData%\VP2S_Recomp\paths\<hash>-<name>, the same each
# time so CMake's cache stays valid) and removes them afterwards (os.rmdir on a junction never touches its target).

ALIAS_ENV = 'VP2S_BUILD_ALIASED'


def is_ascii(path):
    try:
        path.encode('ascii')
        return True
    except UnicodeEncodeError:
        return False


def is_plain(path):
    """ASCII and no space: a path every tool of the kit takes as it is."""
    return is_ascii(path) and ' ' not in path


def needs_ascii_aliases(args):
    if os.name != 'nt' or os.environ.get(ALIAS_ENV):
        return False
    kit = find_kit(args)
    paths = [ROOT, ENGINE, os.path.abspath(args.out), os.path.abspath(args.game) if args.game else '', kit or '',
             os.path.abspath(args.toolchain) if args.toolchain else '']
    return not all(is_plain(p) for p in paths)


def alias_folder():
    base = os.path.join(os.environ.get('ProgramData') or r'C:\ProgramData', 'VP2S_Recomp', 'paths')
    if is_plain(base):
        return base
    return os.path.join(os.path.splitdrive(os.path.abspath(ROOT))[0] + os.sep, 'VP2S_Recomp_paths')


def make_alias(target, name):
    import _winapi
    target = os.path.abspath(target)
    os.makedirs(target, exist_ok=True)
    folder = alias_folder()
    os.makedirs(folder, exist_ok=True)
    link = os.path.join(folder, hashlib.sha1(os.path.normcase(target).encode('utf-8')).hexdigest()[:10] + '-' + name)
    if os.path.lexists(link):
        remove_alias(link)
    _winapi.CreateJunction(target, link)
    return link


def remove_alias(link):
    if os.path.lexists(link) and (os.path.islink(link) or getattr(os.path, 'isjunction', lambda _p: True)(link)):
        os.rmdir(link)


def run_through_aliases(args):
    kit = find_kit(args)
    links = []
    try:
        root = make_alias(ROOT, 'source')
        links.append(root)
        argv = [sys.executable, '-X', 'utf8', os.path.join(root, 'tools', 'vp2s_build.py')]
        out = make_alias(args.out, 'build')
        links.append(out)
        game = make_alias(args.game or os.path.join(args.out, 'VP2S'), 'game')
        links.append(game)
        replace = {'--out': out, '--game': game}
        if args.toolchain:
            t = make_alias(args.toolchain, 'toolchain')
            links.append(t)
            replace['--toolchain'] = t
        if kit:
            k = make_alias(kit, 'kit')
            links.append(k)
            replace['--kit'] = k
        if args.engine:
            e = make_alias(ENGINE, 'engine')
            links.append(e)
            replace['--engine'] = e
        rest, new, i = sys.argv[1:], [], 0
        while i < len(rest):
            a = rest[i]
            key = a.split('=', 1)[0]
            if key in replace and replace[key]:
                new += [key, replace[key]]
                i += 1 if '=' in a else 2
                continue
            new.append(a)
            i += 1
        for key in ('--game', '--kit'):
            if key in replace and key not in [n.split('=', 1)[0] for n in new]:
                new += [key, replace[key]]
        emit('INFO', 'paths', 'folders with spaces or non-ASCII letters: building through %s' % alias_folder())
        env = dict(os.environ)
        env[ALIAS_ENV] = '1'
        sys.stdout.flush()
        display = [(root, ROOT), (out, os.path.abspath(args.out)),
                   (game, os.path.abspath(args.game or os.path.join(args.out, 'VP2S')))]
        if kit:
            display.append((replace['--kit'], kit))
        proc = subprocess.Popen(argv + new, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                text=True, encoding='utf-8', errors='replace')
        for line in proc.stdout:
            for alias, real in display:
                line = line.replace(alias, real).replace(alias.replace('\\', '/'), real.replace('\\', '/'))
            print(line, end='', flush=True)
        return proc.wait()
    except OSError as e:
        emit('ERROR', 'verify', 'could not make plain-named links to the folders (%s): move the game\'s folder to a '
             'path with plain letters and no space, such as C:\\Games\\VP2S_Recomp' % e)
        return 1
    finally:
        for link in links:
            try:
                remove_alias(link)
            except OSError:
                pass


def main():
    ap = argparse.ArgumentParser(description='Builds Valkyrie Profile 2: Silmeria (USA) as a native PC game from your '
                                             'own disc.')
    ap.add_argument('--disc', help='the disc image (.iso, or .bin/.cue) (default: the disc.iso an earlier build left '
                    'in the game folder)')
    ap.add_argument('--out', default='vp2s_build', help='the work folder; the game ends up in <out>/VP2S')
    ap.add_argument('--game', help='the game folder to stage (default: <out>/VP2S)')
    ap.add_argument('--check', action='store_true', help='only check the disc: OK <message> or ERROR verify <message>')
    ap.add_argument('--translation', metavar='ISO', help='a fan translation built on the USA disc: write the list the '
                    'game reads (--list-out) and stop (needs a finished build: its SLE key)')
    ap.add_argument('--list-out', help='with --translation: the list file (<user>/languages/<code>.txt)')
    ap.add_argument('--engine', help='BozoEngine\'s source tree (default: the pinned release in external/BozoEngine)')
    ap.add_argument('--kit', help='the build kit folder (default: <VP2S_Recomp>/kit or <its parent>/kit if present)')
    ap.add_argument('--no-kit', action='store_true', help='do not use a build kit even if one is found')
    ap.add_argument('--toolchain', help='compiler folder (with bin/g++, cmake, ninja), default: the kit, PATH, '
                    'C:/msys64/ucrt64')
    ap.add_argument('--ffmpeg', help='FFmpeg development tree (default: the kit\'s)')
    ap.add_argument('--fetch-cache', help='folder with sdl3-src and imgui-src (default: the kit\'s deps)')
    # VP2S_BUILD_JOBS: the default job count (tests on a shared PC); else every core but one.
    ap.add_argument('--jobs', type=int, default=int(os.environ.get('VP2S_BUILD_JOBS') or 0) or max(1, (os.cpu_count() or 4) - 1))
    ap.add_argument('--redo', choices=STEPS, help='run this step and the ones after it again')
    ap.add_argument('--stop-after', choices=STEPS, help='stop once this step is done')
    ap.add_argument('--progress-lines', action='store_true', help='also print "progress <0 to 1> <text>" lines, for '
                    'RecompLauncher (recomplauncher.json)')
    args = ap.parse_args()
    global PROGRESS_LINES
    PROGRESS_LINES = args.progress_lines
    if not args.disc:
        kept = os.path.join(os.path.abspath(args.game) if args.game else os.path.join(os.path.abspath(args.out), 'VP2S'),
                            'disc.iso')
        if not os.path.isfile(kept):
            emit('ERROR', 'verify', 'no disc image given (--disc) and none kept from an earlier build: pick your '
                 'Valkyrie Profile 2: Silmeria disc image (USA, SLUS-21452)')
            sys.exit(1)
        args.disc = kept
    load_engine(args.engine)
    if args.check:
        sys.exit(check_disc(args.disc))
    if args.translation:
        if not args.list_out:
            emit('ERROR', 'translation', '--list-out is needed')
            sys.exit(1)
        sys.exit(make_translation_list(args.disc, args.translation, os.path.abspath(args.out), args.list_out, args.jobs))
    os.makedirs(os.path.abspath(args.out), exist_ok=True)
    if not os.environ.get(ALIAS_ENV):
        remove_stale_sources()
        settle_source_times(os.path.abspath(args.out), find_kit(args))
    if needs_ascii_aliases(args):
        sys.exit(run_through_aliases(args))
    sys.exit(Build(args).main())


if __name__ == '__main__':
    main()
