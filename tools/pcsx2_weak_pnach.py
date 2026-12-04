#!/usr/bin/env python3
"""PCSX2 cheat (pnach): the native weak-enemies cheat (bozo/native_cheats.cpp weakenEnemies), for parity captures.
Battle records sit at different heap addresses in every run, so the cheat is code: the game's frame wait 0x112150
(main ELF, called once per frame) jumps to a cave at 0xc0800 that finds the running battle (class 16f7a0, in the
scene [1d366c] +c000..+d800), and drops each live enemy unit's record (battle +44.., unit +818: kind 2, HP checksum
valid, not fallen) to 1 HP, rewriting the checksum +18 = +1c ^ ((+10 + 0x1d9) ^ (+08 + +0c)) as the game's HP
setter does. Then it runs the two hooked instructions and returns. Diagnostics: 0xc0bf0 frames, 0xc0bf4 battles
seen, 0xc0bf8 records weakened.
  python tools/pcsx2_weak_pnach.py > extra.pnach   (patch= lines; append them to the game's cheat file)
Verified 2026-12-04: battle 0x18 from the Coriander save (pcsx2_warp_pnach.py B:0x18 L3) won to the results screen.
Battles move with the left stick: bind it for the run (Pad1 `LUp = SDL-1/-LeftY`, ini restored afterwards).
"""
import struct, sys
CAVE, DIAG, HOOK = 0xc0800, 0xc0bf0, 0x112150
ORIGINAL = [0x27bdffd0, 0x3c01001e]   # addiu sp,sp,-0x30 ; lui at,0x1e
HP_KEY, KIND_KEY, FLAGS_KEY = 0x1c6f7603, 0x65, 0xa9c3
names = ['zero','at','v0','v1','a0','a1','a2','a3','t0','t1','t2','t3','t4','t5','t6','t7','s0','s1','s2','s3','s4','s5','s6','s7','t8','t9','k0','k1','gp','sp','fp','ra']
R = {n: i for i, n in enumerate(names)}
code, fix, labels = [], [], {}
def I(op, rs, rt, imm): code.append((op << 26) | (R[rs] << 21) | (R[rt] << 16) | (imm & 0xffff))
def Rt(rs, rt, rd, sa, fn): code.append((R[rs] << 21) | (R[rt] << 16) | (R[rd] << 11) | (sa << 6) | fn)
def B(op, rs, rt, label): fix.append((len(code), label)); I(op, rs, rt, 0); code.append(0)   # branch + nop slot
lui = lambda rt, v: I(0x0f, 'zero', rt, v)
ori = lambda rt, rs, v: I(0x0d, rs, rt, v)
addiu = lambda rt, rs, v: I(0x09, rs, rt, v)
andi = lambda rt, rs, v: I(0x0c, rs, rt, v)
lw = lambda rt, off, b: I(0x23, b, rt, off); sw = lambda rt, off, b: I(0x2b, b, rt, off)
lbu = lambda rt, off, b: I(0x24, b, rt, off); lhu = lambda rt, off, b: I(0x25, b, rt, off)
sq = lambda rt, off, b: I(0x1f, b, rt, off); lq = lambda rt, off, b: I(0x1e, b, rt, off)
sltiu = lambda rt, rs, v: I(0x0b, rs, rt, v); sltu = lambda rd, rs, rt: Rt(rs, rt, rd, 0, 0x2b)
srl = lambda rd, rt, sa: Rt('zero', rt, rd, sa, 0x02)
addu = lambda rd, rs, rt: Rt(rs, rt, rd, 0, 0x21); xor = lambda rd, rs, rt: Rt(rs, rt, rd, 0, 0x26)
beq = lambda rs, rt, l: B(0x04, rs, rt, l); bne = lambda rs, rt, l: B(0x05, rs, rt, l)
def li(rt, v): lui(rt, (v >> 16) & 0xffff); ori(rt, rt, v & 0xffff)
def label(n): labels[n] = len(code)
def pointer(reg, tmp, fail):   # reg in 0x100000..0x1ffffff and word aligned, else branch to fail
    srl(tmp, reg, 20); beq(tmp, 'zero', fail); srl(tmp, reg, 25); bne(tmp, 'zero', fail)
    andi(tmp, reg, 3); bne(tmp, 'zero', fail)
