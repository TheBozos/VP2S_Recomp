"""Turns lifted drafts (tools/vp2_decomp_lift.py) into plain C++ functions: arguments, a result, locals and expressions
instead of the register file (docs/DECOMP_PLAN.md, "Drafts to C++").

A draft is the original statement for statement over the registers. Here it is parsed back, put in single-assignment
form, simplified (constants, sign extensions, shift-and-add products, the stack frame) and written out again as
structured C++. Registers no caller may read (the ABI's temporaries) go. What the tool does not understand it leaves
alone, with the reason: the draft keeps running there.

Done now: routines that call nothing and have no loop. The draft stays the reference: `VP2S_DECOMP_PROVE=1`
(bozo/decomp/clean.cpp) runs both on random registers and memory and compares.

    vp2_decomp_clean.py <folder or .cpp>... -o <out folder> [--show ADDRESS] [--why]
"""
import argparse
import collections
import re
import sys
from pathlib import Path

sys.setrecursionlimit(20000)
INT_ARGS = ['a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3']
NAMES = ('zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra').split()
NUMBER = {n: i for i, n in enumerate(NAMES)}
TEMPS = frozenset(['at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3'] + [f't{i}' for i in range(10)] + [f'f{i}' for i in range(20)])
EXITS = frozenset(('exit', x) for x in TEMPS)
KEPT = ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'gp', 'sp', 'fp', 'ra']
GPR = {'at', 'v0', 'v1', *INT_ARGS, 't4', 't5', 't6', 't7', 't8', 't9', 'k0', 'k1', *KEPT}
REGISTERS = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
             's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
M64 = (1 << 64) - 1
PER_FILE = 400


class Unsupported(Exception):
    pass


def s64(n):
    n &= M64
    return n - (1 << 64) if n >> 63 else n


def s32(n):
    n &= 0xffffffff
    return n - (1 << 32) if n >> 31 else n


# --- the drafts' C++ ----------------------------------------------------------------------------------------------

TOKEN = re.compile(r'\s*(?:(0x[0-9a-fA-F]+|\d+)(?:[uUlL]*)|([A-Za-z_]\w*(?:(?:::|\.|->)[A-Za-z_]\w*)*)|(<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^~!<>=?:;,(){}\[\]]))')


def tokens(text):
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
    out, at, end = [], 0, len(text.rstrip())
    while at < end:
        m = TOKEN.match(text, at)
        if not m:
            raise Unsupported('token ' + text[at:at + 12].split('\n')[0])
        if m.group(1):
            out.append(int(m.group(1), 0))
        else:
            out.append(m.group(2) or m.group(3))
        at = m.end()
    return out


BINARY = [['||'], ['&&'], ['|'], ['^'], ['&'], ['==', '!='], ['<', '>', '<=', '>='], ['<<', '>>'], ['+', '-'], ['*', '/', '%']]


class Parser:
    def __init__(self, text):
        self.t, self.i = tokens(text), 0

    def peek(self, k=0):
        return self.t[self.i + k] if self.i + k < len(self.t) else None

    def next(self):
        self.i += 1
        if self.i > len(self.t):
            raise Unsupported('ends in the middle')
        return self.t[self.i - 1]

    def want(self, x):
        if self.peek() != x:
            raise Unsupported(f'expected {x}, got {self.peek()}')
        self.i += 1

    def expression(self):
        c = self.binary(0)
        if self.peek() == '?':
            self.next()
            a = self.expression()
            self.want(':')
            return ('?', c, a, self.expression())
        return c

    def binary(self, level):
        if level == len(BINARY):
            return self.unary()
        a = self.binary(level + 1)
        while self.peek() in BINARY[level] and isinstance(self.peek(), str):
            op = self.next()
            a = ('bin', op, a, self.binary(level + 1))
        return a

    def unary(self):
        if self.peek() in ('-', '~', '!', '&'):
            return ('un', self.next(), self.unary())
        return self.primary()

    def primary(self):
        t = self.next()
        if isinstance(t, int):
            return ('n', t)
        if t == '(':
            e = self.expression()
            self.want(')')
            return e
        if not re.match(r'[A-Za-z_]', t or ''):
            raise Unsupported(f'expression at {t}')
        if t == 'static_cast':
            self.want('<')
            to = self.next()
            self.want('>')
            self.want('(')
            e = self.expression()
            self.want(')')
            return ('cast', to, e)
        if self.peek() == '(':
            self.next()
            args = []
            while self.peek() != ')':
                args.append(self.expression())
                if self.peek() == ',':
                    self.next()
            self.next()
            return ('call', t, args)
        if self.peek() == '[':
            self.next()
            e = self.expression()
            self.want(']')
            return ('index', t, e)
        return ('id', t)

    # Statements: ('set', target, e), ('do', e), ('if', c, then, else), ('goto', L), ('label', L), ('ret',),
    # ('loop', body), ('break',), ('let', name, e)
    def block(self):
        self.want('{')
        out = []
        while self.peek() != '}':
            self.statement(out)
        self.next()
        return out

    def statement(self, out):
        t = self.peek()
        if t == '{':
            out += self.block()
        elif t == ';':
            self.next()
        elif t == 'if':
            self.next()
            self.want('(')
            c = self.expression()
            self.want(')')
            then, other = [], []
            self.statement(then)
            if self.peek() == 'else':
                self.next()
                self.statement(other)
            out.append(('if', c, then, other))
        elif t == 'goto':
            self.next()
            out.append(('goto', self.next()))
            self.want(';')
        elif t == 'return':
            self.next()
            self.want(';')
            out.append(('ret',))
        elif t == 'for':
            self.i += 1
            for x in ('(', ';', ';', ')'):
                self.want(x)
            body = []
            self.statement(body)
            out.append(('loop', body))
        elif t == 'break':
            self.i += 1
            self.want(';')
            out.append(('break',))
        elif t == 'switch':           # the resume switch: a run starts at the top
            while self.next() != '{':
                pass
            while self.next() != '}':
                pass
        elif t == 'const':
            self.next()
            self.next()
            name = self.next()
            self.want('=')
            out.append(('let', name, self.expression()))
            self.want(';')
        elif isinstance(t, str) and self.peek(1) == ':' and re.match(r'L_\w+$', t):
            self.i += 2
            out.append(('label', t))
        else:
            e = self.expression()
            if self.peek() == '=':
                self.next()
                out.append(('set', e, self.expression()))
            else:
                out.append(('do', e))
            self.want(';')


# --- values: tuples, hashed; 64-bit register contents -------------------------------------------------------------
# ('k', n)                          a constant (as the 64-bit register's signed value)
# ('v', name)                       an argument, a local (a definition), or a join's value
# ('load', type, address)           memory
# add sub mul shl shr sar           32-bit, the result sign-extended (as addu, sll, srl, sra leave it)
# add64 sub64 shl64 shr64 sar64     64-bit
# and or xor                        64-bit (the same thing on sign-extended words)
# eq ne lt le ltu                   0 or 1
# sx8 sx16 sx32 zx8 zx16 zx32       extensions
# sel c a b                         a choice
# fadd fsub fmul fdiv fsqrt fmin fmax feq flt fle i2f f2i bits (float to its bits, sign-extended) flt32 (bits to float)

FLOAT = {'fadd', 'fsub', 'fmul', 'fdiv', 'fsqrt', 'fmin', 'fmax', 'i2f', 'asf', 'fneg', 'fabs', 'kf', 'fma', 'fms', 'frsqrt'}
WORD = {'add', 'sub', 'mul', 'shl', 'shr', 'sar', 'sx8', 'sx16', 'sx32', 'zx8', 'zx16', 'f2i', 'bits', 'div', 'mod', 'divu',
        'modu', 'neg'}
BOOL = {'eq', 'ne', 'lt', 'le', 'ltu', 'leu', 'feq', 'flt', 'fle', 'not', 'land', 'lor'}
NARROW = {'i8', 'u8', 'i16', 'u16', 'i32'}
FBIN = {'bozo::fadd': 'fadd', 'bozo::fsub': 'fsub', 'bozo::fmul': 'fmul', 'bozo::fdiv': 'fdiv', 'bozo::frsqrt': 'frsqrt'}
LOADS = {'lb': 'i8', 'lbu': 'u8', 'lh': 'i16', 'lhu': 'u16', 'lw': 'i32', 'lwu': 'u32', 'ld': 'i64'}
STORES = {'sb': ('u8', 1), 'sh': ('u16', 2), 'sw': ('i32', 4), 'sd': ('i64', 8)}
SIZE = {'i8': 1, 'u8': 1, 'i16': 2, 'u16': 2, 'i32': 4, 'u32': 4, 'f32': 4, 'i64': 8}


