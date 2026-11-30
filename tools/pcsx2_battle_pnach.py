#!/usr/bin/env python3
"""PCSX2 cheat (pnach) that starts a battle, as `vp2s-bozo --battle` does, for PCSX2 reference captures.

Hooks the script interpreter's step at 3ee288 (lw s1,0(a1); overlay code, so the hook is written only while the two
original halfwords are there) with a jump to a code cave at 0x80200. The first fetch after loading (MAP < 0; a MAP >= 0
also requires that value at 0x58c60c, which is the last warp target, not the current map) points the interpreter at an
injected `op 0x38 BATTLE FLAGS` at 0x80000, once (flag 'BATT' at 0x800f0; +f4 counts fetches, +f8 holds the map
word). There is no resume after the battle: use it from a save state, for captures only.

  python tools/pcsx2_battle_pnach.py -1 0x8f 0x06000000 > SLUS-21452_CC96CE93.pnach
Then copy it to Documents/PCSX2/cheats and enable it for the game ([EmuCore] EnableCheats = true, [Cheats]
Enable = <its name>) in gamesettings/SLUS-21452_CC96CE93.ini. Battles move with the left stick (tools/vpad.py LUP...).
"""
import struct, sys, capstone
MAP, BATTLE, FLAGS = int(sys.argv[1], 0), int(sys.argv[2], 0), int(sys.argv[3], 0)
CAVE, SNIP, DONE = 0x80200, 0x80000, 0x800f0
R = dict(zero=0, at=1, v1=3, a1=5, a2=6, s0=16, s1=17)
def I(op, rs, rt, imm): return (op << 26) | (R[rs] << 21) | (R[rt] << 16) | (imm & 0xffff)
def lui(rt, imm): return I(0x0f, 'zero', rt, imm)
def lw(rt, off, base): return I(0x23, base, rt, off)
def sw(rt, off, base): return I(0x2b, base, rt, off)
def addiu(rt, rs, imm): return I(0x09, rs, rt, imm)
def bne(rs, rt, off): return I(0x05, rs, rt, off)
def subu(rd, rs, rt): return (R[rs] << 21) | (R[rt] << 16) | (R[rd] << 11) | 0x23
def srl(rd, rt, sa): return (R[rt] << 16) | (R[rd] << 11) | (sa << 6) | 0x02
def j(target): return (0x02 << 26) | ((target >> 2) & 0x3ffffff)
NOP = 0
code = []
def emit(w): code.append(w); return len(code) - 1
# Evidence for a save state: +f4 counts fetches, +f8 the last map id seen.
emit(lui('at', 0x8)); emit(lw('v1', 0xf4, 'at')); emit(addiu('v1', 'v1', 1)); emit(sw('v1', 0xf4, 'at'))
emit(lui('at', 0x59)); emit(lw('v1', -0x39f4, 'at'))            # map id at 0x58c60c
emit(lui('a2', 0x8)); emit(sw('v1', 0xf8, 'a2'))
b1 = None
if MAP >= 0: emit(addiu('a2', 'zero', MAP)); b1 = emit(0); emit(NOP)   # bne v1,a2,out (MAP < 0: any map)
emit(lui('at', 0x8)); emit(lw('v1', DONE & 0xffff, 'at'))        # done flag: the magic 'BATT' once fired
emit(lui('a2', 0x4241)); emit(I(0x0d, 'a2', 'a2', 0x5454))       # ori a2,a2,0x5454
b2 = emit(0); emit(NOP)                                           # beq v1,a2,out
emit(sw('a2', DONE & 0xffff, 'at'))
emit(lw('v1', 0x600, 's0'))                                       # blob
emit(lui('a2', 0x8)); emit(addiu('a2', 'a2', -0x20))              # 0x7ffe0
emit(subu('v1', 'a2', 'v1')); emit(srl('v1', 'v1', 2)); emit(sw('v1', 0x18, 's0'))   # script pc -> snippet
emit(addiu('v1', 'a2', 0x24)); emit(sw('v1', 0x604, 's0'))        # args pointer 0x80004
emit(lui('a1', 0x8))                                              # a1 = snippet
out = emit(lw('s1', 0, 'a1')); emit(srl('a2', 's1', 8)); emit(j(0x3ee290)); emit(NOP)
if b1 is not None: code[b1] = bne('v1', 'a2', out - b1 - 1)
code[b2] = I(0x04, 'v1', 'a2', out - b2 - 1)   # beq
md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN)
for ins in md.disasm(b''.join(struct.pack('<I', w) for w in code), CAVE): print(f'  {ins.address:x} {ins.mnemonic} {ins.op_str}', file=sys.stderr)
NAME = f'Bozo battle {BATTLE:#x} on map {MAP}' if MAP >= 0 else f'Bozo battle {BATTLE:#x}'
lines = [f'[{NAME}]', f'author=VP2S Recomp (parity reference)',
         f'description=starts battle {BATTLE:#x} (op 0x38) at the first script fetch on map {MAP}']
w = lambda a, v: lines.append(f'patch=1,EE,{0x20000000 | a:08X},extended,{v:08X}')
for k, v in enumerate([0x3802, (0 << 16) | BATTLE, FLAGS]): w(SNIP + 4 * k, v)
for k, v in enumerate(code): w(CAVE + 4 * k, v)
# Hook only while the interpreter module is there and unpatched: halfwords 8cb1 at 3ee28a and 0011 at 3ee28e.
lines.append('patch=1,EE,E0038CB1,extended,003EE28A')
lines.append('patch=1,EE,E0020011,extended,003EE28E')
w(0x3ee288, j(CAVE)); w(0x3ee28c, NOP)
print('\n'.join(lines))
