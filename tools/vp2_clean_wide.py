#!/usr/bin/env python3
"""Which integer arguments and results of the cleaned routines must stay 64 bits wide (tools/vp2_clean_wide.txt); every other is an i32.

    vp2_clean_wide.py CLEAN_NUMBERS_FOLDER method_slots.txt --images ELF_FOLDER [-o vp2_clean_wide.txt]

An EE register holds an ordinary number or an address as a word with its sign above it. An argument that every caller gives so
can be an i32, whatever the routine does with it. What is not such a word comes from few places: 64-bit loads and sums, halves
of vectors, unsigned words. From these it spreads here through the text: locals, arguments, results.

The text must be one made without the list (vp2_decomp_clean.py --numbers --all-wide): with it, what was narrowed no longer shows.

Callers that are not plain C++ are read as the original has them (`machine`): the instruction that last set an argument's
register before each direct call.

Two kinds of source. `sure` ones are 64 bits by what the text or the instructions do; they spread through calls by a class table
too, to and from each method the table's class has there (method_slots.txt: family). `perhaps` ones are what nothing is known of: a
register left over, what a handler of the port sets. They spread through plain calls, to arguments only. The result of a call by
address, and of a draft, is a word if nothing says else ("site" and "draft" lines). That is a guess where no method is known:
VP2S_DECOMP_NOT_WORDS=FILE notes, in a run, each argument given through the registers, and each such result, that is no word
(tools/vp2_check_wide.py). Lines with "seen" are such ones, by hand."""
import argparse, collections, pathlib, re, sys

HEAD = re.compile(r'^(\w+) (fn_(main|mod\d+)_([0-9a-f]+))\(([^\n]*)\)\n\{\n(.*?)^\}', re.S | re.M)
LOCAL = re.compile(r'\b(i32|i64|f32|q128|bool|u32) (\w+)\s*(?:=|;)')
NUMBER = re.compile(r'-?(0x[0-9a-fA-F]+|\d+)[uUlL]*$')
SLOT = re.compile(r'callAt\w*\(I32\[I32\[')
CALL = re.compile(r'\b(\w+)\(')
REGS = ('a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3')
WORDS = {'i32', 'bool', 'i16', 'u16', 'i8', 'u8', 'mulhu', 'callerSite', 'toInt', 'bitsOf', 'min', 'max', 'abs'}
# No argument, read in the original: a register still holds half of a vector that was copied before (BattleModelObject::rotation takes none).
NOTHING = {('given', 0x48370c, 1)}
PERHAPS = {'spare', 'leftover', 'port'}


def split(s, seps):
    out, d, b = [], 0, 0
    for i, c in enumerate(s):
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
        elif d == 0 and c in seps:
            out.append(s[b:i])
            b = i + 1
    return out + [s[b:]]


def place(x):
    return int(x, 0) if NUMBER.match(x.strip()) else 0


def closed(s, i):
    """The end of the bracket that opens at i."""
    d = 0
    for k in range(i, len(s)):
        d += (s[k] == '(') - (s[k] == ')')
        if not d:
            return k
    raise ValueError(s)


def bare(s):
    s = s.strip()
    while s.startswith('(') and closed(s, 0) == len(s) - 1:
        s = s[1:-1].strip()
    return s


def sets(w, reg):
    """What an instruction puts in a register: None: nothing; a frozenset: 'machine' where it is 64 bits wide, empty for a word;
    a list: what these registers hold."""
    op, s, t, d, f = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 63
    wide, word = frozenset({'machine'}), frozenset()
    if op == 0 and d == reg and f not in (8, 9, 12, 13, 15, 17, 19, 26, 27):
        if f in (0x24, 0x25, 0x26, 0x0a, 0x0b) or f == 0x2d and 0 in (s, t):        # bit by bit, or a move
            return [x for x in (s, t) if x]
        if f == 0x3e and w >> 6 & 31:           # (by more than 32: the sign is gone)
            return word
        return wide if f in (0x14, 0x16, 0x2c, 0x2d, 0x2e, 0x2f, 0x38, 0x3a, 0x3c, 0x3e) else word
    if op == 0x1c and d == reg or op == 0x12 and t == reg and s == 1:       # by 128 bits; from a vector register
        return wide
    if t == reg:
        if op in (0x18, 0x1a, 0x1b, 0x1e, 0x27, 0x37):
            return wide
        if op in (13, 14, 0x19):         # (daddiu: compilers load small numbers by it too)
            return [s] if s else word
        if op in (8, 9, 10, 11, 12, 15, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26) or op in (0x10, 0x11, 0x12) and s in (0, 2):
            return word
    return None