class Values:
    """The definitions a routine makes, and the simplifier over them."""

    def __init__(self, wide):
        self.defs = {}         # name -> value (what a local holds)
        self.kinds = {}        # name -> 'f' or 'i' for arguments and joins
        self.wide = wide       # arguments kept at 64 bits
        self.joins = {}        # name -> [values]
        self.loop_joins = {}   # name -> whether a word
        self.calls = {}        # a call's result -> its type

    def look(self, x):
        """A local's definition when it is a pure expression (no memory read in it)."""
        while x[0] == 'v' and x[1] in self.defs:
            d = self.defs[x[1]]
            if d[0] == 'load':
                return x
            x = d
        return x

    def is_float(self, x):
        if x[0] in FLOAT:
            return True
        if x[0] == 'load':
            return x[1] == 'f32'
        if x[0] == 'sel':
            return self.is_float(x[2])
        if x[0] == 'v':
            if x[1] in self.defs:
                return self.is_float(self.defs[x[1]])
            return self.kinds.get(x[1]) == 'f'
        return False

    def is_quad(self, x):
        if x[0] == 'v' and x[1] in self.defs:
            x = self.defs[x[1]]
        elif x[0] == 'v' and self.joins.get(x[1]):
            return self.is_quad(next(y for y in self.joins[x[1]] if y is not None))
        return x[0] == 'kq' or x[:2] == ('load', 'q128')

    def word(self, x):
        """Whether the 64-bit value is a sign-extended 32-bit one."""
        t = x[0]
        if t == 'k':
            return -(1 << 31) <= x[1] < (1 << 31)
        if t in WORD or t in BOOL:
            return True
        if t == 'load':
            return x[1] in NARROW
        if t in ('and', 'or', 'xor'):
            if t == 'and' and any(y[0] == 'k' and 0 <= y[1] < (1 << 31) for y in x[1:]):
                return True
            return self.word(x[1]) and self.word(x[2])
        if t == 'sel':
            return self.word(x[2]) and self.word(x[3])
        if t == 'v':
            if x[1] in self.defs:
                return self.word(self.defs[x[1]])
            if x[1] in self.calls:
                return self.calls[x[1]] == 'i32'
            if x[1] in self.loop_joins:
                return self.loop_joins[x[1]]
            if x[1] in self.joins:
                values = self.joins[x[1]]
                self.joins[x[1]] = []        # (a join of itself)
                r = all(self.word(y) for y in values)
                self.joins[x[1]] = values
                return r
            return x[1] not in self.wide
        return False

    def bits(self, x):
        """An upper bound on an unsigned value's bits, or None."""
        t = x[0]
        if t == 'k':
            return x[1].bit_length() if x[1] >= 0 else None
        if t in BOOL:
            return 1
        if t == 'load':
            return {'u8': 8, 'u16': 16}.get(x[1])
        if t == 'zx8':
            return 8
        if t == 'zx16':
            return 16
        if t == 'zx32':
            return 32
        if t == 'and':
            a, b = self.bits(x[1]), self.bits(x[2])
            return min((n for n in (a, b) if n is not None), default=None)
        if t in ('or', 'xor'):
            a, b = self.bits(x[1]), self.bits(x[2])
            return None if a is None or b is None else max(a, b)
        if t == 'sel':
            a, b = self.bits(x[2]), self.bits(x[3])
            return None if a is None or b is None else max(a, b)
        if t == 'v' and x[1] in self.defs:
            return self.bits(self.defs[x[1]])
        return None

    # --- building -----------------------------------------------------------------------------------------------

    def linear(self, x):
        """x as value * factor (32-bit), through shifts, sums of the same value and products."""
        y = self.look(x)
        if y[0] == 'shl' and y[2][0] == 'k':
            v, f = self.linear(y[1])
            return v, f << y[2][1]
        if y[0] == 'mul' and y[2][0] == 'k':
            v, f = self.linear(y[1])
            return v, f * y[2][1]
        if y[0] in ('add', 'sub'):
            a, f = self.linear(y[1])
            b, g = self.linear(y[2])
            if a == b and a[0] != 'k':
                return a, f + g if y[0] == 'add' else f - g
        return x, 1

    def low(self, x):
        """x where only its low 32 bits count: extensions of the word go."""
        y = self.look(x)
        while y[0] in ('zx32', 'sx32'):
            x = y[1]
            y = self.look(x)
        if y[0] == 'k':
            return ('k', s32(y[1]))
        if y[0] == 'load' and y[1] == 'u32':
            return ('load', 'i32', y[2])
        return x

    def make(self, op, *a):
        look, k = self.look, lambda n: ('k', s64(n))
        if op in ('add', 'sub', 'mul', 'shl', 'shr', 'sar', 'sx32', 'neg'):
            a = [self.low(x) for x in a]
        d = [look(x) for x in a]
        a = [y if y[0] in ('k', 'kf', 'kq') or (y[0] == 'v') else x for x, y in zip(a, d)]
        c = [y[1] if y[0] == 'k' else None for y in d]
        allk = all(n is not None for n in c)
        if op == 'add':
            for x, y in ((d[0], d[1]), (d[1], d[0])):
                q = self.quotient(x, y)
                if q:
                    return q
            if allk:
                return k(s32(c[0] + c[1]))
            if c[0] is not None:
                a, d, c = a[::-1], d[::-1], c[::-1]
            if c[1] == 0:
                return self.make('sx32', a[0])
            if c[1] is not None and d[0][0] == 'add' and d[0][2][0] == 'k':
                return self.make('add', d[0][1], k(d[0][2][1] + c[1]))
            if c[1] is not None and d[0][0] == 'sub' and d[0][1][0] == 'k' and False:
                return x
            if c[1] is None:
                # (x + n) + y: the constant outside
                if d[0][0] == 'add' and d[0][2][0] == 'k':
                    return self.make('add', self.make('add', d[0][1], a[1]), d[0][2])
                if d[1][0] == 'add' and d[1][2][0] == 'k':
                    return self.make('add', self.make('add', a[0], d[1][1]), d[1][2])
                v, f = self.linear(('add', a[0], a[1]))
                if v != ('add', a[0], a[1]):
                    return self.product(v, f)
            return ('add', a[0], a[1])
        if op == 'sub':
            if allk:
                return k(s32(c[0] - c[1]))
            if c[1] is not None:
                return self.make('add', a[0], k(-c[1]))
            v, f = self.linear(('sub', a[0], a[1]))
            if v != ('sub', a[0], a[1]):
                return self.product(v, f)
            if c[0] == 0:
                return ('neg', a[1])
            return ('sub', a[0], a[1])
        if op == 'shl':
            if allk:
                return k(s32(c[0] << (c[1] & 31)))
            if c[1] == 0:
                return self.make('sx32', a[0])
            if c[1] is not None:
                v, f = self.linear(('shl', a[0], a[1]))
                return self.product(v, f)
            return ('shl', a[0], a[1])
        if op == 'mul':
            if allk:
                return k(s32(c[0] * c[1]))
            if c[0] is not None:
                a, c = a[::-1], c[::-1]
            if c[1] is not None:
                v, f = self.linear(('mul', a[0], a[1]))
                return self.product(v, f)
            return ('mul', a[0], a[1])
        if op == 'shr':
            if allk:
                return k(s32((c[0] & 0xffffffff) >> (c[1] & 31)))
            return self.make('sx32', a[0]) if c[1] == 0 else ('shr', a[0], a[1])
        if op == 'sar':
            if allk:
                return k(s32(c[0]) >> (c[1] & 31))
            if c[1] is not None and d[0][0] == 'shl' and d[0][2] == a[1] and c[1] in (16, 24):
                return self.make('sx16' if c[1] == 16 else 'sx8', d[0][1])
            return self.make('sx32', a[0]) if c[1] == 0 else ('sar', a[0], a[1])
        if op == 'neg':
            return k(s32(-c[0])) if allk else ('neg', a[0])
        if op == 'sx32':
            if allk:
                return k(s32(c[0]))
            return a[0] if self.word(a[0]) else ('sx32', a[0])
        if op in ('sx8', 'sx16'):
            n = int(op[2:])
            if allk:
                v = c[0] & ((1 << n) - 1)
                return k(v - (1 << n) if v >> (n - 1) else v)
            x = a[0]
            y = look(x)
            while y[0] in ('sx16', 'sx32', 'zx16', 'zx32') and (op == 'sx8' or y[0] != 'sx8') or y[0] == 'zx8' and op == 'sx8':
                x = y[1]
                y = look(x)
            if y[0] == 'load' and (y[1] == f'i{n}' or (y[1] in ('i8', 'u8') and op == 'sx16')):
                return x
            b = self.bits(x)
            if b is not None and b < n:
                return x
            return (op, x)
        if op == 'zx32':
            if allk:
                return k(c[0] & 0xffffffff)
            b = self.bits(a[0])
            return a[0] if b is not None and b <= 31 else ('zx32', a[0])
        if op in ('add64', 'sub64'):
            if allk:
                return k(c[0] + c[1] if op == 'add64' else c[0] - c[1])
            if c[1] == 0:
                return a[0]
            return (op, a[0], a[1])
        if op in ('shl64', 'shr64', 'sar64'):
            if c[1] is None:
                return (op, a[0], a[1])
            n = c[1] & 63
            if allk:
                return k(c[0] << n if op == 'shl64' else (c[0] & M64) >> n if op == 'shr64' else c[0] >> n)
            if n == 0:
                return a[0]
            if op != 'shl64' and d[0][0] == 'shl64' and d[0][2][0] == 'k':
                m, x = d[0][2][1] & 63, d[0][1]
                if op == 'sar64' and m in (56, 48) and m <= n:
                    y = self.make('sx8' if m == 56 else 'sx16', x)
                    return y if n == m else self.make('sar', y, k(n - m))
                if op == 'sar64' and m == 32 and n >= 32:
                    return self.make('sar', x, k(n - 32))
                if op == 'shr64' and m == n and n in (56, 48):
                    return self.make('and', x, k(0xff if n == 56 else 0xffff))
                if op == 'shr64' and m == n == 32:
                    return self.make('zx32', x)
                if op == 'shr64' and 32 < m <= n:
                    return self.make('and', self.make('shr', x, k(n - m)), k((1 << (64 - n)) - 1))
                if op == 'shr64' and m == 32 and 32 < n:
                    return self.make('shr', x, k(n - 32))
            if op == 'sar64' and self.word(a[0]):
                return self.make('sar', a[0], k(min(n, 31)))
            b = self.bits(a[0])
            if op == 'shr64' and b is not None and b <= 31:
                return self.make('shr', a[0], k(n)) if n < 32 else k(0)
            if op == 'shl64' and b is not None and b + n <= 31:
                return self.make('shl', a[0], k(n))
            return (op, a[0], a[1])
        if op == 'and':
            if allk:
                return k(c[0] & c[1])
            if c[0] is not None:
                a, d, c = a[::-1], d[::-1], c[::-1]
            if c[1] == 0:
                return k(0)
            if a[0] == a[1]:
                return a[0]
            if c[1] is not None and c[1] > 0:
                x = a[0]
                y = look(x)
                if c[1] < 1 << 31:
                    while y[0] in ('sx32', 'zx32') or (y[0] in ('sx16', 'zx16') and c[1] < 1 << 16) or (y[0] in ('sx8', 'zx8') and c[1] < 1 << 8):
                        x = y[1]
                        y = look(x)
                if y[0] == 'and' and y[2][0] == 'k':
                    return self.make('and', y[1], k(y[2][1] & c[1]))
                b = self.bits(x)
                if b is not None and (c[1] & ((1 << b) - 1)) == (1 << b) - 1:
                    return x
                if c[1] in (0xff, 0xffff):
                    return ('zx8' if c[1] == 0xff else 'zx16', x)
                return ('and', x, a[1])
            return ('and', a[0], a[1])
        if op in ('or', 'xor'):
            if allk:
                return k(c[0] | c[1] if op == 'or' else c[0] ^ c[1])
            if c[0] is not None:
                a, d, c = a[::-1], d[::-1], c[::-1]
            if c[1] == 0:
                return a[0]
            if a[0] == a[1]:
                return a[0] if op == 'or' else k(0)
            if op == 'xor' and c[1] == 1 and d[0][0] in BOOL:
                return self.make('not', a[0])
            return (op, a[0], a[1])
        if op in ('eq', 'ne'):
            if allk:
                return k((c[0] == c[1]) == (op == 'eq'))
            if c[0] is not None:
                a, d, c = a[::-1], d[::-1], c[::-1]
            if c[1] == 0 and d[0][0] in BOOL:
                return self.make('not', a[0]) if op == 'eq' else a[0]
            if c[1] == 0 and d[0][0] == 'sel' and d[0][2][0] == 'k' and d[0][3] == ('k', 0) and d[0][2][1]:
                return self.make('not', d[0][1]) if op == 'eq' else d[0][1]
            if c[1] == 0 and d[0][0] == 'xor':
                return self.make(op, d[0][1], d[0][2])
            return (op, a[0], a[1])
        if op in ('lt', 'le', 'ltu', 'leu'):
            if allk:
                p, q = (c[0], c[1]) if op in ('lt', 'le') else (c[0] & M64, c[1] & M64)
                return k(p < q if op[:2] == 'lt' else p <= q)
            if op == 'ltu' and c[0] == 0:
                return self.make('ne', a[1], k(0))
            if op == 'ltu' and c[1] == 1:
                return self.make('eq', a[0], k(0))
            return (op, a[0], a[1])
        if op == 'not':
            y = d[0]
            if y[0] == 'k':
                return k(not y[1])
            if y[0] == 'not':
                return y[1]
            swap = {'eq': 'ne', 'ne': 'eq'}
            if y[0] in swap:
                return (swap[y[0]], y[1], y[2])
            turn = {'lt': 'le', 'le': 'lt', 'ltu': 'leu', 'leu': 'ltu', 'flt': 'fle', 'fle': 'flt'}
            if y[0] in turn:                   # not (a < b): b <= a (the EE's floats are ordered: no NaN)
                return (turn[y[0]], y[2], y[1])
            return ('not', a[0])
        if op == 'sel':
            if c[0] is not None:
                return a[1] if c[0] else a[2]
            if a[1] == a[2]:
                return a[1]
            if a[1] == ('k', 1) and a[2] == ('k', 0) and d[0][0] in BOOL:
                return a[0]
            if a[1] == ('k', 0) and a[2] == ('k', 1) and d[0][0] in BOOL:
                return self.make('not', a[0])
            return ('sel', a[0], a[1], a[2])
        if op == 'asf':       # a word's bits as a float
            y = look(self.low(a[0]))
            if y[0] == 'k':
                return ('kf', y[1] & 0xffffffff)
            if y[0] == 'bits':
                return y[1]
            if y[0] == 'load' and y[1] == 'i32':
                return ('load', 'f32', y[2])
            return ('asf', self.low(a[0]))
        if op == 'bits':
            y = d[0]
            if y[0] == 'kf':
                return k(s32(y[1]))
            if y[0] == 'asf':
                return self.make('sx32', y[1])
            return ('bits', a[0])
        return (op, *a)

    def quotient(self, x, y):
        """(mulh(M, v) >> s) + (v >> 31 unsigned), as the compiler divides by a constant."""
        if y[0] != 'shr' or y[2] != ('k', 31):
            return None
        s = 0
        if x[0] == 'sar' and x[2][0] == 'k':
            s, x = x[2][1], self.look(x[1])
        if x[0] == 'mulh':
            m, v = x[1], x[2]
            if m[0] != 'k':
                m, v = v, m
            if m[0] == 'k' and m[1] > 0 and self.look(v) == self.look(y[1]):
                q = (1 << (32 + s)) // m[1] + 1
                # Right for every 32-bit value when the magic number is the rounded-up 2^(32 + s) / q.
                if m[1] == (1 << (32 + s)) // q + 1:
                    return ('div', v, ('k', q))
        return None

    def product(self, v, f):
        f = s32(f)
        if f == 0:
            return ('k', 0)
        if f == 1:
            return self.make('sx32', v)
        if v[0] == 'k':
            return ('k', s32(v[1] * f))
        if f > 0 and f & (f - 1) == 0 and f > 64:
            return ('shl', v, ('k', f.bit_length() - 1))
        return ('mul', v, ('k', f))


# --- blocks -------------------------------------------------------------------------------------------------------

class Block:
    def __init__(self, n):
        self.n, self.code, self.end = n, [], None   # end: ('go', b) | ('if', cond expression, b, b) | ('ret',)
        self.before = []


class Routine:
    def __init__(self, head, body, tails=None, callees=None):
        self.head, self.tails, self.inlined, self.callees = head, tails, {}, callees
        p = Parser('{' + body + '}')
        tree = p.block()
        self.blocks, self.labels = [], {}
        self.breaks = []
        end = self.build(tree, self.block())
        if end is not None:
            end.end = ('ret',)

    def block(self):
        self.blocks.append(Block(len(self.blocks)))
        return self.blocks[-1]

    def label(self, name):
        if name not in self.labels:
            self.labels[name] = self.block()
        return self.labels[name]

    def build(self, tree, at):
        for s in tree:
            if s[0] == 'label':
                b = self.label(s[1])
                if at is not None:
                    at.end = ('go', b)
                at = b
                continue
            if at is None:
                continue                      # unreachable
            if s[0] == 'goto':
                at.end = ('go', self.label(s[1]))
                at = None
            elif s[0] == 'ret':
                at.end = ('ret',)
                at = None
            elif s[0] == 'loop':
                top, after = self.block(), self.block()
                at.end = ('go', top)
                self.breaks.append(after)
                e = self.build(s[1], top)
                self.breaks.pop()
                if e is not None:
                    e.end = ('go', top)
                at = after
            elif s[0] == 'break':
                at.end = ('go', self.breaks[-1])
                at = None
            elif s[0] == 'if':
                then, other, after = self.block(), self.block(), self.block()
                at.end = ('if', s[1], then, other)
                for arm, b in ((s[2], then), (s[3], other)):
                    e = self.build(arm, b)
                    if e is not None:
                        e.end = ('go', after)
                at = after
            elif s[0] == 'do' and s[1][0] == 'call' and s[1][1] == 'call.runOn' and self.tails:
                # A run on into a tail the recompiler split off as a routine of its own: its code, in place.
                if s[1][2][0][0] != 'n':
                    raise Unsupported('tail call')
                at.end = ('go', self.tail(s[1][2][0][1]))
                at = None
            else:
                at.code.append(s)
        return at

    def tail(self, target):
        if target not in self.inlined:
            body = self.tails(target)
            if body is None:
                raise Unsupported('tail call')
            b = self.inlined[target] = self.block()
            if len(self.inlined) > 40:
                raise Unsupported('many tails')
            labels, self.labels = self.labels, {}
            end = self.build(Parser('{' + body + '}').block(), b)
            self.labels = labels
            if end is not None:
                end.end = ('ret',)
        return self.inlined[target]

    def order(self):
        seen, out, back = {}, [], []

        def next(b):
            return b.end[1:] if b.end[0] == 'go' else b.end[2:]

        def go(b):
            seen[b.n] = 1
            for t in next(b):
                if seen.get(t.n) == 1:
                    back.append((b, t))
                if t.n not in seen:
                    go(t)
            seen[b.n] = 2
            out.append(b)
        for b in self.blocks:
            if b.end is None:
                b.end = ('ret',)
        go(self.blocks[0])
        out.reverse()
        for b in out:
            b.before = []
        for b in out:
            for t in next(b):
                t.before.append(b)
        # The loops: a header and the blocks that reach it again without leaving. It must be the only way in.
        self.loops = {}
        for latch, head in back:
            inside, todo = self.loops.setdefault(head.n, {head.n}), [latch]
            while todo:
                b = todo.pop()
                if b.n not in inside:
                    inside.add(b.n)
                    todo += b.before
        for head, inside in self.loops.items():
            for b in out:
                if b.n in inside and b.n != head and (b is out[0] or any(p.n not in inside for p in b.before)):
                    raise Unsupported('a loop entered in two places')
        self.back = {(b.n, t.n) for b, t in back}
        return out


