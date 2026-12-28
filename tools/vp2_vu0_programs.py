"""VU0's own programs (the game's common vector maths, uploaded once from mod001) as the statements the lifted drafts use.

    python tools/vp2_vu0_programs.py build_usa/elf/mod001.elf [-o vu0_programs.cpp]

program(entry) gives a program's statements, one a line. The programs run straight on but for the matrix inverse, whose four
pivots are kept away from 0 (a comparison by the clip flags and one of two instructions); those that read the status flags
or walk VU0's data memory are left out: PROGRAMS names those that are done. The order
of a pair's two halves, and when a quotient arrives in Q, are settled here: nothing of the pipeline is left in the statements.
The second program of the game's (skinning, uploaded by the routines that need it) is not this one: OTHERS are its callers.
"""
import argparse
import re
import struct
from pathlib import Path

BEGIN = 0x3122a4        # the first upload's VIF code (0x4a, 256 pairs to 0); the second follows it (197 pairs to 0x800)
PROGRAMS = (0x000, 0x188, 0x1b0, 0x1f0, 0x250, 0x2d0, 0x670, 0x720, 0x728, 0x7f0, 0x830, 0x898, 0x958, 0x9e8, 0xa18, 0xa78, 0xaa0, 0xae8)
INVERSE = 0x2d0         # vf1 to vf4 in their place
OTHERS = {'218220', '218600', '236bc0', '2a03b0'}
MEMORY = (0xb727c5ac, 0x3727c5ac, 0, 0)     # VU0's data at 0, all that these read of it: -0.00001, 0.00001, 0, 0
LATENCY = {'div': 7, 'sqrt': 7, 'rsqrt': 13}


def image(elf):
    data = Path(elf).read_bytes()
    heads = [struct.unpack_from('<8I', data, 0x34 + 32 * i) for i in range(struct.unpack_from('<H', data, 0x2c)[0])]
    seg = next(p for p in heads if p[0] == 1 and p[2] <= BEGIN < p[2] + p[4])
    at, code = BEGIN - seg[2] + seg[1], {}
    for _ in range(2):
        while not (word := struct.unpack_from('<I', data, at)[0]):
            at += 4
        if word >> 24 != 0x4a:
            raise ValueError(f'no VU0 upload at {at:#x}: {word:08x}')
        pairs, to = word >> 16 & 255 or 256, (word & 0xffff) * 8
        for i in range(pairs):
            code[to + 8 * i] = struct.unpack_from('<2I', data, at + 4 + 8 * i)     # (lower, upper)
        at += 4 + 8 * pairs
    return code


def vf(n):
    return f'ctx->vu0_vf[{n}]'


def bc(n, field):
    return f'bozo::vu0::bc({vf(n)}, {field})'


ACC, Q = 'ctx->vu0_acc', 'bozo::vu0::broadcast(ctx->vu0_q_bits)'


class Half:
    """One instruction: its statement, the fields it reads and writes ((register, mask); 32 is ACC), whether it reads Q."""
    def __init__(self, text='', reads=(), writes=None, q=False, divides=None, waits=False, clips=None):
        self.text, self.reads, self.writes, self.q, self.divides, self.waits, self.clips = text, reads, writes, q, divides, waits, clips


