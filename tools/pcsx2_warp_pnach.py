#!/usr/bin/env python3
"""PCSX2 cheat (pnach): the native --warp (bozo/native_warp.cpp), once, for parity checks against PCSX2.
At the field script fetch 3ee288 (mod003; s0 = interpreter, a1 = instruction) a hook jumps to a code cave that, on
the map interpreter ([[48e048]+28] == s0), runs the snippet `3a07 map entry x y z camera facing` instead:
interpreter +604 = snippet + 4, +18 -= 8 (the handler's 1 + 7 brings it back), a1 = snippet; then it restores the
two hooked words. Snippet 0xc0000, cave 0xc0200, done flag 0xc01f0 (0x80000-0x94000 is the kernel's live RAM on
PCSX2), diagnostics: +1e0 cave entries, +1e4 map steps, +1e8 the interpreter it fired on.
Use L3: the hook is written only while L3 alone is held (the game's held-button halfword 0x1ca3e0 == 2) and fires on
the next map step. A hook present from the start (DELAY mode, fires after DELAY map steps) let the save room's
arrival script run through the cave and, in about half the runs, left it parked at its op 0x48 for good: no script
stepped again and the pad did nothing. With L3 held at a settled field: 3 runs out of 3 warped on the same frame.
  python tools/pcsx2_warp_pnach.py MAP,X,Y,Z[,FACING[,ENTRY]] L3 > SLUS-21452_CC96CE93.pnach
  python tools/pcsx2_warp_pnach.py B:ID[,STAGE[,FLAGS]] L3 > ...   (battle, as --battle: op 0x38 at the next map step)
A battle points the script pc at the injected `3802 (stage << 16 | id) flags` (the handler yields on it); there is
no resume afterwards (the script then fetches the zero words after it): for captures up to the return only.
Only the patch= lines go in Documents/PCSX2/cheats (plus gamesettings [EmuCore] EnableCheats = true); delete both
after. A run's RAM at the end: tools/pcsx2_vpad_replay.py --close with SaveStateOnShutdown, then
tools/pcsx2_state_ram.py on the resume state.
"""
import os, struct, sys
BATTLE = sys.argv[1].upper().startswith('B:')
v = [int(x, 0) for x in sys.argv[1][2 if BATTLE else 0:].split(',')]
if BATTLE: MAP = v[0]; STAGE = v[1] if len(v) > 1 else 0; FLAGS = v[2] if len(v) > 2 else 0x01000100
else: MAP, X, Y, Z = v[:4]; FACING = v[4] if len(v) > 4 else 0; ENTRY = v[5] if len(v) > 5 else 0
HOLD = len(sys.argv) > 2 and sys.argv[2].upper() == 'L3'   # 'L3': install the hook only while L3 is held, fire at once
DELAY = 0 if HOLD else int(sys.argv[2]) if len(sys.argv) > 2 else 0
# PNACH_BASE: another cave (e.g. 0xc2000) for a second injection from a save state whose RAM holds the first one's
# done flag (a warp state, then a battle). The pad cheat uses 0xc1000.
BASE = int(os.environ.get('PNACH_BASE', '0xc0000'), 0)
CAVE, SNIP = BASE + 0x200, BASE
names = ['zero','at','v0','v1','a0','a1','a2','a3','t0','t1','t2','t3','t4','t5','t6','t7','s0','s1','s2','s3','s4','s5','s6','s7','t8','t9','k0','k1','gp','sp','fp','ra']
R = {n: i for i, n in enumerate(names)}
def I(op, rs, rt, imm): return (op << 26) | (R[rs] << 21) | (R[rt] << 16) | (imm & 0xffff)
lui = lambda rt, imm: I(0x0f, 'zero', rt, imm)
lw = lambda rt, off, b: I(0x23, b, rt, off); sw = lambda rt, off, b: I(0x2b, b, rt, off)
sq = lambda rt, off, b: I(0x1f, b, rt, off); lq = lambda rt, off, b: I(0x1e, b, rt, off)
addiu = lambda rt, rs, imm: I(0x09, rs, rt, imm); ori = lambda rt, rs, imm: I(0x0d, rs, rt, imm)
sltiu = lambda rt, rs, imm: I(0x0b, rs, rt, imm)
bne = lambda rs, rt, off: I(0x05, rs, rt, off)
j = lambda t: (0x02 << 26) | ((t >> 2) & 0x3ffffff)
srl = lambda rd, rt, sa: (R[rt] << 16) | (R[rd] << 11) | (sa << 6) | 0x02
NOP = 0
code = []
def emit(w): code.append(w); return len(code) - 1
emit(addiu('sp', 'sp', -80)); emit(sq('t0', 0, 'sp')); emit(sq('t1', 16, 'sp')); emit(sq('t2', 32, 'sp')); emit(sq('t3', 48, 'sp')); emit(sq('t4', 64, 'sp'))
emit(lui('t2', BASE >> 16))
emit(lw('t0', 0x1e0, 't2')); emit(addiu('t0', 't0', 1)); emit(sw('t0', 0x1e0, 't2'))      # diag: cave entries
emit(lw('t0', 0x1f0, 't2')); b0 = emit(0); emit(NOP)            # done -> restore
emit(lui('t0', 0x49)); emit(lw('t0', 0xe048 - 0x10000, 't0')); bm = emit(0); emit(NOP)    # no field manager [48e048]
emit(srl('t1', 't0', 20)); bl = emit(0); emit(NOP)                                         # below 1 MB
emit(srl('t1', 't0', 25)); bh = emit(0); emit(NOP)                                         # above 32 MB
emit(I(0x0c, 't0', 't1', 3)); bu = emit(0); emit(NOP)                                      # unaligned
emit(lw('t0', 0x28, 't0')); bi = emit(0); emit(NOP)                                     # not the map interpreter
emit(lw('t0', 0x1e4, 't2')); emit(addiu('t0', 't0', 1)); emit(sw('t0', 0x1e4, 't2'))      # diag: map interpreter steps
if DELAY >= 0:
    emit(lw('t0', 0x1ec, 't2')); emit(addiu('t0', 't0', 1)); emit(sw('t0', 0x1ec, 't2'))
    emit(sltiu('t1', 't0', DELAY + 1)); b1 = emit(0); emit(NOP)                        # still waiting