class Clean:
    """One routine in single-assignment form."""

    def __init__(self, routine, wide=()):
        self.r, self.called, self.deep = routine, set(), 0
        self.order = routine.order()
        self.changed = {h: set() for h in routine.loops}      # what a loop's blocks set, read again at its top
        self.long = set()                                     # (loop, register) of 64 bits
        for _ in range(60):
            self.v = Values(set(wide))
            self.used, self.count = {}, 0
            self.out, self.stmts, self.cond, self.joined = {}, {}, {}, {}
            self.top = {}
            self.frame_sizes = {}
            for b in self.order:
                self.run(b)
            if self.settled():
                break
        else:
            raise Unsupported('a loop that does not settle')

    def settled(self):
        """The loops' values joined with what their last blocks leave; False when a guess was wrong."""
        good = True
        for h, state in self.top.items():
            b = next(x for x in self.order if x.n == h)
            joins = {reg: (name, got) for name, got, reg in self.pending[h]}
            for i, p in enumerate(b.before):
                if (p.n, h) not in self.r.back:
                    continue
                out = self.out[p.n]
                for reg in out:
                    if reg in joins:
                        joins[reg][1][i] = out[reg]
                        continue
                    was = state[reg] if reg in state else self.entry_or_none(reg)
                    if out[reg] != was and (reg in state and was is not None or reg in self.used):
                        self.changed[h].add(reg)
                        good = False
        if not good:
            return False
        for h in self.top:
            for name, got, reg in self.pending[h]:
                known = [x for x in got if x is not None]
                if len(known) < len(got):
                    continue                # only an error if something reads it (Writer.prune)
                if len({self.v.is_float(x) for x in known}) > 1 or len({self.v.is_quad(x) for x in known}) > 1:
                    raise Unsupported('a loop value of two kinds')
                if self.v.kinds[name] == 'i' and (h, reg) not in self.long and not all(self.v.word(x) for x in known):
                    self.long.add((h, reg))
                    good = False
        return good

    def fresh(self, prefix):
        self.count += 1
        return f'{prefix}{self.count}'

    def entry(self, reg):
        if reg == 'fc' or reg.startswith(('hi', 'lo', 'slot', 'let', 'acc')):
            raise Unsupported('reads ' + reg.split(':')[0] + ' before setting it')
        x = ('v', reg)
        self.v.kinds[reg] = 'f' if reg[0] == 'f' and reg[1:].isdigit() else 'i'
        self.used[reg] = True
        return x

    def read(self, state, reg):
        if reg not in state:
            state[reg] = self.entry(reg)
        x = state[reg]
        if x is None:
            raise Unsupported('reads a register only some paths set')
        return x

    def run(self, b):
        back = [(p.n, b.n) in self.r.back for p in b.before]
        if not b.before or all(back):
            state = {}
        elif any(back):
            state = self.loop_top(b, back)
        else:
            states = [self.out[p.n] for p in b.before]
            state = {}
            self.joined[b.n] = []
            for reg in sorted(set().union(*states)):
                got = [s[reg] if reg in s else (self.entry_or_none(reg)) for s in states]
                if any(g is None for g in got):
                    state[reg] = None         # set on some paths only, and never an argument
                elif all(g == got[0] for g in got):
                    state[reg] = got[0]
                else:
                    # Every state holds the register's 64 bits, or a float: a join is of one kind.
                    kinds = {self.v.is_float(g) for g in got}
                    if len(kinds) > 1 or len({self.v.is_quad(g) for g in got}) > 1:
                        state[reg] = None
                        continue
                    name = self.fresh('j')
                    self.v.kinds[name] = 'f' if kinds.pop() else 'i'
                    self.v.joins[name] = got
                    self.joined[b.n].append((name, got))
                    state[reg] = ('v', name)
        self.state, self.now = state, []
        lets = {}
        for s in b.code:
            self.statement(s, lets)
        if b.end[0] == 'if':
            self.cond[b.n] = self.truth(self.value(b.end[1], lets))
        self.out[b.n], self.stmts[b.n] = state, self.now

    def loop_top(self, b, back):
        fore = [self.out[p.n] for p, k in zip(b.before, back) if not k]
        state, rows = {}, []
        for reg in sorted(set().union(*fore) | self.changed[b.n]):
            got = [s[reg] if reg in s else self.entry_or_none(reg) for s in fore]
            if any(g is None for g in got):
                state[reg] = None
                continue
            if all(g == got[0] for g in got) and reg not in self.changed[b.n]:
                state[reg] = got[0]
                continue
            if len({(self.v.is_float(g), self.v.is_quad(g)) for g in got}) > 1:
                state[reg] = None
                continue
            name, it = self.fresh('j'), iter(got)
            row = [None if k else next(it) for k in back]
            self.v.kinds[name] = 'f' if self.v.is_float(got[0]) else 'i'
            self.v.joins[name] = row
            self.v.loop_joins[name] = (b.n, reg) not in self.long and all(self.v.word(g) for g in got)
            if not self.v.loop_joins[name]:
                self.long.add((b.n, reg))
            rows.append((name, row, reg))
            state[reg] = ('v', name)
        self.joined[b.n] = [(n, g) for n, g, _ in rows]
        if not hasattr(self, 'pending'):
            self.pending = {}
        self.pending[b.n] = rows
        self.top[b.n] = dict(state)
        return state

    def entry_or_none(self, reg):
        if reg in GPR or (reg[0] == 'f' and reg[1:].isdigit()):
            if reg in KEPT or reg in INT_ARGS or (reg[0] == 'f' and 12 <= int(reg[1:]) < 20 and reg != 'fp'):
                return self.entry_quiet(reg)
        return None

    def entry_quiet(self, reg):
        # An argument register some path overwrites and another leaves: its value there, not yet a read.
        self.v.kinds.setdefault(reg, 'f' if reg[0] == 'f' and reg[1:].isdigit() else 'i')
        return ('v', reg)

    def define(self, x):
        """A value named when it is worth naming (the writer puts single uses back in place)."""
        if x[0] in ('k', 'v', 'kf'):
            return x
        if x[0] == 'add' and x[1][0] == 'v' and x[2][0] == 'k':
            return x
        name = self.fresh('d')
        self.v.defs[name] = x
        self.now.append(('def', name))
        return ('v', name)

    def address(self, e, lets):
        return self.v.low(self.value(e, lets, 32))

    def slot(self, a, size):
        """The stack-frame place of an address, or None."""
        a = self.v.look(a)
        if a == ('v', 'sp'):
            at = 0
        elif a[0] == 'add' and self.v.look(a[1]) == ('v', 'sp') and a[2][0] == 'k':
            at = a[2][1]
        else:
            if 'sp' in walk_names(self.v, a):
                raise Unsupported('stack address computed')
            return None
        for o, n in self.frame_sizes.items():
            if (o, n) != (at, size) and o < at + size and at < o + n:
                raise Unsupported('stack places overlap')
        self.frame_sizes[at] = size
        if at >= 0:
            raise Unsupported('stack arguments')
        return f'slot:{at}'

    def store(self, kind, size, a, x):
        place = self.slot(a, size)
        if place:
            self.state[place] = ('sized', kind, x) if kind in ('u8', 'u16') else x
            return
        if 'sp' in walk_names(self.v, x):
            raise Unsupported('stack address stored')
        if kind in ('u8', 'u16', 'i32'):
            y = self.v.look(x)
            if self.v.is_float(x):
                kind = 'f32'
            elif y[0] == 'bits':
                kind, x = 'f32', y[1]
            else:
                x = self.v.low(x)
                y = self.v.look(x)
                while (y[0] in ('zx8', 'sx8') and size == 1) or (y[0] in ('zx16', 'sx16') and size <= 2):
                    x = y[1]
                    y = self.v.look(x)
                if y[0] == 'k':
                    x = ('k', y[1] & 0xff if size == 1 else y[1] & 0xffff if size == 2 else y[1])
        self.now.append(('store', kind, a, x))

    def load(self, kind, a):
        place = self.slot(a, SIZE[kind])
        if place:
            x = self.read(self.state, place)
            if x[0] == 'sized':
                x = x[2]
                return self.v.make({'u8': 'zx8', 'i8': 'sx8', 'u16': 'zx16', 'i16': 'sx16'}[kind], x) if kind != 'u8' and kind != 'u16' \
                    else self.v.make('and', x, ('k', 0xff if kind == 'u8' else 0xffff))
            if kind == 'f32':
                return x if self.v.is_float(x) else self.v.make('asf', x)
            if self.v.is_float(x):
                return self.v.make('bits', x)
            if kind == 'i32':
                return self.v.make('sx32', x)
            if kind == 'u32':
                return self.v.make('zx32', x)
            return x
        x = ('load', kind, a)
        name = self.fresh('d')
        self.v.defs[name] = x
        self.now.append(('def', name))
        return ('v', name)

    def target(self, e):
        if e[0] == 'id' and e[1] in GPR:
            return e[1]
        if e[0] == 'index' and e[1] == 'fu' and e[2][0] == 'n':
            return f'f{e[2][1]}'
        if e[0] == 'id' and e[1] in ('ctx->hi', 'ctx->lo', 'ctx->facc'):
            return {'ctx->hi': 'hi', 'ctx->lo': 'lo', 'ctx->facc': 'acc'}[e[1]]
        raise Unsupported('sets ' + str(e[1])[:24])

    def statement(self, s, lets):
        if s[0] == 'let':
            lets[s[1]] = self.define(self.truth(self.value(s[2], lets)))
            return
        if s[0] == 'set':
            to = self.target(s[1])
            if s[2][0] == 'call' and s[2][1] in ('bozo::mult', 'bozo::multu') and to != 'hi':
                self.multiply(s[2], lets)
                self.state[to] = self.state['lo']
                return
            if to[0] == 'f' and to[1:].isdigit() and s[2][0] == 'call' and s[2][1] == 'lwu':
                self.state[to] = self.load('f32', self.address(s[2][2][0], lets))
                return
            x = self.value(s[2], lets)
            if to[0] == 'f' and to[1:].isdigit() or to == 'acc':
                if not self.v.is_float(x):
                    x = self.v.make('asf', x)
            self.state[to] = self.define(x)
            return
        e = s[1]
        if e[0] != 'call':
            raise Unsupported('statement')
        name, args = e[1], e[2]
        if name == 'callTo':
            self.call_to(args[0][1])
            return
        if name in STORES:
            kind, size = STORES[name]
            a = self.address(args[0], lets)
            self.store(kind, size, a, self.value(args[1], lets, 32 if size < 8 else 64))
        elif name == 'call.save128':
            reg = REGISTERS[args[1][1]]
            a = self.address(args[0], lets)
            place = self.slot(a, 16)
            x = ('kq',) if reg == 'zero' else self.read(self.state, reg)
            if place:
                self.state[place] = ('quad', reg, x)
            elif self.v.is_quad(x):
                self.now.append(('store', 'q128', a, x))
            else:
                raise Unsupported('128-bit store of a 64-bit value')
        elif name == 'call.load128':
            a = self.address(args[0], lets)
            place = self.slot(a, 16)
            if not place:
                name = self.fresh('d')
                self.v.defs[name] = ('load', 'q128', a)
                self.now.append(('def', name))
                self.state[REGISTERS[args[1][1]]] = ('v', name)
                return
            x = self.read(self.state, place)
            if x[0] != 'quad':
                raise Unsupported('128-bit stack place')
            self.state[REGISTERS[args[1][1]]] = x[2]
        elif name == 'bozo::fcompare':
            self.state['fc'] = self.define(self.value(args[1], lets))
        elif name in ('bozo::mult', 'bozo::multu'):
            self.multiply(e, lets)
        elif name in ('bozo::div', 'bozo::divu'):
            if [x[1] for x in args[:2]] != ['ctx->hi', 'ctx->lo']:
                raise Unsupported('second multiplier')
            a, b = (self.v.low(self.value(x, lets, 32)) for x in args[2:4])
            u = name[-1] if name.endswith('u') else ''
            self.state['lo'], self.state['hi'] = self.define(('div' + u, a, b)), self.define(('mod' + u, a, b))
        else:
            raise Unsupported(name.split('::')[-1] if not name.startswith('bozo::') else name)

    def call_to(self, target):
        """A call to a routine that is plain C++ already: its arguments from the registers it reads, its result; what it
        leaves changed is unknown after."""
        f = self.r.callees(target)
        self.called.add(target)
        args = []
        for reg, kind in f.params:
            if kind is None:
                args.append((None, ('k', 0)))
                continue
            x = self.read(self.state, reg)
            if 'sp' in walk_names(self.v, x):
                raise Unsupported('stack address passed')
            if kind == 'f32':
                x = x if self.v.is_float(x) else self.v.make('asf', x)
            elif self.v.is_float(x):
                x = self.v.make('bits', x)
            elif kind == 'i32':
                x = self.v.low(x)
            args.append((kind, x))
        name = None
        if f.result:
            name = self.fresh('d')
            self.v.calls[name] = 'i32' if f.returns == 'bool' else f.returns
            self.v.kinds[name] = 'f' if f.result == 'f0' else 'i'
        self.now.append(('call', name, f.name, tuple(args)))
        for i in range(1, 32):
            if f.ints >> i & 1 and i < 26 and not 16 <= i < 24:
                self.state[REGISTERS[i]] = None
        for bit, regs in ((0, ('hi', 'lo')), (26, ('acc',)), (27, ('fc',))):
            if f.ints >> bit & 1:
                for reg in regs:
                    self.state[reg] = None
        for i in range(20):
            if f.floats >> i & 1:
                self.state[f'f{i}'] = None
        self.state['ra'] = None
        if name:
            self.state[f.result] = ('v', name)
        at = self.v.look(self.state.get('sp', ('v', 'sp')))
        off = 0 if at == ('v', 'sp') else at[2][1] if at[0] == 'add' and self.v.look(at[1]) == ('v', 'sp') and at[2][0] == 'k' else None
        if off is None:
            raise Unsupported('stack address computed')
        self.deep = max(self.deep, f.frame - off)

    def multiply(self, e, lets):
        args = e[2]
        if [x[1] for x in args[:2]] != ['ctx->hi', 'ctx->lo']:
            raise Unsupported('second multiplier')
        a, b = (self.value(x, lets, 32) for x in args[2:4])
        self.state['lo'] = self.define(self.v.make('mul', a, b))
        self.state['hi'] = self.define(('mulhu' if e[1].endswith('u') else 'mulh', self.v.low(a), self.v.low(b)))

    def truth(self, x):
        return x if self.v.look(x)[0] in BOOL else self.v.make('ne', x, ('k', 0))

    def value(self, e, lets, width=64):
        """A draft's expression as a value. width 32: only the low word counts (inside u32())."""
        v, t = self.v, e[0]
        if t == 'n':
            return ('k', s64(e[1]))
        if t == 'id':
            if e[1] in GPR:
                x = self.read(self.state, e[1])
                if self.v.is_quad(x):
                    raise Unsupported('half of a 128-bit value')
                return x
            if e[1] in lets:
                return lets[e[1]]
            if e[1] in ('ctx->hi', 'ctx->lo'):
                return self.read(self.state, e[1][5:])
            if e[1] == 'ctx->facc':
                return self.read(self.state, 'acc')
            raise Unsupported('reads ' + e[1])
        if t == 'index' and e[1] == 'fu':
            return self.read(self.state, f'f{e[2][1]}')
        if t == 'un':
            if e[1] == '-':
                x = self.value(e[2], lets, width)
                return v.make('sub' if width == 32 else 'sub64', ('k', 0), x)
            if e[1] == '~':
                return v.make('xor', self.value(e[2], lets, width), ('k', -1))
            if e[1] == '!':
                return v.make('not', self.truth(self.value(e[2], lets)))
        if t == '?':
            c = self.truth(self.value(e[1], lets))
            return v.make('sel', c, self.value(e[2], lets, width), self.value(e[3], lets, width))
        if t == 'cast':
            if e[1] == 'uint64_t' or e[1] == 'uint32_t':
                return self.value(e[2], lets, 32 if e[1] == 'uint32_t' else width)
            raise Unsupported('cast')
        if t == 'call':
            return self.call(e, lets, width)
        if t == 'bin':
            return self.binary(e, lets, width)
        raise Unsupported('value ' + str(e)[:30])

    def binary(self, e, lets, width):
        v, op = self.v, e[1]
        fa = e[2][0] == 'index' or (e[2][0] == 'n' and e[3][0] == 'index')
        if fa:     # fu[a] ^ 0x80000000, fu[a] & 0x7fffffff: neg.s, abs.s
            x = self.value(e[2], lets)
            if op == '^' and e[3] == ('n', 0x80000000):
                return ('fneg', x)
            if op == '&' and e[3] == ('n', 0x7fffffff):
                return ('fabs', x)
            raise Unsupported('float bits')

        def signed(x):      # s64(R): a signed comparison or shift
            return x[0] == 'call' and x[1] in ('s64', 's32')
        if op in ('&&', '||'):
            return ('land' if op == '&&' else 'lor', self.truth(self.value(e[2], lets)), self.truth(self.value(e[3], lets)))
        a, b = self.value(e[2], lets, width), self.value(e[3], lets, width)
        if op in ('==', '!='):
            return v.make('eq' if op == '==' else 'ne', self.value(e[2], lets), self.value(e[3], lets))
        if op in ('<', '>', '<=', '>='):
            if op in ('>', '>='):
                a, b, e = b, a, ('bin', op, e[3], e[2])
            u = '' if signed(e[2]) or signed(e[3]) else 'u'
            return v.make(('lt' if op in ('<', '>') else 'le') + u, a, b)
        if op in ('&', '|', '^'):
            return v.make({'&': 'and', '|': 'or', '^': 'xor'}[op], a, b)
        if width == 32 or self.inner32(e[2]):
            table = {'+': 'add', '-': 'sub', '*': 'mul', '<<': 'shl', '>>': 'sar' if signed(e[2]) else 'shr'}
        else:
            table = {'+': 'add64', '-': 'sub64', '<<': 'shl64', '>>': 'sar64' if signed(e[2]) else 'shr64'}
        if op not in table:
            raise Unsupported('operator ' + op)
        return v.make(table[op], a, b)

    @staticmethod
    def inner32(e):
        return e[0] == 'call' and e[1] in ('u32', 's32')

    def call(self, e, lets, width):
        v, name, args = self.v, e[1], e[2]
        if name == 'sx32':
            x = args[0]
            if x[0] == 'index':
                return v.make('bits', self.value(x, lets))
            return v.make('sx32', self.value(x, lets, 32))
        if name in ('u32', 's32'):
            x = self.value(args[0], lets, 32)
            return v.low(x) if width == 32 else v.make('zx32' if name == 'u32' else 'sx32', x)
        if name == 's64':
            return self.value(args[0], lets)
        if name in LOADS:
            return self.load(LOADS[name], self.address(args[0], lets))
        if name == 'bozo::fcond':
            return self.read(self.state, 'fc')
        if name in FBIN:
            return (FBIN[name], self.float(args[1], lets), self.float(args[2], lets))
        if name in ('bozo::fmadd', 'bozo::fmsub'):
            return ('fma' if name.endswith('add') else 'fms', *(self.float(x, lets) for x in args[1:4]))
        if name == 'bozo::fsqrt':
            return ('fsqrt', self.float(args[1], lets))
        ps2 = {'bozo::ps2f::lt': 'flt', 'bozo::ps2f::le': 'fle', 'bozo::ps2f::eq': 'feq', 'bozo::ps2f::min': 'fmin', 'bozo::ps2f::max': 'fmax'}
        if name in ps2:
            return (ps2[name], self.float(args[0], lets), self.float(args[1], lets))
        if name == 'bozo::ps2f::fromInt':
            return ('i2f', v.make('bits', self.float(args[0], lets)))
        if name == 'bozo::ps2f::toInt':
            return v.make('asf', ('f2i', self.float(args[0], lets)))
        raise Unsupported(name.split('::')[-1])

    def float(self, e, lets):
        x = self.value(e, lets)
        return x if self.v.is_float(x) else self.v.make('asf', x)


