#!/usr/bin/env python3
"""PCSX2 cheat (pnach) that plays a pad script INSIDE the game: no virtual pad, no HidHide, no shared device, so
several PCSX2 instances (and several recomp sessions) can run at once, each with its own inputs.

The game's own pad read (libpad2 scePad2Read(socket, data) or libpad scePadRead(port, slot, data)) is hooked at its
entry: the first two instructions move to a cave, which saves ra and the arguments and returns into a post stub. The
stub (only when the read succeeded, and optionally only for one socket/port) counts the reads and writes the script's
report for that read over the data the game gets back: the buttons (active low, libpad's bit order), the sticks
(RX, RY, LX, LY) and the twelve pressures; libpad's two-byte header (status, type) is left alone. The press table is
indexed by READS (the game's own polls, not wall-clock frames): runs are exact and repeatable.

  python tools/pcsx2_pad_pnach.py SCRIPT --read 0x121480 --api pad2 --elf build_usa/elf/main.elf
         [--base 0xc1000] [--offset F] [--scale S] [--socket N] [--name TEXT] > SLUS-xxxxx_CRC.pnach

SCRIPT: the Bozo pad script, `frame:BUTTON[+BUTTON]/duration,...` (UP DOWN LEFT RIGHT CROSS CIRCLE SQUARE TRIANGLE
L1 R1 L2 R2 L3 R3 START SELECT, and the left stick LUP LDOWN LLEFT LRIGHT). A press at script frame f lands on read
(f - offset) / scale. --read: the pad read's address (the SDK map, e.g. build_usa/sdk/main.toml). --elf: the file the
two hooked words are taken from (they must not be branches; the tool checks the usual cases). --base: free RAM for the
cave, its state and the table (VP2: 0xc1000; 0x80000-0x94000 is PCSX2's kernel). State words at base: +0 saved ra,
+4..+c saved a0..a2, +10 reads counted, +14 table offset of the current entry; they start at 0 (RAM is zeroed at
reset) and are never written by the patch lines. Diagnostics: +10 counts the reads that took a script report.
One folder per PCSX2 instance: `pcsx2-qt -datapath DIR -batch -nofullscreen -fastboot -- ISO` uses DIR/PCSX2/ (PCSX2
adds that subfolder itself): DIR/PCSX2/inis/PCSX2.ini (a copy of yours with SetupWizardIncomplete = false, an absolute
Bios folder, a memory card of the instance's own, and NO pad bindings, [InputSources] SDL = false), the lines here in
DIR/PCSX2/cheats/SERIAL_CRC.pnach and DIR/PCSX2/gamesettings/SERIAL_CRC.ini with [EmuCore] EnableCheats = true. No
device is shared, so the instances neither see the user's pad nor each other's inputs.
The output starts with a [name] header: PCSX2 then applies the lines only when the gamesettings ini also has
[Cheats] Enable = <that name> (JC2). Lines without a header (grep '^patch=') always apply. PCSX2 does not apply the
lines again after a -statefile load (TTA): boot runs are fine; after a state load, write the words through PINE.
"""
import argparse, os, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
from pad_script_to_p2m2 import parse

BITS = {'SELECT': 0x0001, 'L3': 0x0002, 'R3': 0x0004, 'START': 0x0008, 'UP': 0x0010, 'RIGHT': 0x0020, 'DOWN': 0x0040,
        'LEFT': 0x0080, 'L2': 0x0100, 'R2': 0x0200, 'L1': 0x0400, 'R1': 0x0800, 'TRIANGLE': 0x1000, 'CIRCLE': 0x2000,
        'CROSS': 0x4000, 'SQUARE': 0x8000}
PRESSURE = ['RIGHT', 'LEFT', 'UP', 'DOWN', 'TRIANGLE', 'CIRCLE', 'CROSS', 'SQUARE', 'L1', 'R1', 'L2', 'R2']
STICK = ('LUP', 'LDOWN', 'LLEFT', 'LRIGHT')
ENTRY = 24   # u32 first read, 18 report bytes, 2 spare

