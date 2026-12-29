#!/usr/bin/env python3
"""Turns places of a cleaned routine's stack frame into C++ variables (a step of vp2_decomp_clean.py).

A place can be one if its address is never given away: it lies below every address taken of the frame. And only if every
read of it comes after a write on every way there, so that nothing left on the stack before is seen.
"""
import collections
import os
import re
import struct

ROOM = {'8': 1, '16': 2, '32': 4, '64': 8, '128': 16}
TYPE = {'I8': 'i8', 'U8': 'u8', 'I16': 'i16', 'U16': 'u16', 'I32': 'i32', 'U32': 'u32', 'I64': 'i64', 'F32': 'f32', 'Q128': 'q128'}
PLACE = re.compile(r'\b([IUFQ]\d+)\[frame(?: \+ (0x[0-9a-f]+|\d+))?\]')
TAKEN = re.compile(r'\bframe\b(?: \+ (0x[0-9a-f]+|\d+))?')
DECLARED = re.compile(r'^    const Frame locals\((0x[0-9a-f]+|\d+)\);\n    const i32 frame = locals\.at;\n', re.M)
STORE = re.compile(r'^(\s*)([IUFQ]\d+)\[frame(?: \+ (0x[0-9a-f]+|\d+))?\] = (.*);$')

HANDED = 0x40       # arguments past the eighth lie at the foot of the caller's frame
CALLS = re.compile(r'\b(?:fn_|draft_|call)\w*\(')
# A call that may do more than give a value
DOES = re.compile(r'\b(?!(?:i8|u8|i16|u16|i32|u32|i64|u64|f32|q128|raw|abs|min|max|sqrt|toFloat|toInt|bitsOf|splat|fromRegister|lowHalf|x|y|z|w|madd|msub)\b)\w+\(')


def size(kind):
    return ROOM[kind.lstrip('IUFQ')]


class Unread(Exception):
    """Text this step does not know the ways through."""


class Written:
    """Which reads may come before a write: a walk over the lines, with the bytes written so far on every way. What comes by at
    a label or a loop's beginning is met until it settles: from all that jump there."""
    def __init__(self, lines):
        self.lines = lines
        self.met = {}           # label, or a loop's line -> the bytes written on every way that jumps there
        for _ in range(100):
            before = dict(self.met)
            self.i, self.early = 0, set()
            self.block(frozenset(), None)
            if self.met == before:
                return
        raise Unread('does not settle')

    def jumps(self, to, have):
        if have is not None:
            self.met[to] = self.meet(self.met.get(to), have)

    def reads(self, text, have):
        for m in PLACE.finditer(text):
            at = int(m[2] or '0', 0)
            if have is not None and not all(b in have for b in range(at, at + size(m[1]))):
                self.early |= {b for b in range(at, at + size(m[1])) if b not in have}

    @staticmethod
    def meet(a, b):
        return b if a is None else a if b is None else a & b

    def block(self, have, outs):
        """Up to the closing brace; have is None where nothing comes by."""
        while self.i < len(self.lines):
            line = self.lines[self.i]
            text = line.strip()
            if text.startswith('}'):
                return have
            self.i += 1
            if not text:
                continue
            if text.endswith('{'):
                if text.startswith('if('):
                    self.reads(text, have)
                    ways = [self.block(have, outs)]
                    if self.lines[self.i].strip() == '}else{':
                        self.i += 1
                        ways.append(self.block(have, outs))
                    else:
                        ways.append(have)
                    if self.lines[self.i].strip() != '}':
                        raise Unread(self.lines[self.i])
                    self.i += 1
                    have = self.meet(*ways)
                elif text == 'for(;;){' or text.startswith('while('):
                    top, mine = self.i, []
                    have = self.meet(have, self.met.get(top))
                    self.reads(text, have)
                    self.loops, outer = top, getattr(self, 'loops', None)
                    self.jumps(top, self.block(have, mine))
                    self.loops = outer
                    if self.lines[self.i].strip() != '}':
                        raise Unread(self.lines[self.i])
                    self.i += 1
                    after = None if text == 'for(;;){' else have
                    for o in mine:
                        after = self.meet(after, o)
                    have = after
                else:
                    raise Unread(text)
                continue
            if text == 'break;':
                if outs is None:
                    raise Unread(text)
                outs.append(have)
                have = None
            elif text == 'continue;':
                self.jumps(self.loops, have)
                have = None
            elif m := re.fullmatch(r'goto (\w+);', text):
                self.jumps(m[1], have)
                have = None
            elif m := re.fullmatch(r'(\w+):;', text):
                have = self.meet(have, self.met.get(m[1]))
            elif re.match(r'return\b', text):
                self.reads(text, have)
                have = None
            elif re.match(r'(?:goto|switch|case|do|default)\b|\w+:$', text) or not text.endswith(';'):
                raise Unread(text)
            else:
                m = STORE.match(line)
                self.reads(m[4] if m else text, have)
                if m and have is not None:
                    at = int(m[3] or '0', 0)
                    have = have | frozenset(range(at, at + size(m[2])))
        return have


