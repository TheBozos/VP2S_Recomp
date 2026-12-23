"""A save state made in the middle of a run, loaded again and played on, ends with the memory of the run that made it.

    test_state_roundtrip.py <exe> <iso> --state <file> --save-at N --frames M [-- <more run arguments>]

Compares the end-of-run images with every moved record at its home (VP2S_BOZO_END_RAM's .inplace).
"""
import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    argv = sys.argv[1:]
    more = argv[argv.index('--') + 1:] if '--' in argv else []
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe')
    p.add_argument('iso')
    p.add_argument('--state', required=True)
    p.add_argument('--save-at', required=True)
    p.add_argument('--frames', required=True)
    a = p.parse_args(argv[:argv.index('--')] if '--' in argv else argv)
    with tempfile.TemporaryDirectory(prefix='vp2s-state-') as tmp:
        saved = Path(tmp) / 'mid.state'

        def run(name, state, extra):
            end = Path(tmp) / f'{name}.bin'
            env = {**os.environ, 'PS2X_PAD_NO_HOST': '1', 'PS2X_WINDOW_NO_FOCUS': '1', 'VP2S_BOZO_SEED': '1',
                   'PS2X_USER_DIR': str(Path(tmp) / name), 'VP2S_BOZO_END_RAM': str(end)}
            r = subprocess.run([a.exe, '--iso', a.iso, '--frames', a.frames, '--load-state', str(state), *extra],
                               env=env, capture_output=True, text=True, errors='replace')
            messages = [s for s in r.stderr.splitlines() if s.startswith('[state]')]
            if r.returncode:
                sys.exit(f'{name}: exit {r.returncode}: ' + ' | '.join((messages or r.stderr.splitlines())[-3:]))
            return Path(str(end) + '.inplace').read_bytes(), messages

        whole, messages = run('whole', a.state, [*more, '--save-state', str(saved), '--save-state-at', a.save_at])
        if not saved.exists():
            sys.exit('no state was saved: ' + ' | '.join(messages))
        again, _ = run('again', saved, [])
    differ = [i for i in range(0, len(whole), 4) if whole[i:i + 4] != again[i:i + 4]] if whole != again else []
    if differ:
        sys.exit(f'{len(differ)} words differ, the first at 0x{differ[0]:x}')
    print('the reloaded run ends with the same memory')


if __name__ == '__main__':
    main()