regs = ['t0', 't1', 't2', 't3', 't4', 't5', 't6', 't7', 'a0', 'a1']
addiu('sp', 'sp', -16 * len(regs))
for k, r in enumerate(regs): sq(r, 16 * k, 'sp')
li('a1', DIAG); lw('t0', 0, 'a1'); addiu('t0', 't0', 1); sw('t0', 0, 'a1')          # diag: frames
lui('t0', 0x1d); lw('t0', 0x366c - 0x10000 if 0x366c >= 0x8000 else 0x366c, 't0')   # scene [1d366c]
pointer('t0', 't1', 'out')
li('t1', 0xc000); addu('t1', 't0', 't1'); li('t2', 0xd800); addu('t2', 't0', 't2'); li('t3', 0x16f7a0)
label('scan')
lw('t4', 0, 't1')
pointer('t4', 't5', 'next')
lw('t5', 0, 't4'); beq('t5', 't3', 'found')
label('next')
addiu('t1', 't1', 4); sltu('t5', 't1', 't2'); bne('t5', 'zero', 'scan')
beq('zero', 'zero', 'out')
label('found')                                     # t4 = battle object
lw('t0', 4, 'a1'); addiu('t0', 't0', 1); sw('t0', 4, 'a1')                         # diag: battle frames
addiu('t6', 't4', 0x44); addiu('t7', 't4', 0x64)   # units +44..+60
label('unit')
lw('t0', 0, 't6'); pointer('t0', 't1', 'unext')
lw('t0', 0x818, 't0'); pointer('t0', 't1', 'unext')                                # t0 = record
lbu('t1', 0x5a, 't0'); I(0x0e, 't1', 't1', KIND_KEY); andi('t1', 't1', 3)          # xori: kind
addiu('t2', 'zero', 2); bne('t1', 't2', 'unext')
lhu('t1', 0x62, 't0'); I(0x0e, 't1', 't1', FLAGS_KEY); andi('t1', 't1', 0x20); bne('t1', 'zero', 'unext')   # fallen
lw('t1', 8, 't0'); lw('t2', 0xc, 't0'); addu('t1', 't1', 't2')                    # t1 = base + max
lw('t2', 0x10, 't0'); addiu('t3', 't2', 0x1d9); xor('t3', 't3', 't1')
lw('t5', 0x1c, 't0'); xor('t3', 't3', 't5'); lw('a0', 0x18, 't0'); bne('t3', 'a0', 'unext')   # checksum valid
li('t3', HP_KEY); xor('a0', 't2', 't3'); sltiu('a0', 'a0', 2); bne('a0', 'zero', 'unext')     # already <= 1
I(0x0e, 't3', 't2', 1)                             # xori t2, t3, 1: HP 1 encoded
sw('t2', 0x10, 't0'); addiu('t3', 't2', 0x1d9); xor('t3', 't3', 't1'); xor('t3', 't3', 't5'); sw('t3', 0x18, 't0')
lw('t3', 8, 'a1'); addiu('t3', 't3', 1); sw('t3', 8, 'a1')                         # diag: weakened
label('unext')
addiu('t6', 't6', 4); bne('t6', 't7', 'unit')
label('out')
for k, r in enumerate(regs): lq(r, 16 * k, 'sp')
addiu('sp', 'sp', 16 * len(regs))
code.extend(ORIGINAL)
code.append((0x02 << 26) | (((HOOK + 8) >> 2) & 0x3ffffff)); code.append(0)          # j 0x112158
for at, l in fix: code[at] |= (labels[l] - at - 1) & 0xffff
assert CAVE + 4 * len(code) <= DIAG, len(code)
lines = []
w = lambda a, v: lines.append(f'patch=1,EE,{0x20000000 | a:08X},extended,{v:08X}')
for k, v in enumerate(code): w(CAVE + 4 * k, v)
# Hook only while the frame wait still holds its own first words (main ELF: always, unless overwritten).
lines.append(f'patch=1,EE,E002{ORIGINAL[0] & 0xffff:04X},extended,{HOOK:08X}')
w(HOOK, (0x02 << 26) | ((CAVE >> 2) & 0x3ffffff)); w(HOOK + 4, 0)
print('\n'.join(lines))
print(f'{len(code)} cave words', file=sys.stderr)