def upper(w, i_value):
    dest, ft, fs, fd, op = w >> 21 & 15, w >> 16 & 31, w >> 11 & 31, w >> 6 & 31, w & 63
    names = ('add', 'sub', 'madd', 'msub', 'max', 'mini', 'mul')
    acc = op >= 0x3c
    q = False
    if acc:
        op = (w >> 4 & 0x7c) | (w & 3)
        fd = 32
        if op == 0x2f:
            return Half()
        if op == 0x1f:          # (clip: read by the comparison below)
            return Half(reads=((fs, 14), (ft, 1)), clips=(fs, ft))
        if op in (0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17):
            form, bits = ('itof', 'ftoi')[op >> 2 & 1], (0, 4, 12, 15)[op & 3]
            return Half(f'bozo::vu0::{form}({vf(ft)}, {vf(fs)}, {dest}, {bits});', ((fs, dest),), (ft, dest))
        if op < 0x10 or op in (0x18, 0x19, 0x1a, 0x1b):
            name, other, field = ('add', 'sub', 'madd', 'msub', '', '', 'mul')[op >> 2], bc(ft, op & 3), (ft, 8 >> (op & 3))
        elif op in (0x28, 0x29, 0x2a, 0x2c, 0x2d):
            name, other, field = {0x28: 'add', 0x29: 'madd', 0x2a: 'mul', 0x2c: 'sub', 0x2d: 'msub'}[op], vf(ft), (ft, dest)
        elif op in (0x1e, 0x22, 0x23, 0x26, 0x27):
            name, other, field = {0x1e: 'mul', 0x22: 'add', 0x23: 'madd', 0x26: 'sub', 0x27: 'msub'}[op], i_value, None
        else:
            raise ValueError(f'upper {w:08x}')
    elif op < 0x1c:
        name, other, field = names[op >> 2], bc(ft, op & 3), (ft, 8 >> (op & 3))
    elif op in (0x1c, 0x20, 0x21, 0x24, 0x25):
        name, other, field, q = {0x1c: 'mul', 0x20: 'add', 0x21: 'madd', 0x24: 'sub', 0x25: 'msub'}[op], Q, None, True
    elif op in (0x1e, 0x22, 0x23, 0x26, 0x27):
        name, other, field = {0x1e: 'mul', 0x22: 'add', 0x23: 'madd', 0x26: 'sub', 0x27: 'msub'}[op], i_value, None
    elif op in (0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2f):
        name = {0x28: 'add', 0x29: 'madd', 0x2a: 'mul', 0x2b: 'max', 0x2c: 'sub', 0x2d: 'msub', 0x2f: 'mini'}[op]
        other, field = vf(ft), (ft, dest)
    else:
        raise ValueError(f'upper {w:08x}')
    if other is None:
        raise ValueError('I read before it is set')
    sums = name in ('madd', 'msub')
    reads = [(fs, dest)] + ([field] if field else []) + ([(32, dest)] if sums else [])
    to = ACC if acc else vf(fd)
    first = '' if name in ('max', 'mini') else 'ctx, '
    text = f'bozo::vu0::{name}({first}{to}, {f"{ACC}, " if sums else ""}{vf(fs)}, {other}, {dest});'
    return Half('' if fd == 0 else text, reads, (fd, dest) if fd else None, q)


def lower(w):
    if w == 0x8000033c:
        return Half()
    if w >> 25 == 0 and w & 0xf7ff == 0:         # (lq from VU0's data at 0)
        dest, ft = w >> 21 & 15, w >> 16 & 31
        return Half(' '.join(f'{vf(ft)}.u[{k}] = {x:#x}u;' for k, x in enumerate(MEMORY)), (), (ft, dest))
    if w >> 25 != 0x40 or w & 0x3c != 0x3c:
        raise ValueError(f'lower {w:08x}')
    op, dest, ft, fs = (w >> 4 & 0x7c) | (w & 3), w >> 21 & 15, w >> 16 & 31, w >> 11 & 31
    if op in (0x30, 0x31):
        text = f'bozo::vu0::{("move", "mr32")[op & 1]}({vf(ft)}, {vf(fs)}, {dest});'
        turned = dest >> 1 | (dest & 1) << 3        # x from y, y from z, z from w, w from x
        return Half(text if ft and dest else '', ((fs, dest if op == 0x30 else turned),), (ft, dest) if ft and dest else None)
    if op == 0x3b:
        return Half(waits=True)
    if op in (0x38, 0x39, 0x3a):
        name, a, b = ('div', 'sqrt', 'rsqrt')[op & 3], w >> 21 & 3, w >> 23 & 3
        args = [] if name == 'sqrt' else [f'{vf(fs)}.u[{a}]']
        reads = ([] if name == 'sqrt' else [(fs, 8 >> a)]) + [(ft, 8 >> b)]
        return Half(f'ctx->vu0_q_bits = bozo::vu0::{name}(ctx, {", ".join([*args, f"{vf(ft)}.u[{b}]"])});', reads, divides=name)
    raise ValueError(f'lower {w:08x}')