def walk_names(values, x):
    """Every argument, local and join an expression reaches."""
    seen, todo = set(), [x]
    while todo:
        x = todo.pop()
        if x[0] == 'v':
            if x[1] not in seen:
                seen.add(x[1])
                if x[1] in values.defs:
                    todo.append(values.defs[x[1]])
        elif x[0] not in ('k', 'kf', 'kq'):
            todo += [y for y in x[1:] if isinstance(y, tuple)]
    return seen


def walk_shallow(x):
    if x[0] == 'v':
        yield x[1]
    elif x[0] not in ('k', 'kf', 'kq'):
        for y in x[1:]:
            if isinstance(y, tuple):
                yield from walk_shallow(y)


# --- C++ ----------------------------------------------------------------------------------------------------------

CPP = {'i8': 'I8', 'u8': 'U8', 'i16': 'I16', 'u16': 'U16', 'i32': 'I32', 'u32': 'U32', 'f32': 'F32', 'i64': 'I64', 'q128': 'Q128'}


class Writer:
    def __init__(self, clean, results):
        self.c, self.v, self.results = clean, clean.v, results
        self.names, self.uses = {}, collections.Counter()
        self.result = self.pick_result()
        self.exits()
        self.prune()
        self.place()
        self.locals = 0

    # What the routine gives back: v0 or f0, when every way out sets it.
    def pick_result(self):
        outs = [self.c.out[b.n] for b in self.c.order if b.end[0] == 'ret']
        for s in outs:
            for reg in KEPT:
                if reg in s and s[reg] != ('v', reg):
                    raise Unsupported('leaves ' + reg + ' changed')
            for reg in s:
                if reg[0] == 'f' and reg[1:].isdigit() and int(reg[1:]) >= 20 and s[reg] != ('v', reg):
                    raise Unsupported('leaves ' + reg + ' changed')

        def given(reg):
            some = [s.get(reg) for s in outs]
            return 'none' if all(x is None and reg not in s for x, s in zip(some, outs)) else 'all' if all(x is not None for x in some) else 'part'
        got = {r: given(r) for r in ('v0', 'f0')}
        want = self.results(got)
        if want and got[want] != 'all':
            raise Unsupported('a result only some paths set')
        return want

    def wrote(self):
        """The registers the draft sets: a mask of the integer ones (bit 0 HI and LO, 26 the accumulator, 27 the C flag)
        and of the float ones."""
        ints = floats = 0
        for state in self.c.out.values():
            for reg, x in state.items():
                if reg.startswith(('slot', 'let')) or x == ('v', reg):
                    continue
                if reg in ('hi', 'lo'):
                    ints |= 1
                elif reg == 'acc':
                    ints |= 1 << 26
                elif reg == 'fc':
                    ints |= 1 << 27
                elif reg in NUMBER:
                    ints |= 1 << NUMBER[reg]
                elif reg[0] == 'f' and reg[1:].isdigit():
                    floats |= 1 << int(reg[1:])
                else:
                    raise Unsupported('sets ' + reg)
        return ints, floats

    def exits(self):
        self.ret = {}
        for b in self.c.order:
            if b.end[0] == 'ret':
                self.ret[b.n] = self.c.out[b.n][self.result] if self.result else None

    def roots(self, b):
        """The values block b uses, in order: its statements', its condition, its result."""
        for s in self.c.stmts[b.n]:
            if s[0] == 'store':
                yield s, (s[2], s[3])
            elif s[0] == 'call':
                yield s, tuple(x for _, x in s[3])
        if b.n in self.c.cond:
            yield 'cond', (self.c.cond[b.n],)
        if b.end[0] == 'ret' and self.ret[b.n] is not None:
            yield 'ret', (self.ret[b.n],)

    # Definitions and joins nothing reads go.
    def prune(self):
        live, todo = set(), []

        def need(x):
            if x[0] == 'v':
                if x[1] not in live:
                    live.add(x[1])
                    todo.append(x[1])
            elif x[0] not in ('k', 'kf', 'kq'):
                for y in x[1:]:
                    if isinstance(y, tuple):
                        need(y)
        for b in self.c.order:
            for _, xs in self.roots(b):
                for x in xs:
                    need(x)
        while todo:
            n = todo.pop()
            if n in self.v.defs:
                need(self.v.defs[n])
            for x in self.v.joins.get(n, ()):
                if x is None:
                    raise Unsupported('reads a register only some paths set')
                need(x)
        self.live = live
        for n in live:
            if n not in self.v.defs and n not in self.v.joins and n not in self.v.calls:
                ok = n in INT_ARGS or (n[0] == 'f' and n[1:].isdigit() and 12 <= int(n[1:]) < 20)
                if not ok:
                    raise Unsupported('reads ' + n + ' on entry')
        for b in self.c.order:
            self.c.stmts[b.n] = [s for s in self.c.stmts[b.n] if s[0] != 'def' or s[1] in live]
            if b.n in self.c.joined:
                self.c.joined[b.n] = [j for j in self.c.joined[b.n] if j[0] in live]

    # Which definitions are written in place: a single use, in the same block, with no write to memory between a read
    # and its use. The rest become locals.
    def place(self):
        uses, home = collections.Counter(), {}

        def count(x, where):
            if x[0] == 'v':
                uses[x[1]] += 1
                home.setdefault(x[1], []).append(where)
            elif x[0] not in ('k', 'kf', 'kq'):
                for y in x[1:]:
                    if isinstance(y, tuple):
                        count(y, where)
        at = {}
        self.join_uses = collections.Counter()
        for b in self.c.order:
            for i, s in enumerate(self.c.stmts[b.n]):
                if s[0] == 'def':
                    at[s[1]] = (b.n, i)
        for b in self.c.order:
            code = self.c.stmts[b.n]
            for i, s in enumerate(code):
                if s[0] == 'call':
                    for _, x in s[3]:
                        count(x, (b.n, i, None))
                elif s[0] == 'def':
                    count(self.v.defs[s[1]], (b.n, i, s[1]))
                else:
                    count(s[2], (b.n, i, None))
                    count(s[3], (b.n, i, None))
            if b.n in self.c.cond:
                count(self.c.cond[b.n], (b.n, len(code), None))
            if b.end[0] == 'ret' and self.ret[b.n] is not None:
                count(self.ret[b.n], (b.n, len(code), None))
            for t in self.next(b):
                for name, got in self.c.joined.get(t.n, ()):
                    for p, x in zip(t.before, got):
                        if p is b:
                            count(x, (b.n, len(code), None))
        self.inline = set()

        def final(name, block, i):
            """Where a definition's text ends up: its own place, or its only use's."""
            while name in self.inline:
                w = home[name][0]
                block, i, name = w
                if name is None:
                    break
            return block, i
        for b in reversed(self.c.order):
            code = self.c.stmts[b.n]
            for i in range(len(code) - 1, -1, -1):
                if code[i][0] != 'def':
                    continue
                n = code[i][1]
                if uses[n] != 1:
                    continue
                ub, ui, user = home[n][0]
                if user is not None and user in self.inline:
                    ub, ui = final(user, ub, ui)
                x = self.v.defs[n]
                if ub != b.n:
                    continue
                if self.reads(x) and any(s[0] in ('store', 'call') for s in code[i + 1:ui]):
                    continue
                self.inline.add(n)

    def reads(self, x):
        if x[0] == 'load':
            return True
        if x[0] == 'v':
            return x[1] in self.inline and self.reads(self.v.defs[x[1]])
        return x[0] not in ('k', 'kf', 'kq') and any(isinstance(y, tuple) and self.reads(y) for y in x[1:])

    @staticmethod
    def next(b):
        return b.end[1:] if b.end[0] == 'go' else b.end[2:] if b.end[0] == 'if' else ()

    # --- expressions: (text, precedence, type) ---------------------------------------------------------------------

    def name(self, n):
        if n not in self.names:
            if n in INT_ARGS:
                self.names[n] = 'a' + str(INT_ARGS.index(n))
            elif n[0] == 'f' and n[1:].isdigit():
                self.names[n] = 'x' + str(int(n[1:]) - 12)
            else:
                self.locals += 1
                self.names[n] = ('r' if self.v.is_float(('v', n)) else 'v') + str(self.locals)
        return self.names[n]

    def type_of(self, n):
        if self.v.is_float(('v', n)):
            return 'f32'
        if self.v.is_quad(('v', n)):
            return 'q128'
        return 'i32' if self.v.word(('v', n)) else 'i64'

    def number(self, n):
        if n > 0x7fffffff or n < -(1 << 31):
            return (f'i64({hex(n & M64)}ull)', 16, 'i64')
        if -1024 <= n <= 1024:
            return str(n), 16 if n >= 0 else 14, 'i32'
        return (hex(n) if n > 0 else f'-{hex(-n)}'), 16 if n > 0 else 14, 'i32'

    @staticmethod
    def wrap(x, need):
        return x[0] if x[1] >= need else f'({x[0]})'

    def as_type(self, x, want):
        """The expression converted to i32 / u32 / i64 (its value a register's: words sign-extend)."""
        e = self.expr(x)
        if e[2] == want:
            return e
        if want == 'u32' and x[0] == 'k' and x[1] >= 0:
            return e[0] + 'u' if not e[0].startswith('i64') else f'u32({e[0]})', 16, 'u32'
        if want in ('i32', 'i64') and e[2] in ('bool', 'i8', 'u8', 'i16', 'u16'):
            return e
        if want == 'i32':
            return f'i32({e[0]})', 16, 'i32'
        if want == 'u32':
            return f'u32({e[0]})', 16, 'u32'
        if want == 'i64' and e[2] == 'i32':
            return f'i64({e[0]})', 16, 'i64'
        if want == 'i64' and e[2] == 'u32':       # a word kept as unsigned: sign-extended as the register has it
            return f'i64(i32({e[0]}))', 16, 'i64'
        raise Unsupported(f'converts {e[2]} to {want}')

    def two(self, a, op, b, p, t):
        return f'{self.wrap(a, 13 if p == 11 else p)} {op} {self.wrap(b, 13 if p == 11 else p + 1)}', p, t

    def place_text(self, x):
        x = self.v.low(x)
        y = x
        if x[0] == 'v' and x[1] in self.inline and self.v.defs[x[1]][0] == 'add':
            y = self.v.defs[x[1]]
        if y[0] == 'add' and y[2][0] == 'k' and y[2][1] < 0:
            return f'{self.wrap(self.as_type(y[1], "i32"), 12)} - {hex(-y[2][1])}'
        if y[0] == 'add' and y[2][0] == 'k':
            n = y[2][1]
            return f'{self.wrap(self.as_type(y[1], "i32"), 12)} + {n if n < 10 else hex(n)}'
        if y[0] == 'k':
            return hex(y[1] & 0xffffffff)
        return self.as_type(y, 'i32')[0]

    def expr(self, x):
        t = x[0]
        if t == 'k':
            return self.number(x[1])
        if t == 'kq':
            return 'q128{}', 16, 'q128'
        if t == 'kf':
            import struct
            f = struct.unpack('<f', struct.pack('<I', x[1]))[0]
            text = f'{f:.9g}'
            for digits in range(1, 10):
                s = f'{f:.{digits}g}'
                # (Past 3.4e38 the EE has numbers IEEE does not: by their bits.)
                if (x[1] >> 23) & 255 < 254 and struct.pack('<f', float(s)) == struct.pack('<I', x[1]):
                    text = s
                    break
            else:
                return f'f32::raw({hex(x[1])}u)', 16, 'f32'
            if x[1] == 0x80000000:
                text = '-0.0'
            if '.' not in text and 'e' not in text:
                text += '.0'
            return f'{text}f', 16 if text[0] != '-' else 14, 'f32'
        if t == 'v':
            if x[1] in self.inline:
                return self.expr(self.v.defs[x[1]])
            return self.name(x[1]), 16, self.type_of(x[1])
        if t == 'load':
            return f'{CPP[x[1]]}[{self.place_text(x[2])}]', 16, x[1]
        if t in ('add', 'sub', 'mul'):
            op, p = {'add': ('+', 12), 'sub': ('-', 12), 'mul': ('*', 13)}[t]
            b = x[2]
            if t == 'add' and b[0] == 'k' and b[1] < 0:
                op, b = '-', ('k', -b[1])
                if b[1] == 1 << 31:
                    return self.two(self.as_type(x[1], 'i32'), '+', ('i32(0x80000000u)', 16, 'i32'), 12, 'i32')
            return self.two(self.as_type(x[1], 'i32'), op, self.as_type(b, 'i32'), p, 'i32')
        if t == 'neg':
            return '-' + self.wrap(self.as_type(x[1], 'i32'), 15), 14, 'i32'
        if t in ('shl', 'sar'):
            return self.two(self.as_type(x[1], 'i32'), '<<' if t == 'shl' else '>>', self.shift(x[2], 31), 11, 'i32')
        if t == 'shr':
            r = self.two(self.as_type(x[1], 'u32'), '>>', self.shift(x[2], 31), 11, 'u32')
            return f'i32({r[0]})', 16, 'i32'
        if t in ('div', 'mod') and x[2][0] == 'k' and x[2][1] > 0:
            return self.two(self.as_type(x[1], 'i32'), '/' if t == 'div' else '%', self.expr(x[2]), 13, 'i32')
        if t in ('div', 'mod'):
            return f'{"divide" if t == "div" else "remainder"}({self.as_type(x[1], "i32")[0]}, {self.as_type(x[2], "i32")[0]})', 16, 'i32'
        if t in ('divu', 'modu'):
            return f'{"divideU" if t == "divu" else "remainderU"}({self.as_type(x[1], "u32")[0]}, {self.as_type(x[2], "u32")[0]})', 16, 'i32'
        if t in ('mulh', 'mulhu'):
            u = 'u32' if t == 'mulhu' else 'i32'
            return f'{t}({self.as_type(x[1], u)[0]}, {self.as_type(x[2], u)[0]})', 16, 'i32'
        if t in ('sx8', 'sx16', 'zx8', 'zx16'):
            to = ('i' if t[0] == 's' else 'u') + t[2:]
            return f'{to}({self.expr(x[1])[0]})', 16, to
        if t == 'sx32':
            return f'i32({self.expr(x[1])[0]})', 16, 'i32'
        if t == 'zx32':
            return f'i64({self.as_type(x[1], "u32")[0]})', 16, 'i64'
        if t in ('add64', 'sub64'):
            return self.two(self.as_type(x[1], 'i64'), '+' if t == 'add64' else '-', self.as_type(x[2], 'i64'), 12, 'i64')
        if t in ('shl64', 'sar64'):
            a = self.as_type(x[1], 'i64')
            if a[2] != 'i64':
                a = (f'i64({a[0]})', 16, 'i64')
            return self.two(a, '<<' if t == 'shl64' else '>>', self.shift(x[2], 63), 11, 'i64')
        if t == 'shr64':
            a = self.as_type(x[1], 'i64')
            return f'i64(u64({a[0]}) >> {self.wrap(self.shift(x[2], 63), 12)})', 16, 'i64'
        if t in ('and', 'or', 'xor'):
            op, p = {'and': ('&', 8), 'xor': ('^', 7), 'or': ('|', 6)}[t]
            if t == 'xor' and x[2] == ('k', -1):
                a = self.as_type(x[1], 'i32' if self.v.word(x[1]) else 'i64')
                return '~' + self.wrap(a, 15), 14, a[2] if a[2] == 'i64' else 'i32'
            w = 'i32' if self.v.word(x[1]) and self.v.word(x[2]) else 'i64'
            if w == 'i64' and t == 'and' and x[2][0] == 'k' and 0 <= x[2][1] < 1 << 31:
                a = self.as_type(x[1], 'i64')
                return self.two((f'i32({a[0]})', 16, 'i32'), '&', self.expr(x[2]), 8, 'i32')
            a, b = self.as_type(x[1], w), self.as_type(x[2], w)
            if t == 'and' and x[2][0] == 'k' and -(1 << 31) <= x[2][1] < 0:
                b = (f'~{hex(~x[2][1])}', 15, 'i32')
            # C++ gives & ^ | a lower precedence than it reads: always in parentheses inside anything.
            return f'{self.wrap(a, p if t == x[1][0] else 13)} {op} {self.wrap(b, 13)}', p, w if w == 'i64' else 'i32'
        if t in ('eq', 'ne', 'lt', 'le', 'ltu', 'leu'):
            op = {'eq': '==', 'ne': '!=', 'lt': '<', 'le': '<=', 'ltu': '<', 'leu': '<='}[t]
            both = self.v.word(x[1]) and self.v.word(x[2])
            w = 'i32' if both else 'i64'
            if t.endswith('u'):
                a, b = self.as_type(x[1], w), self.as_type(x[2], w)
                small = all(self.v.bits(y) is not None for y in x[1:])
                if not small:
                    if both:
                        a, b = self.as_type(x[1], 'u32'), self.as_type(x[2], 'u32')
                    else:
                        a, b = (f'u64({a[0]})', 16, 'u64'), (f'u64({b[0]})', 16, 'u64')
            else:
                a, b = self.as_type(x[1], w), self.as_type(x[2], w)
            if x[1][0] == 'k' and op in ('<', '<='):
                a, b, op = b, a, op.replace('<', '>')
            return f'{self.wrap(a, 11)} {op} {self.wrap(b, 11)}', 9, 'bool'
        if t in ('feq', 'flt', 'fle'):
            op, a, b = {'feq': '==', 'flt': '<', 'fle': '<='}[t], *self.floats(x[1], x[2])
            if x[1][0] == 'kf' and op != '==':
                a, b, op = b, a, op.replace('<', '>')
            return f'{self.wrap(a, 11)} {op} {self.wrap(b, 11)}', 9, 'bool'
        if t == 'not':
            return '!' + self.wrap(self.expr(x[1]), 15), 14, 'bool'
        if t in ('land', 'lor'):
            p = 5 if t == 'land' else 4
            return f'{self.wrap(self.expr(x[1]), 5)} {"&&" if t == "land" else "||"} {self.wrap(self.expr(x[2]), 5)}', p if False else 4, 'bool'
        if t == 'sel':
            c = self.expr(x[1])
            if self.v.is_float(x[2]):
                w, a, b = 'f32', self.expr(x[2]), self.expr(x[3])
            else:
                w = 'i32' if self.v.word(x[2]) and self.v.word(x[3]) else 'i64'
                a, b = self.as_type(x[2], w), self.as_type(x[3], w)
                if w == 'i64':
                    a, b = ((y if y[2] == 'i64' else (f'i64({y[0]})', 16, 'i64')) for y in (a, b))
            return f'{self.wrap(c, 5)} ? {self.wrap(a, 5)} : {self.wrap(b, 5)}', 3, w
        if t in ('fadd', 'fsub', 'fmul', 'fdiv'):
            op, p = {'fadd': ('+', 12), 'fsub': ('-', 12), 'fmul': ('*', 13), 'fdiv': ('/', 13)}[t]
            a, b = self.floats(x[1], x[2])
            return self.two(a, op, b, p, 'f32')
        if t in ('fma', 'fms', 'fsqrt', 'frsqrt', 'fmin', 'fmax', 'fabs'):
            fn = {'fma': 'madd', 'fms': 'msub', 'fsqrt': 'sqrt', 'frsqrt': 'rsqrt', 'fmin': 'min', 'fmax': 'max', 'fabs': 'abs'}[t]
            return f'{fn}({", ".join(self.expr(y)[0] for y in x[1:])})', 16, 'f32'
        if t == 'fneg':
            return '-' + self.wrap(self.expr(x[1]), 15), 14, 'f32'
        if t == 'i2f':
            return f'toFloat({self.as_type(x[1], "i32")[0]})', 16, 'f32'
        if t == 'f2i':
            return f'toInt({self.expr(x[1])[0]})', 16, 'i32'
        if t == 'bits':
            return f'bitsOf({self.expr(x[1])[0]})', 16, 'i32'
        if t == 'asf':
            return f'f32::raw({self.as_type(x[1], "u32")[0]})', 16, 'f32'
        raise Unsupported('writes ' + t)

    def floats(self, x, y):
        a, b = self.expr(x), self.expr(y)
        if x[0] == y[0] == 'kf' and not a[0].startswith('f32'):
            a = (f'f32({a[0]})', 16, 'f32')
        return a, b

    def shift(self, x, mask):
        if x[0] == 'k':
            return str(x[1] & mask), 16, 'i32'
        y = self.v.look(x)
        if y[0] == 'and' and y[2] == ('k', mask):
            return self.expr(x)
        return self.two(self.as_type(x, 'i32'), '&', (str(mask), 16, 'i32'), 8, 'i32')

    # --- statements ------------------------------------------------------------------------------------------------

    def write(self, symbol):
        c = self.c
        # The blocks after which every path has come together again (post-dominators; -1: the end).
        # A way out that only gives back what each path brought: written as a return on each path.
        self.bare = {b.n for b in c.order if b.end[0] == 'ret' and self.ret[b.n] is not None and not c.stmts[b.n]
                     and c.joined.get(b.n) and all(('v', j[0]) == self.ret[b.n] for j in c.joined[b.n])}
        every = {b.n for b in c.order}
        after = {b.n: set(every) for b in c.order}
        again = True
        while again:
            again = False
            for b in reversed(c.order):
                sets = [after[t.n] | ({t.n} - self.bare) for t in self.next(b)]
                now = set.intersection(*sets) if sets else set()
                if now != after[b.n]:
                    after[b.n], again = now, True
        # The nearest: the one every other lies after.
        self.meet = {n: next((m for m in s if m != n and len(after[m] - {m}) == len(s - {n, m})), None) if s else None
                     for n, s in after.items()}
        self.loop = None
        self.spins()
        self.lines, self.budget = [], 4 * len(c.order) + 8
        self.blocks = {b.n: b for b in c.order}
        self.declared = set()
        self.hoist()
        self.body(c.order[0], None, 1)
        while self.lines and self.lines[-1].strip() == 'return;':
            self.lines.pop()
        self.tidy()
        self.scopes()
        ints = [i for i, r in enumerate(INT_ARGS) if r in self.live]
        floats = [i for i in range(8) if f'f{12 + i}' in self.live]
        args = []
        for i in range(max(ints) + 1 if ints else 0):
            t = 'i64' if INT_ARGS[i] in self.v.wide else 'i32'
            args.append(f'{t} a{i}' if i in ints else f'{t}')
        for i in range(max(floats) + 1 if floats else 0):
            args.append(f'f32 x{i}' if i in floats else 'f32')
        self.args = args
        r = 'void'
        if self.result:
            r = 'f32' if self.result == 'f0' else self.result_type()
        self.returns = r
        return f'{r} {symbol}({", ".join(args)})\n{{\n' + ''.join(x + '\n' for x in self.lines) + '}\n'

    def scopes(self):
        """A local used outside the block that declares it is declared at the top instead."""
        def indent(x):
            return len(x) - len(x.lstrip())
        given = collections.defaultdict(list)       # name -> (line, end of its block, the match)
        for g, x in enumerate(self.lines):
            m = re.match(r' *(const )?(i32|i64|f32|q128) (\w+)( = |;)', x)
            if m:
                end = next((i for i in range(g + 1, len(self.lines)) if indent(self.lines[i]) < indent(x)), len(self.lines))
                given[m.group(3)].append((g, end, m))
        used = collections.defaultdict(list)
        for i, x in enumerate(self.lines):
            for w in set(re.findall(r'\b[vr]\d+\b', x)):
                used[w].append(i)
        top = []
        for name, places in given.items():
            if all(any(g <= i < end for g, end, _ in places) for i in used[name]):
                continue
            top.append(f'    {places[0][2].group(2)} {name};')
            for g, _, m in places:
                x = self.lines[g]
                self.lines[g] = ' ' * indent(x) + x[m.end(2) + 1:] if m.group(4) == ' = ' else ''
        self.lines = top + [x for x in self.lines if x]

    def tidy(self):
        """A join set and given back at once is given back; one set in a single place is declared there."""
        out, lines = [], self.lines
        joins = {self.names[n] for n in self.v.joins if n in self.names}
        i = 0
        while i < len(lines):
            m = re.match(r'( *)(\w+) = (.*);$', lines[i])
            if m and m.group(2) in joins and i + 1 < len(lines) and lines[i + 1] == f'{m.group(1)}return {m.group(2)};':
                e = m.group(3)
                if self.returns_bool() and e in ('0', '1'):
                    e = 'true' if e == '1' else 'false'
                out.append(f'{m.group(1)}return {e};')
                i += 2
                continue
            out.append(lines[i])
            i += 1
        for name in joins:
            given = [i for i, x in enumerate(out) if re.match(rf' *(i32|i64|f32|q128) {name};$', x)]
            if not given:
                continue
            g = given[0]
            rest = [i for i, x in enumerate(out) if i != g and re.search(rf'\b{name}\b', x)]
            if not rest:
                del out[g]
                continue
            sets = [i for i in rest if out[i].strip().startswith(name + ' = ')]
            indent = len(out[g]) - len(out[g].lstrip())
            if len(sets) == 1 and sets[0] == rest[0] and out[sets[0]].startswith(' ' * indent + name):
                kind = out[g].split()[0]
                out[sets[0]] = ' ' * indent + f'const {kind} ' + out[sets[0]].strip()
                del out[g]
        self.lines = out

    def returns_bool(self):
        return self.result == 'v0' and self.result_type() == 'bool'

    def result_type(self):
        values = [x for x in self.ret.values()]
        if any(self.v.is_float(x) for x in values):
            raise Unsupported('a float left in v0')
        if not all(self.v.word(x) for x in values):
            return 'i64'
        if all(self.v.look(x)[0] in BOOL or (x[0] == 'k' and x[1] in (0, 1)) for x in values) and any(self.v.look(x)[0] in BOOL for x in values):
            return 'bool'
        return 'i32'

    def say(self, depth, text):
        self.lines.append('    ' * depth + text)

    def spins(self):
        """A loop that waits for something else to change what it reads (an interrupt, another thread)."""
        for h, inside in self.c.r.loops.items():
            stores = any(s[0] in ('store', 'call') for n in inside for s in self.c.stmts.get(n, ()))
            if not stores and not self.c.joined.get(h):
                raise Unsupported('a loop that waits')

    def hoist(self):
        """Locals set in a loop and read after it: declared at the top."""
        home, reads = {}, collections.defaultdict(set)

        def note(x, n):
            for name in walk_shallow(x):
                reads[name].add(n)
                if name in self.inline:
                    note(self.v.defs[name], n)
        for b in self.c.order:
            for s in self.c.stmts[b.n]:
                if s[0] == 'def':
                    home[s[1]] = b.n
                    if s[1] not in self.inline:
                        note(self.v.defs[s[1]], b.n)
                elif s[0] == 'call':
                    if s[1]:
                        home[s[1]] = b.n
                    for _, x in s[3]:
                        note(x, b.n)
                else:
                    note(s[2], b.n)
                    note(s[3], b.n)
            for name, got in self.c.joined.get(b.n, ()):
                home[name] = b.n
                for p, x in zip(b.before, got):
                    note(x, p.n)
            if b.n in self.c.cond:
                note(self.c.cond[b.n], b.n)
            if b.end[0] == 'ret' and self.ret[b.n] is not None:
                note(self.ret[b.n], b.n)
        self.top = set()
        for name, n in home.items():
            if name in self.inline:
                continue
            for h, inside in self.c.r.loops.items():
                if n in inside and any(u not in inside for u in reads[name]) and (n != h or name not in self.v.joins):
                    self.top.add(name)
        for h in self.c.r.loops:
            b = self.blocks[h]
            if sum((p.n, h) not in self.c.r.back for p in b.before) > 1:
                self.top |= {j[0] for j in self.c.joined.get(h, ())}
        for name in sorted(self.top, key=lambda x: int(x[1:])):
            self.declared.add(name)
            self.say(1, f'{self.type_of(name)} {self.name(name)};')

    def statements(self, b, depth):
        for s in self.c.stmts[b.n]:
            if s[0] == 'store':
                self.write_store(s, depth)
            elif s[0] == 'call':
                args = ['0' if t is None else self.expr(x)[0] if t == 'f32' else self.as_type(x, t)[0] for t, x in s[3]]
                text = f'{s[2]}({", ".join(args)});'
                if s[1] in self.live:
                    text = f'{self.name(s[1])} = {text}'
                    if s[1] not in self.top:
                        text = f'const {self.type_of(s[1])} {text}'
                self.say(depth, text)
            elif s[1] not in self.inline:
                t, x = self.type_of(s[1]), self.v.defs[s[1]]
                e = self.expr(x)
                self.say(depth, f'{self.name(s[1])} = {e[0]};' if s[1] in self.top else f'const {t} {self.name(s[1])} = {e[0]};')

    def left(self, b, t, depth):
        """The way from b to t when it leaves what is being written: a return, or the loop's break or continue."""
        if t.n in self.bare:
            self.give_from(b, t, depth)
            return True
        if self.loop and t.n in self.loop:
            self.edge(b, t, depth)
            self.say(depth, 'continue;' if t.n == self.loop[0] else 'break;')
            return True
        return False

    def body(self, b, stop, depth, top=False):
        """Block b and what follows it, up to (not into) block `stop`. False when no path gets to `stop`."""
        while stop is None or b.n != stop:
            self.budget -= 1
            if self.budget < 0:
                raise Unsupported('tangled jumps')
            if b.n in self.c.r.loops and not top:
                b = self.write_loop(b, depth)
                if b is None:
                    return False
                if self.loop and b.n in self.loop:
                    self.say(depth, 'continue;' if b.n == self.loop[0] else 'break;')
                    return False
                continue
            top = False
            self.statements(b, depth)
            if b.end[0] == 'ret':
                self.give(self.ret[b.n], depth)
                return False
            if b.end[0] == 'go':
                if self.left(b, b.end[1], depth):
                    return False
                self.edge(b, b.end[1], depth)
                b = b.end[1]
                continue
            meet = self.meet[b.n]
            if self.loop and meet in self.loop:
                meet = None
            c, then, other = self.c.cond[b.n], b.end[2], b.end[3]
            self.declare(b, meet, depth)
            (tl, tf), (ol, of) = self.arm(b, then, meet, depth + 1), self.arm(b, other, meet, depth + 1)
            if not tl and not ol:
                b = self.blocks[meet]
                continue
            if tl and not ol:
                pass
            elif ol and not tl:
                c, tl, ol, tf, of = self.v.make('not', c), ol, [], of, tf
            elif (not of and tf) or (not of and not tf and len(ol) < len(tl)):
                c, tl, ol, tf, of = self.v.make('not', c), ol, tl, of, tf      # the short way out first
            if len(tl) == len(ol) == 1 and tf and of:
                x, y = tl[0].strip()[:-1].split(' = ', 1), ol[0].strip()[:-1].split(' = ', 1)
                if len(x) == len(y) == 2 and x[0] == y[0]:
                    text = f'{self.wrap(self.expr(c), 5)} ? {self.arm_text(x[1])} : {self.arm_text(y[1])}'
                    given = '    ' * depth + f'{self.kind_of(x[0])} {x[0]};'
                    if self.lines and self.lines[-1] == given:
                        self.lines[-1] = '    ' * depth + f'const {given.strip()[:-1]} = {text};'
                    else:
                        self.say(depth, f'{x[0]} = {text};')
                    b = self.blocks[meet]
                    continue
            x, y = (z[0].strip() if len(z) == 1 else '' for z in (tl, ol))
            if x.startswith('return ') and y.startswith('return '):
                self.say(depth, f'return {self.wrap(self.expr(c), 5)} ? {self.arm_text(x[7:-1])} : {self.arm_text(y[7:-1])};')
                return False
            self.say(depth, f'if({self.expr(c)[0]}){{')
            self.lines += tl
            if ol and not tf:
                self.say(depth, '}')
                self.lines += [x[4:] for x in ol]
            elif ol:
                self.say(depth, '}else{')
                self.lines += ol
                self.say(depth, '}')
            else:
                self.say(depth, '}')
            if not tf and not of or meet is None:
                return False
            b = self.blocks[meet]
        return True

    def write_loop(self, b, depth):
        """The loop whose top is b; the block after it, or None when every way out of it returns."""
        inside = self.c.r.loops[b.n]
        m = self.meet[b.n]
        while m is not None and m in inside:
            m = self.meet[m]
        if m is None:
            outs = [t for x in self.c.order if x.n in inside for t in self.next(x) if t.n not in inside and t.n not in self.bare]
            m = outs[0].n if outs else None
        for name, _ in self.c.joined.get(m, ()):          # what its ways out set is declared before it
            if name not in self.declared and m not in self.bare:
                self.declared.add(name)
                self.say(depth, f'{self.type_of(name)} {self.name(name)};')
        keep, self.lines, outer, self.loop = self.lines, [], self.loop, (b.n, m)
        self.body(b, None, depth + 1, top=True)
        got, self.lines, self.loop = self.lines, keep, outer
        ind = '    ' * (depth + 1)
        if got and got[-1] == ind + 'continue;':
            got.pop()
        head, tail = 'for(;;){', '}'
        t = re.match(r'if\((.*)\)\{$', got[0].strip()) if got else None
        if t and len(got) > 2 and got[1] == ind + '    break;' and got[2] == ind + '}':
            head = f'while({self.negated(t.group(1))}){{'
            got = got[3:]
        elif len(got) >= 3 and got[-3].startswith(ind + 'if(') and got[-2] == ind + '    break;' and got[-1] == ind + '}':
            # (A condition may read what the loop declares: only then is it left as it is.)
            c = got[-3].strip()[3:-2]
            mine = {x for y in got[:-3] for x in re.findall(r'(?:const )?(?:i32|i64|f32|q128) (\w+)(?: =|;)', y)}
            if not mine & set(re.findall(r'\w+', c)) and not any(x.strip() == 'continue;' for x in got):
                head, tail, got = 'do{', f'}}while({self.negated(c)});', got[:-3]
        self.say(depth, head)
        self.lines += got
        self.say(depth, tail)
        return self.blocks[m] if m is not None else None

    @staticmethod
    def negated(c):
        m = re.match(r'([^&|?()<>=!]+|[^&|?<>=!]*) (==|!=|<=|>=|<|>) ([^&|?<>=!]*)$', c)
        if m:
            turn = {'==': '!=', '!=': '==', '<': '>=', '>=': '<', '>': '<=', '<=': '>'}
            return f'{m.group(1)} {turn[m.group(2)]} {m.group(3)}'
        if c.startswith('!') and re.match(r'!\w+$', c):
            return c[1:]
        return f'!({c})'

    def give(self, x, depth):
        if x is None:
            self.say(depth, 'return;')
            return
        want = 'f32' if self.result == 'f0' else 'i32' if self.result_type() != 'i64' else 'i64'
        if want == 'f32':
            self.say(depth, f'return {self.expr(x)[0]};')
        elif self.result_type() == 'bool' and x[0] == 'k':
            self.say(depth, f'return {"true" if x[1] else "false"};')
        else:
            self.say(depth, f'return {self.as_type(x, want)[0]};')

    def give_from(self, b, t, depth):
        (_, got), = self.c.joined[t.n]
        ways = [x for p, x in zip(t.before, got) if p is b]
        if any(x != ways[0] for x in ways):
            raise Unsupported('two edges, one source')
        self.give(ways[0], depth)

    def arm(self, b, t, meet, depth):
        keep, self.lines, falls = self.lines, [], True
        if self.left(b, t, depth):
            falls = False
        else:
            self.edge(b, t, depth)
            if meet is None or t.n != meet:
                falls = self.body(t, meet, depth)
        got, self.lines = self.lines, keep
        return got, falls

    @staticmethod
    def arm_text(x):
        return f'({x})' if ' ? ' in x else x

    def kind_of(self, name):
        return next((self.type_of(n) for n, c in self.names.items() if c == name), '?')

    def declare(self, b, meet, depth):
        """The joins the two ways of b lead to, declared before it."""
        todo, seen = list(self.next(b)), set()
        while todo:
            t = todo.pop()
            if t.n in seen:
                continue
            seen.add(t.n)
            if t.n in self.c.r.loops:
                if meet is None or t.n != meet:      # (a loop's own values are declared at its top)
                    todo += [self.blocks[m] for n in self.c.r.loops[t.n] for m in [x.n for x in self.next(self.blocks[n])]
                             if m not in self.c.r.loops[t.n]]
                continue
            for name, _ in self.c.joined.get(t.n, ()):
                if name not in self.declared and t.n not in self.bare:
                    self.declared.add(name)
                    self.say(depth, f'{self.type_of(name)} {self.name(name)};')
            if meet is None or t.n != meet:
                todo += self.next(t)

    def edge(self, b, t, depth):
        """The joins of block t set as it is reached from b."""
        sets = []
        if t.n in self.c.joined and self.c.joined[t.n]:
            ways = [i for i, p in enumerate(t.before) if p is b]
            for name, got in self.c.joined[t.n]:
                x = got[ways[0]]
                if any(got[w] != x for w in ways):
                    raise Unsupported('two edges, one source')
                if x == ('v', name):
                    continue
                sets.append((name, x))
        # Set all at once: one that a later one still reads goes last, or through a copy when they read each other.
        order, rest = [], list(sets)
        while rest:
            free = [z for z in rest if not any(z[0] in self.names_in(y) for n, y in rest if n != z[0])]
            if not free:
                raise Unsupported('joins that read each other')
            order += free
            rest = [z for z in rest if z not in free]
        for name, x in order:
            t_ = self.type_of(name)
            e = self.expr(x) if t_ in ('f32', 'q128') else self.as_type(x, t_)
            if name not in self.declared and t.n in self.c.r.loops:
                self.declared.add(name)
                self.say(depth, f'{t_} {self.name(name)} = {e[0]};')
            else:
                self.say(depth, f'{self.name(name)} = {e[0]};')

    def names_in(self, x):
        return walk_names(self.v, x)

    def write_store(self, s, depth):
        _, kind, a, x = s
        self.say(depth, f'{CPP[kind]}[{self.place_text(a)}] = {self.stored(kind, x)};')

    def stored(self, kind, x):
        if kind in ('f32', 'q128'):
            return self.expr(x)[0]
        if kind == 'i64':
            return self.as_type(x, 'i64')[0]
        e = self.expr(x)
        return e[0]


