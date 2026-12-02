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
import sys
from pathlib import Path
from vp2_bozo_prepare import elf_parts
from vp2_bozo_kernel import bindings as kernel_bindings, game_adaptations, frame_adaptations, native_game_sites,bootstrap_adaptations,overlay_adaptations,overlay_native_sites,display_adaptations,startup_clear_adaptations,composition_adaptations,debug_font_adaptations,reject_performance_counter_reads

ROOT = Path(__file__).resolve().parent.parent


def run(command, log, env):
    log.parent.mkdir(parents=True, exist_ok=True)
    with log.open('w', encoding='utf-8') as out:
        result = subprocess.run([str(v) for v in command], cwd=ROOT, env=env,
                                stdout=out, stderr=subprocess.STDOUT)
    if result.returncode:
        print(log.read_text(errors='replace')[-5000:])
        raise SystemExit(f'failed ({result.returncode}): {log}')
    return log.read_text(errors='replace')


def generate(args, build, data, engine_build, env):
    run([sys.executable, ROOT/'tools/vp2_bozo_particle_materials.py','--assets',build/'extract/assets',
         '--out',data/'particle_materials'],data/'particle-materials.log',env)
    run([sys.executable, ROOT/'tools/vp2_bozo_meshes.py','--source',build/'vp2_meshes',
         '--out',data/'meshes'],data/'meshes.log',env)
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
    for name, info in manifest.items():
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
            patches=data/'images'/f'{name}.patches'
            patches.write_text(game_adaptations(raw)+frame_adaptations(raw)+bootstrap_adaptations(raw)+display_adaptations(raw)+startup_clear_adaptations(raw)+composition_adaptations(raw)+debug_font_adaptations(raw))
            adaptations=['--patches',patches]
        else:
            with ext.open('a') as stream:stream.write(overlay_native_sites(name,raw))
            native_patches=overlay_adaptations(name,raw)
            if native_patches:
                patches=data/'images'/f'{name}.native.patches';patches.write_text(native_patches)
                adaptations=['--patches',patches]
        _, _, sections = elf_parts(raw)
        vu_sites = []
        for section in sections:
            if section[2] & 6 != 6:
                continue
            for offset in range(0, section[5], 4):
                word = int.from_bytes(raw[section[4]+offset:section[4]+offset+4], 'little')
                if word >> 26 in (0x12, 0x36, 0x3e):
                    vu_sites.append(section[3]+offset)
        with ext.open('a') as stream:
            stream.write(''.join(f'native 0x{pc:x}\n' for pc in vu_sites))
        info['guarded_vu_sites'] = len(vu_sites)
        run([tool, image, '--census'], data/'logs'/f'{name}_census.log', env)
        count = 16 if name in ('main', 'mod001', 'mod003', 'mod028') else 4
        text = run([tool, image, target, '--prefix', prefix, '--symbol-prefix', prefix+'_',
                    '--files', count, '--externals', ext, '--entries', data/'images'/f'{name}.entries', '--no-comments']+adaptations,
                   data/'logs'/f'{name}_generate.log', env)
        unknown = re.search(r'untranslated instructions: (\d+)', text)
        if unknown is None:
            raise SystemExit(f'{name}: missing generation summary')
        info['untranslated'] = int(unknown[1])
        info['chunks'] = count
        sources += [target/f'{prefix}_{i:03d}.cpp' for i in range(count)] + [target/f'{prefix}_table.cpp']
        includes.append(f'#include "{name}/{prefix}_functions.h"')
        if name != 'main':
            registrations += [f'    add("{name}",0x{info["load"]:x}u,0x{info["end"]:x}u,',
                              f'        {prefix}_function_table,{prefix}_function_count,{prefix}_resume_table,{prefix}_resume_count,{prefix}_external_table,{prefix}_external_count);']
        print(f'{name}: generated {count} chunks; {info["untranslated"]} explicit untranslated boundaries')
    header = ['// Generated locally from image metadata. No game bytes embedded.', '#pragma once',
              '#include "bozo/runtime.h"', '#include <fstream>', '#include <iterator>',
              '#include <stdexcept>', '#include <string>', '#include <vector>', '#include <functional>'] + includes
    header += ['inline void vp2sBozoRegisterImages(Runtime &rt,const char *root,const std::function<void(uint32_t)> &externalOwner) {',
               '    auto add=[&](const char *name,uint32_t lo,uint32_t hi,const BozoFunctionEntry *fn,size_t nf,const BozoResumeEntry *resume,size_t nr,const BozoExternalEntry *externals,size_t ne) {',
               '        std::ifstream in(std::string(root)+"/"+name+".identity",std::ios::binary);',
               '        std::vector<uint8_t> identity{std::istreambuf_iterator<char>(in),{}};',
               '        if(identity.size()!=64 || lo>=hi || hi>0x2000000u)throw std::runtime_error("invalid native overlay identity/range");',
               '        rt.functions.addModule(lo,hi,rt.memory.ram()+lo,std::move(identity),fn,nf,resume,nr);',
               '        for(size_t i=0;i<ne;++i){if(externals[i].kind!=1)throw std::runtime_error("unported overlay override kind");externalOwner(externals[i].address);}',
               '    };'] + registrations + ['}', '']
    (data/'generated/vp2_bozo_images.h').write_text('\n'.join(header))
    (data/'sources.cmake').write_text('set(VP2S_BOZO_SOURCES\n' + ''.join(f'  "{p.as_posix()}"\n' for p in sources) + ')\n')
    (data/'generation.json').write_text(json.dumps(manifest, indent=2)+'\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', type=Path, default=ROOT/'build_usa')
    # mod027 (the battle core at 0x35ec80, in place of mod003; captured at load, not on the disc's archive) and
    # mod028/030/060/068/112/175/179/220: the battle modules (loaded when op 0x38 starts a battle);
    # mod133 (captured in battle 0x18), mod129 (battle 0x1a) and mod144 (battle 0x1b) take mod112's slot at 0x532200; mod169 (battle 0x1a)
    # and mod191 (battles 0x19, 0x1b) the 0x53a380 slot of mod175/179; mod271 (battle 0x1b) loads at 0x542a80;
    # battles 0x1c-0x1e: mod119, mod134 and mod157 at 0x532200, mod176 and mod206 at 0x53a380, mod287 at 0x542a80;
    # battles 0x1f-0x21: mod117, mod120 and mod128 at 0x532200, mod174 at 0x53a380;
    # battles 0x22, 0x23: mod132 and mod141 at 0x532200, mod197 at 0x53a380; battles 0x25-0x27: mod121 (0x532200), mod178 (0x53a380);
    # battles 0x29, 0x2a: mod115 (0x532200), mod172 and mod180 (0x53a380);
    # battles 0x2b-0x2d: mod135 (0x532200), mod182 and mod189 (0x53a380), mod217 and mod225 (0x53d800), mod272 (0x542a80);
    # battles 0x2e-0x30: mod125 and mod138 (0x532200);
    # battles 0x31-0x36: mod158, mod136, mod137, mod111, mod139 (0x532200), mod201, mod192 (0x53a380), mod282 (0x542a80, frame 65482 in 0x35);
    # battles 0x37-0x3c: mod130, mod140, mod142 (0x532200), mod171, mod170 (0x53a380), mod236, mod218 (0x53d800), mod276, mod289 and mod291 (0x542a80);
    # battles 0x3e-0x42: mod147 and mod146 (0x532200), mod285 and mod274 (0x542a80);
    # battles 0x43-0x48: mod150, mod131, mod113, mod114 (0x532200), mod183 (0x53a380);
    # battles 0x4d, 0x4e: mod173 (0x53a380), mod124 (0x532200), mod280 (0x542a80).
    # battles 0x4f, 0x51, 0x54: mod185 and mod181 (0x53a380), mod145 (0x532200).
    # battles 0x58, 0x59, 0x5a: mod122, mod123, mod116 (0x532200), mod186 (0x53a380), mod244 (0x53d800).
    # field maps (all-maps sweep 2026-11-24): mod034, mod040, mod043, mod044 (0x514080), mod118, mod127, mod151, mod152 (0x532200),
    # mod184, mod198, mod200, mod202 (0x53a380), mod231 and mod219 (0x53d800), mod126 (0x532200); mod046 (0x514080, the timer maps); mod149 (0x532200) and mod049 (0x514080), field maps 372 / 452; mod037 (0x514080), field map 142.
    # mod014-mod025: the overlays at 0x495500 (the camp menu's pages; mod020 is the Items page).
    # mod100 (0x52e600): Royal Underground Path event map 485, the guardian beast's gate (captured 2026-12-01).
    # mod268 (0x540c80): Serdberg Mountain Ruins map 105 (captured 2026-12-01).
    # mod243 (0x53d800): Serdberg Mountain Ruins map 107 (captured 2026-12-01).
    # mod035 (0x514080): Audoula Temple map 111 (captured 2026-12-01).
    # mod226 (0x53d800): Crawsus Forest Ruins maps 142 / 144 (captured 2026-12-02).
    # mod047 (0x514080): chapter 4's snowfield map 468 (captured 2026-12-02).
    # mod084 (0x52aa00): chapter 5's event map 523 (captured 2026-12-02).
    # mod245 (0x53d800): chapter 6's event map 533 (captured 2026-12-02).
    # mod097 (0x52e600): chapter 6's event map 533 too (captured 2026-12-02).
    # mod059 (0x523200): the final battle, event map 533 (captured 2026-12-02).
    # mod032 (0x514080): map 286, an einherjar spot's dungeon (captured 2026-12-02).
    ap.add_argument('--inputs', default='main,mod001,mod002,mod003,mod004,mod005,mod006,mod007,mod008,mod009,mod010,mod011,mod012,mod013,'
                                        'mod014,mod015,mod016,mod017,mod018,mod019,mod020,mod021,mod022,mod023,mod024,mod025,'
                                        'mod027,mod028,mod030,mod060,mod068,mod112,mod119,mod129,mod133,mod134,mod144,mod157,mod169,mod175,mod176,'
                                        'mod179,mod191,mod206,mod220,mod271,mod287,mod117,mod120,mod128,mod174,mod132,mod141,mod197,mod121,mod178,mod115,mod172,mod180,mod135,mod182,mod189,mod217,mod225,mod272,mod125,mod138,mod158,mod201,mod136,mod137,mod192,mod111,mod139,mod282,mod276,mod130,mod171,mod140,mod170,mod236,mod142,mod218,mod289,mod291,mod147,mod146,mod285,mod274,mod150,mod131,mod183,mod113,mod114,mod173,mod124,mod280,mod185,mod181,mod145,mod122,mod123,mod186,mod244,mod116,'
                                        'mod034,mod040,mod043,mod044,mod118,mod127,mod151,mod152,mod184,mod198,mod200,mod202,mod231,mod126,mod219,mod046,mod149,mod049,mod037,'
                                        # scripted battles (battle sweep 2026-11-27): 18 enemy / stage modules
                                        'mod033,mod036,mod039,mod041,mod042,mod045,mod048,mod153,mod155,mod156,mod159,mod162,mod163,mod164,mod204,mod207,mod210,mod286,'
                                        # field encounters (encounter sweep 2026-11-27): slot 0x542a80 modules
                                        'mod279,mod281,mod288,'
                                        # field encounters from their dungeon maps (2026-11-27): enemy / stage modules
                                        'mod031,mod143,mod148,mod166,mod177,mod187,mod194,mod195,mod199,mod211,mod214,mod222,mod223,mod224,mod242,mod277,mod284,mod270,mod292,mod275,mod221,mod278,'
                                        # story event maps (played past the route 2026-12-01)
                                        'mod100,mod268,mod243,mod035,mod226,mod047,mod084,mod245,mod097,mod059,mod032')
    ap.add_argument('--stage', choices=['tools', 'generate', 'build', 'run', 'all'], default='build')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--engine', type=Path, help='BozoEngine source tree (default: the release cmake/bozo_engine.json pins, '
                    'fetched into external/BozoEngine when configuring)')
    ap.add_argument('--ffmpeg', default=os.environ.get('BOZO_FFMPEG_ROOT', 'D:/tmb_kit/kit/ffmpeg'))
    ap.add_argument('--iso', type=Path, default=ROOT/'Valkyrie Profile 2 - Silmeria (USA).iso')
    args = ap.parse_args()
    if args.jobs < 1 or args.jobs > 16:
        raise SystemExit('jobs must be in 1..16')
    build = args.build.resolve(); data = build/'bozo'; engine_build = build/'bozo_port'
    env = dict(os.environ)
    native_bin = Path('C:/msys64/ucrt64/bin')
    if os.name == 'nt':
        env['PATH'] = str(native_bin) + os.pathsep + env['PATH']
    cmake = shutil.which('cmake', path=env['PATH'])
    if not cmake:
        raise SystemExit('native CMake is required')
    configure = [cmake, '-S', ROOT/'bozo', '-B', engine_build, '-G', 'Ninja',
                 '-DCMAKE_BUILD_TYPE=Release', f'-DVP2S_BOZO_DATA={data.as_posix()}',
                 f'-DVP2S_BOZO_TEST_ISO={args.iso.resolve().as_posix() if args.iso.is_file() else ""}',
                 f'-DBOZO_FFMPEG_ROOT={args.ffmpeg}']
    if args.engine:
        configure += [f'-DVP2S_BOZO_ENGINE_ROOT={args.engine.resolve().as_posix()}']
    if os.name == 'nt':
        configure += [f'-DCMAKE_CXX_COMPILER={(native_bin/"g++.exe").as_posix()}']
    run(configure+['-DVP2S_BOZO_CODE=OFF'], data/'configure-tools.log', env)
    run([cmake, '--build', engine_build, '--target', 'bozo-recomp', 'bozo-externals', '-j', args.jobs],
        data/'build-tools.log', env)
    if args.stage == 'tools':
        return
    generate(args, build, data, engine_build, env)
    run([sys.executable,ROOT/'tools/vp2_bozo_texture_manifest.py',build/'vp2_texture_index.json',
         build/'vp2_textures',data/'textures.manifest','--module',data/'images/mod001.elf'],data/'texture-manifest.log',env)
    run([sys.executable,ROOT/'tools/vp2_glyphs.py','--assets',build/'extract/assets',
         '--textures',build/'vp2_textures','--texture-manifest',data/'textures.manifest','--out',data/'glyphs'],data/'glyph-conversion.log',env)
    run([sys.executable,ROOT/'tools/vp2_item_names.py','--assets',build/'extract/assets','--out',data/'item_names.txt'],data/'item-names.log',env)
    if args.stage == 'generate':
        return
    run(configure+['-DVP2S_BOZO_CODE=ON'], data/'configure-port.log', env)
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
