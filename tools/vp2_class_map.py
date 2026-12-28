"""The game's classes, read from the lifted routines (docs/DECOMP_PLAN.md step 10): one line per class with its parent,
its size and where it is made.

A class is a method table in the main image: two zero words, the destructor, then the methods. A constructor stores the
root class (15bee0), each parent's and last its own class at the object's first word, inline or through the parent's
constructor, so the class stored just before another at the same place is its parent. A destructor (its table's first
method) stores its own class and then its parent's, or calls the parent's destructor: used for the classes no constructor
shows (abstract ones, whose constructors were inlined into their children's). The size is what `operator new` was asked for just
before the constructor.

    vp2_class_map.py --elf <main.elf> [--names bozo/decomp/classes.txt] [-o docs/DECOMP_CLASSES.md] <lifted .cpp or folder>...

Names and kinds (state, view, ui, sound, engine) come from --names, one `address kind name` a line; a kind goes down to
the class's children until one has its own.
"""
import argparse
import collections
import re
import struct
from pathlib import Path

ROOT = 0x15bee0
ARRAYS = {0x144f10: ('a2', 'a3', 't0'), 0x144ea0: ('a1', 'a2', 'a3')}  # make or destroy the objects of an array: what
                                                                        # tells their destructor, size and number
DELETE = {0x100b30, 0x100be0, 0x118230}      # what frees an object
NEW = {0x2bff10, 0x100ab0, 0x100af0, 0x10c740, 0x118520, 0x118320}

HEAD = re.compile(r'^// (\S+) \((\S+) ([0-9a-f]+)\): lifted by')
SET = re.compile(r'^(\w+) = (?:0x([0-9a-f]+)|(\d+));')
COPY = re.compile(r'^(\w+) = (\w+);')
STORE = re.compile(r'^sw\(u32\((\w+)\)(?: ([+-]) (0x[0-9a-f]+|\d+))?, u32\((\w+)\)\);')
ADD = re.compile(r'^(\w+) = sx32\(u32\((\w+)\) ([+-]) (0x[0-9a-f]+|\d+)\);')
CALL = re.compile(r'call\.(?:guest|direct)\w*\((?:0x([0-9a-f]+))?')
ASSIGN = re.compile(r'^(\w+) = ')


class Image:
    def __init__(self, path):
        d = Path(path).read_bytes()
        at, n = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
        segments = [struct.unpack_from('<8I', d, at + 32 * i) for i in range(n)]
        self.d, self.segments = d, [(v, o, f) for t, o, v, _, f, *_ in segments if t == 1 and f]

    def word(self, a):
        for v, o, f in self.segments:
            if v <= a < v + f:
                return struct.unpack_from('<I', self.d, o + a - v)[0]
        return None

    def is_class(self, a):
        if not 0x140000 <= a < 0x1d0000 or a & 3:
            return False
        return self.word(a) == 0 and self.word(a + 4) == 0 and 0x100000 <= (self.word(a + 8) or 0) < 0x600000


def routines(paths):
    files = []
    for p in map(Path, paths):
        files += sorted(p.glob('*.cpp')) if p.is_dir() else [p]
    for f in files:
        key, body = None, []
        for line in f.open(encoding='utf-8'):
            m = HEAD.match(line)
            if m:
                if key:
                    yield key, body
                key, body = (m[2], int(m[3], 16)), []
            elif key:
                body.append(line.strip())
        if key:
            yield key, body


def events(body, image, arrays=None):
    """The routine's class stores and calls: ('store', object, class) and ('call', target, a0's object, a0's number).
    An object is a token and an offset in it: 'arg' for the routine's own a0, or a call's index for what it returned.
    `arrays` is given the arrays inside objects: (object, their objects' destructor, size, number)."""
    number, obj, out = {}, {'a0': ('arg', 0)}, []
    saved = {}
    for line in body:
        line = re.sub(r'^if \(!call\.native\(0x[0-9a-f]+\)\) \{ (.*) \}$', r'\1', line)
        m = STORE.match(line)
        if m and m[4] in number and image.is_class(number[m[4]]) and m[1] in obj:
            token, at = obj[m[1]]
            out.append(('store', (token, at + int((m[2] or '+') + (m[3] or '0'), 0)), number[m[4]]))
            continue
        m = CALL.search(line)
        if m:
            target = int(m[1], 16) if m[1] else None
            if arrays is not None and target in ARRAYS and obj.get('a0') and all(r in number for r in ARRAYS[target]):
                arrays.append((obj['a0'], *(number[r] for r in ARRAYS[target])))
            out.append(('call', target, obj.get('a0'), number.get('a0')))
            for r in ('v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7', 't8', 't9', 'at'):
                number.pop(r, None)
                obj.pop(r, None)
            obj['v0'] = (len(out) - 1, 0)
            continue
        m = SET.match(line)
        if m:
            number[m[1]] = int(m[2], 16) if m[2] else int(m[3])
            obj.pop(m[1], None)
            continue
        m = COPY.match(line)
        if m:
            for table in (number, obj):
                if m[2] in table:
                    table[m[1]] = table[m[2]]
                else:
                    table.pop(m[1], None)
            continue
        m = ADD.match(line)
        if m and m[2] in obj:
            obj[m[1]] = (obj[m[2]][0], obj[m[2]][1] + int(m[3] + m[4], 0))
            number.pop(m[1], None)
            continue
        m = ASSIGN.match(line)
        if m:
            number.pop(m[1], None)
            obj.pop(m[1], None)
    return out