def widen(clean):
    """The integer arguments used at 64 bits (kept as i64)."""
    wide = set()

    def go(x, full):
        if x[0] == 'v':
            if x[1] in INT_ARGS and full:
                wide.add(x[1])
        elif x[0] not in ('k', 'kf', 'kq'):
            deep = x[0] in ('shr64', 'sar64', 'add64', 'sub64', 'shl64')
            for y in x[1:]:
                if isinstance(y, tuple):
                    go(y, deep)
    for x in clean.v.defs.values():
        go(x, False)
    for code in clean.stmts.values():
        for s in code:
            if s[0] == 'store':
                go(s[3], s[1] == 'i64')
            elif s[0] == 'call':
                for t, x in s[3]:
                    go(x, t == 'i64')
    return wide


HEAD = re.compile(r'^VP2S_(ROUTINE|ROUTINE_GUARD_AT|RESUMABLE|RESUMABLE_GUARD_AT)\(0x([0-9a-f]+),"([^"]*)",(.*)\)$')


def drafts(paths):
    """(file, module, address, macro, header arguments, body, whether a second guard follows)"""
    files = []
    for p in map(Path, paths):
        files += sorted(p.glob('*.cpp')) if p.is_dir() else [p]
    for f in files:
        lines, i, module = f.read_text(encoding='utf-8').split('\n'), 0, ''
        while i < len(lines):
            m = re.match(r'^// (\S+) \((\S+) ([0-9a-f]+)\): lifted by', lines[i])
            if m:
                module = m.group(2)
            m = HEAD.match(lines[i])
            i += 1
            if not m or lines[i] != '{':
                continue
            j = lines.index('}', i)
            guard2 = next((x for x in lines[j + 1:j + 3] if x.startswith('VP2S_GUARD2')), '')
            yield f, module, m.group(2), m.group(1), m.group(3), m.group(4), '\n'.join(lines[i + 1:j]), guard2
            i = j


