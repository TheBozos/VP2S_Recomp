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
import concurrent.futures
import functools
import hashlib
import heapq
import os
import pickle
import math
import re
import sys
import threading
import time
import traceback
from pathlib import Path

import vp2_vu0_programs
from vp2_clean_locals import float_constants, pointed_vectors, register_packets, stack_vectors, variables
from vp2_clean_names import Names

sys.setrecursionlimit(20000)
INT_ARGS = ['a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3']
NAMES = ('zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra').split()
NUMBER = {n: i for i, n in enumerate(NAMES)}
# How many arguments each of the kernel's calls reads (a0, a1 ...), by number (negative: the same one for handlers).
KERNEL = {n: k for k, calls in enumerate((
    (35, 36, 39, 40, 47, 50, 62, 107, 112, 120, 126, 127, 130),
    (4, 20, 21, 22, 23, 26, 27, 28, 29, 32, 33, 37, 38, 43, 44, 45, 46, 51, 52, 53, 54, 55, 56, 57, 58, 59, 64, 65, 66, 67, 68, 69,
     70, 73, 74, 75, 100, 104, 113, 118, 122),
    (13, 14, 15, 17, 19, 34, 41, 42, 48, 49, 61, 71, 72, 91, 115, 116, 119, 121, 123, 124),
    (2, 6, 90, 131),
    (7, 16, 18),
    (60, 86, 128))) for n in calls}


def kernel_reads(number):
    """The registers a call of the kernel reads; None when the call is not one known here."""
    count = KERNEL.get(abs(number)) if number is not None else None
    return None if count is None else INT_ARGS[:count]


ARGUMENTS = frozenset(INT_ARGS) | {f'f{n}' for n in range(12, 20)}
# Registers a routine seems to read unset, on a way it cannot take. Heap free (118230): from 1182c0, reached when the byte at
# [v1 + 8] + 5 is 0, on to 118308 only when that same byte, read again at 1182cc, is not.
# The library's functions with any number of arguments (printing): they save every register, and each caller sets as many as there
# are. What it does not set is none. They stay drafts.
VARIADIC = {a: frozenset(INT_ARGS[n:]) for a, n in ((0x12fbd0, 1), (0x133f30, 2), (0x133f70, 1), (0x134450, 3), (0x1344b8, 2), (0x139e10, 3),
                                                    (0x139ec8, 1), (0x139f48, 1))}
# A call of a member function by its pointer goes through here, whatever the function's arguments are: at most these are set for one.
BY_MEMBER_POINTER = 0x145870
VARIADIC[BY_MEMBER_POINTER] = frozenset(('a1', 'a2', 'a3', 'f12', 'f13', 'f14'))
NOT_READ = {0x118230: {'t0'}, **VARIADIC}
UNKNOWN = '?'       # among what a routine reads: something no one could tell
TEMPS = frozenset(['at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3'] + [f't{i}' for i in range(10)] + [f'f{i}' for i in range(20)])
# What is live, as a number with a bit for each (Callers.live_in): read here (HERE), or by who the routine returns to (AT_EXIT).
HERE = {x: 1 << k for k, x in enumerate(sorted(TEMPS | {UNKNOWN}))}
BOTH = {x: bit | bit << 64 for x, bit in HERE.items()}
AT_EXIT = sum(HERE[x] << 64 for x in TEMPS)


@functools.lru_cache(None)
def registers_in(bits):
    return frozenset(('here', x) for x, bit in HERE.items() if bits & bit) | frozenset(('exit', x) for x, bit in HERE.items() if bits & bit << 64)


KEPT = ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'gp', 'sp', 'fp', 'ra']
GPR = {'at', 'v0', 'v1', *INT_ARGS, 't4', 't5', 't6', 't7', 't8', 't9', 'k0', 'k1', *KEPT}
REGISTERS = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
             's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
M64 = (1 << 64) - 1
FLOATS = frozenset(f'f{n}' for n in range(32))
PER_FILE = 400


class Unsupported(Exception):
    pass


class NeedsFrame(Unsupported):
    """The routine's stack places cannot all be locals: written again with its frame in the game's memory."""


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
LEVEL = {op: n for n, ops in enumerate(BINARY) for op in ops}


class Parser:
    def __init__(self, text):
        self.t, self.i, self.target = tokens(text), 0, None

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
        a = self.unary()
        while True:
            op = self.t[self.i] if self.i < len(self.t) else None
            at = LEVEL.get(op, -1) if isinstance(op, str) else -1
            if at < level:
                return a
            self.i += 1
            a = ('bin', op, a, self.binary(at + 1))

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
        elif t == 'switch':
            self.next()
            self.want('(')
            on = self.expression()
            self.want(')')
            self.want('{')
            if on == ('id', 'call.resumedAt'):           # a run starts at the top
                while self.next() != '}':
                    pass
                return
            # A jump through a table: `target`, read just before, against each address it holds (the last without asking).
            if on != ('id', 'target') or self.target is None:
                raise Unsupported('a switch')
            cases = []
            while self.peek() == 'case':
                self.next()
                n = self.expression()
                for x in (':', 'goto'):
                    self.want(x)
                cases.append((n, self.next()))
                self.want(';')
            for x in ('default', ':'):
                self.want(x)
            if self.peek() == 'break':        # (then the call table: for no address the table holds, Residents.tables)
                rest = ('break', ';', '}', 'bozo_call_indirect', '(', 'rdram', ',', 'ctx', ',', 'rt', ',', 'target', ')', ';', 'return', ';')
            else:
                rest = ('std::abort', '(', ')', ';', '}')
            for x in rest:
                self.want(x)
            for n, to in cases[:-1]:
                out.append(('if', ('bin', '==', self.target, n), [('goto', to)], []))
            out.append(('goto', cases[-1][1]))
        elif t == 'const':
            self.next()
            self.next()
            name = self.next()
            self.want('=')
            out.append(('let', name, self.expression()))
            self.target = out[-1][2] if name == 'target' else None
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
# ('load', type, address)           memory; types 'spareI', 'spareF': a register handed over outside the calling
#                                   convention, its number the address
# add sub mul shl shr sar           32-bit, the result sign-extended (as addu, sll, srl, sra leave it)
# add64 sub64 shl64 shr64 sar64     64-bit
# and or xor                        64-bit (the same thing on sign-extended words)
# eq ne lt le ltu                   0 or 1
# sx8 sx16 sx32 zx8 zx16 zx32       extensions
# sel c a b                         a choice
# fadd fsub fmul fdiv fsqrt fmin fmax feq flt fle i2f f2i bits (float to its bits, sign-extended) flt32 (bits to float)

FLOAT = {'vlane', 'vdiv', 'vsqrt', 'vrsqrt', 'fadd', 'fsub', 'fmul', 'fdiv', 'fsqrt', 'fmin', 'fmax', 'i2f', 'asf', 'fneg', 'fabs', 'kf', 'fma', 'fms', 'frsqrt'}
WORD = {'add', 'sub', 'mul', 'shl', 'shr', 'sar', 'sx8', 'sx16', 'sx32', 'zx8', 'zx16', 'f2i', 'bits', 'div', 'mod', 'divu',
        'modu', 'neg'}
# Vectors (VU0's registers, 128 bits): vlow n (a CPU register's low half), vsplat f, vadd vsub vmul vmax vmin a b,
# vmadd vmsub sum a b, vopmula a b, vopmsub sum a b, vitof a bits, vftoi a bits, vabs a, vturn a (each lane from the next), vinverse a b c d n (a matrix's inverse, its row n), vwith mask old new (mask: the original's dest bits,
# x = 8 .. w = 1), vone (0, 0, 0, 1), vnone (never set); vlane v n, vdiv a b, vsqrt a, vrsqrt a b are floats.
# The CPU's own 128-bit instructions, by their names: q<name> a b; those of the low halves only, of the high ones, of all.
HALVES = {'qpcpyld': 12, 'qpextlw': 12, 'qpextlb': 12, 'qpextlh': 12, 'qpcpyud': 3, 'qpextuw': 3, 'qpextub': 3, 'qppacb': 15, 'qppach': 15, 'qpcpyh': 15}
WHOLE = {'qpaddh', 'qpadduw', 'qpsrlh', 'qpsllh', 'qpminh', 'qpmaxh', 'qpnor', 'qpand', 'qpor', 'qpxor', 'qpcgth', 'qpsubb', 'qpsubw'}
RESULTS = {'ctx->hi': 'hi', 'ctx->lo': 'lo', 'ctx->hi1': 'hi1', 'ctx->lo1': 'lo1', 'ctx->facc': 'acc'}    # (hi1, lo1: the second multiplier's)
PAIRS = {('ctx->hi', 'ctx->lo'): '', ('ctx->hi1', 'ctx->lo1'): '1'}
VECTOR = {*HALVES, *WHOLE, 'vlow', 'vsplat', 'vadd', 'vsub', 'vmul', 'vmax', 'vmin', 'vmadd', 'vmsub', 'vopmula', 'vopmsub', 'vitof', 'vftoi', 'vabs', 'vturn', 'vinverse', 'vwith', 'vone', 'vnone'}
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
        self.unset = False     # stores vectors with lanes never set
        self.kinds = {}        # name -> 'f' or 'i' for arguments and joins
        self.wide = wide       # arguments kept at 64 bits
        self.left_is_word = False       # word(): what an earlier call left in a register counts as one
        self.halved = set()    # arguments whose upper half is asked for: they need all 64
        self.joins = {}        # name -> [values]
        self.registers = {}    # a join's name -> the register it was in
        self.loop_joins = {}   # name -> whether a word
        self.calls = {}        # a call's result -> its type
        self.slot_got = {}                  # what a method gives back -> (its place in the class table, that table)
        self.held = []         # what is given for arguments that are to be words
        self.sent, self.got = [], {}        # what each call by address passes; a call's result -> its call

    def place(self, x):
        """An address as (what it starts from, how far)."""
        x = self.low(x)
        return (self.low(x[1]), x[2][1]) if x[0] == 'add' and x[2][0] == 'k' else (x, 0)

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
            return x[1] in ('f32', 'spareF')
        if x[0] == 'sel':
            return self.is_float(x[2])
        if x[0] == 'v':
            if x[1] in self.defs:
                return self.is_float(self.defs[x[1]])
            return self.kinds.get(x[1]) == 'f'
        return False

    # (Joins of joins: each is looked at once, or the ways through a long routine double at every `if`.)
    def is_quad(self, x, seen=None):
        if x[0] == 'v' and x[1] in self.defs:
            x = self.defs[x[1]]
        elif x[0] == 'v' and self.joins.get(x[1]):
            seen = set() if seen is None else seen
            if x[1] in seen:
                return False
            seen.add(x[1])
            return any(y is not None and self.is_quad(y, seen) for y in self.joins[x[1]])
        return x[0] == 'kq' or x[0] in VECTOR or x[:2] == ('load', 'q128')

    def lanes(self, x, unset=0):
        """Which of a vector's four lanes hold what the original has there (dest bits); the rest is not known here.
        `unset`: what a register counts as that the routine never set."""
        guess = {}
        while True:         # (a loop's values: all lanes at first, fewer until it settles)
            found = {}
            got = self.lanes_in(x, guess, found, unset)
            if all(guess.get(n, 15) == m for n, m in found.items()):
                return got
            guess = found

    def lanes_in(self, x, guess, found, unset):
        t = x[0]
        if t == 'v':
            if x[1] not in found:
                found[x[1]] = guess.get(x[1], 15)
                if x[1] in self.defs:
                    got = self.lanes_in(self.defs[x[1]], guess, found, unset)
                else:
                    got = 15 if x[1] in self.joins else 0
                    for y in self.joins.get(x[1], ()):
                        got &= self.lanes_in(y, guess, found, unset) if y is not None and y != MIXED else 0
                found[x[1]] = got
            return found[x[1]]
        if t == 'vwith':
            m = x[1][1]
            return self.lanes_in(x[3], guess, found, unset) & m | self.lanes_in(x[2], guess, found, unset) & ~m
        if t in HALVES:
            return 15 if all(self.lanes_in(y, guess, found, unset) & HALVES[t] == HALVES[t] for y in x[1:]) else 0
        if t in ('vadd', 'vsub', 'vmul', 'vmax', 'vmin', 'vmadd', 'vmsub') or t in WHOLE:
            got = 15
            for y in x[1:]:
                if y[0] == 'k':
                    continue
                got &= self.lanes_in(y, guess, found, unset)
            return got
        if t in ('vopmula', 'vopmsub'):
            return 14 if all(self.lanes_in(y, guess, found, unset) & 14 == 14 for y in x[1:]) else 0
        if t in ('vitof', 'vftoi', 'vabs'):
            return self.lanes_in(x[1], guess, found, unset)
        if t == 'vturn':
            m = self.lanes_in(x[1], guess, found, unset)
            return (m << 1 | m >> 3) & 15
        return {'vlow': 12, 'vnone': unset}.get(t, 15)

    def word(self, x, seen=None):
        """Whether the 64-bit value is a sign-extended 32-bit one."""
        t, seen = x[0], set() if seen is None else seen
        if t == 'k':
            return -(1 << 31) <= x[1] < (1 << 31)
        if t in WORD or t in BOOL:
            return True
        if t == 'load':
            return x[1] in NARROW or self.left_is_word and x[1] == 'spareI'
        if t in ('and', 'or', 'xor'):
            if t == 'and' and any(y[0] == 'k' and 0 <= y[1] < (1 << 31) for y in x[1:]):
                return True
            return self.word(x[1], seen) and self.word(x[2], seen)
        if t == 'sel':
            return self.word(x[2], seen) and self.word(x[3], seen)
        if t == 'v':
            if x[1] in self.defs:
                return self.word(self.defs[x[1]], seen)
            if x[1] in self.calls:
                return self.calls[x[1]] == 'i32'
            if x[1] in self.loop_joins:
                return self.loop_joins[x[1]]
            if x[1] in self.joins:
                if x[1] in seen:            # (seen, and a word so far: one that is not ends the search)
                    return True
                seen.add(x[1])
                return all(y is not None and self.word(y, seen) for y in self.joins[x[1]])
            return x[1] not in self.wide and (x[1] in INT_ARGS or x[1] not in TEMPS or self.left_is_word)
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
        a = [y if y[0] in ('k', 'kf', 'kq', 'vone', 'vnone') or (y[0] == 'v') else x for x, y in zip(a, d)]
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
                if n >= 32 and d[0][0] == 'v' and d[0][1] in INT_ARGS:
                    self.halved.add(d[0][1])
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
        self.dead = False        # ends in a call that never comes back (Routine.never)
        self.n, self.code, self.end = n, [], None   # end: ('go', b) | ('if', cond expression, b, b) | ('ret',)
        self.before = []


class Routine:
    never = frozenset()      # routines that never return: the C++ exception's throw and what always ends there
    junk = frozenset()       # argument registers it only hands on, and that nobody gives it anything in

    def __init__(self, head, body, tails=None, callees=None, methods=None):
        self.head, self.tails, self.inlined, self.callees = head, tails, {}, callees
        self.ported, self.mentions = bool(head) and 'call.native' in body, set(re.findall(r'\b(?:[avt][0-3]|t[4-9])\b', body)) | {f'f{n}' for n in re.findall(r'\bfu\[(\d+)\]', body)}
        self.address = int(head.split('_')[-1], 16) if self.ported else 0
        self.methods, self.shapes = methods, {}
        self.ports = {}         # the port's handlers in it: address -> the register the instruction sets (Port in clean.h)
        self.soft = {}          # a callee's name -> which of its arguments nothing but a callee not known may read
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
            elif self.head and s[0] == 'if' and s[1][0] == 'un' and s[1][2][0] == 'call' and s[1][2][1] == 'call.native':
                # Where the port has a handler: it may do the instruction itself, and the draft's is then left out.
                pc = s[1][2][2][0][1]
                if not self.ported or pc in PORT_CHANGES:
                    raise Unsupported('a handler of the port in a tail')
                sets = [x[1] for x in s[2] if x[0] == 'set']
                if len(s[2]) > 1 or s[3] or len(sets) != len([x for x in s[2] if x[0] != 'do']):
                    raise Unsupported('a handler of the port over several statements')
                if sets and sets[0] in (('id', 'sp'), ('id', 'ra')):      # only watched there: the instruction is always done
                    at.code.append(('port', pc, None, True))
                    at.code += s[2]
                    continue
                then, other, after = self.block(), self.block(), self.block()
                at.code.append(('port', pc, sets[0] if sets else None, False))
                at.end = ('if', ('ported', pc), other, then)
                then.code, then.end = list(s[2]), ('go', after)
                other.code, other.end = [('portleft', to) for to in sets], ('go', after)
                at = after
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
            elif s[0] == 'do' and s[1][0] == 'call' and (s[1][1] == 'stopsHere' or s[1][1] == 'callTo' and s[1][2][0][0] == 'n' and s[1][2][0][1] in self.never):
                at.code.append(s)
                at.end, at.dead = ('ret',), True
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


# A register in a state: a value; None, what the last call left there (the context holds it); MIXED, an integer on one path and
# a float on another.
MIXED = ('mixed',)
# Registers a callee keeps for its caller: on entry they hold the caller's own values, no argument.
KEPT_ACROSS = {f's{i}' for i in range(8)} | {'fp'} | {f'f{i}' for i in range(20, 32)}


def is_register(reg):
    return reg in GPR or (reg[0] == 'f' and reg[1:].isdigit())


