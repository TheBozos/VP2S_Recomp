#!/usr/bin/env python3
"""The last step of the cleaned routines: the game's records as C++ structures whose fields have a type.

    vp2_clean_records.py CLEAN OUT        CLEAN: what vp2_decomp_clean.py wrote; OUT: what is built

`I32[a0 + PartyRecord::hp]` becomes `PartyRecord(a0).hp`. A field's type is the one that most of its uses have, in all files
together; a use of another type says so (`ItemRow(v6).attack.as<f32>()`: records are copied through float registers, and flags
read several at a time), and is counted. Four floats moved at once are `Vec4(v2).whole()`, or `.speed.whole()` by the name of
the first. A record inside another is a part of it: `AttackFlight(v1 + BattleAttack::flight).speed` is
`BattleAttack(v1).flight.speed`. A constant stored as a whole number into a float field is written as the float.
The machine code stays the same: the structure holds an address, and its fields are places in the game's memory.
"""
import argparse, collections, json, pathlib, re, struct

from vp2_clean_casts import prototypes, uncast

KIND = {'I8': 'i8', 'U8': 'u8', 'I16': 'i16', 'U16': 'u16', 'I32': 'i32', 'U32': 'u32', 'I64': 'i64', 'U64': 'u64', 'F32': 'f32', 'Q128': 'q128'}
SIZE = {'I8': 1, 'U8': 1, 'I16': 2, 'U16': 2, 'I32': 4, 'U32': 4, 'I64': 8, 'U64': 8, 'F32': 4, 'Q128': 16}
ACCESS = re.compile(r'\b(' + '|'.join(KIND) + r')\[')
NAMES = re.compile(r'^namespace (\w+) \{constexpr i32 (.*);\}$', re.M)
NOT_RECORDS = {'globals', 'classes', 'gs', 'drawn'}
LAST = re.compile(r'(?s)(.*) \+ ([A-Za-z_]\w*)::(\w+)$')


def close(t, i):
    """Behind the bracket that closes the one before i."""
    deep = 1
    while deep:
        deep += (t[i] in '[(') - (t[i] in '])')
        i += 1
    return i


def field(inside):
    """(address, record, field) of `address + Record::field`, or None."""
    m = LAST.match(inside)
    if not m or m[2] in NOT_RECORDS or not whole(m[1]):
        return None
    return m[1], m[2], m[3]


def whole(t):
    """Whether something may be added to t as it stands."""
    deep = 0
    for c in t:
        deep += (c in '[(') - (c in '])')
        if deep < 0:
            return False
    return not deep and ' ? ' not in t and not re.search(r'[|&<>^]|==', re.sub(r'\[.*\]|\(.*\)', '', t))


def gather(t, uses, inner):
    for m in ACCESS.finditer(t):
        got = field(t[m.end():close(t, m.end()) - 1])
        if got:
            # a constant stored as a whole number that is a float of few digits counts as the float; a zero counts for nothing
            v = m[1] == 'I32' and re.match(r' = (-?(?:0x[0-9a-f]+|\d+));', t[close(t, m.end()):][:24])
            x = v and (int(v[1], 0) & 0xffffffff) > 0x30000000 and as_float(v[1])
            uses[got[1], got[2]]['F32' if x and len(x) < 9 else m[1]] += 0 if v and int(v[1], 0) == 0 else 1
        while got:
            outer = field(got[0])
            if outer:
                inner[outer[1], outer[2]][got[1]] += 1
            got = outer


def kind_of(v):
    """A field's type: the one most uses have. Four floats moved at once start at the first of them, which is a float."""
    single = {n: c for n, c in v.items() if n != 'Q128'} or v
    return max(sorted(single), key=lambda n: single[n])


def parts_of(uses, inner):
    """Which field is a record of its own; none may hold itself, however deep."""
    parts, holds = {}, collections.defaultdict(set)

    def reaches(a, b):
        return a == b or any(reaches(c, b) for c in holds[a])
    for k, v in sorted(inner.items(), key=lambda i: (-sum(i[1].values()), i[0])):
        record = max(sorted(v), key=lambda n: v[n])
        if v[record] >= sum(uses.get(k, {}).values()) and not reaches(record, k[0]):
            parts[k] = record
            holds[k[0]].add(record)
    return parts