IMAGE_CALL = re.compile(r'call\.(guest|direct|runOn)\(')


class Callers:
    """Which results (v0, f0) some caller reads, routine by routine: from every draft's code after its calls, passed on
    by routines that end in a call or give a callee's result back. A routine reached through a pointer is read as its
    method slot's callers read it; one whose address is kept some other way, or named in the port, counts as read.
    The other temporaries too: the compiler, which sees both routines, keeps values in the ones a callee leaves alone,
    and may read one the callee set (`live` then names it: such a callee cannot be written as a plain function)."""

    def __init__(self, items, images, port):
        self.kept = set()
        self.live = collections.defaultdict(set)      # address -> {'v0', 'f0'}
        self.slots = collections.defaultdict(set)     # method table offset -> {...}
        self.exits, self.passes = collections.defaultdict(set), collections.defaultdict(set)
        known = {int(i[2], 16) for i in items}
        self.unread, self.flows = 0, []
        # What a call leaves changed: the temporaries it or anything it calls sets, over every routine at the address.
        texts, calls, away = collections.defaultdict(list), collections.defaultdict(set), set()
        for i in items:
            a = int(i[2], 16)
            texts[a].append(self.sets_in(i[6]))
            calls[a] |= {int(t, 16) for t in re.findall(r'call\.(?:guest|direct|runOn)\(0x([0-9a-f]+)', i[6])}
            if re.search(r'call\.(?:guest|direct|runOn|jump)\((?!0x)|syscall|call\.native', i[6]):
                away.add(a)
        self.sets = {a: set.union(*x) for a, x in texts.items()}
        again = True
        while again:
            again = False
            for a in self.sets:
                now = set(TEMPS) if a in away or any(t not in self.sets for t in calls[a]) else \
                    self.sets[a].union(*(self.sets[t] for t in calls[a]))
                if now != self.sets[a]:
                    self.sets[a], again = now, True
        self.wants = collections.defaultdict(set)     # address -> the temporaries read on entry
        for i in items:
            self.scan(int(i[2], 16), i[6])
        users = collections.defaultdict(set)
        for n, (_, _, flow) in enumerate(self.flows):
            for ops in flow.values():
                for op in ops:
                    if op[0] in ('call', 'tail') and isinstance(op[1], int):
                        users[op[1]].add(n)
        todo = set(range(len(self.flows)))
        while todo:
            address, r, flow = self.flows[todo.pop()]
            got = {x[1] for x in self.live_in(address, r, flow, None) if x[0] == 'here'}
            if not got <= self.wants[address]:
                self.wants[address] |= got
                todo |= users[address]
        for address, r, flow in self.flows:
            found = {}
            self.live_in(address, r, flow, found)
            for key, marks in found.values():
                for where, reg in marks:
                    if where == 'here':
                        if isinstance(key, int):
                            self.live[key].add(reg)
                        elif reg in ('v0', 'f0'):
                            self.slots[key[1]].add(reg)
                    elif isinstance(key, int) or reg in ('v0', 'f0'):
                        self.passes[address].add((key, reg))
        # Methods: the images' words. A class is a table of two zero words then its methods.
        methods, kept = collections.defaultdict(set), set()
        for words in images:
            slot = None
            for a, w in words:
                if w == 0:
                    slot = 0 if slot is None or slot < 0 else slot
                if w in known:
                    if slot is not None:
                        pass
            run = 0      # words since the table's start; < 0 outside one
            zeros, at = 0, None
            for a, w in words:
                if w in known or (at is not None and 0x100000 <= w < 0x600000 and w % 4 == 0):
                    if at is None and zeros >= 2:
                        at = 8
                    if w in known:
                        (methods[w].add(at) if at is not None else kept.add(w))
                    if at is not None:
                        at += 4
                    zeros = 0
                elif w == 0:
                    if at is not None and zeros == 0:      # a pure method: a hole; two holes: the next table
                        at += 4
                    elif at is not None:
                        at = None
                    zeros += 1
                else:
                    at, zeros = None, 0
        for i in items:
            for n in re.findall(r'= 0x([0-9a-f]{6});', i[6]):
                if int(n, 16) in known:
                    kept.add(int(n, 16))
        for a in kept | (port & known):
            self.live[a] |= {'v0', 'f0'}
        self.methods, self.kept = methods, kept | (port & known)
        # Passed on: `target` is read when the routine that hands its result back is.
        for a, m in methods.items():
            for off in m:
                self.live[a] |= self.slots[off]
        again = True
        while again:
            again = False
            for a in list(self.passes):
                for key, reg in self.passes[a]:
                    if reg not in self.live[a]:
                        continue
                    if isinstance(key, int):
                        if reg not in self.live[key]:
                            self.live[key].add(reg)
                            again = True
                    elif reg not in self.slots[key[1]]:
                        self.slots[key[1]].add(reg)
                        for t, m in methods.items():
                            if key[1] in m:
                                self.live[t].add(reg)
                        again = True

    def scan(self, address, body):
        body = body.replace('VP2S_LIFTED_NAMES;', '')
        try:
            r = Routine('', self.plain(body))
        except (Unsupported, IndexError, TypeError):
            self.unread += 1
            for t in re.findall(r'call\.(?:guest|direct|runOn)\(0x([0-9a-f]+)', body):
                self.live[int(t, 16)] |= {'v0', 'f0'}
            for off in re.findall(r't9 = lw\(u32\(t9\) \+ (0x[0-9a-f]+|\d+)\)', body):
                self.slots[int(off, 0)] |= {'v0', 'f0'}
            return
        # Items: ('use', reg), ('set', reg), ('call', key), ('tail', key).
        flow, last = {}, {}
        for b in r.blocks:
            ops = []
            for s in b.code:
                self.statement(s, ops, last)
            if b.end and b.end[0] == 'if':
                self.walk(b.end[1], ops, last)
            flow[b.n] = ops
        self.flows.append((address, r, flow))

    @staticmethod
    def plain(body):
        """The text without what the parser has no form for and this does not need: VU0 lanes, declarations' types."""
        body = re.sub(r'LIFT_\w+', '', body)
        body = re.sub(r'ctx->vu0_\w+\[\d+\]\.\w+\[\d\]', '0', body)
        body = re.sub(r'\{\s*(?:[^{};]*\.ud?\[\d\]\s*;?\s*)\}\s*;', '0;', body)
        return re.sub(r'(?<!const )\b(?:bool|uint32_t|uint64_t|int32_t) (\w+)=', r'\1 = ', body)

    @staticmethod
    def sets_in(body):
        got = set(re.findall(r'(?<![\w.>])(at|v[01]|a[0-3]|t[0-9])\s*=(?!=)', body))
        got |= {'f' + n for n in re.findall(r'\bfu\[(\d+)\]\s*=(?!=)', body)}
        got |= {NAMES[int(n)] for n in re.findall(r'ctx->r\[(\d+)\]\.\w+(?:\[\d\])?\s*=(?!=)|call\.load128\([^;]*?,\s*(\d+)\)', body) for n in n if n}
        return got & TEMPS

    def live_in(self, address, r, flow, found):
        """Backwards: which temporaries are read before they are set again. What is live at the start; `found`: call ->
        (its key, what is live after it)."""
        into = {b.n: frozenset() for b in r.blocks}
        again = True
        while again:
            again = False
            for b in reversed(r.blocks):
                if b.end is None:
                    continue
                now = set()
                if b.end[0] == 'ret':
                    now = set(EXITS)
                for t in b.end[1:] if b.end[0] == 'go' else b.end[2:] if b.end[0] == 'if' else ():
                    now |= into[t.n]
                for k, op in reversed(list(enumerate(flow[b.n]))):
                    if op[0] == 'use':
                        now.add(('here', op[1]))
                    elif op[0] == 'set':
                        now = {x for x in now if x[1] != op[1]}
                    else:
                        if op[0] == 'tail':
                            now = set(EXITS)
                        if found is not None:
                            found.setdefault((b.n, k), (op[1], set()))[1].update(now)
                        changed = self.sets.get(op[1], TEMPS)
                        now = {x for x in now if x[1] not in changed}
                        now |= {('here', x) for x in self.wants.get(op[1], ())}
                if frozenset(now) != into[b.n]:
                    into[b.n] = frozenset(now)
                    again = True
        return into[r.blocks[0].n]

    def statement(self, s, ops, last):
        if s[0] == 'let':
            self.walk(s[2], ops, last)
        elif s[0] == 'set':
            self.walk(s[2], ops, last)
            to = s[1]
            if to[0] == 'id' and to[1] == 't9':
                e = s[2]
                last['t9'] = None
                if e[0] == 'call' and e[1] == 'lw' and e[2][0][0] == 'bin' and e[2][0][3][0] == 'n':
                    last['t9'] = e[2][0][3][1]
            if to[0] == 'id' and to[1] in TEMPS:
                ops.append(('set', to[1]))
            elif to[0] == 'index' and to[2][0] == 'n' and to[1] == 'fu':
                if to[2][1] < 20:
                    ops.append(('set', f'f{to[2][1]}'))
            elif to[0] == 'index' and to[2][0] == 'n' and to[1] == 'ctx->r':
                self.walk(to, ops, last)
        elif s[0] == 'do':
            self.walk(s[1], ops, last)

    def walk(self, e, ops, last):
        if e[0] == 'id':
            if e[1] in TEMPS:
                ops.append(('use', e[1]))
            elif e[1].startswith('ctx->r'):
                ops.append(('use', 'v0'))
        elif e[0] == 'index':
            if e[1] == 'fu':
                if e[2][0] == 'n' and e[2][1] < 20:
                    ops.append(('use', f'f{e[2][1]}'))
            elif e[1] == 'ctx->r' and e[2][0] == 'n' and NAMES[e[2][1]] in TEMPS:
                ops.append(('use', NAMES[e[2][1]]))
        elif e[0] == 'call':
            name = e[1]
            if name in ('call.guest', 'call.direct', 'call.runOn'):
                for x in e[2]:
                    if x[0] != 'n':
                        self.walk(x, ops, last)
                t = e[2][0]
                key = t[1] if t[0] == 'n' else ('slot', last.get('t9') if last.get('t9') is not None else -1)
                ops.append(('tail' if name == 'call.runOn' else 'call', key))
                return
            if name == 'lookUpBlock':
                ops += [('call', 0x1012b0)]
                return
            if name in ('call.save128', 'call.load128') and len(e[2]) == 2 and e[2][1][0] == 'n' and NAMES[e[2][1][1]] in TEMPS:
                ops.append(('use' if name == 'call.save128' else 'set', NAMES[e[2][1][1]]))
            if name in ('bozo_syscall', 'bozo_unimplemented', 'untranslated', 'call.native', 'call.jump'):
                pass
            for x in e[2]:
                self.walk(x, ops, last)
        elif e[0] not in ('n',):
            for x in e[1:]:
                if isinstance(x, tuple):
                    self.walk(x, ops, last)

    def check(self, address, w):
        """A cleaned routine leaves every temporary but its result as it was."""
        ints, floats = w.wrote()
        for reg in sorted(self.live.get(address, set()) - {w.result}):
            if (floats >> int(reg[1:]) & 1) if reg[0] == 'f' else (ints >> NUMBER[reg] & 1):
                raise Unsupported(f'a caller reads the {reg} it leaves')

    def result(self, address):
        live = self.live.get(address, set())

        def pick(got):
            want = [x for x in ('v0', 'f0') if x in live and got[x] == 'all']
            if len(want) == 2 and address in self.kept:
                raise Unsupported('two results, its address kept')
            if len(want) == 2:
                raise Unsupported('two results')
            if not want:
                part = [x for x in ('v0', 'f0') if x in live and got[x] == 'part']
                if part:
                    raise Unsupported('a result only some paths set')
                return None
            return want[0]
        return pick


