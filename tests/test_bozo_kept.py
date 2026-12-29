"""No thread of the game may rest inside converted C++ (bozo/decomp/clean.cpp): it would keep a host stack, and no state
can be saved while one is kept (save states, and a co-op guest, which must take the host's).

Runs the game headless with VP2S_DECOMP_TRACE_KEPT=1, which counts the frames each kept stack was there at the end of,
and fails when one was there in more than a tenth of them.

usage: test_bozo_kept.py EXE ISO [--frames N] [--state FILE]...     (from boot, then from each state)
"""
import argparse
import os
import re
import subprocess
import tempfile

p = argparse.ArgumentParser()
p.add_argument('exe')
p.add_argument('iso')
p.add_argument('--frames', type=int, default=1500)
p.add_argument('--state', action='append', default=[])
p.add_argument('--timeout', type=int, default=400)
a = p.parse_args()
bad = 0
for state in [None, *a.state]:
    with tempfile.TemporaryDirectory(prefix='vp2s-kept-') as cards:
        env = {**os.environ, 'VP2S_DECOMP_TRACE_KEPT': '1', 'PS2X_PAD_NO_HOST': '1', 'PS2X_USER_DIR': cards}
        first = 0
        if state:
            # (a run ends at a frame's number, and a state goes on from its own)
            probe = subprocess.run([a.exe, '--iso', a.iso, '--frames', '1', '--card-dir', cards, '--load-state', state],
                                   capture_output=True, text=True, errors='replace', env=env, timeout=a.timeout)
            m = re.search(r'\[state\] loaded .*\(frame (\d+)\)', probe.stdout + probe.stderr)
            if not m:
                raise SystemExit(f'{state} did not load')
            first = int(m[1])
        cmd = [a.exe, '--iso', a.iso, '--frames', str(first + a.frames), '--card-dir', cards]
        run = subprocess.run(cmd + (['--load-state', state] if state else []), capture_output=True, text=True,
                             errors='replace', env=env, timeout=a.timeout)
    kept = [int(n) for n in re.findall(r'\[vp2s:kept\] (\d+) frames:', run.stdout + run.stderr)]
    over = [n for n in kept if n > a.frames // 10]
    print(f'{state or "boot"}: exit {run.returncode}, stacks kept over {max(kept, default=0)} of {a.frames} frames at most')
    bad += bool(over) or run.returncode != 0
raise SystemExit(f'{bad} runs failed' if bad else 0)