def as_float(text):
    """A float whose bits a whole number has, where a short way to write it gives the same bits back."""
    v = int(text, 0) & 0xffffffff
    x = struct.unpack('<f', struct.pack('<I', v))[0]
    if v == 0x80000000 or x != x or v >> 23 & 255 in (0, 255) and v:
        return None
    for n in range(1, 10):
        s = f'{x:.{n}g}'
        if abs(float(s)) < 3.4028235e38 and struct.pack('<f', float(s)) == struct.pack('<I', v):
            return (s if re.search(r'[.e]', s) else s + '.0') + 'f'
    return None


class Writer:
    def __init__(self, offsets, kinds, parts, game):
        self.offsets, self.kinds, self.parts, self.game, self.count = offsets, kinds, parts, game, collections.Counter()

    def record(self, base, name):
        """The record at an address: a part of another one, where the address says so."""
        got = field(base)
        if got and self.parts.get(got[1:]) == name:
            self.count['of a part'] += 1
            return f'{self.record(got[0], got[1])}.{got[2]}'
        return f'{name}({self.rewrite(base)})'

    def rewrite(self, t):
        out, at = [], 0
        for m in ACCESS.finditer(t):
            if m.start() < at:
                continue
            end = close(t, m.end())
            inside = t[m.end():end - 1]
            got = field(inside)
            out.append(t[at:m.start()])
            at = end
            # one of two to choose from: their values, as two fields are of two types
            chosen = re.search(r'(?: \?| :) $', t[max(0, m.start() - 4):m.start()]) or t[end:end + 3] == ' : '
            if inside.endswith(' + classTable') and m[1] == 'I32' and whole(inside[:-13]):
                self.count['class tables'] += 1
                out.append(f'classOf({self.rewrite(inside[:-13])})')
                continue
            if (g := re.fullmatch(r'globals::(\w+)', inside)) and self.game.get(g[1]) == m[1]:
                self.count['globals'] += 1
                out.append(f'{KIND[m[1]]}(game::{g[1]})' if chosen else f'game::{g[1]}')
                continue
            e = re.fullmatch(r'(?s)(.*) \+ (0x[0-9a-f]+|\d+)', inside)
            if not got and e and (row := field(e[1])) and self.kinds.get(row[1:]) == m[1] and row[1:] not in self.parts and int(e[2], 0) % SIZE[m[1]] == 0:
                self.count['of a row'] += 1
                out.append(f'{self.record(row[0], row[1])}.{row[2]}[{int(e[2], 0) // SIZE[m[1]]}]')
                continue
            if not got or got[1:] not in self.kinds and got[1:] not in self.parts:
                out.append(f'{m[1]}[{self.rewrite(inside)}]')
                continue
            place = f'{self.record(got[0], got[1])}.{got[2]}'
            want = None if got[1:] in self.parts else self.kinds[got[1:]]
            self.count['uses'] += 1
            if want == m[1]:
                out.append(f'{KIND[want]}({place})' if chosen else place)
            elif want == 'F32' and m[1] == 'I32' and (v := re.match(r' = (-?(?:0x[0-9a-f]+|\d+));', t[end:end + 24])) and (x := as_float(v[1])):
                self.count['float constants'] += 1
                out.append(f'{place} = {x};')
                at = end + v.end()
            elif m[1] == 'Q128':
                self.count['four at once'] += 1
                out.append(f'{self.record(got[0], got[1]) if self.first(got) else place}.whole()')
            else:
                self.count['another type'] += 1
                out.append(f'{place}.as<{KIND[m[1]]}>()')
        out.append(t[at:])
        return ''.join(out)

    def first(self, got):
        return got[1] in ('Vec4', 'Matrix') and self.offsets[got[1]].get(got[2]) == 0

    def file(self, t):
        """One file of the output: the records and the globals are in records.h."""
        body = self.rewrite(NAMES.sub(lambda m: '' if m[1] in self.offsets else m[0], t))
        body = re.sub(r'\b([A-Za-z_]\w*)::([A-Za-z_]\w*)\b', lambda m: f'{m[1]}::Offset::{m[2]}' if m[1] in self.offsets else m[0], body)
        body = re.sub(r'^namespace globals \{.*\}\n', '', re.sub(r'\n{3,}', '\n\n', body), flags=re.M)
        return body.replace('#include "decomp/clean.h"\n', '#include "records.h"\n', 1)

    def header(self, places):
        """records.h: every record and global that some file names."""
        out = ['// Written by tools/vp2_clean_records.py: the game\'s records and globals, from the names of bozo/decomp/layouts.txt.',
               '// A record is an address in the game\'s memory; its fields are places from there on (the number: how many bytes on).',
               '#pragma once', '#include "decomp/clean.h"', '', 'namespace vp2s::decomp::clean {', '']
        out += [f'template<i32 o> struct {r}_at;using {r}={r}_at<0>;' for r in sorted(self.offsets)]
        for r in sorted(self.offsets):
            fields = sorted(self.offsets[r].items(), key=lambda i: (i[1], i[0]))
            out += ['', f'template<i32 o> struct {r}_at {{', '    struct Offset {static constexpr i32 ' + ','.join(f'{n}={at}' for n, at in fields) + ';};', '    union {', '        i32 self;']
            for n, at in fields:
                if (r, n) in self.parts:
                    out.append(f'        {self.parts[r, n]}_at<o+{at}> {n};')
                elif (r, n) in self.kinds:
                    out.append(f'        Link<{self.link[r, n]},o+{at}> {n};' if (r, n) in self.link else f'        Field<{KIND[self.kinds[r, n]]},o+{at}> {n};')
            out += ['    };', f'    VP2S_RECORD({r}_at)', '};']
        out += ['', 'namespace globals {'] + [f'constexpr i32 {n}=0x{at:x};' for n, at in sorted(places.items(), key=lambda i: i[1])]
        out += ['}', 'namespace game {'] + [f'constexpr GlobalLink<{self.link["game", n]},0x{places[n]:x}> {n};' if ('game', n) in self.link else f'constexpr Global<{KIND[k]},0x{places[n]:x}> {n};' for n, k in sorted(self.game.items(), key=lambda i: places[i[0]])]
        return '\n'.join(out + ['}', '', '}', ''])