else:   # DELAY -1: fire while L3 is held (the game's held-button halfword 0x1ca3e0, active high, L3 = 2)
    emit(lui('t0', 0x1d)); emit(I(0x25, 't0', 't1', 0xa3e0 - 0x10000)); emit(I(0x0c, 't1', 't1', 2))
    b1 = emit(0); emit(NOP)
emit(addiu('t0', 'zero', 1)); emit(sw('t0', 0x1f0, 't2'))
emit(sw('s0', 0x1e8, 't2'))                                                                # diag: the interpreter it fired on
emit(ori('t0', 't2', 4)); emit(sw('t0', 0x604, 's0'))
if BATTLE:   # script pc such that blob + 0x20 + 4 * pc = the snippet (32-bit wrap, as the fetch's addu)
    emit(lw('t0', 0x600, 's0')); emit(addiu('t1', 't2', -0x20)); emit((R['t1'] << 21) | (R['t0'] << 16) | (R['t1'] << 11) | 0x23)
    emit(srl('t1', 't1', 2)); emit(sw('t1', 0x18, 's0'))
else:
    emit(lw('t0', 0x18, 's0')); emit(addiu('t0', 't0', -8)); emit(sw('t0', 0x18, 's0'))
import os
for item in filter(None, os.environ.get('POKES', '').split(',')):
    a, val = (int(x, 16) for x in item.split(':'))
    emit(lui('t0', val >> 16)); emit(ori('t0', 't0', val & 0xffff))
    emit(lui('t1', ((a + 0x8000) >> 16) & 0xffff)); emit(sw('t0', a & 0xffff, 't1'))
# STORY=off:val,... (hex): words of the story block (id 3 in the table at 1d3690; its address moves between runs), as the
# native VP2S_BOZO_WARP_STORY, written with the warp (ev: storydiff.py of two native RAM dumps). The pairs are a data
# table at TABLE (written every frame, outside the done/L3 gate, so the gated block stays under one E0 skip) that the
# cave copies in a loop.
story = [tuple(int(x, 16) for x in item.split(':')) for item in filter(None, os.environ.get('STORY', '').split(','))]
TABLE = BASE + 0x600
assert TABLE + 8 * len(story) <= BASE + 0x1000, 'STORY table too long'
if story:
    emit(lui('t0', 0x1d)); emit(ori('t0', 't0', 0x3690)); emit(addiu('t3', 't0', 0x40)); emit(addiu('t2', 'zero', 0))
    find = len(code)   # t2 = the pointer whose id (+40) is 3
    emit(lw('t1', 0x40, 't0')); emit(I(0x0e, 't1', 't1', 3)); emit(bne('t1', 'zero', 2)); emit(NOP); emit(lw('t2', 0, 't0'))
    emit(addiu('t0', 't0', 4)); emit(bne('t0', 't3', find - len(code) - 1)); emit(NOP)
    skip = emit(0); emit(NOP)
    emit(lui('t0', TABLE >> 16)); emit(ori('t0', 't0', TABLE & 0xffff)); emit(addiu('t3', 't0', 8 * len(story)))
    copy = len(code)
    emit(lw('t1', 0, 't0')); emit((R['t1'] << 21) | (R['t2'] << 16) | (R['t1'] << 11) | 0x21)   # addu t1, t1, t2
    emit(lw('t4', 4, 't0')); emit(sw('t4', 0, 't1')); emit(addiu('t0', 't0', 8)); emit(bne('t0', 't3', copy - len(code) - 1)); emit(NOP)
    code[skip] = I(0x04, 't2', 'zero', len(code) - skip - 1)   # beq t2, zero: no block, no story
    for off, val in story: assert off < 0x600 and off % 4 == 0, hex(off)
