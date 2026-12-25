"""Names for the plain C++ (tools/vp2_decomp_clean.py): the game's classes (bozo/decomp/classes.txt, their tree in
docs/DECOMP_CLASSES.md), their methods from the method tables in the main image, and the fields and functions of
bozo/decomp/layouts.txt.

A name changes no code: a field is a constant of the offset it stands for, a function's name a label. The converter's
--numbers leaves them all out, to compare two outputs whatever is named.
"""
import collections
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
WORD = r'[A-Za-z_]\w*'


def camel(text):
    """disc reader -> DiscReader; a remark in brackets left out, (base) and (root) kept."""
    text = re.sub(r'\((base|root)\b[^)]*\)', r' \1 ', text)
    text = re.sub(r'\([^)]*\)|,.*', ' ', text).replace('+', ' at ')
    name = ''.join(w[0].upper() + w[1:] for w in re.findall(r'[A-Za-z0-9]+', text))
    return 'A' + name if name[:1].isdigit() else name


class Type:
    def __init__(self, name, parent=None, size=0):
        self.name, self.parent, self.size, self.fields = name, parent, size, {}

    def field(self, at):
        t = self
        while t:
            if at in t.fields:
                return t, *t.fields[at]
            t = t.parent
        return None


class Names:
    def __init__(self, image, root=HERE):
        self.types, self.functions, self.methods, self.pointers = {}, {}, {}, {}
        classes = self.classes(root)
        self.layouts(root / 'bozo/decomp/layouts.txt')
        self.tables(classes, image)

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
            above.append(t)
            if t.name:
                self.types[t.name] = t
        for at, name in named.items():          # (named since the tree was last written)
            if at in out and not out[at].name:
                out[at].name = name
            self.types.setdefault(name, out.setdefault(at, Type(name)))
        return out

    def layouts(self, path):
        now, pointing = None, []
        for number, line in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
            def wrong(what):
                raise SystemExit(f'{path}:{number}: {what}: {line}')
            text = line.split('#')[0].rstrip()
            if not text:
                continue
            if m := re.fullmatch(rf'type ({WORD})(?: size ([0-9a-f]+))?', text):
                now = self.types.setdefault(m[1], Type(m[1]))
                now.size = int(m[2] or '0', 16)
            elif m := re.fullmatch(rf'  +([0-9a-f]+) ({WORD})(?: \*({WORD}))?', text):
                if now is None or int(m[1], 16) in now.fields or m[2] in {f[0] for f in now.fields.values()}:
                    wrong('no type, or a place or name given twice')
                now.fields[int(m[1], 16)] = (m[2], m[3])
                pointing.append((m[3], wrong))
            elif m := re.fullmatch(rf'method ([0-9a-f]+) ({WORD})::({WORD})', text):
                pointing.append((m[2], wrong))
                self.methods[int(m[1], 16)] = m[2]
                self.functions[int(m[1], 16)] = f'{m[2]}_{m[3]}'
            elif m := re.fullmatch(rf'function ([0-9a-f]+) ({WORD})', text):
                self.functions[int(m[1], 16)] = m[2]
            elif m := re.fullmatch(rf'pointer ([0-9a-f]+) ({WORD}) ({WORD})', text):
                pointing.append((m[3], wrong))
                self.pointers[int(m[1], 16)] = (m[2], m[3])
            else:
                wrong('not a line of a layout')
        for to, wrong in pointing:
            if to and to not in self.types:
                wrong('no type of this name')
        if len(set(self.functions.values())) != len(self.functions):
            raise SystemExit(f'{path}: a function name given twice')

    def tables(self, classes, image):
        """The virtual methods: of the highest class whose table has the routine. In tables of unrelated classes: nobody's."""
        held = collections.defaultdict(list)
        for at, t in classes.items():
            for k in range(2, 200):
                to = image.get(at + 4 * k, 0)
                if not 0x100000 <= to < 0x600000 or to & 3 or (at + 4 * k) in classes:
                    break
                held[to].append((t, 4 * k))
        for to, places in held.items():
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
                continue
            top = next(iter(tops.values()))
            slot = min(s for t, s in places if t is top)
            t = top
            while t and not t.name:
                t = t.parent
            if t:
                self.methods.setdefault(to, t.name)
            if top.name:
                self.functions.setdefault(to, f'{top.name}_' + ('destroy' if slot == 8 else f'virtual{slot:x}'))

    def constants(self, text):
        """The fields a file uses, declared."""
        used = collections.defaultdict(dict)
        for t, f in set(re.findall(rf'\b({WORD})::({WORD})\b', text)):
            if t in self.types:
                for at, (name, _) in self.types[t].fields.items():
                    if name == f:
                        used[t][at] = name
        out = ''.join(f'namespace {t} {{constexpr i32 ' + ','.join(f'{n}={at:#x}' for at, n in sorted(fields.items())) + ';}\n' for t, fields in sorted(used.items()))
        for at, (name, _) in sorted(self.pointers.items()):
            if re.search(rf'\bglobals::{name}\b', text):
                out += f'namespace globals {{constexpr i32 {name}={at:#x};}}\n'
        return out

    def named(self, text, alone):
        """The functions' names in a file. `alone`: whether one routine only is at an address (overlays share them)."""
        def name(m):
            at = int(m[3], 16)
            known = self.functions.get(at)
            return m[0] if not known or not alone(at) else (known if m[1] == 'fn' else 'draft_' + known)
        return re.sub(r'\b(fn|draft)_(main|mod\d+)_([0-9a-f]{6})\b', name, text)