def image_words(path):
    """(address, word) of an ELF's loaded segments."""
    import struct
    d = Path(path).read_bytes()
    at, n = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
    out = []
    for i in range(n):
        t, o, v, _, f, *_ = struct.unpack_from('<8I', d, at + 32 * i)
        if t == 1 and f:
            f &= ~3
            out += zip(range(v, v + f, 4), struct.unpack_from(f'<{f // 4}I', d, o))
    return out


class Residents:
    """A draft runs in every module whose code its guard words match (byte-for-byte copies share one). What it takes from
    another address must then be the same there too."""

    def __init__(self, images):
        self.images = {k: dict(v) for k, v in images.items()}

    def check(self, module, address, macro, rest, guard2, targets):
        if not targets:
            return
        number = [int(x.strip().rstrip('u'), 0) for x in rest.split(',') if re.match(r'\s*0[xX]?[0-9a-fA-F]*u?\s*$', x)]
        at, guard = number[:2] if macro.endswith('GUARD_AT') else (0, number[0])
        words = [(address + at, guard)] if guard or at else []
        m = re.match(r'VP2S_GUARD2\(\w+,(\w+),(\w+)\)', guard2)
        if m:
            words.append((address + int(m.group(1), 0), int(m.group(2).rstrip('u'), 0)))
        mine = self.images.get(module)
        if mine is None:
            raise Unsupported('written by hand: its module is not known')
        if any(mine.get(a) != w for a, w in words):
            raise SystemExit(f'{module} {address:x}: its guard does not match its own module')
        for name, image in self.images.items():
            if name == module or address not in image or any(image.get(a) != w for a, w in words):
                continue
            for t in targets:
                if t in mine and any(image.get(t + 4 * k) != mine.get(t + 4 * k) for k in range(64)):
                    raise Unsupported('a tail that is other code in another module')