class Clean:
    """One routine in single-assignment form."""

    def __init__(self, routine, wide=(), frame=None, asked=()):
        self.r, self.called, self.deep, self.calls, self.below = routine, set(), 0, False, None
        # `frame`: the bytes of a frame kept in memory (locals whose address is taken; arguments
        # on the stack, over its end: 0 bytes when the routine has none of its own); sp on entry is its end.
        self.after_plain = set()        # registers some call to a plain function may have changed
        self.frame, self.start = frame, {} if frame is None else {'sp': ('add', ('v', 'frame'), ('k', frame)) if frame else ('v', 'frame')}
        self.takes = False              # arguments on the stack
        self.ports = {}                 # the port's handlers: address -> the answer's name
        if routine.ported:              # the context's pc: this routine's, then where its last call came back
            self.start = {**self.start, 'pc': ('k', routine.address)}
        self.order = routine.order()
        self.changed = {h: set() for h in routine.loops}      # what a loop's blocks set, read again at its top
        self.narrow = set()          # (loop, register): vectors and numbers, taken as numbers
        self.long = set()                                     # (loop, register) of 64 bits
        self.gone = set()
        self.nothing = set()            # (a call's return address, register): what it holds is only what other calls left there
        for _ in range(60):
            self.v = Values(set(wide))
            self.used, self.count = {reg: True for reg in asked}, 0      # `asked`: what callers read after it
            self.out, self.stmts, self.cond, self.joined, self.soft_stores, self.laid = {}, {}, {}, {}, [], []
            self.offered = []                  # (a call's return address, register, its value), of the arguments not every callee has
            self.left_by_calls = set()          # what a call left in a register: no argument of the next one, if nothing says so
            self.top, self.wanted, self.stored_vectors = {}, [], []
            self.frame_sizes, self.stored, self.loaded = {}, set(), set()
            for b in self.order:
                self.run(b)
            if self.settled():
                new = {(back, reg) for back, reg, x in self.offered if self.left(x)} - self.nothing
                if not new:
                    break
                self.nothing |= new
        else:
            raise Unsupported('a loop that does not settle')
        if any(self.v.lanes(x) & m != m for x, m in self.wanted):
            raise Unsupported('a vector lane not known here')
        # A stored vector's lanes that the routine never set (a length in x, the rest left over): the original stores what
        # VU0 happens to hold there, this stores 0.
        self.v.unset = any(self.v.lanes(x) != 15 for x in self.stored_vectors)
        if any(self.v.lanes(x, unset=15) != 15 or not self.v.lanes(x) for x in self.stored_vectors):
            raise Unsupported('a vector lane not known here')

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
                    was = state[reg] if reg in state else ('v', reg) if reg in self.r.junk else self.entry_or_none(reg)
                    # (A register is carried round whether or not the routine itself reads it: a callee after the loop may, and
                    # finds what an earlier turn left. Writer.prune drops the joins nothing reads.)
                    if out[reg] != was and (is_register(reg) or reg in state and was is not None or reg in self.used) and (reg, h) not in self.gone:
                        self.changed[h].add(reg)
                        good = False
        if not good:
            return False
        for h in self.top:
            for name, got, reg in self.pending[h]:
                # A vector on one way round and a number on another: the number and the vector's low half, from the start again.
                if (h, reg) in self.narrow:
                    got[:] = [('qlow', x) if x is not None and x != MIXED and self.v.is_quad(x) else x for x in got]
                elif self.half(reg, got):
                    self.narrow.add((h, reg))
                    good = False
                    continue
                known = [x for x in got if x is not None]
                if MIXED in known or len({self.v.is_float(x) for x in known} | ({self.v.kinds[name] == 'f'} if known else set())) > 1 \
                        or len({self.v.is_quad(x) for x in known}) > 1:
                    got[:] = [MIXED] * len(got)     # wrong only if something reads it (Writer.prune)
                    continue
                if self.v.kinds[name] == 'i' and (h, reg) not in self.long and not all(x is not None and self.v.word(x) for x in got):
                    self.long.add((h, reg))
                    good = False
        return good

    def left(self, x):
        """Whether a register holds no argument for the next call: on some way there what a call left in it. (An argument is set
        on every way after a call; what another way has there is a value the routine worked with, or one that came in.)"""
        seen, todo = set(), [x]
        while todo:
            x = todo.pop()
            if x is None or x in self.left_by_calls or x[0] == 'v' and x[1] in self.r.junk:
                return True
            if x[0] == 'v' and x[1] in self.v.joins and x not in seen:
                seen.add(x)
                todo += self.v.joins[x[1]]
        return False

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
        if x is None or x == MIXED:
            raise Unsupported('reads a register only some paths set')
        return x

    def run(self, b):
        back = [(p.n, b.n) in self.r.back for p in b.before]
        if not b.before or all(back):
            state = dict(self.start)
        elif any(back):
            state = self.loop_top(b, back)
        else:
            states = [self.out[p.n] for p in b.before]
            state = {}
            self.joined[b.n] = []
            for reg in sorted(set().union(*states)):
                got = [s[reg] if reg in s else (self.entry_or_none(reg)) for s in states]
                known = [g for g in got if g is not None]
                if MIXED in known:
                    state[reg] = MIXED
                elif not known or len(known) < len(got) and not is_register(reg):
                    state[reg] = None
                elif all(g == got[0] for g in got):
                    state[reg] = got[0]
                else:
                    # Every state holds the register's 64 bits, or a float: a join is of one kind.
                    # A path that sets it to nothing stays None in it: Writer.prune looks at who reads it.
                    # (A vector on one path and a number on another: the number and the vector's low half. A vector store of it is refused.)
                    quads = [g is not None and self.v.is_quad(g) for g in got]
                    if any(quads) and reg in GPR and not all(q for q, g in zip(quads, got) if g is not None) \
                            and not any(self.v.is_float(g) for g in known) and all(self.v.lanes(g) & 12 == 12 for q, g in zip(quads, got) if q):
                        got = [('qlow', g) if q else g for q, g in zip(quads, got)]
                        known = [g for g in got if g is not None]
                    kinds = {self.v.is_float(g) for g in known}
                    if len(kinds) > 1 or len({self.v.is_quad(g) for g in known}) > 1:
                        state[reg] = MIXED if is_register(reg) else None
                        continue
                    name = self.fresh('j')
                    self.v.kinds[name] = 'f' if kinds.pop() else 'i'
                    self.v.joins[name] = got
                    self.v.registers[name] = reg
                    self.joined[b.n].append((name, got))
                    state[reg] = ('v', name)
        self.state, self.now = state, []
        lets = {}
        for s in b.code:
            self.statement(s, lets)
        if b.end[0] == 'if':
            self.cond[b.n] = self.truth(self.value(b.end[1], lets))
        if b.dead and not (self.now and self.now[-1][2:3] == ('stopsHere',)):
            self.now.append(('call', None, 'neverBack', (), None))
        self.out[b.n], self.stmts[b.n] = state, self.now

    halves = False      # (only where the routine cannot be written otherwise: clean_body)

    def half(self, reg, got):
        """Vectors and numbers for one register, the vectors' low halves known."""
        known = [g for g in got if g is not None]
        if not Clean.halves or reg not in GPR or MIXED in known or any(self.v.is_float(g) for g in known):
            return False
        quads = [g for g in known if self.v.is_quad(g)]
        return 0 < len(quads) < len(known) and all(self.v.lanes(g) & 12 == 12 for g in quads)

    def loop_top(self, b, back):
        fore = [self.out[p.n] for p, k in zip(b.before, back) if not k]
        state, rows = {}, []
        for reg in sorted(set().union(*fore) | self.changed[b.n]):
            got = [s[reg] if reg in s else self.entry_or_none(reg) for s in fore]
            if (b.n, reg) in self.narrow or self.half(reg, got):
                self.narrow.add((b.n, reg))
                got = [('qlow', g) if g is not None and g != MIXED and self.v.is_quad(g) else g for g in got]
            known = [g for g in got if g is not None]
            if MIXED in known:
                state[reg] = MIXED
                continue
            if len(known) < len(got) and not is_register(reg) or not known and reg not in self.changed[b.n]:
                state[reg] = None
                continue
            if all(g == got[0] for g in got) and reg not in self.changed[b.n]:
                state[reg] = got[0]
                continue
            if len({(self.v.is_float(g), self.v.is_quad(g)) for g in known}) > 1:
                state[reg] = MIXED if is_register(reg) else None
                continue
            name, it = self.fresh('j'), iter(got)
            row = [None if k else next(it) for k in back]
            self.v.kinds[name] = 'f' if (self.v.is_float(known[0]) if known else reg in FLOATS) else 'i'
            self.v.joins[name] = row
            self.v.registers[name] = reg
            self.v.loop_joins[name] = (b.n, reg) not in self.long and len(known) == len(got) and all(self.v.word(g) for g in known)
            if not self.v.loop_joins[name]:
                self.long.add((b.n, reg))
            rows.append((name, row, reg))
            state[reg] = ('v', name)
        for reg in self.changed[b.n]:
            if state.get(reg, 0) is None and not is_register(reg):
                self.gone.add((reg, b.n))       # unknown there already, and stays so
        self.joined[b.n] = [(n, g) for n, g, _ in rows]
        if not hasattr(self, 'pending'):
            self.pending = {}
        self.pending[b.n] = rows
        self.top[b.n] = dict(state)
        return state

    def entry_or_none(self, reg):
        if reg in self.r.junk:
            return None
        if reg in GPR or (reg[0] == 'f' and reg[1:].isdigit()):
            if reg in KEPT or reg in INT_ARGS or (reg[0] == 'f' and 12 <= int(reg[1:]) < 20 and reg != 'fp'):
                return self.entry_quiet(reg)
            if reg in TEMPS:        # what the caller left there: read only where the original does (Writer.spare_reads)
                return self.entry_quiet(reg)
        return None

    def entry_quiet(self, reg):
        # An argument register some path overwrites and another leaves: its value there, not yet a read.
        self.v.kinds.setdefault(reg, 'f' if reg[0] == 'f' and reg[1:].isdigit() else 'i')
        return ('v', reg)

    def define(self, x):
        """A value named when it is worth naming (the writer puts single uses back in place)."""
        if x[0] in ('k', 'v', 'kf', 'vone', 'vnone'):
            return x
        if x[0] == 'add' and x[1][0] == 'v' and x[2][0] == 'k':
            return x
        name = self.fresh('d')
        self.v.defs[name] = x
        self.now.append(('def', name))
        return ('v', name)

    def address(self, e, lets):
        return self.v.low(self.value(e, lets, 32))

    def slot(self, a, size, save=False):
        """The stack-frame place of an address, or None. With a frame in memory only the saved registers' are places."""
        a = self.v.look(a)
        if self.frame is not None:
            if a == ('v', 'frame'):
                at = -self.frame
            elif a[0] == 'add' and self.v.look(a[1]) == ('v', 'frame') and a[2][0] == 'k':
                at = a[2][1] - self.frame
            else:
                return None
            if at >= 0:                 # its caller's memory: a place like any other
                self.takes = True
                return None
            if save:
                self.frame_sizes[at] = size
            for o, n in self.frame_sizes.items():
                if (o, n) != (at, size) and o < at + size and at < o + n:
                    raise Unsupported('a saved register read some other way')
            return f'slot:{at}' if at in self.frame_sizes else None
        if a == ('v', 'sp'):
            at = 0
        elif a[0] == 'add' and self.v.look(a[1]) == ('v', 'sp') and a[2][0] == 'k':
            at = a[2][1]
        else:
            if 'sp' in walk_names(self.v, a):
                raise NeedsFrame('stack address computed')
            return None
        for o, n in self.frame_sizes.items():
            if (o, n) != (at, size) and o < at + size and at < o + n:
                raise NeedsFrame('stack places overlap')
        self.frame_sizes[at] = size
        if at >= 0:
            raise NeedsFrame('stack arguments')
        return f'slot:{at}'

    @staticmethod
    def kept(x):
        """A register the routine must give back, as it came."""
        return x[0] == 'v' and (x[1] in KEPT or x[1] == 'ra' or (x[1][0] == 'f' and x[1][1:].isdigit() and int(x[1][1:]) >= 20))

    def store(self, kind, size, a, x):
        place = self.slot(a, size, self.kept(x))
        if place:
            if self.frame is not None and not self.kept(x):
                raise Unsupported('a saved register\'s place used again')
            if not self.kept(x):
                self.stored.add(place)
            self.state[place] = ('sized', kind, x) if kind in ('u8', 'u16') else x
            return
        if 'sp' in walk_names(self.v, x):
            raise NeedsFrame('stack address stored')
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
            self.loaded.add(place)
            if self.state.get(place) is None:
                raise NeedsFrame('reads a stack place only some paths set')
            x = self.read(self.state, place)
            if x[0] == 'quad':
                raise NeedsFrame('part of a 128-bit stack place')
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
        if e[0] == 'id' and e[1] in RESULTS:
            return RESULTS[e[1]]
        raise Unsupported('sets ' + str(e[1])[:24])

    # VU0's registers: vf0 .. vf31, vf32 the accumulator, vq the divider's result.
    def vector(self, n):
        if n == 0:
            return ('vone',)
        reg = f'vf{n}'
        if reg not in self.state:
            self.used[reg] = True          # (a loop may set it further down: then it is looked at again)
        x = self.state.get(reg)
        return ('vnone',) if x is None or x == MIXED else x

    def lane(self, x, k):
        y = self.v.look(x)
        while y[0] == 'vwith':
            x = y[3] if y[1][1] & 8 >> k else y[2]
            y = self.v.look(x)
        if y[0] == 'vsplat':
            return y[1]
        if y == ('vone',):
            return ('kf', 0x3f800000 if k == 3 else 0)
        if y == ('kq',):
            return ('kf', 0)
        self.wanted.append((x, 8 >> k))
        return ('vlane', x, ('k', k))

    def whole(self, e):
        """A CPU register with all its 128 bits (of one set to 64, the low half is known)."""
        if e[0] == 'n':
            return ('k', e[1])
        if e == ('id', 'zero'):
            return ('kq',)
        x = self.read(self.state, e[1])
        return x if self.v.is_quad(x) else self.define(('vlow', self.v.make('bits', x) if self.v.is_float(x) else x))

    def vector_value(self, e, lets):
        if e[0] != 'call':
            raise Unsupported('a vector ' + str(e)[:20])
        name, a = e[1], e[2]
        if name == 'vr':
            return self.vector(a[0][1])
        if name == 'vbc':
            return ('vsplat', self.lane(self.vector_value(a[0], lets), a[1][1]))
        if name == 'vsplat':
            return ('vsplat', ('kf', a[0][1] & 0xffffffff) if a[0][0] == 'n' else self.vector_value(a[0], lets))
        if name == 'vlane':
            return self.lane(self.vector_value(a[0], lets), a[1][1])
        if name == 'vqr':
            if self.state.get('vq') is None:
                raise Unsupported("reads VU0's quotient before setting it")
            return self.state['vq']
        if name == 'vmove':
            return self.vector_value(a[0], lets)
        if name in ('vitof', 'vftoi'):
            return (name, self.vector_value(a[0], lets), a[1])
        if name == 'vinverse':
            return (name, *(self.vector_value(x, lets) for x in a[:4]), a[4])
        if name in VECTOR or name in ('vdiv', 'vsqrt', 'vrsqrt'):
            return (name, *(self.vector_value(x, lets) for x in a))
        raise Unsupported(name)

    def vector_statement(self, name, args, lets):
        if name == 'vq':
            self.state['vq'] = self.define(self.vector_value(args[0], lets))
        elif name == 'vset':
            n, m = args[0][1], args[2][1]
            x = self.vector_value(args[1], lets)
            if n and m:
                self.state[f'vf{n}'] = self.define(x if m == 15 else ('vwith', ('k', m), self.vector(n), x))
        elif name == 'vload':
            a = self.address(args[1], lets)
            if self.slot(a, 16):
                raise NeedsFrame('a vector on the stack')
            d = self.fresh('d')
            self.v.defs[d] = ('load', 'q128', a)
            self.now.append(('def', d))
            if args[0][1]:
                self.state[f'vf{args[0][1]}'] = ('v', d)
        elif name == 'vstore':
            a, x = self.address(args[0], lets), self.vector(args[1][1])
            if self.slot(a, 16):
                raise NeedsFrame('a vector on the stack')
            if f'vf{args[1][1]}' not in self.state and args[1][1] and self.frame is not None and walk_names(self.v, a) == {'frame'}:
                return True         # its caller's register, put by before this routine uses it: plain C++ leaves the registers alone
            self.stored_vectors.append(x)
            self.now.append(('store', 'q128', a, x))
        elif name == 'vtake':
            x = ('kq',) if args[1] == ('id', 'zero') else self.read(self.state, args[1][1])
            if args[0][1]:
                self.state[f'vf{args[0][1]}'] = x if self.v.is_quad(x) else self.both(args[1][1], x) or self.define(('vlow', x))
        else:
            return False
        return True

    def port(self, pc, to, always):
        """A handler of the port: it is given the registers known here, and gives back what the instruction would set."""
        if self.frame is None:
            raise NeedsFrame('a handler of the port')
        ints, floats, args = 0, 0, []
        for reg in [*REGISTERS[1:], *(f'f{n}' for n in range(32))]:
            real = reg[0] == 'f' and reg != 'fp'
            if reg in ('sp', 'ra', 'zero', 'k0', 'k1', 'gp') or reg == 'at' and pc not in READS_AT:
                continue
            x = self.state.get(reg)
            if reg == 'at' and (x is None or x == MIXED):
                raise Unsupported('a handler of the port that reads at, not known there')
            if reg not in self.state:
                if reg not in ARGUMENTS or reg not in self.r.mentions or reg in self.r.junk:
                    continue
                x = self.read(self.state, reg)
            if x is None or x == MIXED or x == ('v', reg) and reg not in ARGUMENTS or self.v.is_quad(x):
                continue
            if x == ('v', reg) and (reg not in self.r.mentions or reg in self.r.junk):
                continue
            if real != self.v.is_float(x):
                x = self.v.make('asf' if real else 'bits', x)
            if real:
                floats |= 1 << number(reg)
            else:
                ints |= 1 << NUMBER[reg]
            args.append(('f32' if real else 'i64', x))
        where = self.state.get('pc')
        where = ('k', 0) if where is None or where == MIXED else where
        name = self.ports[pc] = self.fresh('d')
        self.v.calls[name], self.v.kinds[name] = 'i32', 'i'
        given = [('i32', ('k', pc)), ('i32', where), ('i32', ('k', self.r.address)), ('i32', self.v.low(self.read(self.state, 'sp'))), ('i32', ('k', ints)), ('i32', ('k', floats))]
        self.now.append(('call', name, 'portAt', tuple(given + args), None))
        reg = self.target(to) if to else None
        self.r.ports[pc] = -2 if always else -1 if not reg else NUMBER[reg] if reg in NUMBER else 32 + number(reg)
        more = GIVES.get(pc)
        if more:
            if pc not in SETS_ALWAYS and (always or not ints >> NUMBER[more] & 1):
                raise Unsupported('a handler of the port that sets a register not known there')
            name = self.fresh('d')
            self.v.calls[name], self.v.kinds[name] = 'i64', 'i'
            self.now.append(('call', name, 'portGave', (), None))
            self.state[more] = ('v', name)

    def port_left(self, to):
        reg = self.target(to)
        name, real = self.fresh('d'), reg[0] == 'f' and reg != 'fp'
        self.v.calls[name], self.v.kinds[name] = 'f32' if real else 'i64', 'f' if real else 'i'
        self.now.append(('call', name, 'portLeftReal' if real else 'portLeft', (), None))
        self.state[reg] = ('v', name)

    def statement(self, s, lets):
        if s[0] == 'do' and s[1][0] == 'call' and s[1][1] in ('stopsHere', 'waitWhile', 'interrupts'):       # no register changes
            x = s[1][2][0]
            self.now.append(('call', None, s[1][1], (('i32', self.address(x, lets) if s[1][1] == 'waitWhile' else ('k', x[1])),), None))
            return
        if s[0] == 'port':
            return self.port(*s[1:])
        if s[0] == 'portleft':
            return self.port_left(s[1])
        if s[0] == 'let':
            lets[s[1]] = self.define(self.truth(self.value(s[2], lets)))
            return
        if s[0] == 'set':
            to = self.target(s[1])
            if s[2][0] == 'call' and s[2][1][:4] == 'mmi_':
                op = 'q' + s[2][1][4:]
                if op not in HALVES and op not in WHOLE:
                    raise Unsupported('128-bit ' + op[1:])
                x = (op, *(self.whole(a) for a in s[2][2]))
                low = self.v.look(x[2]) if op == 'qpcpyld' else x
                self.state[to] = self.define(low if low == ('kq',) == self.v.look(x[1]) else x)
                return
            if s[2][0] == 'call' and s[2][1] == 'randomDraw':
                name = self.fresh('d')
                self.v.calls[name], self.v.kinds[name] = 'f32', 'f'
                self.now.append(('call', name, 'randomDraw', (), None))
                self.state[to] = self.define(self.v.make('bits', ('v', name)))
                drawn, moved = (x[1] for x in s[2][2])
                self.r.ports[drawn], self.r.ports[moved] = -3, -4 - NUMBER[to]
                return
            if s[2][0] == 'call' and s[2][1] == 'vgive':
                self.state[to] = self.vector(s[2][2][0][1])
                return
            if s[2][0] == 'call' and s[2][1] in ('bozo::mult', 'bozo::multu') and to[:2] != 'hi':
                self.state[to] = self.multiply(s[2], lets)
                return
            if to[0] == 'f' and to[1:].isdigit() and s[2][0] == 'call' and s[2][1] == 'lwu':
                self.state[to] = self.load('f32', self.address(s[2][2][0], lets))
                return
            x = self.value(s[2], lets)
            if to[0] == 'f' and to[1:].isdigit() or to == 'acc':
                if not self.v.is_float(x):
                    x = self.v.make('asf', x)
            if to in GPR:           # a 64-bit result leaves the register's upper half as it was
                was = self.state.get(to)
                if was is not None and was != MIXED and self.v.is_quad(was):
                    self.state['up:' + to] = was
            self.state[to] = self.define(x)
            return
        e = s[1]
        if e[0] != 'call':
            raise Unsupported('statement')
        name, args = e[1], e[2]
        if name[0] == 'v' and self.vector_statement(name, args, lets):
            return
        if name in ('jumpTo', 'jumpAt'):        # (an adjuster's: it returns to the adjuster's own caller)
            back = self.state.get('ra')
            if name == 'jumpTo':
                self.call_to(self.r.callees(args[0][1]), args[0][1], back=CALLER_SITE)
            else:                               # (what stands there differs from map to map)
                self.call_through(('k', args[0][1]), CALLER_SITE)
            if back is None:
                self.state.pop('ra', None)
            else:
                self.state['ra'] = back
            return
        if name == 'callAt':
            self.call_through(('k', args[0][1]), args[1][1] if len(args) > 1 else 0)
            return
        if name == 'callTo':
            if args[0][0] == 'n':
                self.call_to(self.r.callees(args[0][1]), args[0][1], back=args[1][1] if len(args) > 1 else 0)
            else:
                self.call_through(self.address(args[0], lets), args[1][1] if len(args) > 1 else 0)
            return
        if name in STORES:
            kind, size = STORES[name]
            a = self.address(args[0], lets)
            self.store(kind, size, a, self.value(args[1], lets, 32 if size < 8 else 64))
        elif name == 'call.save128':
            reg = REGISTERS[args[1][1]]
            a = self.address(args[0], lets)
            x = ('kq',) if reg == 'zero' else self.read(self.state, reg)
            place = self.slot(a, 16, self.kept(x))
            if not place and not self.v.is_quad(x):
                x = self.both(reg, x) or x
            if place:
                self.state[place] = ('quad', reg, x)
            elif self.v.is_quad(x):
                self.wanted.append((x, 15))
                self.now.append(('store', 'q128', a, x))
            elif self.frame is not None and walk_names(self.v, a) == {'frame'}:
                self.store('i64', 8, a, x)      # put by on the routine's own stack: the upper half is what the register had, and no one's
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
            if self.state.get(place) is None:
                raise NeedsFrame('reads a stack place only some paths set')
            x = self.read(self.state, place)
            if x[0] != 'quad':
                raise NeedsFrame('128-bit stack place')
            self.state[REGISTERS[args[1][1]]] = x[2]
            self.state.pop('up:' + REGISTERS[args[1][1]], None)
        elif name == 'bozo::fcompare':
            self.state['fc'] = self.define(self.value(args[1], lets))
        elif name in ('bozo::mult', 'bozo::multu'):
            self.multiply(e, lets)
        elif name in ('bozo::div', 'bozo::divu'):
            which = PAIRS[args[0][1], args[1][1]]
            a, b = (self.v.low(self.value(x, lets, 32)) for x in args[2:4])
            u = name[-1] if name.endswith('u') else ''
            self.state['lo' + which], self.state['hi' + which] = self.define(('div' + u, a, b)), self.define(('mod' + u, a, b))
        else:
            raise Unsupported(name.split('::')[-1] if not name.startswith('bozo::') else name)

    def hand(self, reg, x, soft=False):
        """A register put in the context. `soft`: a path that set it to nothing leaves what is there."""
        if self.v.is_quad(x):
            x = self.define(self.low_half(x))
        real = reg[0] == 'f'
        if real != self.v.is_float(x):
            x = self.v.make('asf' if real else 'bits', x)
        kind = 'spareF' if real else 'spareI'
        if x[0] == 'v' and self.v.defs.get(x[1]) == ('load', kind, ('k', number(reg))):
            last = max((n for n, s in enumerate(self.now) if s[0] == 'call'), default=None)
            if last is not None and ('def', x[1]) in self.now[last:]:
                return                      # there since the last call
        self.now.append(('store', kind, ('k', number(reg)), x))
        if soft:
            self.soft_stores.append(self.now[-1])

    def left_there(self, reg, now):
        """What the last call left in a register, read at the end of these statements."""
        name = self.fresh('d')
        self.v.defs[name] = ('load', 'spareF' if reg in FLOATS else 'spareI', ('k', number(reg) + (LEFT if reg in self.after_plain else 0)))
        now.append(('def', name))
        return ('v', name)

    def call_through(self, at, back):
        """A method, its address read from an object's table."""
        x = self.v.look(at)
        while x[0] == 'v' and x[1] in self.v.defs:      # (kept in a variable first)
            x = self.v.low(self.v.defs[x[1]])
        if x[0] == 'load' and x[1] == 'i32':
            a = self.v.look(x[2])
            slot = a[2][1] if a[0] == 'add' and a[2][0] == 'k' else 0 if a[0] == 'v' else None
        else:
            slot = None
        if not self.r.methods:
            raise Unsupported('calls through a pointer')
        f = self.r.methods(slot, back)
        before = set(self.v.calls)
        self.call_to(f, None, at, back=back)
        a = self.v.look(x[2]) if x[0] == 'load' else x
        if a[0] == 'add' and a[2][0] == 'k':
            for name in set(self.v.calls) - before:
                self.v.slot_got[name] = (a[2][1], a[1], self.passed.get('a1'))

    def call_to(self, f, target, at=None, back=None):
        """A call to a routine that is plain C++ already: its arguments from the registers it reads, its result; what it
        leaves changed is unknown after."""
        if target is not None and f.perhaps is None:
            self.called.add(target)
        self.calls = True
        if f.stacked and self.frame is None:
            raise NeedsFrame('stack arguments passed')
        args, given, soft = [('i32', at)] if at else [], [], set()
        if f.sited:
            if not back:
                raise Unsupported('a call with no site')
            args.append(('i32', ('k', back)))
        passed = {}
        for reg, kind in f.params:
            if kind is None:
                args.append((None, ('k', 0)))
                continue
            nothing = self.state.get(reg, 0) is None or self.state.get(reg) in self.left_by_calls or \
                reg in self.r.junk and self.state.get(reg, ('v', reg)) == ('v', reg) or (back, reg) in self.nothing     # (junk: what the caller left there)
            if back and not nothing and (reg in f.soft or f.perhaps and reg in f.perhaps):
                self.offered.append((back, reg, self.state.get(reg, ('v', reg))))
            if f.perhaps and reg in f.perhaps and nothing:
                continue                    # not an argument here: some other callee's of the slot
            if reg in f.soft or f.perhaps and reg in f.perhaps:
                soft.add(len(args))
            given.append(reg)
            if self.state.get(reg, 0) is None or nothing and reg in f.soft:      # what the last call left: garbage to the callee, or it would be a `leaves`
                x = self.left_there(reg, self.now) if reg in f.soft or f.name.startswith('draft_') else ('kf' if reg[0] == 'f' else 'k', 0)
            else:
                x = self.read(self.state, reg)
            if 'sp' in walk_names(self.v, x):
                raise NeedsFrame('stack address passed')
            if reg in f.narrow and (m := re.match(r'fn_(main|mod\d+)_([0-9a-f]+)$', f.name)):
                self.v.held.append(((m[1], int(m[2], 16), reg), x))
            if self.v.is_quad(x):       # (one the callee may not even read is asked nothing of: some path may leave it unset)
                x = self.define(self.low_half(x, 32 if kind == 'i32' else 64) if len(args) not in soft else ('qlow', x) if kind != 'i32' else self.v.low(('qlow', x)))
            if kind == 'f32':
                x = x if self.v.is_float(x) else self.v.make('asf', x)
            elif self.v.is_float(x):
                x = self.v.make('bits', x)
            elif kind == 'i32':
                x = self.v.low(x)
            args.append((kind, x))
            passed[reg] = x
        for reg in f.odd:
            if self.state.get(reg, 0) is None:      # (a register a callee gives back is one of its `leaves`, and known)
                x = self.left_there(reg, self.now)      # some method below reads it: what the last call left
            else:
                x = self.read(self.state, reg)
            if 'sp' in walk_names(self.v, x):
                raise NeedsFrame('stack address passed')
            self.hand(reg, x, True)
        # (A draft's f0 is read from the context: it too may be as it was.)
        part = {*f.part, 'f0'} if f.name.startswith('draft_') and (f.result == 'f0' or f.either) else f.part
        kept = []
        for reg in sorted(part, key=lambda r: (r in FLOATS, number(r))):     # it may leave them as they are, and they are read after it
            x = self.state[reg] if reg in self.state else ('v', reg) if reg not in ARGUMENTS else self.entry_or_none(reg)
            if x is None or x == MIXED or self.v.is_quad(x):
                continue
            store = None
            if x != ('v', reg) or reg in ARGUMENTS:
                before = len(self.soft_stores)
                self.hand(reg, x, True)
                store = self.soft_stores[-1] if len(self.soft_stores) > before else None      # (none: there already)
            kept.append((reg, x, store))
        name = None
        if f.result:
            name = self.fresh('d')
            self.v.calls[name] = 'i32' if f.returns == 'bool' else f.returns
            self.v.kinds[name] = 'f' if f.result == 'f0' else 'i'
        other = None
        self.passed = passed
        if f.either:             # v0 or f0, whichever is read (Writer.statements)
            other = self.fresh('d')
            self.v.calls[other], self.v.kinds[other] = 'f32', 'f'
        if f.perhaps is not None:
            f = f._replace(name=f.name + ''.join('_' + (str(INT_ARGS.index(r)) if r in INT_ARGS else r) for r in given))
            self.r.shapes[f.name] = (f, tuple(given), target)
        self.r.soft[f.name] = soft & self.r.soft.get(f.name, soft)       # (two calls of one form can reach other classes)
        self.now.append(('call', name, f.name, tuple(args), other))
        if m := re.search(r'^(?:fn|draft)_(main|mod\d+)_([0-9a-f]{6})(?:_\w+)?$', f.name):
            self.v.sent.append((m[1], int(m[2], 16), passed))
            if name:
                self.v.got[name] = self.v.sent[-1]
        plain = f.name.startswith('fn_')     # what it leaves in the context is not what the original does
        for i in range(1, 32):
            if f.ints >> i & 1 and i < 26 and not 16 <= i < 24:
                self.state[REGISTERS[i]] = None
                if plain:
                    self.after_plain.add(REGISTERS[i])
        for bit, regs in ((0, ('hi', 'lo', 'hi1', 'lo1')), (26, ('acc',)), (27, ('fc',))):
            if f.ints >> bit & 1:
                for reg in regs:
                    self.state[reg] = None
        for i in range(20):
            if f.floats >> i & 1:
                self.state[f'f{i}'] = None
                if plain:
                    self.after_plain.add(f'f{i}')
        self.state['ra'] = None
        ask = getattr(self.r.callees, 'vectors', None)
        lost = ask(target) if ask and target is not None and f.perhaps is None else None
        for reg in self.state:                  # not kept over a call, but where nothing down there writes it
            if reg == 'vq' or reg[:3] == 'up:' or reg[:2] == 'vf' and (lost is None or int(reg[2:]) in lost):
                self.state[reg] = None
        if self.r.ported:
            self.state['pc'] = ('k', back) if back else None
        if name:
            self.state[f.result] = ('v', name)
        if other:
            self.state['f0'] = ('v', other)
        for reg in sorted(f.leaves, key=lambda r: (r in FLOATS, number(r))):     # one order in every run
            n = self.fresh('d')
            self.v.defs[n] = ('load', 'spareF' if reg[0] == 'f' else 'spareI', ('k', number(reg)))
            self.now.append(('def', n))
            self.state[reg] = ('v', n)
            self.left_by_calls.add(('v', n))
        # (put there only if something reads the register after the call: Writer.prune)
        self.laid += [(reg, x, store, self.state[reg][1]) for reg, x, store in kept]
        at, base = self.v.look(self.state.get('sp', ('v', 'sp'))), ('v', 'sp' if self.frame is None else 'frame')
        off = 0 if at == base else at[2][1] if at[0] == 'add' and self.v.look(at[1]) == base and at[2][0] == 'k' else None
        if off is None:
            raise Unsupported('stack address computed')
        below = (self.frame or 0) - off            # the bytes between sp on entry and sp at the call
        if self.below not in (None, below):
            raise Unsupported('calls from two depths')
        if self.frame and off:
            raise Unsupported('a call off the frame')
        self.below = below
        self.deep = max(self.deep, below + f.frame)

    def multiply(self, e, lets):
        args = e[2]
        which = PAIRS[args[0][1], args[1][1]]
        a, b = (self.value(x, lets, 32) for x in args[2:4])
        self.state['lo' + which] = low = self.define(self.v.make('mul', a, b))
        self.state['hi' + which] = self.define(('mulhu' if e[1].endswith('u') else 'mulh', self.v.low(a), self.v.low(b)))
        return low

    def truth(self, x):
        return x if self.v.look(x)[0] in BOOL else self.v.make('ne', x, ('k', 0))

    def both(self, reg, x):
        """The register whole: its 64-bit value and the upper half some vector left there; None when that is not known."""
        up = self.state.get('up:' + reg)
        if up is None or up == MIXED or not self.v.is_quad(up):
            return None
        return self.define(('qpcpyld', self.define(('qpcpyud', up, up)), self.define(('vlow', x))))

    def low_half(self, x, width=64):
        """A 128-bit register read as a number."""
        v = self.v
        if width == 32:
            return v.make('bits', self.lane(x, 0))
        y = v.look(x)
        if y[0] == 'qpcpyld' and v.look(y[2])[0] == 'vlow':       # the low half of two put together
            return v.look(y[2])[1]
        self.wanted.append((x, 12))
        return ('qlow', x)

    def value(self, e, lets, width=64):
        """A draft's expression as a value. width 32: only the low word counts (inside u32())."""
        v, t = self.v, e[0]
        if t == 'n':
            return ('k', s64(e[1]))
        if t == 'id':
            if e[1] in GPR:
                x = self.read(self.state, e[1])
                return self.low_half(x, width) if self.v.is_quad(x) else x
            if e[1] in lets:
                return lets[e[1]]
            if e[1] in RESULTS and e[1] != 'ctx->facc':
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
        if t == 'ported':
            return ('v', self.ports[e[1]])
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


def number(reg):
    return int(reg[1:]) if reg[0] == 'f' else NUMBER[reg]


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
        elif x[0] not in ('k', 'kf', 'kq', 'vone', 'vnone'):
            todo += [y for y in x[1:] if isinstance(y, tuple)]
    return seen


def walk_shallow(x):
    if x[0] == 'v':
        yield x[1]
    elif x[0] not in ('k', 'kf', 'kq', 'vone', 'vnone'):
        for y in x[1:]:
            if isinstance(y, tuple):
                yield from walk_shallow(y)


# --- C++ ----------------------------------------------------------------------------------------------------------

CPP = {'i8': 'I8', 'u8': 'U8', 'i16': 'I16', 'u16': 'U16', 'i32': 'I32', 'u32': 'U32', 'f32': 'F32', 'i64': 'I64', 'q128': 'Q128'}


def float_place(text):
    """Whether the C++ is one place of the memory, F32[...]."""
    depth = 0
    for i, c in enumerate(text):
        depth += (c == '[') - (c == ']')
        if c == ']' and not depth:
            return text.startswith('F32[') and i == len(text) - 1
    return False


LEFT = 100      # added to a register's number: read as leftover(spare_..), clean.h


def spare(kind, n):
    if n >= LEFT:
        return f'leftover({spare(kind, n - LEFT)})'
    return f'spare_f{n}' if kind == 'spareF' else f'spare_{NAMES[n]}'


