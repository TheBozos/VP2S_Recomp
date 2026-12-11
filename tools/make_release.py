#!/usr/bin/env python3
"""make_release: the player's download, from a commit of this repository: VP2S_Recomp-<version>.zip (its folder
VP2S_Recomp) with the code, the build kit and RecompLauncher's manifest, its SHA-256, the licences and the
corresponding sources of what the kit redistributes. Nothing of the game is in it: the player's PC builds the game
from their own disc (tools/vp2s_build.py). Adapted from TMB_Recomp's tools/make_release.py (the team's scheme).

  python tools/make_release.py --version 0.1.0 --kit D:/tmb_kit_bozo/kit --out D:/BozoScratch/VP2S/release [--with-sources]
  python tools/make_release.py --version 0.1.0 --kit ... --out ... --with-sources --publish [--dry-run]

What it does, from <commit> (default HEAD; only committed files count, the working tree is never read):
  export     git archive of the commit -> source\\, and the BozoEngine release cmake/bozo_engine.json pins ->
             source\\external\\BozoEngine (cmake/bozo_engine_fetch.cmake: the release's archive, SHA-256 checked);
             source\\release.ini stamps the version, the commit and the engine's version; source\\release_files.txt
             lists the files (vp2s_build.py removes what an update no longer has). Audited: no ELF, IRX, disc image,
             pack, generated code or disc file name, and no SLE key.
  kit        the build kit (--kit <dir>, a BozoEngine kit made by TMB_Recomp's tools/make_build_kit.py: the team's
             shared kit), hard-linked into the release. Its SDL3 / Dear ImGui sources must be the archives the pinned
             engine's FetchContent names (same SHA-256). Its python*._pth also lists ..\\..\\source\\tools, so the
             embeddable Python finds the build's modules.
  licences   LICENSES\\: VP2S_Recomp (MIT), BozoEngine (MIT), the kit's components and libraries, SOURCES.txt.
  player     README.txt, CHANGELOG.md (the commit's), recomplauncher.json (prepare's done renamed to
             game/built_<version>.ini) and "Build VP2S.cmd" (the same build without RecompLauncher).
  sources    --with-sources: the MSYS2 source packages and FFmpeg's tarball in VP2S_Recomp-<version>-sources.zip.
  zip        VP2S_Recomp-<version>.zip (entries sorted, every timestamp the commit's), <zip>.sha256,
             RELEASE_NOTES.md. Audited again.
  publish    --publish: a DRAFT GitHub release (gh release create --draft); --dry-run prints the command only.
             Nothing is pushed or published: the owner reviews the draft and publishes it.

  python tools/make_release.py --check-changelog --version 0.1.0
  python tools/make_release.py --verify-zip <out>/VP2S_Recomp-0.1.0.zip
Standard library only (Python 3.8+). Needs git and cmake (the engine fetch); gh only for --publish.
"""
import argparse
import hashlib
import io
import json
import os
import re
import shutil
import stat
import subprocess
import sys
import tarfile
import time
import urllib.request
import zipfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
REPO = 'TheBozos/VP2S_Recomp'
ENGINE_REPO = 'TheBozos/BozoEngine'
ENGINE_DIR = 'external/BozoEngine'
NAME = 'VP2S_Recomp'
TOP = 'VP2S_Recomp'
RECOMPLAUNCHER_JSON = 'recomplauncher.json'
RECOMPLAUNCHER_DONE = b'"{install}/game/built_from.ini"'
VERSION_RE = re.compile(r'^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.-]+)?$')
MSYS2_SOURCES = 'https://repo.msys2.org/mingw/sources/'

# Nothing derived from the game may be in a release: file names and contents that would be.
GAME_EXTENSIONS = ('.elf', '.irx', '.iso', '.bin', '.cue', '.img', '.mdf', '.nrg', '.chd', '.pack', '.pss', '.vag',
                   '.str', '.vb', '.dat', '.cnf', '.mc2', '.ps2', '.tex', '.mesh', '.state', '.p2s')
DISC_NAME_RE = re.compile(r'(^|/)(SCUS|SLUS|SCES|SLES|SLPM)[_-][0-9]{3}\.?[0-9]{2}(\.[0-9]+)?$', re.I)
GAME_DIR_RE = re.compile(r'(^|/)(generated|generated_[a-z]+|game|disc|build|build_[a-z]+|captured_modules|'
                         r'hd_textures)/', re.I)
# Submodule files the build runs (tools/vp2_music.py loads vu1_lift.py), shipped with the submodule's licence.
SUBMODULE_FILES = {'external/PS2Recomp': ['tools/vu1_lift.py', 'LICENSE']}
# Files of the source that are no game data though they look like it (none yet: list them here, with the reason).
SOURCE_ALLOWED = ()


LAUNCHER_EXE = 'VP2S Launcher.exe'
# The launcher's font (launcher/CMakeLists.txt pins the same commit and hash).
EXO2_COMMIT = '1796e34455b893092713d206e7f23e3e07699f00'
EXO2_SHA256 = '205a448676a2586f9c57c25f3d5c58ca8db7e6cf5edf7506783a010c6fe2bfb5'


def release_manifest(manifest, version):
    """The shipped recomplauncher.json: prepare's done names game/built_<version>.ini (the build writes it beside
    built_from.ini), so after an update RecompLauncher finds it missing and builds the game again."""
    if manifest.count(RECOMPLAUNCHER_DONE) != 1:
        raise ReleaseError('recomplauncher.json: prepare.done must be ["{install}/game/built_from.ini"]')
    return manifest.replace(RECOMPLAUNCHER_DONE, b'"{install}/game/built_%s.ini"' % version.encode())


def game_name(rel):
    """True when a release path is named like the game's files or the build's output folders."""
    return bool(DISC_NAME_RE.search(rel) or (not rel.startswith('kit/') and GAME_DIR_RE.search(rel)))


class ReleaseError(Exception):
    pass


def log(*a):
    print(*a, flush=True)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def find_git():
    for c in (shutil.which('git'), r'C:\Program Files\Git\cmd\git.exe'):
        if c and os.path.isfile(c):
            return c
    raise ReleaseError('git is needed')


def git(*args, cwd=ROOT, binary=False):
    p = subprocess.run([find_git(), '-C', cwd] + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise ReleaseError('git %s: %s' % (' '.join(args), p.stderr.decode('utf-8', 'replace').strip()))
    return p.stdout if binary else p.stdout.decode('utf-8').strip()


def rmtree(path):
    """Removes a tree this script made; a junction or symlink is unlinked, never followed."""
    if not os.path.lexists(path):
        return
    if os.path.islink(path) or (hasattr(os.path, 'isjunction') and os.path.isjunction(path)):
        os.unlink(path)
        return

    def onerror(func, p, _exc):
        os.chmod(p, stat.S_IWRITE)
        func(p)
    if sys.version_info >= (3, 12):
        shutil.rmtree(path, onexc=onerror)
    else:
        shutil.rmtree(path, onerror=onerror)


def dir_size(path):
    total = 0
    for dirpath, _dirs, names in os.walk(path):
        for n in names:
            total += os.path.getsize(os.path.join(dirpath, n))
    return total


def clean_env(extra_path=()):
    """The Windows folders only, plus extra_path first (as make_build_kit): nothing from MSYS2, git or a Python."""
    sysroot = os.environ.get('SystemRoot', r'C:\Windows')
    keep = ('SystemRoot', 'SystemDrive', 'windir', 'TEMP', 'TMP', 'USERPROFILE', 'APPDATA', 'LOCALAPPDATA',
            'NUMBER_OF_PROCESSORS', 'PROCESSOR_ARCHITECTURE', 'PROCESSOR_IDENTIFIER', 'ComSpec', 'PATHEXT',
            'HOMEDRIVE', 'HOMEPATH', 'USERNAME', 'ProgramData', 'OS')
    env = {k: v for k, v in os.environ.items() if k in keep}
    env['PATH'] = os.pathsep.join(list(extra_path) + [os.path.join(sysroot, 'System32'), sysroot,
                                                      os.path.join(sysroot, 'System32', 'Wbem')])
    return env


def run(cmd, cwd=None, env=None, logfile=None):
    log('  $ ' + subprocess.list2cmdline(cmd))
    p = subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       universal_newlines=True, encoding='utf-8', errors='replace')
    if logfile:
        with open(logfile, 'a', encoding='utf-8') as f:
            f.write('$ %s\n%s\n' % (subprocess.list2cmdline(cmd), p.stdout))
    if p.returncode != 0:
        sys.stderr.write(p.stdout[-6000:])
        raise ReleaseError('%s failed (exit %d)' % (os.path.basename(cmd[0]), p.returncode))
    return p.stdout


