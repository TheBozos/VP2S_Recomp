"""The decompiled routines' differential check (bozo/decomp/install.cpp) on a saved game: VP2S_DECOMP=check from a
state, then every routine the run called must have been checked with no mismatch, and each name given with --called
must have been called.

    test_decomp_check.py EXE ISO --state S --frames N [--called NAME ...]
"""
import argparse
import os
import re
import subprocess
import sys

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('exe')
p.add_argument('iso')
p.add_argument('--state', required=True)
p.add_argument('--frames', type=int, required=True)
p.add_argument('--called', nargs='*', default=[])
p.add_argument('--timeout', type=int, default=600)
a = p.parse_args()

env = dict(os.environ, VP2S_DECOMP='check', PS2X_PAD_NO_HOST='1', PS2X_WINDOW_NO_FOCUS='1', VP2S_BOZO_SEED='1')
run = subprocess.run([a.exe, '--iso', a.iso, '--frames', str(a.frames), '--load-state', a.state], env=env,
                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=a.timeout)
log = run.stdout.decode('utf-8', 'replace')
mismatches = [l for l in log.splitlines() if 'MISMATCH' in l]
rows = {m.group(1).strip(): (int(m.group(2)), int(m.group(3)), int(m.group(5)), int(m.group(4)))
        for m in re.finditer(r'\[vp2s:decomp\] (\S+)\s+0x[0-9a-f]+ calls\s+(\d+) checked\s+(\d+) skipped (\d+) failed (\d+)[^\n]*', log)
        if 'resumable' not in m.group(0)}   # resumable routines: the trace check (test_decomp_trace.py)
total = re.search(r'\[vp2s:decomp\] check: (\d+) routines bound, (\d+) called, (\d+) checks, (\d+) failed', log)
ok = True
if not total:
    print('no check summary in the log; its end:\n' + '\n'.join(log.splitlines()[-30:]))
    sys.exit(1)
for line in mismatches[:20]:
    print(line)
for name, (calls, checked, failed, skipped) in sorted(rows.items()):
    print(f'{name:40} calls {calls:9} checked {checked:6} failed {failed}')
    # A routine none of whose calls could be compared fails, unless its sampled calls were skipped: they left on an
    # event (a wait), or the routine is one check mode cannot compare (install.cpp uncheckable). The routes and the
    # trace check cover those.
    if failed or (calls and not checked and not skipped):
        ok = False
for name in a.called:
    if rows.get(name, (0, 0, 0, 0))[0] == 0:
        print(f'{name}: not called by this run')
        ok = False
print(total.group(0))
if int(total.group(4)) or mismatches:
    ok = False
print('decomp check passed' if ok else 'decomp check FAILED')
sys.exit(0 if ok else 1)