class Writer:
    marks = False
    known, own, given, at = None, None, {}, None  # the names (vp2_clean_names.py), the class whose method this is, the arguments' types

    def __init__(self, clean, results):
        self.stepping = set()
        self.made, self.missed, self.joining, self.joined, self.strides = {}, {}, set(), {}, {}
        self.case = None                            # (the place of the case that is being written, of a routine that asks a kind)
        self.kept, self.keeping = None, set()       # (where a value is kept; those being asked for)
        self.c, self.v, self.results = clean, clean.v, results
        self.names, self.uses = {}, collections.Counter()
        self.made = self.makes() if self.known else {}
        self.lying = {}
        self.handed = self.hands() if self.known else {}
        self.result = self.pick_result()
        self.leaves = self.pick_leaves()
        self.exits()
        self.prune()
        self.place()
        self.locals = 0

    # What the routine gives back: v0 or f0, when every way out sets it.
    def pick_result(self):
        outs = [self.c.out[b.n] for b in self.c.order if b.end[0] == 'ret' and not b.dead]
        for s in outs:
            for reg in KEPT:
                if reg in s and s[reg] != self.c.start.get(reg, ('v', reg)):
                    raise Unsupported('leaves ' + reg + ' changed')
            for reg in s:
                if reg[0] == 'f' and reg[1:].isdigit() and int(reg[1:]) >= 20 and s[reg] != ('v', reg):
                    raise Unsupported('leaves ' + reg + ' changed')

        def given(reg):
            some = [s.get(reg) for s in outs]
            if all(reg not in s or s[reg] == ('v', reg) for s in outs):
                return 'none'
            if any(s.get(reg, 0) is None or self.untold(s[reg], reg) for s in outs if reg in s) or any(reg not in s for s in outs):
                return 'part'
            return 'all' if all(x is not None for x in some) else 'part'
        got = {r: given(r) for r in ('v0', 'f0')}
        return self.results(got)

    def untold(self, x, reg, seen=None):
        """Whether the value can be what the caller left in the register: no result of this routine."""
        seen = set() if seen is None else seen
        if x == ('v', reg):
            return True
        if x[0] == 'v' and x[1] in self.v.joins and x[1] not in seen:
            seen.add(x[1])
            return any(y is None or self.untold(y, reg, seen) for y in self.v.joins[x[1]])
        return x[0] == 'v' and x[1] in self.v.defs and x[1] not in seen and self.untold(self.v.defs[x[1]], reg, seen | {x[1]})

    def pick_leaves(self):
        """The other registers some caller reads after it, as far as this routine changes them."""
        got, self.part = [], []
        for reg in sorted(getattr(self.results, 'live', ()), key=lambda r: (r[0] == 'f', number(r))):
            if reg == self.result or reg in getattr(self.results, 'void', ()):
                continue
            outs = [(b, self.c.out[b.n]) for b in self.c.order if b.end[0] == 'ret' and not b.dead]
            if all(s.get(reg, ('v', reg)) == ('v', reg) for _, s in outs):
                if any(reg in s and s[reg] != ('v', reg) for s in self.back()):
                    raise Unsupported('a register put back')
                continue
            values = [s.get(reg, ('v', reg)) for _, s in outs]
            if MIXED in values:
                raise Unsupported('leaves a register of two kinds')
            if any(x is None or self.untold(x, reg) for x in values):
                # A path leaves what was there before: no value of this routine's, unless a caller is seen to read it (the
                # others hand on what they find: nobody looks at it in the end).
                if reg not in getattr(self.results, 'sure', TEMPS) or reg in INT_ARGS and None not in values:
                    self.results.void.append(reg)
                    continue
                self.part.append(reg)   # as it was found: the caller puts its own there before the call
            got.append(reg)
            for b, s in outs:
                x = s.get(reg, ('v', reg))
                self.c.now = self.c.stmts[b.n]
                if reg in self.part:
                    if x == ('v', reg) and reg not in ARGUMENTS or x is None and reg not in self.c.after_plain:
                        continue        # there already
                    self.c.hand(reg, x or self.c.left_there(reg, self.c.now), True)
                    continue
                self.c.hand(reg, x)
        return tuple(got)

    def back(self):
        """The states of the blocks from which the routine can still return."""
        good, todo = set(), [b for b in self.c.order if b.end[0] == 'ret' and not b.dead]
        while todo:
            b = todo.pop()
            if b.n not in good:
                good.add(b.n)
                todo += b.before
        return [self.c.out[n] for n in good]

    def wrote(self):
        """The registers the draft sets: a mask of the integer ones (bit 0 HI and LO, 26 the accumulator, 27 the C flag)
        and of the float ones."""
        ints = floats = 0
        for state in self.back():
            for reg, x in state.items():
                if reg.startswith(('slot', 'let', 'vf', 'vq', 'up:')) or reg == 'pc' or x == ('v', reg) or reg in self.leaves:
                    continue
                if reg in ('hi', 'lo', 'hi1', 'lo1'):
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
                self.ret[b.n] = None if not self.result else ('kf' if self.result == 'f0' else 'k', 0) if b.dead else self.c.out[b.n][self.result]
                x, v = self.ret[b.n], self.c.v
                if self.result == 'v0' and x is not None and v.is_quad(x) and v.lanes(x) & 12 == 12:      # a vector left in v0: the low half
                    self.ret[b.n] = ('qlow', x)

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
            elif x[0] not in ('k', 'kf', 'kq', 'vone', 'vnone'):
                for y in x[1:]:
                    if isinstance(y, tuple):
                        need(y)
        perhaps = []
        waiting = [k for k in self.c.laid if k[2] is not None]
        for b in self.c.order:
            for s, xs in self.roots(b):
                if any(s is k[2] for k in waiting):
                    continue
                soft = self.c.r.soft.get(s[2], ()) if s[0] == 'call' else (0, 1) if any(s is x for x in self.c.soft_stores) else ()
                for k, x in enumerate(xs):
                    if k in soft:
                        perhaps.append(x)
                    else:
                        need(x)
        # First what the routine itself or a known callee reads, then what a callee not known may read. There, a path
        # that sets the register to nothing hands on what the last call left in it, as the original does.
        def resolve(firm):
            while todo:
                n = todo.pop()
                if n in self.v.defs:
                    need(self.v.defs[n])
                row = self.v.joins.get(n, ())
                if MIXED in row:
                    raise Unsupported('a loop value of two kinds')
                # A path that sets the register to nothing, or leaves there what the caller keeps in it: what the original
                # finds is garbage, so it reads it there only for a condition to discard. 0 here; the proof has the draft
                # start from random registers, and tells one that uses it.
                if firm and any(x is None or x[0] == 'v' and x[1] in KEPT_ACROSS for x in row):
                    zero = ('kf' if self.v.kinds[n] == 'f' else 'k', 0)
                    row = [zero if x is None or x[0] == 'v' and x[1] in KEPT_ACROSS else x for x in row]
                    for b in self.c.order:
                        if any(m == n for m, _ in self.c.joined.get(b.n, ())):
                            self.c.joined[b.n] = [(m, row) if m == n else (m, g) for m, g in self.c.joined[b.n]]
                    self.v.joins[n] = row
                if None in row:
                    for b in self.c.order:
                        if any(m == n for m, _ in self.c.joined.get(b.n, ())):
                            row = [x or self.c.left_there(self.v.registers[n], self.c.stmts[p.n]) for x, p in zip(row, b.before)]
                            self.c.joined[b.n] = [(m, row) if m == n else (m, g) for m, g in self.c.joined[b.n]]
                    if None in row:
                        raise Unsupported('a join not found')
                    self.v.joins[n] = row
                for x in row:
                    need(x)

        for firm in (True, False):
            resolve(firm)
            if firm:
                read = set(live)
                for x in perhaps:
                    need(x)
            while not firm and not todo:
                now = [k for k in waiting if k[3] in live]
                if not now:
                    break
                waiting = [k for k in waiting if k[3] not in live]
                for k in now:
                    need(k[1])
                    need(k[2][3])
                resolve(False)
        for b in self.c.order:
            self.c.stmts[b.n] = [s for s in self.c.stmts[b.n] if not any(s is k[2] for k in waiting)]
        # Perhaps what this routine was entered with: then its callers put theirs there too.
        self.passed = {reg for reg, x, _, name in self.c.laid if name in live and self.untold(x, reg)}
        self.soft = {n for n in live - read if n in INT_ARGS or n[0] == 'f' and n[1:].isdigit()}
        self.live = live
        for n in live:
            if n not in self.v.defs and n not in self.v.joins and n not in self.v.calls:
                ok = n == 'frame' or n in INT_ARGS or (n[0] == 'f' and n[1:].isdigit() and 12 <= int(n[1:]) < 20)
                if not ok and n not in TEMPS:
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
            elif x[0] not in ('k', 'kf', 'kq', 'vone', 'vnone'):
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
        return x[0] not in ('k', 'kf', 'kq', 'vone', 'vnone') and any(isinstance(y, tuple) and self.reads(y) for y in x[1:])

    @staticmethod
    def next(b):
        return b.end[1:] if b.end[0] == 'go' else b.end[2:] if b.end[0] == 'if' else ()

    # --- expressions: (text, precedence, type) ---------------------------------------------------------------------

    def name(self, n):
        if n not in self.names:
            if n == 'frame':
                self.names[n] = n
            elif n in INT_ARGS:
                self.names[n] = 'self' if n == 'a0' and self.own else 'a' + str(INT_ARGS.index(n))
            elif n[0] == 'f' and n[1:].isdigit() and int(n[1:]) >= 12:
                self.names[n] = 'x' + str(int(n[1:]) - 12)
            elif n in TEMPS:
                self.names[n] = 'given_' + n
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
        if n == -0x80000000:           # (-0x80000000 is unsigned in C++)
            return '(-0x7fffffff - 1)', 16, 'i32'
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
            return f'u32({"+" if re.match("[UI](8|16|32)\\[", e[0]) else ""}{e[0]})', 16, 'u32'     # (+: never read as a declaration)
        if want == 'i64' and e[2] == 'i32':
            return f'i64({e[0]})', 16, 'i64'
        if want == 'i64' and e[2] == 'u32':       # a word kept as unsigned: sign-extended as the register has it; else (lwu) not
            return (f'i64(i32({e[0]}))' if self.v.word(x) else f'i64({e[0]})'), 16, 'i64'
        raise Unsupported(f'converts {e[2]} to {want}')

    def two(self, a, op, b, p, t):
        return f'{self.wrap(a, 13 if p == 11 else p)} {op} {self.wrap(b, 13 if p == 11 else p + 1)}', p, t

    def makes(self):
        """value -> type, where the routine stores a class's method table in it: an argument, or a new object."""
        best = {}
        for code in self.c.stmts.values():
            for s in code:
                if s[0] != 'store' or s[1] not in ('i32', 'u32'):
                    continue
                x = self.v.low(s[3])
                made = x[0] == 'k' and self.known.made.get(x[1] & 0xffffffff)
                a, far = self.v.place(s[2]) if made and made[1] else (('k', 0), 0)
                if far != (made and made[2]):
                    continue
                while a[0] == 'v' and a[1] in self.v.defs:
                    a = self.v.low(self.v.defs[a[1]])
                # (the table of a part further in can be deeper in the tree than its class: the type built on more counts first)
                rank = a[0] == 'v' and (len(self.known.above(made[1])), made[0])
                if rank and rank > best.get(a[1], ((-1, -1),))[0]:
                    best[a[1]] = rank, made[1], made[2]
        # ... and new memory given to a constructor of its own, which does that
        new, deep = {}, {}
        for module, target, passed in self.v.sent:
            a = passed.get('a0')
            a = self.v.low(a) if a else ('k', 0)
            while a[0] == 'v' and a[1] in self.v.defs:
                a = self.v.low(self.v.defs[a[1]])
            t = a[0] == 'v' and a[1] in self.v.got and self.v.got[a[1]][1] in ALLOCATORS and self.known.given(module, target).get('a0')
            if t and a[1] not in best and len(self.known.above(t)) > deep.get(a[1], 0):
                new[a[1]], deep[a[1]] = t, len(self.known.above(t))
        return {**new, **{v: t for v, (_, t, _) in best.items()}}

    def root(self, x):
        """The value itself, behind its copies."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs and self.v.low(self.v.defs[x[1]])[0] == 'v':
            x = self.v.low(self.v.defs[x[1]])
        return x

    def unlocked(self):
        """The values that hold a number kept under a key: which key, and how far in, tells what they are."""
        left = [*self.v.defs.values(), *(s for code in self.c.stmts.values() for s in code), *(b.end for b in self.c.order)]
        while left:
            x = left.pop()
            left += [y for y in x if isinstance(y, (tuple, list))]
            if len(x) != 3 or x[0] != 'xor' or not isinstance(x[2], tuple) or x[2][0] != 'k':
                continue
            y = self.v.low(x[1])
            while y[0] == 'v' and y[1] in self.v.defs:
                y = self.v.low(self.v.defs[y[1]])
            if y[0] == 'load':
                of, far = self.v.place(y[2])
                t = self.known.keys.get((far, x[2][1] & 0xffffffff))
                if t and (of := self.root(of))[0] == 'v':
                    yield of[1], t

    def hands(self):
        """The values given to a class's methods as their object, or to routines that do so in their turn: at least of that
        class. (Of several classes: the one that is built on all the others, or nobody's.)"""
        to, lying = collections.defaultdict(set), collections.defaultdict(lambda: collections.defaultdict(set))
        for module, target, passed in self.v.sent:
            for reg, x in passed.items():
                t = reg in INT_ARGS and self.known.taken(module, target, reg)
                if t and x is not None and (y := self.root(x))[0] == 'v':
                    to[y[1]].add(t)
                elif t and x is not None:
                    of, far = self.v.place(x)
                    if 0 < far < 0x10000 and (of := self.root(of))[0] == 'v':
                        lying[of[1]][far].add(t)
        for n, t in self.unlocked():
            to[n].add(t)
        # ... and what a pointer to such an object was read from, where only one type has one there
        left = list(to)
        while left:
            n = left.pop()
            t = self.known.lowest(to[n])
            x = self.v.low(self.v.defs[n]) if t and n in self.v.defs else ('k', 0)
            if x[0] != 'load' or x[1] not in ('i32', 'u32'):
                continue
            of, far = self.v.place(x[2])
            of = self.root(of)
            holder = of[0] == 'v' and self.known.holder(far, t)
            if holder and holder not in to[of[1]]:
                to[of[1]].add(holder)
                left.append(of[1])
        # (an object that lies inside another is given by where: the same goes for what is there)
        self.lying = {n: {far: t for far, ts in there.items() if (t := self.known.lowest(ts))} for n, there in lying.items()}
        return {n: t for n, ts in to.items() if (t := self.known.lowest(ts))}

    def lying_text(self, base, offset):
        """A place in an object that lies inside the value's own one, by the object's field."""
        x = self.root(base) if self.lying else ('k', 0)
        there = x[0] == 'v' and self.lying.get(x[1])
        far = there and max((k for k in there if k <= offset), default=None)
        name = far and self.name_in(there[far], offset - far)
        return name and f'{hex(far)} + {name}'

    def asked_case(self, c):
        """(the place, whether it is so when the condition holds) of a condition that asks for one of a kind's cases."""
        if not self.known or not self.at or self.at not in self.known.cases:
            return None
        so = True
        while c[0] == 'not':
            c, so = c[1], not so
        if c[0] in ('eq', 'ne'):
            for x in c[1:3]:
                while x[0] not in ('k', 'v') and len(x) == 2:
                    x = x[1]
                if x[0] == 'k' and any(lo <= x[1] < hi for *_, lo, hi, _ in self.known.cases[self.at]):
                    return x[1], so == (c[0] == 'eq')
        return None

    def object_at(self, x, deep=0):
        """(type, offset) when the value is known to be a place in an object."""
        at = self.object_of(x, deep)
        if at and at[1] or not self.handed:
            return at
        x = self.root(x)
        t = x[0] == 'v' and self.handed.get(x[1])
        return (t, 0) if t and (not at or t != at[0] and self.known.lowest({t, at[0]}) == t) else at      # (handed on as one of its kinds)

    def body_of(self, n, deep):
        """The type of a part of a file that an object is made from: by the kind of the next object made."""
        x = self.v.low(self.v.defs[n])
        for one in x[1:3] if x[0] == 'add' else ():
            one = self.v.low(one)
            while one[0] == 'v' and one[1] in self.v.defs:
                one = self.v.low(self.v.defs[one[1]])
            at = one[0] == 'load' and one[1] in ('i32', 'u32') and self.object_at(one[2], deep + 1)
            if not at or at not in self.known.bodies:
                continue
            for m in sorted((m for m in self.v.slot_got if int(m[1:]) > int(n[1:])), key=lambda m: int(m[1:])):
                slot, table, second = self.v.slot_got[m]
                of = self.table_of(table)
                kinds = of and next((k for t in self.known.above(of) if (k := self.known.bodies[at].get((t, slot)))), None)
                if kinds:
                    second = self.v.low(second) if second else ('?',)
                    return kinds.get('*') or second[0] == 'k' and kinds.get(second[1]) or None
        return None

    def kept_as(self, n, deep):
        """A value that nothing else tells the type of (new memory, mostly): what the fields it is kept in point to, where those agree."""
        if self.kept is None:
            self.kept = collections.defaultdict(list)
            for code in self.c.stmts.values():
                for s in code:
                    if s[0] != 'store' or s[1] not in ('i32', 'u32'):
                        continue
                    left, seen = [s[3]], set()
                    while left:
                        x = left.pop()
                        x = x and self.root(x)
                        if x and x[0] == 'v' and x[1] not in seen:
                            seen.add(x[1])
                            self.kept[x[1]].append(s[2])
                            if x[1] in self.v.joins:
                                left += self.v.joins[x[1]]
        if n in self.keeping or len(self.keeping) > 3:
            return None
        self.keeping.add(n)
        found = {t[0] for a in self.kept.get(n, ()) if (t := self.object_of(('load', 'i32', a), deep + 1)) and not t[1]}
        self.keeping.discard(n)
        found = found and self.known.lowest(found) or None
        return None if found in ('DmaTag', 'GifTag', 'PackedColour') and n not in self.v.got else found     # (a packet's beginning: its words have names of their own)

    def object_of(self, x, deep):
        """object_at by where the value comes from: the routine's own object, one a global or a field points to, an element
        of an array of them."""
        x = self.v.low(x)
        if x[0] == 'v':
            if x[1] in self.made:
                return self.made[x[1]], 0
            if (x[1] in INT_ARGS or x[1] == 'v1') and x[1] not in self.v.defs and x[1] not in self.v.joins:
                return (self.given[x[1]], 0) if x[1] in self.given else None
            if x[1] in self.v.got:
                module, target, passed = self.v.got[x[1]]
                second = self.v.low(passed.get('a1', ('k', 0)))
                t = self.known.returned(module, target, second)
                while self.at and self.known.finds and second[0] == 'v' and second[1] in self.v.defs:
                    second = self.v.low(self.v.defs[second[1]])
                if self.at and self.known.finds and second[0] == 'load':
                    t = self.known.finds.get((*self.at, target, self.v.place(self.v.low(second[2]))[1]), t)
                if not t and self.at and self.known.fresh and (size := self.v.low(passed.get('a0', ('k', 0))))[0] == 'k':
                    t = self.known.fresh.get((*self.at, size[1]))
                if not t and self.at and self.known.takes:
                    t = self.known.takes.get((*self.at, target))
                if (module or 'main', target) in self.known.hands_back and 'a0' in passed and deep < 40:
                    own = self.object_at(passed['a0'], deep + 1)
                    if own and not own[1] and own[0] != t and (not t or any(u.name == t for u in self.known.line(self.known.types[own[0]]))):
                        t = own[0]
                if not t and deep < 20:
                    t = self.kept_as(x[1], deep)
                return (t, 0) if t else None
            if x[1] in self.v.slot_got:
                slot, table, second = self.v.slot_got[x[1]]
                of = self.table_of(table)
                there = of and self.known.types[of].slot(slot)
                if made := second and of and self.known.makes_by(of, slot, self.v.low(second)):
                    return made, 0
                if self.known and self.at and (made := self.known.takes.get((*self.at, -slot))):
                    return made, 0
                return (there[0].gives[slot], 0) if there and there[0].gives[slot] else None
            if x[1] in self.v.joins:
                return self.one_of(x) or not self.joining and (t := self.kept_as(x[1], deep)) and (t, 0) or None
            if x[1] in self.v.defs and self.known.bodies and deep < 20 and (t := self.body_of(x[1], deep)):
                return t, 0
            at = self.object_at(self.v.defs[x[1]], deep + 1) if x[1] in self.v.defs and deep < 40 else None
            return at or not self.joining and x[1] in self.v.defs and (t := self.kept_as(x[1], deep)) and (t, 0) or None
        if x[0] == 'load' and x[1] in ('i32', 'u32'):
            a = self.v.low(x[2])
            if a[0] == 'k':
                p = self.known.pointers.get(a[1] & 0xffffffff)
                if p and p[1]:
                    return p[1], 0
            at = self.object_at(a, deep + 1)
            while not at and a[0] == 'v' and a[1] in self.v.defs and a[1] not in self.made:     # (an address kept in a value)
                a = self.v.low(self.v.defs[a[1]])
            f = at and self.known.types[at[0]].field(at[1]) or not at and a[0] == 'add' and a[2][0] == 'k' and (self.row(a[1], a[2][1]) or self.row_walked(a[1], a[2][1]))
            f = f or not at and (a[0] != 'add' or a[2][0] != 'k') and (self.row(a, 0) or self.row_walked(a, 0)) or f
            if not f and not at and a[0] == 'add' and a[2][0] == 'k' and (inside := self.row_inside(a[1], a[2][1])):
                f = inside[1]
            t = f[2] if f else at and self.at and self.known.pointed(self.at[0], *at)
            if at and self.case and (k := next((k for of, far, lo, hi, k in self.known.cases[self.at] if far == at[1] and lo <= self.case < hi and of in self.known.above(at[0])), None)):
                return k, 0
            t = t or (not at or f and not f[2]) and self.linked(a)
            if self.at and self.known.loads and (k := self.known.loads.get((self.at[1], self.v.place(a)[1]))):
                if not t or any(u.name == t for u in self.known.line(self.known.types[k])) or at and at[0] == 'PackEntry':     # (what an entry's kind makes)
                    t = k
            return (t, 0) if t else None
        if x[0] == 'or' and x[2] in (('k', 0x20000000), ('k', 0x30000000)) or x[0] == 'and' and x[2] == ('k', 0xfffffff):
            return self.object_at(x[1], deep + 1)       # (past the cache: the same place by its other address)
        if x[0] == 'and' and x[2][0] == 'k' and x[2][1] in (-16, -64, -128):     # (rounded up to where a transfer may start: what is read there)
            up = self.v.low(x[1])
            return self.object_at(up[1], deep + 1) if up[0] == 'add' and up[2] == ('k', ~x[2][1]) else None
        if x[0] == 'k':
            for start, size, _, t in self.known.objects:
                if 0 <= (far := (x[1] & 0xffffffff) - start) < size:
                    return t, far % (self.known.types[t].size or size)     # (longer than its type: a table of them)
            return None
        if x[0] == 'add':
            if x[2][0] == 'k':
                out = self.outside(x[1], x[2][1])
                at = out[2:] if out else self.object_at(x[1], deep + 1)
                if at:
                    held = self.known.types[at[0]].held(at[1] + x[2][1])
                    if held and held[2].name:
                        return self.deeper(held[2].name, (at[1] + x[2][1] - held[3]) % (held[2].size or 1 << 30))
                    size = self.known.types[at[0]].size
                    if size and at[1] == 0 and x[2][1] > size and x[2][1] % size and deep < 20 and self.next_row(at[0], x[1], x[2][1]):
                        return at[0], x[2][1] % size    # (in one of the records after the one that the pointer is at)
                    return at[0], 0 if size and not (at[1] + x[2][1]) % size else at[1] + x[2][1]    # (whole ones on: another of a table's)
                t, step = self.stepped(x[1])
                if step and self.numbered_from_the_top(t, x[2][1], step):
                    return self.object_at(('add', x[1], ('k', x[2][1] - 8 * step)), deep + 1)
                if step and self.counted_from_one(t, x[2][1], step):
                    return self.object_at(('add', x[1], ('k', x[2][1] + step)), deep + 1)
                held = t and self.known.types[t].held(x[2][1], step)
                return self.deeper(held[2].name, (x[2][1] - held[3]) % held[2].size) if held and held[2].name and x[2][1] - held[3] < 2 * step else None
            for one, other in ((x[1], x[2]), (x[2], x[1])):
                n = self.v.low(one)
                while n[0] == 'v' and n[1] in self.v.defs:
                    n = self.v.low(self.v.defs[n[1]])
                if n[0] == 'mul' and n[2][0] == 'k':
                    at = self.object_at(other, deep + 1)
                    if at and self.known.types[at[0]].size == n[2][1]:
                        return at
                if n[0] == 'load' and n[1] in ('i32', 'u32') and deep < 20:      # (how far into its file something is)
                    at = self.object_at(n[2], deep + 1)
                    if t := at and self.known.types[at[0]].far(at[1]):
                        return t, 0
            if at := self.row_of(x, deep):
                return at
            t, step = self.stepped(x)
            held = step and self.known.types[t].held(0, step)
            return (held[2].name, 0) if held and held[2].name and held[2].size == step else None
        return None

    def deeper(self, t, at):
        """(type, how far in) of a place in a record, by the innermost record that the place is in."""
        while at and (held := self.known.types[t].held(at)) and held[2].name:
            t, at = held[2].name, (at - held[3]) % (held[2].size or 1 << 30)
        return t, at

    def outside(self, x, offset):
        """names.within of the routine's own object, where the offset leaves it for the one around it."""
        out = self.known and self.at and self.known.within.get(self.known.key(*self.at))
        part = self.known and self.at and self.known.partway.get((self.at[0] or 'main', self.at[1]))
        out = (None, None, *part) if part else out
        if not out or self.root(x) != ('v', 'a0') or 'a0' in self.v.defs or 'a0' in self.v.joins:
            return None
        if part:        # (nothing but a class table is the base's own)
            return out if offset else None
        size = self.known.types[out[0]].held(out[3])[2].size
        return out if offset < 0 or size and offset >= size else None

    def outside_text(self, x, offset):
        """The offset by the names of the object around: back to its beginning, then the field."""
        out = self.outside(x, offset)
        if not out:
            return None
        far = out[3] + offset
        name = far and self.name_in(out[2], far)
        if not out[0]:
            return f'- {out[3]:#x}' + (f' + {name}' if name else '') if name or not far else None
        return f'- {out[0]}::{out[1]}' + (f' + {name}' if name else '') if name or not far else None

    def row_of(self, x, deep=0):
        """object_at of a table of objects with an offset added that steps by whole ones (a loop's, mostly)."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs:
            x = self.v.low(self.v.defs[x[1]])
        for table, far in ((x[1], x[2]), (x[2], x[1])) if x[0] == 'add' and x[2][0] != 'k' else ():
            y = self.v.low(table)
            while y[0] == 'v' and y[1] in self.v.defs:
                y = self.v.low(self.v.defs[y[1]])
            at = y[0] == 'load' and self.object_at(y, deep + 1)
            size = at and at[1] == 0 and self.known.types[at[0]].size
            if size and size >= 4 and self.whole(far, size, set()):
                return at
        return None

    def fixed_row(self, x, seen=()):
        """object_at of a record of a table that lies at a fixed address, however many of them on the pointer has gone."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs and x[1] not in self.v.got:
            x = self.v.low(self.v.defs[x[1]])
        if x[0] == 'k':
            for start, size, _, t in self.known.objects:
                own = self.known.types[t].size
                if own and own < size and 0 <= (far := (x[1] & 0xffffffff) - start) < size:
                    return None if far % own else (t, 0)
            return None
        if x[0] == 'add' and x[2][0] == 'k':
            at = self.fixed_row(x[1], seen)
            return at if at and x[2][1] % self.known.types[at[0]].size == 0 else None
        if x[0] != 'v' or x[1] not in self.v.joins or len(seen) > 6:
            return None
        ways = [y for y in self.v.joins[x[1]] if not self.steps_on(y, x[1])]
        if x[1] in seen or not ways or any(y is None for y in ways):
            return None
        found = {self.fixed_row(y, (*seen, x[1])) for y in ways}
        at = found.pop() if len(found) == 1 else None
        size = at and self.known.types[at[0]].size
        return at if at and all(self.steps_on(y, x[1]) % size == 0 for y in self.v.joins[x[1]] if self.steps_on(y, x[1])) else None

    def steps_on(self, y, name):
        """How far on from the joined value itself another way of it is, or None."""
        y = y and self.v.low(y)
        while y and y[0] == 'v' and y[1] in self.v.defs and y[1] not in self.v.got:
            y = self.v.low(self.v.defs[y[1]])
        return y[2][1] if y and y[0] == 'add' and y[2][0] == 'k' and self.v.low(y[1]) == ('v', name) else None

    def terms(self, x, times, into):
        """Adds the value, so many times, to a sum: {what: how many times}, numbers under None."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs and x[1] not in self.v.got:
            x = self.v.low(self.v.defs[x[1]])
        if x[0] == 'k':
            into[None] += x[1] * times
        elif x[0] in ('mul', 'shl') and x[2][0] == 'k':
            self.terms(x[1], times * (x[2][1] if x[0] == 'mul' else 1 << (x[2][1] & 31)), into)
        elif x[0] in ('add', 'sub'):
            self.terms(x[1], times, into)
            self.terms(x[2], times if x[0] == 'add' else -times, into)
        else:
            into[x] += times

    def whole(self, x, size, seen):
        """Is the value a multiple of the size, whichever way it comes?"""
        into = collections.Counter()
        self.terms(x, 1, into)
        for of, times in into.items():
            left = size // math.gcd(size, times)
            if left == 1 or of in seen and left == size:    # (a loop's own value: as whole as what it starts from and steps by)
                continue
            if of is None or of[0] != 'v' or of[1] not in self.v.joins or len(seen) > 6:
                return False
            ways = self.v.joins[of[1]]
            if any(y is None or not self.whole(y, left, seen | {of} if left == size else {of}) for y in ways):
                return False
        return True

    def table_of(self, table):
        """The type of the object whose class table this value is."""
        table = self.v.low(table)
        while table[0] == 'v' and table[1] in self.v.defs:
            table = self.v.low(self.v.defs[table[1]])
        at = table[0] == 'load' and table[1] in ('i32', 'u32') and self.object_at(table[2])
        there = at and self.known.types[at[0]].field(at[1])     # (a table further in, or something else that lies first)
        return at[0] if at and (there[1] == 'table' if there else at[1] == 0) else None

    def one_of(self, x):
        """object_at of a value that comes from several ways: the same place in all of them, null pointers aside."""
        if x[1] in self.joined:
            return self.joined[x[1]]
        if x[1] in self.joining or len(self.joining) > 6:       # (a pointer that a loop steps on)
            return None
        if part := self.cast_of(x):
            self.joined[x[1]] = part, 0
            return part, 0
        got, steps, strides, others = self.ways_of(x, False)
        if not got and others:
            got = self.ways_of(x, True)[0]
        if not got and steps and x[1] not in self.joining and None not in self.v.joins[x[1]]:
            self.joining.add(x[1])      # (none of them a step of its own: this or that place in what another one is at)
            ways = [self.object_at(y) for y in self.v.joins[x[1]]]
            self.joining.discard(x[1])
            got = self.one_place(ways) if None not in ways else None
        if not got and self.at and len(set(steps)) == 1 and not strides:
            got = self.known.walks.get((self.at, steps[0]))     # (as the layouts say: what this routine's loops step over)
        if not self.joining:
            self.joined[x[1]] = got
        return got

    def ways_of(self, x, round):
        """one_of: (what it finds, the steps, the strides, whether other pointers with several ways step on to this one). Going round:
        such pointers' own ways count too, as in a sort whose inner loop steps back from where the outer one stands."""
        ring, todo, ways, steps, far, links, away = {x[1]}, [x[1]], set(), [], [], [], []
        while todo:
            for y in self.v.joins[todo.pop()]:
                y = y and self.v.low(y)
                while y and y[0] == 'v' and y[1] in self.v.defs and y[1] not in self.made and y[1] not in self.v.got:
                    y = self.v.low(self.v.defs[y[1]])
                if y and y[0] == 'v' and y[1] in self.v.joins and y[1] not in self.made:
                    if y[1] not in ring:
                        ring.add(y[1])
                        todo.append(y[1])
                elif y and y[0] == 'add' and y[2][0] == 'k' and (of := self.root(y[1]))[0] == 'v' and of[1] in self.v.joins:
                    steps.append((of[1], y))
                    if round and of[1] not in ring and of[1] not in self.made:
                        ring.add(of[1])
                        todo.append(of[1])
                elif y and y[0] == 'add' and (by := [k for k in map(self.told_by_a_joined, y[1:3]) if k and self.known.far_places.get(k[1])]):
                    away.append((*by[0], y))          # (as far into the file as what the pointer is at says)
                elif y and y[0] == 'add' and (by := [(of[1], n, y) for a, n in ((y[1], y[2]), (y[2], y[1]))
                                                     if (of := self.root(a))[0] == 'v' and of[1] in self.v.joins and of[1] not in self.made]):
                    far.append(by)          # (on by so many: whole ones, if the pointer is one the loop steps on)
                elif y and y[0] == 'load' and y[1] in ('i32', 'u32') and (a := self.v.low(y[2]))[0] == 'add' and a[2][0] == 'k' \
                        and (of := self.root(a[1]))[0] == 'v' and of[1] in self.v.joins and of[1] not in self.made:
                    links.append((of[1], a[2][1], y))       # (the next of a list, if it is a link of the pointer itself)
                elif y != ('k', 0):
                    ways.add(y)
        strides = []
        for by in far:
            if on := [n for of, n, _ in by if of in ring]:
                strides.append(on[0])
            else:
                ways.add(by[0][2])
        ways |= {y for of, _, y in away if of not in ring}
        away = {n for of, n, _ in away if of in ring}
        ways |= {y for of, y in steps if of not in ring} | {y for of, _, y in links if of not in ring}
        links = [(n, y) for of, n, y in links if of in ring]
        others = any(of not in ring and of not in self.made for of, y in steps)
        steps = [y[2][1] for of, y in steps if of in ring]
        got, seen = None, set()
        if None not in ways and 0 < len(ways) < 40:
            ring = ring - self.joining
            self.joining |= ring
            for y in ways:
                seen.add(self.object_at(y))
                if None in seen:
                    break
            if None not in seen and len({at for _, at in seen}) > 1:
                seen = {self.one_place(seen)}
            if seen and None not in seen and len({at for _, at in seen}) == 1:
                types = [self.known.above(t) for t, _ in seen]
                common = [t for t in types[0] if all(t in other for other in types)]
                at = next(iter(seen))[1]
                size = common and self.known.types[common[0]].size
                if common and (len(seen) == 1 or at == 0) and (not (steps or strides) or size and not any(n % size for n in steps)
                                                              and all(self.whole(n, size, frozenset()) for n in strides)):
                    got = common[0], at     # (stepping on by whole objects: at one of a table's)
                    if at == 0 and steps and min(steps) > size:
                        self.strides[x[1]] = min(steps)
            if got and away and not all((t := self.known.types[got[0]].far(got[1] + n)) and t in self.known.above(got[0]) for n in away):
                got = None
            if got and links and got[1] == 0 and not steps and not strides and {n for n, _ in links} <= {4, 8} and all(map(self.of_a_typed_list, ways)):
                links = []
            if got and links:
                got = not steps and not strides and self.listed(*got, {n for n, _ in links}) or self.alike({got, *(self.object_at(y) for _, y in links)})
            self.joining -= ring
        return got, steps, strides, others

    def one_place(self, places):
        """What one or another place in an object is the beginning of, if all are of records of a type."""
        first, *rest = [self.begins(*of) for of in places]
        return next(((t, 0) for t in first if all(t in r for r in rest)), None)

    def begins(self, t, at):
        """The types of the records that begin at a place in an object, the outermost first."""
        found = []
        while t not in found:
            if not at:
                found.append(t)
            held = self.known.types[t].held(at)
            if not held or not held[2].name:
                break
            t, at = held[2].name, (at - held[3]) % held[2].size if held[2].size else at - held[3]
        return found

    def told_by_a_joined(self, x):
        """(the value of several ways, how far on) of the pointer that a number was read by."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs and x[1] not in self.made:
            x = self.v.low(self.v.defs[x[1]])
        if x[0] != 'load' or x[1] not in ('i32', 'u32'):
            return None
        a = self.v.low(x[2])
        a, n = (a[1], a[2][1]) if a[0] == 'add' and a[2][0] == 'k' else (a, 0)
        of = self.root(a)
        return (of[1], n) if of[0] == 'v' and of[1] in self.v.joins and of[1] not in self.made else None

    def of_a_typed_list(self, y):
        """Whether a value is the first or last of a list whose type names its members (ListOfDoors): then they all are such."""
        at = y[0] == 'load' and self.object_at(y[2])
        f = at and self.known.types[at[0]].field(at[1])
        return bool(f and f[2] and at[1] in (4, 8) and f[0].name not in ('List', 'SceneList') and 'List' in self.known.above(f[0].name))

    def alike(self, ways):
        """(type, 0) of what objects of several types have in common."""
        if None in ways or len(ways) > 1 and any(at for _, at in ways):
            return None
        above = [self.known.above(t) for t, _ in ways]
        return next(((t, next(iter(ways))[1]) for t in above[0] if all(t in other for other in above)), None)

    def listed(self, t, at, links):
        """one_of a loop that steps through a list: what the first one and those that the links point to have in common."""
        while at == 0:
            to = {f and f[2] for f in (self.known.types[t].field(n) for n in links)}
            if None in to or 0 in to or '' in to:
                return None
            wider = [u for u in to if u != t and t not in self.known.above(u)]
            if not wider:
                return t, 0
            if not (above := [u for u in self.known.above(t) if all(u in self.known.above(w) for w in wider)]) or above[0] == t:
                return None
            t = above[0]
        return None

    def linked(self, a):
        """The type of a list's member, loaded in a loop that begins at the list and steps from member to member: the list's
        link and a member's own both point to it."""
        if a[0] != 'add' or a[2][0] != 'k' or (of := self.root(a[1]))[0] != 'v' or of[1] not in self.v.joins or of[1] in self.made:
            return None
        begins, steps = set(), {a[2][1]}
        for y in self.v.joins[of[1]]:
            y = y and self.root(y)
            while y and y[0] == 'v' and y[1] in self.v.defs and y[1] not in self.made and y[1] not in self.v.got:
                y = self.v.low(self.v.defs[y[1]])
            if not y:
                return None
            if y == of:
                continue
            if y[0] == 'load' and (b := self.v.low(y[2]))[0] == 'add' and b[2][0] == 'k' and self.root(b[1]) == of:
                steps.add(b[2][1])
            else:
                begins.add(y)
        if len(steps) != 1 or not begins or of[1] in self.joining:
            return None
        step, got, typed = steps.pop(), set(), True
        self.joining.add(of[1])
        for y in begins:
            at = self.object_at(y)
            f = at and self.known.types[at[0]].field(at[1] + step)
            got.add(f and f[2])
            typed = typed and f and at[1] == 0 and step in (4, 8) and f[0].name not in ('List', 'SceneList') and 'List' in self.known.above(f[0].name)
        self.joining.discard(of[1])
        t = got.pop() if len(got) == 1 else None
        f = t and self.known.types[t].field(step)
        return t if f and f[2] == t or t and typed else None

    def cast_of(self, x):
        """The part's type when the value is a table's record taken for a part of it: record != 0 ? record + n : record."""
        ways = [self.root(y) if y else None for y in self.v.joins[x[1]]]
        if len(ways) != 2 or None in ways:
            return None
        ways = [self.v.low(self.v.defs[y[1]]) if y[0] == 'v' and y[1] in self.v.defs else y for y in ways]
        for whole, part in (ways, ways[::-1]):
            if part[0] != 'add' or part[2][0] != 'k' or part[2][1] <= 0:
                continue
            of = self.root(part[1])
            of = self.v.low(self.v.defs[of[1]]) if of[0] == 'v' and of[1] in self.v.defs else of
            if of != whole or of[0] != 'add':
                continue
            for table in of[1:3]:
                t = self.root(table)
                t = self.v.low(self.v.defs[t[1]]) if t[0] == 'v' and t[1] in self.v.defs else t
                at = t[0] == 'load' and t[1] in ('i32', 'u32') and self.object_at(t[2])
                if at and (cast := self.known.types[at[0]].cast(at[1])):
                    return cast
        return None

    def stepped(self, x):
        """(type, step) of an object's address with an index times a step added, or stepped on in a loop."""
        if x in self.stepping:  # a pointer that a loop makes from itself
            return None, 0
        self.stepping.add(x)
        try:
            return self.step_of(x)
        finally:
            self.stepping.discard(x)

    def step_by(self, x):
        """How many bytes a number of rows steps by: the factor of n * 6, or of ((n - 1) * 2 + n - 1) * 2; 0: none."""
        if x[0] == 'mul' and x[2][0] == 'k':
            of = self.root(x[1])
            of = self.v.low(self.v.defs[of[1]]) if of[0] == 'v' and of[1] in self.v.defs else of
            if of[0] not in ('mul', 'shl', 'add', 'sub'):
                return x[2][1]
        if x[0] not in ('mul', 'shl', 'add', 'sub'):
            return 0
        into = collections.Counter()
        self.terms(x, 1, into)
        by = math.gcd(*into.values())
        return by if len(into) > 1 - (None in into) and len(into) <= 3 and by > 2 else x[2][1] if x[0] == 'mul' and x[2][0] == 'k' else 0

    def step_of(self, x):
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs:
            x = self.v.low(self.v.defs[x[1]])
        if x[0] == 'add':
            for one, other in ((x[1], x[2]), (x[2], x[1])):
                n = self.v.low(one)
                while n[0] == 'v' and n[1] in self.v.defs:
                    n = self.v.low(self.v.defs[n[1]])
                step = other[0] != 'k' and self.step_by(n)
                at = step and self.object_at(other)
                if at and at[1] == 0:
                    return at[0], step
                if step and not at:         # (rows of rows)
                    t, further = self.stepped(other)
                    if t:
                        return t, math.gcd(step, further)
        if x[0] == 'v' and x[1] in self.v.joins:
            types, steps = set(), set()
            for y in self.v.joins[x[1]]:
                if y is None:
                    return None, 0
                y = self.v.low(y)
                while y[0] == 'v' and y[1] in self.v.defs:
                    y = self.v.low(self.v.defs[y[1]])
                if y == x:
                    continue
                if y[0] == 'add' and self.v.low(y[1]) == x and y[2][0] == 'k':
                    steps.add(y[2][1])
                else:
                    at = y[0] in ('v', 'load', 'add') and self.object_at(y)
                    types.add(at[0] if at and at[1] == 0 else None)
            if len(types) == 1 and None not in types and len(steps) == 1 and min(steps) > 0:
                return types.pop(), steps.pop()
        return None, 0

    def row(self, x, offset):
        """The field when x is an object and an index into the row of values at the offset."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs:
            x = self.v.low(self.v.defs[x[1]])
        for one in x[1:3] if x[0] == 'add' else ():
            at = one[0] != 'k' and self.object_at(one)
            f = at and at[1] == 0 and self.known.types[at[0]].field(offset)
            if f and offset in f[0].rows:
                return f
        return None

    def row_walked(self, x, offset):
        """The field when a loop steps from an object on by the four bytes of a value of the row at the offset."""
        t, step = self.stepped(x)
        f = t and step == 4 and self.known.types[t].field(offset)
        return f if f and offset in f[0].rows else None

    def row_inside(self, x, offset):
        """(the record's name in the object, the field) when the row of values lies in a record inside the object."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs:
            x = self.v.low(self.v.defs[x[1]])
        ways = [at[0] for one in (x[1:3] if x[0] == 'add' else ()) if one[0] != 'k' and (at := self.object_at(one)) and at[1] == 0]
        t, step = self.stepped(x)
        for t in ways + [t] * (step == 4):
            held = t and self.known.types[t].held(offset)
            if held and held[2].name and offset - held[3] < (held[2].size or 1 << 30):
                f = held[2].field(offset - held[3])
                if f and offset - held[3] in f[0].rows:
                    return f'{held[0].name}::{held[1]}', f
        return None

    def told(self):
        """What this routine's calls say of the arguments of others: (module, address, register, type)."""
        out = set()
        for module, target, passed in self.v.sent if self.known else ():
            for reg, x in passed.items():
                at = reg in INT_ARGS and x is not None and x[0] in ('v', 'load', 'add', 'k') and self.object_at(x)
                if at and at[1] == 0:
                    out.add((module, target, reg, at[0]))
        if self.known and self.at and 'a0' in self.made:
            out.add((*self.at, 'a0', self.made['a0']))
        for n, t in self.handed.items() if self.at else ():
            if n in INT_ARGS and n not in self.v.defs and n not in self.v.joins:
                out.add(('<', *self.at, n, t))
            x = self.v.low(self.v.defs[n]) if n in self.v.defs else ('k', 0)
            at = x[0] == 'load' and x[1] in ('i32', 'u32') and self.object_at(x[2])
            if at and 0 < at[1] < self.known.types[at[0]].size and not self.known.types[at[0]].field(at[1]):
                out.add(('<*', self.at[0], *at, t))
        if self.known and self.at and self.result == 'v0':
            back = {self.new(self.c.out[b.n]['v0']) for b in self.c.order if b.end[0] == 'ret' and not b.dead} - {0}
            if len(back) == 1 and None not in back:
                out.add((*self.at, 'v0', back.pop()))
        for code in self.c.stmts.values() if self.known and self.at else ():
            for s in code:
                if s[0] == 'store' and s[1] in ('i32', 'u32') and (at := self.object_at(s[2])) and not self.known.types[at[0]].field(at[1]):
                    t = self.new(s[3])
                    if t != 0:
                        out.add(('*', self.at[0], at, t))
        # one object copied to another, field by field: both are of one type
        alike = collections.Counter()
        for code in self.c.stmts.values() if self.known and self.at else ():
            for s in code:
                x = self.v.low(s[3]) if s[0] == 'store' else ('k', 0)
                while x[0] == 'v' and x[1] in self.v.defs:
                    x = self.v.low(self.v.defs[x[1]])
                if x[0] == 'load':
                    (to, i), (of, j) = self.v.place(s[2]), self.v.place(x[2])
                    if i == j and to != of and to[0] == of[0] == 'v':
                        alike[to, of] += 1
        for (to, of), n in alike.items():
            for x, y in ((to, of), (of, to)) if n >= 8 else ():
                at = self.object_at(y)
                if x[1] in INT_ARGS and at and at[1] == 0:
                    out.add((*self.at, x[1], at[0]))
        out |= {('?', *key, n) for key, n in collections.Counter((of, offset) for (_, offset), of in self.missed.items()).items()}
        return out

    def new(self, x, seen=()):
        """The type of an object given back; 0: none is (a null pointer), None: not known."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs and x[1] not in self.made:
            x = self.v.low(self.v.defs[x[1]])
        if x[0] == 'k' and x[1] == 0:
            return 0
        if x[0] == 'v' and x[1] in self.v.joins and x[1] not in self.made:
            if x[1] in seen or len(seen) > 8:
                return 0
            some = {None if y is None else self.new(y, (*seen, x[1])) for y in self.v.joins[x[1]]} - {0}
            return some.pop() if len(some) == 1 else None if some else 0
        at = x[0] in ('v', 'load') and self.object_at(x)
        return at[0] if at and at[1] == 0 else None

    def field_name(self, base, offset):
        name = self.find_name(base, offset) or self.known and base[0] != 'k' and self.lying_text(base, offset)
        if not name and self.known and base[0] != 'k':
            of = self.missed.setdefault((base, offset), self.source(base))
            if self.marks and (of[:1].isupper() and ' ' not in of or re.fullmatch(r'table of (?!PacketCursor)\w+', of)):
                return f'{offset if offset < 10 else hex(offset)}/*{of}*/'
        return name

    def source(self, x, seen=()):
        """Where an object without a name for the field, or without a type, comes from (--missing)."""
        at = self.object_at(x)
        if at:
            return at[0] + (f'+{at[1]:x}' if at[1] else '')
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs and x[1] not in self.v.got:
            x = self.v.low(self.v.defs[x[1]])
        if x[0] == 'v' and x[1] in self.v.got:
            return 'back from {}_{:06x}'.format(*self.v.got[x[1]][:2])
        if x[0] == 'v' and x[1] in INT_ARGS:
            return '{}_{:06x} '.format(*self.at) + x[1]
        if x[0] == 'load':
            a = self.v.low(x[2])
            of = self.object_at(a)
            if of and of[1] == 0:
                return 'table of ' + of[0]
            if a[0] == 'k':
                return f'[{a[1] & 0xffffffff:x}]'
            if a[0] == 'add' and a[2][0] == 'k':
                return f'[{self.find_name(a[1], a[2][1]) or self.source(a[1], seen) + f"+{a[2][1]:x}"}]' if len(repr(a)) < 400 else 'a chain'
        if x[0] == 'v' and x[1] in self.v.joins:
            if x in seen or len(seen) > 3:
                return 'itself'
            ways = sorted({'none' if y is None else self.source(y, (*seen, x)) for y in self.v.joins[x[1]] if y != ('k', 0)} - {'itself'})
            return ' or '.join(ways[:3]) + (' ...' if ways[3:] else '')
        if x[0] == 'v' and x[1] == 'frame' or x[0] == 'frame':
            return 'the stack'
        if x[0] == 'add':
            return ('stepped ' if x[2][0] == 'k' else 'indexed ') + self.source(x[1], seen)
        return 'a ' + x[0]

    def find_name(self, base, offset):
        if not self.known or base[0] == 'k':
            return None
        of = self.table_of(base)
        slot = of and self.known.types[of].slot(offset)
        if slot:
            return f'{slot[0].name}::{slot[1]}'
        at = self.object_at(base)
        if at and at[1]:
            return None
        t, step = (at[0], 0) if at else self.stepped(base)
        if at:
            return self.name_in(t, offset) or self.next_row(t, base, offset)
        if step and self.counted_from_one(t, offset, step) and (name := self.name_in(t, offset + step, step, False)):
            return f'(-{hex(step)}) + {name}'
        if name := t and self.name_in(t, offset, step, False):
            return name
        if step and self.numbered_from_the_top(t, offset, step) and (name := self.name_in(t, offset - 8 * step, step, False)):
            return f'{hex(8 * step)} + {name}'
        f = self.row(base, offset) or step == 4 and self.known.types[t].field(offset)
        if f and offset in f[0].rows:
            return f'{f[0].name}::{f[1]}'
        if not f and (inside := self.row_inside(base, offset)):
            return f'{inside[0]} + {inside[1][0].name}::{inside[1][1]}'
        t, step = (t, step) if step else self.several(base)
        return t and (self.name_in(t, offset, step, False) or self.known.types[t].name_in_row(offset, step))

    def several(self, x):
        """(type, step) of an object's address with a number added that a loop counts on by more than one: it takes so many
        of a row at a time."""
        x = self.v.low(x)
        while x[0] == 'v' and x[1] in self.v.defs:
            x = self.v.low(self.v.defs[x[1]])
        for one, n in ((x[1], x[2]), (x[2], x[1])) if x[0] == 'add' else ():
            n = self.root(n)
            if one[0] == 'k' or n[0] != 'v' or n[1] not in self.v.joins or not (at := self.object_at(one)) or at[1]:
                continue
            steps = set()
            for y in self.v.joins[n[1]]:
                y = y and self.v.low(y)
                while y and y[0] == 'v' and y[1] in self.v.defs:
                    y = self.v.low(self.v.defs[y[1]])
                if y and y[0] == 'add' and self.root(y[1]) == n and y[2][0] == 'k':
                    steps.add(y[2][1])
                elif not y or y[0] != 'k':
                    return None, 0
            if len(steps) == 1 and min(steps) > 1:
                return at[0], min(steps)
        return None, 0

    def numbered_from_the_top(self, t, offset, step):
        """Whether the index is a number that the battle gives what is no unit: 0x7ffffff8 and up, for eight records."""
        t = t and self.known.types[t]
        if not t or offset < 8 * step or t.field(offset) or t.held(offset, step) or not (held := t.held(offset - 8 * step, step)):
            return False
        return held[2].size == step and any(held[3] in u.inside and u.inside[held[3]][2] == 8 for u in self.known.line(t))

    def counted_from_one(self, t, offset, step):
        """Whether the index counts records from one: the place is what would be the record before the first, and nothing else has a
        name there."""
        t = t and self.known.types[t]
        if not t or step < 16 or offset <= 0 or (f := t.field(offset)) and ' + ' not in f[1] or not (held := t.held(offset + step, step)):
            return False
        if (own := t.held(offset, step)) and own[2].size == step:       # (a row of smaller things there is not what goes on by so much)
            return False
        return held[2].size == step and held[3] <= offset + step < held[3] + step

    def next_row(self, t, base, offset):
        """The field of one of the records after the one that the pointer is at (a loop that takes several at a time)."""
        size = self.known.types[t].size
        if not size or offset < size:
            return None
        if not self.row_of(base) and not self.fixed_row(base):       # (or it steps on by as many: a loop written out that many times)
            of, step = self.stepped(base)
            if of and not step % size and offset < step + size:     # (the record it steps on to, looked at first)
                pass
            elif not (stride := self.strides.get(self.root(base)[1] if self.root(base)[0] == 'v' else None, 0)) or offset >= stride + (0 if stride % size else size):
                return None
        name = self.name_in(t, offset % size)
        return name and f'{offset // size * size} + {name}'

    def name_in(self, t, offset, step=0, fields=True):
        """What a type has at an offset: a record inside and its field, or a field of its own."""
        held = self.known.types[t].held(offset, step)
        if held and (not step or offset - held[3] < 2 * step):       # (or one of those it steps on to, looked at first)
            n, k = divmod(offset - held[3], held[2].size or 1 << 30)
            f = held[2].field(k)
            inner = not f and held[2].name and held[2].held(k) and self.name_in(held[2].name, k)      # (a record in the record)
            return (f'{held[0].name}::{held[1]}' + (f' + {n * held[2].size}' if n else '')
                    + (f' + {f[0].name}::{f[1]}' if f else f' + {inner}' if inner else f' + {k if k < 10 else hex(k)}' if k else ''))
        whole = step and not held and self.known.types[t].held(offset)
        if whole and whole[2].name and step < (whole[2].size or 0) and offset - whole[3] < whole[2].size:      # (a row of the record inside)
            if inner := self.name_in(whole[2].name, offset - whole[3], step, False):
                return f'{whole[0].name}::{whole[1]} + {inner}'
        f = fields and self.known.types[t].field(offset)
        return f'{f[0].name}::{f[1]}' if f else None

    def numbered(self, x, table):
        """A field of a table at a fixed address, where only the row's place in the table is in a value; or the table itself, of
        plain values."""
        if not self.known or table < 0x100000:
            return None
        y = self.v.low(x)
        while y[0] == 'v' and y[1] in self.v.defs:
            y = self.v.low(self.v.defs[y[1]])
        if table in self.known.pointers:
            return 'globals::' + self.known.pointers[table][0]
        t = next((t for start, size, _, t in self.known.objects if start <= table < start + size), None)
        own, step = t and self.known.types[t].size, self.step_by(y)
        return own and step and step % own == 0 and self.known.placed(table) or None

    def first_name(self, x):
        """What a type has at its very beginning, where the value is such an object (or a record of a table of them)."""
        at = self.object_at(x)
        t, step = (at[0], 0) if at else self.stepped(x)
        if t and (step or at[1] == 0) and (name := self.name_in(t, 0, step, not step)):
            return name
        f = not at and (self.row(x, 0) or step == 4 and self.known.types[t].field(0))     # (one of a row that lies at the very beginning)
        return f'{f[0].name}::{f[1]}' if f and 0 in f[0].rows else None

    def place_text(self, x):
        x = self.v.low(x)
        y = x
        if x[0] == 'v' and x[1] in self.inline and self.v.defs[x[1]][0] == 'add':
            y = self.v.defs[x[1]]
        if self.known and y[0] in ('v', 'load', 'add') and not (y[0] == 'add' and y[2][0] == 'k') and (name := self.first_name(y)):
            return f'{self.wrap(self.as_type(x, "i32"), 12)} + {name}'
        if y[0] == 'add' and y[2][0] == 'k' and self.known and (name := self.outside_text(y[1], y[2][1])):
            return f'{self.wrap(self.as_type(y[1], "i32"), 12)} {name}'
        if y[0] == 'add' and y[2][0] == 'k' and y[2][1] < 0 and self.known and (at := self.row_of(y[1]) or self.fixed_row(y[1])):
            size = self.known.types[at[0]].size     # (a row before the one that the pointer is at)
            f = self.known.types[at[0]].field(y[2][1] % size)
            if f:
                return f'{self.wrap(self.as_type(y[1], "i32"), 12)} - {-(y[2][1] // size) * size} + {f[0].name}::{f[1]}'
        if y[0] == 'add' and y[2][0] == 'k' and y[2][1] < 0:
            return f'{self.wrap(self.as_type(y[1], "i32"), 12)} ' + (f'- {hex(-y[2][1])}' if y[2][1] != -0x80000000 else '+ (-0x7fffffff - 1)')
        if y[0] == 'add' and y[2][0] == 'k':
            n = y[2][1]
            return f'{self.wrap(self.as_type(y[1], "i32"), 12)} + {self.field_name(y[1], n) or self.numbered(y[1], n) or (n if n < 10 else hex(n))}'
        if y[0] == 'k' and self.known and (y[1] & 0xffffffff) in self.known.pointers:
            return 'globals::' + self.known.pointers[y[1] & 0xffffffff][0]
        if y[0] == 'k' and self.known and (name := self.known.placed(y[1] & 0xffffffff)):
            return name
        if y[0] == 'k':
            return hex(y[1] & 0xffffffff)
        return self.as_type(y, 'i32')[0]

    def expr(self, x):
        t = x[0]
        if t == 'k':
            return self.number(x[1])
        if t == 'kq':
            return 'q128{}', 16, 'q128'
        if t == 'vone':
            return 'unitW', 16, 'q128'
        if t in ('vadd', 'vsub', 'vmul'):
            op, p = {'vadd': ('+', 12), 'vsub': ('-', 12), 'vmul': ('*', 13)}[t]
            return self.two(self.expr(x[1]), op, self.expr(x[2][1] if x[2][0] == 'vsplat' else x[2]), p, 'q128')
        if t in ('vmadd', 'vmsub', 'vmax', 'vmin', 'vopmula', 'vopmsub'):
            fn = {'vopmula': 'crossFirst', 'vopmsub': 'crossRest'}.get(t, t[1:])
            last = x[-1][1] if x[-1][0] == 'vsplat' else x[-1]
            return f'{fn}({", ".join([self.expr(y)[0] for y in x[1:-1]] + [self.expr(last)[0]])})', 16, 'q128'
        if t in HALVES or t in WHOLE:
            return f'{t[1:]}({", ".join(self.expr(y)[0] for y in x[1:])})', 16, 'q128'
        if t == 'qlow':
            if x[1][0] == 'v' and not self.v.is_quad(x[1]):      # a loop's value, taken as a number since
                return self.expr(x[1])
            return f'lowHalf({self.expr(x[1])[0]})', 16, 'i64'
        if t == 'vsplat':
            return f'splat({self.expr(x[1])[0]})', 16, 'q128'
        if t == 'vlow':
            return f'fromRegister({self.as_type(x[1], "i64")[0]})', 16, 'q128'
        if t == 'vitof':
            return f'fromFixed<{x[2][1]}>({self.expr(x[1])[0]})', 16, 'q128'
        if t == 'vftoi':
            return f'toFixed<{x[2][1]}>({self.expr(x[1])[0]})', 16, 'q128'
        if t in ('vabs', 'vturn'):
            return f'{"absolute" if t == "vabs" else "turned"}({self.expr(x[1])[0]})', 16, 'q128'
        if t == 'vinverse':
            return f'inverseRow<{x[5][1]}>({", ".join(self.expr(y)[0] for y in x[1:5])})', 16, 'q128'
        if t == 'vwith':
            m = x[1][1]
            if not self.v.unset and (self.v.look(x[2]) == ('vnone',) or not self.v.lanes(x[2]) & ~m):
                return self.expr(x[3])
            return f'with<{"".join(c for k, c in enumerate("XYZW") if m & 8 >> k)}>({self.expr(x[2])[0]}, {self.expr(x[3])[0]})', 16, 'q128'
        if t == 'vnone':
            return 'q128{}', 16, 'q128'
        if t == 'vlane':
            return f'{self.wrap(self.expr(x[1]), 16)}.{"xyzw"[x[2][1]]}()', 16, 'f32'
        if t in ('vdiv', 'vsqrt', 'vrsqrt'):
            return f'{t}({", ".join(self.expr(y)[0] for y in x[1:])})', 16, 'f32'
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
            if x[1].startswith('spare'):
                return spare(x[1], x[2][1]), 16, 'f32' if x[1] == 'spareF' else 'i64'
            return f'{CPP[x[1]]}[{self.place_text(x[2])}]', 16, x[1]
        if t in ('add', 'sub', 'mul'):
            op, p = {'add': ('+', 12), 'sub': ('-', 12), 'mul': ('*', 13)}[t]
            b = x[2]
            if t == 'add' and b[0] == 'k' and self.known and (name := self.outside_text(x[1], b[1])):
                return f'{self.wrap(self.as_type(x[1], "i32"), 12)} {name}', 12, 'i32'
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
            if self.expr(x[1])[2] in ('u8', 'u16'):        # never negative
                return self.two(self.expr(x[1]), '>>', self.shift(x[2], 31), 11, 'i32')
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
                if float_place(a[0]) != float_place(b[0]):       # a place and a value
                    a = (f'f32({a[0]})', 16, 'f32')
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
        try:
            self.body(c.order[0], None, 1)
            flat = False
        except Unsupported as e:
            if str(e) != 'tangled jumps':
                raise
            flat = True
            self.flat()
        while self.lines and self.lines[-1].strip() == 'return;' and not (flat and len(self.lines) > 1 and self.lines[-2].endswith(':;')):
            self.lines.pop()
        if not flat:
            self.tidy()
            self.scopes()
        if 'frame' in self.live and not (c.below or c.frame):
            self.lines.insert(0, '    const i32 frame = i32(g_stack);')
        if c.below or c.frame:      # the game's stack as the original has it: what it calls writes under it
            self.lines.insert(0, f'    const Frame locals(0x{c.below or c.frame:x});' + ('\n    const i32 frame = locals.at;' if 'frame' in self.live else ''))
        self.reads_spare = sorted((n for n in self.live if n in TEMPS and n not in INT_ARGS and not (n[0] == 'f' and int(n[1:]) >= 12)),
                                  key=lambda r: (r[0] == 'f', number(r)))
        for n in self.reads_spare:
            self.lines.insert(0, f'    const {"f32" if n[0] == "f" else "i64"} given_{n} = spare_{n};')
        ints = [i for i, r in enumerate(INT_ARGS) if r in self.live]
        floats = [i for i in range(8) if f'f{12 + i}' in self.live]
        args = []
        for i in range(max(ints) + 1 if ints else 0):
            t = 'i64' if INT_ARGS[i] in self.v.wide else 'i32'
            args.append(f'{t} {"self" if i == 0 and self.own else f"a{i}"}' if i in ints else 'i32')       # (one not read: as its callers declare it)
        for i in range(max(floats) + 1 if floats else 0):
            args.append(f'f32 x{i}' if i in floats else 'f32')
        self.args = args
        r = 'void'
        if self.result:
            r = 'f32' if self.result == 'f0' else self.result_type()
        self.returns = r
        return f'{r} {symbol}({", ".join(args)})\n{{\n' + ''.join(x + '\n' for x in self.lines) + '}\n'

    def flat(self):
        """Blocks one after the other with jumps between them, for ways that cross too often to be nested: every local at the top."""
        c = self.c
        self.lines, self.loop = [], None
        names = [j[0] for b in c.order if b.n not in self.bare for j in c.joined.get(b.n, ())]
        for b in c.order:
            for s in c.stmts[b.n]:
                names += [n for n in ((s[1],) if s[0] == 'def' else (s[1], s[4]) if s[0] == 'call' else ()) if n and n in self.live and n not in self.inline]
        self.top = set(names)
        self.declared = set(names)
        for n in dict.fromkeys(names):
            self.say(1, f'{self.type_of(n)} {self.name(n)};')
        shown = [b for b in c.order if b.n not in self.bare]
        following = {b.n: t.n for b, t in zip(shown, shown[1:])}
        reached = set()

        def way(b, t, depth, falls):
            if t.n in self.bare:
                self.give_from(b, t, depth)
                return
            self.edge(b, t, depth)
            if not falls or following.get(b.n) != t.n:
                reached.add(t.n)
                self.say(depth, f'goto at_{t.n:x};')
        blocks = []
        for b in shown:
            self.lines, before = [], self.lines
            self.statements(b, 1)
            if any(re.match(r' *const ', x) for x in self.lines):       # (no jump may pass over one that is set where it is declared)
                self.lines = ['    {'] + ['    ' + x for x in self.lines] + ['    }']
            if b.end[0] == 'ret':
                self.give(self.ret[b.n], 1)
            elif b.end[0] == 'go':
                way(b, b.end[1], 1, True)
            else:
                test, then, other = c.cond[b.n], b.end[2], b.end[3]
                if following.get(b.n) == then.n:
                    test, then, other = self.v.make('not', test), other, then
                self.say(1, f'if({self.expr(test)[0]}){{')
                way(b, then, 2, False)
                self.say(1, '}')
                way(b, other, 1, True)
            blocks.append((b.n, self.lines))
            self.lines = before
        for n, lines in blocks:
            if n in reached:
                self.lines.append(f'at_{n:x}:;')
            self.lines += lines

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
            if WIDE is None or not Writer.at or (*Writer.at, 'v0') in WIDE:
                return 'i64'
            return 'i32'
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
                    for name in (s[1], s[4]):
                        if name:
                            home[name] = b.n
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
                give, name = s[1], s[2]
                both = s[4] in self.live and give in self.live
                if s[4] in self.live and not both:
                    give, name = s[4], name + '_real'
                text = f'{name}({", ".join(args)});'
                if give in self.live:
                    text = f'{self.name(give)} = {text}'
                    if give not in self.top:
                        text = f'const {self.type_of(give)} {text}'
                self.say(depth, text)
                if both:
                    self.say(depth, f'{"" if s[4] in self.top else "const f32 "}{self.name(s[4])} = spare_f0;')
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
            of_case, before = self.asked_case(c), self.case
            self.case = of_case[0] if of_case and of_case[1] else before
            tl, tf = self.arm(b, then, meet, depth + 1)
            self.case = of_case[0] if of_case and not of_case[1] else before
            ol, of = self.arm(b, other, meet, depth + 1)
            self.case = before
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
                    text = f'{self.wrap(self.expr(c), 5)} ? {self.arms(x[1], y[1])}'
                    given = '    ' * depth + f'{self.kind_of(x[0])} {x[0]};'
                    if self.lines and self.lines[-1] == given:
                        self.lines[-1] = '    ' * depth + f'const {given.strip()[:-1]} = {text};'
                    else:
                        self.say(depth, f'{x[0]} = {text};')
                    b = self.blocks[meet]
                    continue
            x, y = (z[0].strip() if len(z) == 1 else '' for z in (tl, ol))
            if x.startswith('return ') and y.startswith('return '):
                self.say(depth, f'return {self.wrap(self.expr(c), 5)} ? {self.arms(x[7:-1], y[7:-1])};')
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

    def arms(self, a, b):
        if float_place(a) != float_place(b):      # a place and a value: C++ wants one type
            a = f'f32({a})'
        return f'{self.arm_text(a)} : {self.arm_text(b)}'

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
        if kind.startswith('spare'):
            text = self.stored('f32' if kind == 'spareF' else 'i64', x)
            if text != spare(kind, a[1]):
                self.say(depth, f'{spare(kind, a[1])} = {text};')
            return
        self.say(depth, f'{CPP[kind]}[{self.place_text(a)}] = {self.stored(kind, x)};')

    def stored(self, kind, x):
        if kind in ('f32', 'q128'):
            return self.expr(x)[0]
        if kind == 'i64':
            return self.as_type(x, 'i64')[0]
        e = self.expr(x)
        return e[0]


# The arguments and results that stay 64 bits wide, (module, address, register): tools/vp2_clean_wide.txt (None: any may be).
# ('site', where a call by address comes back to, 'v0') and ('draft.mod001', address, 'v0') are results of what is no plain C++.
WIDE = None
WIDE_LIST = Path(__file__).with_name('vp2_clean_wide.txt')


def wide_list():
    return {(m[1], int(m[2], 16), m[3]) for m in re.finditer(r'^([\w.]+) ([0-9a-f]+) ([at]\d|v0)', WIDE_LIST.read_text(encoding='utf-8'), re.M)}


def results_said():
    """The entries that any routine may ask for."""
    return WIDE and tuple(sorted(x for x in WIDE if '.' in x[0] or x[0] == 'site'))


def widen(clean):
    """The integer arguments used at 64 bits (kept as i64)."""
    wide = set(clean.v.halved)

    def go(x, full):
        if x[0] == 'v':
            if x[1] in INT_ARGS and full:
                wide.add(x[1])
        elif x[0] not in ('k', 'kf', 'kq', 'vone', 'vnone'):
            deep = x[0] in ('shr64', 'sar64', 'add64', 'sub64', 'shl64')
            for y in x[1:]:
                if isinstance(y, tuple):
                    go(y, deep)
    for x in clean.v.defs.values():
        go(x, False)
    for code in clean.stmts.values():
        for s in code:
            if s[0] == 'store':
                go(s[3], s[1] in ('i64', 'spareI'))
            elif s[0] == 'call':
                for t, x in s[3]:
                    go(x, t == 'i64')
    return wide


HEAD = re.compile(r'^VP2S_(ROUTINE|ROUTINE_GUARD_AT|RESUMABLE|RESUMABLE_GUARD_AT)\(0x([0-9a-f]+),"([^"]*)",(.*)\)$')


def spelled_out(body):
    """The lifter's short forms as what they stand for: the look-up of a data block (decomp/block_lookup.h) as its three
    calls; and a routine that calls itself without the thread's side of it (in C++ a call comes back where it was made)."""
    if 'lookUpBlock(' in body:
        def three(m):
            sites = re.findall(rf'case (0x[0-9a-f]+):goto L_lookup_{m[2]};', body)
            if len(sites) != 3:
                raise SystemExit(f'a block look-up with {len(sites)} sites')
            a, b, c = sites
            return (f'if(call.guest(0x10d0f0,{a}))return;\n    a0 = v0;\n    if(call.guest(0x1010a0,{b}))return;\n    a0 = v0;\n    a1 = {m[1]};\n'
                    f'    if(call.guest(0x1012b0,{c}))return;')
        body = re.sub(r'if\(lookUpBlock\(call,(\w+),kLookUp_([0-9a-f]+),from\)\)return;', three, body)
        body = re.sub(r'^\s*(?:uint32_t from=call\.resumedAt|from=0);[^\n]*\n', '', body, flags=re.M)
    if 'selfCalled' in body:
        body = re.sub(r'^\s*(?:bool selfCalled=false|selfCalled=true);[^\n]*\n', '', body, flags=re.M)
        body = re.sub(r'\{const uint32_t target=u32\(ra\);\n((?:(?!selfCalled)[^\n]*\n)?)\s*if\(selfCalled && [^\n]*?call\.jump\(target\)\)\{call\.left=true;return;\}\}', r'\1', body)
    return body


# The EE's Status register (its interrupt flag is asked around a stretch no interrupt may break): read as a word of memory
# at an address the game has nothing at, so that it keeps its place among the stores and calls; written statusRegister().
STATUS = 0x1ff12000


def status(body):
    return spelled_out(re.sub(r'sx32\(cop0Read\(call, 0x[0-9a-f]+, 12\)\)', f'lw({STATUS:#x})', body))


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
            yield f, module, m.group(2), m.group(1), m.group(3), m.group(4), status('\n'.join(lines[i + 1:j])), guard2
            i = j


IMAGE_CALL = re.compile(r'call\.(guest|direct|runOn)\(')


class Code:
    """What a call leaves changed, from the routines' instructions: over the ways through them that come back."""
    DELETE = (0x100b30, 0x100be0)      # operator delete: returns nothing, whatever a caller looks at
    THROW = 0x124ba8        # __cp throw: goes on in a handler (the game's have none that it reaches) or ends the program

    def __init__(self, images):
        self.images = images
        self.steps = {}
        self.parts, self.returns, self.sets, self.same = {}, {}, {}, {}

    def routine(self, address):
        """Its instructions, in every module with code of its own there: (pc, module) -> (sets, next ones, call)."""
        if address in self.parts:
            return
        self.parts[address] = found = []
        seen = set()
        for words in self.images:
            if address not in words:
                continue
            key = tuple(words.get(address + 4 * k) for k in range(16))
            if key in seen:
                continue
            seen.add(key)
            found.append(self.walk(address, words))

    def step(self, w):
        if w not in self.steps:
            self.steps[w] = Bridges.instruction(w)
        return self.steps[w]

    def walk(self, address, words):
        """None when the code cannot be followed."""
        nodes, todo = {}, [address]
        name = {n: r for r, n in NUMBER.items()}

        def named(got):
            return one(frozenset(name[n] if isinstance(n, int) else n for n in got) & TEMPS)

        def one(sets):      # (the few sets there are, once each: this is kept for every instruction of the game)
            return self.same.setdefault(sets, sets)
        while todo:
            pc = todo.pop()
            if pc in nodes:
                continue
            if pc in words and words[pc] >> 26 == 0 and words[pc] & 63 == 12:      # the kernel gives a result, keeps the rest
                nodes[pc] = one(frozenset({'v0'})), (pc + 4,), None
                todo.append(pc + 4)
                continue
            step = self.step(words[pc]) if pc in words else None
            if step is None or len(nodes) > 5000:
                return None
            _, sets, kind = step
            if kind is None:
                nodes[pc] = named(sets), (pc + 4,), None
                todo.append(pc + 4)
                continue
            w = words[pc]
            slot = self.step(words.get(pc + 4, 0))
            if slot is None:
                return None
            sets = one(named(sets) | named(slot[1]))
            if kind == 'jr':
                to = ['back']
                if w >> 21 & 31 != 31:
                    table = jump_table(words, pc)
                    if table is None:
                        return None
                    to = sorted(set(table[1]))
                    todo += to
                nodes[pc] = sets, tuple(to), None
            elif kind == 'jalr':
                nodes[pc] = sets, (pc + 8,), -1
                todo.append(pc + 8)
            elif kind == 'jal':
                nodes[pc] = sets, (pc + 8,), (w & 0x3ffffff) << 2
                todo.append(pc + 8)
            elif kind == 'j':
                nodes[pc] = sets, ((w & 0x3ffffff) << 2,), None
                todo.append((w & 0x3ffffff) << 2)
            else:
                to = pc + 4 + ((w & 0xffff) - (w & 0x8000) * 2) * 4
                always = w >> 26 == 4 and w >> 16 & 0x3ff == 0
                nodes[pc] = sets, (to,) if always else (to, pc + 8), None
                todo += nodes[pc][1]
        return nodes

    def settle(self, drafts):
        """`drafts`: what the drafts' text sets (its calls' too), for code that cannot be followed."""
        for a in list(self.parts):
            for nodes in self.parts[a]:
                for _, _, call in (nodes or {}).values():
                    if call and call > 0 and call not in self.parts:
                        self.parts[call] = None      # not asked for: anything
        self.returns = {a: not p or any(n is None for n in p) for a, p in self.parts.items()}
        self.returns[self.THROW] = False
        again = True
        while again:
            again = False
            for a, p in self.parts.items():
                if not self.returns[a] and a != self.THROW and any(self.ways(a, n) for n in p):
                    self.returns[a] = again = True
        live = {a: [self.ways(a, n) for n in p] for a, p in self.parts.items() if p and all(n is not None for n in p)}
        self.sets = {a: set() if a in live else set(drafts.get(a, TEMPS)) for a in self.parts}
        again = True
        while again:
            again = False
            for a, p in live.items():
                now = set()
                for nodes, on in zip(self.parts[a], p):
                    for pc in on:
                        sets, _, call = nodes[pc]
                        now |= sets
                        if call:
                            now |= self.sets.get(call, TEMPS)
                if now != self.sets[a]:
                    self.sets[a], again = now, True

    def ways(self, address, nodes):
        """The instructions on some way from the entry to a return."""
        before, seen, todo, ends = collections.defaultdict(list), set(), [address], []
        while todo:
            pc = todo.pop()
            if pc in seen:
                continue
            seen.add(pc)
            _, to, call = nodes[pc]
            if call and call > 0 and not self.returns.get(call, True):
                continue
            for t in to:
                if t == 'back':
                    ends.append(pc)
                else:
                    before[t].append(pc)
                    todo.append(t)
        on = set()
        while ends:
            pc = ends.pop()
            if pc not in on:
                on.add(pc)
                ends += before[pc]
        return on


def jump_table(words, pc):
    """(its address, the targets) of the jump at `pc` through a table: lui and addiu of its address, sltiu of its length,
    lw, jr. None when it is not one."""
    base = count = None
    added = {}
    for k in range(1, 40):
        w = words.get(pc - 4 * k)
        if w is None:
            return None
        op, rs, rt, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xffff
        if op == 0 and w & 63 in (8, 9) and w >> 21 & 31 == 31:
            return None
        if op == 9 and rs not in (0, 29) and base is None:
            added.setdefault(rs, (imm ^ 0x8000) - 0x8000)
        elif op == 15 and rt in added and base is None:
            base = (imm << 16) + added[rt]
        elif op == 11 and count is None:
            count = imm
        if base is not None and count is not None:
            break
    def targets(base):
        got = [words.get(base + 4 * k) for k in range(count)]
        return None if any(t is None or t & 3 or t not in words or abs(t - pc) > 0x10000 for t in got) else got
    if not count or count > 512:
        count = next((w & 0xffff for k in range(1, 40) if (w := words.get(pc - 4 * k, 0)) >> 26 == 11), None)
    if not count or count > 512:
        return None
    if base is not None and (got := targets(base)):
        return base, got
    # The table's address may stand far above, or be one of two: it is a part of the sum the word is loaded from.
    load, total = words.get(pc - 4, 0), words.get(pc - 8, 0)
    if load >> 26 != 35 or load & 0xffff or total & 0xfc0007ff != 0x21 or total >> 11 & 31 != load >> 21 & 31:
        return None
    for reg in (total >> 21 & 31, total >> 16 & 31):
        low = None
        for k in range(3, 1200):
            w = words.get(pc - 4 * k)
            if w is None or w == 0x03e00008:
                break
            op, rs, rt, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xffff
            if low is None and op == 9 and rt == reg and rs:
                low, reg = (imm ^ 0x8000) - 0x8000, rs
            elif low is not None and op == 15 and rt == reg:
                if got := targets((imm << 16) + low):
                    return (imm << 16) + low, got
                break
    return None


def constant(e):
    """The number an expression is, or None."""
    if e[0] == 'n':
        return e[1]
    if len(e) > 1 and '-' in e[:2] and isinstance(e[-1], tuple) and e[-1][0] == 'n':
        return -e[-1][1]
    return None


def by_hand(item):
    return item[0].parent.name == 'decomp' and not item[0].name.startswith('lifted')


# Calls through a pointer that is no object's method, by the call's return address, or by the routine that ends in the jump: a routine
# (the pointer always leads there) or the arguments of its kind of function. Without them each reads every register, and so does all
# that calls it: 53 such places made 6,368 routines hand on registers that nothing reads. (`VP2S_DECOMP_POINTERS` notes where they lead.)
POINTER_CALLS = {
    **dict.fromkeys((0x1086e8, 0x1086fc), ('a0', 'a1')),                    # a sound job's end: its result, the asker's argument
    0x124028: 0x124000,                                                     # where the exceptions' state lies, and its setup
    **dict.fromkeys((0x1240e0, 0x124108, 0x1241c0, 0x124134), 0x124140),
    0x124678: ('a0', 'a1', 'a2'),                                           # does a handler take this exception
    0x124ba8: (),                                                           # a throw jumps into its handler
    **dict.fromkeys((0x13123c, 0x1319b8), ('a0', 'a1', 'a2')),              # a library file's write and read: cookie, bytes, count
    0x131de4: ('a0',),                                                      # for each library file
    **dict.fromkeys((0x134254, 0x134310), ('a0',)),                         # a signal's handler: the signal
    **dict.fromkeys((0x138df0, 0x138fc8), ('a0', 'a1', 'a2')),              # print: put(where, count, letter)
    0x144dd0: ('a0',),                                                      # an array's memory, by the delete that asks no size
    **dict.fromkeys((0x145718, 0x145778), ()),                              # what ends the program: terminate, unexpected
    **dict.fromkeys((0x144d80, 0x144dbc, 0x144e60, 0x144ee0, 0x144f8c, 0x144ff8, 0x1450b0, 0x14519c, 0x145208,
                     0x1457e4, 0x145aac), ('a0', 'a1')),                    # an array's constructor or destructor: the object, a flag
    **dict.fromkeys((0x145410, 0x14583c), ()),                              # a class's description; the constructors before main
    0x145870: ('a0', 'a1', 'a2', 'a3', 'f12', 'f13', 'f14'),                # a member function by its pointer: at most these are set for one
    **dict.fromkeys((0x1f05e8, 0x1f0660, 0x1f0038, 0x1f0270), ('a0', 'a1', 'a2')),      # the movie's handlers: movie, what happened, theirs
    **dict.fromkeys((0x47ea8c, 0x4a9828, 0x4aa120), 0x47b110),              # (the address stands in the code)
}


def call_classes():
    """(module, a call's return address) -> the methods that it can reach (tools/vp2_method_slots.py --calls)."""
    path, groups, got = Path(__file__).with_name('vp2_clean_call_classes.txt'), {}, {}
    for line in path.read_text(encoding='utf-8').splitlines() if path.exists() else ():
        x = line.split()
        if x[0] == 'methods':
            groups[x[1]] = tuple((m or None, int(a, 16)) for m, _, a in (y.rpartition(':') for y in x[2:]))
        elif x[0] != '#':
            got[x[0], int(x[1], 16)] = groups[x[2]]
    return got


def writes_f0(image, a):
    """Whether an instruction of the original routine at a sets f0: up to its last return, by the branches over the ones before."""
    def sets(w):        # lwc1, mtc1, or an operation of the FPU
        op, kind = w >> 26, w >> 21 & 31
        return op == 0x31 and not w >> 16 & 31 or op == 0x11 and (kind == 4 and not w >> 11 & 31 or kind >= 16 and w & 63 < 48 and not w >> 6 & 31)
    end, at = a, a
    while at < a + 0x10000:
        w = image.get(at)
        if w is None:
            return False
        op = w >> 26
        if sets(w):
            return True
        if op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 0x11 and w >> 21 & 31 == 8:
            to = at + 4 + ((w & 0xffff ^ 0x8000) - 0x8000 << 2)
            end = max(end, to)
        if (w == 0x03e00008 or op == 2) and at >= end:       # (and its delay slot)
            return sets(image.get(at + 4, 0))
        at += 4
    return True


def after_call(image, at):
    """What an original routine does with f0 from an address on: 'read' on some way before anything sets it, 'end' if it returns
    first, None if neither. Another call sets it."""
    got, todo, seen = None, [at], set()
    while todo:
        at = todo.pop()
        last = None         # (after a branch's delay slot: where it goes, and whether also on)
        while at not in seen and len(seen) < 4000:
            seen.add(at)
            w = image.get(at)
            if w is None:
                break
            op, kind, s, t, d, f = w >> 26, w >> 21 & 31, w >> 11 & 31, w >> 16 & 31, w >> 6 & 31, w & 63
            if op == 0x39 and t == 0 or op == 0x11 and (kind in (0, 1) and s == 0 or kind >= 16 and (
                    s == 0 or t == 0 and kind == 16 and f not in (4, 5, 6, 7, 22, 24, 26, 30, 31, 36))):         # swc1, mfc1, an operation of the FPU
                return 'read'
            if op == 0x31 and t == 0 or op == 0x11 and (kind == 4 and s == 0 or kind >= 16 and f < 48 and d == 0):
                break
            if last is not None:
                todo += last[0]
                if last[1] == 'end':
                    got = 'end'
                if not last[2]:
                    break
                last = None
            elif op == 3 or op == 0 and f == 9:         # a call: its delay slot, and no further
                last = [], None, False
            elif op == 0 and f == 8:
                last = [], 'end' if w == 0x03e00008 else None, False
            elif op == 2:
                last = [at & 0xf0000000 | (w & 0x3ffffff) << 2], None, False
            elif op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 0x11 and kind == 8:
                last = [at + 4 + ((w & 0xffff ^ 0x8000) - 0x8000 << 2)], None, w >> 16 != 0x1000
            at += 4
    return got


def pointed_at(address, back, slot):
    """What POINTER_CALLS says of a call: the routines it can reach or the arguments they have; None: nothing."""
    got = POINTER_CALLS.get(back, POINTER_CALLS.get(address) if slot == -1 or slot is None or address == 0x145870 else None)
    return (('main' if got < 0x1e0000 else 'mod028', got),) if isinstance(got, int) else got


class Callers:
    """Which results (v0, f0) some caller reads, routine by routine: from every draft's code after its calls, passed on
    by routines that end in a call or give a callee's result back. A routine reached through a pointer is read as its
    method slot's callers read it; one whose address is kept some other way, or named in the port, counts as read.
    The other temporaries too: the compiler, which sees both routines, keeps values in the ones a callee leaves alone,
    and may read one the callee set (`live` then names it: such a callee cannot be written as a plain function)."""

    names = ()          # the images' modules, in their order

    def __init__(self, items, images, port):
        self.kept, self.steps_of = set(), {}
        self.live = collections.defaultdict(set)      # address -> {'v0', 'f0'}
        self.slots = collections.defaultdict(set)     # method table offset -> {...}
        self.exits, self.passes = collections.defaultdict(set), collections.defaultdict(set)
        known = {int(i[2], 16) for i in items}
        self.unread, self.flows, self.lost, self.flow_of, self.lost_at = 0, [], set(), [], []
        self.reach = call_classes()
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
        code = Code(images)
        for a in {*self.sets, *(t for c in calls.values() for t in c)}:
            code.routine(a)
        # (a hand-written draft's text is not read for this: where its instructions cannot be followed, anything)
        hand = {int(i[2], 16) for i in items if by_hand(i)}
        code.settle({a: s for a, s in self.sets.items() if a not in hand})
        self.sets, self.never = code.sets, frozenset(a for a, back in code.returns.items() if not back)
        code.parts.clear()
        self.same = {}
        self.wants = collections.defaultdict(set)     # address -> the temporaries read on entry
        self.sets.update({a: {'v0'} for a in LIBRARY})      # the engine's own: they only give a result
        for a, (_, params) in LIBRARY.items():
            self.wants[a] = set(params)
        for i in items:
            self.scan(int(i[2], 16), i[6], i[1])
        # Of routines with no draft, or one the scan could not read, from their instructions: in the caller's module, else in main, else wherever there is one.
        words = Bridges.__new__(Bridges)
        words.images, words.asked = dict(zip(self.names, code.images)), {}
        asks = {(i[1], int(t, 16)) for i in items for t in re.findall(r'call\.(?:guest|direct|runOn)\(0x([0-9a-f]+)', i[6])}
        lost = self.lost | hand
        asks |= {(i[1], int(i[2], 16)) for i in items if int(i[2], 16) in lost}
        for module, a in sorted(asks, key=str):
            if a in known and a not in lost or a in LIBRARY:
                continue
            there = [m for m in (module, 'main') if a in words.images.get(m, ())][:1] or [m for m, w in words.images.items() if a in w]
            got = 0
            for m in there:
                try:
                    self.wants[a] |= words.reads(m, a)
                    got += 1
                except Unsupported:
                    pass
            if not got:
                self.wants[a].add(UNKNOWN)
        # What each routine can call, dead code left out (the landing pads of exceptions the game never throws): addresses,
        # and ('slot', n) for a method called through an object's table, -1 a pointer from elsewhere.
        self.reached = collections.defaultdict(set)
        for address, r, flow in self.flows:
            seen, todo = set(), [r.blocks[0]]
            while todo:
                b = todo.pop()
                if b.n in seen:
                    continue
                seen.add(b.n)
                self.reached[address] |= {op[1] for op in flow[b.n] if op[0] in ('call', 'tail')}
                todo += (b.end[1:] if b.end[0] == 'go' else b.end[2:] if b.end[0] == 'if' else ()) if b.end else ()
        users = collections.defaultdict(set)
        for n, (_, _, flow) in enumerate(self.flows):
            for ops in flow.values():
                for op in ops:
                    if op[0] in ('call', 'tail') and isinstance(op[1], int):
                        users[op[1]].add(n)
        todo = set(range(len(self.flows)))
        while todo:
            address, r, flow = self.flows[todo.pop()]
            got = {x[1] for x in self.live_in(address, r, flow, None) if x[0] == 'here'} - VARIADIC.get(address, frozenset())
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
        self.in_table, self.table_has = collections.defaultdict(set), {}        # method -> the tables with it; (table, place) -> method
        for words in images:
            zeros, at = 0, None      # at: the place in a table, None outside one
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
        # A table with several pure methods in a row looks like two there. The constructors say where each begins: up to the next one,
        # all of it is the class's.
        word = {a: w for words in images for a, w in words if 0x150000 <= a < 0x1c8000}
        # A second base's table lies inside it, set by the same constructor in another place of the object (a base class's own goes to
        # the same place first): calls through the first go on into that one.
        heads, beside = set(), set()
        for i in items:
            held, put = {}, set()
            for line in i[6].splitlines():
                if m := re.match(r'\s*(\w+) = 0x(1[5-9a-c][0-9a-f]{4});', line):
                    n = int(m[2], 16)
                    held[m[1]] = n if n % 4 == 0 and word.get(n) == 0 == word.get(n + 4) else None
                    heads |= {held[m[1]]} - {None}
                elif m := re.match(r'\s*sw\(u32\((\w+)\)(?: \+ (\w+))?, u32\((\w+)\)\);', line):
                    if held.get(m[3]):
                        put.add((held[m[3]], m[1], m[2]))
                elif m := re.match(r'\s*(\w+) = ', line):
                    held.pop(m[1], None)
            beside |= {(a, b) for a, x, at in put for b, y, to in put if a < b and x == y and at != to}
        heads = sorted(heads)
        for k, head in enumerate(heads):
            k += 1
            while k < len(heads) and (heads[k - 1], heads[k]) in beside:
                k += 1
            after = heads[k] if k < len(heads) else 0x1c8000
            for at in range(8, min(after - head, 0x800), 4):
                w = word.get(head + at, 0)
                if w and not (0x100000 <= w < 0x600000 and w % 4 == 0):
                    break
                if w in known:
                    methods[w].add(at)
                    self.in_table[w].add(head)
                    self.table_has[head, at] = w
        # Calls from code that has no draft (the few routines never lifted): what it reads after is not known.
        handed = set()
        seen = {(int(t, 16), int(back, 16)) for i in items for t, back in re.findall(r'call\.\w+\(0x([0-9a-f]+),\s*0x([0-9a-f]+)', i[6])}
        for words in images:
            for a, w in words:
                t = (w & 0x3ffffff) << 2
                if w >> 26 == 3 and t in known and (t, a + 8) not in seen:
                    self.live[t].add('v0')
                    after = after_call(words, a + 8)
                    if after == 'read':
                        self.live[t].add('f0')
                    elif after == 'end':
                        handed.add(t)
        before = {a: set(v) for a, v in self.live.items()}
        # A caller with no draft that returns with what the call left in f0: read, if the callee surely gives a number (below).
        # An address kept somewhere: what is read after the game's calls of a pointer from elsewhere (never f0), and, below, after
        # those at its places in the tables. The port's own calls are not seen here: either result.
        for a in kept:
            self.live[a] |= {'v0'} | self.slots[-1]
        self.kept = kept | (port & known)
        for a in port & known:
            self.live[a] |= {'v0', 'f0'}
        self.methods, self.kept = methods, kept | (port & known)
        self.arguments(dict(zip(self.names, images)))
        self.proven = None
        self.sure = {**before, **{a: set() for a in Code.DELETE}}
        # Passed on: `target` is read when the routine that hands its result back is.
        self.no_floats = {a for a in self.sets if not any(writes_f0(image, a) for image in images if a in image)}
        some, sure, followed = {}, {}, {a for a, _, _ in self.flows} - self.lost
        for reg in ('v0', 'f0'):
            some[reg], sure[reg] = self.givers(reg)
        self.proven = {a: reg for reg, other in (('v0', 'f0'), ('f0', 'v0')) for a in sure[reg] - sure[other]}

        for a in handed & sure['f0'] - sure['v0']:
            self.live[a].add('f0')
            before.setdefault(a, set()).add('f0')

        def gives(a, reg):          # (one routine gives one result: where one surely is, the other is what the work left there)
            other = 'f0' if reg == 'v0' else 'v0'
            return a not in followed or a in some[reg] and (a in sure[reg] or a not in sure[other])
        for a in kept - port:       # (kept somewhere, and called by the game alone)
            self.live[a] -= {reg for reg in ('v0', 'f0') if reg not in before.get(a, ()) and not gives(a, reg)}
        # What callees leave in the other temporaries, once more: a call reads its own arguments there and no others.
        for a in self.live:
            self.live[a] &= {'v0', 'f0'}
        told = {}

        def given(key):
            if key not in told:
                there = [self.need[i] | self.maybe.get(i, set()) for i in ((m, key) for m in self.homes.get(key, ())) if i in self.need] if isinstance(key, int) else []
                wants = self.wants.get(key, set())
                told[key] = wants - ARGUMENTS | wants & set().union(*there) if there and len(there) == len(self.homes[key]) else wants
            return told[key]
        for address, r, flow in self.flows:
            found = {}
            self.live_in(address, r, flow, found, given)
            for key, marks in found.values():
                if isinstance(key, int):
                    self.live[key] |= {reg for where, reg in marks if where == 'here'} - {'v0', 'f0'}
        for a, m in methods.items():
            for off in m:
                self.live[a] |= {reg for reg in self.slots[off] if reg not in ('v0', 'f0') or gives(a, reg)}
        again = True
        while again:
            again = False
            for a in list(self.passes):
                for key, reg in self.passes[a]:
                    if reg not in self.live[a] or reg in ('v0', 'f0') and not gives(a, reg):
                        continue        # (a number in f0 that is no result of this one's is none it hands back)
                    if isinstance(key, int):
                        if reg not in self.live[key] and (reg not in ('v0', 'f0') or gives(key, reg)):
                            self.live[key].add(reg)
                            again = True
                    elif reg not in self.slots[key[1]]:
                        self.slots[key[1]].add(reg)
                        for t in self.kept if key[1] == -1 else [t for t, m in methods.items() if key[1] in m]:
                            if reg not in ('v0', 'f0') or gives(t, reg):
                                self.live[t].add(reg)
                        again = True

        # A shared tail is run on into with the result perhaps set already: where it does not set it itself, it must stay.
        for _, _, flow in self.flows:
            for ops in flow.values():
                for op in ops:
                    if op[0] == 'tail' and isinstance(op[1], int):
                        self.sure[op[1]] = self.sure.get(op[1], set()) | self.live[op[1]] & {'v0', 'f0'}

    def givers(self, reg):
        """(The routines that give a result in v0 or f0, those of them that surely do.) A compiler computes nothing for no one: a value that reaches a return without
        a use on the way is for the caller. One that the routine uses too (it keeps what it gives) counts where every way out
        has one; else it is what a computation left there, though a caller through the same place of another class reads one."""
        ends = [set() for _ in self.flows]      # (one for each routine: modules lie at the same addresses, and one there that gives a number is enough)
        # A callee that sets it on some ways only leaves what stood there before on the others.
        keeps, todo = set(), range(len(self.flows))
        while todo:
            before = set(keeps)
            for n in todo:
                ends[n] = self.ends_of(reg, *self.flows[n][1:], keeps)
                if any(x == 'entry' for x, _ in ends[n]):
                    keeps.add(self.flows[n][0])
            new = keeps - before
            todo = [n for n, (_, _, flow) in enumerate(self.flows) if any(op[0] in ('call', 'tail') and op[1] in new for ops in flow.values() for op in ops)] if new else ()
        ends = [(a, end) for (a, _, _), end in zip(self.flows, ends)]
        # (One whose code the scan does not follow may give one, if an instruction of its own sets f0. That a caller has a number there after a call says nothing: it can be its own.)
        here = {a for a, _ in ends}
        real = ({x for _, end in ends for x, _ in end if isinstance(x, int) and x not in here} | self.lost) - (self.no_floats if reg == 'f0' else set())
        there = collections.defaultdict(set)
        for a, m in self.methods.items():
            for off in m:
                there[off].add(a)
        there[-1] = self.kept

        through = {a for a, end in ends if {x for x, _ in end} == {'entry'}}      # (one that only leaves what stood there, such as a shared `return`)

        def gives(x):       # (what a routine that ends in this call hands on)
            if isinstance(x, tuple):        # (a call through a table: where most methods there give one; -1, a pointer from elsewhere: nowhere in the game is one read after)
                at = ({a for _, a in x[2]} if len(x) > 2 and x[2] and not isinstance(x[2][0], str) else there[x[1]]) - through
                return reg == 'v0' and reg in self.slots.get(x[1], ()) or x[1] != -1 and 2 * len(at & real) > len(at)
            return x == 'own' or x in real

        def may(x):
            if isinstance(x, tuple):
                return reg in self.slots.get(x[1], ()) or x[1] != -1 and not every.isdisjoint(there[x[1]])
            return x == 'own' or x in every
        again = True
        while again:
            again = False
            for a, end in ends:
                if a not in real and any(fresh and gives(x) for x, fresh in end):
                    again = True
                    real.add(a)
        # (And those that may only keep a number, or end in a call through a place of the tables where someone reads one after: their
        # callers inherit nothing.)
        every, again = real | {a for a, end in ends if any(fresh and isinstance(x, tuple) and reg in self.slots.get(x[1], ()) for x, fresh in end)}, True
        while again:
            again = False
            for a, end in ends:
                if a not in every and any(x == 'own' or x in every for x, _ in end) and all(x in through or may(x) for x, _ in end):
                    again = True
                    every.add(a)
        return every, real

    def ends_of(self, reg, r, flow, keeps):
        """What can stand in a register at the returns: 'entry', 'own', or the key of the call that left it, each with whether it was not
        used since."""
        into, end = {b.n: set() for b in r.blocks}, set()
        into[r.blocks[0].n] = {('entry', False)}
        again = True
        while again:
            again = False
            for b in r.blocks:
                now = into[b.n]
                if b.end is None or not now:
                    continue
                for op in flow[b.n]:
                    if op[0] == 'use' and op[1] == reg:
                        now = {(x, False) for x, _ in now}
                    elif op[0] == 'set' and op[1] == reg:
                        now = {('own', True)}
                    elif op[0] in ('call', 'tail'):
                        if op[1] in self.never:
                            now = set()
                            break
                        if reg in self.sets.get(op[1], TEMPS):
                            now = {(op[1], True)} | (now if op[1] in keeps else set())
                        if op[0] == 'tail':
                            end |= now
                            now = set()
                            break
                if b.end[0] == 'ret':
                    end |= now
                for t in b.end[1:] if b.end[0] == 'go' else b.end[2:] if b.end[0] == 'if' else ():
                    if not now <= into[t.n]:
                        into[t.n] = into[t.n] | now
                        again = True
        return end

    def whom(self, images, module, a):
        """The routines that a call to an address from a module's code can reach, as (module, address), and whether that is
        certain: many modules lie at the same addresses, each with other routines."""
        there = self.homes.get(a, ())
        if len(there) < 2:
            return tuple((m, a) for m in there) or ((None, a),), True
        if module in there:
            return ((module, a),), True
        mine = images.get(module, {})
        if a in mine:                    # a copy: listed under another module
            for m in there:
                if m in images and all(images[m].get(a + 4 * k) == mine.get(a + 4 * k) for k in range(64)):
                    return ((m, a),), True
        else:
            stay = [m for m in there if m in ('main', 'mod001', 'mod002', 'mod003', 'mod028')]
            if len(stay) == 1:
                return ((stay[0], a),), True
        return tuple((m, a) for m in there), False

    def arguments(self, images):
        """The argument registers of each routine, by its module and address: what it reads itself or gives to a routine that
        does (`need`), and what it may hand on to a method it calls (`maybe`)."""
        homes = collections.defaultdict(list)
        for m in self.flow_of:
            homes[m[1]] += [m[0]] if m[0] not in homes[m[1]] else []
        for a in self.lost_at:
            homes[a[1]] += [a[0]] if a[0] not in homes[a[1]] else []
        self.homes = dict(homes)
        need, maybe, refused = (collections.defaultdict(set) for _ in range(3))
        lost = {i: self.wants.get(i[1], set()) for i in self.lost_at}
        at_slot, found, listed = collections.defaultdict(set), {}, {}
        for a, m in self.methods.items():
            for off in m:
                at_slot[off].add(a)

        def all_at(places):          # of (module or None, address), the routines, and whether each is certain
            out = {}
            for m, a in places:
                ids, sure = self.whom(images, m, a)
                for x in ids:
                    out[x] = sure and (m is not None or len(ids) == 1)
            return tuple(out.items())

        def whom(module, key):
            """The routines a call reaches; None: not known, every argument; a set: these arguments."""
            if (module, key) not in found:
                if isinstance(key, int):
                    got = all_at([(module, key)])
                elif len(key) > 2:
                    got = set(key[2]) if not key[2] or isinstance(key[2][0], str) else all_at(key[2])
                    if key[1] != -1 and isinstance(got, tuple):      # (its class can be one that the list does not know)
                        listed[module, key] = {x for x, _ in got}
                        got += tuple((x, False) for x, _ in all_at([(None, a) for a in at_slot.get(key[1], ())]) if x not in listed[module, key])
                else:
                    got = tuple((x, False) for x, _ in all_at([(None, a) for a in at_slot[key[1]]])) if at_slot.get(key[1]) else None
                found[module, key] = got
            return found[module, key]

        users = collections.defaultdict(set)
        for n, (_, _, flow) in enumerate(self.flows):
            for ops in flow.values():
                for op in ops:
                    if op[0] in ('call', 'tail'):
                        to = whom(self.flow_of[n][0], op[1])
                        for x, _ in to if isinstance(to, tuple) else ():
                            users[x].add(n)

        def plain(x):
            return need[x] if x in need or x[0] is not None and x not in lost else lost[x] if x in lost else self.wants.get(x[1], set())

        def settle(into, reads, most):
            todo = set(range(len(self.flows)))
            while todo:
                n = todo.pop()
                me, (address, r, flow) = self.flow_of[n], self.flows[n]
                got = {x[1] for x in self.live_in(address, r, flow, None, lambda key: reads(me, key, whom(me[0], key))) if x[0] == 'here'}
                got = most(me, got) - VARIADIC.get(address, frozenset())
                if not got <= into[me]:
                    into[me] |= got
                    todo |= users[me]
        settle(need, lambda me, key, to: set().union(*(plain(x) for x, _ in to)) if isinstance(key, int) else set(),
               lambda me, got: got)
        # A C++ call sets all the arguments there are: where one call has nothing in a register, it is none of the routine's, nor
        # of the other methods that a call can reach with it. Not where one in twenty of them reads it: then the class known for
        # the call is too general, and lumps unlike methods together.
        read = {}

        def some_read(to):
            if to not in read:
                count = collections.Counter(reg for t in to for reg in plain(t) & ARGUMENTS)
                read[to] = {reg for reg, n in count.items() if n * 20 > len(to)}
            return read[to]
        place = lambda x: (x[0] or '', x[1])
        gives = collections.defaultdict(set)
        for n, (_, r, flow) in enumerate(self.flows):
            for kind, key, sets, on in self.given_in(r, flow):
                to = whom(self.flow_of[n][0], key)
                if kind == 'call' and isinstance(to, tuple):
                    to = tuple(sorted((x for x, sure in to if sure), key=place))
                    if to:
                        gives[self.flow_of[n]].add((to, sets, on, isinstance(key, int)))
        # In one order, the same in every run: what is refused last depends on it (a set of names is gone through in another order
        # each time Python starts, and a routine of mod028 had one register refused in some runs only).
        gives = {a: sorted(gives[a], key=lambda g: ([place(t) for t in g[0]], sorted(g[1]), sorted(g[2]), g[3])) for a in sorted(gives, key=place)}
        todo = dict.fromkeys(gives)
        while todo:
            a = next(iter(todo))
            del todo[a]
            for to, sets, on, straight in gives.get(a, ()):
                none = ARGUMENTS - sets - (on - refused[a]) - some_read(to)
                for t in to:
                    if not straight and plain(t) & none:
                        continue                # (it reads what this call has not: the call does not lead there, whatever its list says)
                    if not none <= refused[t]:
                        refused[t] |= none
                        todo[t] = None
        seen = {t for g in gives.values() for to, *_ in g for t in to}
        # What anyone can have put there for it: a register that no call leading to a routine sets, nor hands on from one it was set
        # for, is no argument of it. Where the address of the routine is kept (a callback's, a member pointer's)
        # or the port calls it: what a call by a member pointer can give. (A game's callback that hands more on, unread: none was seen.)
        late = {'t1', 't2', 't3', 'f14', 'f15', 'f16', 'f17', 'f18', 'f19'}      # (few routines have them)
        supply, sent, asks = collections.defaultdict(set), collections.defaultdict(set), []
        for n, (_, r, flow) in enumerate(self.flows):
            me = self.flow_of[n]
            asks += [(me, (me[0], key), sets, on) for _, key, sets, on in self.given_in(r, flow)]
        for me in {*self.flow_of, *self.lost_at}:
            if me[1] in self.kept:
                supply[me] = {'a0', *VARIADIC[BY_MEMBER_POINTER]}
        # Read by a method, or by one of its own class that it hands them on to.
        takes = collections.defaultdict(set)
        again = True
        while again:
            again = False
            for me, (_, key), sets, on in asks:
                if isinstance(key, int) or not on & late:
                    continue
                for head in self.in_table.get(me[1], ()):
                    t = self.table_has.get((head, key[1]))
                    for m in self.homes.get(t, ()):
                        new = on & late & (plain((m, t)) | takes[m, t]) - takes[me]
                        if new:
                            takes[me] |= new
                            again = True
        again = True
        while again:
            again, grown = False, set()
            for me, key, sets, on in asks:
                new = (sets | on & supply[me]) - sent[key]
                if new:
                    sent[key] |= new
                    grown.add(key)
            for key in grown:
                to = whom(*key)
                to = [t for t, _ in to] if isinstance(to, tuple) else []
                # (a later register at a pointer call: for the methods there that read it, if there are any)
                only = set() if isinstance(key[1], int) else late & sent[key] & set().union(*(plain(t) | takes[t] for t in to))
                for t in to:
                    new = sent[key] - (only - plain(t) - takes[t])
                    if not new <= supply[t]:
                        supply[t] |= new
                        again = True
        self.supply = {k: frozenset(v) for k, v in supply.items()}

        # The later registers: where some call at that place of the tables sets one itself, such a method is
        # called from there, and not from a routine that would only have it by chance.
        set_at = collections.defaultdict(set)
        for me, (_, key), sets, on in asks:
            if not isinstance(key, int):
                set_at[key[1]] |= sets

        def all_of(xs):         # (long lists, and the same few sets again and again)
            return set().union(*{id(got): got for x in xs for got in (plain(x), maybe[x]) if got}.values())

        def handed(me, key, to):
            if to is None or isinstance(to, set):
                return ARGUMENTS if to is None else to
            if key == BY_MEMBER_POINTER:
                return {'a0', *VARIADIC[key]}
            if isinstance(key, int) or len(key) > 2 and (me[0], key) not in listed:
                return all_of(x for x, _ in to)
            # The class is not known, or there can be others: every class's method at that place of its table. What hardly any of
            # them reads is handed on only by a routine whose own callers are known, and all give it (`refused`), or when it is for
            # another method of a class that has this one too.
            sure = listed.get((me[0], key), ())
            got = all_of(x for x, _ in to if x not in sure)
            got -= set() if me in seen else ARGUMENTS - some_read(tuple(x for x, _ in to))
            got -= late & set_at[key[1]]
            beside = {self.table_has.get((head, key[1])) for head in self.in_table.get(me[1], ())} - {None}
            got.update(*(plain(x) | maybe[x] for x in sure), *(plain(x) | maybe[x] for x, _ in to if x[1] in beside))
            return got
        settle(maybe, handed,
               lambda me, got: got & supply[me] - refused[me] - need[me])
        self.need, self.maybe, self.refused = ({k: frozenset(v) for k, v in d.items()} for d in (need, maybe, refused))
        self.reach = {k: tuple(x for x, _ in all_at(v)) for k, v in self.reach.items()}
        self.gives = {k: tuple(v) for k, v in gives.items()}

    def reads(self, ids):
        """(what any of some routines reads, what each does, what some may hand on)"""
        every, any_, maybe = None, set(), set()
        for x in ids:
            got = self.need.get(x)
            got = self.wants.get(x[1], set()) if got is None else got
            any_ |= got
            maybe |= self.maybe.get(x, set())
            every = set(got) if every is None else every & got
        return any_, every or set(), maybe

    def given_in(self, r, flow):
        """For each call: ('call' or 'tail', its key, the argument registers set on some way there since the last call, those still as they came).
        One that a call can have changed on some way there is not as it came."""
        into = {b.n: None for b in r.blocks}
        into[r.blocks[0].n] = (frozenset(), frozenset(ARGUMENTS), frozenset())
        out, todo = {}, [r.blocks[0]]
        while todo:
            b = todo.pop()
            sets, on, left = map(set, into[b.n])
            for k, op in enumerate(flow[b.n]):
                if op[0] == 'set' and op[1] in ARGUMENTS:
                    sets.add(op[1])
                    on.discard(op[1])
                    left.discard(op[1])
                elif op[0] in ('call', 'tail'):
                    out[b.n, k] = (op[0], op[1], frozenset(sets), frozenset(on - left))
                    changed = self.sets.get(op[1], TEMPS)
                    sets -= changed
                    on -= changed
                    left |= changed & ARGUMENTS
            for t in b.end[1:] if b.end and b.end[0] == 'go' else b.end[2:] if b.end and b.end[0] == 'if' else ():
                was = into[t.n]
                now = (frozenset(sets), frozenset(on), frozenset(left)) if was is None else (was[0] | sets, was[1] | on, was[2] | left)
                if now != was:
                    into[t.n] = now
                    todo.append(t)
        return out.values()

    def scan(self, address, body, module):
        self.module, self.address = module, address
        body = body.replace('VP2S_LIFTED_NAMES;', '')
        try:
            r = Routine('', self.plain(body))
        except (Unsupported, IndexError, TypeError):
            self.unread += 1
            self.lost.add(address)
            self.lost_at.append((module, address))
            both = {'v0', 'f0'} if 'fu[0]' in body else {'v0'}
            for t in re.findall(r'call\.(?:guest|direct|runOn)\(0x([0-9a-f]+)', body):
                self.live[int(t, 16)] |= both
            for off in re.findall(r't9 = lw\(u32\(t9\) \+ (0x[0-9a-f]+|\d+)\)', body):
                self.slots[int(off, 0)] |= both
            return
        # Items: ('use', reg), ('set', reg), ('call', key), ('tail', key).
        flow, last = {}, {}
        for b in r.blocks:
            ops = []
            for s in b.code:
                self.statement(s, ops, last)
            if b.end and b.end[0] == 'if':
                self.walk(b.end[1], ops, last)
            flow[b.n] = tuple(self.same.setdefault(op, op) for op in ops)
            b.code = ()             # (only the blocks' order is asked for after this: the text of them all was 6 GB)
            if b.end and b.end[0] == 'if':
                b.end = ('if', None, *b.end[2:])
        self.flows.append((address, r, flow))
        self.flow_of.append((module, address))
        r.labels = r.mentions = None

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

    def live_in(self, address, r, flow, found, reads=None):
        """Backwards: which temporaries are read before they are set again. What is live at the start; `found`: call ->
        (its key, what is live after it). (Run some 150,000 times: a set of them is a number, a bit each.)"""
        blocks = self.steps_of.get(id(flow)) or self.steps_of.setdefault(id(flow), self.steps_back(r, flow))
        wanted = {}         # what a call's callee reads: the same all through one run
        into = [0] * len(r.blocks)
        again = True
        while again:
            again = False
            for n, name, now, after, steps in blocks:
                for t in after:
                    now |= into[t]
                for keep, more, call in steps:
                    now = now & keep | more
                    if call is None:
                        continue
                    k, key, tail, never, spared = call
                    if tail:
                        now = AT_EXIT
                    if never:
                        now = 0
                    if found is not None:
                        found.setdefault((name, k), (key, set()))[1].update(x for x in registers_in(now) if x[1] != UNKNOWN)
                    if key not in wanted:
                        wanted[key] = sum(HERE[x] for x in (reads(key) if reads else self.wants.get(key, ())))
                    now = now & spared | wanted[key]
                if now != into[n]:
                    into[n] = now
                    again = True
        return registers_in(into[0])

    def steps_back(self, r, flow):
        """A routine's blocks for live_in, the last first: (its place, its number, what is live at its end, the blocks after it, its steps
        backwards: what is kept, what is added, then a call or None)."""
        number = {b.n: k for k, b in enumerate(r.blocks)}
        out = []
        for b in reversed(r.blocks):
            if b.end is None:
                continue
            steps, keep, more = [], -1, 0
            for k, op in reversed(list(enumerate(flow[b.n]))):
                if op[0] == 'use':
                    more |= HERE[op[1]]
                elif op[0] == 'set':
                    keep, more = keep & ~BOTH[op[1]], more & ~BOTH[op[1]]
                else:
                    spared = ~sum(BOTH[x] for x in self.sets.get(op[1], TEMPS))
                    steps.append((keep, more, (k, op[1], op[0] == 'tail', op[1] in self.never, spared)))
                    keep, more = -1, 0
            steps.append((keep, more, None))
            after = b.end[1:] if b.end[0] == 'go' else b.end[2:] if b.end[0] == 'if' else ()
            out.append((number[b.n], b.n, AT_EXIT if b.end[0] == 'ret' else 0, tuple(number[t.n] for t in after), steps))
        return out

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
            if to[0] == 'id' and to[1] == 'v1':
                last['v1'] = constant(s[2])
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
                back = e[2][1][1] if len(e[2]) > 1 and e[2][1][0] == 'n' else self.address
                given = pointed_at(self.address, back, key[1]) if t[0] != 'n' else None
                if t[0] != 'n' and (given := self.reach.get((self.module, back)) if given is None else given) is not None:
                    key = (*key, given)
                ops.append(('tail' if name == 'call.runOn' else 'call', key))
                return
            if name == 'lookUpBlock':
                ops += [('call', 0x1012b0)]
                return
            if name == 'bozo_syscall':
                known = kernel_reads(last.get('v1'))
                ops += [('use', n) for n in ((UNKNOWN,) if known is None else known)]
            for x in e[2]:
                self.walk(x, ops, last)
            if name in ('call.save128', 'call.load128') and len(e[2]) == 2 and e[2][1][0] == 'n' and NAMES[e[2][1][1]] in TEMPS:
                ops.append(('use' if name == 'call.save128' else 'set', NAMES[e[2][1][1]]))      # (after the address is read)
        elif e[0] not in ('n',):
            for x in e[1:]:
                if isinstance(x, tuple):
                    self.walk(x, ops, last)

    def check(self, address, w):
        """A cleaned routine leaves every temporary as it was, but its result and those it hands over (spare_...)."""
        ints, floats = w.wrote()
        for reg in sorted(self.live.get(address, set()) - {w.result, *w.results.void}):
            if (floats >> int(reg[1:]) & 1) if reg[0] == 'f' else (ints >> NUMBER[reg] & 1):
                raise Unsupported(f'a caller reads the {reg} it leaves')

    def result(self, address):
        live = self.live.get(address, set())

        def pick(got):
            seen = {self.proven[address]} if address in self.proven else self.sure.get(address, set()) & {'v0', 'f0'}
            want = [x for x in (('f0', 'v0') if seen == {'f0'} else ('v0', 'f0')) if x in live and got[x] == 'all']
            return want[0] if want else None
        pick.live, pick.void, pick.sure = live, [], self.sure.get(address, set())
        return pick


class Image:
    """The words of a module's loaded segments: asked for by address like a dict, gone through as (address, word). (As pairs of
    numbers in dicts the 350 modules took 6 GB, in lists 3 more.)"""

    def __init__(self, path):
        import array
        import struct
        d = Path(path).read_bytes()
        at, n = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
        self.parts = []
        for i in range(n):
            t, o, v, _, f, *_ = struct.unpack_from('<8I', d, at + 32 * i)
            if t == 1 and f:
                self.parts.append((v, array.array('I', d[o:o + (f & ~3)])))

    def get(self, address, default=None):
        for v, words in reversed(self.parts):
            k = address - v
            if k >= 0 and not k & 3 and k >> 2 < len(words):
                return words[k >> 2]
        return default

    def __contains__(self, address):
        return self.get(address) is not None

    def __getitem__(self, address):
        w = self.get(address)
        if w is None:
            raise KeyError(address)
        return w

    def __iter__(self):
        for v, words in self.parts:
            yield from zip(range(v, v + 4 * len(words), 4), words)

    def digest(self):
        return hashlib.sha256(b''.join(v.to_bytes(4, 'little') + words.tobytes() for v, words in self.parts)).digest()


def image_words(path):
    return Image(path)


# Library routines the engine runs natively: their names and arguments.
# A word of the frame that is copied into a record though nothing set it: it held what an earlier routine had left at that depth
# of the stack, 0 in every scene played (261060, an effect from its record: the w of its speed and of its change). It starts as 0 here.
STARTS_UNSET = {0x261060: 0x9c}
KEEPS_FRAME = {0x1f7370}      # a handler of the port reads the return address in this one's frame (native_math.cpp, 1f6f94)
KEEPS_FRAME_OF = {'mod003::fn_449580'}      # the same, 449790: a name tab's own writer (46cb50) is told by it (native_ui_text.cpp)
# The battle labels' renderer: at sixteen of its instructions a fan translation built on the USA disc runs its own word, which sets
# or reads another register than the USA one (native_language.cpp, fanInstruction): only a draft holds them all.
KEEPS_FRAME_OF |= {'mod028::fn_4c8fb0'}
# Where idle threads sit frame after frame: SleepThread's callers, the thread body 119750 and the shop's 420890 under it. As C++
# they would keep a host stack for ever, and no state can be saved while one is kept (VP2S_DECOMP_TRACE_KEPT shows them).
RESTS = {0x1196f0, 0x10a2d0, 0x119750, 0x420890, 0x138258}
RESTS |= {0x29e080}          # the wait for a flag itself: clean.cpp's waitWhile calls it
# Bodies of threads: they loop for ever and wait inside the loop (tests/test_bozo_kept.py, and the co-op tests: a guest takes the host's state)
RESTS |= {0x1076a0, 0x107e10, 0x108720, 0x11be70, 0x11c550, 0x299c30, 0x2bdd10}
# Polled in a loop until a disc read is done (2ec610): only the call to the draft lets the other threads run, so as C++ the loop
# never ends. The proof compares results and cannot see it; the boot does.
POLLED = {0x103870}
# Their handlers (native_ui_windows.cpp) go by the return address and by their caller's s0 and s4: the menu's image list, the window's border.
ASKS_CALLER = {0x2ead10, 0x2eb3a0}
# Sites whose handlers change other registers than their instruction does, or decide by the return address on entry.
# Cheat sites read one by one (native_cheats.cpp): they set the register their instruction sets, or leave its store out,
# from the registers it and the code around it use.
OWN_RESULT = {0x220634, 0x2b7c68, 0x2dbe1c, 0x2e0bec, 0x306754, 0x3067b4, 0x371cb0, 0x398e10,
              0x3a0018, 0x3a8ca0, 0x3af1e8, 0x3af478, 0x3b5e58, 0x3bb5c8, 0x3d39ec, 0x405e18, 0x413c08,
              0x41a00c, 0x41a528, 0x46e59c, 0x496314, 0x496320, 0x499af0, 0x49a6ac, 0x49d758,
              0x49e094, 0x4a0158, 0x4a0bc8, 0x4a1420, 0x49a934, 0x397c84, 0x48934c,
              0x3ad640, 0x431cb8, 0x3c019c, 0x3d2644,      # (native_code_check, native_coop_move; 48934c and the last two put right what the load then reads)
              0x2e90c0, 0x2e90d8, 0x463ba0, 0x463f44, 0x3b9dd0, 0x36e9cc, 0x41e344,      # native_language, _camp_cheats, _cheats, _coop_move
              # native_language.cpp's battle labels: nothing without a fan translation. With one, its own word there may set
              # another register or read one more: all such ones are in 4c8fb0, a draft for it (KEEPS_FRAME_OF).
              0x386a34, 0x3878c0, 0x4c93f8, 0x4c93fc, 0x4c9400, 0x4c9404, 0x4c9408, 0x4c940c, 0x4c9410,
              0x4c9414, 0x4c9418, 0x4c941c, 0x4c9420, 0x4c9428, 0x4c9ab8, 0x4c9abc, 0x4c9c00, 0x4c9c04,
              0x4c9d94, 0x4c9d9c, 0x4ca5dc, 0x4db070, 0x4db09c, 0x4db0dc, 0x4dc37c, 0x4dc3b4}
# Handlers read that set one register more, whether they do the instruction or not: site -> it.
GIVES = {0x3ee288: 'a1', 0x2c3cb4: 'v0',                         # native_warp.cpp, native_seed.cpp (at an instruction that sets none)
         0x3d4134: 'a0', 0x3e2ec4: 'a0', 0x410cc0: 's0',         # native_cheats.cpp: the EXP total, the drops
         0x41a368: 'v0', 0x41cb1c: 'v0', 0x23e1a4: 'v0', 0x49d764: 'a1',
         0x3d364c: 'a0', 0x4427d0: 'a0', 0x4524f0: 'a0', 0x2075cc: 'a0', 0x29a4dc: 'a0',      # the object a finished draw belongs to
         0x443238: 'a0', 0x447a48: 'a0', 0x447d60: 'a0',                                     # native_textures.cpp: the same
         0x30ce84: 'v0', 0x306a10: 's1', 0x306bc4: 'at',                                     # native_load_progress.cpp
         0x4634c8: 'v0', 0x461540: 's0', 0x2f07d0: 'a2', 0x2f07dc: 'v0',                     # native_camp_cheats.cpp
         0x495bec: 's2', 0x495ca0: 'v1'}                                                     # native_settings_tabs.cpp
# Of those, the ones that always set it, so that it need not be known before.
SETS_ALWAYS = {0x3d364c, 0x4427d0, 0x4524f0, 0x2075cc, 0x29a4dc, 0x306a10, 0x306bc4}
# (native_coop_move.cpp's hide, 489390, asks who called: it stays.)
# Handlers that read `at` (the timer's address, a range test's bound): no other one is given it. Which ones: grep `r[1]` in bozo/native_*.
READS_AT = {0x29e43c, 0x29e444, 0x221698, 0x22169c, 0x22106c, 0x2bd5d8, 0x306bc4}
PORT_CHANGES = {int(x, 16) for name in ('camp_cheats', 'cheats', 'coop', 'coop_move', 'language', 'code_check', 'load_progress', 'media_buffer', 'music',
                                        'depth_blur', 'depth_probe', 'flare', 'controller', 'kernel', 'procedural', 'particle_draws')
                for f in (Path(__file__).parents[1] / 'bozo').glob(f'native_{name}.*') for x in re.findall(r'0x([0-9a-fA-F]{6})\b', f.read_text(encoding='utf-8', errors='replace'))} | {
                0x2c3cb4,      # native_seed.cpp: the warm-up's count, in v0
                0x447a48,      # native_textures.cpp: sets a0 where the instruction sets t0
                0x2cb490,      # native_scene.cpp: asks for the calling routine's fp (221260's frame)
                0x374c04, 0x374c10, 0x3843a0, 0x4427c4, 0x4427d0, 0x4524e4, 0x4524f0}      # in pieces of a longer routine, whose stack or registers they go by
PORT_CHANGES -= OWN_RESULT | GIVES.keys()
# Read one by one: they look at the registers of the instruction and the code around it, at the stack's place as a key of their
# own and at the original's pc, and change nothing (or what GIVES says). 253770, 2549a0, 2550d0 are not among them (their
# caller's s3), nor 2cb490 (its fp), 376490, 376f68, 4de718 (words of the frame), 489390 (who called), 4319a0, 431b58, 3ad560
# (they step a loop on), 4610d4 (it may run the game's own code), 3702a0 and its two like (two more registers).
READ_WHOLE = {0x2bd9b0, 0x2bdac0, 0x2ba670, 0x2bd5d8, 0x2bea60, 0x2be3d0, 0x2bc1e0,      # native_media_buffer.cpp
              0x1ffe88, 0x22f160, 0x24769c, 0x255b50, 0x2075bc,                         # _depth_blur, _particle_draws, _procedural_draws, _flare, _state_setup
              0x29cc00, 0x29cc30, 0x29cd7c, 0x29cf14, 0x29cf30, 0x447af0, 0x36b5d4, 0x36b5d8, 0x36b6b4,      # _textures
              0x3d363c, 0x3d38d4, 0x4427c4, 0x4524e4, 0x374c04, 0x374c10,               # _screen_rect, _screen_zoom
              0x42e144, 0x42ebd8, 0x42efe0, 0x42fe70, 0x3843a0,                         # _battle_sprites
              0x205ab0, 0x206808, 0x29af80, 0x29b2a8, 0x2dbde0, 0x2dbeb4, 0x2dc6c8, 0x2d9360, 0x2da980,      # _feedback, _debug_font, _frame_copy, _dof
              0x2e9640, 0x2e970c, 0x2eab28, 0x2f1050, 0x2f12cc, 0x2efe40, 0x2effe8,     # _ui_windows, _ui_sprites
              0x306b84, 0x306c58, 0x4634d0, 0x4618d8,                                   # _load_progress, _camp_cheats
              0x495c84, 0x495ca8, 0x495cb0, 0x496028, 0x496268, 0x4961d8,               # _settings_tabs
              0x46a728, 0x46a930, 0x46a938, 0x46a968, 0x46a9b4, 0x46aa00, 0x46aa04, 0x46aa70, 0x46aa7c, 0x46aad4, 0x46aaf0, 0x46ab30, 0x46ab34,
              0x46ac1c, 0x46ac28, 0x46ac68, 0x46ac94, 0x46acd8, 0x46acdc, 0x46ae00, 0x46ae04, 0x46ae28, 0x46ae2c, 0x46ae54, 0x46ae58, 0x46ae90}      # _ui_text
PORT_CHANGES -= READ_WHOLE
# Handlers not read yet: whether they look at more than their instruction's registers (24769c: at ra and s0) is not known.
PORT_CHANGES |= {int(x, 16) for x in Path(__file__).with_name('vp2_clean_unread.txt').read_text(encoding='utf-8').split()}
LIBRARY = {0x132c88: ('copyMemory', ('a0', 'a1', 'a2')), 0x132e40: ('fillMemory', ('a0', 'a1', 'a2')), 0x137460: ('flushCache', ('a0',))}


# The movie library's entries, whose handlers (native_media_buffer.cpp) read s1, s3 and the stack of the routine that calls.
CALLER_READ = {0x1ef6f8, 0x1f02a0, 0x1f4990}
# Entries whose handlers were read: they look at their arguments and at the return address (a bridge gives it), or at the
# stack's place as a key of their own (102650), at nothing else of the caller's. (Beside them, diagnostics.)
CALLER_UNSEEN = {0x213fd0, 0x214100, 0x214210, 0x214300, 0x2143e0, 0x2144c0,      # sines and cosines (native_trig.cpp)
                 0x2f0de0, 0x2ec320, 0x120860, 0x102650, 0x1131c0, 0x410df0,
                 0x4ab680, 0x4944e0, 0x494530, 0x490570, 0x214c40,               # nearest point, plane hits, squad (native_math.cpp)
                 0x2e90b0, 0x29af80, 0x2e74f0, 0x2efe40, 0x2cd020, 0x361080,             # glyph codes, debug font, text, icons, DOF blocks
                 0x2bbfc0, 0x2bc1e0, 0x2bea60,                                   # the movie's buffer (native_media_buffer.cpp)
                 0x221030, 0x2205c0, 0x114550, 0x29cc30,                         # scene wait, visibility, composition, images
                 0x115830, 0x116070,                                             # depth blur: its stack arguments are the call's own
                 0x447af0}                                                       # an image's resource let go: its object, a0
# (Not 2ead10 and 2eb3a0, whose handlers read their caller's s0 and s4, nor 11f5a0, the frame's end, nor 247ec0, whose handler
# goes by the caller's address and stack.)


class Bridges:
    """The routines a cleaned one calls that are not cleaned themselves (clean.h Bridge): drafts, the original's, methods
    through an object's table. What each reads and leaves, by address: where several modules have one there, all's."""

    def __init__(self, items, callers, images):
        self.callers, self.images = callers, images
        self.stacked, self.hand, self.asked, self.vectored = set(), set(), {}, {}
        # Routines in which the port has handlers: some ask from where they were called (`sited`; so do the system's calls: a
        # thread that waits goes on at its return address, and at the call itself it would wait again), and one that runs before
        # the routine has a frame of its own may look at its caller's registers (`early`).
        self.sited, self.early, self.drafted = set(), set(CALLER_READ), {int(i[2], 16) for i in items}
        for i in items:
            if 'call.native(' in i[6]:
                self.sited.add(int(i[2], 16))
                if 'sp = sx32(u32(sp) -' not in i[6][:i[6].index('call.native(')] and int(i[2], 16) not in CALLER_UNSEEN:
                    self.early.add(int(i[2], 16))
        # Called past the port's own handlers (the heap, whose handlers call it), as the drafts do.
        self.past = {int(t, 16) for i in items for t in re.findall(r'call\.direct\(0x([0-9a-f]+)', i[6])}
        self.slots = collections.defaultdict(set)
        for a, m in callers.methods.items():
            for off in m:
                self.slots[off].add(a)
        for i in items:
            a, body = int(i[2], 16), i[6]
            sizes = [int(n, 0) for n in re.findall(r'\bsp = sx32\(u32\(sp\) - (\w+)\)', body)]
            if any(int(k, 0) >= sum(sizes) for k in re.findall(r'u32\(sp\) \+ (0x[0-9a-f]+|\d+)\b', body)):
                self.stacked.add(a)
            if a in callers.lost or by_hand(i):
                self.hand.add(a)

    def vectors(self, module, a):
        """The VU0 registers a routine and all it calls may write, from the instructions; None when not known (a method, a VU0 program)."""
        if (module, a) not in self.vectored:
            self.vectored[module, a] = self.vectors_from(module, a)
        return self.vectored[module, a]

    def vectors_from(self, module, a):
        got, seen, todo = set(), set(), []

        def go(m, pc):
            if pc in (self.images.get(m) or {}):
                todo.append((m, pc))
                return True
            homes = [h for h in ('main', 'mod001', 'mod002', 'mod003', 'mod028') if pc in self.images.get(h, ())]
            todo.extend((h, pc) for h in homes)
            return bool(homes)

        def writes(w):          # (its fields all three: at worst too much)
            op, rs = w >> 26, w >> 21 & 31
            if op == 0x36:
                got.add(w >> 16 & 31)
            elif op == 0x12 and rs & 16:
                got.update((w >> 16 & 31, w >> 11 & 31, w >> 6 & 31))
            elif op == 0x12 and rs == 5:
                got.add(w >> 11 & 31)
            return not (op == 0x12 and rs & 16 and w & 63 in (0x38, 0x39))

        if not go(module, a):
            return None
        while todo:
            m, pc = todo.pop()
            if (m, pc) in seen:
                continue
            seen.add((m, pc))
            words = self.images[m]
            w = words.get(pc)
            if w is None or len(seen) > 20000 or not writes(w):
                return None
            op, rs, rt, fn = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 63
            slot = words.get(pc + 4, 0)
            if op == 0 and fn in (9, 12) or op == 1 and rt & 16:        # a call through a register, the kernel's, a linking branch
                return None
            if op == 0 and fn == 8:
                if not writes(slot):
                    return None
                if rs != 31:
                    table = jump_table(words, pc)
                    if table is None or not all(go(m, x) for x in table[1]):
                        return None
                continue
            if op in (2, 3):
                if not writes(slot) or not go(m, (w & 0x3ffffff) << 2):
                    return None
                if op == 3:
                    todo.append((m, pc + 8))
                continue
            if op in (1, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17) or op in (0x10, 0x11, 0x12) and rs == 8:
                todo.append((m, pc + 4 + ((w & 0xffff) - (w & 0x8000) * 2) * 4))
                if op in (4, 0x14) and rs == rt:         # (always taken: its slot alone)
                    if not writes(slot):
                        return None
                    continue
            todo.append((m, pc + 4))
        return got

    def reads(self, module, a, under=()):
        """The argument registers a routine reads before it sets them, from its instructions (and its callees')."""
        words = self.images.get(module) or {}
        if a not in words:          # in one of the modules that stay beside it; of several at the address, what any reads
            homes = [m for m in ('main', 'mod001', 'mod002', 'mod003', 'mod028') if a in self.images.get(m, ())]
            if not homes:
                raise Unsupported('calls a routine with no code')
            if len(homes) > 1:
                return set().union(*(self.reads(m, a, under) for m in homes))
            module, words = homes[0], self.images[homes[0]]
        if (module, a) in self.asked:
            return self.asked[module, a]
        if a in under:
            return set()
        got, seen, todo = set(), {}, [(a, frozenset())]
        args = {n: r for r, n in NUMBER.items() if r in INT_ARGS}
        while todo:
            pc, done = todo.pop()
            while True:
                if pc in seen and seen[pc] <= done or pc not in words or len(seen) > 6000:
                    break
                seen[pc] = seen[pc] & done if pc in seen else done
                w = words[pc]
                step = self.instruction(w)
                if step is None:
                    raise Unsupported('calls a routine with no draft')
                uses, sets, kind = step
                if w >> 26 == 0 and w & 63 == 12:
                    before = words.get(pc - 4, 0)
                    known = kernel_reads((before & 0xffff) - (before & 0x8000) * 2 if before >> 16 == 0x2403 else None)
                    if before & 0xffff in (4, 35, 36):        # the program or the thread ends
                        break
                    if known is None:
                        raise Unsupported('a call of the kernel not known')
                    uses = {NUMBER[n] for n in known}
                got |= {args[n] if isinstance(n, int) else n for n in uses if (n in args if isinstance(n, int) else 12 <= int(n[1:]) < 20) and n not in done}
                if kind is None:
                    done |= sets
                    pc += 4
                    continue
                # A branch or a jump: its delay slot first.
                after = self.instruction(words.get(pc + 4, 0))
                if after is None:
                    raise Unsupported('calls a routine with no draft')
                got |= {args[n] if isinstance(n, int) else n for n in after[0] if (n in args if isinstance(n, int) else 12 <= int(n[1:]) < 20) and n not in done | sets}
                done = done | sets | after[1]
                if kind == 'jr':
                    if w >> 21 & 31 != 31:
                        table = jump_table(words, pc)
                        if table is None:       # where to is not known here: what follows may read every argument not set yet
                            got |= {args[n] for n in args if n not in done} | {f'f{n}' for n in range(12, 20) if f'f{n}' not in done}
                            break
                        todo += [(t, done) for t in sorted(set(table[1]))]
                    break
                if kind in ('jal', 'j'):
                    t = (w & 0x3ffffff) << 2
                    if kind == 'j' and abs(t - a) < 0x3000:
                        pc = t
                        continue
                    got |= {r for r in self.reads(module, t, (*under, a)) if (NUMBER[r] if r in NUMBER else r) not in done}
                    if kind == 'j':
                        break
                    done = done | set(range(1, 16)) | {f'f{n}' for n in range(20)}
                elif kind == 'jalr':
                    done = done | set(range(1, 16)) | {f'f{n}' for n in range(20)}
                else:
                    todo.append((pc + 4 + ((w & 0xffff) - (w & 0x8000) * 2) * 4, done))
                pc += 8
        got -= NOT_READ.get(a, set())
        self.asked[module, a] = got
        return got

    @staticmethod
    def instruction(w):
        """(registers read, registers set, None or how it moves on); None: not one this knows."""
        op, rs, rt, rd, low = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 63
        no = frozenset()
        if op == 0:
            if low in (13, 15):
                return no, no, None
            if low in (8, 9):
                return {rs}, no if low == 8 else {rd}, 'jr' if low == 8 else 'jalr'
            if low == 12:
                return no, {2}, None
            if low in (0, 2, 3, 56, 58, 59, 60, 62, 63):
                return {rt}, {rd}, None
            return {rs, rt}, {rd}, None
        if op == 1:
            return {rs}, no, 'branch'
        if op in (2, 3):
            return no, no, 'j' if op == 2 else 'jal'
        if op in (4, 5, 20, 21):
            return {rs, rt}, no, 'branch'
        if op in (6, 7, 22, 23):
            return {rs}, no, 'branch'
        if 8 <= op < 16 or op in (24, 25):
            return {rs}, {rt}, None
        if op == 17:
            if rs in (0, 2):
                return ({f'f{rd}'} if rs == 0 else no), {rt}, None
            if rs in (4, 6):
                return {rt}, ({f'f{rd}'} if rs == 4 else no), None
            if rs == 8:
                return no, no, 'branch'
            fd = w >> 6 & 31
            return {f'f{rd}', f'f{rt}'}, {f'f{fd}'}, None
        if op == 28:
            return {rs, rt}, {rd}, None
        if op in (26, 27, 30, 32, 33, 34, 35, 36, 37, 38, 39, 55):
            return {rs} | ({rt} if op in (26, 27, 34, 38) else set()), {rt}, None
        if op in (31, 40, 41, 42, 43, 44, 45, 46, 63):
            return {rs, rt}, no, None
        if op == 49:
            return {rs}, {f'f{rt}'}, None
        if op == 57:
            return {rs, f'f{rt}'}, no, None
        if op == 16:
            return (no if rs in (0, 16) else {rt}), ({rt} if rs == 0 else no), 'branch' if rs == 8 else None
        if op == 18:
            return ({rt} if rs in (5, 6) else no), ({rt} if rs in (1, 2) else no), 'branch' if rs == 8 else None
        if op in (54, 62):
            return {rs}, no, None
        if op in (47, 51):
            return no, no, None
        return None

    @staticmethod
    def order(wants):
        """(the arguments, what is read outside the calling convention)"""
        every = sorted(wants, key=lambda r: (r[0] == 'f', number(r)))
        plain = [r for r in every if r in INT_ARGS or r[0] == 'f' and 12 <= int(r[1:]) < 20]
        return plain, tuple(r for r in every if r not in plain)

    def leaves(self, live, sets):
        got = [r for r in ('v0', 'f0') if r in live and r in sets]
        ints, floats = 1 | 3 << 26, 0
        for reg in sets:
            if reg in NUMBER:
                ints |= 1 << NUMBER[reg]
            elif reg[0] == 'f' and reg[1:].isdigit():
                floats |= 1 << int(reg[1:])
        return got[0] if got else None, len(got) == 2, ints, floats

    def text(self, c, kinds, target):
        kind = {None: 'void', 'v0': c.returns, 'f0': 'f32'}
        text = '' if target is None else (f'static const AddOut out_{c.name}{{0x{target:x},0x{c.ints:x},0x{c.floats:x},'
                                          f'{"false" if target in Routine.never else "true"}}};\n')
        head = (['i32 method'] if target is None else []) + (['i32 site'] if c.sited else [])
        to = 'u32(method)' if target is None else f'0x{target:x}' + (', true' if target in self.past else '')
        for n, give in ((c.name, c.result), (c.name + '_real', 'f0')) if c.either else ((c.name, c.result),):
            text += (f'inline {kind[give]} {n}({", ".join(head + [f"{k} {r}" for r, k in kinds])})\n{{\n    Bridge to{{{to}}};\n'
                     + ''.join(f'    to.{"real" if k == "f32" else "whole"}({r[1:] if k == "f32" else NUMBER[r]}) = {r};\n' for r, k in kinds)
                     + ('    to.from(u32(site));\n' if c.sited else '') + '    to.run();\n' + {None: '', 'v0': '    return to.whole(2);\n' if c.returns == 'i64' else '    return to.word(2);\n', 'f0': '    return to.real(0);\n'}[give] + '}\n')
        return text

    @staticmethod
    def kinds(params):
        return [(r, 'f32' if r[0] == 'f' else 'i64') for r in params]

    def get(self, module, a, draft):
        """A Callee whose `name` is the bridge's, and the bridge's text."""
        name, some, only = f'draft_{module or "main"}_{a:x}', set(), None       # (`some`: read by the routine of some of the modules only)
        if a in self.early:
            raise Unsupported('a handler of the port that may look at its caller')
        if a in LIBRARY:
            name, wants = LIBRARY[a]
        elif draft and a not in self.hand and (ids := self.callers.whom(self.images, module, a))[1] and ids[0][0] in self.callers.need:
            wants, _, only = self.callers.reads(ids[0])
        elif draft and a not in self.hand:
            wants = self.callers.wants[a]
        elif a in self.drafted and a not in self.hand and a not in self.images.get(module, ()):
            # Several modules have a routine there and which one is loaded is not known here (the field calls into the map view
            # that is open): what any of them reads. (What stays in memory beside the caller says nothing of it.)
            wants = self.callers.wants[a]
            some = (set(wants) & ARGUMENTS) - self.read_by_all(a)
        else:
            wants = self.reads(module, a)
        if UNKNOWN in wants:
            raise Unsupported('a routine whose arguments are not known')
        result, either, ints, floats = self.leaves(self.callers.live[a], self.callers.sets.get(a, TEMPS))
        if a in LIBRARY:
            either = False
        if only is None:
            only = self.callers.reads([(m, a) for m in self.callers.homes.get(a, ())])[2]
        maybe = set() if a in LIBRARY else only - set(wants) | some | VARIADIC.get(a, frozenset())
        if a not in LIBRARY and a not in self.drafted:
            # The port may stand in for it, and look at an argument that the original leaves alone: whatever every caller gives.
            known = [self.callers.refused[x] for x in ((m, a) for m in self.callers.homes.get(a, (None,))) if x in self.callers.refused]
            maybe |= ARGUMENTS - set().union(*known) - set(wants) if known else set()
        plain, odd = self.order(set(wants) | maybe)
        kinds = self.kinds(plain)
        leaves = tuple(r for r in self.callers.live[a] if r not in ('v0', 'f0') and r in self.callers.sets.get(a, TEMPS))
        gives = 'i64' if WIDE is None or (f'draft.{module or "main"}', a, 'v0') in WIDE else 'i32'
        c = Callee(name, kinds, result, {None: 'void', 'v0': gives, 'f0': 'f32'}[result], ints, floats, 0, a in self.stacked or not draft and a not in LIBRARY, either, frozenset(maybe) if maybe else None, odd, leaves,
                   a in self.sited or a not in self.drafted and a not in LIBRARY, part=leaves)
        return c, self.text(c, kinds, a)

    def read_by_all(self, a):
        """The arguments that the routine at an address reads in every module that has one there."""
        every = None
        for m, words in self.images.items():
            if a in words:
                try:
                    got = self.reads(m, a)
                except Unsupported:
                    got = set()
                every = set(got) if every is None else every & got
        return every or set()

    def method(self, slot, call=None):
        """The methods at a place of the classes' tables: the arguments any of them reads (`perhaps`: not all do)."""
        there = slot is not None and tuple((m, a) for a in self.slots.get(slot, ()) for m in self.callers.homes.get(a, (None,))) or ()
        there = tuple(dict.fromkeys((*self.callers.reach.get(call, ()), *there)))
        told = pointed_at(Writer.at[1], call and call[1], slot if there else -1)
        if told is not None and (not told or isinstance(told[0], str)):
            wants = every = set(told)
        else:
            wants, every, maybe = self.callers.reads(self.callers.whom(self.images, *told[0])[0] if told else there)
            wants, every = (wants | maybe) & ARGUMENTS, every & ARGUMENTS
        if not there and told is None:       # a pointer from elsewhere: every argument register that holds something for it
            wants, every = {*INT_ARGS, *(f'f{n}' for n in range(12, 20))}, set()
        result, either, ints, floats = self.leaves({*self.callers.slots.get(-1, ()), 'v0', 'f0'}, TEMPS)       # (one form for them all: the text tells them by their arguments)
        wide = WIDE is None or call and ('site', call[1], 'v0') in WIDE
        return Callee('callAtWide' if wide and WIDE else 'callAt', self.kinds(self.order(wants)[0]), result, {None: 'void', 'v0': 'i64' if wide else 'i32', 'f0': 'f32'}[result],
                      ints, floats, 0, any(a in self.stacked for _, a in there), either, frozenset(wants - every),
                      sited=True)


def callers_of(items, images, port, cache, waits=False):
    """Callers, or what an earlier run found from the same drafts, images and tool. `waits`: another process is finding it."""
    # Of the tool, all but what comes after this and is not used here: the values, the writer, the bridges.
    text = Path(__file__).read_text(encoding='utf-8')
    for begin, end in (('\nclass Values:', '\nclass Block:'), ('\nclass Clean:', '\ndef drafts('), ('\n    def order(wants):', '\ndef callers_of('),
                       ('\n    def check(self, address, w):', '\ndef image_words(')):
        text = text[:text.index(begin)] + text[text.index(end):]
    text = re.sub(r'^(?:import|from) .*\n', '', text, flags=re.M)
    h = hashlib.sha256(text.split('\nclass Residents:')[0].encode())
    for i in items:
        h.update(f'{i[1]} {i[2]} {i[3]}\n{i[6]}'.encode())
    for words in images:
        h.update(words.digest())
    h.update(repr(sorted(port)).encode())
    h.update(repr(sorted(call_classes().items())).encode())
    end = time.monotonic() + 6 * 3600      # (never each its own: 3.6 GB a process. One whose parent ended is ended with it)
    while cache:
        try:
            with cache.open('rb') as f:
                if pickle.load(f) == h.hexdigest():
                    return pickle.load(f)
        except (FileNotFoundError, PermissionError, TypeError, AttributeError):
            pass
        if not waits or time.monotonic() > end:
            break
        time.sleep(1)
    c = Callers(items, images, port)
    c.flows = c.same = c.flow_of = c.steps_of = None
    if cache:
        new = cache.with_suffix('.new')
        with new.open('wb') as f:
            pickle.dump(h.hexdigest(), f)
            pickle.dump(c, f, -1)
        for _ in range(100):        # (a process that waits for it may be looking at the old one)
            try:
                new.replace(cache)
                break
            except PermissionError:
                time.sleep(0.1)
    return c


class Residents:
    """A draft runs in every module whose code its guard words match (byte-for-byte copies share one). What it takes from
    another address must then be the same there too."""

    def __init__(self, images):
        self.images = images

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
            away = {t for t in targets if t in mine and any(image.get(t + 4 * k) != mine.get(t + 4 * k) for k in range(64))}
            if away:
                raise Elsewhere(away)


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


CALL = re.compile(r'if\s*\(\s*call\.(?:guest|direct)\((0x[0-9a-f]+|u32\(\w+\))\s*,\s*(0x[0-9a-f]+)\s*(?:,\s*\d+\s*)?\)\s*\)\s*(?:return;|\{\s*return;\s*\})')


VECTOR_FORMS = [(re.compile(a), b) for a, b in (
    (r'if \(!call\.native\(0x[0-9a-f]+\)\) \{ (.*) \}', r'\1'),
    (r'std::memcpy\(&ctx->vu0_vf\[(\d+)\], &ctx->r\[(\d+)\], 16\);', lambda m: f'vtake({m[1]}, {REGISTERS[int(m[2])]});'),
    (r'std::memcpy\(&ctx->r\[(\d+)\], &ctx->vu0_vf\[(\d+)\], 16\);', lambda m: f'{REGISTERS[int(m[1])]} = vgive({m[2]});'),
    (r'call\.loadQuad\((.*), &ctx->vu0_vf\[(\d+)\]\);', r'vload(\2, \1);'),
    (r'call\.storeQuad\((.*), &ctx->vu0_vf\[(\d+)\]\);', r'vstore(\1, \2);'),
    (r'ctx->vu0_vf\[(\d+)\]', r'vr(\1)'), (r'ctx->vu0_acc', r'vr(32)'),
    (r'(vr\(\d+\))\.u\[(\d)\]', r'vlane(\1, \2)'),
    (r'ctx->vu0_q_bits = bozo::vu0::(\w+)\(ctx, (.*)\);', r'vq(v\1(\2));'), (r'ctx->vu0_q_bits', 'vqr()'),
    (r'bozo::vu0::opmula\(ctx, vr\((\d+)\), (.*)\);', r'vset(\1, vopmula(\2), 14);'),
    (r'bozo::vu0::opmsub\(ctx, vr\((\d+)\), (.*)\);', r'vset(\1, vopmsub(\2), 14);'),
    (r'bozo::vu0::(itof|ftoi)\(vr\((\d+)\), (.*), (\d+), (\d+)\);', r'vset(\2, v\1(\3, \5), \4);'),
    (r'bozo::vu0::abs\(vr\((\d+)\), (.*), (\d+)\);', r'vset(\1, vabs(\2), \3);'),
    (r'bozo::vu0::mr32\(vr\((\d+)\), (.*), (\d+)\);', r'vset(\1, vturn(\2), \3);'),
    (r'bozo::vu0::inverse\(vr\((\d+)\), (\d), (.*)\);', r'vset(\1, vinverse(\3, \2), 15);'),
    (r'ctx->vi\[0\] & 0xFFFFu', '0'),
    (r'bozo::vu0::(add|sub|mul|madd|msub|max|move)\((?:ctx, )?vr\((\d+)\), (.*), (\d+)\);', r'vset(\2, v\1(\3), \4);'),
    (r'bozo::vu0::mini\(vr\((\d+)\), (.*), (\d+)\);', r'vset(\1, vmin(\2), \3);'),
    (r'bozo::vu0::bc\(', 'vbc('), (r'bozo::vu0::broadcast\(', 'vsplat('))]


WIDE = re.compile(r'^(\s*)ctx->r\[(\d+)\] = bozo::mmi::(\w+)\(([^;]*)\);$', re.M)


def wide(body):
    """The CPU's 128-bit instructions with their registers' names: t4 = mmi_pcpyld(t6, t4)."""
    def one(m):
        if m[2] == '0' or 'ctx->sa' in m[4]:
            return m[0]
        return f'{m[1]}{REGISTERS[int(m[2])]} = mmi_{m[3]}({re.sub(chr(99) + r"tx->r.(\d+).", lambda r: REGISTERS[int(r[1])], m[4])});'
    return WIDE.sub(one, body)


MICROCALL = re.compile(r'^( *)(if \(!call\.native\(0x[0-9a-f]+\)\) \{) .*bozo_vu0_callms\(rdram, ctx, rt, (0x[0-9a-f]+|0)\); \}$', re.M)


def microcalls(module, address, body, code):
    """The programs of VU0 that a routine starts, as the statements they are (vp2_vu0_programs.py)."""
    if 'callms' not in body or address in vp2_vu0_programs.OTHERS:
        return body

    def one(m):
        entry = int(m[3], 0)
        if entry not in vp2_vu0_programs.PROGRAMS:
            return m[0]
        if entry == vp2_vu0_programs.INVERSE:       # (rows 1 to 4, inverted in their place; what it leaves elsewhere, nobody reads)
            rows = ', '.join(f'ctx->vu0_vf[{n}]' for n in (1, 2, 3, 4))
            lines = [f'bozo::vu0::inverse(ctx->vu0_vf[{24 + n}], {n}, {rows});' for n in range(4)]
            lines += [f'bozo::vu0::move(ctx->vu0_vf[{1 + n}], ctx->vu0_vf[{24 + n}], 15);' for n in range(4)]
        else:
            lines = vp2_vu0_programs.program(code, entry)
        return '\n'.join(f'{m[1]}{m[2]} {x} }}' for x in lines)
    return MICROCALL.sub(one, body)


VECTOR_NAME = re.compile(r'vu0_(vf\[\d+\]|acc|q)')
VECTOR_SET = re.compile(r'(?:loadQuad\([^;]*, &ctx->|memcpy\(&ctx->|\w+\((?:ctx, )?ctx->)vu0_(vf\[\d+\]|acc)(?!\.u)')


# The scene nodes' method that makes a matrix (+64 of their tables) leaves its rows in VU0, and the callers go on with them.
MATRIX_MAKERS = {0x64: (0x248fc0, 0x39f0d0, 0x3d5310, 0x48cb80)}


def handed_vectors(items, methods=None):
    """(setter, reader, register), of routines (module, address) that leave VU0 vectors a caller reads after them, or set
    those a callee reads: hand-written ones do, outside every rule for calls, and a plain function would not.
    `methods`: by a method's place in its class table (hexadecimal), the routines that stand there in some table."""
    sets, inside, calls, callers = {}, {}, {}, collections.defaultdict(set)
    needs, after = collections.defaultdict(set), collections.defaultdict(set)      # read as entered; (callee, reader) -> read after it
    at = collections.defaultdict(list)
    for i in items:
        key, have, called, slot = (i[1], i[2]), set(), None, None
        sets[key], calls[key] = set(), set()
        at[int(i[2], 16)].append(key)
        for line in i[6].split('\n'):
            if m := re.search(r'\bt9 = lw\(u32\(t9\) \+ (0x[0-9a-f]+|\d+)\)', line):
                slot = int(m[1], 0)
            m = re.search(r'call\.(?:guest|runOn)\(([^,)]*)', line)
            if m:
                called = int(m[1], 16) if m[1].startswith('0x') else 0      # 0: a method, not known here
                if called:
                    calls[key].add(called)
                    callers[called].add(key)
                elif methods:
                    called = methods.get(slot, ())
                    calls[key] |= set(called)
                    for a in called:
                        callers[a].add(key)
                have = set()
            if 'vu0_' not in line:
                continue
            if 'callms' in line:
                have |= {f'vf[{n}]' for n in range(32)} | {'acc', 'q'}
                continue
            m = VECTOR_SET.search(line)
            for name in VECTOR_NAME.findall(line[:m.start()] + line[m.end():] if m else line.replace('vu0_q_bits = ', '')):
                if name != 'vf[0]' and name not in have:
                    if called is None:
                        needs[key].add(name)
                    else:
                        for a in called if isinstance(called, (tuple, set, frozenset)) else (called,):
                            after[a, key].add(name)
            for name in ([m[1]] if m else []) + (['q'] if 'vu0_q_bits = ' in line else []):
                have.add(name)
                sets[key].add(name)
    span = {}
    for i in items:
        low, high = span.get(i[1], (1 << 32, 0))
        span[i[1]] = min(low, int(i[2], 16)), max(high, int(i[2], 16))

    def together(k, j):         # modules over the same addresses are never in memory at once
        return k[0] == j[0] or span[k[0]][1] < span[j[0]][0] or span[j[0]][1] < span[k[0]][0]
    links = set()
    todo = [(key, name, reader) for (a, reader), names in after.items() if a for key in at[a] if together(key, reader) for name in names]
    seen = set(todo)
    while todo:         # set by it, or by one it calls
        key, name, reader = todo.pop()
        if name in sets[key]:
            links.add((key, reader, name))
        for a in calls[key]:
            for k in at[a]:
                if (k, name, reader) not in seen and together(k, key):
                    seen.add((k, name, reader))
                    todo.append((k, name, reader))
    todo = [(k, name, key) for key, names in needs.items() for k in callers[int(key[1], 16)] if together(k, key) for name in names]
    seen = set(todo)
    while todo:         # set by the caller, or by one further up
        key, name, reader = todo.pop()
        if name in sets[key]:
            links.add((key, reader, name))
            continue
        for k in callers[int(key[1], 16)]:
            if (k, name, reader) not in seen and together(k, key):
                seen.add((k, name, reader))
                todo.append((k, name, reader))
    return links


# VU0's own random numbers (RNEXT.x vf31, then vf31 into a register): the port draws them from its stream (native_random.cpp).
DRAW = re.compile(r'if \(!call\.native\(0x([0-9a-f]+)\)\) \{ (?:untranslated\(call, 0x[0-9a-f]+, 0x4b1f043c\)|std::memcpy\(&ctx->r\[(\d+)\], &ctx->vu0_vf\[31\], 16\)); \}')


def draws(body):
    """The pairs as `rN = randomDraw(next, move)`; as they were where one is not followed by its other half."""
    found = list(DRAW.finditer(body))
    if len(found) % 2 or any(bool(m[2]) != bool(n % 2) for n, m in enumerate(found)) or any(int(b[1], 16) - int(a[1], 16) != 4 for a, b in zip(found[::2], found[1::2])):
        return body
    first = [None]

    def said(m):
        if not m[2]:
            first[0] = m[1]
            return ''
        return f'{REGISTERS[int(m[2])]} = randomDraw(0x{first[0]}, 0x{m[1]});'
    return DRAW.sub(said, body)


def vectors(body):
    """VU0's instructions in a form the parser has: vset(register, value, mask), vload, vstore, vtake, vgive, vq."""
    body = draws(body)
    for form, to in VECTOR_FORMS:
        body = form.sub(to, body)
    return body


# An adjuster (a method of a second base: `a0` moved to the whole object, then a jump to the method): the jump is the call with
# its result given on. The run on after it, into what the image has next, is never reached.
# A method that asks from where it was called is told the adjuster's own caller (`callerSite()`), which is known where it is entered
# through an object's table: no plain C++ calls such an adjuster directly (`late`).
CALLER_SITE = 0x0ca11e40
class Elsewhere(Unsupported):
    """Routines this one calls or runs on into that are other code in another module, where this one stands too."""
    def __init__(self, targets):
        super().__init__('a tail that is other code in another module')
        self.targets = targets


ADJUSTER = re.compile(r'(\s*a0 = sx32\(u32\(a0\) [-+] \w+\);)?\s*call\.runOn\((0x[0-9a-f]+)\);\s*return;\s*call\.runOn\(0x[0-9a-f]+\);\s*')


# A word read or written at any address, as the original's two halves (lwl, lwr) do together.
UNALIGNED = re.compile(r'(\b\w+ = )?bozo::([ls])([wd])l\(rdram, ctx, rt, (\(u32\(\w+\) \+ \w+\)), (\w+)\);\s*(\w+ = )?bozo::\2\3r\(rdram, ctx, rt, (u32\(\w+\)|\(u32\(\w+\) \+ \w+\)), \5\);')


def whole(m):
    top, low = (re.fullmatch(r'\(?u32\((\w+)\)(?: \+ (\w+))?\)?', m[i]) for i in (4, 7))
    last = 3 if m[3] == 'w' else 7
    if top[1] != low[1] or int(top[2], 0) - int(low[2] or '0', 0) != last or m[1] != m[6] or (m[2] == 'l') != bool(m[1]) or m[1] and m[1] != f'{m[5]} = ':
        return m[0]
    if m[2] == 'l':
        return f'{m[5]} = l{m[3]}({m[7]});'
    return f's{m[3]}({m[7]}, ' + (f'u32({m[5]}));' if m[3] == 'w' else f'{m[5]});')


# `for(;;);`: the game stops itself there (an allocation that failed, a state that cannot be).
STOPS = re.compile(r'for\(;;\)\{\s*(?:L_([0-9a-f]+):;)?\s*if\(call\.checkpoint\(\d+,0x([0-9a-f]+)\)\)\{call\.left=true;return;\}\s*\}')
# Until another thread, or the drawing, has cleared a flag.
WAITS = re.compile(r'for\(;;\)\{\s*(L_[0-9a-f]+:;)?((?:\s*at = [^;]*;)*)\s*(\w+) = lbu\(([^;]*)\);\s*if\(\3 == 0\)break;\s*if\(call\.checkpoint\([^;{}]*\)\)\{call\.left=true;return;\}\s*\}')


# A `break`: a division by 0 the compiler checked for (code 7), which ends there; and the interrupt switch (ei, di).
BREAKS = re.compile(r'ctx->pc = (0x[0-9a-f]+); bozo_break\(rdram, ctx, rt, \w+\);(?:\s*goto \w+;)?')
SWITCH = re.compile(r'ctx->pc = (0x[0-9a-f]+); bozo_set_interrupts\(rdram, ctx, rt, (true|false)\);')


def tidy_body(body):
    body = UNALIGNED.sub(whole, body)
    body = BREAKS.sub(r'stopsHere(\1);', body)
    body = SWITCH.sub(lambda m: f'interrupts({int(m[2] == "true")});', body)
    body = STOPS.sub(lambda m: f'{f"L_{m[1]}:;" if m[1] else ""} stopsHere(0x{m[2]});', body)
    # (The wait itself is a loop of mod001's, which is not loaded yet when main's own waits run.)
    body = WAITS.sub(lambda m: f'{m[1] or ""}{m[2]} waitWhile({m[4]}); {m[3]} = 0;'
                     if int(re.search(r'checkpoint\(\d+,0x([0-9a-f]+)\)', m[0])[1], 16) >= 0x1e7e00 else m[0], body)
    return CALL.sub(r'callTo(\1, \2);', CHECKPOINT.sub('', body.replace('VP2S_LIFTED_NAMES;', '')))


RUN_ON = re.compile(r'call\.runOn\((0x[0-9a-f]+)\);')
OWN_FRAME = re.compile(r'(?:\s|switch\(call\.resumedAt\)\{[^{}]*\}|\w+ = [^;]*;)*?\bsp = sx32\(u32\(sp\) - \w+\);')


def other_functions(text, tails):
    """A run on into what makes a frame of its own is a call of another function, whose return is this one's (`jumpTo`)."""
    def told(m):
        there = tails(int(m[1], 16))
        return f'jumpTo({m[1]});' if there and OWN_FRAME.match(there[there.index('{') + 1:] if there.lstrip().startswith('VP2S') else there) else m[0]
    return RUN_ON.sub(told, text)


def clean_one(body, symbol, results=default_result, tails=None, callees=None, methods=None, check=lambda w: None):
    body = tidy_body(body)
    m = ADJUSTER.fullmatch(body)
    if not m or not tails:
        for _ in range(4):
            try:
                got = clean_body(body, symbol, results, tails, callees, methods)
                check(got[1])
                return got
            except Elsewhere as x:          # calls of them: of what stands at that address in this map
                was, body = body, re.sub(r'\bcallTo\((0x[0-9a-f]+)', lambda m: f'callAt({m[1]}' if int(m[1], 16) in x.targets else m[0], body)
                if body == was or not methods:
                    raise
            except Unsupported:
                other = other_functions(body, tails) if tails else body
                if other == body:
                    raise
                body, whole_tails = other, tails
                tails = lambda target: (lambda x: x and other_functions(x, whole_tails))(whole_tails(target))
        raise Unsupported('a tail that is other code in another module')
    first = None                # the method's code in place, where it can be; a call of it; a call of what stands at that address in this map
    for way in (None, 'jumpTo', 'jumpAt') if methods else (None, 'jumpTo'):
        try:
            got = clean_body(body if way is None else f'{m[1] or ""}\n    {way}({m[2]});\n    return;\n', symbol, results, tails, callees, methods)
            check(got[1])
            return got
        except Unsupported as x:
            first = first or x
    raise first


def clean_body(*what):
    try:
        return clean_body_as(*what)
    except NeedsFrame:
        raise
    except Unsupported as x:
        if 'of two kinds' not in str(x) and 'only some paths' not in str(x):
            raise
        Clean.halves = True
        try:
            return clean_body_as(*what)
        finally:
            Clean.halves = False


def clean_body_as(body, symbol, results, tails, callees, methods):
    if 'call.native' in body and ('vu0' in body or 'Quad(' in body):
        raise Unsupported("the port's native site")
    if any(int(pc, 16) in PORT_CHANGES for pc in re.findall(r'call\.native\(0x([0-9a-f]+)\)', body)):
        raise Unsupported('a handler of the port that changes or asks more')
    def go(wide=(), frame=None):
        return Clean(Routine(symbol, body, tails, callees, methods), wide, frame, getattr(results, 'live', ()))
    frame = None
    try:
        c = go()
        if c.calls and c.stored - c.loaded:       # perhaps an argument on the stack
            raise NeedsFrame('a stack place nothing reads')
    except NeedsFrame as e:
        text = body
        for _ in range(3):
            text = body + ''.join(tails(int(t, 16)) or '' for t in set(re.findall(r'call\.(?:runOn|jump)\((0x[0-9a-f]+)\)', text)) if tails)
        sizes = {int(n, 0) for n in re.findall(r'\bsp = sx32\(u32\(sp\) - (\w+)\)', text)}
        if len(sizes) > 1:
            raise Unsupported(str(e))
        frame = sizes.pop() if sizes else 0
        c = go((), frame)
    wide = widen(c)
    # An argument that no caller gives more than a word is one here too; `narrow` lets the callers hold it to that (Clean.too_wide).
    narrow = frozenset(r for r in wide - c.v.halved if (*Writer.at, r) not in WIDE) if WIDE is not None and Writer.at else frozenset()
    if wide - narrow:
        c = go(wide - narrow, frame)
    c.narrow = narrow
    w = Writer(c, results)
    return w.write(symbol).replace(f'I32[{STATUS:#x}]', 'statusRegister()'), w


Callee = collections.namedtuple('Callee', 'name params result returns ints floats frame stacked either perhaps odd leaves sited soft part late narrow',
                                defaults=(False, False, None, (), (), False, frozenset(), (), False, frozenset()))


def frame_of(w):
    return max([-at for at in w.c.frame_sizes] + [w.c.deep, w.c.frame or 0])


def callee(name, w, wanted=()):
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
    return Callee(name, params, w.result, w.returns, *w.wrote(), frame_of(w), odd=tuple(r for r in w.reads_spare if r in wanted), leaves=w.leaves, part=tuple(r for r in w.leaves if r in w.part or r in w.passed),
                  soft=frozenset(w.soft), stacked=w.c.takes, narrow=w.c.narrow)


def registration(address, macro, rest, guard2, w, name):
    part = [x.strip() for x in rest.split(',')]          # [kind, result,] [guard at,] guard[, sites]
    part = part[2:] if macro.startswith('ROUTINE') else part
    at, guard = part[:2] if macro.endswith('GUARD_AT') else ('0', part[0])
    m = re.match(r'VP2S_GUARD2\(\w+,(\w+),(\w+)\)', guard2)
    second = (m.group(1), m.group(2)) if m else ('0', '0')
    frame = frame_of(w)
    ints, floats = w.wrote()
    return f'VP2S_CLEAN(0x{address},{at},{guard},{second[0]},{second[1]},0x{ints:x},0x{floats:x},{frame},{name})\n'


from vp2_clean_locals import chain_tags, drawn_words, stepped_writes     # (down here: what stands above is part of what callers_of() keeps its file by)
from vp2_clean_sums import summed

CALLED = re.compile(r'\b(?:fn|draft)_(main|mod\d+)_([0-9a-f]+)((?:_(?:\d|f\d+))*)\(')
ON_STACK = re.compile(r'(?:i64\()?frame(?: \+ (0x[0-9a-f]+|\d+))?\)?$')
IN_FRAME = re.compile(r'\b([IUFQ]\d+)\[frame(?: \+ (0x[0-9a-f]+|\d+))?\]')


def stack_records(text, known, here=()):
    """The fields of the records a routine keeps on its stack, by name: what they are, the routines say that it hands them to,
    or the layouts of this one (`here`)."""
    kept = {at: {t} for at, t in here}
    for m in CALLED.finditer(text) if 'frame' in text else ():
        end, depth, args, start = m.end(), 1, [], m.end()
        while depth and end < len(text):
            depth += {'(': 1, ')': -1}.get(text[end], 0)
            if not depth or depth == 1 and text[end] == ',':
                args.append(text[start:end].strip())
                start = end + 1
            end += 1
        if m[3]:        # (a draft is given only the registers it reads, behind the place it is called from)
            regs = m[3][1:].split('_')
            args = dict(zip(regs, args[len(args) - len(regs):]))
            args = [args.get(str(i), '') for i in range(8)]
        for i, arg in enumerate(args[:8]):
            if at := ON_STACK.match(arg):
                got = known.given(None if m[1] == 'main' else m[1], int(m[2], 16)).get(INT_ARGS[i])
                if got and got in known.types and known.types[got].size:
                    kept.setdefault(int(at[1] or '0', 0), set()).add(got)
    sure = {at: known.types[next(iter(t))] for at, t in kept.items() if len(t) == 1}
    sure = {at: t for at, t in sure.items() if not any(at < o < at + t.size or o < at < o + u.size for o, u in sure.items() if o != at)}

    def name(m):
        far = int(m[2] or '0', 0)
        for at, t in sure.items():
            if at <= far < at + t.size and (f := t.field(far - at)):
                return f'{m[1]}[frame + {f"{hex(at)} + " if at else ""}{f[0].name}::{f[1]}]'
        return m[0]
    return IN_FRAME.sub(name, text) if sure else text


CURSOR = re.compile(r'\bput(?:Word|Write)\((frame \+ 0x[0-9a-f]+), ')


def cursors(text, known):
    """Where the next word of a packet goes, kept on the stack while the packet is written (the layouts' PacketCursor)."""
    if 'PacketCursor' in known.types:
        for place in set(CURSOR.findall(text)):
            text = text.replace(f'I32[{place}]', f'I32[{place} + PacketCursor::packetAt]')
    return text


def body_of(text, known, module=None, address=0):
    text = variables(text)[0]
    if int(address, 16) in STARTS_UNSET:
        head = '    const i32 frame = locals.at;\n'
        if text.count(head) != 1:
            raise ValueError(f'{address}: no frame to set a word of')
        text = text.replace(head, head + f'    I32[frame + 0x{STARTS_UNSET[int(address, 16)]:x}] = 0;\n')
    if known:
        text = stack_records(text, known, known.stacks.get((module or 'main', int(address, 16)), ()))
        return cursors(written(text), known)
    return text


def written(text):
    return stepped_writes(chain_tags(drawn_words(register_packets(pointed_vectors(float_constants(stack_vectors(text)[0]))))))


def file_text(stem, items, known=None):
    """One file of the cleaned routines."""
    text = ('// Written by tools/vp2_decomp_clean.py from the drafts of the same name: plain C++.\n#include "decomp/clean.h"\n\n'
            f'namespace vp2s::decomp {{\nvoid linkClean_{stem}(){{}}\n}}\n\nnamespace vp2s::decomp::clean {{\n'
            + ''.join(sorted({d for g in items for d in g[7]})) + '\n'
            + '\n'.join(f'// {g[1] or "main"} {g[2]} {g[3]}\n{body_of(g[5], known, g[1], g[2])}{g[6]}' for g in items) + '}\n')
    if known:
        text = known.class_tables(known.sums(text))
        text = known.named(text).replace('\nnamespace vp2s::decomp::clean {\n', '\nnamespace vp2s::decomp::clean {\n' + known.constants(text), 1)
        text = summed(text)
    return text


PLACE = r'(?:i32\((?:self|a0)\)|self|a0)((?: \+ \w+::\w+)+)'
ACCESS = [(re.compile(p), role) for p, role in (
    (rf'return [IUFQ]\d+\[{PLACE}\];', 'get'),
    (rf'return i64\([IUFQ]\d+\[{PLACE}\]\);', 'get'),
    (rf'(?:U8\[[^\]]+\] = 0; )?[IUFQ]\d+\[{PLACE}\] = (?:i32\()?(?:a1|x0)\)?;', 'set'),
    (rf'(?:U8\[[^\]]+\] = 0; )?Q128\[{PLACE}\] = Q128\[(?:i32\(a1\)|a1)(?: \+ Vec4::x)?\];', 'set'),
    (rf'Q128\[(?:i32\(a1\)|a1)(?: \+ Vec4::x)?\] = Q128\[{PLACE}\];', 'copy'),
    (rf'(?:U8\[[^\]]+\] = 0; )?[IUFQ]\d+\[{PLACE}\] = (?:0|0\.0f|q128{{}});', 'clear'),
    (rf'return [IU]\d+\[{PLACE}\] != 0(?: \? 1 : 0)?;', 'has'))]


def accessors(good, names):
    """The routines that only hand out, set or clear one named field of their object: (module, address) -> a name that says so."""
    found, count = {}, collections.Counter()
    for g in good:
        if len(g[5]) > 700 or names.has_name(g[1], int(g[2], 16)):
            continue
        body = g[5][g[5].find('\n{') + 2:]
        body = ' '.join(l.strip() for l in body.splitlines() if l.strip() and l.strip() != '}' and not l.strip().startswith('const Frame '))
        for shape, role in ACCESS:
            if m := shape.fullmatch(body):
                way = [w.split('::') for w in m[1][3:].split(' + ')]
                if len(way) > 1 and way[-1] in (['Vec4', 'x'], ['FloatColour', 'red']):
                    way.pop()
                if way[0][1].startswith(('at_', 'rows_')) or any(w[0] in ('globals', 'classes') for w in way):
                    break
                found[g[1], g[2]] = name = f'{way[0][0]}_{role}' + ''.join(w[1][:1].upper() + w[1][1:] for w in way)
                count[name] += 1
                break
    taken = names.all_names()
    return {(m, a): n if count[n] == 1 and n not in taken else f'{n}_{a}_{m}' for (m, a), n in found.items()}


def write_file(out, stem, items, access):
    """(In a worker) one file written: the digest of its text, and what was asked of the types for it."""
    names = work.names
    if names:
        names.trail, names.access = {}, access
    text = file_text(stem, items, names)
    asked = list(names.trail.items()) if names else []
    if names:
        names.trail = None
    put(out / f'{stem}.cpp', text)
    return hashlib.sha256(text.encode()).digest(), asked


def write(out, good, pool, kept):
    out.mkdir(parents=True, exist_ok=True)
    files = collections.defaultdict(list)
    for g in good:
        files[g[0]].append(g)
    jobs, access = {}, accessors(good, work.names) if work.names else {}
    told = hashlib.sha256(repr(sorted(access.items())).encode()).hexdigest()
    for stem, items in sorted(files.items(), key=lambda f: -sum(len(g[5]) for g in f[1])):
        digest = hashlib.sha256('\0'.join(x for g in items for x in (g[1], g[2], g[3], g[5], g[6], *g[7])).encode() + told.encode()).digest()
        path, had = out / f'{stem}.cpp', kept.files.get((str(out), stem))
        if not (had and had[0] == digest and kept.same(had[2]) and path.exists()
                and hashlib.sha256(path.read_bytes()).digest() == had[1]):
            jobs[stem] = digest, pool.submit(write_file, out, stem, items, access)
    for stem, (digest, job) in jobs.items():
        kept.files[str(out), stem] = (digest, *job.result())
    names = sorted(files)
    put(out / 'links.cpp', '// Written by tools/vp2_decomp_clean.py.\nnamespace vp2s::decomp {\n'
        + ''.join(f'void linkClean_{n}();\n' for n in names) + 'void linkCleanRoutines(){'
        + ''.join(f'linkClean_{n}();' for n in names) + '}\n}\n')
    for old in out.glob('*.cpp'):
        if old.stem != 'links' and old.stem not in files:
            old.unlink()
    return len(jobs), len(files)


def put(path, text):
    if not path.exists() or path.read_text(encoding='utf-8') != text:
        path.write_text(text, encoding='utf-8', newline='\n')


DIRECT = re.compile(r'\bcall\.(?:guest|direct)\((0x[0-9a-f]+)\s*,')


class Work:
    """The drafts and what is known of them; attempt() cleans one, its callees' results given."""

    def __init__(self, a, waits=False):
        # The routines whose vector maths the port answers with the instructions' own results, and keeps nothing of
        # (its generic idioms: the site audit names them): there it is done here.
        listed = Path(__file__).with_name('vp2_clean_vectors.txt')
        plain = set(listed.read_text(encoding='utf-8').splitlines()) if listed.exists() else set()
        items = list(drafts(a.drafts))
        if a.images:
            code = vp2_vu0_programs.image(a.images / 'mod001.elf')
            items = [(*i[:6], microcalls(i[1], i[2], i[6], code), i[7]) for i in items]
        handing = {setter for setter, _, _ in handed_vectors(items, MATRIX_MAKERS)}
        self.ported = {int(i[2], 16) for i in items if 'call.native(' in i[6]}       # (of those listed too: one that stays a draft keeps them)
        self.items = items = [(*i[:6], wide(vectors(i[6]) if f'{i[2]} {i[1]}' in plain and (i[1], i[2]) not in handing else i[6]), i[7]) for i in items]
        self.callers, self.bridges, self.port, self.replaced, self.names = None, None, set(), set(), None
        global WIDE
        WIDE = wide_list() if a.images and WIDE_LIST.exists() and not a.all_wide else None
        self.marks = a.marks
        if a.images:
            port, replaced = self.port, self.replaced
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
            Callers.names = list(images)
            self.callers, self.residents = callers_of(items, list(images.values()), port, a.cache, waits), Residents(images)
            self.bridges = Bridges(items, self.callers, self.residents.images)
            self.bridges.sited |= self.ported
            Routine.never = self.callers.never
        # Those the proof (VP2S_DECOMP_PROVE) never got to their end, mostly device registers: they stay drafts.
        listed = Path(__file__).with_name('vp2_clean_unproven.txt')
        self.unproven = set(listed.read_text(encoding='utf-8').splitlines()) if listed.exists() else set()
        self.at = collections.defaultdict(dict)       # address -> module -> its draft
        self.besides, self.spans, self.outward = {}, {}, {}
        for i in items:
            self.at[int(i[2], 16)][i[1]] = i
        if a.images and not a.numbers:
            makers = collections.defaultdict(set)        # a class's method table -> the modules whose code names it
            for i in items:
                for x in set(re.findall(r'= 0x(1[4-9a-c][0-9a-f]{4});', i[6])):
                    makers[int(x, 16)].add(i[1])
            self.names = Names(dict(images['main']), {k: tuple(v) for k, v in self.at.items()}, makers)

    def resolve(self, module, target):
        """The draft that runs when `module`'s code goes to `target`."""
        there = self.at.get(target, {})
        if module in there:
            return there[module]
        images = self.residents.images if self.callers else {}
        mine = images.get(module, {})
        if target in mine:       # a copy: listed under another module
            for m, i in there.items():
                if m in images and all(images[m].get(target + 4 * k) == mine.get(target + 4 * k) for k in range(64)):
                    return i
            return None
        if len(there) == 1:
            return next(iter(there.values()))
        beside = [m for m in there if self.beside(module, m)]
        return there[beside[0]] if len(beside) == 1 else None

    def beside(self, module, other):
        """Whether `module` runs with `other` in memory, by its own calls: each that goes to where `other` is reaches the start
        of a routine there (three at least), and the two do not lie over each other."""
        if (module, other) not in self.besides:
            if not self.spans:
                for a, there in self.at.items():
                    for m in there:
                        lo, hi = self.spans.get(m, (a, a))
                        self.spans[m] = min(lo, a), max(hi, a)
                for there in self.at.values():
                    for m, i in there.items():
                        self.outward.setdefault(m, set()).update(int(t, 16) for t in re.findall(r'call\.(?:guest|direct)\((0x[0-9a-f]+)', i[6]))
            (lo, hi), (low, high) = self.spans.get(module, (0, 0)), self.spans[other]
            into = [t for t in self.outward.get(module, ()) if low <= t <= high]
            self.besides[module, other] = (hi < low or high < lo) and len(into) >= 3 and all(other in self.at.get(t, ()) for t in into)
        return self.besides[module, other]

    def levels(self):
        """The drafts in an order that has callees first: lists of indices, each only calling into those before it. A call
        round a loop of routines is not counted: it stays a call out (attempt: no result for it yet)."""
        number = {(i[1], i[2]): n for n, i in enumerate(self.items)}
        calls = []
        for i in self.items:
            to, ends, done = set(), [i], set()
            while ends:              # and what the shared ends it runs on into call: they become its own code
                e = ends.pop()
                to |= {self.resolve(i[1], int(t, 16)) for t in set(DIRECT.findall(e[6]))}
                for t in set(re.findall(r'call\.runOn\(0x([0-9a-f]+)\)', e[6])) - done:
                    done.add(t)
                    c = self.resolve(i[1], int(t, 16))
                    if c and len(done) < 40:
                        ends.append(c)
            calls.append(sorted(number[c[1], c[2]] for c in to if c))
        index, low, group, stack, level = {}, {}, {}, [], {}
        for root in range(len(calls)):
            if root in index:
                continue
            index[root] = low[root] = len(index)
            stack.append(root)
            todo = [(root, iter(calls[root]))]
            while todo:
                n, rest = todo[-1]
                for c in rest:
                    if c not in index:
                        index[c] = low[c] = len(index)
                        stack.append(c)
                        todo.append((c, iter(calls[c])))
                        break
                    if c not in group:
                        low[n] = min(low[n], index[c])
                else:
                    todo.pop()
                    if todo:
                        low[todo[-1][0]] = min(low[todo[-1][0]], low[n])
                    if low[n] == index[n]:
                        members = stack[stack.index(n):]
                        del stack[-len(members):]
                        for m in members:
                            group[m] = n
                        level[n] = 1 + max((level[group[c]] for m in members for c in calls[m] if group[c] != n), default=-1)
        rows = collections.defaultdict(list)
        for n in range(len(calls)):
            rows[level[group[n]]].append(n)
            calls[n] = [c for c in calls[n] if group[c] != group[n]]
        return [rows[k] for k in sorted(rows)], calls

    @staticmethod
    def too_wide(w, module, address):
        """A result given as an i32 that is 64 bits wide by what the routine does."""
        if WIDE is None or w.result != 'v0' or (module, address, 'v0') in WIDE:
            return set()
        w.v.left_is_word = True
        return {('w', module, address, 'v0')} if any(w.v.is_quad(x) or not w.v.word(x) for x in w.ret.values()) else set()

    def tables(self, module, bodies):
        """The jump tables the routine reads, for the prover's memory."""
        got = []
        for body in bodies:
            for on, rest in re.findall(r'switch ?\((?!call\.resumedAt)(\w+)\) ?\{(.*)', body):
                cases = {int(c, 16) for c in re.findall(r'case (0x[0-9a-f]+):', rest)}
                words = (self.residents.images.get(module) if self.callers else None) or {}
                found = [f for pc in range(min(cases) - 0x400, max(cases), 4) if words.get(pc, 1) & 0xfc1fffff == 8
                         and words[pc] >> 21 & 31 != 31 and (f := jump_table(words, pc)) and set(f[1]) == cases]
                if on != 'target' or not found:
                    raise Unsupported('a jump table not found')
                a, targets = found[0]
                text = f'static const AddTable table_{module or "main"}_{a:x}{{0x{a:x},{{{",".join(hex(t) for t in targets)}}}}};\n'
                if text not in got:
                    got.append(text)
        return got

    def attempt(self, item, done):
        """The routine cleaned: (a Callee or why not, its text, its registration, the callees' declarations)."""
        f, module, address, macro, symbol, rest, body, guard2 = item
        name, callers, bridges = f'fn_{module}_{address}', self.callers, self.bridges
        known = {}

        def tail(target):
            i = self.resolve(module, target)
            return tidy_body(i[6]) if i else None

        def callee_at(target):
            if target in self.replaced:
                raise Unsupported('calls a routine the port replaces')
            i = self.resolve(module, target)
            got = done.get((i[1], i[2])) if i else None
            if isinstance(got, Callee):
                if got.late:
                    raise Unsupported('calls an adjuster that gives its caller on')
                text = f'{got.returns} {got.name}({", ".join(k or ("f32" if r[0] == "f" else "i32") for r, k in got.params)});\n'
            else:
                if not callers:
                    raise Unsupported('calls a draft')
                got, text = bridges.get(i[1] if i else module, target, i is not None)
            known[target] = text
            return got
        if callers:
            callee_at.vectors = lambda target: bridges.vectors(module, target)
        try:
            if int(address, 16) in VARIADIC:
                raise Unsupported('any number of arguments')
            if int(address, 16) in KEEPS_FRAME | RESTS | POLLED | ASKS_CALLER or symbol in KEEPS_FRAME_OF:
                raise Unsupported('a handler of the port looks at its frame')
            if f'{address} {symbol}' in self.unproven:
                raise Unsupported('not proven')
            Writer.known, Writer.marks = self.names, self.marks
            a = int(address, 16)            # (a register nobody gives it anything in, and that it only hands on)
            Routine.junk = ARGUMENTS - set().union(*callers.reads([(module, a)])) if callers and (module, a) in callers.need else frozenset()
            if 'call.native' in body:       # (a handler may look at an argument that the routine leaves alone: one before those it reads)
                Routine.junk = Routine.junk - set(INT_ARGS[:max((INT_ARGS.index(r) + 1 for r in INT_ARGS if r not in Routine.junk), default=0)])
            Writer.own, Writer.given, Writer.at = None, {}, (module, int(address, 16))
            if self.names:
                Writer.given = self.names.given(module, int(address, 16))
                Writer.own = self.names.methods.get(self.names.key(module, int(address, 16)))
            text, w = clean_one(body, name, callers.result(int(address, 16)) if callers else default_result, tail, callee_at, (lambda slot, back=None: bridges.method(slot, (module, back))) if callers else None,
                                lambda w: self.residents.check(module, int(address, 16), macro, rest, guard2, {*w.c.r.inlined, *w.c.called}) if callers else None)
            if self.names:
                text = vectors_handed(text, Writer.given)
            if callers:
                callers.check(int(address, 16), w)
            declared = [known[t] for t in w.c.called] + [bridges.text(f, bridges.kinds(given), to) for f, given, to in w.c.r.shapes.values()]
            declared += [f'static const AddTail tail_{module}_{address}_{t:x}{{{int(address, 16):#x},0x{t:x}}};\n' for t in sorted(w.c.r.inlined)]
            for t in sorted({*w.c.called, *w.c.r.inlined}):          # which overlay's, for the prover
                i = self.resolve(module, t)
                if i and i[1] != module and len(self.at[t]) > 1:
                    declared.append(f'static const AddHome home_{module}_{t:x}{{"{module}::",0x{t:x},"{i[4]}"}};\n')
            declared += [f'static const PortSite port_{module}_{address}_{pc:x}{{"{module}::",0x{pc:x},{to}{f", {NUMBER[GIVES[pc]]}" if pc in GIVES else ""}}};\n' for pc, to in sorted(w.c.r.ports.items())]
            declared += self.tables(module, [body, *(self.resolve(module, t)[6] for t in w.c.r.inlined)])
            late = re.search(rf'\b(?:{CALLER_SITE:#x}|{CALLER_SITE})\b', text)
            if late:
                text = text.replace(late[0], 'callerSite()')
            return callee(name, w, callers.wants[int(address, 16)] if callers else ())._replace(late=bool(late)), text, registration(address, macro, rest, guard2, w, name), declared, w.told() | {('w', *of) for of, x in w.v.held if w.v.is_quad(x) or not w.v.is_float(x) and not w.v.word(x)} | self.too_wide(w, module, int(address, 16))
        except Unsupported as e:
            return str(e), None, None, None, ()


def start_worker(a, waits=False):
    global work
    sys.setrecursionlimit(20000)
    work = Work(a, waits)


def vectors_handed(text, given):
    """An argument without a type that is only ever read and written as a whole, by sixteen bytes, points to a vector."""
    head, _, rest = text.partition('\n{')
    for i in range(8):
        n = f'a{i}'
        if (n if i < 4 else f't{i - 4}') in given or not re.search(rf'\b(?:i32|i64) {n}\b', head):
            continue
        whole = rf'\bQ128\[({n}|i32\({n}\))\]'
        if (many := len(re.findall(whole, rest))) and many == len(re.findall(rf'\b{n}\b', rest)):
            rest = re.sub(whole, r'Q128[\1 + Vec4::x]', rest)
    return head + _ + rest


ALLOCATORS = {0x100ab0, 0x2259f0, 0x2bff10}   # operator new, the field's and the scene's
LIMIT = 60          # seconds one routine may take: the slowest needs a few
busy = None         # (the routine being cleaned, since when)


def watch(thread):
    """A routine the converter never finishes ends the whole run, named, instead of holding it up for ever."""
    while True:
        time.sleep(2)
        now = busy
        if now and time.process_time() - now[1] > LIMIT:       # (its own processor time: on a busy PC a slow one is not a stuck one)
            print(f'STUCK for {LIMIT} s on {now[0]}', file=sys.stderr)
            traceback.print_stack(sys._current_frames()[thread], limit=-12, file=sys.stderr)
            sys.stderr.flush()
            os._exit(3)


def run_chunk(chunk):
    """(In a worker) some routines cleaned, each with the results it may know (not those of one it calls in a circle, though they
    may be there: which are would hang on the order of the work): for each its number, what attempt gives, what it asked of the types, its seconds."""
    global busy
    if not any(t.name == 'watch' for t in threading.enumerate()):
        threading.Thread(target=watch, args=(threading.get_ident(),), name='watch', daemon=True).start()
    out = []
    for n, done in chunk:
        start = time.process_time()
        busy = (f'{work.items[n][1]} {work.items[n][2]}', start)
        if work.names:
            work.names.trail = {}
        got = work.attempt(work.items[n], done)
        out.append((n, got, list(work.names.trail.items()) if work.names else [], time.process_time() - start))
        if work.names:
            work.names.trail = None
    busy = None
    return out


def ready():
    time.sleep(0.5)     # (long enough for every process of the pool to be started for one of these)


class Kept:
    """What earlier runs found, routine by routine. It holds where everything a routine's cleaning reads is the same: the tool,
    the drafts, the images, the port and the layouts (`base`: all or nothing), the results of the routines it calls, and the
    answers it got from the inferred types. So a pass of --infer cleans again only what the pass before it changed."""

    def __init__(self, path, a):
        self.path, self.routines, self.files, self.seconds = path, {}, {}, {}
        if not path:
            return
        h = hashlib.sha256(sys.version.encode())
        here = Path(__file__).parent
        for name in ('vp2_decomp_clean', 'vp2_clean_names', 'vp2_clean_locals', 'vp2_clean_sums', 'vp2_class_map'):
            h.update((here / f'{name}.py').read_bytes())
        for i in work.items:
            h.update('\0'.join(map(str, i[1:])).encode())
        for f in sorted(a.images.glob('*.elf')) if a.images else ():
            h.update(f.name.encode() + f.read_bytes())
        h.update(repr((sorted(work.port), sorted(work.replaced), sorted(PORT_CHANGES), sorted(GIVES.items()), sorted(READS_AT), a.numbers, a.marks)).encode())
        if not a.numbers:
            for f in ('bozo/decomp/layouts.txt', 'bozo/decomp/classes.txt', 'docs/DECOMP_CLASSES.md', 'tools/vp2_clean_parts.txt', 'tools/vp2_clean_hands_back.txt',
                      'tools/vp2_clean_constructors.txt', 'tools/vp2_clean_twins.txt', 'tools/vp2_clean_call_classes.txt'):
                h.update((here.parent / f).read_bytes())
        self.base = h.digest()
        if path.exists():
            with path.open('rb') as f:
                base, self.seconds = pickle.load(f)
                if base == self.base:
                    self.routines, self.files = pickle.load(f)

    def same(self, asked):
        return all(getattr(work.names, question)(*a) == got for (question, a), got in asked)

    @staticmethod
    def own(i):
        return f'{i[2]} {i[4]}' in work.unproven, WIDE and tuple(r for r in [*INT_ARGS, 'v0'] if (i[1] or 'main', int(i[2], 16), r) in WIDE), results_said()

    def get(self, n, needs):
        i = work.items[n]
        had = self.routines.get((i[1], i[2]))
        return had[2] if had and had[0] == needs and had[3] == self.own(i) and self.same(had[1]) else None

    def put(self, n, needs, got, asked, seconds):
        i = work.items[n]
        self.seconds[i[1], i[2]] = seconds
        if self.path:
            self.routines[i[1], i[2]] = needs, asked, got, self.own(i)

    def save(self):
        if self.path:
            new = self.path.with_suffix('.new')
            with new.open('wb') as f:
                pickle.dump((self.base, self.seconds), f, -1)
                pickle.dump((self.routines, self.files), f, -1)
            new.replace(self.path)


PART = 600_000      # bytes of drafts to a file: the compiler takes some seconds for one, and several are compiled at a time


def parts(items):
    """(module, address) -> the file a cleaned routine goes to: its draft's name, the large ones in parts (by the drafts, so that
    a routine stays where it is whatever becomes of the others)."""
    files, out = collections.defaultdict(list), {}
    for i in items:
        files[i[0].stem].append(i)
    for stem, there in files.items():
        whole = sum(len(i[6]) for i in there)
        at = 0
        for i in sorted(there, key=lambda i: (i[2], i[1])):
            out[i[1], i[2]] = f'{stem}_part{at // PART:02}' if whole > PART * 3 // 2 else stem
            at += len(i[6])
    return out


def convert(rows, calls, pool, kept, processes, take):
    """Every routine cleaned as soon as those it calls are, the slowest known ones first."""
    items, done, waits, callers = work.items, {}, {}, collections.defaultdict(list)
    fresh, todo, running, reused = [], [], {}, 0
    level = {n: k for k, row in enumerate(rows) for n in row}
    for n in level:
        waits[n] = len(set(calls[n]))
        for c in set(calls[n]):
            callers[c].append(n)
        if not waits[n]:
            fresh.append(n)

    def needs(n):
        return {(items[c][1], items[c][2]): done[items[c][1], items[c][2]] for c in calls[n]}

    def finish(n, got):
        done[items[n][1], items[n][2]] = got[0]
        take(n, got)
        for c in callers[n]:
            waits[c] -= 1
            if not waits[c]:
                fresh.append(c)

    while fresh or todo or running:
        while fresh:
            n = fresh.pop()
            if got := kept.get(n, needs(n)):
                reused += 1
                finish(n, got)
            else:
                heapq.heappush(todo, (-kept.seconds.get((items[n][1], items[n][2]), 0.02), n))
        while todo and len(running) < processes * 2:
            chunk, time_ = [], 0
            while todo and time_ < 0.6 and len(chunk) < 40:
                cost, n = heapq.heappop(todo)
                chunk.append(n)
                time_ -= cost
            running[pool.submit(run_chunk, [(n, needs(n)) for n in chunk])] = chunk
        if running:
            for job in concurrent.futures.wait(running, return_when=concurrent.futures.FIRST_COMPLETED).done:
                del running[job]
                for n, got, asked, seconds in job.result():
                    kept.put(n, needs(n), got, asked, seconds)
                    finish(n, got)
    return reused


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('drafts', nargs='+')
    p.add_argument('-o', '--out', type=Path)
    p.add_argument('--images', type=Path, help='the folder of main.elf and the modules (what callers read, method tables)')
    p.add_argument('--cache', type=Path, help='a file that keeps the callers\' side between runs (minutes)')
    p.add_argument('--callers-only', action='store_true', help='find the callers\' side, keep it in --cache and end: its memory is not held beside the rest')
    p.add_argument('--kept', type=Path, help='a file that keeps each routine\'s result between runs (seconds in place of minutes)')
    p.add_argument('--settled', action='store_true', help='with --infer: files are written only once there is nothing new')
    p.add_argument('--port', type=Path, default=Path(os.path.abspath(__file__)).parent.parent / 'bozo')
    p.add_argument('--show', action='append', default=[])
    p.add_argument('--numbers', action='store_true', help='no names: addresses and offsets, as the original has them')
    p.add_argument('--all-wide', action='store_true', help='as if tools/vp2_clean_wide.txt were not there: the text that tools/vp2_clean_wide.py reads')
    p.add_argument('--infer', action='store_true', help='write what the calls say of the arguments\' types (vp2_clean_types.txt); again until nothing changes')
    p.add_argument('--missing', type=int, default=0, help='the objects whose fields have no name, the busiest first, so many')
    p.add_argument('--marks', action='store_true', help='beside a number without a name, the type of its object')
    p.add_argument('--why', action='store_true')
    p.add_argument('--calls', action='store_true', help='with --why: the drafts that call too')
    p.add_argument('--sample', type=int, default=0)
    p.add_argument('-j', type=int, default=5, help='processes')
    a = p.parse_args()
    clock = time.monotonic()

    def lap(what):
        nonlocal clock
        now = time.monotonic()
        print(f'[time] {what} {now - clock:.0f} s', file=sys.stderr, flush=True)
        clock = now

    if a.callers_only:
        start_worker(a)
        lap('callers')
        return 0
    pool = concurrent.futures.ProcessPoolExecutor(a.j, initializer=start_worker, initargs=(a, True))
    for _ in range(a.j):
        pool.submit(ready)          # (they read the drafts while this one does)
    start_worker(a)
    items, callers = work.items, work.callers
    if a.why and callers:
        print('replaced by the port: ' + ' '.join(f'{x:x}' for x in sorted(work.replaced)))
        print(f'{callers.unread} drafts whose calls were not followed; slots read: '
              f'{sum(bool(v) for v in callers.slots.values())} of {len(callers.slots)}')
    rows, calls = work.levels()
    file_of = parts(items)
    kept = Kept(a.kept, a)
    lap('start')
    says = collections.Counter()
    why, good, examples = collections.Counter(), [], {}
    total = sum(i[3].startswith('ROUTINE') for i in items)

    def take(n, result):
        got, text, registered, known, told = result
        says.update(told)
        f, module, address, macro, symbol = items[n][:5]
        if text:
            good.append((file_of[module, address], module, address, symbol, f'fn_{module}_{address}', text, registered, known))
        elif macro.startswith('ROUTINE') or a.calls:
            why[got] += 1
            examples[got] = min(examples.get(got, '~'), f'{module} {address}')
        if address in a.show:
            print(f'// {module} {address}\n{items[n][6]}\n----\n{text or "// " + got}')
    reused = convert(rows, calls, pool, kept, a.j, take)
    lap(f'conversion ({reused} of {len(items)} routines kept)')
    order = {(items[n][1], items[n][2]): k for k, n in enumerate(n for row in rows for n in row)}
    good.sort(key=lambda g: (g[0], g[2], order[g[1], g[2]]))      # (whichever process was first)
    leaf = sum(work.at[int(g[2], 16)][g[1]][3].startswith('ROUTINE') for g in good)
    print(f'{len(good) - leaf} of {len(items) - total} drafts that call or loop with a stop are plain C++')
    print(f'{leaf} of {total} drafts that call nothing are plain C++')
    if a.why:
        for reason, n in why.most_common(60):
            print(f'{n:6} {reason}   ({examples[reason]})')
    settled = True
    if new := {x[1:] for x in says if x[0] == 'w'}:
        # (By plain calls alone, and only ever more of them: from an empty list it ends at the fewest.)
        print(f'{len(new)} arguments are wider than a word after all')
        with WIDE_LIST.open('a', encoding='utf-8', newline='\n') as f:
            f.writelines(sorted(f'{m} {at:x} {reg} given\n' for m, at, reg in new))
        settled = False
    for x in [x for x in says if x[0] == 'w']:
        del says[x]
    if a.infer:
        said = work.names.infer([x for x in says if x[0] != '?'])
        settled = 'nothing new' in said and settled
        print(said if settled else said.replace('nothing new', 'no new type'))
    if a.missing:
        objects = collections.defaultdict(collections.Counter)
        for (_, of, offset, n), times in ((x, k) for x, k in says.items() if x[0] == '?'):
            objects[of][offset] += n * times
        for of, fields in sorted(objects.items(), key=lambda o: -sum(o[1].values()))[:a.missing]:
            print(f'{sum(fields.values()):6} {of}   ' + ' '.join(f'{k:x}:{n}' for k, n in fields.most_common(9)))
    if a.out and (settled or not a.settled):
        lap('counts')
        print('%d of %d files written anew' % write(a.out, good, pool, kept), file=sys.stderr)
        lap('writing')
    kept.save()
    pool.shutdown()
    lap('keeping')
    if a.sample:
        import random
        random.seed(a.sample)
        for g in random.sample(sorted((g for g in good if len(g[5]) > 300)), 12):
            print(g[5])
    return 0


if __name__ == '__main__':
    sys.exit(main())
