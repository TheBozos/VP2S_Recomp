#!/usr/bin/env python3
"""Fingerprints of a build's machine code, routine by routine: what a new build must be tested for, and what it need not.

  vp2_code_prints.py take BUILD CLEAN OUT      BUILD: the CMake build folder, CLEAN: the plain C++ it was built from
  vp2_code_prints.py compare OLD NEW [LIST]    prints what differs; LIST gets the changed routines (address module)
                                               exit code 0: nothing differs, 1: only plain C++ routines, 2: anything else

A plain C++ routine's print covers its bytes, and for every place the linker fills in: what is put there. A routine is
known by what VP2S_CLEAN says of it, not by its name, so naming it, or moving it to another file, changes nothing.
Constants and jump tables are covered by what they hold. Every other object file of the game has one print as a whole.
Not covered: the lists that register the plain C++ (their order and their file may change); the numbers the converter
writes with --numbers are compared for that."""
import bisect, collections, concurrent.futures, hashlib, pathlib, pickle, re, struct, sys


class Object:
    def __init__(self, path):
        d = self.d = path.read_bytes()
        if d[:4] == b'\0\0\xff\xff':                                 # (the format for many sections)
            count, table, symbols = struct.unpack_from('<III', d, 44)
            at, self.size, self.big = 56, 20, True
        else:
            count, table, symbols, optional = struct.unpack_from('<2xH4xIIH', d)
            at, self.size, self.big = 20 + optional, 18, False
        names = table + symbols * self.size
        def text(raw):
            if raw[:4] == b'\0\0\0\0':
                raw = d[names + struct.unpack_from('<I', raw, 4)[0]:][:4000]
            return raw.split(b'\0')[0].decode()
        self.sections = [None]
        for i in range(count):
            raw, _, _, size, data, fix, _, fixes, _, flags = struct.unpack_from('<8sIIIIIIHHI', d, at + 40 * i)
            name = raw.rstrip(b'\0').decode()
            if name[:1] == '/':
                name = d[names + int(name[1:]):][:4000].split(b'\0')[0].decode()
            if flags & 0x01000000:                                   # (more places than the header can count)
                fixes = struct.unpack_from('<I', d, fix)[0]
            body = b'' if flags & 0x80 else d[data:data + size]
            self.sections.append((name, body, sorted(struct.unpack_from('<IIH', d, fix + 10 * k) for k in range(bool(flags & 0x01000000), fixes)), size, flags))
        self.symbols, i = {}, 0
        while i < symbols:
            o = table + i * self.size
            value, section, kind, cls, aux = struct.unpack_from('<IiHBB' if self.big else '<IhHBB', d, o + 8)
            self.symbols[i] = text(d[o:o + 8]), value, section, kind, cls
            i += 1 + aux


def digest(*parts):
    return hashlib.blake2b(repr(parts).encode(), digest_size=12).hexdigest()


def keys_of(clean):
    """The names of the plain C++ routines -> what VP2S_CLEAN says of each."""
    keys = collections.defaultdict(list)
    for p in sorted(pathlib.Path(clean).glob('*.cpp')):
        for m in re.finditer(r'^VP2S_CLEAN\w*\((.*),\s*(\w+)\)', p.read_text(encoding='utf-8'), re.M):
            keys[m[2]].append(m[1])
    known = {name: '|'.join(sorted(k)) for name, k in keys.items()}
    # what calls a machine draft: known by what it does. (Its name follows the draft's; a changed one shows in all that call it.)
    for p in sorted(pathlib.Path(clean).glob('*.cpp')):
        for m in re.finditer(r'^inline (\S+) (draft_\w+)(\(.*\n\{\n(?:    .*\n)*\})', p.read_text(encoding='utf-8'), re.M):
            known[m[2]] = 'bridge ' + digest(m[1], m[3])
    return known