def default_result(got):
    # Without the callers' side: v0 when every way out sets it, else f0. (Which is right only when one is set.)
    if got['v0'] == 'all' and got['f0'] == 'none':
        return 'v0'
    if got['f0'] == 'all' and got['v0'] == 'none':
        return 'f0'
    if got['v0'] == got['f0'] == 'none':
        return None
    raise Unsupported('a result: ' + '/'.join(got.values()))


CHECKPOINT = re.compile(r'if\(call\.checkpoint\([^;{}]*\)\)\{call\.left=true;return;\}')


CALL = re.compile(r'if\s*\(\s*call\.(?:guest|direct)\((0x[0-9a-f]+)\s*,\s*0x[0-9a-f]+\s*(?:,\s*\d+\s*)?\)\s*\)\s*(?:return;|\{\s*return;\s*\})')


def tidy_body(body):
    return CALL.sub(r'callTo(\1);', CHECKPOINT.sub('', body.replace('VP2S_LIFTED_NAMES;', '')))


def clean_one(body, symbol, results=default_result, tails=None, callees=None):
    body = tidy_body(body)
    if 'call.native' in body:
        raise Unsupported("the port's native site")
    c = Clean(Routine(symbol, body, tails, callees))
    wide = widen(c)
    if wide:
        c = Clean(Routine(symbol, body, tails, callees), wide)
    w = Writer(c, results)
    return w.write(symbol), w


Callee = collections.namedtuple('Callee', 'name params result returns ints floats frame')


def frame_of(w):
    return max([-at for at in w.c.frame_sizes] + [w.c.deep])


def callee(name, w):
    """What a caller needs of a cleaned routine."""
    params, ints, floats = [], 0, 0
    for a in w.args:
        kind, _, used = a.partition(' ')
        if kind == 'f32':
            params.append((f'f{12 + floats}', 'f32' if used else None))
            floats += 1
        else:
            params.append((INT_ARGS[ints], kind if used else None))
            ints += 1
    return Callee(name, params, w.result, w.returns, *w.wrote(), frame_of(w))


def registration(address, macro, rest, guard2, w, name):
    part = [x.strip() for x in rest.split(',')]          # [kind, result,] [guard at,] guard[, sites]
    part = part[2:] if macro.startswith('ROUTINE') else part
    at, guard = part[:2] if macro.endswith('GUARD_AT') else ('0', part[0])
    m = re.match(r'VP2S_GUARD2\(\w+,(\w+),(\w+)\)', guard2)
    second = (m.group(1), m.group(2)) if m else ('0', '0')
    frame = frame_of(w)
    ints, floats = w.wrote()
    return f'VP2S_CLEAN(0x{address},{at},{guard},{second[0]},{second[1]},0x{ints:x},0x{floats:x},{frame},{name})\n'


def write(out, good):
    out.mkdir(parents=True, exist_ok=True)
    files = collections.defaultdict(list)
    for g in good:
        files[g[0]].append(g)
    names = []
    for stem, items in sorted(files.items()):
        text = ('// Written by tools/vp2_decomp_clean.py from the drafts of the same name: plain C++.\n#include "decomp/clean.h"\n\n'
                f'namespace vp2s::decomp {{\nvoid linkClean_{stem}(){{}}\n}}\n\nnamespace vp2s::decomp::clean {{\n'
                + ''.join(sorted({d for g in items for d in g[7]})) + '\n'
                + '\n'.join(f'// {g[1] or "main"} {g[2]} {g[3]}\n{g[5]}{g[6]}' for g in items) + '}\n')
        put(out / f'{stem}.cpp', text)
        names.append(stem)
    put(out / 'links.cpp', '// Written by tools/vp2_decomp_clean.py.\nnamespace vp2s::decomp {\n'
        + ''.join(f'void linkClean_{n}();\n' for n in names) + 'void linkCleanRoutines(){'
        + ''.join(f'linkClean_{n}();' for n in names) + '}\n}\n')
    for old in out.glob('*.cpp'):
        if old.stem != 'links' and old.stem not in names:
            old.unlink()


def put(path, text):
    if not path.exists() or path.read_text(encoding='utf-8') != text:
        path.write_text(text, encoding='utf-8', newline='\n')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('drafts', nargs='+')
    p.add_argument('-o', '--out', type=Path)
    p.add_argument('--images', type=Path, help='the folder of main.elf and the modules (what callers read, method tables)')
    p.add_argument('--port', type=Path, default=Path(__file__).resolve().parent.parent / 'bozo')
    p.add_argument('--show', action='append', default=[])
    p.add_argument('--why', action='store_true')
    p.add_argument('--calls', action='store_true', help='with --why: the drafts that call too')
    p.add_argument('--sample', type=int, default=0)
    a = p.parse_args()
    why, good, examples = collections.Counter(), [], {}
    total = 0
    items = list(drafts(a.drafts))
    callers, port, replaced = None, set(), set()
    if a.images:
        for f in [*a.port.glob('*.cpp'), *a.port.glob('*.h'), *a.port.glob('decomp/*.h'), *a.port.glob('../port/*.cpp')]:
            port |= {int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]{6})\b', f.read_text(encoding='utf-8', errors='replace'))}
        for f in a.port.glob('decomp/*.cpp'):       # routines written by hand call by address too
            if not f.name.startswith('lifted'):
                port |= {int(x, 16) for x in re.findall(r'0x([0-9a-f]{6})\b', f.read_text(encoding='utf-8'))}
        # What the port runs in a routine's place, or wraps: a call to it must go through the call table. A routine the
        # port only calls, or has native instruction sites in (its draft says so: call.native), is called as any other.
        for f in [*a.port.glob('*.cpp'), a.port / 'decomp' / 'port_wraps.h']:
            replaced |= {int(x, 16) for x in re.findall(r'(?:setOverride\(|address==)0x([0-9a-f]{6})\b', f.read_text(encoding='utf-8', errors='replace'))}
        if not replaced:
            sys.exit('no override of the port found: the pattern no longer matches its source')
        images = {f.stem: image_words(f) for f in sorted(a.images.glob('*.elf'))}
        callers, residents = Callers(items, list(images.values()), port), Residents(images)
        if a.why:
            print('replaced by the port: ' + ' '.join(f'{x:x}' for x in sorted(replaced)))
            print(f'{callers.unread} drafts whose calls were not followed; slots read: '
                  f'{sum(bool(v) for v in callers.slots.values())} of {len(callers.slots)}')
    # Those the proof (VP2S_DECOMP_PROVE) never got to their end, mostly device registers: they stay drafts.
    listed = Path(__file__).with_name('vp2_clean_unproven.txt')
    unproven = set(listed.read_text(encoding='utf-8').splitlines()) if listed.exists() else set()
    at = collections.defaultdict(dict)       # address -> module -> its draft
    for i in items:
        at[int(i[2], 16)][i[1]] = i
    done, busy, told = {}, set(), {}

    def resolve(module, target):
        """The draft that runs when `module`'s code goes to `target`."""
        there = at.get(target, {})
        if module in there:
            return there[module]
        mine = residents.images.get(module, {}) if callers else {}
        if target in mine:       # a copy: listed under another module
            for m, i in there.items():
                if m in residents.images and all(residents.images[m].get(target + 4 * k) == mine.get(target + 4 * k) for k in range(64)):
                    return i
            return None
        return next(iter(there.values())) if len(there) == 1 else None

    def tails(module):
        def get(target):
            i = resolve(module, target)
            return tidy_body(i[6]) if i else None
        return get

    def callees(module):
        def get(target):
            i = resolve(module, target)
            if i is None:
                raise Unsupported('calls a routine with no draft')
            if target in replaced:
                raise Unsupported('calls a routine the port replaces')
            got = attempt(i)
            if isinstance(got, str):
                raise Unsupported('calls a draft')
            return got
        return get

    def attempt(item):
        """The routine cleaned, its callees first: a Callee, or why not."""
        f, module, address, macro, symbol, rest, body, guard2 = item
        key = (module, address)
        if key in done:
            return done[key]
        if key in busy:
            return 'calls itself'
        busy.add(key)
        name = f'fn_{module}_{address}'
        try:
            if f'{address} {symbol}' in unproven:
                raise Unsupported('not proven')
            if macro.startswith('RESUM') and re.search(r'call\.(?:jump|guest|direct)\((?!0x)', body):
                raise Unsupported('calls through a pointer')
            text, w = clean_one(body, name, callers.result(int(address, 16)) if callers else default_result, tails(module), callees(module))
            if callers:
                callers.check(int(address, 16), w)
                residents.check(module, int(address, 16), macro, rest, guard2, {*w.c.r.inlined, *w.c.called})
            called = [done[resolve(module, t)[1], resolve(module, t)[2]] for t in w.c.called]
            known = [f'{c.returns} {c.name}({", ".join(k or "i32" for _, k in c.params)});\n' for c in called]
            got = done[key] = callee(name, w)
            good.append((f.stem, module, address, symbol, name, text, registration(address, macro, rest, guard2, w, name), known))
        except Unsupported as e:
            got = done[key] = str(e)
            text = f'// {e}\n'
            if macro.startswith('ROUTINE') or a.calls:
                why[str(e)] += 1
                examples.setdefault(str(e), f'{module} {address}')
        busy.discard(key)
        told[key] = text
        return got
    sys.setrecursionlimit(20000)
    for item in items:
        if item[3].startswith('ROUTINE'):
            total += 1
        attempt(item)
        if item[2] in a.show:
            print(f'// {item[1]} {item[2]}\n{item[6]}\n----\n{told[item[1], item[2]]}')
    good.sort(key=lambda g: (g[0], g[2]))
    leaf = sum(at[int(g[2], 16)][g[1]][3].startswith('ROUTINE') for g in good)
    print(f'{len(good) - leaf} of {len(items) - total} drafts that call or loop with a stop are plain C++')
    print(f'{leaf} of {total} drafts that call nothing are plain C++')
    if a.why:
        for reason, n in why.most_common(60):
            print(f'{n:6} {reason}   ({examples[reason]})')
    if a.out:
        write(a.out, good)
    if a.sample:
        import random
        random.seed(a.sample)
        for g in random.sample(sorted((g for g in good if len(g[5]) > 300)), 12):
            print(g[5])
    return 0


if __name__ == '__main__':
    sys.exit(main())
