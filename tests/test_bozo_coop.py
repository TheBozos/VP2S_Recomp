"""Online co-op on one PC: a host and a guest vp2s-bozo-headless over 127.0.0.1 (docs/COOP_DESIGN.md).

Both games run the same frames from the host's state (BozoEngine lockstep netplay); only the pads travel. The test
checks that the session goes live, that no desync is reported, and that both games end on the same EE RAM. With a
battle (--state/--battle) it can also check that the guest's pad drove the guest's characters: the first enemy's HP
must have dropped (--enemy-below), which only the guest's presses can do when the host never presses those buttons.
With --guest-frames N the guest leaves at frame N (its run ends) and the host plays on alone: the session must end
without a desync and the host must finish (the end RAMs then differ, as they should). With --enemy-below and a host
script that presses the guest's buttons only after the leave, this checks the guest's characters went back to the host.
With --menu-cursor N the guest must own the open camp menu at the end (world part "coop": opener 1) with its main-list
cursor on N: the guest's pad drove it and the host's presses did not.
On the field, --ghost-away D checks the guest's ghost (world part "coop", bozo/native_coop.cpp) flew at least D from the
leader. The world (game state moved out of guest RAM, bozo/native_world.h) must end identical on every machine too.
With --guests N (2 or 3) more guests join (players 3 and 4, each asks for its own slot; the host holds its first frame
until all are in): --guest-script is given once per guest, in order, and every machine must end on the same EE RAM.
With --window the machines are hidden windows: --host-env/--guest-env VP2S_OWN_PICTURE=4:3 or 16:9 then give each its own
screen shape (docs/COOP_DESIGN.md, Presentation), and they must still end on the same EE RAM.
With --guest-frames, guest 1 leaves and the others play on with the host from a new state: they must still match.

No window, no host devices (PS2X_PAD_NO_HOST), fresh scratch user folders and cards for each instance.

usage: test_bozo_coop.py EXE ISO [--frames N] [--state FILE --battle KEY] [--host-script F] [--guest-script F ...]
                         [--guests N] [--port N] [--enemy-below HP] [--ghost-away D] [--guest-frames N]
                         [--menu-cursor N] [--keep DIR]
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
p.add_argument('--guest-script', action='append', default=[])
p.add_argument('--guests', type=int, default=1)
p.add_argument('--port', type=int, default=7841)
p.add_argument('--enemy-below', type=int)
p.add_argument('--ghost-away', type=float)
p.add_argument('--units-away', type=float, help='battle: the guest\'s characters (3 and 4) at least this far from the leader, '
               'the host\'s second character nearer (the guest walked theirs with their own stick)')
p.add_argument('--guest-frames', type=int)
p.add_argument('--menu-cursor', type=int)
p.add_argument('--keep')
p.add_argument('--host-env', action='append', default=[], help='VAR=value for the host alone (its settings are the session\'s)')
p.add_argument('--guest-env', action='append', default=[], help='VAR=value for the guests alone')
p.add_argument('--window', action='store_true', help='EXE is the window program: run hidden (its screen shape is then in the picture)')
p.add_argument('--timeout', type=int, default=1500)
a = p.parse_args()

work = Path(a.keep) if a.keep else Path(tempfile.mkdtemp(prefix='vp2s-coop-'))
work.mkdir(parents=True, exist_ok=True)


def launch(role, index=0):
    user = work / f'{role}-user'
    shutil.rmtree(user, ignore_errors=True)
    (user / 'cards').mkdir(parents=True)
    env = {**os.environ, 'PS2X_USER_DIR': str(user), 'PS2X_PAD_NO_HOST': '1', 'PS2X_WINDOW_NO_FOCUS': '1',
           'VP2S_BOZO_SEED': '1', 'VP2S_BOZO_END_RAM': str(work / f'{role}.ram')}
    frames = a.guest_frames if index == 1 and a.guest_frames else a.frames
    cmd = [a.exe, '--iso', a.iso, '--frames', str(frames), '--card-dir', str(user / 'cards'), '--net-hold']
    if a.window:
        cmd += ['--hidden-window']
    if role != 'host':
        env.update(item.split('=', 1) for item in a.guest_env)
    if role == 'host':
        env.update(item.split('=', 1) for item in a.host_env)
        cmd += ['--net-host', str(a.port)]
        if a.guests > 1:
            cmd += ['--net-players', str(a.guests + 1)]
        if a.state:
            cmd += ['--load-state', a.state]
        if a.host_script:
            cmd += ['--pad-script', a.host_script]
    else:
        cmd += ['--net-join', f'127.0.0.1:{a.port}', '--net-slot', str(index)]
        if len(a.guest_script) >= index:
            cmd += ['--pad-script', a.guest_script[index - 1]]
    if a.battle:
        cmd += ['--battle', a.battle]   # both arm it: the injection is port-side, on every machine
    log = open(work / f'{role}.log', 'w')
    return subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, env=env), log


roles = ['host'] + ['guest' if i == 1 else f'guest{i}' for i in range(1, a.guests + 1)]
procs = {role: launch(role, i) for i, role in enumerate(roles)}
codes = {}
for role in roles:
    try:
        codes[role] = procs[role][0].wait(timeout=a.timeout)
    except subprocess.TimeoutExpired:
        for proc, _ in procs.values():
            proc.kill()
        raise SystemExit(f'{role} did not finish in {a.timeout} s (logs in {work})')
for _, log in procs.values():
    log.close()

def world_part(data, name):
    """A part's bytes in a world dump (bozo/native_world.h: the "vp2s-world" save-state section, a nested section per
    part; a section is its name's length (u64) and bytes, its size (u64), then its fields). None when absent."""
    def section(at, end):
        n = struct.unpack_from('<Q', data, at)[0]
        label = data[at + 8:at + 8 + n].decode()
        size = struct.unpack_from('<Q', data, at + 8 + n)[0]
        start = at + 16 + n
        return label, start, start + size
    if len(data) < 16:
        return None
    label, at, end = section(0, len(data))
    while at < end:
        label, start, stop = section(at, end)
        if label == name:
            return data[start:stop]
        at = stop
    return None