def link_tree(src, dst, skip=(), copy=()):
    """dst as a copy of src made of hard links (a copy where linking fails: another drive), but the relative paths in
    `copy` (files something will rewrite in place) copied, and the top-level names in `skip` left out."""
    for dirpath, dirs, names in os.walk(src):
        rel_dir = os.path.relpath(dirpath, src)
        if rel_dir == '.':
            dirs[:] = [d for d in dirs if d not in skip]
            names = [n for n in names if n not in skip]
        os.makedirs(os.path.join(dst, rel_dir), exist_ok=True)
        for n in names:
            s = os.path.join(dirpath, n)
            d = os.path.join(dst, rel_dir, n)
            rel = os.path.normpath(os.path.join(rel_dir, n)).replace('\\', '/')
            if rel in copy:
                shutil.copy2(s, d)
                continue
            try:
                os.link(s, d)
            except OSError:
                shutil.copy2(s, d)


def extract_tar_stream(cmd, dst, cwd):
    """A `git archive` (tar on stdout) unpacked into dst; links and absolute or parent paths refused."""
    p = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        with tarfile.open(fileobj=p.stdout, mode='r|') as tf:
            for m in tf:
                name = m.name
                if name.startswith('/') or '..' in name.split('/') or m.issym() or m.islnk():
                    raise ReleaseError('unexpected entry in the archive: %s' % name)
                target = os.path.join(dst, *name.split('/'))
                if m.isdir():
                    os.makedirs(target, exist_ok=True)
                elif m.isfile():
                    os.makedirs(os.path.dirname(target), exist_ok=True)
                    with tf.extractfile(m) as src, open(target, 'wb') as out:
                        shutil.copyfileobj(src, out)
                    if m.mode & 0o111:
                        os.chmod(target, 0o755)
                    os.utime(target, (m.mtime, m.mtime))
    except BaseException:
        p.kill()
        p.communicate()
        raise
    # Tar readers stop at the end marker before all record padding has necessarily left stdout. Drain stdout and
    # stderr together: waiting on stderr alone can deadlock git archive on Windows' small pipe buffer.
    _padding, err = p.communicate()
    err = err.decode('utf-8', 'replace')
    if p.returncode != 0:
        raise ReleaseError('%s: %s' % (' '.join(cmd[1:4]), err.strip()))


def audit_tree(folder, allow_pe=False, rel_prefix=''):
    """The problems that would put something of the game in the release: names (disc files, generated folders, the
    game's file types) and contents (ELF, a PS2 IRX, an ISO9660 volume, a pack's magic). Returns a list of strings."""
    problems = []
    for dirpath, _dirs, names in os.walk(folder):
        for n in names:
            p = os.path.join(dirpath, n)
            rel = os.path.relpath(p, folder).replace('\\', '/')
            low = n.lower()
            if low.endswith(GAME_EXTENSIONS) and not allowed_extension(rel):
                problems.append('%s: a file type of the game' % rel)
            if game_name(rel_prefix + rel):
                problems.append('%s: a disc file name or a generated / game folder' % rel)
            with open(p, 'rb') as f:
                head = f.read(4)
                if head == b'\x7fELF':
                    problems.append('%s: an ELF file' % rel)
                if not allow_pe and head[:2] == b'MZ':
                    problems.append('%s: an executable' % rel)
                if os.path.getsize(p) > 0x8006:
                    f.seek(0x8001)
                    if f.read(5) == b'CD001':
                        problems.append('%s: an ISO9660 volume' % rel)
    return problems


def allowed_extension(rel):
    """Files of the toolchain or the libraries that share an extension with the game's (Real-ESRGAN's model: .bin)."""
    return rel.startswith(('kit/ucrt64/', 'kit/deps/', 'kit/python/', 'kit/ffmpeg/', 'kit/sources/',
                           'kit/realesrgan/')) and \
        not rel.lower().endswith(('.elf', '.irx', '.iso', '.pack', '.pss', '.vag', '.cue'))


def parse_ini(path):
    out = {}
    if os.path.isfile(path):
        with open(path, encoding='utf-8') as f:
            for line in f:
                if '=' in line and not line.lstrip().startswith('#'):
                    k, v = line.split('=', 1)
                    out[k.strip()] = v.strip()
    return out


def remove_bytecode_caches(folder):
    """Python's bytecode caches (__pycache__/) a step left in the release folder (importing a tool from the
    exported source writes one): they hold the build machine's paths, and the player's Python makes its own."""
    for dirpath, dirnames, _files in os.walk(folder):
        if '__pycache__' in dirnames:
            rmtree(os.path.join(dirpath, '__pycache__'))
            dirnames.remove('__pycache__')


def download(url, dest, expect_sha256=None, allowed_prefix=None):
    if allowed_prefix and not url.startswith(allowed_prefix):
        raise ReleaseError('refusing to download %s (only %s)' % (url, allowed_prefix))
    if os.path.isfile(dest) and (not expect_sha256 or sha256_file(dest) == expect_sha256):
        return dest
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    log('  downloading %s' % url)
    tmp = dest + '.part'
    req = urllib.request.Request(url, headers={'User-Agent': 'VP2S_Recomp-make_release'})
    with urllib.request.urlopen(req, timeout=60) as r, open(tmp, 'wb') as f:
        shutil.copyfileobj(r, f, 1 << 20)
    if expect_sha256 and sha256_file(tmp) != expect_sha256:
        os.remove(tmp)
        raise ReleaseError('%s: SHA-256 differs from the pinned one' % url)
    os.replace(tmp, dest)
    return dest


def url_exists(url):
    req = urllib.request.Request(url, method='HEAD', headers={'User-Agent': 'VP2S_Recomp-make_release'})
    try:
        with urllib.request.urlopen(req, timeout=30) as r:
            return r.status == 200
    except Exception:
        return False


