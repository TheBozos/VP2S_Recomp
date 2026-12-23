"""Game Rate 120 through the game's own frame skip (issue #26): one late frame's state (+DE bit 1, +A4 = 10 updates left)
is written into the field manager; the skipped updates' extra waits must keep 120, not drop to 60 and start it again.

  tests/test_bozo_game_rate.py <vp2s-bozo-headless> <USA iso> <field state> <its frame>
"""
import os
import re
import subprocess
import sys

exe, iso, state, start = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
late = start + 210
env = dict(os.environ, VP2S_GAME_RATE='120', VP2S_TRACE_GAME_RATE='1', VP2S_BOZO_SEED='1', PS2X_PAD_NO_HOST='1',
           VP2S_BOZO_DEBUG_POKE='48e2ac:02020001@%d-%d,48e274:41200000@%d-%d' % (late, late, late, late))
run = subprocess.run([exe, '--iso', iso, '--frames', str(start + 600), '--load-state', state], env=env, timeout=600,
                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='utf-8', errors='replace')
if run.returncode:
    sys.exit('the game exited %d\n%s' % (run.returncode, run.stdout[-2000:]))
changes = [(int(rate), int(sites, 16)) for rate, sites in
           re.findall(r'\[vp2s:game-rate\] vblank \d+: (\d+) \(sites ([0-9a-f]+) camera', run.stdout)]
first = next((i for i, (rate, _) in enumerate(changes) if rate == 120), None)
if first is None:
    sys.exit('never at 120 updates a second: %s' % changes[:10])
waits = sum(1 for _, sites in changes[first:] if not sites)
dropped = sum(1 for rate, _ in changes[first:] if rate != 120)
if not waits:
    sys.exit('the frame skip never ran: the state no longer exercises it')
if dropped:
    sys.exit('%d drops to 60 in the frame skip (%d extra waits)' % (dropped, waits))
print('120 kept through %d extra waits' % waits)
