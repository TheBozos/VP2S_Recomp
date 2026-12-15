"""Online co-op on one PC: a host and a guest vp2s-bozo-headless over 127.0.0.1 (docs/COOP_DESIGN.md).

Both games run the same frames from the host's state (BozoEngine lockstep netplay); only the pads travel. The test
checks that the session goes live, that no desync is reported, and that both games end on the same EE RAM. With a
battle (--state/--battle) it can also check that the guest's pad drove the guest's characters: the first enemy's HP
must have dropped (--enemy-below), which only the guest's presses can do when the host never presses those buttons.
On the field, --ghost-away D checks the guest's ghost (bozo/native_coop.h, RAM 0x84000) flew at least D from the leader.

No window, no host devices (PS2X_PAD_NO_HOST), fresh scratch user folders and cards for each instance.

usage: test_bozo_coop.py EXE ISO [--frames N] [--state FILE --battle KEY] [--host-script F] [--guest-script F]
                         [--port N] [--enemy-below HP] [--ghost-away D] [--keep DIR]
"""
import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

p = argparse.ArgumentParser()
p.add_argument('exe')
p.add_argument('iso')
p.add_argument('--frames', type=int, default=400)
p.add_argument('--state')
p.add_argument('--battle')
p.add_argument('--host-script')
p.add_argument('--guest-script')
p.add_argument('--port', type=int, default=7841)
p.add_argument('--enemy-below', type=int)
p.add_argument('--ghost-away', type=float)
p.add_argument('--keep')
p.add_argument('--timeout', type=int, default=1500)
a = p.parse_args()

work = Path(a.keep) if a.keep else Path(tempfile.mkdtemp(prefix='vp2s-coop-'))
work.mkdir(parents=True, exist_ok=True)


def launch(role):
    user = work / f'{role}-user'
    shutil.rmtree(user, ignore_errors=True)
    (user / 'cards').mkdir(parents=True)
    env = {**os.environ, 'PS2X_USER_DIR': str(user), 'PS2X_PAD_NO_HOST': '1', 'PS2X_WINDOW_NO_FOCUS': '1',
           'VP2S_BOZO_SEED': '1', 'VP2S_BOZO_END_RAM': str(work / f'{role}.ram')}
    cmd = [a.exe, '--iso', a.iso, '--frames', str(a.frames), '--card-dir', str(user / 'cards'), '--net-hold']
    if role == 'host':
        cmd += ['--net-host', str(a.port)]
        if a.state:
            cmd += ['--load-state', a.state]
        if a.host_script:
            cmd += ['--pad-script', a.host_script]
    else:
        cmd += ['--net-join', f'127.0.0.1:{a.port}']
        if a.guest_script:
            cmd += ['--pad-script', a.guest_script]
    if a.battle:
        cmd += ['--battle', a.battle]   # both arm it: the injection is port-side, on every machine
    log = open(work / f'{role}.log', 'w')
    return subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, env=env), log


host, hlog = launch('host')
guest, glog = launch('guest')
codes = {}
for role, proc in (('host', host), ('guest', guest)):
    try:
        codes[role] = proc.wait(timeout=a.timeout)
    except subprocess.TimeoutExpired:
        host.kill(), guest.kill()
        raise SystemExit(f'{role} did not finish in {a.timeout} s (logs in {work})')
hlog.close(), glog.close()

failures = []
for role in ('host', 'guest'):
    text = (work / f'{role}.log').read_text(errors='replace')
    net = [line for line in text.splitlines() if line.startswith('[net]') or 'netplay' in line]
    print(f'--- {role} (exit {codes[role]})')
    print('\n'.join(net[-12:]))
    if codes[role] != 0:
        failures.append(f'{role} exited {codes[role]}')
    if any('Desync at' in line for line in net):
        failures.append(f'{role} reported a desync')
    if not (work / f'{role}.ram').exists():
        failures.append(f'{role} wrote no end RAM')
if not failures:
    h = (work / 'host.ram').read_bytes()
    g = (work / 'guest.ram').read_bytes()
    print('host  RAM', hashlib.sha256(h).hexdigest()[:16])
    print('guest RAM', hashlib.sha256(g).hexdigest()[:16])
    if h != g:
        diff = [i for i in range(0, len(h), 4) if h[i:i + 4] != g[i:i + 4]]
        failures.append(f'end RAM differs in {len(diff)} words, first at {diff[0]:#x}')
    if a.enemy_below is not None:
        w = lambda at: struct.unpack_from('<I', h, at & 0x1ffffff)[0]
        scene = w(0x1d366c)
        battle = next((w(at) for at in range(scene + 0xc000, scene + 0xd800, 4)
                       if 0x100000 <= w(at) < 0x2000000 and w(w(at)) == 0x16f7a0), 0)
        if not battle:
            failures.append('no battle at the end')
        else:
            unit = w(battle + 0x44)
            hp = w(w(unit + 0x818) + 0x10) ^ 0x1c6f7603
            print('first enemy HP', hp)
            if hp >= a.enemy_below:
                failures.append(f'first enemy HP {hp}, expected below {a.enemy_below}: the guest did not attack')
    if a.ghost_away is not None:
        magic, _, frames = struct.unpack_from('<4sII', h, 0x84000)
        leader = struct.unpack_from('<3f', h, 0x84010)
        ghost = struct.unpack_from('<3f', h, 0x84020)
        away = sum((x - y) ** 2 for x, y in zip(ghost, leader)) ** 0.5
        print(f'ghost {magic} after {frames} frames at {away:.0f} from the leader')
        if magic != b'GHST' or away < a.ghost_away:
            failures.append(f'ghost {magic} at {away:.0f} from the leader, expected at least {a.ghost_away:.0f}: it did not fly')
if failures:
    raise SystemExit('FAIL: ' + '; '.join(failures) + f' (logs in {work})')
print('co-op session: live, no desync, identical end RAM')
if not a.keep:
    shutil.rmtree(work, ignore_errors=True)