class Text:
    def __init__(self, folder, slots):
        self.fns, self.family, self.edges = {}, collections.defaultdict(set), collections.defaultdict(set)
        for f in sorted(pathlib.Path(folder).glob('*.cpp')):
            for m in HEAD.finditer(f.read_text(encoding='utf-8')):
                ps = [(*p.split(' '), None)[:2] for p in m[5].split(', ')] if m[5] else []
                self.fns[m[2]] = m[1], ps, m[6]
        self.at, self.drafts = collections.defaultdict(list), set()
        for n in self.fns:
            self.at[int(n.rsplit('_', 1)[1], 16)].append(n)
        for line in open(slots):
            p = line.split()
            if p[0] == 'family':
                self.family[int(p[1], 16)] |= set(self.at.get(int(p[2], 16), ()))

    def ints(self, n):
        return [(t, a) for t, a in self.fns[n][1] if t != 'f32']

    def of(self, fn, types, e):
        """What a value may be wide by: nodes, or sources (strings)."""
        e = bare(e)
        if m := NUMBER.match(e):
            return set() if -2**31 <= int(m[1], 0) * (-1 if e[0] == '-' else 1) < 2**31 else {'number'}
        q = split(e, '?')
        if len(q) > 1:
            r = split(e[len(q[0]) + 1:], ':')
            return self.of(fn, types, r[0]) | self.of(fn, types, ':'.join(r[1:]))
        if re.fullmatch(r'\w+', e):
            t = types.get(e)
            if t in ('i32', 'bool') or e == 'frame':
                return set()
            return {'spare'} if t is None else {'unsigned'} if t == 'u32' else {(fn, e)}
        m = CALL.match(e)
        if m and closed(e, m.end() - 1) == len(e) - 1:
            n = m[1]
            if n == 'i64':
                x = bare(e[4:-1])
                return {'unsigned'} if x.startswith(('u32(', 'U32[')) or types.get(x) == 'u32' else set()
            if n in WORDS:
                return set()
            if n in self.fns:
                return {('ret', n)} if self.fns[n][0] == 'i64' else set()
            if n.startswith('callAt'):
                return {('site', self.site(e, m.end()))}
            if n.startswith('draft_'):
                if d := re.match(r'draft_(main|mod\d+)_([0-9a-f]+)', n):
                    self.drafts.add(('draft', d[1], int(d[2], 16)))
                    return {('draft', d[1], int(d[2], 16))}
                return set()            # (the engine's own: vp2_decomp_clean.LIBRARY)
            return {'port'} if n in ('portLeft', 'portGave', 'portRun') else {'leftover'} if n in ('leftover', 'randomAfter', 'flushCache', 'fillMemory', 'copyMemory') else {n}
        if m := re.match(r'([IU]\d+)\[', e):
            if len(split(e, '+-*/%&|^<>=')) == 1:
                return {'load'} if m[1] in ('I64', 'U64') else {'unsigned'} if m[1] == 'U32' else set()
        if len(split(e, '<>=!')) > 1 and not re.search(r'<<|>>', e) or '&&' in e or '||' in e or e[0] == '!':
            return set()
        if len(p := split(e, '|^&')) > 1:
            if '&' in e and any((m := NUMBER.match(bare(x))) and 0 <= int(m[1], 0) < 2**31 for x in p):
                return set()
            return set().union(*(self.of(fn, types, x) for x in p))
        # (a sum of words is one: the text says i64( where it means 64 bits.)
        return {'sum'} if 'i64' in e or 'u32' in e or any(types.get(x) in ('i64', 'u32') for x in re.findall(r'(?<![\w(])\w+\b(?![\w(\[])', e)) else set()

    @staticmethod
    def site(e, start):
        return place(split(e[start:-1], ',')[1])

    def read(self):
        for fn, (ret, ps, body) in self.fns.items():
            types = {a: t for t, a in ps if a}
            types |= {m[2]: m[1] for m in LOCAL.finditer(body)}
            edges = self.edges
            for s in map(str.strip, body.split('\n')):
                if (m := re.match(r'(?:const )?(?:i64 )?(\w+) = (.*);$', s)) and types.get(m[1]) == 'i64':
                    for x in self.of(fn, types, m[2]):
                        edges[x].add((fn, m[1]))
                if ret == 'i64' and (m := re.match(r'.*\breturn (.*);$', s)):
                    for x in self.of(fn, types, m[1]):
                        edges[x].add(('ret', fn))
                for m in CALL.finditer(s):
                    n = m[1]
                    if n not in self.fns and not n.startswith('callAt'):
                        continue
                    end = closed(s, m.end() - 1)
                    args = split(s[m.end():end], ',') if end > m.end() else []
                    if n in self.fns:
                        for (t, a), x in zip(self.fns[n][1], args):
                            if t == 'i64' and a:
                                for y in self.of(fn, types, x):
                                    edges[y].add((n, a))
                        continue
                    site = place(args[1])
                    for r, x in zip(re.sub('_real$', '', n).split('_')[1:], args[2:]):
                        if r[0] != 'f':
                            for y in self.of(fn, types, x):
                                if ('given', site, int(r)) not in NOTHING:
                                    edges[y].add(('given', site, int(r)))
        for site, methods in self.family.items():
            for n in methods:
                if self.fns[n][0] == 'i64':
                    self.edges['ret', n].add(('site', site))
                for i, (t, a) in enumerate(self.ints(n)):
                    if t == 'i64' and a:
                        self.edges['given', site, i].add((n, a))

    def machine(self, images):
        """What the original's direct calls give, by its instructions."""
        from vp2_decomp_clean import image_words
        wanted = collections.defaultdict(list)          # address -> (routine, its module, [(register, argument)])
        for n in self.fns:
            _, module, address = n.split('_')
            if regs := [(4 + i, a) for i, (t, a) in enumerate(self.ints(n)) if a and t == 'i64']:
                wanted[int(address, 16)].append((n, module, regs))
        files = {f.stem: image_words(f) for f in sorted(pathlib.Path(images).glob('*.elf'))}
        for d in sorted(self.drafts):
            for y in self.gives(files, *d[1:]):
                self.edges[y].add(d)
        for name, image in files.items():
            for _, words in image.parts:
                for k, w in enumerate(words):
                    if w >> 26 == 3 and (there := wanted.get((w & 0x3ffffff) << 2)):
                        for n, _, regs in [x for x in there if x[1] == name] or there:
                            for reg, a in regs:
                                got = sets(words[k + 1], reg) if k + 1 < len(words) else None
                                for y in self.wide_by(words, k - 1, reg) if got is None else self.either(words, k - 1, got):
                                    if y != 'machine':          # (a result: only one that is wide for sure, as through a table)
                                        self.edges[y].add(('given', 'back from', y[1]))
                                        y = 'given', 'back from', y[1]
                                    self.edges[y].add((n, a))

    def gives(self, files, module, address):
        """Why the result of a routine that is no plain C++ is wide, or nothing: v0 at each of its ways out."""
        got = set()
        for image in dict.fromkeys(files[n] for n in (module, 'main', 'mod001', 'mod003', 'mod028', *files)):
            words, k = next(((w, (address - v) // 4) for v, w in image.parts if 0 <= address - v < 4 * len(w)), (None, 0))
            if words:
                break
        else:
            return got
        last = k
        for i in range(k, min(k + 20000, len(words) - 1)):
            w = words[i]
            op = w >> 26
            if op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 0x11 and w >> 21 & 31 == 8:
                last = max(last, i + 1 + ((w & 0xffff ^ 0x8000) - 0x8000))
            elif w == 0x03e00008:
                now = sets(words[i + 1], 2)
                got |= set(self.wide_by(words, i - 1, 2) if now is None else self.either(words, i - 1, now))
                if i >= last:
                    break
        return got

    def either(self, words, i, got, deep=0):
        return got if isinstance(got, frozenset) else {y for x in got for y in self.wide_by(words, i, x, deep + 1)}

    def wide_by(self, words, i, reg, deep=0):
        """Why a register is wide after the instruction `i`, by the text above it: 'machine', a routine's result, or nothing."""
        for i in range(i, max(-1, i - 90), -1):
            w = words[i]
            if w == 0x03e00008 or deep > 10:
                break
            if w >> 26 == 3 or w >> 26 == 0 and w & 63 == 9:       # another call: it sets v0, and leaves the saved ones as they were
                if reg == 2 and w >> 26 == 3:
                    return {('ret', n) for n in self.at.get((w & 0x3ffffff) << 2, ()) if self.fns[n][0] == 'i64'}
                if not 16 <= reg < 24 and reg != 30:
                    break
            elif (got := sets(w, reg)) is not None:
                return self.either(words, i - 1, got, deep)
        return set()

    def spread(self, sources, tables=True):
        seen, todo = set(sources), list(sources)
        while todo:
            for y in self.edges.get(todo.pop(), ()):
                if y not in seen and (tables or y[0] != 'given'):
                    seen.add(y)
                    todo.append(y)
        return seen


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('clean')
    p.add_argument('slots')
    p.add_argument('--images', help='the folder of main.elf and the modules')
    p.add_argument('-o', '--out', type=pathlib.Path)
    a = p.parse_args()
    t = Text(a.clean, a.slots)
    t.read()
    if a.images:
        t.machine(a.images)
    sources = {x for x in t.edges if isinstance(x, str)}
    wide = {(n, x) for n in t.fns for k, x in t.ints(n) if k == 'i64' and x}
    print(f'{len(t.fns)} routines, {len(wide)} wide arguments; sources: ' + ', '.join(f'{x} {len(t.edges[x])}' for x in sorted(sources)))
    sure = t.spread(sources - PERHAPS)
    both = sure | t.spread((sources & PERHAPS) | sure, False)
    back = {y for y in sure if y[0] in ('ret', 'site', 'draft')}
    print('64-bit results: ' + ', '.join(f'{sum(y[0] == k for y in back)} of {w}' for k, w in (('ret', 'routines'), ('site', 'calls by address'), ('draft', 'drafts'))))
    print(f'{len(wide & sure)} stay so for sure, {len(wide & both)} with those that nothing is known of '
          f'({len(wide & t.spread(sources))} if these went through tables too)')
    if a.out:
        seen = [x for x in a.out.read_text(encoding='utf-8').splitlines() if x.endswith(' seen')] if a.out.exists() else []
        lines = []
        for n, x in wide & both:
            _, module, address = n.split('_')
            i = [y for _, y in t.ints(n)].index(x)
            lines.append(f'{module} {address} {REGS[i]}' + ('' if (n, x) in sure else ' perhaps'))
        for y in back:
            if y[0] == 'ret':
                _, module, address = y[1].split('_')
                lines.append(f'{module} {address} v0')
            elif y[0] == 'draft':
                lines.append(f'draft.{y[1]} {y[2]:x} v0')
            elif y[1]:
                lines.append(f'site {y[1]:x} v0')
        a.out.write_text('# Written by tools/vp2_clean_wide.py: the arguments, and results (v0), that stay 64 bits wide. Any other is an i32.\n'
                         + '\n'.join(sorted({*lines, *seen})) + '\n', encoding='utf-8', newline='\n')


if __name__ == '__main__':
    sys.exit(main())
