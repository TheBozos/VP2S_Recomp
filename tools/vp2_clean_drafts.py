#!/usr/bin/env python3
"""What the routines still in draft form pass to others: tools/vp2_clean_drafts.txt.

tools/vp2_decomp_clean.py --infer learns an argument's type from the callers that are plain C++. The rest (the largest routines
mostly, and they call the most others) are read here: which register holds an object of a known type, followed through the
draft's text, its loops and jumps, up to each call. Run between two passes of --infer, until neither changes.

    python tools/vp2_clean_drafts.py --elf main.elf <folders or files with lifted drafts>
"""
import argparse
import collections
import concurrent.futures
import re
from pathlib import Path

import vp2_decomp_clean
from vp2_clean_names import HERE, Names

PASSED = ('a0', 'a1', 'a2', 'a3')
SAVED = {'s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'fp'}
HEAD = re.compile(r'// \S+ \((mod\d+|main) ([0-9a-f]+)\): lifted')
SETS = re.compile(r'(?:const \w+ )?(\w+) = (.*);')


def meet(a, b):
    """What holds whichever way one comes; None: no way."""
    if a is None or b is None:
        return dict(b) if a is None and b is not None else a and dict(a)
    return {r: t for r, t in a.items() if b.get(r) == t}


class Reader:
    def __init__(self, names):
        self.n, self.passed = names, collections.defaultdict(set)

    def arguments(self, module, address):
        given = dict(self.n.given(module, address))
        method = self.n.methods.get(self.n.key(module, address))
        if method:
            given.setdefault('a0', method)
        return {r: t for r, t in given.items() if r in PASSED and t in self.n.types}

    def pointer(self, t, offset):
        field = self.n.types[t].field(offset)
        return field[2] if field and field[2] in self.n.types else None

    def value(self, text, cur):
        if re.fullmatch(r'\w+', text):
            return cur.get(text)
        if m := re.fullmatch(r'lwu?\(u32\((\w+)\)(?: \+ (0x[0-9a-f]+|\d+))?\)', text):
            return self.pointer(cur[m[1]], int(m[2] or '0', 0)) if m[1] in cur else None
        if m := re.fullmatch(r'lwu?\((0x[0-9a-f]+)\)', text):
            return self.n.pointers.get(int(m[1], 16), (None, None))[1]
        return None

    @staticmethod
    def loops(body):
        """line of a loop's start -> the registers written in it."""
        ends, open_ = {}, []
        for k, line in enumerate(body):
            again = line.startswith('}') and line.endswith('{')
            for _ in range(max(line.count('}') - line.count('{'), again)):
                if open_:
                    ends[open_.pop()] = k
            open_ += [k] * max(line.count('{') - line.count('}'), again)
        return {k: {m[1] for line in body[k:end + 1] if (m := SETS.match(line))}
                for k, end in ends.items() if re.match(r'(?:for|while|do)\b', body[k])}

    def routine(self, module, address, lines):
        start = next((k for k, line in enumerate(lines) if 'default:' in line), -1)      # (past where it is taken up again)
        body = [line.split('//')[0].strip() for line in lines[start + 3:]]
        if not any('call.guest(' in line for line in body):
            return
        loops, labels = self.loops(body), {}
        for _ in range(12):
            found, ways = self.follow(body, loops, labels, self.arguments(module, address))
            if ways == labels:
                break
            labels = ways
        else:
            return
        for (_, reg), (to, t) in found.items():
            there = self.n.at.get(to, ())
            if module in there or len(there) == 1:
                self.passed[module if len(there) > 1 else '', to, reg].add(t)

    def follow(self, body, loops, labels, cur):
        """Once through the text: {(line, register): (routine called, type)} and what holds at each label's jumps."""
        stack, found, ways = [], {}, {}
        for k, line in enumerate(body):
            if m := re.match(r'(L_\w+):', line):
                cur = meet(cur, labels.get(m[1]))
                continue
            if line.startswith('}'):
                if stack:
                    kind, was = stack.pop()
                    if line.startswith('}else'):
                        stack.append(('else', cur))
                        cur = was and dict(was)
                    else:
                        cur = was and dict(was) if kind == 'loop' else meet(cur, was)
                continue
            for label in re.findall(r'goto (L_\w+)', line):
                ways[label] = meet(ways[label], cur) if label in ways else cur and dict(cur)
            if re.match(r'goto |return\b|break;|continue;', line):
                cur = None
                continue
            if cur is not None:
                if m := re.search(r'call\.guest\(0x([0-9a-f]+),', line):
                    for reg in PASSED:
                        if reg in cur:
                            found[k, reg] = int(m[1], 16), cur[reg]
                if 'call.' in line and 'save128' not in line and 'load128' not in line:
                    cur = {r: t for r, t in cur.items() if r in SAVED}
                elif m := SETS.match(line):
                    t = self.value(m[2].strip(), cur)
                    cur.pop(m[1], None)
                    if t:
                        cur[m[1]] = t
            if line.count('{') > line.count('}'):
                if k in loops and cur is not None:
                    cur = {r: t for r, t in cur.items() if r not in loops[k]}
                stack.append(('loop' if k in loops else 'if', cur and dict(cur)))
        return found, ways


reader, routines = None, []


def read(args):
    """The drafts, and what is known of the names."""
    global reader, routines
    files = [f for d in args.drafts for f in (sorted(d.glob('*.cpp')) if d.is_dir() else [d])]
    routines, there, makers = [], collections.defaultdict(list), collections.defaultdict(set)
    for f in files:
        for line in f.read_text(encoding='utf-8').splitlines():
            if m := HEAD.match(line):
                routines.append((m[1], int(m[2], 16), []))
                there[int(m[2], 16)].append(m[1])
            elif routines:
                routines[-1][2].append(line)
                if '= 0x1' in line:
                    for c in re.findall(r'= 0x(1[5-9][0-9a-f]{4});', line):
                        makers[int(c, 16)].add(routines[-1][0])
    reader = Reader(Names(dict(vp2_decomp_clean.image_words(args.elf)), {k: tuple(v) for k, v in there.items()}, makers))


def share(k, of):
    """(In a process of its own) what every `of`-th routine passes."""
    for module, address, lines in routines[k::of]:
        reader.routine(module, address, lines)
    return {key: set(types) for key, types in reader.passed.items()}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--elf', required=True, type=Path)
    p.add_argument('-j', type=int, default=5, help='processes')
    p.add_argument('drafts', nargs='+', type=Path)
    args = p.parse_args()
    passed = collections.defaultdict(set)
    with concurrent.futures.ProcessPoolExecutor(args.j, initializer=read, initargs=(args,)) as pool:
        for part in pool.map(share, range(args.j * 4), [args.j * 4] * (args.j * 4)):
            for key, types in part.items():
                passed[key] |= types
    lines = [f"{module + ' ' if module else ''}{to:06x} {reg} {t}" for (module, to, reg), types in sorted(passed.items()) for t in sorted(types)]
    text = '# Written by tools/vp2_clean_drafts.py: what the drafts pass to other routines, one line for each type.\n' + '\n'.join(lines) + '\n'
    path = HERE / 'tools/vp2_clean_drafts.txt'
    same = path.exists() and path.read_text(encoding='utf-8') == text
    path.write_text(text, encoding='utf-8', newline='\n')
    print(f'{len(passed)} arguments passed by drafts' + (', nothing new' if same else ''))


if __name__ == '__main__':
    main()