def canonical(name, keys):
    """A linker name without the names given to routines: _ZN..12abcdef.. -> each known identifier by its key."""
    out, i = [], 0
    while i < len(name):
        m = re.compile(r'\d+').match(name, i)
        if m and (n := int(m[0])) and m.end() + n <= len(name) and re.fullmatch(r'[A-Za-z_]\w*', word := name[m.end():m.end() + n]):
            out.append(f'<{keys.get(word, word)}>')
            i = m.end() + n
        else:
            out.append(name[i])
            i += 1
    return ''.join(out)


class Prints:
    def __init__(self, o, keys):
        self.o, self.keys, self.held = o, keys, {}
        starts = collections.defaultdict(set)
        for name, value, section, kind, cls in o.symbols.values():
            if section > 0 and kind == 0x20 and o.sections[section][0].startswith('.text'):
                starts[section].add((value, name))
        self.starts = {k: sorted(v) for k, v in starts.items()}     # section -> its routines
        self.cuts = collections.defaultdict(set)                    # section -> where something in it begins
        for name, value, section, kind, cls in o.symbols.values():
            if section > 0:
                self.cuts[section].add(value)
        for name, body, fixes, size, flags in o.sections[1:]:
            for at, symbol, how in fixes:
                to, value, section, _, _ = o.symbols[symbol]
                if section > 0 and not o.sections[section][0].startswith('.text'):
                    self.cuts[section].add(value + self.addend(body, at, how))
        self.cuts = {s: sorted(c) for s, c in self.cuts.items()}

    @staticmethod
    def addend(body, at, how):
        if how == 1:                                                 # ADDR64
            return struct.unpack_from('<q', body, at)[0]
        n = struct.unpack_from('<i', body, at)[0]
        return n + (how - 4 if 4 <= how <= 9 else 0)                 # REL32_1..5: that much after the field

    def piece(self, section, start, end, seen=()):
        """The print of some bytes, and of what the linker puts in them."""
        name, body, fixes, size, flags = self.o.sections[section]
        raw, put = bytearray(body[start:end]), []
        for at, symbol, how in fixes[bisect.bisect_left(fixes, (start,)):bisect.bisect_left(fixes, (end,))]:
            to, value, there, kind, cls = self.o.symbols[symbol]
            n = 8 if how == 1 else 4
            add = self.addend(body, at, how)
            raw[at - start:at - start + n] = b'\0' * n
            if there == section and start <= value + add < end:
                what = 'here', value + add - start
            elif there > 0 and cls == 3 and self.o.sections[there][0].startswith(('.rdata', '.data', '.bss')):
                what = self.data(there, value + add, seen)
            elif there > 0 and cls == 3 and not to.startswith('_Z'):  # (a section of code by its name: the routine at that place)
                what = self.code(there, value + add)
            else:
                what = canonical(to, self.keys), add
            put.append((at - start, how, what))
        return digest(bytes(raw), put, size if flags & 0x80 else 0)

    def code(self, section, at):
        starts = self.starts.get(section, ())
        i = bisect.bisect_right(starts, (at, '\x7f')) - 1
        start, name = starts[i] if i >= 0 else (0, self.o.sections[section][0])
        return canonical(name, self.keys), at - start

    def data(self, section, at, seen):
        if (section, at) in seen:
            return 'again', seen.index((section, at))
        if (section, at) not in self.held:
            cuts = self.cuts[section]
            i = bisect.bisect_right(cuts, at)
            end = cuts[i] if i < len(cuts) else max(at, self.o.sections[section][3])
            self.held[section, at] = self.piece(section, at, end, seen + ((section, at),))
        return self.held[section, at]

    def routines(self):
        for section, found in self.starts.items():
            for i, (value, name) in enumerate(found):
                end = next((v for v, _ in found[i + 1:] if v > value), self.o.sections[section][3])
                yield name, self.piece(section, value, end)


def keys_for(clean):
    global KEYS
    KEYS = keys_of(clean)