def program(code, entry):
    """The statements of the program that begins at `entry`."""
    out, at, cycle, ready, comes, late, held, spoilt, end, i_value, to, clipped, clip = [], entry, 0, {}, None, None, False, False, None, None, None, None, None
    # (a program entered behind a constant's load is one of a run of programs that leave it in I for the next)
    back = entry - 8
    while back in code and i_value is None and back > entry - 0x20:
        if code[back][1] >> 31:
            i_value = f'bozo::vu0::broadcast({code[back][0]:#x}u)'
        back -= 8
    while True:
        low, up = code[at]
        a = upper(up & 0x01ffffff, i_value)
        if not up >> 31 and low >> 25 == 0x12:          # fcand vi01, -x -y -z: whether the last clip found that one below -w
            clip = clipped[0], {0x02: 0, 0x08: 1, 0x20: 2}[low & 0xffffff], clipped[1]
            low = 0x8000033c
        if not up >> 31 and low >> 25 == 0x29:          # ibne vi01, vi00: one of two instructions, then on together
            less, more = at + 8 + (low & 0x7ff) * 8, at + 16
            if code[at + 8] != (0x8000033c, 0x2ff) or code[more][0] >> 25 != 0x20 or more + 8 + (code[more][0] & 0x7ff) * 8 != less + 8:
                raise ValueError(f'{entry:#x}: a branch of another shape at {at:#x}')
            a, b = upper(code[less][1], None), upper(code[more][1], None)
            out += [f'if(bozo::ps2f::lt({vf(clip[0])}.u[{clip[1]}], {vf(clip[2])}.u[3] | 0x80000000u)) {a.text}', f'else {b.text}']
            for k in range(4):
                if a.writes[1] >> k & 1:
                    ready[a.writes[0], k] = cycle + 8
            cycle, at = cycle + 5, less + 8
            continue
        jumps = not up >> 31 and low >> 25 == 0x20      # (b: the next pair still runs)
        b = Half() if up >> 31 or jumps else lower(low)
        when = cycle
        for reg, mask in [r for h in (a, b) for r in h.reads]:
            if reg != 32:
                when = max([when, *(ready.get((reg, k), 0) for k in range(4) if mask >> k & 1)])
        if comes is not None and (b.waits or b.divides):
            when = max(when, comes)
        clipped = a.clips or clipped
        def hits(w, h):
            return w.writes and any(reg == w.writes[0] and mask & w.writes[1] for reg, mask in h.reads)
        if comes is not None and comes <= when:
            comes = None
        # A quotient is worked out where its instruction stands, or, if the one before is read after that, where it arrives.
        if comes is not None:
            spoilt |= bool(hits(a, late) or hits(b, late))
        elif late and held:
            out.append(late.text)
            late = None
        if a.q and comes is not None and not held:
            if spoilt:
                raise ValueError(f'{entry:#x}: {at:#x} reads the quotient before one whose terms are gone')
            out.remove(late.text)
            held = True
        if a.writes and b.writes and a.writes[0] == b.writes[0] and a.writes[1] & b.writes[1]:
            raise ValueError(f'{entry:#x}: both halves write at {at:#x}')
        first, second = (b, a) if hits(a, b) else (a, b)
        if hits(first, second):
            raise ValueError(f'{entry:#x}: the halves at {at:#x} need each other')
        if b.divides and hits(a, b):
            raise ValueError(f'{entry:#x}: the quotient at {at:#x} is of what its other half writes')
        out += [h.text for h in (first, second) if h.text]
        for h in (a, b):
            if h.writes and h.writes[0] != 32:
                for k in range(4):
                    if h.writes[1] >> k & 1:
                        ready[h.writes[0], k] = when + 4
        if b.divides:
            late, held, spoilt, comes = b, False, False, when + LATENCY[b.divides]
        if up >> 31:
            i_value = f'bozo::vu0::broadcast({low:#x}u)'
        if end:
            return out + ([late.text] if late and held else [])
        end, cycle, at, to = up >> 30 & 1, when + 1, to or at + 8, None
        if jumps:
            to = at + ((low & 0x7ff ^ 0x400) - 0x400) * 8


def write(elf, out=None):
    code = image(elf)
    text = ('// Written by tools/vp2_vu0_programs.py from the disc: not committed.\n#include "decomp/lifted.h"\n'
            'namespace vp2s::decomp {\nbool vu0Program(R5900Context *ctx,uint32_t entry){\n    switch(entry){\n')
    for entry in PROGRAMS:
        text += f'    case {entry:#x}:\n' + ''.join(f'        {x}\n' for x in program(code, entry)) + '        return true;\n'
    text += '    default: return false;\n    }\n}\n}\n'
    if out and (not out.exists() or out.read_text(encoding='utf-8') != text):
        out.write_text(text, encoding='utf-8', newline='\n')
    return text


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('elf')
    p.add_argument('-o', type=Path)
    a = p.parse_args()
    text = write(a.elf, a.o)
    if not a.o:
        print(text, end='')


if __name__ == '__main__':
    main()
