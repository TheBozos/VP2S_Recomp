"""Names for the plain C++ (tools/vp2_decomp_clean.py): the game's classes (bozo/decomp/classes.txt, their tree in
docs/DECOMP_CLASSES.md), their methods from the method tables in the main image, and the fields and functions of
bozo/decomp/layouts.txt.

A name changes no code: a field is a constant of the offset it stands for, a function's name a label. The converter's
--numbers leaves them all out, to compare two outputs whatever is named.
"""
import collections
import functools
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
from vp2_clean_locals import GS

WORD = r'[A-Za-z_]\w*'


def camel(text):
    """disc reader -> DiscReader; a remark in brackets left out, (base) and (root) kept."""
    text = re.sub(r'\((base|root)\b[^)]*\)', r' \1 ', text)
    text = re.sub(r'\([^)]*\)|,.*', ' ', text).replace('+', ' at ')
    name = ''.join(w[0].upper() + w[1:] for w in re.findall(r'[A-Za-z0-9]+', text))
    return 'A' + name if name[:1].isdigit() else name


INT_ARGUMENTS = 'a0 a1 a2 a3 t0 t1 t2 t3'.split()


def whole_of(t, wholes):
    """The classes, by address, whose tables lie in one object with a class's own."""
    return {f'{u.at:x}' for whole in wholes if any(v is t for _, v in whole) for _, u in whole if u}


class Type:
    def __init__(self, name, parent=None, size=0):
        self.name, self.parent, self.size, self.fields, self.rows, self.inside = name, parent, size, {}, set(), {}
        self.slots, self.gives = {}, {}
        self.shape = None       # the addresses of the classes that it was given to
        self.parts, self.auto = {}, False       # the objects inside, found in the constructors; a type made for them
        self.at = self.under = None     # its table; the class it comes from where that is no part of its type
        self.under_it = {}      # places (and methods, as -1 - its own) that of its kinds only this one has: who uses them has one
        self.away = {}          # how far -> the type of what lies as far as that value says from the beginning of the file around
        self.casts = {}         # how far -> the part that a record of the table there is taken for (C++: its base class)

    def field(self, at):
        t = self
        while t:
            if at in t.fields:
                return t, *t.fields[at]
            t = t.parent
        u = self.under_it.get(at)
        return u and u.field(at)

    def name_in_row(self, at, step):
        """The name of one of a row of values further on than its first, for a loop that takes `step` bytes of it at a time."""
        t = self
        while t:
            for start, (name, record, count) in t.inside.items():
                if not record.name and record.size == 4 and start < at < start + 4 * count and not 4 * count % step:
                    return f'{t.name}::{name} + {at - start}'
            before = max((a for a in (*t.fields, *t.inside) if a <= at), default=None)
            if before in t.rows and before in t.fields and 0 < at - before < step <= 128:
                return f'{t.name}::{t.fields[before][0]} + {at - before}'
            if at in t.fields and before == at and (m := re.fullmatch(r'(\w+) \+ (\d+)', t.fields[at][0])) and int(m[2]) < step:
                return f'{t.name}::{t.fields[at][0]}'
            t = t.parent
        return None

    def cast(self, at):
        """The type of the part that records of the table a field points to are taken for."""
        t = self
        while t:
            if at in t.casts:
                return t.casts[at]
            t = t.parent
        return None

    def far(self, at):
        """The type of what a value there tells the distance of, from the beginning of the file that both are in."""
        t = self
        while t:
            if at in t.away:
                return t.away[at]
            t = t.parent
        return None

    def slot(self, at):
        """(type, name) of what the class table has at a place."""
        t = self
        while t:
            if at in t.slots:
                return t, t.slots[at]
            t = t.parent
        u = self.under_it.get(-1 - at)
        return u and u.slot(at)

    def held(self, at, step=0):
        """(the type that holds them, their name, the records' type, where they start) of the records inside at an offset;
        `step`: a loop goes on by so much, which must be whole ones."""
        t = self
        while t:
            for start, (name, record, count) in t.inside.items():
                if start <= at < start + count * record.size and not step % (record.size or 1 << 30):
                    return t, name, record, start
            for start, (name, record, size) in t.parts.items():
                if start <= at < start + size and not step:
                    return t, name, record, start
            if at in t.fields:  # its own word for the place, before what a class it comes from keeps there
                return None
            t = t.parent
        return None


def asked(f):
    """A question whose answer hangs on vp2_clean_types.txt: noted with its answer while a routine is cleaned (Names.trail), so
    that a later run can ask it again and know whether what it kept of the routine still holds."""
    @functools.wraps(f)
    def ask(self, *a):
        got = f(self, *a)
        if self.trail is not None:
            self.trail[f.__name__, a] = dict(got) if isinstance(got, dict) else got
        return got
    return ask


