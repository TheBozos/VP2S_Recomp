"""The trace check of the resumable decompiled routines (bozo/decomp/install.cpp, tools/vp2_decomp_trace.py): the
same scene run twice, with the recompiled originals (VP2S_DECOMP=off) and with the drafts (VP2S_DECOMP_DRAFTS=1), each
recording its routines' entries, exits and guest calls (the plain C++ calls its neighbours directly and records no call:
the proof and the scenes compare it with the drafts); the two traces must be equal, and each routine in --expect must appear.

    test_decomp_trace.py <exe> <iso> --expect 0x36c720 [...] -- <run arguments (--frames, --load-state, ...)>
"""
import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import vp2_decomp_trace  # noqa: E402


def main():
    argv = sys.argv[1:]
    rest = argv[argv.index('--') + 1:] if '--' in argv else []
    argv = argv[:argv.index('--')] if '--' in argv else argv
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe')
    p.add_argument('iso')
    p.add_argument('--expect', nargs='+', default=[], help='routines (addresses) that must be recorded')
    p.add_argument('--expect-pc', nargs='+', default=[], help='record pcs (a site run on at, a call) that must appear')
    p.add_argument('--env', nargs='+', default=[], help='KEY=VALUE for both runs (a debug poke that steers a path)')
    a = p.parse_args(argv)
    # A run ctest killed at its timeout never cleans up: its traces (~20 GB) stay. Earlier ones (over two hours old:
    # no test of these runs that long) go first.
    import shutil, time
    for old in Path(tempfile.gettempdir()).glob('vp2s-decomp-trace-*'):
        try:
            if time.time() - old.stat().st_mtime > 7200:
                shutil.rmtree(old, ignore_errors=True)
        except OSError:
            pass
    with tempfile.TemporaryDirectory(prefix='vp2s-decomp-trace-') as tmp:
        traces = {}
        for mode in ('off', 'on'):
            trace = Path(tmp) / f'{mode}.bin'
            env = dict(os.environ, VP2S_DECOMP=mode, VP2S_DECOMP_RECORD=str(trace), PS2X_PAD_NO_HOST='1',
                       PS2X_WINDOW_NO_FOCUS='1', VP2S_BOZO_SEED='1')
            if mode == 'on':
                env['VP2S_DECOMP_DRAFTS'] = '1'
            env.update(item.split('=', 1) for item in a.env)
            run = subprocess.run([a.exe, '--iso', a.iso] + rest, env=env, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, timeout=1800)
            log = run.stdout.decode(errors='replace')
            if run.returncode or not trace.exists():
                print(log[-3000:])
                print(f'FAIL: the {mode} run (exit {run.returncode})')
                return 1
            traces[mode] = trace
        seen = {r['routine'] for r in vp2_decomp_trace.records(traces['off'])}
        pcs = {r['pc'] for r in vp2_decomp_trace.records(traces['off'])}
        missing = [x for x in a.expect if int(x, 16) not in seen] + [x for x in a.expect_pc if int(x, 16) not in pcs]
        if missing:
            print(f'FAIL: no record of {", ".join(missing)} (seen: {", ".join(hex(x) for x in sorted(seen))})')
            return 1
        sys.argv = ['vp2_decomp_trace.py', str(traces['off']), str(traces['on'])]
        result = vp2_decomp_trace.main()
        print('PASS' if result == 0 else 'FAIL: the traces differ')
        return result


if __name__ == '__main__':
    sys.exit(main())
