"""Native Windows BozoEngine bring-up pipeline, independent of PS2Recomp.

This is an initial migration runner, not the playable VP2S launcher. Unported
services/device/VU boundaries fail explicitly. Generated game data stays local.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import struct
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from vp2_bozo_prepare import elf_parts
from vp2_bozo_kernel import bindings as kernel_bindings, game_adaptations, frame_adaptations, native_game_sites,bootstrap_adaptations,overlay_adaptations,overlay_native_sites,display_adaptations,startup_clear_adaptations,composition_adaptations,debug_font_adaptations,reject_performance_counter_reads

# abspath, not resolve(): resolve() follows the junctions tools/vp2s_build.py builds non-ASCII folders through, back to
# names the native tools cannot open.
ROOT = Path(os.path.abspath(__file__)).parent.parent


def absolute(path):
    return Path(os.path.abspath(path))


def retire_sites(name, raw, ext):
    """The module's retired sites (bozo/native_retired_sites.h, mod001 only): each becomes a NOP (its native handler
    only skipped it) and leaves the native site list. Returns the instruction patches."""
    if name != 'mod001':
        return ''
    text = (ROOT/'bozo/native_retired_sites.h').read_text(encoding='utf-8')
    sites = sorted({int(v, 16) for v in re.findall(r'0x([0-9a-f]+)', text[text.index('kRetiredSites[]={'):])})
    lines = ext.read_text().splitlines(keepends=True)
    native = {int(l.split()[1], 16) for l in lines if l.startswith('native ')}
    if missing := [f'{pc:x}' for pc in sites if pc not in native]:
        raise SystemExit(f'retired sites that are not native sites of {name}: {missing}')
    ext.write_text(''.join(l for l in lines if not (l.startswith('native ') and int(l.split()[1], 16) in sites)))
    _, segments, _ = elf_parts(raw)
    patches = []
    for pc in sites:
        s = next(s for s in segments if s[0] == 1 and s[2] <= pc and pc+4 <= s[2]+s[4])
        patches.append(f'{pc:08x} {int.from_bytes(raw[s[1]+pc-s[2]:s[1]+pc-s[2]+4], "little"):08x} 00000000\n')
    return ''.join(patches)


NINJA_RE = re.compile(r'^\[(\d+)/(\d+)\]')


def run(command, log, env, progress=None):
    """The command's output into log. progress: a name; ninja's [i/n] lines are then also printed as
    'NINJA <name> <i> <n>' (vp2s_build.py's progress bar), one per whole percent."""
    log.parent.mkdir(parents=True, exist_ok=True)
    with log.open('w', encoding='utf-8') as out:
        p = subprocess.Popen([str(v) for v in command], cwd=ROOT, env=env, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, encoding='utf-8', errors='replace')
        last = -1
        for line in p.stdout:
            out.write(line)
            m = NINJA_RE.match(line) if progress else None
            if m and int(m.group(2)):
                pct = int(m.group(1)) * 100 // int(m.group(2))
                if pct != last:
                    last = pct
                    print(f'NINJA {progress} {m.group(1)} {m.group(2)}', flush=True)
        returncode = p.wait()
    if returncode:
        print(log.read_text(errors='replace')[-5000:])
        raise SystemExit(f'failed ({returncode}): {log}')
    return log.read_text(errors='replace')


# Decompiled routines reached only by direct calls inside their own module (bozo/decomp/): `override` externals make
# those calls go through the call table, where the port's routine is bound (the guest code stays compiled; the
# generated function runs when nothing is bound). docs/DECOMP_PLAN.md, step 3.
DECOMP_OVERRIDES = {
    'main': [0x10d0f0,      # GameData::instance (44 direct calls)
             0x11f5a0],     # Frame::waitVblanks (3)
    'mod003': [0x3d6df0],   # the field step
    'mod027': [0x36c720],   # the battle frame loop
}


# Plus the work list of the step under way (bozo/decomp/block_readers.txt, lines "module 0xADDR": the game-data blocks'
# readers, tools/vp2_decomp_census.py): overridden ahead of their ports, so a census probe or a port reaches every call.
DECOMP_WORK_LISTS = [ROOT / 'bozo/decomp/block_readers.txt', ROOT / 'bozo/decomp/story_accessors.txt',
                     ROOT / 'bozo/decomp/moved_accessors.txt', ROOT / 'bozo/decomp/event_ops.txt',
                     ROOT / 'bozo/decomp/field_manager.txt', ROOT / 'bozo/decomp/battle_core.txt',
                     ROOT / 'bozo/decomp/battle_enemies.txt']
# The whole modules (tools/vp2_decomp_modules.py): every routine the lists above leave.
DECOMP_WORK_LISTS += sorted((ROOT / 'bozo/decomp/modules').glob('*.txt'))


def decomp_overrides():
    merged = {name: list(addresses) for name, addresses in DECOMP_OVERRIDES.items()}
    for path in DECOMP_WORK_LISTS:
        for line in path.read_text().split('\n'):
            if line.strip() and not line.startswith('#'):
                module, address = line.split()[:2]
                if int(address, 16) not in merged.setdefault(module, []):
                    merged[module].append(int(address, 16))
    return merged


def decomp_override_lines(name):
    return ''.join(f'override 0x{a:x}\n' for a in decomp_overrides().get(name, []))


# ld's "cannot open output file engine/tools/.../x.exe: Permission denied": Windows replaces no program that still
# runs, and none a virus scanner has open (issue #36).
LOCKED_RE = re.compile(r'cannot open output file (.+?): (?:Permission denied|Device or resource busy)')
LOCK_WAITS = (1, 3, 6, 15, 30)


def build_targets(command, log, env, progress=None, waits=LOCK_WAITS):
    """run() of a 'cmake --build <dir>' command. A program the linker could not write is moved out of the way (Windows
    renames a running program, though it does not replace it) and the build goes on where it stopped."""
    folder = Path(command[2])
    for wait in (*waits, None):
        try:
            run(command, log, env, progress)
        except SystemExit:
            found = LOCKED_RE.search(log.read_text(encoding='utf-8', errors='replace'))
            if os.name != 'nt' or not found:
                raise
            target = folder/found.group(1).strip()
            if wait is None:
                print(f'REASON: Windows does not let the build write {os.path.realpath(target)}. A security program is probably blocking '
                      'it: allow the VP2S_Recomp folder in it (an exclusion), restart the PC, then prepare the game '
                      'again.', flush=True)
                raise
            print(f'{target.name} is in use: trying again in {wait} s', flush=True)
            time.sleep(wait)
            for n in range(100):
                old = target.with_name(f'{target.name}.old{n}')
                try:
                    old.unlink(missing_ok=True)
                    if target.exists():
                        target.rename(old)
                    break
                except OSError:
                    continue
        else:
            return


def generate(args, build, data, engine_build, env):
    run([sys.executable, ROOT/'tools/vp2_bozo_particle_materials.py','--assets',build/'extract/assets',
         '--out',data/'particle_materials'],data/'particle-materials.log',env)
    run([sys.executable, ROOT/'tools/vp2_bozo_meshes.py','--source',build/'vp2_meshes',
         '--out',data/'meshes','--jobs',args.jobs],data/'meshes.log',env)
    run([sys.executable, ROOT/'tools/vp2_bozo_prepare.py', '--build', build,
         '--out', data/'images', '--inputs', args.inputs], data/'prepare.log', env)
    run([sys.executable,ROOT/'tools/vp2_music.py','--elf',data/'images/main.elf',
         '--out',build/'native_music'],data/'native-music.log',env)
    manifest = json.loads((data/'images/manifest.json').read_text())
    if 'main' not in manifest:
        raise SystemExit('the bring-up runner requires main in --inputs')
    tool = engine_build/'engine/recompiler/bozo-recomp.exe'
    externals = engine_build/'engine/tools/externals/bozo-externals.exe'
    if os.name != 'nt':
        tool = tool.with_suffix(''); externals = externals.with_suffix('')
    sources, includes, registrations = [], [], []

    def module(name, info):
        """One image: its external entries, native sites and C++ sources. The lines for the shared files."""
        image = data/'images'/f'{name}.elf'
        prefix = f'vp2_{name}'
        target = data/'generated'/name
        ext = data/'images'/f'{name}.externals'
        run([externals, image, ext], data/'logs'/f'{name}_externals.log', env)
        # Fail closed at every remaining COP2/VU register operation. The engine
        # supports macro-mode compatibility code; this port does not accept it
        # as a migration fallback. Later native algorithms replace these sites.
        raw = image.read_bytes()
        reject_performance_counter_reads(raw)
        adaptations=[]
        if name == 'main':
            with ext.open('a') as stream:
                stream.write(kernel_bindings(raw))
                stream.write(native_game_sites(raw))
                stream.write('stub 0x105b80\nstub 0x1060a0\n')
                stream.write(decomp_override_lines(name))
            patches=data/'images'/f'{name}.patches'
            patches.write_text(game_adaptations(raw)+frame_adaptations(raw)+bootstrap_adaptations(raw)+display_adaptations(raw)+startup_clear_adaptations(raw)+composition_adaptations(raw)+debug_font_adaptations(raw))
            adaptations=['--patches',patches]
        else:
            with ext.open('a') as stream:stream.write(overlay_native_sites(name,raw)+decomp_override_lines(name))
            native_patches=overlay_adaptations(name,raw)
            if native_patches:
                patches=data/'images'/f'{name}.native.patches';patches.write_text(native_patches)
                adaptations=['--patches',patches]
        _, _, sections = elf_parts(raw)
        vu_sites = []
        for section in sections:
            if section[2] & 6 != 6:
                continue
            words = struct.unpack_from(f'<{section[5]//4}I', raw, section[4])
            vu_sites += [section[3]+4*i for i, word in enumerate(words) if word >> 26 in (0x12, 0x36, 0x3e)]
        with ext.open('a') as stream:
            stream.write(''.join(f'native 0x{pc:x}\n' for pc in vu_sites))
        info['guarded_vu_sites'] = len(vu_sites)
        if retired := retire_sites(name, raw, ext):
            patches = data/'images'/f'{name}.native.patches'
            patches.write_text((patches.read_text() if adaptations else '')+retired)
            adaptations = ['--patches', patches]
        run([tool, image, '--census'], data/'logs'/f'{name}_census.log', env)
        # Source files per module: the four big images in 16; the others one per 16 KB of code (about 370 KB of C++),
        # at most 4. Most overlays are a few KB of code: four files each made the compiler's start-up most of their
        # build time.
        code = sum(section[5] for section in sections if section[2] & 4)
        count = 16 if name in ('main', 'mod001', 'mod003', 'mod028') else max(1, min(4, -(-code // 16384)))
        text = run([tool, image, target, '--prefix', prefix, '--symbol-prefix', prefix+'_',
                    '--files', count, '--externals', ext, '--entries', data/'images'/f'{name}.entries', '--no-comments']+adaptations,
                   data/'logs'/f'{name}_generate.log', env)
        unknown = re.search(r'untranslated instructions: (\d+)', text)
        if unknown is None:
            raise SystemExit(f'{name}: missing generation summary')
        info['untranslated'] = int(unknown[1])
        info['chunks'] = count
        files = [target/f'{prefix}_{i:03d}.cpp' for i in range(count)] + [target/f'{prefix}_table.cpp']
        registration = []
        if name != 'main':
            registration = [f'    add("{name}",0x{info["load"]:x}u,0x{info["end"]:x}u,',
                              f'        {prefix}_function_table,{prefix}_function_count,{prefix}_resume_table,{prefix}_resume_count,{prefix}_external_table,{prefix}_external_count);']
        return (files, f'#include "{name}/{prefix}_functions.h"', registration,
                f'{name}: generated {count} chunks; {info["untranslated"]} explicit untranslated boundaries')

    # Several images at a time (the work is in the tools' own processes); the shared files keep the manifest's order.
    with ThreadPoolExecutor(args.jobs) as pool:
        pending = [pool.submit(module, name, info) for name, info in manifest.items()]
        try:
            for future in pending:
                files, include, registration, message = future.result()
                sources += files
                includes.append(include)
                registrations += registration
                print(message)
        except BaseException:
            pool.shutdown(wait=False, cancel_futures=True)
            raise
    header = ['// Generated locally from image metadata. No game bytes embedded.', '#pragma once',
              '#include "bozo/runtime.h"', '#include <fstream>', '#include <iterator>',
              '#include <stdexcept>', '#include <string>', '#include <vector>', '#include <functional>'] + includes
    header += ['inline void vp2sBozoRegisterImages(Runtime &rt,const char *root,const std::function<void(uint32_t)> &externalOwner) {',
               '    auto add=[&](const char *name,uint32_t lo,uint32_t hi,const BozoFunctionEntry *fn,size_t nf,const BozoResumeEntry *resume,size_t nr,const BozoExternalEntry *externals,size_t ne) {',
               '        std::ifstream in(std::string(root)+"/"+name+".identity",std::ios::binary);',
               '        std::vector<uint8_t> identity{std::istreambuf_iterator<char>(in),{}};',
               '        if(identity.size()!=64 || lo>=hi || hi>0x2000000u)throw std::runtime_error("invalid native overlay identity/range");',
               '        rt.functions.addModule(lo,hi,rt.memory.ram()+lo,std::move(identity),fn,nf,resume,nr);',
               '        for(size_t i=0;i<ne;++i){if(externals[i].kind==2)continue;   // a decompiled routine (bozo/decomp/): the port binds it\n'
               '            if(externals[i].kind!=1)throw std::runtime_error("unported overlay override kind");externalOwner(externals[i].address);}',
               '    };'] + registrations + ['}', '']
    (data/'generated/vp2_bozo_images.h').write_text('\n'.join(header))
    (data/'sources.cmake').write_text('set(VP2S_BOZO_SOURCES\n' + ''.join(f'  "{p.as_posix()}"\n' for p in sources) + ')\n')
    (data/'generation.json').write_text(json.dumps(manifest, indent=2)+'\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', type=Path, default=ROOT/'build_usa')
    # mod001-mod025 from the disc's archive, then every module in <build>/captured_modules: those captured from memory
    # (mod027/mod028 the battle core, ...) and the battle / map overlays tools/battle_modules.py takes from the packs.
    ap.add_argument('--inputs', help='comma-separated modules (default: main, mod001-mod025 and every captured module)')
    ap.add_argument('--stage', choices=['tools', 'generate', 'build', 'run', 'all'], default='build')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--engine', type=Path, help='BozoEngine source tree (default: the release cmake/bozo_engine.json pins, '
                    'fetched into external/BozoEngine when configuring)')
    # Linux: the system's FFmpeg through pkg-config (an empty BOZO_FFMPEG_ROOT).
    ap.add_argument('--ffmpeg', default=os.environ.get('BOZO_FFMPEG_ROOT', 'D:/bozo_kit/kit/ffmpeg' if os.name == 'nt' else ''))
    ap.add_argument('--iso', type=Path, default=ROOT/'Valkyrie Profile 2 - Silmeria (USA).iso')
    # A player's build (tools/vp2s_build.py): the build kit's compiler and library sources, offline; the game only.
    ap.add_argument('--toolchain', type=Path, help='the compiler\'s bin folder (g++, gcc, cmake, ninja; default '
                    'C:/msys64/ucrt64/bin)')
    ap.add_argument('--toolchain-file', type=Path, help='CMake toolchain file of the AppImage\'s compiler set')
    ap.add_argument('--fetch-cache', type=Path, help='folder with sdl3-src and imgui-src (no download)')
    ap.add_argument('--player', action='store_true', help='build vp2s-bozo only, without debug information, no tests')
    args = ap.parse_args()
    if not args.inputs:
        captured = sorted({int(p.stem.split('_')[1]) for p in (args.build/'captured_modules').glob('*.bin')})
        args.inputs = ','.join(['main'] + [f'mod{i:03d}' for i in range(1, 26)] + [f'mod{i:03d}' for i in captured if i > 25])
    if args.jobs < 1 or args.jobs > 16:
        raise SystemExit('jobs must be in 1..16')
    build = absolute(args.build); data = build/'bozo'; engine_build = build/'bozo_port'
    env = dict(os.environ)
    native_bin = absolute(args.toolchain) if args.toolchain else Path('C:/msys64/ucrt64/bin')
    if os.name == 'nt':
        env['PATH'] = str(native_bin) + os.pathsep + env['PATH']
    cmake = shutil.which('cmake', path=env['PATH'])
    if not cmake:
        raise SystemExit('native CMake is required')
    configure = [cmake, '-S', ROOT/'bozo', '-B', engine_build, '-G', 'Ninja',
                 '-DCMAKE_BUILD_TYPE=Release', f'-DVP2S_BOZO_DATA={data.as_posix()}',
                 f'-DVP2S_BOZO_TEST_ISO={absolute(args.iso).as_posix() if args.iso.is_file() else ""}',
                 f'-DBOZO_FFMPEG_ROOT={args.ffmpeg}', f'-DPython3_EXECUTABLE={Path(sys.executable).as_posix()}']
    if args.engine:
        configure += [f'-DVP2S_BOZO_ENGINE_ROOT={absolute(args.engine).as_posix()}']
    if os.name == 'nt':
        configure += [f'-DCMAKE_CXX_COMPILER={(native_bin/"g++.exe").as_posix()}']
        if args.toolchain:
            configure += [f'-DCMAKE_C_COMPILER={(native_bin/"gcc.exe").as_posix()}',
                          f'-DCMAKE_MAKE_PROGRAM={(native_bin/"ninja.exe").as_posix()}']
    if args.toolchain_file:
        configure += [f'-DCMAKE_TOOLCHAIN_FILE={absolute(args.toolchain_file).as_posix()}']
    if args.fetch_cache:
        configure += ['-DFETCHCONTENT_FULLY_DISCONNECTED=ON'] + [
            f'-DFETCHCONTENT_SOURCE_DIR_{n.upper()}={(absolute(args.fetch_cache)/(n+"-src")).as_posix()}'
            for n in ('sdl3', 'imgui')]
        # Invite codes (engine 0.7.78+): wyrmyon's prebuilt bridge, in a release's kit (tools/make_release.py).
        if (absolute(args.fetch_cache)/'wyrmyon-src').is_dir():
            configure += [f'-DFETCHCONTENT_SOURCE_DIR_WYRMYON={(absolute(args.fetch_cache)/"wyrmyon-src").as_posix()}']
    # A cache made with another compiler path (the install moved, or it was built through other folder names) makes
    # CMake drop its cache and these -D options with it, FetchContent's offline sources included: start it afresh.
    cache = engine_build/'CMakeCache.txt'
    if cache.is_file():
        wanted = next(a for a in configure if str(a).startswith('-DCMAKE_CXX_COMPILER=')).split('=', 1)[1] \
            if os.name == 'nt' else None
        cached = re.search(r'^CMAKE_CXX_COMPILER:\w+=(.*)$', cache.read_text(encoding='utf-8', errors='replace'), re.M)
        if wanted and cached and cached.group(1).strip() != wanted:
            print(f'compiler moved ({cached.group(1).strip()} -> {wanted}): configuring afresh', flush=True)
            cache.unlink()
            shutil.rmtree(engine_build/'CMakeFiles', ignore_errors=True)
            shutil.rmtree(engine_build/'_deps', ignore_errors=True)
    # A build tree of another compiler set (the system's, or an older AppImage's) is made again: CMake keeps the compiler
    # it first found, and ninja does not see that the one at the same path changed.
    compiler_id = engine_build/'kit_toolchain.id'
    wanted_id = (args.toolchain_file.parent/'.id').read_text(encoding='utf-8') if args.toolchain_file else ''
    if (compiler_id.read_text(encoding='utf-8') if compiler_id.is_file() else '') != wanted_id:
        if cache.is_file():
            print('another compiler set: building afresh', flush=True)
            shutil.rmtree(engine_build)
        engine_build.mkdir(parents=True, exist_ok=True)
        compiler_id.write_text(wanted_id, encoding='utf-8')
    run(configure+['-DVP2S_BOZO_CODE=OFF'], data/'configure-tools.log', env)
    build_targets([cmake, '--build', engine_build, '--target', 'bozo-recomp', 'bozo-externals', '-j', args.jobs],
        data/'build-tools.log', env, progress='tools')
    if args.stage == 'tools':
        return
    generate(args, build, data, engine_build, env)
    run([sys.executable,ROOT/'tools/vp2_bozo_texture_manifest.py',build/'vp2_texture_index.json',
         build/'vp2_textures',data/'textures.manifest','--module',data/'images/mod001.elf'],data/'texture-manifest.log',env)
    run([sys.executable,ROOT/'tools/vp2_glyphs.py','--assets',build/'extract/assets',
         '--textures',build/'vp2_textures','--texture-manifest',data/'textures.manifest','--out',data/'glyphs'],data/'glyph-conversion.log',env)
    run([sys.executable,ROOT/'tools/vp2_item_names.py','--assets',build/'extract/assets','--out',data/'item_names.txt'],data/'item-names.log',env)
    # The decompiled game's code (bozo/decomp/), made from the generated code: what runs in the recompiled routines' place.
    decomp = data/'decomp'
    run([sys.executable, ROOT/'tools/vp2_bozo_decomp.py', '--data', data, '--out', decomp, '--jobs', min(args.jobs, 4), '--recomp',
         engine_build/'engine/recompiler'/('bozo-recomp.exe' if os.name == 'nt' else 'bozo-recomp')],
        data/'decomp.log', env)
    if args.stage == 'generate':
        return
    run(configure+['-DVP2S_BOZO_CODE=ON', f'-DVP2S_DECOMP_GENERATED={decomp.as_posix()}', '-DVP2S_DECOMP_WIDE=ON',
                   '-DVP2S_CLEAN_OPTIMIZE=-Og'], data/'configure-port.log', env)
    if args.player:
        build_targets([cmake, '--build', engine_build, '--target', 'vp2s-bozo', '-j', args.jobs],
                      data/'build-port.log', env, progress='port')
        print(f'Built {engine_build}/vp2s-bozo')
        return
    run([cmake, '--build', engine_build, '-j', args.jobs],
        data/'build-port.log', env)
    run([Path(cmake).with_name('ctest.exe' if os.name == 'nt' else 'ctest'),
         '--test-dir', engine_build, '--output-on-failure'], data/'tests.log', env)
    print(f'Built {engine_build}/vp2s-bozo-headless')
    if args.stage in ('run', 'all'):
        exe = engine_build/('vp2s-bozo-headless.exe' if os.name == 'nt' else 'vp2s-bozo-headless')
        # Headless only: no host input or window. Omitted card-dir means fresh
        # in-memory cards; the user's filesystem saves are never opened.
        run([exe, '--iso', args.iso, '--frames', '1'], data/'bringup.log', env)


if __name__ == '__main__':
    main()