def zip_dir(folder, zip_path, top, date_time, compress=True):
    """A reproducible zip: entries sorted, every timestamp date_time, fixed permissions; directories as entries."""
    tmp = zip_path + '.part'
    method = zipfile.ZIP_DEFLATED if compress else zipfile.ZIP_STORED
    entries = []
    for dirpath, dirs, names in os.walk(folder):
        dirs.sort()
        rel_dir = os.path.relpath(dirpath, folder).replace('\\', '/')
        rel_dir = '' if rel_dir == '.' else rel_dir + '/'
        entries.append((top + '/' + rel_dir, None))
        for n in sorted(names):
            entries.append((top + '/' + rel_dir + n, os.path.join(dirpath, n)))
    entries.sort(key=lambda e: e[0])
    with zipfile.ZipFile(tmp, 'w', method, compresslevel=9 if compress else None) as zf:
        for name, path in entries:
            info = zipfile.ZipInfo(name, date_time)
            info.create_system = 0  # MS-DOS: no Unix permissions to differ between machines
            if path is None:
                info.external_attr = 0x10  # directory
                zf.writestr(info, b'')
                continue
            info.compress_type = method
            if compress:  # a hand-made ZipInfo has no level: the ZipFile's is not applied to it
                info.compress_level = 9
                info._compresslevel = 9
            info.external_attr = 0x20  # archive bit
            with open(path, 'rb') as src, zf.open(info, 'w', force_zip64=True) as dst:
                shutil.copyfileobj(src, dst, 1 << 20)
    os.replace(tmp, zip_path)


def write_sha256(path):
    digest = sha256_file(path)
    with open(path + '.sha256', 'w', newline='\n') as f:
        f.write('%s *%s\n' % (digest, os.path.basename(path)))
    return digest


def sha256_matches(path):
    """True when <path>.sha256 holds path's SHA-256."""
    with open(path + '.sha256') as f:
        return f.read().split()[0].lower() == sha256_file(path)


def write_text(path, text, crlf=False, bom=False):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8-sig' if bom else 'utf-8', newline='\r\n' if crlf else '\n') as f:
        f.write(text)




CHANGELOG_HEADING = re.compile(r'^##[ \t]+\[?([^\]\s]+)\]?(.*)$', re.M)


def changelog_section(text, version):
    """The body of the "## [version] - date" section of a Keep a Changelog text (up to the next "## " heading), the
    link references removed, stripped; None when missing, empty, or the version is "Unreleased"."""
    if version.lower() == 'unreleased':
        return None
    text = text.replace('\r\n', '\n')
    heads = list(CHANGELOG_HEADING.finditer(text))
    for i, m in enumerate(heads):
        if m.group(1).lstrip('vV') != version:
            continue
        end = heads[i + 1].start() if i + 1 < len(heads) else len(text)
        body = re.sub(r'^\[[^\]]+\]:\s*\S+\s*$', '', text[m.end():end], flags=re.M).strip()
        return body if re.search(r'\w', body) else None
    return None



def link_tree_file(src, dst):
    try:
        os.link(src, dst)
    except OSError:
        shutil.copy2(src, dst)


def licence_files_in_source_package(path):
    """{name: bytes} of the licence files at the top of the upstream tarball inside an MSYS2 source package (the
    package's folder holds the PKGBUILD, patches and that tarball)."""
    found = {}
    try:
        with tarfile.open(path) as outer:
            for m in outer.getmembers():
                base = m.name.rsplit('/', 1)[-1]
                if not m.isfile():
                    continue
                if re.match(r'(LICEN[CS]E|COPYING|COPYRIGHT)', base, re.I) and m.name.count('/') <= 1:
                    found[base] = outer.extractfile(m).read()
                elif re.search(r'\.tar\.(gz|xz|bz2|zst)$|\.tgz$', base) and m.size < 400 << 20:
                    data = outer.extractfile(m).read()
                    try:
                        with tarfile.open(fileobj=io.BytesIO(data)) as inner:
                            for im in inner.getmembers():
                                ib = im.name.rsplit('/', 1)[-1]
                                if im.isfile() and im.name.count('/') == 1 and \
                                        re.match(r'(LICEN[CS]E|COPYING|COPYRIGHT)', ib, re.I):
                                    found[ib] = inner.extractfile(im).read()
                    except (tarfile.TarError, EOFError, OSError):
                        pass
    except (tarfile.TarError, EOFError, OSError):
        return {}
    return found



# ---- the release ----