class Names:
    trail, access = None, {}

    def __init__(self, image, at, makers, root=HERE):
        """image: the main image's words; at: address -> the modules with a routine there; makers: a class -> those that make it."""
        self.at = at
        self.types, self.functions, self.methods, self.pointers = {}, {}, {}, {}
        self.roles = {}         # routines without a name of their own -> what the class tables tell of them: class, role, address
        self.objects, self.returns, self.arguments = [], {}, collections.defaultdict(dict)
        self.keys = {}          # (how far in the object, the key a value there is kept under) -> the type
        self.holders = None
        self.into = set()       # methods that build what they give back in the first argument's place: the object is the second
        self.bodies = {}        # (a file's type, how far) -> {(the maker's type, its place): {number of the kind: type of what the file has for it}}
        self.makers_of = {}     # (type, place in its table, number) -> what that method makes when asked for the number
        self.finds = {}         # (module, routine, the one it calls, where it reads the second argument) -> what it gets back
        self.fresh = {}     # (a module, routine, how many bytes) -> what the routine keeps in memory it asks for
        self.stacks = collections.defaultdict(set)      # (a module, routine) -> the records on its stack: {(where, type)}
        self.takes = {}         # (a module, routine, what it calls) -> what the routine gets from that
        self.far_places = {}    # how far -> True: where some type's value says how far into its file something lies
        self.walks = {}         # ((module, routine), step) -> (type, where in it) of the records that its loops step on by so much
        self.cases = {}         # (a module, routine) -> [(type, far in it, from where, to where, the type of what is pointed to from there)]
        self.partway = {}       # (a module, routine) -> (the type of its object, how far in that its first argument points)
        self.loads = {}         # (routine, how far) -> the type of what it reads pointers to there
        self.itself = {}        # (routine, register) -> the type that the routine itself takes the argument for
        classes = self.classes(root)
        self.tabled = {}        # a class's table that does not lie first in its object -> how far in it does
        self.told_made = {}     # a class's table -> the type of what it is stored in, for classes that the tree does not have
        self.layouts(root / 'bozo/decomp/layouts.txt', classes)
        self.inner(root / 'tools/vp2_clean_parts.txt', classes)
        self.told()
        for t in self.types.values():       # (what points to the objects of a class, given by where its table is)
            for at, (name, to) in t.fields.items():
                if to and to[0].isdigit():
                    of = classes[int(to, 16)]
                    while of and not of.name:
                        of = of.parent
                    t.fields[at] = name, of and of.name
        self.made = {**self.makes(classes), **self.told_made}
        self.reach = {}         # module -> from where to where its routines lie
        self.told_roles = {}    # routine -> (type, word) of the slot that it lies in
        self.tables(classes, image, makers)
        self.around(root / 'tools/vp2_clean_parts.txt', classes, makers)
        for module, address in self.partway:
            self.methods.pop(self.key(module, address), None)
            self.within.pop(self.key(module, address), None)
        for key in [k for k in self.methods if (k[1] if isinstance(k, tuple) else k) in self.into]:
            self.itself[key, 'a1'] = self.methods.pop(key)
        # The routines every return of which is their first argument: what they give is of that object's own class.
        self.hands_back = {(m, int(a, 16)) for m, _, a in (l.strip().partition(':') for l in open(root / 'tools/vp2_clean_hands_back.txt'))}
        self.types_path, self.held_types = root / 'tools/vp2_clean_types.txt', {}
        if self.types_path.exists():
            for line in self.types_path.read_text(encoding='utf-8').splitlines():
                m = re.fullmatch(rf'(?:(\w+) )?([0-9a-f]{{6}}) (a[0-3]|t[0-3]|v0) ({WORD})( itself)?', line)
                p = re.fullmatch(rf'(?:(\w+) )?({WORD})\+([0-9a-f]+) \*({WORD})', line)
                if p and p[2] in self.types and p[4] in self.types:
                    self.held_types[p[1], p[2], int(p[3], 16)] = p[4]
                if m and m[4] in self.types:
                    key = (m[1], int(m[2], 16)) if m[1] else int(m[2], 16)
                    self.arguments[key][m[3]] = m[4]
                    if m[5]:
                        self.itself.setdefault((key, m[3]), m[4])
        for key, (t, word) in self.told_roles.items():
            # (the object that it is given can be told closer than by the tables)
            of = self.types.get(self.arguments.get(key, {}).get('a0'))
            while of and (not of.name or of.auto):
                of = of.parent
            self.roles[key] = self.by_role(key, of if of and t.name in self.above(of.name) else t, word)
        self.twins(root / 'tools/vp2_clean_twins.txt')

    def classes(self, root):
        """address: Type, by the tree. A class without a name goes by its nearest named parent, for its fields only."""
        named, taken = {}, {}
        for line in (root / 'bozo/decomp/classes.txt').read_text(encoding='utf-8').splitlines():
            m = re.match(r'([0-9a-f]{6}) (?:state|view|ui|sound|engine) (\S.*)', line)
            if m:
                name = camel(m[2])
                if name in taken:
                    name += m[1]
                taken[name] = named[int(m[1], 16)] = name
        out, above = {}, []
        for line in (root / 'docs/DECOMP_CLASSES.md').read_text(encoding='utf-8').splitlines():
            m = re.match(r'( *)([0-9a-f]{6})(?: |$)', line)
            if not m:
                continue
            del above[len(m[1]) // 2:]
            at = int(m[2], 16)
            t = out[at] = Type(named.get(at), above[-1] if above else None)
            t.at = at
            above.append(t)
            if t.name:
                self.types[t.name] = t
        for at, name in named.items():          # (named since the tree was last written)
            if at in out and not out[at].name:
                out[at].name = name
            self.types.setdefault(name, out.setdefault(at, Type(name)))
        return out

    def makes(self, classes):
        """A class's table -> (how deep in the tree, the type its objects go by): what stores a table tells the object's class."""
        out = {}
        for at, t in classes.items():
            deep, up = 0, t.parent
            while up:
                deep, up = deep + 1, up.parent
            while t and not t.name:
                t = t.parent
            out[at] = deep, t.name if t else None, self.lies(classes[at])
        return out

    def lies(self, t):
        """How far in its object a class's table is."""
        while t:
            if t.at in self.tabled:
                return self.tabled[t.at]
            t = t.under or t.parent
        return 0

    def inner(self, path, classes):
        """Types for the classes without a name that have objects of named classes inside them."""
        wholes = [[(int(at, 16), classes.get(int(c, 16))) for at, c in re.findall(r'([0-9a-f]+)=([0-9a-f]{6})', line)]
                  for line in path.read_text(encoding='utf-8').splitlines() if line[0] not in '#r'] if path.exists() else []

        def named(t):
            while t and not t.name:
                t = t.parent
            return t

        def deep(t):
            n = 0
            while t:
                n, t = n + 1, t.under or t.parent
            return n
        found = {}
        for whole in wholes:
            own = [t for at, t in whole if t and not t.name and self.lies(t) == at]
            # (of an object's several tables the one of the most particular type tells its class: all have the root's)
            first = max((t for t in own if named(t)), key=lambda t: (deep(named(t)), -self.lies(t)), default=None)
            if not first:
                continue
            own = [t for t in own if named(t) is named(first)]
            # (the table may lie further in: the object starts that much earlier)
            places = {at - self.lies(t): named(t) for at, t in whole if t and t not in own and named(t)}
            if len(places) > len(found.get(first.at, ((), ()))[1]):
                found[first.at] = own, places
        # A class whose table lies further in, without a name: its methods are given the object that is there in every
        # object with it, as far as those are of one type.
        for whole in wholes:
            whole[:] = [(at, t) for at, t in whole if t]
        # (the tables that lie further in than their own type has them: those of a part)
        self.deeper = collections.defaultdict(set)      # -> the objects they are in
        for whole in wholes:
            around = next((t for at, t in whole if self.lies(t) == at), None)
            for at, t in whole:
                if at != self.lies(t):
                    self.deeper[t.at].add(around)
        said = set(self.tabled)
        far = {int(c, 16): int(at, 16) for c, at in re.findall(r'^([0-9a-f]{6}) ([0-9a-f]+)$', path.read_text(encoding='utf-8'), re.M)}
        hosts = collections.defaultdict(list)
        for whole in wholes:
            for at, t in whole:
                k = far.get(t.at)
                if k and t.at not in self.tabled:
                    first = [named(o) for a, o in whole if o is not t and a - (self.tabled.get(o.at) or far.get(o.at, 0)) == at - k and named(o)]
                    hosts[t.at].append(max(first, key=deep, default=None))
        for at in sorted(hosts, key=lambda c: deep(classes[c])):
            t, of = classes[at], hosts[at]
            if named(t) and named(t) not in [u for h in of if h for u in self.line(h)] or t.name or None in of or any(u.at in said for u in self.line(t)):
                continue
            same = next((u for u in self.line(of[0]) if u.name and all(u in self.line(h) for h in of)), None)
            if same and same is not named(t) and (not named(t) or named(t) in self.line(same)) and t not in self.line(same):
                self.tabled[at] = far[at]
                t.under, t.parent = t.under or t.parent, same
        below = collections.defaultdict(list)
        # (a destructor stores the tables again of those parts only that need it: where a class's table lies further in, the
        # objects made whole have the root's in front)
        front = {t.at for whole in wholes if whole and whole[0][0] == 0 for at, t in whole if self.lies(t) == at}
        for whole in wholes:        # (every object, for each class that its own is built on)
            if whole and whole[0][0] and any(t.at in front and self.lies(t) == at for at, t in whole):
                continue
            lie = {at - self.lies(t): named(t) for at, t in whole if t and named(t)}
            for up in {id(u): u for at, t in whole if t and self.lies(t) == at for u in self.line(t)}.values():
                below[up.at].append(lie)
        said_there = path.parent.parent / 'bozo/decomp/layouts.txt'
        said_there = set(re.findall(rf'{WORD}_[0-9a-f]{{6}}\b', said_there.read_text(encoding='utf-8'))) if said_there.exists() else set()
        kids, singles = collections.defaultdict(list), set()
        for c in classes.values():
            if c.parent and c.parent.name:
                kids[c.parent.name].append(c.at)

        def only(base, own):
            """Is a type (tied by `table`) that of one class only: do all the class tables of the type lie in each of its objects?"""
            at = own[0].at
            return base.shape is None and at in self.tabled and not base.auto and f'{base.name}_{at:x}' not in said_there and all(
                any(c == t.at for _, t in whole) for whole in wholes if whole and whole[0][0] == 0 and any(t.at == at for _, t in whole) for c in kids[base.name])

        def fits(base, at, t):
            """Not one of what the object itself is built on, where the object goes on with fields of its own (a table there is of the object's methods)."""
            line = list(self.line(t))
            return t not in self.line(base) or not any(at < f < at + max((max(u.fields, default=0) for u in line), default=0)
                                                       for u in self.line(base) if u not in line for f in (*u.fields, *u.inside, *u.parts))
        for own, places in sorted(found.values(), key=lambda f: deep(f[0][0])):
            # (a constructor may leave off half way: a part of a class is one in all that is built on it)
            places = {at: t for at, t in places.items() if at > 0 and all(at in lie and (t in self.line(lie[at])) for lie in below[own[0].at])}
            own = [t for t in own if not t.under or t.at in self.tabled]
            base = named(own[0]) if own else None
            new = {at: t for at, t in places.items() if not base.held(at) and base.size <= at and fits(base, at, t) and not any(at <= f < at + max(t.size, 4) for f in base.fields)} if base else {}
            if not new:
                continue
            alone = self.alone(base, own) or only(base, own)       # (a type given to this class only holds them itself)
            if alone:
                singles.add(own[0].at)
            auto = base if alone else Type(f'{base.name.split("_")[0]}_{own[0].at:x}', base)
            if not alone:
                auto.auto = True
                self.types[auto.name] = auto
            ends = sorted({*places, *base.fields, *base.inside, max(places) + 0x10000})
            for at, t in new.items():
                auto.parts[at] = f'at_{at:x}', t, min(next(e for e in ends if e > at) - at, t.size or 0x10000)
            for t in own:
                if named(t) is base and not alone:
                    t.under, t.parent = t.under or t.parent, auto

        # The arrays inside: `rows` and the tables of the object, then where it lies, whose objects, their size and number.
        lines = re.findall(r'^rows (.*) : ([0-9a-f]+) ([0-9a-f]+) ([0-9a-f]+) (\d+)$', path.read_text(encoding='utf-8'), re.M) if path.exists() else []
        given, roots = [], [u for u in self.types.values() if u.name and not u.auto]
        for tables, at, c, size, count in lines:
            whole = [(int(o, 16), classes.get(int(t, 16))) for o, t in re.findall(r'([0-9a-f]+)=([0-9a-f]+)', tables)]
            own = [t for o, t in whole if t and self.lies(t) == o]
            first = max((t for t in own if named(t)), key=lambda t: (deep(named(t)), -self.lies(t)), default=None)
            # (what other types are built on is only what a constructor had come to)
            if first and int(c, 16) in classes and not any(first in self.line(u) or first.at in self.tabled and named(first) in self.line(u.parent) for u in roots if u is not first):
                given.append((deep(first), first, int(at, 16), classes[int(c, 16)], int(size, 16), int(count)))
        for _, first, at, element, size, count in sorted(given, key=lambda g: (g[0], g[1].at, g[2])):
            record, base = named(element), named(first)
            if not record or base.held(at) and base.held(at)[1].startswith('rows_'):
                continue
            if record.size != size:
                if not record.size and (element is record and not record.auto or record.auto and record.name.endswith(f'_{element.at:x}')):    # (its own type)
                    record.size = size
                elif element is not record and record.size <= size:
                    record = Type(f'{record.name.split("_")[0]}_{element.at:x}', record, size)
                    if record.name in self.types:
                        raise SystemExit(f'two types of the name {record.name}')
                    record.auto = True
                    self.types[record.name] = record
                    element.under, element.parent = element.under or element.parent, record
                else:
                    continue
            if first is not base and not self.alone(base, [first]) and first.at not in singles and not base.name.endswith(f'_{first.at:x}') and not (base.auto and base.name.split('_')[-1] in whole_of(first, wholes)):
                auto = Type(f'{base.name.split("_")[0]}_{first.at:x}', base)
                auto.auto = True
                self.types[auto.name] = auto
                first.under, first.parent = first.under or first.parent, auto
                base = auto
            if base.held(at) and not base.held(at)[1].startswith('at_') and base.held(at)[3] == at:     # (named by the layouts)
                continue
            base.inside[at] = f'rows_{at:x}', record, count

    def alone(self, base, own):
        """Is a type (given by `shape`) that of one class only, one of these?"""
        return base.shape is not None and len(base.shape) == 1 and any(t.at in base.shape for t in own)

    def told(self):
        """The fields given for classes that have a type only once the parts inside them are found."""
        for name, more in self.more.items():
            t = self.types.get(name)
            if not t or not t.auto:
                more.wrong('no class of this name with parts found in it')
            for at, (word, to) in sorted(more.fields.items()):
                # (a part whose type has no size told ends where a field of the whole begins, past all that the type has)
                for start, (part, record, size) in t.parts.items():
                    if start < at < start + size and not record.size and all(start + k < at for u in self.line(record) for k in (*u.fields, *u.inside)):
                        t.parts[start] = part, record, at - start
                if at in t.parts and not to:
                    t.parts[at] = word, *t.parts[at][1:]
                elif at in t.inside and not to:
                    t.inside[at] = word, *t.inside[at][1:]
                elif t.held(at) or t.field(at):
                    more.wrong(f'{at:x} is in a part, or has a name')
                else:
                    t.fields[at] = word, to
            if any(t.held(at) or t.field(at) for at in more.inside):
                more.wrong('records where a part is, or a field')
            t.rows |= more.rows
            t.casts.update(more.casts)
            t.away.update(more.away)
            t.inside.update(more.inside)

    def adopt(self, classes, table):
        """A class that no constructor told the parent of, but whose table has many methods of a type's at their own slots:
        it is built on that type."""
        where, self.adopted = collections.defaultdict(list), {}
        for at, slots in table.items():
            for slot, to in slots.items():
                where[slot, to].append(classes[at])
        for at, t in classes.items():
            if t.name or t.parent or t.under or at in self.tabled:
                continue
            votes = collections.Counter()
            for slot, to in table[at].items():
                others = [o for o in where[slot, to] if any(u.name for u in self.line(o))]
                if others and not any(u.at in self.tabled for o in others for u in self.line(o)):
                    same = next((u for u in self.line(others[0]) if u.name and all(u in self.line(o) for o in others)), None)
                    for u in self.line(same):
                        if u.name:
                            votes[u] += 1
            best = max((u for u, n in votes.items() if n >= 6), key=lambda u: len(self.line(u)), default=None)
            if best:
                self.adopted[at] = best.name, votes[best]
        for at, (name, _) in self.adopted.items():
            classes[at].parent = self.types[name]

    @staticmethod
    def line(t):
        """A class and all it is built on."""
        out = []
        while t:
            out.append(t)
            t = t.under or t.parent
        return out

    def owner(self, t, slot, last):
        """The nearest named type of a class whose table has a routine in this slot. A part's table lies before the rest of
        the whole object's own: what comes after the part's slots is the whole's, not the part's."""
        first, seen = t, None
        while t and not t.name:
            if t.at in self.tabled:
                seen = t
            t = t.parent
        if not (t and t.size and seen and first.at in self.deeper and slot > last.get(seen.at, slot)):
            return t
        ways = []
        for whole in self.deeper[first.at]:
            while whole and not whole.name:
                whole = whole.parent
            ways.append(self.above(whole.name) if whole else [])
        return next((self.types[n] for n in ways[0] if all(n in w for w in ways)), None)

    def adds(self, t, slot, last):
        """The class that a method in a slot belongs to: where the tables of a tree lie at different places, the one that
        has the slot first says what object the method is given."""
        of = t
        # (what a table further in is built on, not the type whose objects have it there: that one's own table is another)
        while (up := of.under or of.at not in self.tabled and of.parent) and up.at and slot <= last.get(up.at, 0):
            of = up
        return t if self.lies(of) == self.lies(t) else of

    def layouts(self, path, classes):
        now, pointing, self.more = None, [], {}
        for number, line in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
            def wrong(what):
                raise SystemExit(f'{path}:{number}: {what}: {line}')
            text = line.split('#')[0].rstrip()
            if not text:
                continue
            if m := re.fullmatch(rf'type ({WORD})(?: size ([0-9a-f]+))?(?: on ({WORD}))?', text):
                now = self.types.setdefault(m[1], Type(m[1]))
                now.size = int(m[2], 16) if m[2] else now.size      # (more fields of a type leave its size)
                if m[3]:
                    if m[3] not in self.types or now.under or any(t.name for t in self.line(now.parent)):
                        wrong('a type of its own, or a class built on none with a name, on a type given above')
                    now.under, now.parent = now.parent, self.types[m[3]]
            elif m := re.fullmatch(rf'  +([0-9a-f]+) ({WORD})(\[(?:\d+(?=\] \*))?\])?(?: \*({WORD}|[0-9a-f]{{6}}))?', text):
                if now is None or int(m[1], 16) in now.fields or m[2] in {f[0] for f in (*now.fields.values(), *now.inside.values())}:
                    wrong('no type, or a place or name given twice')
                now.fields[int(m[1], 16)] = (m[2], m[4])
                now.rows |= {int(m[1], 16)} if m[3] else set()
                for k in range(1, int(m[3][1:-1] or 1) if m[3] else 1):     # (so many: the later ones by how far in)
                    now.fields[int(m[1], 16) + 4 * k] = f'{m[2]} + {4 * k}', m[4]
                pointing.append((m[4], wrong))
            elif m := re.fullmatch(rf'  +([0-9a-f]+) ({WORD}) ([+~])({WORD})', text):
                if now is None or int(m[1], 16) in now.fields or m[2] in {f[0] for f in (*now.fields.values(), *now.inside.values())}:
                    wrong('no type, or a place or name given twice')
                now.fields[int(m[1], 16)] = (m[2], None)
                (now.casts if m[3] == '+' else now.away)[int(m[1], 16)] = m[4]
                if m[3] == '~':
                    self.far_places[int(m[1], 16)] = True
                pointing.append((m[4], wrong))
            elif m := re.fullmatch(rf'under ({WORD}) ({WORD})((?: [0-9a-f]+)*)(?: slot((?: [0-9a-f]+)+))?', text):
                # what is only known as the first and is used at these places (or by these methods) is one of the second
                t, u = self.types.get(m[1]), self.types.get(m[2])
                if not t or not u or not all(u.field(int(a, 16)) for a in m[3].split()) or not all(u.slot(int(a, 16)) for a in (m[4] or '').split()):
                    wrong('two types given above, and places or methods that the second has a name for')
                t.under_it.update({**{int(a, 16): u for a in m[3].split()}, **{-1 - int(a, 16): u for a in (m[4] or '').split()}})
            elif m := re.fullmatch(rf'  +slot ([0-9a-f]+) ({WORD})(?: \*({WORD}))?', text):
                if now is None or int(m[1], 16) in now.slots or m[2] in {*now.slots.values(), *(f[0] for f in now.fields.values())}:
                    wrong('no type, or a place or name given twice')
                now.slots[int(m[1], 16)] = m[2]
                now.gives[int(m[1], 16)] = m[3]
                pointing.append((m[3], wrong))
            elif m := re.fullmatch(rf'  +([0-9a-f]+) ({WORD})\[(\d+)\]', text):
                if now is None or int(m[1], 16) in now.inside or m[2] in {f[0] for f in (*now.fields.values(), *now.inside.values())}:
                    wrong('no type, or a place or name given twice')
                now.inside[int(m[1], 16)] = (m[2], Type('', size=4), int(m[3]))
            elif m := re.fullmatch(rf'  +([0-9a-f]+) ({WORD})(?:\[(\d+)\])? ({WORD})', text):
                if now is None or m[4] not in self.types or not self.types[m[4]].size:
                    wrong('records inside want a type with a size, given above')
                if m[2] in {f[0] for f in (*now.fields.values(), *now.inside.values())}:
                    wrong('a name given twice')
                now.inside[int(m[1], 16)] = (m[2], self.types[m[4]], int(m[3] or 1))
            elif m := re.fullmatch(rf'shape ({WORD}) ({WORD})((?: [0-9a-f]{{6}})+)', text):
                # classes without a name of their own that share fields their parent's other classes do not have
                parent = self.types.get(m[2])
                if not parent or m[1] in self.types or any(classes[int(c, 16)].parent is not parent or classes[int(c, 16)].name for c in m[3].split()):
                    wrong('a shape wants a new name, a type given above and unnamed classes just below it')
                now = self.types[m[1]] = Type(m[1], parent)
                now.shape = {int(c, 16) for c in m[3].split()}
                if parent.shape:
                    parent.shape -= now.shape
                for c in m[3].split():
                    classes[int(c, 16)].parent = now
            elif m := re.fullmatch(rf'class ({WORD}_[0-9a-f]{{6}})', text):
                # more fields of a class that goes by its table, beside the parts found in it (or their names: a place alone)
                now = self.more.setdefault(m[1], Type(m[1]))
                now.wrong = wrong
            elif m := re.fullmatch(rf'as ({WORD})((?: [0-9a-f]{{6}})+)', text):
                # classes of overlays that are a named one again
                if m[1] not in self.types or any(classes[int(c, 16)].name for c in m[2].split()):
                    wrong('unnamed classes, to be a type given above')
                for c in m[2].split():
                    if classes[int(c, 16)] in self.line(self.types[m[1]]):
                        wrong('classes that the type is not built on itself')
                    classes[int(c, 16)].parent = self.types[m[1]]
            elif m := re.fullmatch(rf'table ([0-9a-f]{{6}}) ([0-9a-f]+) ({WORD})', text):
                # (a class with something before its table: the methods it adds are given the whole object)
                top = classes.get(int(m[1], 16))
                if not top or top.name or m[3] not in self.types:
                    wrong('an unnamed class, how far in its object its table lies, and a type given above')
                self.tabled[top.at] = int(m[2], 16)
                top.parent, top.under = self.types[m[3]], top.parent
            elif m := re.fullmatch(rf'made ([0-9a-f]+) ({WORD})((?: [0-9a-f]{{6}})+)', text):
                # (new objects of small classes: told by the table that is stored in them, this far in)
                if m[2] not in self.types:
                    wrong('no type of this name')
                for c in m[3].split():
                    self.told_made[int(c, 16)] = 99, m[2], int(m[1], 16)
            elif m := re.fullmatch(rf'method (?:(main|mod\d+):)?([0-9a-f]+) ({WORD})::({WORD})', text):
                pointing.append((m[3], wrong))
                key = self.told_key(m[1], int(m[2], 16), wrong)
                self.methods[key] = m[3]
                self.functions[key] = f'{m[3]}_{m[4]}'
            elif m := re.fullmatch(r'into((?: [0-9a-f]+)+)', text):
                self.into |= {int(a, 16) for a in m[1].split()}
            elif m := re.fullmatch(rf'makes ({WORD}) ([0-9a-f]+)((?: \d+={WORD})+)', text):
                # a method that makes an object of the kind its second argument numbers
                for n, t in re.findall(rf'(\d+)=({WORD})', m[3]):
                    pointing.append((t, wrong))
                    self.makers_of[m[1], int(m[2], 16), int(n)] = t
            elif m := re.fullmatch(rf'bodies ({WORD}) ([0-9a-f]+) ({WORD}) ([0-9a-f]+)((?: (?:\d+|\*)={WORD})+)', text):
                # what lies in a file as far as this place says, by the kind of the object that is made from it next
                to = self.bodies.setdefault((m[1], int(m[2], 16)), {}).setdefault((m[3], int(m[4], 16)), {})
                for n, t in re.findall(rf'(\d+|\*)=({WORD})', m[5]):
                    pointing.append((t, wrong))
                    to[n if n == '*' else int(n)] = t
            elif m := re.fullmatch(rf'loads ({WORD}) ([0-9a-f]+) in((?: [0-9a-f]+)+)', text):
                pointing.append((m[1], wrong))
                for a in m[3].split():
                    self.loads[int(a, 16), int(m[2], 16)] = m[1]
            elif m := re.fullmatch(rf'walks ({WORD}) ([0-9a-f]+)(?:\+([0-9a-f]+))? in((?: (?:main|mod\d+):[0-9a-f]+)+)', text):
                # (a pointer that a loop steps on by so many bytes, and that nothing else tells the type of)
                pointing.append((m[1], wrong))
                for a in m[4].split():
                    module, _, a = a.partition(':')
                    if ((module, int(a, 16)), int(m[2], 16)) in self.walks:
                        wrong('two records for one step')
                    self.walks[(module, int(a, 16)), int(m[2], 16)] = m[1], int(m[3] or '0', 16)
            elif m := re.fullmatch(rf'cases ({WORD}) at ({WORD}) ([0-9a-f]+) in (main|mod\d+):([0-9a-f]+)((?: [0-9a-f]+-[0-9a-f]+)+)', text):
                # (what a pointer leads to in some cases of a routine that asks a kind first: the cases by where their code lay)
                pointing += [(m[1], wrong), (m[2], wrong)]
                for part in m[6].split():
                    lo, hi = (int(x, 16) for x in part.split('-'))
                    self.cases.setdefault((m[4], int(m[5], 16)), []).append((m[2], int(m[3], 16), lo, hi, m[1]))
            elif m := re.fullmatch(rf'partway ({WORD}) ([0-9a-f]+) in((?: (?:main|mod\d+):[0-9a-f]+)+)', text):
                # (the methods that belong to a base that lies further in: they are given that place, and reach back from it)
                pointing.append((m[1], wrong))
                for a in m[3].split():
                    module, _, a = a.partition(':')
                    self.partway[module, int(a, 16)] = m[1], int(m[2], 16)
            elif m := re.fullmatch(rf'takes ({WORD}) from ((?:slot )?[0-9a-f]+) in((?: (?:main|mod\d+):[0-9a-f]+)+)', text):
                # (what a routine fills that it asks another for, where that one gives everybody something else; `slot`: a method of the class's)
                pointing.append((m[1], wrong))
                asked = -int(m[2][5:], 16) if m[2].startswith('slot') else int(m[2], 16)
                for a in m[3].split():
                    module, _, a = a.partition(':')
                    if (module, int(a, 16), asked) in self.takes:
                        wrong('two types for one call')
                    self.takes[module, int(a, 16), asked] = m[1]
            elif m := re.fullmatch(rf'stack ({WORD}) ([0-9a-f]+) in((?: (?:main|mod\d+):[0-9a-f]+)+)', text):
                pointing.append((m[1], wrong))
                for a in m[3].split():
                    module, _, a = a.partition(':')
                    self.stacks[module, int(a, 16)].add((int(m[2], 16), m[1]))
            elif m := re.fullmatch(rf'fresh ({WORD}) ([0-9a-f]+) in((?: (?:main|mod\d+):[0-9a-f]+)+)', text):
                pointing.append((m[1], wrong))
                for a in m[3].split():
                    module, _, a = a.partition(':')
                    self.fresh[module, int(a, 16), int(m[2], 16)] = m[1]
            elif m := re.fullmatch(rf'finds ({WORD}) ([0-9a-f]+) by ([0-9a-f]+) in((?: mod\d+:[0-9a-f]+)+)', text):
                pointing.append((m[1], wrong))
                for a in m[4].split():
                    module, _, a = a.partition(':')
                    self.finds[module, int(a, 16), int(m[2], 16), int(m[3], 16)] = m[1]
            elif m := re.fullmatch(rf'key ({WORD}) ([0-9a-f]+) ([0-9a-f]+)', text):
                pointing.append((m[1], wrong))
                self.keys[int(m[2], 16), int(m[3], 16)] = m[1]
            elif m := re.fullmatch(rf'given ({WORD}) (a[0-3]|t[0-3]|v1)((?: (?:mod\d+:)?[0-9a-f]+)+)', text):
                pointing.append((m[1], wrong))
                for a in m[3].split():
                    module, _, a = a.rpartition(':')        # (one overlay's, where several have a routine there)
                    self.itself[self.key(module, int(a, 16)) if module else int(a, 16), m[2]] = m[1]
            elif m := re.fullmatch(rf'function (?:(main|mod\d+):)?([0-9a-f]+) ({WORD})', text):
                self.functions[self.told_key(m[1], int(m[2], 16), wrong)] = m[3]
            elif m := re.fullmatch(rf'pointer ([0-9a-f]+) ({WORD}) ({WORD})', text):
                pointing.append((m[3], wrong))
                self.pointers[int(m[1], 16)] = (m[2], m[3])
            elif m := re.fullmatch(rf'global ([0-9a-f]+) ({WORD})', text):
                self.pointers[int(m[1], 16)] = (m[2], None)
            elif m := re.fullmatch(rf'object ([0-9a-f]+) ([0-9a-f]+) ({WORD}) ({WORD})', text):
                pointing.append((m[4], wrong))
                self.objects.append((int(m[1], 16), int(m[2], 16), m[3], m[4]))
                self.pointers[int(m[1], 16)] = (m[3], None)
            elif m := re.fullmatch(rf'returns ([0-9a-f]+)(?: ([0-9a-f]+))? ({WORD})', text):
                pointing.append((m[3], wrong))
                self.returns[int(m[1], 16), int(m[2], 16) if m[2] else None] = m[3]
            else:
                wrong('not a line of a layout')
        for to, wrong in pointing:
            if to and to not in self.types and not (to[0].isdigit() and int(to, 16) in classes):
                wrong('no type of this name')
        if len(set(self.functions.values())) != len(self.functions):
            raise SystemExit(f'{path}: a function name given twice')
        self.by_hand = set(self.functions)

    def told_key(self, module, address, wrong):
        """The same for a line of the layouts, which has to say which module is meant where there are several."""
        there = self.at.get(address, ())
        if there and module not in there and (module or len(there) > 1):
            wrong(f'which one of {" ".join(sorted(there))}')
        return self.key(module, address)

    def twins(self, path):
        """The other copies of a routine (tools/vp2_code_twins.py) go by its name too: the one that was given to it by hand,
        or else what the class tables tell of the copies that lie in them, for the nearest class that all of those are.
        Not those that work on objects of another kind, nor where copies have names of their own that differ."""
        for line in path.read_text(encoding='utf-8').splitlines() if path.exists() else ():
            keys = [self.key(m, int(a, 16)) for m, a in (k.split(':') for k in line.split())]
            told = {self.functions[k]: self.methods.get(k) for k in keys if k in self.by_hand}
            if not told:
                ways = set()
                for k in keys:
                    whole = re.sub(r'_[0-9a-f]{6}(?:_mod\d+)?$', '', self.functions.get(k, ''))
                    parts = whole.split('_')
                    ways |= {(t, word) for i in range(1, len(parts)) if (t := '_'.join(parts[:i])) in self.types and (word := '_'.join(parts[i:]))}
                if len({word for _, word in ways}) == 1:
                    up = [self.above(t) for t, _ in ways]
                    of = next((t for t in up[0] if all(t in u for u in up)), None)
                    if of:
                        told = {f'{of}_{next(iter(ways))[1]}': of}
            if len(told) != 1:
                continue
            (name, of), = told.items()
            for key in keys:
                own = self.arguments.get(key, {}).get('a0') or self.methods.get(key)
                if key in self.functions or key in self.roles or of and own and not self.lowest({of, own}):
                    continue
                self.roles[key] = f'{name}_{key:x}' if isinstance(key, int) else f'{name}_{key[1]:x}_{key[0]}'

    def key(self, module, address):
        """What a name is kept under: the address, or where several modules have one there, both."""
        return address if len(self.at.get(address, ())) < 2 else (module, address)

    def elsewhere(self, makers, to):
        """Whether a class made only in overlays that lie over this address themselves has a routine of theirs there, which is
        not among the drafts, and not the one that is known at that address in another overlay."""
        there = set(self.at.get(to, ()))
        return bool(makers and there) and '' not in there and not there & set(makers) and all(
            m in self.reach and self.reach[m][0] <= to <= self.reach[m][1] for m in makers)

    def tables(self, classes, image, makers):
        """The virtual methods: of the highest class whose table has the routine. In tables of unrelated classes: nobody's.
        At an address several overlays use, a table means the routine of the overlay that makes its class."""
        held, table = collections.defaultdict(list), {}
        for at in classes:
            table[at] = {}
            for k in range(2, 200):
                to = image.get(at + 4 * k, 0)
                if (at + 4 * k) in classes or not to and not image.get(at + 4 * k + 4, 0):
                    break
                if not to:          # (a method only the classes below have)
                    continue
                if not 0x100000 <= to < 0x600000 or to & 3:
                    break
                table[at][4 * k] = to
        self.adopt(classes, table)
        self.slots = table
        last = self.last = {at: max(slots, default=0) for at, slots in table.items()}
        for to, there in self.at.items():
            for m in there:
                low, high = self.reach.get(m, (to, to))
                self.reach[m] = min(low, to), max(high, to)
        for at, t in classes.items():
            for slot, to in table[at].items():
                there = self.at.get(to, ())
                if self.elsewhere(makers.get(at), to):
                    continue
                for key in [to] if len(there) < 2 else [(m, to) for m in there if m in makers.get(at, ())]:
                    held[key].append((self.adds(t, slot, last), slot))
        taken = set(self.functions.values())
        for key, places in held.items():
            tops = {}
            for t, slot in places:
                same, top = {id(p) for p, _ in places}, t
                up = t.parent
                while up:
                    if id(up) in same:
                        top = up
                    up = up.parent
                tops[id(top)] = top
            if len(tops) != 1:
                ways = []
                for top in tops.values():
                    t = self.owner(top, min(s for u, s in places if u is top), last)
                    ways.append(self.above(t.name) if t else [])
                common = [n for n in ways[0] if all(n in w for w in ways)]
                if common:
                    self.methods.setdefault(key, common[0])
                # (one routine for classes of several branches: what the slot is for, where that is the same in all of them)
                told = [self.role(u, min(s for t, s in places if t is u)) for u in tops.values()]
                if key not in self.functions and all(told) and len({word for _, word in told}) == 1:
                    ways = [self.above(u.name) for u, _ in told]
                    first = next((self.types[n] for n in ways[0] if all(n in w for w in ways) and not self.types[n].auto), None)
                    if first:
                        self.told_roles[key] = first, told[0][1]
                continue
            top = next(iter(tops.values()))
            slot = min(s for t, s in places if t is top)
            t = top
            t = self.owner(t, slot, last)
            if t:
                self.methods.setdefault(key, t.name)
            if top.name and not top.auto:
                told = top.slot(slot)
                name = f'{top.name}_' + ('destroy' if slot == 8 else told[1] if told else f'virtual{slot:x}')
                name = name if isinstance(key, int) else f'{name}_{key[0]}'
                if key not in self.functions:       # (the tables of one type can lie at several places: a slot of each)
                    self.functions[key] = name if name not in taken else f'{name}_{key if isinstance(key, int) else key[1]:x}'
                    taken.add(name)
            elif key not in self.functions:
                # A class without a name of its own: its method goes by the class it is built on, what the slot is for there
                # and the routine's address.
                if told := self.role(top, slot):
                    self.told_roles[key] = told
        # The routines that build a class's objects (tools/vp2_class_map.py --constructors).
        for line in open(HERE / 'tools/vp2_clean_constructors.txt'):
            routine, at = line.split()
            module, address = routine.split(':')
            key, t = self.key(module, int(address, 16)), classes.get(int(at, 16))
            if key in self.functions or key in self.roles or key in self.told_roles or not t or int(address, 16) not in self.at:
                continue
            up = t
            while up and (not up.name or up.auto):
                up = up.parent
            if up:
                name = f'{up.name}_construct'
                plain = up is t and name not in taken and isinstance(key, int)
                self.roles[key] = name if plain else self.by_role(key, up, 'construct')
                taken.add(name)

    def role(self, t, slot):
        """(type, word) of what a slot of a class's table is for, by the nearest type that has a word for it."""
        up = t
        while up and (not up.name or up.auto):
            up = up.parent
        told = up and self.lies(up) == self.lies(t) and (up.slot(slot) or slot == 8 and (up, 'destroy'))
        # (a page's classes are known by the second half of its table: the slots there from 14 on belong to the whole page)
        if up and not told and slot >= 0x14 and self.lies(t) == 0xb0 and 'ElementPage' in self.above(up.name):
            told = up.slot(slot + 0x98)
        # (a type whose own table lies further in: `table CLASS OFFSET TYPE`, where the type's field `table` is)
        while t and not told:
            far, up = self.tabled.get(t.at), t.parent
            if far and up and up.name and not up.auto and (f := up.field(far)) and f[1] == 'table':
                told = up.slot(slot)
            t = t.under or t.parent
        return (up, told[1]) if told and not told[1].startswith('virtual') else None

    @staticmethod
    def by_role(key, t, role):
        return f'{t.name}_{role}_{key:x}' if isinstance(key, int) else f'{t.name}_{role}_{key[1]:x}_{key[0]}'

    def around(self, path, classes, makers):
        """The methods that only objects inside others are given: routine -> (the type around it, where in that the object is).
        A class with several bases has a table for each, and the methods of a later one are given that base."""
        self.within, hosts = {}, collections.defaultdict(set)
        lines = path.read_text(encoding='utf-8').splitlines() if path.exists() else []
        for line in lines:
            whole = [(int(at, 16), classes.get(int(c, 16))) for at, c in re.findall(r'([0-9a-f]+)=([0-9a-f]{6})', line)] if line[0] not in '#r' else []
            wholes = [t for at, t in whole if t and self.lies(t) == at]
            for i, t in enumerate(wholes):
                while t and not t.name:
                    t = t.parent
                wholes[i] = t
            wholes = [t for t in wholes if t]
            for at, t in whole:
                for slot, to in self.slots.get(t.at, {}).items() if t else ():
                    if self.elsewhere(makers.get(t.at), to):
                        continue
                    far = at - self.lies(self.adds(t, slot, self.last))
                    # (of the object's own types the one that has something there: a base before it does not)
                    first = next((u for u in wholes if (h := self.types[u.name].held(far)) and h[3] == far), wholes[0] if wholes else None)
                    there = self.at.get(to, ())
                    for key in [to] if len(there) < 2 else [(m, to) for m in there if m in makers.get(t.at, ())]:
                        hosts[key].add((first.name, far) if first and far > 0 else None)
        for key, of in hosts.items():
            if None in of or key not in self.methods or len({far for _, far in of}) != 1:
                continue
            far = next(iter(of))[1]
            ways = [self.above(t) for t, _ in of]
            host = next((t for t in ways[0] if all(t in w for w in ways)), None)
            held = host and self.types[host].held(far)
            if held and held[3] == far and held[2].name and self.lowest({held[2].name, self.methods[key]}):
                self.within[key] = held[0].name, held[1], host, far

    @asked
    def returned(self, module, target, second):
        """The type of what a routine returns; `second`: its second argument, which can decide it."""
        return (self.returns.get((target, None)) or self.returns.get((target, second[1] if second[0] == 'k' else -1))
                or self.arguments.get(self.key(module, target), {}).get('v0'))

    def makes_by(self, name, slot, second):
        """The type of what a method makes that is given the number of a kind."""
        return second[0] == 'k' and next((t for of in self.above(name) if (t := self.makers_of.get((of, slot, second[1])))), None)

    @asked
    def given(self, module, address):
        """The types of a routine's arguments: a method's object, and what its callers pass."""
        key = self.key(module, address)
        got = dict(self.arguments.get(key, {}))
        if (module or 'main', address) in self.partway:
            got.pop('a0', None)
        for reg in (*INT_ARGUMENTS, 'v1'):     # (v1: what the first half of a routine cut in two leaves there)
            if t := self.itself.get((key, reg)):
                got[reg] = self.lowest({t, got.get(reg, t)}) or t
        if key in self.methods:
            got['a0'] = self.taken(module, address, 'a0')
        return got

    @asked
    def taken(self, module, address, reg):
        """The type a routine takes an argument for, by what it is or does itself."""
        key = self.key(module, address)
        own = self.itself.get((key, reg)) if reg != 'a0' or (module or 'main', address) not in self.partway else None
        if reg != 'a0' or key not in self.methods:
            return own
        # (a type written down for a method can be closer than the one that the tables give: only one class may have it)
        # (and where the two have nothing to do with each other the table's is a guess about another base of the object)
        return own and self.lowest({own, self.methods[key]}) or own or self.methods[key]

    @asked
    def pointed(self, module, name, at):
        """The type of what a field without a name points to, by what is stored in it (infer)."""
        for t in self.above(name) if self.held_types else ():
            if got := self.held_types.get((module, t, at)) or self.held_types.get((None, t, at)):
                return got
        return None

    def holder(self, at, name):
        """The one type that has a pointer to such an object there; None when none has, or several. (Nearer an object's
        beginning too many have one.)"""
        if self.holders is None:
            self.holders = collections.defaultdict(list)
            for t in self.types.values():
                for far, (_, to) in t.fields.items():
                    if to and far >= 0x400 and far not in t.rows:
                        self.holders[far].append((t.name, to))
        found = {t for t, to in self.holders.get(at, ()) if to in self.above(name) or name in self.above(to)}
        return found.pop() if len(found) == 1 else None

    def above(self, name):
        """A type and its named parents, the nearest first."""
        t, out = self.types[name], []
        while t:
            if t.name:
                out.append(t.name)
            t = t.parent
        return out

    def lowest(self, names):
        """The type that is built on all the others; None when they are not on one line."""
        deep = max(names, key=lambda n: (len(self.above(n)), n), default=None)
        return deep if deep and all(n in self.above(deep) for n in names) else None

    def infer(self, says):
        """The arguments' types from what every caller that knows passes: one type, or the nearest parent of them all. And from
        what the routine itself does: gives the argument to a class's methods."""
        told, put = collections.defaultdict(list), collections.defaultdict(list)
        handed, fields, apart = {}, collections.defaultdict(set), []
        for x in [x for x in says if x[0] in ('<', '<*')]:
            says.remove(x)
            if x[0] == '<*':
                fields[x[1:4]].add(x[4])
            else:
                handed[x[1] if len(self.at.get(x[2], ())) > 1 else '', x[2], x[3]] = x[4]
        for module, address, reg, t in says:
            if module == '*':       # (what a routine of `address` stores in a field)
                put[address, *reg].append(t and self.above(t))
                put[None, *reg].append(t and self.above(t))
                continue
            told[module if len(self.at.get(address, ())) > 1 else '', address, reg].append(self.above(t))
        drafts = self.types_path.with_name('vp2_clean_drafts.txt')      # (... and from the callers that are drafts still)
        for m in re.finditer(rf'^(?:(\w+) )?([0-9a-f]{{6}}) (a[0-3]) ({WORD})$', drafts.read_text(encoding='utf-8') if drafts.exists() else '', re.M):
            if m[4] in self.types:
                told[m[1] or '', int(m[2], 16), m[3]].append(self.above(m[4]))
        lines = []
        for (module, address, reg), types in sorted({**{k: None for k in handed}, **told}.items()):
            key = (module, address) if module else address
            own = handed.get((module, address, reg))
            common = [t for t in types[0] if all(t in other for other in types)] if types else [own]
            if own and common and own != common[0]:
                if not self.lowest({own, common[0]}):
                    apart.append(f'{module} {address:06x} {reg} {own} / {common[0]}'.strip())
                common = [self.lowest({own, common[0]}) or common[0]]
            if common and not (reg == 'a0' and key in self.methods):
                lines.append(f"{module + ' ' if module else ''}{address:06x} {reg} {common[0]}" + ' itself' * bool(own and self.lowest({own, common[0]})))
        wide = set()
        for (module, name, at), types in sorted(put.items(), key=lambda p: (p[0][0] or '', p[0][1:])):
            common = None not in types and [t for t in types[0] if all(t in other for other in types)]
            if common and (name, at) not in wide:
                lines.append(f"{module + ' ' if module else ''}{name}+{at:x} *{common[0]}")
                if not module:
                    wide.add((name, at))
        for (module, name, at), types in sorted(fields.items()):
            if (name, at) not in wide and (module, name, at) not in put and (t := self.lowest(types)):
                lines.append(f'{module} {name}+{at:x} *{t}')
        text = ('# Written by tools/vp2_decomp_clean.py --infer: an argument\'s type, where every caller that knows passes that one.\n'
                + '\n'.join(lines) + '\n')
        same = self.types_path.exists() and self.types_path.read_text(encoding='utf-8') == text
        self.types_path.write_text(text, encoding='utf-8', newline='\n')
        return f'{len(lines)} arguments typed by their callers' + (f' ({len(handed)} say it themselves, {len(apart)} otherwise than those: {"; ".join(apart)})' if handed else '') + (', nothing new' if same else '')

    def placed(self, at):
        """The name of a place in an object that lies at a fixed address."""
        for start, size, name, t in self.objects:
            if start < at < start + size:
                f, way, far = self.types[t].field(at - start), f'globals::{name}', at - start
                t = self.types[t]
                if t.size and far >= t.size:        # (another row of a table)
                    way, far = f'{way} + {far // t.size * t.size}', far % t.size
                    f = t.field(far)
                while not f and (held := t.held(far)):      # (in one of the records inside)
                    whole, rows, t, first = held
                    far, way = far - first, f'{way} + {whole.name}::{rows}'
                    if t.size and far >= t.size:
                        way, far = f'{way} + {far // t.size * t.size}', far % t.size
                    f = t.field(far)
                return f and f'{way} + {f[0].name}::{f[1]}'
        return None

    def constants(self, text):
        """The fields a file uses, declared."""
        used = collections.defaultdict(dict)
        for t, f in set(re.findall(rf'\b({WORD})::({WORD})\b', text)):
            if t in self.types:
                for at, (name, *_) in [*self.types[t].fields.items(), *self.types[t].inside.items(), *self.types[t].parts.items(), *((k, (n,)) for k, n in self.types[t].slots.items())]:
                    if name == f:
                        if used[t].setdefault(name, at) != at:
                            raise SystemExit(f'{t}::{name} is the name of two places, {used[t][name]:#x} and {at:#x}')
        out = ''.join(f'namespace {t} {{constexpr i32 ' + ','.join(f'{n}={at:#x}' for n, at in sorted(fields.items(), key=lambda f: (f[1], f[0]))) + ';}\n' for t, fields in sorted(used.items()))
        there = set(re.findall(r'\bglobals::(\w+)', text))
        for at, (name, _) in sorted(self.pointers.items()):
            if name in there:
                out += f'namespace globals {{constexpr i32 {name}={at:#x};}}\n'
        if regs := set(re.findall(r'\bgs::(\w+)\b', text)):
            out += 'namespace gs {constexpr i64 ' + ','.join(f'{name}={at:#x}' for at, name in GS.items() if name in regs) + ';}\n'
        if words := sorted(set(re.findall(r'\bdrawn::(\w+)\b', text))):
            out += 'namespace drawn {constexpr i32 ' + ','.join(f'{name}=0' for name in words) + ';}\n'
        if ' + classTable]' in text:
            out += 'constexpr i32 classTable=0;\n'
        for name in sorted(set(re.findall(rf'\bclasses::({WORD})\b', text))):
            out += f'namespace classes {{constexpr i32 {name}={self.types[name].at:#x};}}\n'
        return out

    def class_tables(self, text):
        """What holds a class's table, by name: a virtual call reads it from the object, a constructor stores it there."""
        named = {t.at: t.name for t in self.types.values() if t.name and not t.auto and getattr(t, 'at', None)}

        def end(line, at):
            deep = 1
            while deep:
                deep += {'[': 1, ']': -1}.get(line[at], 0)
                at += 1
            return at - 1

        def place(x):
            flat = x
            while (less := re.sub(r'\[[^][]*\]', '', flat)) != flat:
                flat = less
            m = re.search(rf'({WORD})::({WORD})$', flat)
            part = m and any(n[0] == m[2] for n in [*self.types[m[1]].parts.values(), *self.types[m[1]].inside.values()]) if m and m[1] in self.types else False
            return x if m and not part else f'({x}) + classTable' if '?' in flat else f'{x} + classTable'
        out = []
        for line in text.split('\n'):
            if 'callAt' in line and not line.startswith('VP2S_CLEAN'):
                at = 0
                while m := re.compile(r'\bcallAt\w*\(I32\[I32\[').search(line, at):
                    stop = end(line, at := m.end())
                    if line.startswith('] + ', stop):
                        line = line[:at] + place(line[at:stop]) + line[stop:]
            if (m := re.search(r'\] = 0x(1[0-9a-f]{5});$', line)) and int(m[1], 16) in self.made and (w := re.match(r'\s*I32\[', line)):
                if end(line, w.end()) == m.start():
                    c = int(m[1], 16)
                    line = line[:w.end()] + place(line[w.end():m.start()]) + '] = ' + (f'classes::{named[c]}' if c in named else f'0x{c:x}') + ';'
            out.append(line)
        return '\n'.join(out)

    # The game's checksums, written out a value at a time wherever one is taken: the helpers of clean.h
    # (the value, the numbers, how it is read, its size, how many on end have a helper, the name)
    SUMS = ((r'U8\[([^][]*)\] \* 8', '0x3af81', '0x3e80f', 2, 'U8', 1, 8, 'partySum'),
            (r'\(U8\[([^][]*)\] << 8\)', '0x343fd', '0x269ec3', 1, 'U8', 1, 8, 'generalSum'),
            (r'\(U8\[([^][]*)\] << 7\)', '0xefb9', '0x44565', 1, 'U8', 1, 8, 'battleSum'),
            (r'U16\[([^][]*)\] \* 8', '0x73d01', '0x18c58b', 1, 'U16', 2, 6, 'statesSum'),
            (r'I32\[([^][]*)\]', '0x184d27', '0xe31', 1, 'I32', 4, 8, 'tableSum'))

    @classmethod
    def sums(cls, text):
        """A checksum's steps as calls: sum(h, U8[at]), and so many on end sum8(h, at). Only the exact form, where it stands alone."""
        for byte, times, plus, down, read, size, many, name in cls.SUMS:
            if f'* {times} + {plus}' not in text:
                continue
            steps = []

            step = re.compile(rf'(?:(?<=\()|(?<=[,?:=n] )){byte} \+ i32\(u32\((?:(\w+)|\(\x01(\d+)\x02\)|\x01(\d+)\x02) \* {times} \+ {plus}\) >> {down}\)(?! [*/%])')
            lines = text.split('\n')
            for k, line in enumerate(lines):
                n = f'* {times} + {plus}' in line
                while n:
                    line, n = step.subn(lambda m: (steps.append((m[2] if m[2] else int(m[3] or m[4]), m[1])), f'\x01{len(steps) - 1}\x02')[1], line)
                lines[k] = line
            text = '\n'.join(lines)

            def place(at):
                m = re.fullmatch(r'(.*?)(?: \+ (0x[0-9a-f]+|\d+))?', at)
                return m[1], int(m[2] or '0', 0)

            def told(k):
                chain = []
                while isinstance(k, int):
                    k, at = steps[k]
                    chain.append(at)
                chain.reverse()
                h, i = k, 0
                while i < len(chain):
                    base, first = place(chain[i])
                    if [place(a) for a in chain[i:i + many]] == [(base, first + n * size) for n in range(many)]:
                        h, i = f'{name}{many}({h}, {chain[i]})', i + many
                    else:
                        h, i = f'{name}({h}, {read}[{chain[i]}])', i + 1
                return h
            text = re.sub(r'\x01(\d+)\x02', lambda m: told(int(m[1])), text)
        return text

    def has_name(self, module, address):
        key = self.key(module, address)
        return key in self.functions or key in self.roles

    def all_names(self):
        return {*self.functions.values(), *self.roles.values()}

    def named(self, text):
        """The functions' names in a file."""
        def name(m):
            key = self.key(m[2], int(m[3], 16))
            known = self.functions.get(key) or self.roles.get(key) or self.access.get((m[2], m[3]))
            if m[1] == 'fn':
                return m[0] if m[4] or not known else known
            return 'draft_' + known + m[4] if known else m[0]       # (what a bridge hands over beside: _0_1_f12, _real)
        text, seen = re.sub(r'\b(fn|draft)_(main|mod\d+)_([0-9a-f]{6})((?:_(?:[0-7]|f1[2-9]))*(?:_real)?)\b', name, text), set()

        def once(m):        # (several overlays' bridges to one named routine are the same: one of them is enough)
            again = m[0] in seen
            seen.add(m[0])
            return '' if again else m[0]
        return re.sub(r'^inline \w+ draft_[^\n]*\n\{\n.*?^\}\n', once, text, flags=re.M | re.S)