FUNCTION = re.compile(r'(?ms)^((?!namespace|struct|using|template|constexpr|return)[\w ]+?) (\w+)\(([^()]*)\)\n?\{$(.*?)^\}$')
PROTOTYPE = re.compile(r'(?m)^([\w ]+?) (\w+)\(([\w, ]*)\);$')


class Variables:
    """A variable whose use is to be a record's address is declared as that record: `PartyRecord v74`, then `v74.hp`."""
    def __init__(self, records, parts):
        self.records, self.parts, self.count = records, parts, collections.Counter()
        self.use = re.compile(r'\b([A-Za-z_]\w*)\((?:(\w+)|i32\((\w+)\))\)')
        self.pointed, self.link, self.linked = collections.defaultdict(collections.Counter), {}, set()
        self.wanted = {}      # (function, its parameters' types) -> the types it asks for now, or None where two forms do not agree

    def of(self, names, body):
        """names: variable -> i32 or i64. variable -> the record it is."""
        seen, all_i32 = collections.defaultdict(collections.Counter), {}
        for m in self.use.finditer(body):
            v = m[2] or m[3]
            if v in names and m[1] in self.records:
                seen[v][m[1]] += 1
        got = {}
        for v, c in seen.items():
            (record, n), = c.most_common(1)
            if list(c.values()).count(n) > 1 and len(c) > 1:
                continue
            # 64 bits of it are asked for somewhere: it stays the number it was
            if names[v] == 'i64' and len(re.findall(rf'(?<![\w.]){v}\b', body)) != len(re.findall(rf'\bi32\({v}\)|\b{record}\({v}\)', body)):
                continue
            got[v] = record
        return got

    TAIL = re.compile(r'^(.*)\.(\w+)$', re.S)

    def type_of(self, e, got):
        """The record an expression is: a variable, `Record(...)`, or a part of one."""
        if e in got:
            return got[e]
        if (m := re.match(r'([A-Z]\w*)\(', e)) and m[1] in self.records and close(e, m.end()) == len(e):
            return m[1]
        if (m := self.TAIL.match(e)) and (r := self.type_of(m[1], got)):
            return self.parts.get((r, m[2]))
        return None

    def place_of(self, e, got):
        """Where a record's address was read from: (record, field), a global, or a function."""
        if m := re.fullmatch(r'game::(\w+)', e):
            return 'game', m[1]
        if (m := self.TAIL.match(e)) and whole(e) and (r := self.type_of(m[1], got)):
            return r, m[2]
        if (m := re.match(r'(\w+)\(', e)) and m[1] not in self.records and close(e, m.end()) == len(e):
            return 'returned', m[1]
        return None

    def links(self, got, body, local):
        for d in local.finditer(body):
            if d[4] in got and d[6] and (k := self.place_of(d[6], got)):
                self.pointed[k][got[d[4]]] += 1
        for m in re.finditer(r'\b([A-Z]\w*)\(', body):
            if m[1] in self.records:
                e = body[m.end():close(body, m.end()) - 1]
                if k := self.place_of(e, got):
                    self.pointed[k][m[1]] += 1

    def settle(self):
        """What each field, global and function is a record's address of: one record, or by far the most uses."""
        self.link = {}
        for k, v in self.pointed.items():
            (record, n), = v.most_common(1)
            if n * 4 >= sum(v.values()) * 3:
                self.link[k] = record

    def returned(self, name, types, kind):
        return self.link.get(('returned', name), kind) if kind == 'i32' else kind

    def arrows(self, t):
        """`PartyRecord(v73.record).hp` where the field says so already: `v73.record->hp`."""
        out, at = [], 0
        for m in re.finditer(r'\b([A-Z]\w*)\(', t):
            if m.start() < at or m[1] not in self.records:
                continue
            end = close(t, m.end())
            e = t[m.end():end - 1]
            k = self.place_of(e, self.now)
            if k and k[0] != 'returned' and self.link.get(k) == m[1] and k in self.linked and re.match(r'\.(?!as<|whole\()', t[end:end + 7]):
                self.count['arrows'] += 1
                out.append(t[at:m.start()] + self.arrows(e) + '->')
                at = end + 1
        return ''.join(out) + t[at:]

    def function(self, m):
        kind, name, asked, body = m.groups()
        given = [a.split() for a in asked.split(', ')] if asked else []
        names = {a[1]: a[0] for a in given if len(a) == 2 and a[0] in ('i32', 'i64')}
        local = re.compile(r'(?m)^( *)(const )?(i32|i64) (\w+)(;| = (.*);)$')
        for d in local.finditer(body):
            names[d[4]] = d[3]
        got = self.of(names, body)
        self.links(got, body, local)
        types = [got.get(a[1], a[0]) if len(a) == 2 else a[0] for a in given]
        key = name, tuple(a[0] for a in given)
        if self.wanted.setdefault(key, types) != types:
            self.wanted[key] = None
        back = self.returned(name, tuple(a[0] for a in given), kind)
        if not got:
            return f'{back} {name}({asked})\n{{{body}}}' if back != kind else m[0]

        def declared(d):
            if d[4] not in got:
                return d[0]
            self.count['locals'] += 1
            return f'{d[1]}{d[2] or ""}{got[d[4]]} {d[4]}' + (f'({d[6]});' if d[6] else ';')
        body = local.sub(declared, body)

        def used(u):
            v = u[2] or u[3]
            if got.get(v) != u[1]:
                return u[0]
            self.count['uses'] += 1
            return v
        body = self.use.sub(used, body)
        self.now = got
        body = self.arrows(body)
        any_of = '|'.join(got)
        body = re.sub(rf'(?<= \? )({any_of})(?= : )|(?<= : )({any_of})(?=[;,)])', lambda u: f'i32({u[0]})', body)
        self.count['parameters'] += sum(a[0] != t for a, t in zip(given, types))
        return f'{back} {name}(' + ', '.join(' '.join([t] + a[1:]) for a, t in zip(given, types)) + f')\n{{{body}}}'

    def prototype(self, m):
        types = self.wanted.get((m[2], tuple(m[3].split(', ')) if m[3] else ()))
        back = self.returned(m[2], None, m[1])
        return f'{back} {m[2]}({", ".join(types) if types else m[3]});' 


