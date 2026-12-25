#!/usr/bin/env python3
"""Turns places of a cleaned routine's stack frame into C++ variables (a step of vp2_decomp_clean.py).

A place can be one if its address is never given away: it lies below every address taken of the frame. And only if every
read of it comes after a write on every way there, so that nothing left on the stack before is seen.
"""
import collections
import os
import re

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
    """Which reads may come before a write: a walk over the lines, with the bytes written so far on every way."""
    def __init__(self, lines):
        self.lines = lines
        self.i = 0
        self.early = set()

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
                    self.reads(text, have)
                    mine = []
                    self.block(have, mine)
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
                have = None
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
    walk = Written(lines)
    try:
        walk.block(frozenset(), None)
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
            if (len({size(k) for k in ks}) > 1 or any(b < a + s and a < b + t for b, t in spans if b != a)
                    or any(b in walk.early for b in range(a, a + s))):
                continue
            read = sum(1 for l in lines for p in PLACE.finditer(STORE.match(l)[4] if STORE.match(l) else l) if int(p[2] or '0', 0) == a)
            if not read:
                continue
            own = 'F32' if 'F32' in ks else max(ks, key=lambda k: (used[k, a], k))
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