def class_map(paths, image):
    all_events, stored, back, arrays = {}, set(), {}, {}
    for key, body in routines(paths):
        ev = events(body, image, arrays.setdefault(key, []))
        for line in body[:4]:
            if m := re.match(r'a0 = sx32\(u32\(a0\) - (0x[0-9a-f]+|\d+)\); call\.runOn\(', line):
                back.setdefault(key[1], int(m[1], 0))
        all_events[key] = ev
        stored |= {e[2] for e in ev if e[0] == 'store'}
    destructors = {image.word(c + 8) for c in stored}
    built = {}   # (module, address): the classes the routine leaves in its a0, by offset (an object has several tables
                 # when its class has several parents, and those of the objects inside it)
    module_of = collections.defaultdict(list)
    for module, address in all_events:
        module_of[address].append(module)

    def callee(module, target):
        for m in (module, 'main', 'mod001', 'mod003', 'mod028', 'mod027'):
            if (m, target) in built:
                return built[(m, target)]
        return None

    parents = collections.defaultdict(collections.Counter)
    sizes = collections.defaultdict(collections.Counter)
    makers = collections.defaultdict(set)
    left = {}           # a routine -> the tables it leaves in each object
    wholes = set()      # the tables of one object, each with its offset
    for _ in range(12):   # constructors call constructors: until nothing changes
        before = dict(built)
        parents.clear(), sizes.clear(), makers.clear(), wholes.clear()
        for key, ev in all_events.items():
            now, size, destroys = {}, {}, key[1] in destructors

            def becomes(o, c):
                if now.get(o) not in (None, c):
                    parents[c][now[o]] += 1
                now[o] = c
            for i, e in enumerate(ev):
                own = e[1] if e[0] == 'store' else e[2]
                if destroys and own and own[0] == 'arg':
                    continue   # its own object: undone() reads it
                if e[0] == 'store':
                    becomes(e[1], e[2])
                    continue
                _, target, a0, count = e
                if target in NEW and count:
                    size[i, 0] = count
                leaves = callee(key[0], target) if target and target not in destructors else None
                if leaves and a0 is not None:
                    for at, c in leaves.items():
                        becomes((a0[0], a0[1] + at), c)
                        now[i, at] = c          # a constructor returns its object
                    size[i, 0] = size.get(a0)
            objects = collections.defaultdict(dict)
            for (o, at), c in now.items():
                objects[o][at] = c
            left[key] = objects
            wholes.update(tuple(sorted(tables.items())) for tables in objects.values() if len(tables) > 1 and min(tables) >= 0)
            if mine := {at: c for (o, at), c in now.items() if o == 'arg'}:
                built[key] = mine
            for o, c in now.items():
                if o[0] != 'arg' and size.get(o):
                    sizes[c][size[o]] += 1
                    makers[c].add(key)
        if built == before:
            break
    shown = undone(all_events, stored, image)
    # An overlay's destructor that stands in no class table reads like a constructor, from the whole class back to its
    # root: what the tables' own destructors show to lie the other way round is no parent.
    above = collections.defaultdict(set)
    for c in shown:
        todo = [c]
        while todo:
            for p in shown.get(todo.pop(), ()):
                if p not in above[c]:
                    above[c].add(p)
                    todo.append(p)
    for c in list(parents):
        for p in [p for p in parents[c] if c in above.get(p, ()) and p not in above.get(c, ())]:
            del parents[c][p]
    for c, up in shown.items():
        if not parents.get(c):
            parents[c] = up
    far = {}            # a class -> where its table lies in the object that its methods are given, by what its destructor stores
    for (module, address), ev in all_events.items():
        if address in destructors:
            for e in ev:
                if e[0] == 'store' and e[1] and e[1][0] == 'arg' and image.word(e[2] + 8) == address:
                    far.setdefault(e[2], e[1][1])
    # ... or by a method that only passes the call on to the whole object's own: with the object that much earlier
    for (module, address), ev in all_events.items():
        if address not in back and len(ev) == 1 and ev[0][0] != 'store' and ev[0][2] and ev[0][2][0] == 'arg' and ev[0][2][1] < 0:
            back.setdefault(address, -ev[0][2][1])
    seen_at = collections.defaultdict(set)
    for whole in wholes:
        for at, c in whole:
            seen_at[c].add(at)
    for c in stored:
        for at in range(8, 0x100, 4):
            to = image.word(c + at)
            if c + at in stored or not to and not image.word(c + at + 4):
                break
            if back.get(to) in seen_at[c]:
                far[c] = back[to]
                break
    # The arrays inside a class's objects: of the class that the routine makes there, or whose destructor it is (which
    # puts the class's own tables back before anything else).
    of = collections.defaultdict(set)
    for c in stored:
        of[image.word(c + 8)].add(c)
    stores = collections.defaultdict(set)       # (overlays share addresses: a class of the one that makes the array, then)
    for key, ev in all_events.items():
        stores[key[0]] |= {e[2] for e in ev if e[0] == 'store'}
    rows = set()
    for key, found in arrays.items():
        for (token, at), destructor, size, count in found:
            tables = left[key].get(token, {})
            if token == 'arg' and key[1] in destructors:
                tables = {}
                for e in all_events[key]:
                    if e[0] == 'store' and e[1][0] == 'arg':
                        tables.setdefault(e[1][1], e[2])
            element = of[destructor] if len(module_of[destructor]) < 2 else of[destructor] & stores[key[0]]
            if not element:         # (an overlay's own copy of a destructor, in no class table)
                back_to = [e[2] for e in all_events.get((key[0], destructor), ()) if e[0] == 'store' and e[1] == ('arg', 0)]
                element = set(back_to[:1])
            if tables and min(tables) >= 0 and len(element) == 1 and at > 0 and size and count > 0:
                rows.add((tuple(sorted(tables.items())), at, min(element), size, count))
    return stored, parents, sizes, makers, wholes, far, rows