class Release:
    def __init__(self, args):
        self.args = args
        self.out = os.path.abspath(args.out)
        if (os.path.normcase(self.out) + os.sep).startswith(os.path.normcase(ROOT) + os.sep):
            raise ReleaseError('--out must be outside the repository (a release is never committed)')
        self.commit = git('rev-parse', '--verify', (args.commit or 'HEAD') + '^{commit}')
        self.version = args.version or self.tag_version()
        if not VERSION_RE.match(self.version):
            raise ReleaseError('version %r: expected MAJOR.MINOR.PATCH[-prerelease]' % self.version)
        self.name = '%s-%s' % (NAME, self.version)
        self.downloads = os.path.abspath(args.downloads or os.path.join(self.out, 'downloads'))
        self.work = os.path.join(self.out, 'work', self.version)
        self.stage = os.path.join(self.out, self.name)
        self.source = os.path.join(self.stage, 'source')
        self.kit = os.path.join(self.stage, 'kit')
        self.zip = os.path.join(self.out, self.name + '.zip')
        self.sources_zip = os.path.join(self.out, self.name + '-sources.zip')
        self.commit_date = int(git('show', '-s', '--format=%ct', self.commit))
        self.engine_version = None
        self.manifest = None
        self.msys_sources = []

    def tag_version(self):
        try:
            tag = git('describe', '--tags', '--exact-match', self.commit)
        except ReleaseError:
            raise ReleaseError('the commit has no tag: pass --version')
        return tag[1:] if tag[:1] in 'vV' else tag

    def zip_time(self):
        return time.gmtime(max(self.commit_date, 315532800 + 86400))[:6]

    # -- export

    def step_export(self):
        rmtree(self.stage)
        os.makedirs(self.source)
        extract_tar_stream([find_git(), 'archive', '--format=tar', self.commit], self.source, ROOT)
        with open(os.path.join(self.source, 'cmake', 'bozo_engine.json'), encoding='utf-8') as f:
            self.engine_version = json.load(f)['version']
        cmake = shutil.which('cmake') or next((c for c in ('C:/msys64/ucrt64/bin/cmake.exe',) if os.path.isfile(c)), None)
        if not cmake:
            raise ReleaseError('no cmake: it fetches the BozoEngine release (cmake/bozo_engine_fetch.cmake)')
        os.makedirs(self.downloads, exist_ok=True)
        run([cmake, '-DBOZO_ENGINE_DOWNLOADS=' + self.downloads, '-P',
             os.path.join(self.source, 'cmake', 'bozo_engine_fetch.cmake')])
        self.export_submodule_files()
        files = sorted(os.path.relpath(os.path.join(d, n), self.source).replace('\\', '/')
                       for d, _s, names in os.walk(self.source) for n in names)
        files += ['release.ini', 'release_files.txt']
        write_text(os.path.join(self.source, 'release_files.txt'), '\n'.join(sorted(set(files))) + '\n')
        write_text(os.path.join(self.source, 'release.ini'),
                   '# The VP2S_Recomp release this folder is (tools/make_release.py writes this file).\n'
                   'version = %s\ncommit = %s\nengine = BozoEngine\nengine_version = %s\ndate = %s\n'
                   % (self.version, self.commit, self.engine_version,
                      time.strftime('%Y-%m-%d', time.gmtime(self.commit_date))))
        problems = [p for p in audit_tree(self.source, rel_prefix='source/') if p.split(':')[0] not in SOURCE_ALLOWED]
        problems += self.key_audit(self.source)
        if problems:
            raise ReleaseError('the source export holds what looks like game data:\n  ' + '\n  '.join(problems[:20]))
        n = sum(len(f) for _d, _s, f in os.walk(self.source))
        log('  source: %s + BozoEngine %s, %d files, %.1f MB, audited' % (self.commit[:12], self.engine_version, n,
                                                                         dir_size(self.source) / 1e6))

    def export_submodule_files(self):
        """The few files of the PS2Recomp submodule the build runs (SUBMODULE_FILES), at the commit the release's
        commit pins, with the submodule's licence: git archive leaves submodules out."""
        for module, paths in SUBMODULE_FILES.items():
            entry = git('ls-tree', self.commit, module).split()
            if len(entry) < 3 or entry[1] != 'commit':
                raise ReleaseError('%s is not a submodule at %s' % (module, self.commit[:12]))
            sub = os.path.join(ROOT, *module.split('/'))
            for rel in paths:
                data = git('show', '%s:%s' % (entry[2], rel), cwd=sub, binary=True)
                dest = os.path.join(self.source, *module.split('/'), *rel.split('/'))
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                with open(dest, 'wb') as f:
                    f.write(data)
            log('  %s at %s: %s' % (module, entry[2][:12], ', '.join(paths)))

    @staticmethod
    def key_audit(folder):
        """The SLE key (this machine's build/sle_key.txt, when there is one) in no file, in hex or as bytes."""
        try:
            with open(os.path.join(ROOT, 'build', 'sle_key.txt'), encoding='utf-8') as f:
                key = bytes.fromhex(f.read().strip())
        except (OSError, ValueError):
            return []
        needles = [key, key.hex().encode(), key.hex().upper().encode()]
        problems = []
        for dirpath, _dirs, names in os.walk(folder):
            for n in names:
                p = os.path.join(dirpath, n)
                with open(p, 'rb') as f:
                    data = f.read()
                if any(k in data for k in needles):
                    problems.append('%s: holds the SLE key' % os.path.relpath(p, folder))
        return problems

    # -- the kit

    def step_kit(self):
        rmtree(self.kit)
        src = os.path.abspath(self.args.kit)
        if not os.path.isfile(os.path.join(src, 'kit_manifest.json')):
            raise ReleaseError('%s has no kit_manifest.json (--kit)' % src)
        pth = [os.path.join('python', n).replace('\\', '/') for n in os.listdir(os.path.join(src, 'python'))
               if n.endswith('._pth')]
        if len(pth) != 1:
            raise ReleaseError('the kit\'s Python has %d ._pth files, expected one' % len(pth))
        link_tree(src, self.kit, skip=('.parts', 'realesrgan'), copy=set(['kit_manifest.json'] + pth))
        with open(os.path.join(self.kit, 'kit_manifest.json')) as f:
            self.manifest = json.load(f)
        if self.manifest.get('engine') != 'BozoEngine':
            raise ReleaseError('%s is not a BozoEngine kit' % src)
        self.check_kit_deps()
        # The embeddable Python ignores PYTHONPATH and the script's folder: its ._pth lists where modules are.
        path = os.path.join(self.kit, *pth[0].split('/'))
        with open(path, encoding='utf-8') as f:
            lines = f.read().splitlines()
        if '../../source/tools' not in lines:
            lines.insert(1, '../../source/tools')
        write_text(path, '\n'.join(lines) + '\n')
        log('  kit: %.1f MB (made %s)' % (dir_size(self.kit) / 1e6, self.manifest.get('made')))

    def check_kit_deps(self):
        """The kit's SDL3 / Dear ImGui sources are the archives the pinned engine's runtime/CMakeLists.txt fetches."""
        with open(os.path.join(self.source, *ENGINE_DIR.split('/'), 'runtime', 'CMakeLists.txt'), encoding='utf-8') as f:
            text = f.read()
        wrong = []
        for name, info in self.manifest['deps'].items():
            if info['sha256'].lower() not in text.lower():
                wrong.append('%s %s' % (name, info['version']))
            if not os.path.isdir(os.path.join(self.kit, 'deps', name + '-src')):
                wrong.append('%s: no deps/%s-src' % (name, name))
        if sorted(self.manifest['deps']) != ['imgui', 'sdl3']:
            wrong.append('deps %s (expected imgui, sdl3)' % sorted(self.manifest['deps']))
        if wrong:
            raise ReleaseError('the kit\'s libraries are not the pinned engine\'s (%s): make a kit for BozoEngine %s'
                               % (', '.join(wrong), self.engine_version))

    # -- licences and sources

    def msys_packages(self):
        return sorted(self.manifest['toolchain']['msys2_packages'].items())

    @staticmethod
    def source_names(base, version):
        v = version.replace(':', '~')
        return ['%s-%s.src.tar.%s' % (base, v, ext) for ext in ('zst', 'gz', 'xz')]

    def step_licenses(self):
        lic = os.path.join(self.stage, 'LICENSES')
        rmtree(lic)
        for name, src in (('VP2S_Recomp', os.path.join(self.source, 'LICENSE')),
                          ('BozoEngine', os.path.join(self.source, *ENGINE_DIR.split('/'), 'LICENSE')),
                          ('PS2Recomp', os.path.join(self.source, 'external', 'PS2Recomp', 'LICENSE'))):
            if not os.path.isfile(src):
                raise ReleaseError('%s has no LICENSE at this commit (%s)' % (name, src))
            os.makedirs(os.path.join(lic, name))
            shutil.copy2(src, os.path.join(lic, name, 'LICENSE'))
        shutil.copytree(os.path.join(self.kit, 'licenses'), os.path.join(lic, 'kit'))
        tool_lic = os.path.join(lic, 'kit', 'toolchain')
        missing = []
        for name, info in self.msys_packages():
            d = os.path.join(tool_lic, name)
            if os.path.isdir(d) and os.listdir(d):
                continue
            missing.append(name)
            os.makedirs(d, exist_ok=True)
            write_text(os.path.join(d, 'NOTE.txt'),
                       '%s %s: MSYS2 installs no licence file for this package. Its licence field: %s.\n'
                       'The full terms are in its source package: %s%s\n'
                       % (info['package'], info['version'], info['license'].replace('spdx:', ''), MSYS2_SOURCES,
                          self.source_names(info['base'], info['version'])[0]), crlf=True)
        for name in sorted(os.listdir(os.path.join(self.kit, 'deps'))):
            src = os.path.join(self.kit, 'deps', name)
            files = [n for n in os.listdir(src) if re.match(r'(LICEN[CS]E|COPYING|NOTICE)', n, re.I)
                     and os.path.isfile(os.path.join(src, n))]
            if files:
                d = os.path.join(lic, 'libraries', name[:-4] if name.endswith('-src') else name)
                os.makedirs(d, exist_ok=True)
                for n in files:
                    shutil.copy2(os.path.join(src, n), d)
        d = os.path.join(lic, 'launcher-font-exo2')
        os.makedirs(d, exist_ok=True)
        shutil.copy2(os.path.join(self.font_dir(), 'OFL.txt'), os.path.join(d, 'OFL.txt'))
        self.missing_licenses = missing
        self.write_sources_txt(lic)
        write_text(os.path.join(lic, 'README.txt'), LICENSES_README.format(name=self.name), crlf=True)
        log('  LICENSES: %d files' % sum(len(f) for _d, _s, f in os.walk(lic)))

    def write_sources_txt(self, lic):
        m = self.manifest
        lines = [
            '%s: where the source of everything in this download is' % self.name,
            '',
            'VP2S_Recomp (source\\, this release\'s code; MIT, LICENSES\\VP2S_Recomp)',
            '  https://github.com/%s/tree/%s' % (REPO, self.commit),
            'BozoEngine, the recompiler and runtime the game is built on (source\\external\\BozoEngine; MIT)',
            '  https://github.com/%s/releases/tag/v%s' % (ENGINE_REPO, self.engine_version),
            'PS2Recomp (The Bozos\' fork, GPL-3.0): source\\external\\PS2Recomp\\tools\\vu1_lift.py, its source itself',
            '  https://github.com/TheBozos/PS2Recomp',
            'Exo 2, the launcher\'s font, embedded in VP2S Launcher.exe (SIL Open Font License 1.1, LICENSES\\launcher-font-exo2)',
            '  https://github.com/google/fonts/tree/%s/ofl/exo2' % EXO2_COMMIT,
            '',
            'The build kit (kit\\) redistributes these programs and libraries unmodified. Their corresponding source:',
            '',
            '1. MSYS2 UCRT64 packages (GCC, binutils, mingw-w64, winpthreads, CMake, Ninja and the DLLs they load):',
            '   the binaries in kit\\ucrt64 are those packages\' files, unmodified (some files left out). Each source',
            '   package below is the exact source the binaries were built from. They are attached to the same GitHub',
            '   release as %s-sources.zip, and are at the addresses below on MSYS2\'s repository.' % self.name,
            '',
        ]
        by_file = {e[4]: e for e in self.msys_sources}
        for name, info in self.msys_packages():
            files = self.source_names(info['base'], info['version'])
            entry = next((by_file[f] for f in files if f in by_file), None)
            fname = entry[4] if entry else files[0]
            lines.append('   %-40s %-28s %s' % (info['package'], info['version'], info['license'].replace('spdx:', '')))
            lines.append('      %s%s' % (MSYS2_SOURCES, fname))
            if entry:
                lines.append('      SHA-256 %s' % entry[5])
        ff = m['ffmpeg']
        lines += [
            '',
            '2. FFmpeg %s (LGPL-2.1-or-later), built static into the game from the official release tarball:' % ff['version'],
            '   kit\\sources\\%s (also in %s-sources.zip)' % (os.path.basename(ff['url']), self.name),
            '   %s  SHA-256 %s' % (ff['url'], ff['sha256']),
            '   configured: %s' % ' '.join(ff['configure']),
            '',
            '3. Python %s (PSF-2.0, not copyleft): %s' % (m['python']['version'], m['python']['url']),
            '',
            '4. Libraries built from source on your PC (kit\\deps, the sources themselves):',
        ]
        for name, info in sorted(m['deps'].items()):
            lines.append('   %-6s %s (%s)' % (name, info['version'], info['license']))
            lines.append('          %s  SHA-256 %s' % (info['url'], info['sha256']))
        lines += [
            '',
            'Written offer: for at least three years from the date of this release, the authors (The Bozos,',
            'https://github.com/%s/issues) will provide anyone with a copy of the corresponding source' % REPO,
            'of the GPL / LGPL binaries in this download, on a medium customarily used for software interchange, for',
            'no more than the cost of providing it. The sources zip attached to the release is that source.',
            '',
        ]
        write_text(os.path.join(lic, 'SOURCES.txt'), '\n'.join(lines), crlf=True)

    def step_sources(self):
        cache = os.path.join(self.downloads, 'msys2-sources')
        os.makedirs(cache, exist_ok=True)
        seen = set()
        self.msys_sources = []
        for name, info in self.msys_packages():
            key = (info['base'], info['version'])
            if key in seen:
                continue
            seen.add(key)
            got = None
            for fname in self.source_names(*key):
                dest = os.path.join(cache, fname)
                if os.path.isfile(dest) or url_exists(MSYS2_SOURCES + fname):
                    download(MSYS2_SOURCES + fname, dest, allowed_prefix=MSYS2_SOURCES)
                    got = fname
                    break
            if not got:
                raise ReleaseError('no source package for %s %s on %s' % (key[0], key[1], MSYS2_SOURCES))
            self.msys_sources.append((info['base'], info['version'], info['license'], MSYS2_SOURCES + got, got,
                                      sha256_file(os.path.join(cache, got))))
        self.licenses_from_sources(cache)
        self.write_sources_txt(os.path.join(self.stage, 'LICENSES'))
        root = os.path.join(self.work, 'sources-zip')
        rmtree(root)
        os.makedirs(os.path.join(root, 'msys2'))
        for e in self.msys_sources:
            link_tree_file(os.path.join(cache, e[4]), os.path.join(root, 'msys2', e[4]))
        os.makedirs(os.path.join(root, 'ffmpeg'))
        ff = os.path.join(self.kit, 'sources', os.path.basename(self.manifest['ffmpeg']['url']))
        link_tree_file(ff, os.path.join(root, 'ffmpeg', os.path.basename(ff)))
        shutil.copy2(os.path.join(self.stage, 'LICENSES', 'SOURCES.txt'), os.path.join(root, 'SOURCES.txt'))
        with open(os.path.join(root, 'SHA256SUMS'), 'w', newline='\n') as f:
            for dirpath, _d, names in sorted(os.walk(root)):
                for n in sorted(names):
                    if n != 'SHA256SUMS':
                        p = os.path.join(dirpath, n)
                        f.write('%s *%s\n' % (sha256_file(p), os.path.relpath(p, root).replace('\\', '/')))
        zip_dir(root, self.sources_zip, self.name + '-sources', self.zip_time(), compress=False)
        digest = write_sha256(self.sources_zip)
        log('  %s: %d MSYS2 source packages + FFmpeg, %.1f MB, SHA-256 %s'
            % (os.path.basename(self.sources_zip), len(self.msys_sources), os.path.getsize(self.sources_zip) / 1e6,
               digest))
        rmtree(root)

    def licenses_from_sources(self, cache):
        try:
            from compression import zstd  # noqa: F401  (Python 3.14: tarfile reads .tar.zst)
            has_zstd = True
        except ImportError:
            has_zstd = False
        tool_lic = os.path.join(self.stage, 'LICENSES', 'kit', 'toolchain')
        still = []
        for name in getattr(self, 'missing_licenses', []):
            info = self.manifest['toolchain']['msys2_packages'][name]
            e = next((x for x in self.msys_sources if x[0] == info['base'] and x[1] == info['version']), None)
            found = {}
            if e and (has_zstd or not e[4].endswith('.zst')):
                found = licence_files_in_source_package(os.path.join(cache, e[4]))
            if not found:
                still.append(name)
                continue
            d = os.path.join(tool_lic, name)
            for fname, data in found.items():
                with open(os.path.join(d, fname), 'wb') as f:
                    f.write(data)
            note = os.path.join(d, 'NOTE.txt')
            if os.path.isfile(note):
                os.remove(note)
        self.missing_licenses = still
        if still:
            log('  no licence file found for %s (their NOTE.txt points to the source package)' % ', '.join(still))

    # -- the launcher

    def font_dir(self):
        """Exo 2 and its licence from google/fonts at the pinned commit (downloaded once, SHA-256 checked)."""
        if self.args.font_dir:
            return os.path.abspath(self.args.font_dir)
        d = os.path.join(self.downloads, 'exo2-' + EXO2_COMMIT[:8])
        raw = 'https://raw.githubusercontent.com/google/fonts/%s/ofl/exo2/' % EXO2_COMMIT
        for name, url, digest in (('Exo2[wght].ttf', raw + 'Exo2%5Bwght%5D.ttf', EXO2_SHA256), ('OFL.txt', raw + 'OFL.txt', None)):
            if not os.path.isfile(os.path.join(d, name)):
                download(url, os.path.join(d, name), digest)
        return d

    def step_launcher(self):
        """VP2S Launcher.exe built with the kit's own toolchain, offline (the kit's SDL3 and ImGui), stamped with the
        version and commit; it must load no DLL but Windows' own."""
        build = os.path.join(self.work, 'launcher-build')
        rmtree(build)
        kbin = os.path.join(self.kit, 'ucrt64', 'bin')
        b = lambda n: os.path.join(kbin, n + '.exe').replace('\\', '/')  # noqa: E731
        deps = os.path.join(self.kit, 'deps')
        logf = os.path.join(self.work, 'launcher.log')
        env = clean_env([kbin])
        run([b('cmake'), '-S', os.path.join(self.source, 'launcher'), '-B', build, '-G', 'Ninja',
             '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_C_COMPILER=' + b('gcc'), '-DCMAKE_CXX_COMPILER=' + b('g++'),
             '-DCMAKE_RC_COMPILER=' + b('windres'), '-DCMAKE_MAKE_PROGRAM=' + b('ninja'),
             '-DFETCHCONTENT_FULLY_DISCONNECTED=ON',
             '-DFETCHCONTENT_SOURCE_DIR_SDL3=' + os.path.join(deps, 'sdl3-src').replace('\\', '/'),
             '-DFETCHCONTENT_SOURCE_DIR_IMGUI=' + os.path.join(deps, 'imgui-src').replace('\\', '/'),
             '-DLAUNCHER_FONT_DIR=' + self.font_dir().replace('\\', '/'),
             '-DLAUNCHER_VERSION=' + self.version, '-DLAUNCHER_COMMIT=' + self.commit], env=env, logfile=logf)
        run([b('cmake'), '--build', build, '-j', '3'], env=env, logfile=logf)
        exe = os.path.join(build, LAUNCHER_EXE)
        dump = subprocess.run([b('objdump'), '-p', exe], stdout=subprocess.PIPE, env=env, check=True).stdout.decode('utf-8', 'replace')
        imports = sorted(set(re.findall(r'DLL Name: (\S+)', dump)))
        local = [n for n in imports if os.path.isfile(os.path.join(kbin, n))]
        if not imports or local:
            raise ReleaseError('the launcher loads %s (it must be static)' % ', '.join(local or ['nothing?']))
        shutil.copy2(exe, os.path.join(self.stage, LAUNCHER_EXE))
        log('  %s: %.1f MB, imports %s' % (LAUNCHER_EXE, os.path.getsize(exe) / 1e6, ', '.join(imports)))

    # -- player files, zip, notes

    def step_player(self):
        write_text(os.path.join(self.stage, 'README.txt'),
                   PLAYER_README.format(version=self.version, name=self.name, repo=REPO), crlf=True, bom=True)
        text = self.changelog_text()
        if text is not None:
            text = text.replace('\r\n', '\n')
            if changelog_section(text, self.version) is None and self.args.allow_missing_changelog:
                at = text.find('\n## ')
                at = at + 1 if at >= 0 else len(text)
                text = text[:at] + '## [%s] - test build\n\n%s\n\n' % (self.version, self.changelog_section) + text[at:]
            write_text(os.path.join(self.stage, 'CHANGELOG.md'), text, crlf=True)
        manifest = git('show', '%s:%s' % (self.commit, RECOMPLAUNCHER_JSON), binary=True)
        with open(os.path.join(self.stage, RECOMPLAUNCHER_JSON), 'wb') as f:
            f.write(release_manifest(manifest, self.version))
        write_text(os.path.join(self.stage, 'Build VP2S.cmd'), BUILD_CMD, crlf=True)

    def changelog_text(self):
        try:
            return git('show', '%s:CHANGELOG.md' % self.commit, binary=True).decode('utf-8')
        except ReleaseError:
            return None

    def changelog(self):
        text = self.changelog_text()
        section = changelog_section(text, self.version) if text is not None else None
        if section:
            return section
        why = ('the commit has no CHANGELOG.md' if text is None else
               'CHANGELOG.md has no section "## [%s]" with content' % self.version)
        if not self.args.allow_missing_changelog:
            raise ReleaseError(why + ': a release needs its changelog (--allow-missing-changelog for a test build)')
        log('  WARNING: %s; a placeholder is used (--allow-missing-changelog)' % why)
        return '_A test build: no changelog entry for %s._' % self.version

    def step_zip(self):
        remove_bytecode_caches(self.stage)
        problems = audit_tree(self.stage, allow_pe=True)
        problems = [p for p in problems if p.split(':')[0] not in tuple('source/' + a for a in SOURCE_ALLOWED)]
        problems += self.key_audit(self.stage)
        if problems:
            raise ReleaseError('the release folder holds what looks like game data:\n  ' + '\n  '.join(problems[:20]))
        t = time.time()
        zip_dir(self.stage, self.zip, TOP, self.zip_time())
        problems = verify_zip(self.zip)
        if problems:
            raise ReleaseError('%s:\n  %s' % (self.zip, '\n  '.join(problems[:40])))
        self.zip_sha256 = write_sha256(self.zip)
        with zipfile.ZipFile(self.zip) as zf:
            n = len(zf.namelist())
        log('  %s: %d entries, %.1f MB (unpacked %.1f MB), %.0f s, SHA-256 %s'
            % (os.path.basename(self.zip), n, os.path.getsize(self.zip) / 1e6, dir_size(self.stage) / 1e6,
               time.time() - t, self.zip_sha256))

    def pkg_version(self, name):
        info = self.manifest['toolchain']['msys2_packages'].get(name)
        return info['version'] if info else '?'

    def step_notes(self):
        sources = os.path.isfile(self.sources_zip + '.sha256')
        lines = [
            '# VP2S_Recomp %s' % self.version, '',
            'Valkyrie Profile 2: Silmeria (USA) as a native PC game, built on your PC from **your own disc**: nothing of '
            'the game is in this download.', '',
            "## What's new", '', self.changelog_section.strip(), '',
            '## Download and install', '',
            '1. `%s.zip` below. Check its SHA-256 before running anything:' % self.name,
            '   `Get-FileHash .\\%s.zip` (PowerShell) must print' % self.name, '',
            '   ```', '   %s' % self.zip_sha256.upper(), '   ```', '',
            'Requires Windows 10 or 11 (64-bit), an AVX2 capable CPU, OpenGL 3.3, and about 25 GB free for the build.',
            '',
            '2. Unzip anywhere except Program Files (a short path such as `D:\\Games` is best) and double-click '
            '**VP2S Launcher.exe**. It is not signed: on *Windows protected your PC*, click **More info**, then '
            '**Run anyway**. Select your USA disc image (SLUS-21452), Prepare (once, 30 to 90 minutes depending on the '
            'PC), then Play.',
            '3. Or with [RecompLauncher](https://recomplauncher.com): add the zip (or this repository), select your disc '
            'image, let it prepare the game, then play. Or without any launcher: **Build VP2S.cmd** builds the game into '
            '`game\\`, and `game\\Play VP2S.cmd` starts it.', '',
            'Saves and settings are in `%APPDATA%\\VP2S_BozoEngine` (with RecompLauncher, in its data folder for the '
            'game). Press F2 in the game for the settings.', '',
            '## Build information', '',
            '- Code: %s (`%s`), BozoEngine %s' % (REPO, self.commit, self.engine_version),
            '- Build kit: GCC %s, CMake %s, Ninja %s (MSYS2 UCRT64), FFmpeg %s (LGPL, static), Python %s'
            % (self.pkg_version('gcc'), self.pkg_version('cmake'), self.pkg_version('ninja'),
               self.manifest['ffmpeg']['version'], self.manifest['python']['version']),
            '- `%s.zip`: %.1f MB, SHA-256 `%s`' % (self.name, os.path.getsize(self.zip) / 1e6, self.zip_sha256),
        ]
        if sources:
            with open(self.sources_zip + '.sha256') as f:
                sdig = f.read().split()[0]
            lines.append('- `%s-sources.zip`: %.1f MB, SHA-256 `%s`' % (self.name, os.path.getsize(self.sources_zip) / 1e6,
                                                                      sdig))
        lines += [
            '', '## Source code and licences', '',
            'The code is in the zip (`source\\`) and at the commit above: our own code and BozoEngine (the recompiler '
            'and runtime it is built on) under the MIT licence, and `source\\external\\PS2Recomp\\tools\\vu1_lift.py` '
            '(the music decoder\'s lifter) from The Bozos\' PS2Recomp fork under the GPL-3.0. The build kit redistributes unmodified GPL / LGPL '
            'programs (GCC, binutils, mingw-w64, CMake, Ninja) and FFmpeg (LGPL-2.1+): `LICENSES\\` in the zip has '
            'their licences, and `LICENSES\\SOURCES.txt` lists each package with its exact source on repo.msys2.org.' +
            (' Their corresponding source is attached to this release as `%s-sources.zip`.' % self.name
             if sources else ' **Attach `%s-sources.zip` (make_release.py --with-sources) before publishing.**'
             % self.name) +
            ' For three years from this release we also provide it on request (GitHub issues).',
            '',
            'Valkyrie Profile 2: Silmeria © Square Enix, developed by tri-Ace. An unofficial fan project by The Bozos '
            '(boubou666 & Arzaroth), not affiliated with or endorsed by them.', '']
        write_text(os.path.join(self.out, 'RELEASE_NOTES.md'), '\n'.join(lines))
        log('  RELEASE_NOTES.md')

    def publish(self):
        assets = [self.zip, self.zip + '.sha256']
        if os.path.isfile(self.sources_zip):
            assets += [self.sources_zip, self.sources_zip + '.sha256']
        else:
            raise ReleaseError('no %s: the GPL source would not be attached (--with-sources)'
                               % os.path.basename(self.sources_zip))
        cmd = ['gh', 'release', 'create', 'v' + self.version, '--repo', REPO, '--draft', '--target', self.commit,
               '--title', '%s %s' % (NAME, self.version), '--notes-file', os.path.join(self.out, 'RELEASE_NOTES.md')]
        if '-' in self.version or self.version.startswith('0.'):
            cmd.append('--prerelease')
        cmd += assets
        if self.args.dry_run:
            log('  dry run, not run:\n  ' + subprocess.list2cmdline(cmd))
            return
        gh = shutil.which('gh')
        if not gh:
            raise ReleaseError('gh (GitHub CLI) is needed for --publish')
        p = subprocess.run([gh, 'release', 'view', 'v' + self.version, '--repo', REPO, '--json', 'isDraft'],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if p.returncode == 0:
            raise ReleaseError('a release v%s exists already (%s): delete the draft on GitHub first'
                               % (self.version, p.stdout.decode('utf-8', 'replace').strip()))
        log('  creating a DRAFT release (nothing is pushed; the commit must already be on GitHub)')
        run([gh] + cmd[1:])

    def main(self):
        os.makedirs(self.work, exist_ok=True)
        log('%s from %s' % (self.name, self.commit))
        self.changelog_section = self.changelog()
        steps = [('export', self.step_export), ('kit', self.step_kit), ('launcher', self.step_launcher),
                 ('licenses', self.step_licenses), ('player', self.step_player)]
        if self.args.with_sources:
            steps.append(('sources', self.step_sources))
        steps += [('zip', self.step_zip), ('notes', self.step_notes)]
        if self.args.publish:
            steps.append(('publish', self.publish))
        t0 = time.time()
        for name, fn in steps:
            log('[%s]' % name)
            t = time.time()
            fn()
            log('  %.1f s' % (time.time() - t))
        if not self.args.keep_work:
            rmtree(self.work)
        log('done in %.0f s: %s' % (time.time() - t0, self.zip))


REQUIRED = (LAUNCHER_EXE, 'README.txt', 'CHANGELOG.md', RECOMPLAUNCHER_JSON, 'Build VP2S.cmd', 'LICENSES/VP2S_Recomp/LICENSE',
            'LICENSES/launcher-font-exo2/OFL.txt', 'source/launcher/CMakeLists.txt', 'source/tools/apply_update.py',
            'LICENSES/BozoEngine/LICENSE', 'LICENSES/PS2Recomp/LICENSE', 'LICENSES/SOURCES.txt',
            'source/external/PS2Recomp/tools/vu1_lift.py', 'source/release.ini', 'source/release_files.txt',
            'source/tools/vp2s_build.py', 'source/external/BozoEngine/CMakeLists.txt', 'source/recomp/maps/main.map',
            'kit/kit_manifest.json', 'kit/python/python.exe', 'kit/ucrt64/bin/g++.exe',
            'kit/deps/sdl3-src/CMakeLists.txt', 'kit/deps/imgui-src/imgui.cpp')


def verify_zip(path, top=TOP):
    """The zip audited (--verify-zip): names of the game's files or the build's folders, ELF and ISO9660 contents, the
    top folder, the files a release must have. Problems as a list of strings."""
    problems = []
    with zipfile.ZipFile(path) as zf:
        names = zf.namelist()
        tops = set(n.split('/', 1)[0] for n in names)
        if tops != {top}:
            problems.append('the zip\'s top folders are %s, expected %s only' % (sorted(tops), top))
        for info in zf.infolist():
            n = info.filename
            rel = n.split('/', 1)[1] if '/' in n else n
            if n.endswith('/'):
                if game_name(rel):
                    problems.append('%s: a generated / game folder' % n)
                continue
            if (game_name(rel) or (rel.lower().endswith(GAME_EXTENSIONS) and not allowed_extension(rel))) and \
                    not (rel.startswith('source/') and rel[7:] in SOURCE_ALLOWED):
                problems.append('%s: named like a file of the game' % n)
            if '/__pycache__/' in rel or rel.endswith('.pyc'):
                problems.append('%s: a Python bytecode cache' % n)
            with zf.open(info) as f:
                head = f.read(0x8006)
            if head[:4] == b'\x7fELF':
                problems.append('%s: an ELF file' % n)
            if len(head) >= 0x8006 and head[0x8001:0x8006] == b'CD001':
                problems.append('%s: an ISO9660 volume' % n)
        for need in REQUIRED:
            if '%s/%s' % (top, need) not in names:
                problems.append('%s/%s is missing' % (top, need))
    return problems


BUILD_CMD = r"""@echo off
rem Builds Valkyrie Profile 2: Silmeria from your own USA disc image into game\ (the same build RecompLauncher runs).
setlocal
cd /d "%~dp0"
set "DISC=%~1"
if "%DISC%"=="" (
  echo Valkyrie Profile 2: Silmeria - native PC build from your own disc.
  echo Drag your USA disc image ^(SLUS-21452: .iso, or .cue^) onto this window and press Enter,
  set /p "DISC=or type its full path: "
)
set "DISC=%DISC:"=%"
"%~dp0kit\python\python.exe" -X utf8 "%~dp0source\tools\vp2s_build.py" --disc "%DISC%" --out "%~dp0build" --game "%~dp0game"
if errorlevel 1 (
  echo.
  echo The build stopped. Run this file again to continue where it stopped; the logs are in build\logs.
  pause
  exit /b 1
)
echo.
echo Done. Start the game with game\Play VP2S.cmd
pause
"""

LICENSES_README = """{name}: licences

VP2S_Recomp\\LICENSE   VP2S_Recomp's own code in source\\ (MIT)
BozoEngine\\LICENSE    BozoEngine, the recompiler and runtime in source\\external\\BozoEngine (MIT)
PS2Recomp\\LICENSE     source\\external\\PS2Recomp\\tools\\vu1_lift.py, from The Bozos' PS2Recomp fork (GPL-3.0);
                      the build runs it to write the music decoder
kit\\                 the build kit's components: toolchain\\<MSYS2 package> (GCC, binutils, mingw-w64,
                      winpthreads, CMake, Ninja and the DLLs they load), ffmpeg\\, python\\
libraries\\            the libraries compiled into the game and the launcher (SDL3, Dear ImGui)
launcher-font-exo2\\   the launcher's font, Exo 2 (SIL Open Font License 1.1)
SOURCES.txt           where the source of every component is, with the exact MSYS2 source packages

Valkyrie Profile 2: Silmeria is (c) Square Enix. Nothing of the game is in this download.
"""

PLAYER_README = """Valkyrie Profile 2: Silmeria - PC port ({name})
by The Bozos (boubou666 & Arzaroth)

What this is
  A native PC version of Valkyrie Profile 2: Silmeria (PS2), built on your own PC from YOUR OWN disc.
  Nothing of the game is in this download: no game files, no code taken from the game, no keys.
  Requires Windows 10 or 11 (64-bit), an AVX2 capable CPU and OpenGL 3.3.
  You need a disc image of the USA release (SLUS-21452): a .iso, or a .bin with its .cue.
  The European and Japanese discs cannot be the game disc. Their voices and text can be added: in the launcher's
  Languages tab, pick a language and give that disc's image (.iso). Or put their images in game\\ or in the discs\\
  folder of your saves folder; F2 > Languages in the game switches them too.

Before you start: check the download
  The release page gives the SHA-256 of {name}.zip. In PowerShell:
      Get-FileHash .\\{name}.zip
  The hash printed must be the same as on the release page (and in {name}.zip.sha256).

Install
  1. Unzip the whole zip anywhere you like except "Program Files", with about 25 GB free, for example into
     D:\\Games: that makes D:\\Games\\VP2S_Recomp. Keep its folders together: VP2S Launcher.exe, source\\ and kit\\.
  2. Double-click "VP2S Launcher.exe". It is not signed, so Windows may show "Windows protected your PC":
     click "More info", then "Run anyway".
  3. Select your disc image, then Prepare: the launcher builds the game once (30 to 90 minutes depending on the
     PC; if you stop it, it continues where it stopped). Then Play. Its Settings tab sets the window; the rest is
     in the game (F2).

Other ways
  RecompLauncher (https://recomplauncher.com): add this game, select your USA disc image and let it prepare the
  game, then Play.
  Without any launcher: double-click "Build VP2S.cmd" and give it your disc image; it builds the game into game\\,
  and game\\Play VP2S.cmd starts it.

In the game
  F2 opens the settings (controls, video, widescreen, languages, cheats). Keyboard and game pads both work.

Your saves and settings
  %APPDATA%\\VP2S_BozoEngine (memory cards in cards\\mc0 and cards\\mc1); with RecompLauncher, its data folder
  for the game. They stay when you update.

Updates
  The launcher tells you when a new version is out, and its Update button installs it and rebuilds what changed.
  By hand: unzip the new version where you unzipped this one (replace the files), then build again: only what
  changed is rebuilt. Your saves stay.

Uninstall
  Delete this folder. Your saves and settings are in %APPDATA%\\VP2S_BozoEngine: delete it too to remove everything.

Help
  https://github.com/{repo}/issues  (attach build\\logs when the build fails)

Licences and source code: LICENSES\\ (SOURCES.txt says where every source is). Our code is MIT, and so is
BozoEngine, the recompiler and runtime it is built on; source\\external\\PS2Recomp\\tools\\vu1_lift.py is GPL-3.0
(The Bozos' PS2Recomp fork).
Valkyrie Profile 2: Silmeria (c) Square Enix, developed by tri-Ace.
An unofficial fan project, not affiliated with or endorsed by them.

Version {version}
"""


def main():
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding='utf-8', errors='replace')
    ap = argparse.ArgumentParser(description='Makes the VP2S_Recomp release zip (see the docstring).')
    ap.add_argument('--version', help='MAJOR.MINOR.PATCH[-pre] (default: the commit\'s tag, v stripped)')
    ap.add_argument('--commit', help='the commit to release (default HEAD); only committed files count')
    ap.add_argument('--out', help='the folder for the zips and the work (outside the repository)')
    ap.add_argument('--kit', help='the BozoEngine build kit to ship (TMB_Recomp\'s tools/make_build_kit.py makes it)')
    ap.add_argument('--downloads', help='download cache: the engine, the MSYS2 source packages (default <out>/downloads)')
    ap.add_argument('--with-sources', action='store_true', help='download the MSYS2 source packages and write '
                    '<name>-sources.zip (the GPL / LGPL corresponding source, attached to the release)')
    ap.add_argument('--publish', action='store_true', help='create a DRAFT GitHub release with gh (never published, '
                    'nothing pushed)')
    ap.add_argument('--dry-run', action='store_true', help='with --publish: print the gh command only')
    ap.add_argument('--keep-work', action='store_true', help='keep <out>/work')
    ap.add_argument('--font-dir', help='a folder with Exo2[wght].ttf and OFL.txt (default: downloaded, SHA-256 checked)')
    ap.add_argument('--allow-missing-changelog', action='store_true', help='a test build: a placeholder when '
                    'CHANGELOG.md has no section for the version (never for a real release)')
    ap.add_argument('--check-changelog', action='store_true', help='only print CHANGELOG.md\'s section for the version')
    ap.add_argument('--verify-zip', metavar='ZIP', help='only audit a release zip')
    args = ap.parse_args()
    try:
        if args.verify_zip:
            problems = verify_zip(args.verify_zip)
            if problems:
                raise ReleaseError('%s:\n  %s' % (args.verify_zip, '\n  '.join(problems[:40])))
            log('%s: no game file, the expected files present' % args.verify_zip)
            return
        if args.check_changelog:
            commit = git('rev-parse', '--verify', (args.commit or 'HEAD') + '^{commit}')
            if not args.version:
                raise ReleaseError('pass --version')
            try:
                text = git('show', '%s:CHANGELOG.md' % commit, binary=True).decode('utf-8')
            except ReleaseError:
                raise ReleaseError('%s has no CHANGELOG.md' % commit[:12])
            section = changelog_section(text, args.version)
            if not section:
                raise ReleaseError('CHANGELOG.md at %s has no section "## [%s]" with content'
                                   % (commit[:12], args.version))
            log(section)
            return
        if not args.out or not args.kit:
            ap.error('--out and --kit are needed')
        Release(args).main()
    except ReleaseError as e:
        sys.exit('make_release: %s' % e)


if __name__ == '__main__':
    main()