def variables(body):
    """The routine's text with what places of its frame can be variables, and how many accesses that took."""
    d = DECLARED.search(body)
    if not d or os.environ.get('VP2_CLEAN_NO_VARIABLES'):     # (to compare with the text before this step)
        return body, 0
    head, rest = body[:d.end()], body[d.end():]
    room = int(d[1], 0)
    taken = [int(m[1] or '0', 0) for m in TAKEN.finditer(PLACE.sub('', rest))]
    limit = min(taken, default=room)
    lines = rest.split('\n')
    stores = collections.Counter()
    uses = collections.defaultdict(collections.Counter)
    for line in lines:
        m = STORE.match(line)
        if m:
            stores[int(m[3] or '0', 0) & ~15] += 1
        for p in PLACE.finditer(line):
            uses[int(p[2] or '0', 0) & ~15][p[1], int(p[2] or '0', 0)] += 1
    try:
        walk = Written(lines)
    except Unread:
        return body, 0
    names = {}
    dead = set()
    told = []
    count = 0
    for chunk, used in sorted(uses.items()):
        kinds = {k for k, _ in used}
        if any(a + size(k) > limit for k, a in used):
            continue
        if stores[chunk] == sum(used.values()):
            # Nothing reads it: a copy the game's compiler left over, unless it is handed to a routine on the stack
            if chunk >= HANDED or not CALLS.search(rest):
                dead |= {(k, a) for k, a in used}
            continue
        if 'Q128' in kinds:
            if not kinds <= {'Q128', 'F32', 'I32', 'U32'} or any(b in walk.early for b in range(chunk, chunk + 16)):
                continue
            name = f'at{chunk:x}'
            told.append(f'    Four {name};\n')
            for k, a in used:
                names[k, a] = ('four', name if k == 'Q128' else f'{name}.{"xyzw"[(a - chunk) // 4]}')
            count += sum(used.values())
            continue
        places = collections.defaultdict(set)
        for k, a in used:
            places[a].add(k)
        spans = sorted((a, max(size(k) for k in ks)) for a, ks in places.items())
        for a, s in spans:
            ks = places[a]
            put = {STORE.match(l)[2] for l in lines if STORE.match(l) and int(STORE.match(l)[3] or '0', 0) == a}
            part = len({size(k) for k in ks}) > 1       # (the low part of a whole number is read, never written alone)
            if (part and ('F32' in ks or any(size(k) != s for k in put)) or any(b < a + s and a < b + t for b, t in spans if b != a)
                    or any(b in walk.early for b in range(a, a + s))):
                continue
            read = sum(1 for l in lines for p in PLACE.finditer(STORE.match(l)[4] if STORE.match(l) else l) if int(p[2] or '0', 0) == a)
            if not read:
                continue
            own = 'F32' if 'F32' in ks else max((k for k in ks if size(k) == s), key=lambda k: (used[k, a], k))
            name = f'at{a:x}'
            told.append(f'    {TYPE[own]} {name}{{}};\n')
            for k in ks:
                names[k, a] = (own, name)
                count += used[k, a]
    if not names and not dead:
        return body, 0

    def read(m):
        k, a = m[1], int(m[2] or '0', 0)
        if (k, a) not in names:
            return m[0]
        own, name = names[k, a]
        if k == own or k in ('Q128', 'F32'):
            return name
        if own in ('four', 'F32'):
            return f'bitsOf({name})' if k == 'I32' else f'u32(bitsOf({name}))'
        return f'{TYPE[k]}({name})'

    out = []
    for line in lines:
        m = STORE.match(line)
        if m and (m[2], int(m[3] or '0', 0)) in dead and not DOES.search(m[4]):
            count += 1
            continue
        if m and (m[2], int(m[3] or '0', 0)) in names:
            own, name = names[m[2], int(m[3] or '0', 0)]
            value = PLACE.sub(read, m[4])
            if own in ('four', 'F32') and m[2] in ('I32', 'U32'):
                value = f'f32::raw(u32({value}))'
            out.append(f'{m[1]}{name} = {value};')
        else:
            out.append(PLACE.sub(read, line))
    rest = '\n'.join(out)
    if not re.search(r'\bframe\b', rest):
        # (the stack under what it calls must not move)
        head = head[:d.start()] + (f'    const Frame locals({d[1]});\n' if CALLS.search(rest) or 'locals' in rest else '')
    return head + ''.join(told) + rest, count


