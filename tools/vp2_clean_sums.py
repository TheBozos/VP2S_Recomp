"""The loops that take the game's checksums (tools/vp2_decomp_clean.py), as calls to the helpers of bozo/decomp/clean.h: only
where the whole loop has the exact form that the compiler gave them, and nothing else reads what the loop leaves behind."""
import itertools,re

# A template's lines: a string (its $x: captures, the same text wherever they come again), or a tuple of lines in any order.
STEP = lambda n: ('$c = $c + %d;' % n, '$h = $r;', '$p = $p + %d;' % n)
WHOLE = ['if($N > 0){', 'if($N >= 9){', ('i32 $c = 0;', 'i32 $p = $P;', 'i32 $h = $H;'), 'for(;;){', '$r = $S8($h, $p);', 'if($N - 8 <= $c + 8){', 'break;', '}',
         ('$c = $c + 8;', '$h = $r;', '$p = $p + 8;'), '}', ('$d = $c + 8;', '$q = $p + 8;', '$g = $r;'), '}else{', ('$d = 0;', '$q = $P;', '$g = $H;'), '}',
         'if($N <= $d){', '$O = $g;', '}else{', ('i32 $e = $d;', 'i32 $s = $q;', 'i32 $f = $g;'), 'for(;;){', '$t = $S($f, U8[$s]);', 'if($N <= $e + 1){', 'break;', '}',
         ('$e = $e + 1;', '$f = $t;', '$s = $s + 1;'), '}']
WHOLES = [WHOLE + a + ['}', '}else{'] + b + ['}'] for a in (['$u = $t;', '$O = $u;'], ['$O = $t;']) for b in (['$u = $H;', '$O = $u;'], ['$O = $H;'])]
FIRST = ('i32 $c = 0;', 'i32 $p = $P;', 'i32 $h = $H;')
BYTES = [[FIRST, *head, x, y, z, '}'] for head in (['while($N > $c){'], ['while($c < $N){'], ['for(;;){', 'if($N <= $c){', 'break;', '}'], ['for(;;){', 'if($c >= $N){', 'break;', '}'])
         for read, size, s in (('U8', 1, '$S'), ('U16', 2, '$W'), ('I32', 4, '$T'))
         for c, h, p in [('$c = $c + 1;', f'$h = {s}($h, {read}[$p]);', f'$p = $p + {size};')] for x, y, z in ((c, h, p), (h, c, p), (h, p, c))]
EIGHTS = [[FIRST, 'for(;;){', f'$r = {s}{many}($h, $p);', f'if($c + {many} >= $K){{', 'break;', '}', (f'$c = $c + {many};', '$h = $r;', f'$p = $p + {many * size};'), '}']
          for many, size, s in ((8, 1, '$S'), (6, 2, '$W'), (8, 4, '$T'))]
NAME = {'S': r'(?:party|general|battle)Sum', 'W': 'statesSum', 'T': 'tableSum', 'K': r'0x[0-9a-f]+|\d+', 'N': r'\w+', 'P': r'.+?', 'H': r'.+?'}


def compiled(line):
    """A template's line as an expression: its first captures and those that must be the same."""
    seen, out = set(), ''
    for part in re.split(r'(\$[A-Za-z])', line):
        if re.fullmatch(r'\$[A-Za-z]', part):
            k = part[1]
            out += f'(?P<{k}>{NAME.get(k, "v[0-9]+")})' if k not in seen else f'(?P={k})'
            seen.add(k)
        else:
            out += re.escape(part).replace(r'i32\ ', '(?:i32 )?')
    return re.compile(out)


PLANS = {}


def match(lines, at, template, got):
    """(the captures, where the template ends) of the lines from `at` on, or None."""
    if not template:
        return got, at
    first = template[0]
    for order in itertools.permutations(first) if isinstance(first, tuple) else [(first,)]:
        now = dict(got)
        if at + len(order) > len(lines):
            return None
        for i, t in enumerate(order):
            t = PLANS.get(t) or PLANS.setdefault(t, compiled(t))
            m = t.fullmatch(lines[at + i])
            if not m or any(now.setdefault(k, v) != v for k, v in m.groupdict().items()):
                break
        else:
            done = match(lines, at + len(order), template[1:], now)
            if done:
                return done
    return None


