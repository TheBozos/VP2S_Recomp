"""The i64( ) of the plain C++ that say nothing: where the value goes to an i64 anyway, C++ widens an i32 by itself, sign and all.

Last step of tools/vp2_clean_records.py. The machine code must stay the same to the byte: tools/vp2_code_prints.py shows it."""
import re

PROTOTYPE = re.compile(r'^(?:inline |static |constexpr )*[\w:]+\*? (\w+)\(([^()\n]*)\) ?(?:;|\{.*|\n\{)$', re.M)
TOKEN = re.compile(r'"(?:[^"\\]|\\.)*"|\bi64\(|(\w+)?\(|[\[{]|[)\]}]|,|[^\s(){}\[\],"]')
WHOLE = re.compile(r'(\s*(?:(?:const )?i64 \w+|[^\s=!<>][^=!<>"]*|return)(?: = | (?=i64)))i64\(')
NUMBER = re.compile(r'(?<= [=!]= )i64\((0x[0-7][0-9a-f]{7}|0x[0-9a-f]{1,7}|\d{1,9})\)')
KEYWORDS = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'i64', 'i32', 'u32', 'u64'}


def closing(s, i):
    d = 0
    for k in range(i, len(s)):
        d += (s[k] == '(') - (s[k] == ')')
        if not d:
            return k
    return -1


def prototypes(text):
    """name -> its parameters' types; None where two of one name differ."""
    got = {}
    for m in PROTOTYPE.finditer(text):
        types = tuple(re.sub(r'^const ', '', x).split(' ')[0] for x in m[2].split(', ')) if m[2] else ()
        got[m[1]] = types if got.get(m[1], types) == types else None
    return got


def line(s, known, returns):
    drop, stack, fresh = set(), [], False       # stack: [the function whose arguments these are, which one]
    for m in TOKEN.finditer(s):
        t = m[0]
        first, fresh = fresh, False
        if t == 'i64(' or t[-1] == '(':
            if t == 'i64(' and first and stack[-1][0]:
                types, end = known.get(stack[-1][0]), closing(s, m.end() - 1)
                if types and end > 0 and s[end + 1:end + 2] in (',', ')') and stack[-1][1] < len(types) and types[stack[-1][1]] == 'i64':
                    drop |= {*range(m.start(), m.end()), end}
            stack.append([m[1] if m[1] not in KEYWORDS else None, 0])
            fresh = True
        elif t in '[{':
            stack.append([None, 0])
        elif t in ')]}':
            if stack:
                stack.pop()
        elif t == ',' and stack:
            stack[-1][1] += 1
            fresh = True
    if (m := WHOLE.match(s)) and s.endswith(');') and closing(s, m.end() - 1) == len(s) - 2 and (returns or 'return' not in m[1]):
        drop |= {*range(m.end() - 4, m.end()), len(s) - 2}
    if drop:
        s = ''.join(c for k, c in enumerate(s) if k not in drop)
    return NUMBER.sub(r'\1', s)


def uncast(text, headers):
    known, out, returns = {**headers, **prototypes(text)}, [], False
    for s in text.split('\n'):
        if s[:1].isalpha():
            returns = s.startswith(('i64 ', 'inline i64 '))
        out.append(line(s, known, returns) if 'i64(' in s else s)
    return '\n'.join(out)