def float_text(m):
    """A whole number stored where a float lies, as that float (left as it is where no float literal says it)."""
    bits = int(m[1], 0) & 0xffffffff
    if bits and not 0x00800000 <= bits & 0x7fffffff < 0x7f800000:
        return m[0]
    for digits in range(1, 10):
        t = f'{struct.unpack("<f", struct.pack("<I", bits))[0]:.{digits}g}'
        if abs(float(t)) < 3.4028235e38 and struct.pack('<f', float(t)) == struct.pack('<I', bits):     # (the largest one, shortened, is too large)
            return (t if '.' in t or 'e' in t else t + '.0') + 'f'
    return m[0]


def float_constants(body):
    return re.sub(r'\bf32::raw\(u32\((-?(?:0x[0-9a-f]+|\d+))\)\)', float_text, body)


def stack_vectors(body):
    """What is left of the frame, once some are variables: four floats at a time whose place is handed to other routines stay
    in the game's memory, and read as what they are: at60.x, at60.all, and at60.at for where it lies. Only the text changes."""
    d = DECLARED.search(body)
    if not d:
        return body, 0
    head, rest = body[:d.end()], body[d.end():]
    uses = collections.defaultdict(collections.Counter)
    for p in PLACE.finditer(rest):
        uses[int(p[2] or '0', 0) & ~15][p[1], int(p[2] or '0', 0)] += 1
    here = {}
    for chunk, used in sorted(uses.items()):
        kinds = {k for k, _ in used}
        if (kinds & {'F32', 'Q128'} and kinds <= {'F32', 'Q128', 'I32', 'U32'} and all(a % (16 if k == 'Q128' else 4) == 0 for k, a in used)
                and not re.search(rf'\bat{chunk:x}\b', body)):
            here[chunk] = f'at{chunk:x}'
    if not here:
        return body, 0
    count = 0

    def place(k, a):
        return f'{here[a & ~15]}.' + ('all' if k == 'Q128' else 'xyzw'[(a & 15) // 4])

    def read(m):
        nonlocal count
        k, a = m[1], int(m[2] or '0', 0)
        if a & ~15 not in here:
            return m[0]
        count += 1
        return place(k, a) if k in ('F32', 'Q128') else f'bitsOf({place(k, a)})' if k == 'I32' else f'u32(bitsOf({place(k, a)}))'

    out = []
    for line in rest.split('\n'):
        m = STORE.match(line)
        if m and int(m[3] or '0', 0) & ~15 in here:
            count += 1
            value = PLACE.sub(read, m[4])
            if m[2] in ('I32', 'U32'):
                value = f'f32::raw(u32({value}))'
            out.append(f'{m[1]}{place(m[2], int(m[3] or "0", 0))} = {value};')
        else:
            out.append(PLACE.sub(read, line))
    rest = re.sub(r'\bframe \+ (0x[0-9a-f]+|\d+)\b(?! [*/%])', lambda m: f'{here[int(m[1], 0)]}.at' if int(m[1], 0) in here else m[0], '\n'.join(out))
    told = ''.join(f'    const StackFour {name}(frame + 0x{chunk:x});\n' for chunk, name in here.items())
    if '\n    const i32 frame = locals.at;\n' in head and not re.search(r'\bframe\b', rest):
        head = head.replace('    const i32 frame = locals.at;\n', '')
        told = told.replace('(frame + ', '(locals.at + ')
    return head + told + rest, count


POINTED = re.compile(r'\b([UIFQ](?:8|16|32|64|128))\[((?:i32\()?([av]\d+)\)?)(?: \+ (0x[0-9a-f]+|\d+))?\]')
PARTS = {0: 'x', 4: 'y', 8: 'z', 12: 'w'}


def pointed_vectors(text):
    """x, y, z and w where a value points to a vector: only floats (or all of it at once) are read and written there, and
    either x, y and z are, or the whole is and a part. A colour lies alike: what says it is one (another's R, G or B on the
    line, 128 or 255 steps) is left with its numbers."""
    uses, lines = {}, {}
    for line in text.split('\n'):
        for m in POINTED.finditer(line):
            uses.setdefault(m[3], set()).add((m[1], int(m[4] or '0', 0)))
            lines.setdefault(m[3], []).append(line)
    found = set()
    for v, use in uses.items():
        at, kinds = {a for _, a in use}, {k for k, _ in use}
        if not at <= set(PARTS) or not kinds <= {'F32', 'Q128', 'I32'} or 'F32' not in kinds:
            continue
        if not ({0, 4, 8} <= at or 'Q128' in kinds and len(at) > 1):
            continue
        # (an I32 written with a float's bits, or 0, is a float)
        if any(re.search(rf'\bI32\[(?:i32\()?{v}\)?(?: \+ \w+)?\](?! = (?:0|-?0x[0-9a-f]{{8}});)', line) for line in lines[v]):
            continue
        if any(re.search(r'::\w+[RGB]\]|\b(?:128\.0f|255\.0f|1\.28e\+02f|2\.55e\+02f)', line) for line in lines[v]):
            continue
        # (what goes on past its 16 bytes is more than a vector)
        if re.search(rf'\b{v}\)? \+ (?!(?:4|8|12|0xc)\])(?:0x[0-9a-f]+|\d+)\b', text):
            continue
        found.add(v)
    if not found:
        return text
    return POINTED.sub(lambda m: m[0] if m[3] not in found or m[1] == 'Q128' else f'{m[1]}[{m[2]} + Vec4::{PARTS[int(m[4] or "0", 0)]}]', text)


# The GS's registers by number (the hardware's own names; _1 and _2: its two contexts)
GS = {0x00: 'PRIM', 0x01: 'RGBAQ', 0x02: 'ST', 0x03: 'UV', 0x04: 'XYZF2', 0x05: 'XYZ2', 0x06: 'TEX0_1', 0x07: 'TEX0_2', 0x08: 'CLAMP_1',
      0x09: 'CLAMP_2', 0x0a: 'FOG', 0x0c: 'XYZF3', 0x0d: 'XYZ3', 0x14: 'TEX1_1', 0x15: 'TEX1_2', 0x16: 'TEX2_1', 0x17: 'TEX2_2',
      0x18: 'XYOFFSET_1', 0x19: 'XYOFFSET_2', 0x1a: 'PRMODECONT', 0x1b: 'PRMODE', 0x1c: 'TEXCLUT', 0x22: 'SCANMSK', 0x34: 'MIPTBP1_1',
      0x35: 'MIPTBP1_2', 0x36: 'MIPTBP2_1', 0x37: 'MIPTBP2_2', 0x3b: 'TEXA', 0x3d: 'FOGCOL', 0x3f: 'TEXFLUSH', 0x40: 'SCISSOR_1',
      0x41: 'SCISSOR_2', 0x42: 'ALPHA_1', 0x43: 'ALPHA_2', 0x44: 'DIMX', 0x45: 'DTHE', 0x46: 'COLCLAMP', 0x47: 'TEST_1', 0x48: 'TEST_2',
      0x49: 'PABE', 0x4a: 'FBA_1', 0x4b: 'FBA_2', 0x4c: 'FRAME_1', 0x4d: 'FRAME_2', 0x4e: 'ZBUF_1', 0x4f: 'ZBUF_2', 0x50: 'BITBLTBUF',
      0x51: 'TRXPOS', 0x52: 'TRXREG', 0x53: 'TRXDIR', 0x54: 'HWREG', 0x60: 'SIGNAL', 0x61: 'FINISH', 0x62: 'LABEL'}
PUT = re.compile(r'(\s*)I64\[(\w+|i32\(\w+\))(?: \+ (0x[0-9a-f]+|\d+))?\] = (.*);$')
WHOLE = re.compile(r'i64\((0x[0-9a-f]+|\d+)(?:ull)?\)$')
EITHER = re.compile(r'.* \? i64\((0x[0-9a-f]+)(?:ull)?\) : i64\((0x[0-9a-f]+)(?:ull)?\)$')


def register_packets(text):
    """Packets that write the GS's registers: a tag says how many writes follow it (its low 15 bits; one register a loop, 14:
    address and value), then a value and its register's number, 16 bytes each. Only what follows a tag in one straight run of
    the code and has a register's number where the tag says one lies. (A tag may be one of two that count alike, and may lie
    behind the DMA's own tag, which counts it and its writes.)"""
    if 'i64(14);' not in text and '| 14;' not in text:
        return text
    lines = text.split('\n')
    puts = [PUT.match(line) for line in lines]

    def number(m):
        if w := WHOLE.match(m[4]):
            return int(w[1], 0)
        w = EITHER.match(m[4])
        two = [int(x, 0) for x in w.groups()] if w else [0, 1]
        return two[0] if (two[0] ^ two[1]) & ~(0x7ff << 47) == 0 else None    # (what they draw with may differ)

    def put(i, name, value=None):
        m = puts[i]
        lines[i] = f'{m[1]}I64[{m[2]} + {name}] = {value or m[4]};'
    for i, m in enumerate(puts):
        tag = number(m) if m else None
        if tag is None or tag >> 60 != 1 or tag >> 58 & 3 or not 0 < tag & 0x7fff < 64:
            continue
        base, start, n = m[2], int(m[3] or '0', 0), tag & 0x7fff
        found, v = {}, re.escape(re.search(r'\w+(?=\)?$)', base)[0])
        one_def = len(re.findall(rf'(?m)^\s*(?:const )?(?:\w+ )?{v} = ', text)) <= 1    # (then it holds in the blocks below too; none: an argument)
        deep = 0
        for j in range(i + 1, len(lines)):
            line = lines[j].strip()
            if line[-1:] == ':' or line[-2:] == ':;' or line.startswith('goto ') or re.match(rf'(?:const )?(?:\w+ )?{v} = ', line):
                break
            deep -= line[:1] == '}'
            if deep < 0 or line[-1:] in ('{', '}') and not one_def:
                break
            deep += line[-1:] == '{'
            if (w := puts[j]) and w[2] == base and 0 < (far := int(w[3] or '0', 0) - start) < 16 * (n + 1):
                found.setdefault(far, []).append(j)
        if 8 not in found:
            continue
        first, half = found[8][0], None
        if number(puts[first]) != 14:
            # (the word may be cleared first, and its low four bits set to 14 after)
            place = re.escape(f'{base} + {start + 8 if start + 8 < 10 else hex(start + 8)}')
            put14 = re.compile(rf'(\s*)U8\[{place}\] = \(U8\[{place}\] & ~0xf\) \| 14;$')
            half = next((j for j in range(first + 1, min(first + 4, len(lines))) if put14.match(lines[j])), None)
            if number(puts[first]) != 0 or half is None:
                continue
        regs = {far: {number(puts[j]) for j in js} for far, js in found.items() if far > 8 and far % 16 == 8}
        if not regs or any(r not in GS for rs in regs.values() for r in rs):
            continue
        at = f'{start if start < 10 else hex(start)} + ' if start else ''
        put(i, f'{at}GifTag::writes')
        put(first, f'{at}GifTag::registers')
        if half is not None:
            word = f'U8[{base} + {at}GifTag::registers]'
            lines[half] = f"{lines[half][:len(lines[half]) - len(lines[half].lstrip())]}{word} = ({word} & ~0xf) | 14;"
        for j in range(i - 1, -1, -1):
            if lines[j].strip()[-1:] in ('{', '}', ':'):
                break
            if (w := puts[j]) and w[2] == base and int(w[3] or '0', 0) == start - 16 and number(w) == 0x10000000 + n + 1:
                put(j, f'{hex(start - 16)} + DmaTag::word' if start > 16 else 'DmaTag::word')
                break
        for far, js in found.items():
            if far > 8 and far % 8 == 0:
                k = start + far // 16 * 16
                for j in js:
                    if far % 16 == 8:
                        put(j, f'{hex(k)} + GsWrite::to', f'gs::{GS[number(puts[j])]}')
                    elif far + 8 in regs:
                        put(j, f'{hex(k)} + GsWrite::value')
    return '\n'.join(lines)


# (the registers one draws with, as a tag lists them; 14: an address and a value; 15: nothing)
DRAWN = {**{n: name for n, name in GS.items() if n < 0x0e}, 0x0f: 'NOP'}
NIBBLE = re.compile(r'\s*U8\[(\w+|i32\(\w+\))(?: \+ (0x[0-9a-f]+|\d+))?\] = (?:(U8\[[^\[\]]*\]) & ~(0xf0|0xf)|\((U8\[[^\[\]]*\]) & ~(0xf0|0xf)\) \| (\d+|0x[0-9a-f]+));$')
PLAIN = re.compile(r'\b([IUFQ](?:8|16|32|64|128))\[(\w+|i32\(\w+\))(?: \+ (0x[0-9a-f]+|\d+))?\]')


def drawn_words(text):
    """Packets that draw: a tag lists registers (four bits each) and how many times over they follow, 8 bytes a register
    (REGLIST), or 16 (PACKED). Each word behind it is named by the register it goes to. The list may be put together four bits
    at a time from a cleared word. Like above, only within one straight run of the code."""
    if '000' not in text or '] = i64(' not in text:
        return text
    lines, walks, tags = text.split('\n'), [], collections.defaultdict(list)
    kept = {}

    def opened(e):
        """What a name stands for that is given a value once."""
        if not re.fullmatch(r'v\d+', e):
            return e
        if e not in kept:
            defs = re.findall(rf'(?m)^\s*(?:const )?(?:\w+ )?{e} = (.*);$', text)
            kept[e] = defs[0] if len(defs) == 1 else e
        return kept[e]

    def number(e):
        if w := re.fullmatch(r'i64\((-?(?:0x[0-9a-f]+|\d+))(?:ull)?\)', e):
            return int(w[1], 0) & (1 << 64) - 1
        if w := EITHER.match(f'{e}'):
            two = [int(x, 0) for x in w.groups()]
            return two[0] if (two[0] ^ two[1]) & ~(0x7ff << 47) == 0 else None
    for i in range(len(lines)):
        m = PUT.match(lines[i])
        said = opened(m[4]) if m else ''
        tag = number(said) if m else None
        # (how many times over may be worked out as it runs)
        counted = re.fullmatch(r'i64\([^;]*\) \| (i64\(0x[2-9a-f]40{10}[08]000(?:ull)?\))', said) if m and tag is None else None
        if counted:
            tag = number(counted[1])
        if tag is None or tag >> 48 == 0:
            continue
        a_time, way, times = tag >> 60 or 16, tag >> 58 & 3, tag & 0x7fff
        if counted and not times:
            times = 300
        if way > 1 or not 0 < times <= 300:
            continue
        base, start = m[2], int(m[3] or '0', 0)
        regs, puts = None, {i: ''}
        for j in range(i + 1, min(i + 24, len(lines))):
            if (q := PUT.match(lines[j])) and q[2] == base and int(q[3] or '0', 0) == start + 8:
                regs = number(opened(q[4]))
                if regs is None:
                    break
                puts[j] = ''
            elif regs is not None and (q := NIBBLE.match(lines[j])) and q[1] == base and 8 <= (at := int(q[2] or '0', 0) - start) < 16:
                regs = regs & ~(int(q[4] or q[6], 0) << 8 * (at - 8)) | int(q[7] or '0', 0) << 8 * (at - 8)
                puts[j] = ''
        if regs is None:
            continue
        order = [regs >> 4 * k & 15 for k in range(a_time)]
        if any(r not in DRAWN for r in order):
            continue
        width = 8 if way else 16
        tags[base, start].append((order, width))
        v = re.escape(re.search(r'\w+(?=\)?$)', base)[0])
        one_def = len(re.findall(rf'(?m)^\s*(?:const )?(?:\w+ )?{v} = ', text)) <= 1
        deep = 0

        def word(a):
            if a[2] != base:
                return a[0]
            at = int(a[3] or '0', 0) - start
            if 0 <= at < 16:
                far = f'{start if start < 10 else hex(start)} + ' if start else ''
                return f"{a[1]}[{base} + {far}GifTag::{'writes' if at < 8 else 'registers'}{f' + {at % 8}' if at % 8 else ''}]"
            if 16 <= at < 16 + times * a_time * width and (at - 16) % width == 0:
                return f'{a[1]}[{base} + {hex(start + at)} + drawn::{DRAWN[order[(at - 16) // width % a_time]]}]'
            return a[0]
        for j in range(i, len(lines)):
            line = lines[j].strip()
            if j > i:
                if line[-1:] == ':' or line[-2:] == ':;' or line.startswith('goto ') or re.match(rf'(?:const )?(?:\w+ )?{v} = ', line):
                    break
                deep -= line[:1] == '}'
                if deep < 0 or line[-1:] in ('{', '}') and not one_def:
                    break
                deep += line[-1:] == '{'
            if j > i and (q := re.fullmatch(r'(?:const )?(?:\w+ )?(\w+) = (\w+|i32\(\w+\)) \+ (0x[0-9a-f]+|\d+);', line)) and q[2] == base and int(q[3], 0) >= start + 16:
                walks.append((q[1], f'{q[2]} + {q[3]}', int(q[3], 0) - start - 16, order, width))
            lines[j] = PLAIN.sub(word, lines[j])
    # (a pointer that starts behind the tag and only steps on by whole turns of the list)
    text = '\n'.join(lines)
    # (the same past a label, where it starts right behind a tag, and all tags there list the same)
    for (base, start), behind in tags.items():
        if all(b == behind[0] for b in behind):
            for q, at in re.findall(rf'(?m)^\s*(?:const )?(?:\w+ )?(\w+) = {re.escape(base)} \+ ({start + 16}|{hex(start + 16)});$', text):
                walks.append((q, f'{base} + {at}', 0, *behind[0]))
    for v in dict.fromkeys(w[0] for w in walks):
        starts = {w[1]: w[2:] for w in walks if w[0] == v}
        at, order, width = next(iter(starts.values()))
        defs = set(re.findall(rf'(?m)^\s*(?:const )?(?:\w+ )?{v} = (.*);$', text))
        steps = [int(q[1], 0) for d in defs if (q := re.fullmatch(rf'{v} \+ (0x[0-9a-f]+|\d+)', d))]
        turn = len(order) * width
        if len(steps) != 1 or not steps[0] or steps[0] % turn or len(defs) != 1 + len(defs & set(starts)) \
           or any(w != (at, order, width) for w in starts.values()):
            continue
        uses = [int(q or '0', 0) for q in re.findall(rf'\[(?:i32\()?{v}\)?(?: \+ (0x[0-9a-f]+|\d+))?\]', text)]
        if not uses or max(uses) >= steps[0]:
            continue

        def stepped(a):
            far = int(a[3] or '0', 0)
            if a[2] not in (v, f'i32({v})') or (at + far) % width:
                return a[0]
            return f"{a[1]}[{a[2]} + {f'{far if far < 10 else hex(far)} + ' if far else ''}drawn::{DRAWN[order[(at + far) // width % len(order)]]}]"
        text = PLAIN.sub(stepped, text)
    return text


DMA = re.compile(r'i64\(0x[1-7]000[0-9a-f]{4}\)$|\(i64\(u32\(.*\)\) << 32\) \| i64\(0x[1-7]000[0-9a-f]{4}\)$|i64\(.* \| 0x[1-7]0000000\)(?: \| \(i64\(u32\(.*\)\) << 32\))?$')
CODE = re.compile(r'(\s*)I32\[(\w+|i32\(\w+\)) \+ (0x[0-9a-f]+|\d+)\] = ((?:.* \| )?0x(?:50|51|6c|6d|11|14|15|3|61|60)[0-9a-f]{6});$')
IMAGE = re.compile(r'i64\(.*\) \| i64\(0x80000000000[08]000(?:ull)?\)$')


def chain_tags(text):
    """The DMA's own tags, by their looks (what the tag asks for in the top four bits of the low word, its size in the low 16,
    an address in the high word), and the GIF's tags in front of a picture sent as it is."""
    if '0000' not in text or 'I64[' not in text:
        return text
    lines = text.split('\n')
    puts = [PUT.match(line) for line in lines]
    for i, m in enumerate(puts):
        if not m or (at := int(m[3] or '0', 0)) % 16:
            continue
        far = f'{hex(at)} + ' if at else ''
        if DMA.fullmatch(m[4]):
            lines[i] = f'{m[1]}I64[{m[2]} + {far}DmaTag::word] = {m[4]};'
        elif IMAGE.fullmatch(m[4]):
            after = next((j for j in range(i + 1, min(i + 4, len(lines))) if (q := puts[j]) and q[2] == m[2] and int(q[3] or '0', 0) == at + 8 and q[4] == 'i64(0)'), None)
            if after:
                lines[i] = f'{m[1]}I64[{m[2]} + {far}GifTag::writes] = {m[4]};'
                lines[after] = f'{puts[after][1]}I64[{m[2]} + {far}GifTag::registers] = i64(0);'
    # (the two codes for the vector unit's unpacker a tag has room for: direct, unpack, start, base, wait)
    for i, line in enumerate(lines):
        if (m := CODE.match(line)) and (at := int(m[3], 0)) % 16 in (8, 12):
            far = f'{hex(at & ~15)} + ' if at > 15 else ''
            lines[i] = f"{m[1]}I32[{m[2]} + {far}DmaTag::{'firstCode' if at % 16 == 8 else 'secondCode'}] = {m[4]};"
    return '\n'.join(lines)


THROUGH = re.compile(r'^( *)I64\[I32\[([^\[\]]+)\]\] = (.*);$')
PUSHED = re.compile(r'^( *)putWord\((.*), i64\((0x[0-9a-f]+|\d+)(?:ull)?\)\);$')


def stepped_writes(text):
    """Words written one after the other through an address kept in memory, which steps on by 8 after each: putWord. And
    behind a tag that says so, a value and its register's number make one putWrite."""
    if 'I64[I32[' not in text:
        return text
    out, lines = [], text.split('\n')
    i = 0
    while i < len(lines):
        m = THROUGH.match(lines[i])
        if m and i + 1 < len(lines) and lines[i + 1] == f'{m[1]}I32[{m[2]}] = I32[{m[2]}] + 8;':
            out.append(f'{m[1]}putWord({m[2]}, {m[3]});')
            i += 2
        else:
            out.append(lines[i])
            i += 1
    done, i, left, at = [], 0, 0, None
    while i < len(out):
        m = PUSHED.match(out[i])
        after = PUSHED.match(out[i + 1]) if i + 1 < len(out) else None
        if not left and m and after and after[2] == m[2] and int(after[3], 0) == 14:
            tag = int(m[3], 0)
            if tag >> 60 == 1 and tag >> 58 & 3 == 0 and tag & 0x7fff:
                done += out[i:i + 2]
                left, at, i = tag & 0x7fff, m[2], i + 2
                continue
        head = f'putWord({at}, '
        if left and after and after[2] == at and out[i].strip().startswith(head) and int(after[3], 0) in GS:
            value = out[i].strip()[len(head):-2]
            done.append(f'{after[1]}putWrite({at}, gs::{GS[int(after[3], 0)]}, {value});')
            left, i = left - 1, i + 2
            continue
        if not out[i].endswith(';') or f'putWord({at},' in out[i] or out[i].strip().startswith(f'I32[{at}] = '):
            left = 0        # (another statement between two of them changes nothing)
        done.append(out[i])
        i += 1
    return '\n'.join(done)
