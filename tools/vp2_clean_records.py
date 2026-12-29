#!/usr/bin/env python3
"""The last step of the cleaned routines: the game's records as C++ structures whose fields have a type.

    vp2_clean_records.py CLEAN OUT        CLEAN: what vp2_decomp_clean.py wrote; OUT: what is built

`I32[a0 + PartyRecord::hp]` becomes `PartyRecord(a0).hp`. A field's type is the one that most of its uses have, in all files
together; a use of another type stays as it was (`U8[a0 + PartyRecord::Offset::hp]`), and is counted: a flag that is also read
as a float says that some name is wrong. A constant stored as a whole number into a float field is written as the float.
The machine code stays the same: the structure holds an address, and its fields are places in the game's memory.
"""
import argparse, collections, json, pathlib, re, struct

KIND = {'I8': 'i8', 'U8': 'u8', 'I16': 'i16', 'U16': 'u16', 'I32': 'i32', 'U32': 'u32', 'I64': 'i64', 'U64': 'u64', 'F32': 'f32', 'Q128': 'q128'}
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
    if not m or m[2] in NOT_RECORDS:
        return None
    deep = 0
    for c in m[1]:
        deep += (c in '[(') - (c in '])')
        if deep < 0:
            return None
    if deep or ' ? ' in m[1] or re.search(r'[|&<>^]|==', re.sub(r'\[.*\]|\(.*\)', '', m[1])):
        return None
    return m[1], m[2], m[3]


def gather(t, uses):
    for m in ACCESS.finditer(t):
        got = field(t[m.end():close(t, m.end()) - 1])
        if got:
            uses[got[1], got[2]][m[1]] += 1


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
    def __init__(self, kinds):
        self.kinds, self.count = kinds, collections.Counter()

    def rewrite(self, t):
        out, at = [], 0
        for m in ACCESS.finditer(t):
            if m.start() < at:
                continue
            end = close(t, m.end())
            inside = t[m.end():end - 1]
            got = field(inside)
            out.append(t[at:m.start()])
            if got and got[1:] in self.kinds:
                base, record, name = got
                want = self.kinds[got[1:]]
                if want == m[1]:
                    self.count['typed'] += 1
                    use = f'{record}({self.rewrite(base)}).{name}'
                    # one of two to choose from: their values, as two fields are of two types
                    chosen = re.search(r'(?: \?| :) $', t[max(0, m.start() - 4):m.start()]) or t[end:end + 3] == ' : '
                    out.append(f'{KIND[want]}({use})' if chosen else use)
                    at = end
                    continue
                if want == 'F32' and m[1] == 'I32' and (v := re.match(r' = (-?(?:0x[0-9a-f]+|\d+));', t[end:end + 24])) and (x := as_float(v[1])):
                    self.count['typed'] += 1
                    self.count['float constants'] += 1
                    out.append(f'{record}({self.rewrite(base)}).{name} = {x};')
                    at = end + v.end()
                    continue
                self.count['another type'] += 1
            out.append(f'{m[1]}[{self.rewrite(inside)}]')
            at = end
        out.append(t[at:])
        return ''.join(out)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('clean', type=pathlib.Path)
    p.add_argument('out', type=pathlib.Path)
    a = p.parse_args()
    texts = {f.name: f.read_text(encoding='utf-8') for f in sorted(a.clean.glob('*.cpp'))}
    uses = collections.defaultdict(collections.Counter)
    for t in texts.values():
        gather(t, uses)
    kinds = {k: max(sorted(v), key=lambda n: v[n]) for k, v in uses.items() if k[1] not in ('self', 'Offset') and k[0] != k[1]}
    a.out.mkdir(exist_ok=True)
    writer = Writer(kinds)
    for name, t in texts.items():
        head = {m[1]: m[2] for m in NAMES.finditer(t) if m[1] not in NOT_RECORDS}
        body = writer.rewrite(NAMES.sub(lambda m: f'@@{m[1]}' if m[1] in head else m[0], t))
        body = re.sub(r'\b([A-Za-z_]\w*)::([A-Za-z_]\w*)\b', lambda m: f'{m[1]}::Offset::{m[2]}' if m[1] in head and (m[1], m[2]) != ('', '') else m[0], body)

        def told(m):
            fields = [f'Field<{KIND[kinds[m[1], n]]},{at}> {n};' for n, at in (f.split('=') for f in head[m[1]].split(',')) if (m[1], n) in kinds]
            return (f'struct {m[1]} {{struct Offset {{static constexpr i32 {head[m[1]]};}};union {{i32 self;{"".join(fields)}}};'
                    f'VP2S_FLAT explicit {m[1]}(i64 at):self(i32(at)){{}}}};')
        body = re.sub(r'^@@(\w+)$', told, body, flags=re.M)
        body = re.sub(r'((?:^struct \w+ \{struct Offset .*\n)+)', r'namespace {\n\1}\n', body, count=1, flags=re.M)
        f = a.out / name
        if not f.exists() or f.read_text(encoding='utf-8') != body:
            f.write_text(body, encoding='utf-8', newline='\n')
    for f in a.out.glob('*.cpp'):
        if f.name not in texts:
            f.unlink()
    per = collections.defaultdict(list)
    for (record, _), v in uses.items():
        per[record].append(len(v) == 1)
    json.dump({f'{r}::{n}': dict(v) for (r, n), v in sorted(uses.items()) if len(v) > 1}, open(a.out / 'mixed.json', 'w'), indent=0)
    c = writer.count
    print(f'{len(per)} records, {len(uses)} fields; {c["typed"]} uses through a typed field ({c["float constants"]} of them float constants), '
          f'{c["another type"]} with another type; {sum(map(all, per.values()))} records whose every field has one type')


if __name__ == '__main__':
    main()