def file_prints(job):
    path, plain = job
    o = Object(pathlib.Path(path))
    prints = Prints(o, KEYS)
    if not plain:
        return digest(*((s[0], prints.piece(i, 0, max(len(s[1]), 1))) for i, s in enumerate(o.sections)
                        if s and s[0].startswith(('.text', '.rdata', '.data', '.ctors', '.init'))))
    # (what a file keeps for itself has one number or another behind its name; the registering lists are left out)
    return [(re.sub(r'\.(?:part|isra|constprop|cold|lto_priv)\.?\d*', '.x', canonical(name, KEYS)), print_)
            for name, print_ in prints.routines() if '_GLOBAL__sub_I' not in name and 'linkClean' not in name]


def take(build, clean, out):
    made = set(re.findall(r'^build (CMakeFiles/\S+\.obj)\S*:', (pathlib.Path(build) / 'build.ninja').read_text(encoding='utf-8'), re.M))
    build = pathlib.Path(build) / 'CMakeFiles'                      # (an object file that the build no longer makes is not in the game)
    held = pathlib.Path(out).with_suffix('.files')                  # (object files that have not changed are not read again)
    old = pickle.load(open(held, 'rb')) if held.exists() else {}
    routines, others, jobs, now = collections.defaultdict(list), {}, [], {}
    keys = keys_of(clean)
    for folder in ('vp2s_bozo_clean', 'vp2s_bozo_drafts', 'vp2s_bozo_game', 'vp2s_bozo_kernel', 'vp2s-bozo-headless'):
        folder = build / (folder + '.dir')
        for p in folder.rglob('*.obj'):
            if 'CMakeFiles/' + p.relative_to(build).as_posix() in made and 'cmake_pch' not in p.name and 'vp2s_build_id' not in p.name:   # (the build's stamp is of its sources' text)
                jobs.append((str(p), folder.name.startswith('vp2s_bozo_clean'), (p.stat().st_mtime_ns, p.stat().st_size)))
    todo = [(p, plain) for p, plain, stamp in jobs if old.get(p, (0,))[0] != stamp or plain]
    with concurrent.futures.ProcessPoolExecutor(4, initializer=keys_for, initargs=(clean,)) as pool:
        got = dict(zip((p for p, _ in todo), pool.map(file_prints, todo, chunksize=8)))
    for p, plain, stamp in jobs:
        print_ = got[p] if p in got else old[p][1]
        if plain:
            for name, one in print_:
                routines[name].append(one)
        else:
            now[p] = stamp, print_
            others[pathlib.Path(p).relative_to(build).as_posix()] = print_
    pickle.dump(now, open(held, 'wb'))
    with open(out, 'wb') as f:
        pickle.dump(({k: tuple(sorted(set(v))) for k, v in routines.items()}, others, {k: name for name, k in keys.items()}), f)
    print(f'{len(routines)} routines of plain C++, {len(others)} other object files ({len(todo)} files read)')


def compare(old, new, to=None):
    (a, oa, _), (b, ob, known) = (pickle.load(open(p, 'rb')) for p in (old, new))
    names = pickle.load(open(old, 'rb'))[2] | known
    changed = sorted(k for k in a.keys() | b.keys() if a.get(k) != b.get(k))
    other = sorted(k for k in oa.keys() | ob.keys() if oa.get(k) != ob.get(k))
    found = {}
    for k in changed:
        for key in re.findall(r'<(0x[^>]*)>', k)[:1]:
            for one in key.split('|'):
                found[one] = names.get(key, '?')
    loose = [k for k in changed if '<0x' not in k and '<bridge ' not in k]
    print(f'{len(found)} plain C++ routines differ, {len(loose)} helpers, {len(other)} other object files')
    for k in loose[:8]:
        print('  helper', k[:150])
    for k in other[:12]:
        print('  other', k)
    if to:
        pathlib.Path(to).write_text(''.join(f'{n} {k.split(",")[0]}\n' for k, n in sorted(found.items())), encoding='utf-8')
    return 2 if other or loose else 1 if found else 0


if __name__ == '__main__':
    if sys.argv[1] == 'take':
        take(*sys.argv[2:5])
    else:
        sys.exit(compare(*sys.argv[2:]))