def put(f, text):
    if not f.exists() or f.read_text(encoding='utf-8') != text:
        f.write_text(text, encoding='utf-8', newline='\n')


def main():
    p = argparse.ArgumentParser()
    p.add_argument('clean', type=pathlib.Path)
    p.add_argument('out', type=pathlib.Path)
    a = p.parse_args()
    texts = {f.name: f.read_text(encoding='utf-8') for f in sorted(a.clean.glob('*.cpp'))}
    uses, inner = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter)
    for t in texts.values():
        gather(t, uses, inner)
    kinds = {k: kind_of(v) for k, v in uses.items() if k[1] not in ('self', 'Offset') and k[0] != k[1]}
    a.out.mkdir(exist_ok=True)
    offsets, places = {}, {}
    for t in texts.values():
        for m in re.finditer(r'^namespace (\w+) \{constexpr i32 (.*);\}$', t, re.M):
            to = places if m[1] == 'globals' else None if m[1] in NOT_RECORDS else offsets.setdefault(m[1], {})
            for n, at in (f.split('=') for f in m[2].split(',')) if to is not None else ():
                assert to.setdefault(n, int(at, 0)) == int(at, 0), (m[1], n)
    seen = collections.defaultdict(collections.Counter)
    for t in texts.values():
        for m in re.finditer(r'\b(' + '|'.join(KIND) + r')\[globals::(\w+)\]', t):
            seen[m[2]][m[1]] += 1
    shared = {n: kind_of(v) for n, v in seen.items()}
    parts = parts_of(uses, inner)
    writer = Writer(offsets, kinds, parts, shared)
    variables = Variables(offsets, parts)
    typed = {name: writer.file(t) for name, t in texts.items()}
    for t in typed.values():
        FUNCTION.sub(variables.function, t)
    variables.settle()
    variables.linked = {k for k in variables.link if k[0] == 'game' and shared.get(k[1]) in ('I32', 'U32') or kinds.get(k) in ('I32', 'U32') and k not in parts}
    writer.link = {k: variables.link[k] for k in variables.linked}
    variables.count.clear()
    bodies = {name: FUNCTION.sub(variables.function, t) for name, t in typed.items()}
    disagree = [k for k, v in variables.wanted.items() if v is None]
    assert not disagree, disagree[:5]
    headers = prototypes((pathlib.Path(__file__).parent.parent / 'bozo/decomp/clean.h').read_text(encoding='utf-8'))
    for name, body in bodies.items():
        put(a.out / name, uncast(PROTOTYPE.sub(variables.prototype, body), headers))
    put(a.out / 'records.h', writer.header(places))
    for f in a.out.glob('*.cpp'):
        if f.name not in texts:
            f.unlink()
    per = collections.defaultdict(list)
    for (record, _), v in uses.items():
        per[record].append(len([c for c in v.values() if c]) < 2)
    json.dump({f'{r}::{n}': dict(v) for (r, n), v in sorted(uses.items()) if len(v) > 1}, open(a.out / 'mixed.json', 'w'), indent=0)
    c = writer.count
    print(f'{len(per)} records, {len(uses)} fields, {len(parts)} of them records inside another; {c["uses"]} uses through a field ({c["float constants"]} float constants, '
          f'{c["four at once"]} four floats at once, {c["another type"]} with another type), {c["of a part"]} through a part; {sum(map(all, per.values()))} records whose every field has one type; '
          f'{c["of a row"]} uses in a row of values, {len(shared)} globals with a type ({c["globals"]} uses), {c["class tables"]} class tables')
    c = variables.count
    print(f'{c["locals"]} variables and {c["parameters"]} parameters are records, {c["uses"]} uses of them; '
          f'{len(writer.link)} fields and globals and {sum(k[0] == "returned" for k in variables.link)} functions give a record, {c["arrows"]} uses through one')


if __name__ == '__main__':
    main()