def report(held):
    mask = 0
    for n in held: mask |= BITS.get(n, 0)
    b = ~mask & 0xffff
    lx = 0 if 'LLEFT' in held else 255 if 'LRIGHT' in held else 0x80
    ly = 0 if 'LUP' in held else 255 if 'LDOWN' in held else 0x80
    return bytes([b & 0xff, b >> 8, 0x80, 0x80, lx, ly] + [0xff if n in held else 0 for n in PRESSURE])

def elf_words(path, addr, count):
    d = open(path, 'rb').read()
    phoff, phentsize, phnum = struct.unpack_from('<I', d, 0x1c)[0], *struct.unpack_from('<HH', d, 0x2a)
    for i in range(phnum):
        typ, off, vaddr, _, filesz = struct.unpack_from('<IIIII', d, phoff + i * phentsize)
        if typ == 1 and vaddr <= addr and addr + 4 * count <= vaddr + filesz:
            return list(struct.unpack_from(f'<{count}I', d, off + addr - vaddr))
    raise SystemExit(f'{addr:#x} is not in a loaded segment of {path}')

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('script'); ap.add_argument('--read', type=lambda s: int(s, 0), required=True)
    ap.add_argument('--api', choices=['pad2', 'pad'], default='pad2'); ap.add_argument('--elf', required=True)
    ap.add_argument('--base', type=lambda s: int(s, 0), default=0xc1000)
    ap.add_argument('--offset', type=int, default=0); ap.add_argument('--scale', type=float, default=1.0)
    ap.add_argument('--socket', type=int, default=None, help='only reads whose first argument (socket / port) is N')
    ap.add_argument('--name', default='Bozo scripted pad')
    a = ap.parse_args()
    orig = elf_words(a.elf, a.read, 2)
    for w in orig:   # no branch, jump or PC-relative word may move
        op = w >> 26
        if op in (1, 2, 3, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17) or (op == 0 and (w & 0x3f) in (8, 9)):
            raise SystemExit(f'hooked word {w:08x} is a branch or jump: pick another hook')
    STATE, CAVE = a.base, a.base + 0x40
    names = ['zero','at','v0','v1','a0','a1','a2','a3','t0','t1','t2','t3','t4','t5','t6','t7','s0','s1','s2','s3','s4','s5','s6','s7','t8','t9','k0','k1','gp','sp','fp','ra']
    R = {n: i for i, n in enumerate(names)}
    code, fix, labels = [], [], {}
    I = lambda op, rs, rt, imm: code.append((op << 26) | (R[rs] << 21) | (R[rt] << 16) | (imm & 0xffff))
    lui = lambda rt, v: I(0x0f, 'zero', rt, v); ori = lambda rt, rs, v: I(0x0d, rs, rt, v)
    addiu = lambda rt, rs, v: I(0x09, rs, rt, v)
    lw = lambda rt, off, b: I(0x23, b, rt, off); sw = lambda rt, off, b: I(0x2b, b, rt, off)
    lbu = lambda rt, off, b: I(0x24, b, rt, off); sb = lambda rt, off, b: I(0x28, b, rt, off)
    def Rt(rs, rt, rd, fn): code.append((R[rs] << 21) | (R[rt] << 16) | (R[rd] << 11) | fn)
    def br(op, rs, rt, l): fix.append((len(code), l)); I(op, rs, rt, 0); code.append(0)
    def li(rt, v): lui(rt, v >> 16); ori(rt, rt, v & 0xffff)
    def label(n): labels[n] = len(code)
    table = CAVE + 0x100
    # Entry (from the hook; t-registers are the callee's to clobber): save ra and the arguments, return into post.
    li('t0', STATE); sw('ra', 0, 't0'); sw('a0', 4, 't0'); sw('a1', 8, 't0'); sw('a2', 12, 't0')
    post = CAVE + 4 * (len(code) + 5)   # li ra (2), first word, j, second word
    li('ra', post)
    code.append(orig[0])
    code.append((0x02 << 26) | (((a.read + 8) >> 2) & 0x3ffffff)); code.append(orig[1])   # j read+8, second word in the slot
    assert CAVE + 4 * len(code) == post
    # Post: v0 = the read's result (size, or negative without a pad). Keep v0.
    li('t0', STATE); lw('t9', 0, 't0')
    code.append((0x01 << 26) | (R['v0'] << 21) | (0 << 16)); fix.append((len(code) - 1, 'out')); code.append(0)   # bltz v0, out
    if a.socket is not None:
        lw('t1', 4, 't0'); addiu('t2', 'zero', a.socket); br(0x05, 't1', 't2', 'out')
    lw('t1', 0x10, 't0'); addiu('t1', 't1', 1); sw('t1', 0x10, 't0')   # t1 = reads so far, this one included
    lw('t2', 0x14, 't0'); li('t5', table); Rt('t2', 't5', 't2', 0x21)   # t2 = current entry
    label('next')
    lw('t3', ENTRY, 't2'); Rt('t3', 't1', 't4', 0x2b)                  # sltu t4, next.first, reads  (next.first <= this read)
    br(0x04, 't4', 'zero', 'copy'); addiu('t2', 't2', ENTRY); br(0x04, 'zero', 'zero', 'next')
    label('copy')
    Rt('t2', 't5', 't3', 0x23); sw('t3', 0x14, 't0')                    # keep the entry's offset
    lw('t3', 8 if a.api == 'pad2' else 12, 't0')                         # the data buffer argument
    if a.api == 'pad': addiu('t3', 't3', 2)                              # after libpad's status and type bytes
    addiu('t4', 'zero', 18)
    label('byte')
    lbu('t6', 4, 't2'); sb('t6', 0, 't3'); addiu('t2', 't2', 1); addiu('t3', 't3', 1); addiu('t4', 't4', -1)
    br(0x05, 't4', 'zero', 'byte')
    label('out')
    Rt('t9', 'zero', 'zero', 0x08); code.append(0)                       # jr t9 (the caller's ra)
    for at, l in fix: code[at] = (code[at] & 0xffff0000) | ((labels[l] - at - 1) & 0xffff)
    assert CAVE + 4 * len(code) <= table, 'cave too long'
    # Table: state changes of the script, by read index.
    presses = parse(open(a.script, encoding='utf-8').read(), STICK)
    events = {}
    for start, dur, name in presses:
        for f, down in ((start, True), (start + dur, False)):
            r = max(0, round((f - a.offset) / a.scale)); events.setdefault(r, []).append((down, name))
    held, rows = set(), [(0, report(set()))]
    for r in sorted(events):
        for down, name in sorted(events[r], key=lambda e: e[0]):   # releases first, then presses
            (held.add if down else held.discard)(name)
        rep = report(held)
        if rows[-1][0] == r: rows[-1] = (r, rep)
        elif rows[-1][1] != rep: rows.append((r, rep))
    rows.append((0xffffffff, rows[-1][1]))
    data = b''.join(struct.pack('<I', r) + rep + b'\0\0' for r, rep in rows)
    lines = [f'[{a.name}]', 'author=Bozo recomps (scripted pad)', f'description={len(rows) - 1} pad states from {os.path.basename(a.script)}']
    w = lambda ad, v: lines.append(f'patch=1,EE,{0x20000000 | ad:08X},extended,{v:08X}')
    for k, v in enumerate(code): w(CAVE + 4 * k, v)
    for k in range(0, len(data), 4): w(table + k, struct.unpack_from('<I', data, k)[0])
    lines.append(f'patch=1,EE,E002{orig[0] & 0xffff:04X},extended,{a.read:08X}')   # hook only over the original words
    w(a.read, (0x02 << 26) | ((CAVE >> 2) & 0x3ffffff)); w(a.read + 4, 0)
    print('\n'.join(lines))
    print(f'{len(code)} cave words, {len(rows)} table rows up to read {rows[-2][0]}, table ends {table + len(data):#x}', file=sys.stderr)

if __name__ == '__main__':
    main()