def folded(text):
    """One routine's text."""
    if 'Sum' not in text:
        return text, 0
    # (how long: the end's address less the start's)
    text = re.sub(r'(?<![\w)\]*/%-] )(?<![\w.])(i32\(\w+\)|\w+) \+ (\d+|0x[0-9a-f]+) - \(\1 \+ (\d+|0x[0-9a-f]+)\)(?=;| )', lambda m: str(int(m[2], 0) - int(m[3], 0)), text)
    whole, n = text.split('\n'), 0
    bare = [re.sub(r'^const ', '', l.strip()) for l in whole]
    known = {}
    for l in bare:
        if m := re.fullmatch(r'i32 (v\d+) = (\d+);', l):
            known[m[1]] = int(m[2])
    for l in bare:
        if (m := re.match(r'(v\d+) = ', l)) and m[1] in known:
            del known[m[1]]
    found, i = [], 0
    while i < len(bare):
        if re.match(r'if\(|(?:i32 )?v\d+ = ', bare[i]):
            for kind, plans in ((0, WHOLES), (1, BYTES), (2, EIGHTS)):
                done = next((d for plan in plans if (kind == 0) == bare[i].startswith('if(') and (d := match(bare, i, plan, {}))), None)
                if done:
                    found.append((i, done[1], kind, done[0]))
                    i = done[1] - 1
                    break
        i += 1
    # (Each loop gives all its own variables their first value: another copy of it may have the same ones. Nothing else may read them.)
    while found:
        rest = '\n'.join(l for j, l in enumerate(bare) if not any(a <= j < b for a, b, _, _ in found))
        good, last = [], {}
        for a, b, kind, g in found:
            result = g['O'] if kind == 0 else g['h'] if kind == 1 else g['r']
            inner = {v for k, v in g.items() if k not in 'NPHSWTKO' and v != result}
            used = {v for v in inner if len(re.findall(rf'\b{v}\b', rest)) > len(re.findall(rf'(?m)^i32 {v};$', rest))}
            used |= {v for a2, b2, k2, g2 in found if a2 != a for v in inner if v in (g2['P'], g2['H'], g2.get('N')) or re.search(rf'\b{v}\b', g2['P'] + ' ' + g2['H'])}
            many = str(known.get(g.get('N') or g['K'], g.get('N') or g['K']))
            # (where its counter and its pointer have come to, for what still reads them; a number of bytes that is known only)
            if used and kind == 1 and used <= {g['c'], g['p']} and re.fullmatch(r'\d+', many) and not any(re.search(rf'(?m)^{v} = ', rest) for v in used):
                last[a] = [f"const i32 {v} = {many if v == g['c'] else g['P'] + ' + ' + str(int(many) * (2 if 'W' in g else 4 if 'T' in g else 1))};" for v in (g['c'], g['p']) if v in used]
                used = set()
            mine = inner | {result}
            if not used and not any(re.search(rf'\b{v}\b', g[k]) for v in mine for k in 'PH') and many not in mine and not (kind == 2 and int(many, 0) % (6 if 'W' in g else 8)):
                good.append((a, b, kind, g))
        if len(good) == len(found):
            break
        found = good
    gone = set()
    for a, b, kind, g in reversed(found):
        result = g['O'] if kind == 0 else g['h'] if kind == 1 else g['r']
        gone |= {v for k, v in g.items() if k not in 'NPHSWTKO' and v != result}
        many = str(known.get(g.get('N') or g['K'], g.get('N') or g['K']))
        new = f"{result} = {g.get('S') or g.get('W') or g['T']}Of({g['H']}, {g['P']}, {many});"
        if kind == 1 and not re.search(rf'(?m)^i32 {result};$', rest):
            new = ('i32 ' if re.search(rf'(?m)^{result} = ', rest) else 'const i32 ') + new
        lead = whole[a][:len(whole[a]) - len(whole[a].lstrip())]
        whole[a:b] = [lead + l for l in (new, *last.get(a, ()))]
        n += 1
    whole = [l for l in whole if not ((m := re.fullmatch(r' *i32 (v\d+);', l)) and m[1] in gone)]
    text = '\n'.join(whole)
    # (a length that nothing asks for any more)
    for v in known:
        if len(re.findall(rf'\b{v}\b', text)) == 1:
            text = re.sub(rf'(?m)^ *(?:const )?i32 {v} = \d+;\n', '', text)
    text = re.sub(r'partySumOf\((.*), (i32\(\w+\)|\w+) \+ 100, 202\);', r'partyRecordSum(\1, \2);', text)
    text = re.sub(r'generalSumOf\((.*), (i32\(\w+\)|\w+) \+ 36, 178\);', r'generalRecordSum(\1, \2);', text)
    return text, n



def summed(text):
    """A file's text, routine by routine."""
    return ''.join(folded(p)[0] for p in re.split(r'(?m)(?<=^\}\n)', text))