failures = []
for role in roles:
    text = (work / f'{role}.log').read_text(errors='replace')
    net = [line for line in text.splitlines() if line.startswith('[net]') or 'netplay' in line]
    print(f'--- {role} (exit {codes[role]})')
    print('\n'.join(net[-12:]))
    if codes[role] != 0:
        failures.append(f'{role} exited {codes[role]}')
    if any('Desync at' in line for line in net):
        failures.append(f'{role} reported a desync')
    if not (work / f'{role}.ram').exists() and not (work / f'{role}.ram.inplace').exists():
        failures.append(f'{role} wrote no end RAM')
    elif not (work / f'{role}.ram.world').exists():
        failures.append(f'{role} wrote no end world')


def end_ram(role):
    """The end RAM with the records moved out of it (bozo/decomp/moved.h) at their places."""
    whole = work / f'{role}.ram.inplace'
    return (whole if whole.exists() else work / f'{role}.ram').read_bytes()


if not failures:
    h = end_ram('host')
    hw = (work / 'host.ram.world').read_bytes()
    for role in roles:
        print(f'{role:7} RAM', hashlib.sha256(end_ram(role)).hexdigest()[:16])
    if a.guest_frames:
        if not any('end' in line.lower() or 'left' in line.lower() for line in (work / 'host.log').read_text(errors='replace').splitlines() if line.startswith('[net]')):
            failures.append('the host saw no end of the session')
    # Every machine still playing at the end holds the host's RAM (guest 1 left with --guest-frames).
    for role in roles[2 if a.guest_frames else 1:]:
        g = end_ram(role)
        if h != g:
            diff = [i for i in range(0, len(h), 4) if h[i:i + 4] != g[i:i + 4]]
            failures.append(f'{role}: end RAM differs in {len(diff)} words, first at {diff[0]:#x}')
        if (work / f'{role}.ram.world').read_bytes() != hw:
            failures.append(f'{role}: end world differs from the host\'s')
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
    if a.units_away is not None:
        w = lambda at: struct.unpack_from('<I', h, at & 0x1ffffff)[0]
        scene = w(0x1d366c)
        battle = next((w(at) for at in range(scene + 0xc000, scene + 0xd800, 4)
                       if 0x100000 <= w(at) < 0x2000000 and w(w(at)) == 0x16f7a0), 0)
        if not battle:
            failures.append('no battle at the end')
        else:
            at = [struct.unpack_from('<3f', h, (w(battle + 0x34 + 4 * i) & 0x1ffffff) + 0x150) for i in range(4)]
            away = [sum((x - y) ** 2 for x, y in zip(p, at[0])) ** 0.5 for p in at]
            print('party distances from the leader', ' '.join(f'{d:.0f}' for d in away))
            if min(away[2:]) < a.units_away or away[1] >= a.units_away:
                failures.append(f'party at {away[1]:.0f}/{away[2]:.0f}/{away[3]:.0f} from the leader: expected the guest\'s '
                                f'characters (3, 4) at least {a.units_away:.0f} away and the host\'s second nearer')
    coop = world_part(hw, 'coop')
    if (a.menu_cursor is not None or a.ghost_away is not None) and coop is None:
        failures.append('no co-op part in the host\'s world')
        coop = bytes(0x74)
    if a.menu_cursor is not None:
        magic, opener, _, camp = struct.unpack_from('<4sIII', coop, 0x60)
        cursor = struct.unpack_from('<I', h, (camp & 0x1ffffff) + 0xbc)[0] if camp else None
        print(f'menu {magic} opener {opener} camp {camp:#x} cursor {cursor}')
        if magic != b'MENU' or opener != 1 or not camp or cursor != a.menu_cursor:
            failures.append(f'camp menu opener {opener}, cursor {cursor}: expected the guest\'s menu on {a.menu_cursor}')
    if a.ghost_away is not None:
        magic, _, frames = struct.unpack_from('<4sII', coop, 0)
        leader = struct.unpack_from('<3f', coop, 0x10)
        ghost = struct.unpack_from('<3f', coop, 0x20)
        away = sum((x - y) ** 2 for x, y in zip(ghost, leader)) ** 0.5
        print(f'ghost {magic} after {frames} frames at {away:.0f} from the leader')
        if magic != b'GHST' or away < a.ghost_away:
            failures.append(f'ghost {magic} at {away:.0f} from the leader, expected at least {a.ghost_away:.0f}: it did not fly')
if failures:
    raise SystemExit('FAIL: ' + '; '.join(failures) + f' (logs in {work})')
print(f'co-op session ({a.guests + 1} players): live, no desync, ' +
      ('guest 1 left, the others played on' + (' with identical end RAM' if a.guests > 1 else '') if a.guest_frames
       else 'identical end RAM'))
if not a.keep:
    shutil.rmtree(work, ignore_errors=True)