def undone(all_events, stored, image):
    """The parents the destructors show."""
    owner = {}   # a destructor's (module, address) by the first class it stores at its object
    for key, ev in all_events.items():
        first = next((e[2] for e in ev if e[0] == 'store' and e[1] == ('arg', 0)), None)
        if first and image.word(first + 8) == key[1]:
            owner[key] = first
    parents = collections.defaultdict(collections.Counter)
    for key in owner:
        now = {}
        for e in all_events[key]:
            c, own = None, e[1] if e[0] == 'store' else e[2]
            if not own or own[0] != 'arg':
                continue
            if e[0] == 'store':
                c = e[2]
            elif e[1]:
                c = next((owner[(m, e[1])] for m in (key[0], 'main', 'mod001', 'mod003', 'mod028', 'mod027') if (m, e[1]) in owner), None)
            if c and c != now.get(own[1], c):
                parents[now[own[1]]][c] += 1
            if c:
                now[own[1]] = c
    return parents


def read_names(path):
    names = {}
    if path:
        for line in Path(path).read_text(encoding='utf-8').splitlines():
            m = re.match(r'([0-9a-f]{6}) (state|view|ui|sound|engine) (\S.*)', line)
            if m:
                names[int(m[1], 16)] = (m[2], m[3])
            elif line and not line.startswith('#'):
                raise SystemExit(f'{path}: not a name line: {line}')
    return names