emit(lui('t0', 0x8cb1)); emit(lui('t1', 0x3f)); emit(sw('t0', 0xe288 - 0x10000, 't1'))   # restore lw s1,0(a1)
emit(lui('t0', 0x0011)); emit(ori('t0', 't0', 0x3202)); emit(sw('t0', 0xe28c - 0x10000, 't1'))   # restore srl a2,s1,8
emit(lui('a1', BASE >> 16))
rest = emit(lq('t0', 0, 'sp')); emit(lq('t1', 16, 'sp')); emit(lq('t2', 32, 'sp')); emit(lq('t3', 48, 'sp')); emit(lq('t4', 64, 'sp')); emit(addiu('sp', 'sp', 80))
emit(lw('s1', 0, 'a1')); emit(j(0x3ee290)); emit(srl('a2', 's1', 8))
code[b0] = bne('t0', 'zero', rest - b0 - 1); code[bm] = I(0x04, 't0', 'zero', rest - bm - 1); code[bi] = bne('t0', 's0', rest - bi - 1); code[bl] = I(0x04, 't1', 'zero', rest - bl - 1); code[bh] = bne('t1', 'zero', rest - bh - 1); code[bu] = bne('t1', 'zero', rest - bu - 1); code[b1] = bne('t1', 'zero', rest - b1 - 1) if DELAY >= 0 else I(0x04, 't1', 'zero', rest - b1 - 1)
if BATTLE: snippet = [0x3802, (STAGE << 16) | MAP, FLAGS, 0, 0, 0, 0, 0]
else: snippet = [0x3a07, MAP, ENTRY, X & 0xffffffff, Y & 0xffffffff, Z & 0xffffffff, 0xffffffff, FACING & 0xffffffff]
what = f'battle {MAP:#x}' if BATTLE else f'warp to map {MAP}'
lines = [f'[Bozo {what}]', 'author=VP2S Recomp (parity reference)', f'description={what} once']
for k, (off, val) in enumerate(story): lines += [f'patch=1,EE,{0x20000000 | TABLE + 8 * k:08X},extended,{off:08X}', f'patch=1,EE,{0x20000000 | TABLE + 8 * k + 4:08X},extended,{val:08X}']
w = lambda a, val: lines.append(f'patch=1,EE,{0x20000000 | a:08X},extended,{val:08X}')
body = len(snippet) + len(code) + 4
assert body + 1 <= 0xff, f"{body} lines: too many for one E0 skip (shorten STORY)"
lines.append(f'patch=1,EE,E0{body + HOLD:02X}0000,extended,{0x00000000 | BASE + 0x1f0:08X}')   # all of it only while the done flag is 0
if HOLD:   # and only while L3 alone is held (the game's held-button halfword 0x1ca3e0 == 2): a hook present
    # through a map's arrival script (406 fetches through the cave) left the save room's script parked at op 0x48 for good
    lines.append(f'patch=1,EE,E0{body:02X}0002,extended,001CA3E0')
for k, val in enumerate(snippet): w(SNIP + 4 * k, val)
for k, val in enumerate(code): w(CAVE + 4 * k, val)
lines.append('patch=1,EE,E0038CB1,extended,003EE28A')
lines.append('patch=1,EE,E0020011,extended,003EE28E')
w(0x3ee288, j(CAVE)); w(0x3ee28c, NOP)
try:
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN)
    for ins in md.disasm(b''.join(struct.pack('<I', x) for x in code), CAVE): print(f'  {ins.address:x} {ins.mnemonic} {ins.op_str}', file=sys.stderr)
except ImportError: pass
print('\n'.join(lines))