def constructors(paths, image, parents, far):
    """(module, address): the class whose objects the routine builds in its first argument's place. A routine that puts a class's
    table back and then the one of what it is built on, or that frees the object, takes it apart."""
    all_events = {key: events(body, image) for key, body in routines(paths)}
    destructors = {image.word(e[2] + 8) for ev in all_events.values() for e in ev if e[0] == 'store'}

    def above(c):
        seen = set()
        while c and c not in seen:
            seen.add(c)
            c = parents[c].most_common(1)[0][0] if parents.get(c) else None
        return seen
    built, apart = {}, {key for key, ev in all_events.items() if key[1] in destructors
                        or any(e[0] == 'call' and e[1] in DELETE and e[2] == ('arg', 0) for e in ev)}

    def callee(module, target):
        return next((built[m, target] for m in (module, 'main', 'mod001', 'mod003', 'mod028', 'mod027') if (m, target) in built), None)
    for _ in range(12):
        before = dict(built)
        for key, ev in all_events.items():
            if key in apart:
                continue
            now = {}
            for e in ev:
                if e[0] == 'store':
                    new = {e[1][1]: e[2]} if e[1][0] == 'arg' else {}
                else:
                    leaves = callee(key[0], e[1]) if e[1] and e[2] and e[2][0] == 'arg' else None
                    new = {e[2][1] + at: c for at, c in (leaves or {}).items()}
                for at, c in new.items():
                    if at in now and now[at] != c and c in above(now[at]):
                        apart.add(key)
                    now[at] = c
            if key in apart:
                built.pop(key, None)
            elif now:
                built[key] = now
        if built == before:
            break
    out = {}
    for key, now in built.items():
        own = [c for at, c in sorted(now.items()) if at == far.get(c, 0)]
        if own:
            out[key] = own[0]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--elf', required=True)
    ap.add_argument('--names')
    ap.add_argument('-o', '--output')
    ap.add_argument('--parts', help='write what tables lie in one object, a line each (tools/vp2_clean_names.py reads them)')
    ap.add_argument('--constructors', help='write which routine builds which class, a line each (tools/vp2_clean_names.py reads them)')
    ap.add_argument('lifted', nargs='+')
    a = ap.parse_args()
    image, names = Image(a.elf), read_names(a.names)
    stored, parents, sizes, makers, wholes, far, rows = class_map(a.lifted, image)
    parent = {c: (parents[c].most_common(1)[0][0] if parents.get(c) else None) for c in stored}
    children = collections.defaultdict(list)
    for c in sorted(stored):
        children[parent[c]].append(c)
    for c in names:
        if c not in stored:
            raise SystemExit(f'{a.names}: {c:x} is no class')
    lines, seen, kinds = [], set(), collections.Counter()

    def show(c, depth, kind):
        if c in seen:
            return
        seen.add(c)
        kind, name = names.get(c, (kind, ''))
        kinds[kind or 'unknown'] += 1
        size = ' size ' + '/'.join('%x' % s for s, _ in sizes[c].most_common(3)) if sizes.get(c) else ''
        lines.append(f"{'  ' * depth}{c:x}{' ' + kind if kind else ''}{' ' + name if name else ''}{size}")
        for k in children[c]:
            show(k, depth + 1, kind)
    for c in sorted(children[None]):
        show(c, 0, '')
    for c in sorted(stored - seen):   # a loop in the votes
        show(c, 0, '')
    counts = (f'{len(stored)} classes, {sum(1 for c in stored if parent[c])} with a known parent, '
              f'{sum(1 for c in stored if sizes.get(c))} with a known size, {len(names)} named; by kind: '
              + ', '.join(f'{k} {n}' for k, n in kinds.most_common()))
    if a.output:
        Path(a.output).write_text('# The game\'s classes\n\nMade by tools/vp2_class_map.py from the lifted routines; the names and kinds are in '
                                  'bozo/decomp/classes.txt.\nA child is indented under its parent; sizes in hex bytes.\n\n'
                                  + counts + '.\n\n```\n' + '\n'.join(lines) + '\n```\n', encoding='utf-8', newline='\n')
    if a.parts:
        Path(a.parts).write_text('# Written by tools/vp2_class_map.py --parts: the class tables that a constructor leaves in one object, by offset,\n'
                                 '# and how far in the object that its methods are given a class\'s own table lies, where it is not first.\n'
                                 + ''.join(' '.join(f'{at:x}={c:x}' for at, c in w) + '\n' for w in sorted(wholes))
                                 + ''.join('rows ' + ' '.join(f'{o:x}={c:x}' for o, c in w) + f' : {at:x} {c:x} {size:x} {count}\n'
                                           for w, at, c, size, count in sorted(rows))
                                 + ''.join(f'{c:x} {at:x}\n' for c, at in sorted(far.items()) if at > 0), encoding='utf-8', newline='\n')
    if a.constructors:
        Path(a.constructors).write_text(''.join(f'{m}:{at:x} {c:x}\n' for (m, at), c in sorted(constructors(a.lifted, image, parents, far).items())),
                                        encoding='utf-8', newline='\n')
    print(counts)


if __name__ == '__main__':
    main()
