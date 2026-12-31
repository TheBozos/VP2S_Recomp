"""Lifts a generated function into a readable draft of a decompiled routine (bozo/decomp/lifted.h): statement for
statement the same code, so the draft runs exactly as the original and passes the trace check as it comes out, but
written as a person would start it:

- registers by their MIPS names (v0, a0, s1 ...: references into the context), memory as the instructions are named
  (lw / lbu / sw ...), and the zero register as 0;
- constants folded where the registers are known (lui + addiu: `lw(0x36d880)`, not `lw(u32(at) - 0x2780u)`), known
  globals and callees named in comments (bozo/decomp/names.txt and the ported routines' own names);
- the three-call block lookup every game-data reader opens with as `lookUpBlock` (decomp/block_lookup.h);
- the control flow structured where its shape allows: if, if / else, loops (`for(;;)` with the original's
  checkpoint on its back edge); other jumps stay gotos to the original's labels;
- the routine's frame: the resume switch over every place the thread may run it on from (its call sites, its loop
  heads), its site table, its guard word.

    vp2_decomp_lift.py <generated dir> [--decomp <dir>] <module> <address> [symbol]
    vp2_decomp_lift.py <generated dir> [--decomp <dir>] --list <work list> [--skip-ported] -o <file>
    vp2_decomp_lift.py <generated dir> [--decomp <dir>] --list <work list> [--skip-ported] --check <file>   (the test)

Lift from the decomp build's tree (--decomp, VP2S_DECOMP_GENERATED): the shared tree calls a work-list routine
directly where the decomp build calls it through the table, and a draft must call it as the build it runs in does.

A line it cannot lift is kept as `LIFT_UNKNOWN(...)`, which does not compile: it says what to write by hand.
"""
import os
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from vp2_decomp_skeleton import guard_pair, body_lines, guard_place, image_word  # noqa: E402

REPO = Path(os.path.abspath(__file__)).parent.parent
NAMES = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
         's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
KEPT_OVER_CALLS = {'s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'sp', 'fp', 'gp'}
LOOKUP = (0x10d0f0, 0x1010a0, 0x1012b0)

CHECK = r'if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), 0x([0-9a-f]+)u\)\) return; '
CALL = re.compile(r'^\s*BZ_D\(31\) = 0x([0-9a-f]+)ull;(.*?)\s*if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), (0x[0-9a-f]+u|BZ_W\(\d+\))\)\) return; '
                  r'(bozo_call_indirect\(rdram, ctx, rt, (?:0x[0-9a-f]+u|BZ_W\(\d+\))\)|vp2_\w+\(rdram, ctx, rt\)); '
                  r'if \(BOZO_UNLIKELY\(ctx->pc != 0x([0-9a-f]+)u \|\| ctx->leaving\)\) return;(.*)$')
CALL_REGISTER = re.compile(r'^\s*\{ const uint32_t target = (BZ_W\(\d+\)); BZ_D\(31\) = 0x([0-9a-f]+)ull;(.*?)\s*if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), target\)\) return; '
                           r'bozo_call_indirect\(rdram, ctx, rt, target\); if \(BOZO_UNLIKELY\(ctx->pc != 0x([0-9a-f]+)u \|\| ctx->leaving\)\) return; \}(.*)$')
RETURN = re.compile(r'^\s*\{ const uint32_t target = BZ_W\(31\);(.*?)\s*ctx->pc = target; return; \}')
BRANCH = re.compile(r'^\s*\{ const bool c = ([^;]*); (.*?)\s*if \(c\) \{ (?:' + CHECK + r')?goto L_([0-9a-f]+); \} \}')
GOTO = re.compile(r'^\s*(.*?)\s*(?:' + CHECK + r')?goto L_([0-9a-f]+);\s*(?://.*)?$')
LABEL = re.compile(r'^L_([0-9a-f]+):;')
FALLTHROUGH = re.compile(r'^\s*(?:bozo_call_indirect\(rdram, ctx, rt, 0x[0-9a-f]+u\)|vp2_\w+\(rdram, ctx, rt\));\s*$')
JUMP_REGISTER = re.compile(r'^\s*\{ const uint32_t target = (BZ_W\(\d+\));(.*?)\s*if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), target\)\) return; '
                           r'if \(bozo_jump\(rdram, ctx, rt, target\)\) return; if \(target == entryRa\) \{ ctx->pc = target; return; \} '
                           r'bozo_call_indirect\(rdram, ctx, rt, target\); return; \}\s*$')
UNKNOWN = re.compile(r'bozo_(tail_call|jump|leave|syscall|break|eret|unimplemented)\(|bozo_call_indirect|ctx->pc =|\brecursed\b')


# Functions the recompiler cut at the cases of a jump table (it left the table unresolved): module, start -> the start of
# the last piece. Lifted as the one function they are; the pieces, reached from nowhere else, are not lifted alone.
# (The second part: cut at a jump into the middle of what follows, a loop's test for one.)
WHOLE = {('mod024', 0x498890): 0x49cde8, ('mod017', 0x49a030): 0x49b0f8, ('mod014', 0x4a72d0): 0x4a7778,
         ('mod028', 0x383910): 0x383c68, ('mod014', 0x49ba10): 0x49be78, ('mod030', 0x51a120): 0x51a478,
         ('mod003', 0x3e0c10): 0x3e0c58, ('mod003', 0x3e54e0): 0x3e5500, ('mod003', 0x46aee0): 0x46af80, ('mod003', 0x442ec0): 0x442f00,
         ('mod002', 0x36ab10): 0x36ac00, ('mod002', 0x36b650): 0x36b680, ('mod002', 0x368b60): 0x368b70,
         ('mod010', 0x494cb0): 0x494cc0, ('mod022', 0x496c40): 0x496d10, ('mod028', 0x3d5650): 0x3d5670,
         ('mod035', 0x515460): 0x515550, ('mod038', 0x519ef0): 0x519fe0}


def in_whole(module, address):
    return any(m == module and start < address <= last for (m, start), last in WHOLE.items())


def whole_lines(tree, module, address):
    """The lines of a cut function put together again: a run on into a piece is a jump to its label."""
    last = WHOLE[module, address]
    starts = sorted({int(x, 16) for f in (tree / module).glob('*.cpp')
                     for x in re.findall(r'^static void body_0x([0-9a-f]+)\(', f.read_text(encoding='utf-8'), re.M)})
    starts = [x for x in starts if address <= x <= last]
    out, labels = [], set()
    for start in starts:
        lines, end = body_lines(tree, module, start)
        if start != address:
            k, depth = next(k for k, l in enumerate(lines) if 'BOZO_UNLIKELY(entry != 0)' in l), 0
            while True:
                k += 1
                depth += lines[k].count('{') - lines[k].count('}')
                if depth == 0:
                    break
            lines = [f'L_{start:x}:;', *lines[k + 1:]]
        out += lines[:-1] if lines[-1].startswith('}') else lines

    inside = {m[1] for l in out if (m := re.match(r'^L_([0-9a-f]+):;', l))}

    def jump(m):
        to = m[1] or m[2]
        return f'goto L_{to};' if to in inside or int(to, 16) in starts and m[1] else m[0]
    made = []
    for line in out:
        line = re.sub(r'\b(?:bozo_call_indirect\(rdram, ctx, rt, 0x([0-9a-f]+)u\)|vp2_\w+?_0x([0-9a-f]+)\(rdram, ctx, rt\));(?: return;)?(?=\s*(?:\}|$))',
                      jump, line)
        label = re.match(r'^L_([0-9a-f]+):;', line)
        if label:
            if label[1] in labels:
                continue
            labels.add(label[1])
        # (a piece cut behind a call ends with the next one's label and the run on to it: nothing to jump over)
        if made and (own := re.match(r'^L_([0-9a-f]+):;', made[-1])) and line.strip() == f'goto L_{own[1]};':
            continue
        made.append(line)
    return [*made, '}'], end


# --- nodes -------------------------------------------------------------------------------------------------------

class Node:
    kind = ''


class Stmt(Node):
    kind = 'stmt'

    def __init__(self, text, note=''):
        self.text, self.note = text, note


class Label(Node):
    kind = 'label'

    def __init__(self, pc):
        self.pc = pc


class Branch(Node):
    kind = 'branch'

    def __init__(self, cond, delay, target, check):
        self.cond, self.delay, self.target, self.check = cond, delay, target, check   # check: (cycles, pc) or None


class Goto(Node):
    kind = 'goto'

    def __init__(self, delay, target, check):
        self.delay, self.target, self.check = delay, target, check


class CallNode(Node):
    kind = 'call'

    def __init__(self, delay, target, site, direct, cycles, register=None):
        self.delay, self.target, self.site, self.direct, self.cycles, self.register = \
            delay, target, site, direct, cycles, register


class Return(Node):
    kind = 'return'

    def __init__(self, delay):
        self.delay = delay


class Lookup(Node):
    kind = 'lookup'

    def __init__(self, block, sites):
        self.block, self.sites = block, sites


class If(Node):
    kind = 'if'

    def __init__(self, cond, then, other=None, wrap=None):
        self.cond, self.then, self.other, self.wrap = cond, then, other or [], wrap   # wrap: (cond, delay) kept as `c`


class Loop(Node):
    kind = 'loop'

    def __init__(self, label, body, tail):
        self.label, self.body, self.tail = label, body, tail   # tail: the back edge (a Branch or a Goto)


class Switch(Node):
    kind = 'switch'

    def __init__(self, text, targets, check=None):
        self.text, self.targets, self.check = text, targets, check   # check: a table jump's checkpoint (its sites)


def jump_table(lines, at, read_word, address, end):
    """The targets of the jump through a register at lines[at] (`jr` over a table the recompiler left unresolved):
    lw r,(r) after addu r,r,base after sll r,r,2, under an sltiu bound; base from its lui + addiu. None unless every
    piece is there and every target is inside the function."""
    reg = re.match(r'^\s*\{ const uint32_t target = BZ_W\((\d+)\);', lines[at])[1]
    k = at - 1
    want = [rf'^\s*BZ_D\({reg}\) = bozo::sx32\(bozo::load<uint32_t>\(rdram, ctx, rt, BZ_W\({reg}\)\)\);\s*$',
            rf'^\s*BZ_D\({reg}\) = bozo::sx32\(BZ_W\((\d+)\) \+ BZ_W\((\d+)\)\);\s*$',
            rf'^\s*(?:BZ_D\({reg}\) = bozo::sx32\(BZ_W\({reg}\) << 2\);\s*$|\{{ const bool c = [^;]+; BZ_D\({reg}\) = bozo::sx32\(BZ_W\(\d+\) << 2\); if \(c\) )']
    got = []
    for w in want:
        # (the base's addiu may stand between the add and the shift)
        if len(got) == 2 and k > 0 and re.match(r'^\s*BZ_D\((\d+)\) = bozo::sx32\(BZ_W\(\1\) \+ 0x[0-9a-f]+u\);\s*$', lines[k]):
            k -= 1
        m = re.match(w, lines[k]) if k >= 0 else None
        if not m:
            return None
        got.append(m)
        k -= 1
    a, b = got[1][1], got[1][2]
    base_reg = b if a == reg else a if b == reg else None
    if base_reg is None:
        return None
    count = None
    for j in range(k, max(k - 6, -1), -1):
        if (m := re.match(r'^\s*(?:\{ const bool c = [^;]+; )?BZ_D\(\d+\) = BZ_D\(\d+\) < 0x([0-9a-f]+)ull \? 1u : 0u;(?:\s*$| if \(c\) )', lines[j])):
            count = int(m[1], 16)
            break
    if not count or count > 512:
        return None
    low = high = None
    for j in range(at - 3, -1, -1):
        line = lines[j]
        if not re.search(rf'BZ_D\({base_reg}\) =', line):
            continue
        if low is None and (m := re.match(rf'^\s*BZ_D\({base_reg}\) = bozo::sx32\(BZ_W\({base_reg}\) \+ 0x([0-9a-f]+)u\);\s*$', line)):
            low = int(m[1], 16)
            continue
        if low is not None and (m := re.match(rf'^\s*BZ_D\({base_reg}\) = 0x([0-9a-f]+)ull;\s*$', line)):
            high = int(m[1], 16)
        break
    if low is None or high is None:
        return None
    base = (high + low) & 0xffffffff
    targets = [read_word(base + 4 * i) for i in range(count)]
    if any(t is None or not address <= t < end for t in targets):
        return None
    return base, targets


# --- expressions -------------------------------------------------------------------------------------------------

def closing(s, i):
    """The index of the parenthesis closing the one at s[i]."""
    depth = 0
    for j in range(i, len(s)):
        if s[j] == '(':
            depth += 1
        elif s[j] == ')':
            depth -= 1
            if depth == 0:
                return j
    raise ValueError(f'unbalanced: {s}')


def split_args(a):
    out, depth, start = [], 0, 0
    for i, ch in enumerate(a):
        if ch in '(<[':
            depth += 1
        elif ch in ')>]':
            depth -= 1
        elif ch == ',' and depth == 0:
            out.append(a[start:i].strip())
            start = i + 1
    out.append(a[start:].strip())
    return out


def rewrite(s, name, fn):
    """Replaces each `name(args)` (innermost last-first) by fn(args), args unsplit."""
    pos = len(s)
    while True:
        i = s.rfind(name + '(', 0, pos)
        if i < 0:
            return s
        if i > 0 and (s[i - 1].isalnum() or s[i - 1] in '_:'):
            pos = i
            continue
        j = closing(s, i + len(name))
        replaced = fn(s[i + len(name) + 1:j])
        if replaced is None:
            pos = i
            continue
        s = s[:i] + replaced + s[j + 1:]
        pos = i   # the inner ones (starting later) are done; the outer ones start before i


def unparen(a):
    a = a.strip()
    while a.startswith('(') and closing(a, 0) == len(a) - 1:
        a = a[1:-1].strip()
    return a


LOADS = {'uint8_t': 'lbu', 'uint16_t': 'lhu', 'uint32_t': 'lwu', 'uint64_t': 'ld'}
STORES = {'uint8_t': 'sb', 'uint16_t': 'sh', 'uint32_t': 'sw', 'uint64_t': 'sd'}


def tr(s):
    """A generated statement in the lifted names."""
    s = re.sub(r'\s*//.*$', '', s).strip()
    for t, op in LOADS.items():
        s = rewrite(s, f'bozo::load<{t}>', lambda a, op=op: f'{op}({unparen(split_args(a)[3])})')
    s = rewrite(s, 'bozo::sx32', lambda a: f'lw({unparen(a)[4:-1]})' if re.fullmatch(r'lwu\(.*\)', unparen(a))
                and closing(unparen(a), 3) == len(unparen(a)) - 1 else f'sx32({a})')
    s = rewrite(s, 'static_cast<uint64_t>', lambda a: (
        f'lh({unparen(a)[len("static_cast<int16_t>(lhu("):-2]})' if re.fullmatch(r'static_cast<int16_t>\(lhu\(.*\)\)', unparen(a)) else
        f'lb({unparen(a)[len("static_cast<int8_t>(lbu("):-2]})' if re.fullmatch(r'static_cast<int8_t>\(lbu\(.*\)\)', unparen(a)) else
        None))
    for t, op in STORES.items():
        def store(a, t=t, op=op):
            args = split_args(a)
            v = args[4]
            m = re.fullmatch(rf'static_cast<{t}>\((.*)\)', v)
            if m and closing(v, len(f'static_cast<{t}>')) == len(v) - 1:
                v = m[1]
            return f'{op}({unparen(args[3])}, {v})'
        s = rewrite(s, f'bozo::store<{t}>', store)
    def quad(a, op, generic):
        args = split_args(a)
        m = re.fullmatch(r'&BZ_Q\((\d+)\)', args[4])
        if m:
            return f'call.{op}({unparen(args[3])}, {m[1]})'
        return f'call.{generic}({unparen(args[3])}, {args[4]})'   # a VU0 register (lqc2 / sqc2)
    s = rewrite(s, 'bozo::store128', lambda a: quad(a, 'save128', 'storeQuad'))
    s = rewrite(s, 'bozo::load128', lambda a: quad(a, 'load128', 'loadQuad'))
    s = re.sub(r'bozo_native_instruction\(rdram, ctx, rt, (0x[0-9a-f]+)u\)', r'call.native(\1)', s)
    s = re.sub(r'\(ctx->pc = (0x[0-9a-f]+)u?, bozo_cop0_read\(ctx, rt, (\d+)\)\)', r'cop0Read(call, \1, \2)', s)
    s = re.sub(r'\{ ctx->pc = (0x[0-9a-f]+)u?; bozo_unimplemented\(rdram, ctx, rt, (0x[0-9a-f]+)u?\); \}', r'{ untranslated(call, \1, \2); }', s)
    s = re.sub(r'BZ_D\(0\)', '0', s)
    s = re.sub(r'BZ_W\(0\)', '0u', s)
    s = re.sub(r'BZ_SD\(0\)', '0ll', s)
    s = re.sub(r'BZ_SW\(0\)', '0', s)
    s = re.sub(r'BZ_D\((\d+)\)', lambda m: NAMES[int(m[1])], s)
    s = re.sub(r'BZ_W\((\d+)\)', lambda m: f'u32({NAMES[int(m[1])]})', s)
    s = re.sub(r'BZ_SD\((\d+)\)', lambda m: f's64({NAMES[int(m[1])]})', s)
    s = re.sub(r'BZ_SW\((\d+)\)', lambda m: f's32({NAMES[int(m[1])]})', s)
    s = re.sub(r'BZ_F\((\d+)\)', r'fu[\1]', s)
    s = re.sub(r'BZ_Q\((\d+)\)', r'ctx->r[\1]', s)
    s = re.sub(r'BZ_VF\((\d+)\)', r'ctx->vu0_vf[\1]', s)
    return tidy(s)


def tidy(s):
    s = re.sub(r'\b([a-z][a-z0-9]*|fu\[\d+\]) \+ 0(?![x\w.])', r'\1', s)   # daddu rd, rs, zero
    s = re.sub(r'(?<![\w.])0 \+ ([a-z][a-z0-9]*)\b', r'\1', s)
    s = re.sub(r'(?<![\w.])0 \+ 0(?![x\w.])', '0', s)
    s = re.sub(r'(?<![\w.])0 \| (0x[0-9a-f]+)ull', r'\1ull', s)
    s = re.sub(r'\+ 0x([0-9a-f]{8})u\b', lambda m: f'- 0x{(1 << 32) - int(m[1], 16):x}u' if int(m[1], 16) >= 0x80000000 else m[0], s)
    s = re.sub(r'sx32\(0u \+ 0x([0-9a-f]+)u\)', lambda m: literal(sx32(int(m[1], 16))), s)
    s = re.sub(r'sx32\(0u - 0x([0-9a-f]+)u\)', lambda m: literal(sx32((-int(m[1], 16)) & 0xffffffff)), s)
    if not re.search(r'\bs(32|64)\(|static_cast<int', s):
        # a small literal needs no suffix where no signed value is compared (the other operand sets the type)
        s = re.sub(r'\b(0x[0-9a-f]+|\d+)(ull|ll|u)\b', lambda m: (str(int(m[1], 0)) if int(m[1], 0) < 10 else m[1])
                   if int(m[1], 0) < 0x80000000 else m[0], s)
    s = re.sub(r'(?<![\w.])0 \+ (0x[0-9a-f]+|\d+)(?![\w.])', r'\1', s)   # daddiu rd, zero, imm
    s = re.sub(r'(?<![\w.])0 & (0x[0-9a-f]+|\d+)(?![\w.])', '0', s)          # andi rd, zero, imm
    s = re.sub(r'\s+', ' ', s)
    return s.strip()


def sx32(v):
    v &= 0xffffffff
    return v | 0xffffffff00000000 if v & 0x80000000 else v


def literal(v):
    v &= (1 << 64) - 1
    if v < 0x10:
        return str(v)
    if v < 0x80000000:
        return f'0x{v:x}'
    if v >= (1 << 64) - 0x10000:
        return str(v - (1 << 64))
    return f'0x{v:x}ull'


EVAL_OK = re.compile(r'^[\s0-9a-fxA-FX()+\-|&^<>~USXR32_]*$')


def evaluate(expr, known):
    """The value of a constant expression over known registers, or None."""
    e = re.sub(r'\b(0x[0-9a-f]+|\d+)(ull|ll|u)\b', r'\1', expr)
    e = e.replace('u32(', 'U32(').replace('sx32(', 'SX32(')
    names = set(re.findall(r'\b[a-z][a-z0-9]*\b', e)) - {'x'}
    for n in names:
        if n not in known:
            return None
        e = re.sub(rf'\b{n}\b', str(known[n]), e)
    if '<' in e.replace('<<', '') or '>' in e.replace('>>', ''):
        return None
    if not EVAL_OK.match(e):
        return None
    try:
        v = eval(e, {'__builtins__': {}}, {'U32': lambda x: x & 0xffffffff, 'SX32': sx32})
    except Exception:
        return None
    return v & ((1 << 64) - 1) if isinstance(v, int) else None


# --- parsing -----------------------------------------------------------------------------------------------------

def parse(lines, address, end, read_word=None):
    i = next(k for k, l in enumerate(lines) if 'BOZO_UNLIKELY(entry != 0)' in l)
    depth = 0
    for k in range(i + 1, len(lines)):
        depth += lines[k].count('{') - lines[k].count('}')
        if depth == 0:
            break
    nodes, unknown = [], 0

    def check(m_cycles, m_pc):
        return (int(m_cycles), int(m_pc, 16)) if m_pc else None

    marks = {'start': 0, 'self': False, 'sites': []}

    def apply_marks(made):
        for n in made[marks['start']:]:
            if n.kind == 'call' and marks['self']:
                n.self_call = True
            if n.kind == 'return' and marks['sites']:
                n.self_sites = marks['sites']
        marks['self'], marks['sites'] = False, []

    for index in range(k + 1, len(lines) - 1):
        # Recursion: the generated body marks a call of itself and, on the way out, jumps on the thread when it was
        # entered so. The lifted routine keeps both (selfCalled, below).
        # A run on through the table (tools/vp2_decomp_generate.py writes a run on into an overridden routine so): back
        # to the run-on form, lifted as Call::runOn.
        lines[index] = re.sub(r'bozo_call_indirect\(rdram, ctx, rt, 0x([0-9a-f]+)u\);(?= return;)|'
                              r'^(\s*)bozo_call_indirect\(rdram, ctx, rt, 0x([0-9a-f]+)u\);\s*$',
                              lambda m: f'{m[2] or ""}vp2_runon_0x{m[1] or m[3]}(rdram, ctx, rt);', lines[index])
        # A tail call (a jump to another routine) runs on there and is over: the engine's tail call is the same call
        # through the table (its flag only tells the call record that it was no call).
        lines[index] = re.sub(r'\bbozo_tail_call\(rdram, ctx, rt, 0x([0-9a-f]+)u\);', r'vp2_runon_0x\1(rdram, ctx, rt);',
                              lines[index])
        # Keep what the marks say (applied to this line's nodes at the next line): a call of itself sets the mark, and a
        # return away from the self-call sites jumps on the thread (Call::jump), as the generated code does: the
        # engine resumes each frame above (a run on and a checkpoint each), which the lifted routine must match.
        apply_marks(nodes)
        marks['start'] = len(nodes)
        marks['self'] = ' recursed = true;' in lines[index]
        rec = re.search(r'if \(recursed && ((?:target != 0x[0-9a-f]+u && )+)bozo_jump', lines[index])
        marks['sites'] = [int(x, 16) for x in re.findall(r'target != (0x[0-9a-f]+)u', rec[1])] if rec else []
        line = lines[index] = re.sub(r' recursed = true;|if \(recursed && (?:target != 0x[0-9a-f]+u && )+'
                                     r'bozo_jump\(rdram, ctx, rt, target\)\) return; ', '', lines[index])
        if not line.strip() or re.match(r'^\s*if \(!bozo_native_instruction\(rdram, ctx, rt, 0x[0-9a-f]+u\)\) \{\s*\}\s*// [0-9a-f]+: nop', line) is None and re.match(r'^\s*//', line):
            continue
        if (m := LABEL.match(line.strip())):
            nodes.append(Label(int(m[1], 16)))
            continue
        if (m := CALL.match(line)):
            site, delay, cycles, target, callee, site2, rest = m.groups()
            assert site == site2
            t = target[:-1] if target.endswith('u') else target
            reg = None
            if not t.startswith('0x'):
                reg, t = t, '0'
            nodes.append(CallNode(tr(delay) if delay.strip() else '', int(t, 16) if t.startswith('0x') else 0,
                                  int(site, 16), callee.startswith('vp2_'), int(cycles), reg and tr(reg)))
            continue
        if (m := CALL_REGISTER.match(line)):
            register, site, delay, cycles, site2, rest = m.groups()
            nodes.append(CallNode(tr(delay) if delay.strip() else '', 0, int(site, 16), False, int(cycles),
                                  tr(register)))
            continue
        # A run on into (or a call of) an empty method, the recompiler's name for a function that only returns
        # (`jr ra`): the same as returning here.
        if (m := re.match(r'^(\s*.*?)\s*vp2_\w+?_empty_method_[0-9a-f]+_0x[0-9a-f]+\(rdram, ctx, rt\);(?: return;)?\s*$', line)):
            if m[1].strip():
                nodes.append(Stmt(tr(m[1])))
            nodes.append(Return(''))
            continue
        if (m := RETURN.match(line)):
            nodes.append(Return(tr(m[1]) if m[1].strip() else ''))
            continue
        if FALLTHROUGH.match(line):
            if nodes and (nodes[-1].kind in ('return', 'goto') or nodes[-1].kind == 'switch' and nodes[-1].check and 'switch(target)' in nodes[-1].text):
                continue   # past the function's last instruction: unreachable
        if (m := BRANCH.match(line)):
            cond, delay, cycles, ckpc, target = m.groups()
            nodes.append(Branch(tr(cond), tr(delay) if delay.strip() else '', int(target, 16), check(cycles, ckpc)))
            continue
        if read_word and (m := JUMP_REGISTER.match(line)):
            table = jump_table(lines, index, read_word, address, end)
            if table:
                base, targets = table
                delay = tr(m[2]) if m[2].strip() else ''
                cases = ' '.join(f'case 0x{t:x}:goto L_{t:x};' for t in sorted(set(targets)))
                text = (f'{{const uint32_t target={tr(m[1])}; {delay + " " if delay else ""}'
                        # As the original: the engine's jump hook after the checkpoint (outside an out-call it
                        # stops the thread and the dispatcher runs on at the case: the shop's 4a1180 table), else
                        # the case in place.
                        f'if(call.checkpoint({m[3]},target) || call.jump(target)){{call.left=true;return;}}   // the table at 0x{base:x}\n'
                        f'    switch(target){{{cases} default:std::abort();}}}}')
                nodes.append(Switch(text, sorted(set(targets)), (int(m[3]), 0)))
                continue
        # An indirect tail jump with no table (the C++ member-pointer thunk main 145870: jr t9 to the method it loaded).
        # As the original: the engine's jump hook first (outside an out-call it stops the thread, the dispatcher running
        # on from the target: events can come in between), a jump to the entry ra is a return, else the target runs on.
        if (m := JUMP_REGISTER.match(line)):
            delay = tr(m[2]) if m[2].strip() else ''
            nodes.append(Stmt(f'{{const uint32_t target={tr(m[1])}; {delay + " " if delay else ""}'
                              f'if(call.checkpoint({m[3]},target) || call.jump(target)){{call.left=true;return;}}\n'
                              f'    if(target==call.entryRa)return; call.runOn(target); return;}}'))
            continue
        if 'switch (target)' in line:
            targets = [int(t, 16) for t in re.findall(r'goto L_([0-9a-f]+);', line)]
            nodes.append(Switch(tr(line), targets))
            if 'default' in line and re.search(r'default:[^}]*(bozo_|ctx->pc)', line):
                nodes[-1].text = 'LIFT_UNKNOWN(' + nodes[-1].text + ')'
                unknown += 1
            continue
        if (m := GOTO.match(line)) and 'const bool c' not in line and 'switch' not in line:
            delay, cycles, ckpc, target = m.groups()
            nodes.append(Goto(tr(delay) if delay.strip() else '', int(target, 16), check(cycles, ckpc)))
            continue
        text = tr(line)
        if re.search(r'ctx->pc = 0x[0-9a-f]+u?; bozo_vu0_callms\(', line):
            # a VU0 microprogram run in place (its pc set for the VU0 code to read): kept as generated
            nodes.append(Stmt(text))
            continue
        if re.fullmatch(r'\s*if \(!call\.native\(0x[0-9a-f]+\)\) \{ untranslated\(call, 0x[0-9a-f]+, 0x[0-9a-f]+\); \}\s*', text):
            # an untranslated instruction (a VU0 macro op) the port runs at its native site: kept, its fallback as generated
            nodes.append(Stmt(text))
            continue
        if 'cop0Read(call, ' in text and not UNKNOWN.search(text) and 'bozo::checkpoint' not in line:
            nodes.append(Stmt(text))   # mfc0: the generated read through cop0Read
            continue
        # A system instruction (syscall, ei / di, mtc0) is a call into the engine, made in place as in the generated
        # code: a thread it stops leaves the host stack and runs on at the pc the engine gives, wherever that is.
        if re.fullmatch(r'\s*ctx->pc = 0x[0-9a-f]+; bozo_(?:syscall|set_interrupts|cop0_write)\([^;]*\);\s*', text):
            nodes.append(Stmt(text))
            continue
        # A division's `break` on zero, in its branch likely.
        if (m := re.fullmatch(r'\s*\{ const bool c = [^;]*; if \(c\) \{ ctx->pc = 0x[0-9a-f]+; bozo_break\([^;]*\); goto L_([0-9a-f]+); \} \}\s*', text)):
            nodes.append(Switch(text, [int(m[1], 16)]))
            continue
        # A branch likely that goes back: the original's checkpoint after its delay slot.
        if (m := re.fullmatch(r'(\s*\{ const bool c = [^;]*; if \(c\) \{ .*?)if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), 0x([0-9a-f]+)u?\)\) return; '
                              r'goto L_([0-9a-f]+); \} \}\s*', text)) and m[3] == m[4] and address <= int(m[3], 16) < end \
                and not UNKNOWN.search(m[1]):
            nodes.append(Switch(f'{m[1]}if(call.checkpoint({m[2]},0x{m[3]})){{call.left=true;return;}} goto L_{m[4]}; }} }}',
                                [int(m[4], 16)], (int(m[2]), int(m[3], 16))))
            continue
        if UNKNOWN.search(line) or 'bozo::checkpoint' in line:
            nodes.append(Stmt(f'LIFT_UNKNOWN({text})'))
            unknown += 1
            continue
        # A branch likely (beql ..: the delay slot runs only when taken) keeps its text, but its target is a jump as any
        # other: as plain text, the label looked unused and was left out (94 in mod001, none in the other modules).
        inside = [int(t, 16) for t in re.findall(r'goto L_([0-9a-f]+);', text)]
        nodes.append(Switch(text, inside) if inside else Stmt(text))
    apply_marks(nodes)
    return nodes, unknown


# --- constants and names -----------------------------------------------------------------------------------------

ASSIGN = re.compile(r'^([a-z][a-z0-9]*) = (.*);$')
ADDRESS_OPS = ('lb', 'lbu', 'lh', 'lhu', 'lw', 'lwu', 'ld', 'sb', 'sh', 'sw', 'sd')


def registers_in(expr):
    return set(re.findall(r'\b[a-z][a-z0-9]*\b', re.sub(r'0x[0-9a-f]+', '', expr))) & set(NAMES)


def fold_text(text, known, names, notes):
    """Folds the known registers into the statement's addresses (and a whole right-hand side); returns the text."""
    for op in ADDRESS_OPS:
        def fold(a, op=op):
            args = split_args(a)
            v = evaluate(args[0], known) if registers_in(args[0]) else None
            if v is None:
                return None
            v &= 0xffffffff
            if v in names:
                notes.append(names[v])
            return f'{op}(' + ', '.join([f'0x{v:x}'] + args[1:]) + ')'
        text = rewrite(text, op, fold)
    return text


def propagate(nodes, names):
    known = {}

    def statement(text):
        notes = []
        text2 = fold_text(text, known, names, notes)
        m = ASSIGN.match(text2)
        if m and m[1] in NAMES:
            v = evaluate(m[2], known)
            if v is not None:
                if registers_in(m[2]) or 'sx32' in m[2]:
                    text2 = f'{m[1]} = {literal(v)};'
                known[m[1]] = v
                if (v & 0xffffffff) in names and v >= 0x100000:
                    notes.append(names[v & 0xffffffff])
            else:
                known.pop(m[1], None)
        else:
            for n in re.findall(r'\b([a-z][a-z0-9]*) = ', text2):
                known.pop(n, None)
            # Writes not spelled as an assignment: a quadword load names its register by number (lq a0 reloaded the
            # op table builder 3e8fb0's addresses from its stack: folding the old a0 wrote the table at the wrong
            # places), and a native instruction site or the context may write any register.
            for n in re.findall(r'call\.load128\([^;]*?,\s*(\d+)\)', text2):
                known.pop(NAMES[int(n)], None)
            if 'call.native(' in text2 or 'ctx->' in text2:
                known.clear()
            if text2.startswith('if ('):
                for n in re.findall(r'\b([a-z][a-z0-9]*) =', text2):
                    known.pop(n, None)
        return text2, '; '.join(notes)

    # A label keeps what every way in agrees on: the fall-through and each forward jump (a label some later jump
    # reaches, a loop head, keeps nothing; neither does a jump table's target).
    later, position = set(), {}
    for i, n in enumerate(nodes):
        if n.kind == 'label':
            position[n.pc] = i
    for i, n in enumerate(nodes):
        targets = [n.target] if n.kind in ('branch', 'goto') else n.targets if n.kind == 'switch' else []
        for t in targets:
            if n.kind == 'switch' or position.get(t, -1) <= i:
                later.add(t)
    incoming = {}

    def arrive(target):
        if target in later:
            return
        state = incoming.get(target)
        incoming[target] = dict(known) if state is None else {r: v for r, v in state.items() if known.get(r) == v}

    reachable = True
    for n in nodes:
        if n.kind == 'label':
            ways = ([dict(known)] if reachable else []) + ([incoming[n.pc]] if n.pc in incoming else [])
            known.clear()
            if n.pc not in later and ways:
                known.update({r: v for r, v in ways[0].items() if all(w.get(r) == v for w in ways[1:])})
            reachable = True
        elif n.kind == 'stmt':
            n.text, n.note = statement(n.text)
        elif n.kind in ('branch', 'goto', 'return'):
            if n.kind == 'branch':
                n.cond = fold_text(n.cond, known, names, [])
            if n.delay:
                n.delay, _ = statement(n.delay)
            if n.kind != 'return':
                arrive(n.target)
            reachable = n.kind == 'branch'
        elif n.kind == 'call':
            if n.delay:
                n.delay, n.note = statement(n.delay)
            for r in list(known):
                if r not in KEPT_OVER_CALLS:
                    del known[r]
        elif n.kind == 'switch':
            known.clear()
            # A branch likely kept as text falls through when not taken; a table jump does not.
            if not n.text.lstrip().startswith('{ const bool c'):
                reachable = False


def collapse_lookups(nodes):
    out, i, lookups = [], 0, []
    while i < len(nodes):
        w = nodes[i:i + 7]
        if (len(w) == 7 and w[0].kind == 'call' and w[0].target == LOOKUP[0] and w[1].kind == 'label'
                and w[2].kind == 'call' and w[2].target == LOOKUP[1] and w[2].delay == 'a0 = v0;' and w[3].kind == 'label'
                and w[4].kind == 'stmt' and w[4].text == 'a0 = v0;' and w[5].kind == 'call'
                and w[5].target == LOOKUP[2] and (m := re.fullmatch(r'a1 = (0x[0-9a-f]+|\d+);', w[5].delay))
                and w[6].kind == 'label' and w[1].pc == w[0].site and w[3].pc == w[2].site and w[6].pc == w[5].site):
            if w[0].delay:
                out.append(Stmt(w[0].delay))
            n = Lookup(int(m[1], 0), (w[0].site, w[2].site, w[5].site))
            out.append(n)
            lookups.append(n)
            i += 7
            continue
        out.append(nodes[i])
        i += 1
    return out, lookups


# --- structure ---------------------------------------------------------------------------------------------------

def jumps(ns):
    """Every label the nodes jump to, with repeats."""
    for n in ns:
        if n.kind in ('branch', 'goto'):
            yield n.target
        elif n.kind == 'switch':
            yield from n.targets
        elif n.kind == 'if':
            yield from jumps(n.then)
            yield from jumps(n.other)
        elif n.kind == 'loop':
            yield from jumps(n.body)
            yield from jumps([n.tail])


def labels_in(ns):
    for n in ns:
        if n.kind == 'label':
            yield n.pc
        elif n.kind == 'if':
            yield from labels_in(n.then)
            yield from labels_in(n.other)
        elif n.kind == 'loop':
            yield n.label
            yield from labels_in(n.body)


def assigned(text):
    return set(re.findall(r'(?:^|; |\{ ?)([a-z][a-z0-9]*|fu\[\d+\]) =(?!=)', text))


def hoistable(cond, delay):
    if not delay:
        return True
    used = set(re.findall(r'\b[a-z][a-z0-9]*\b|fu\[\d+\]', cond))
    return not (assigned(delay) & used)


def negate(c):
    c = c.strip()
    depth = 0
    ops = []
    for i, ch in enumerate(c):
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        elif depth == 0:
            for op in ('==', '!=', '<=', '>=', '<', '>'):
                if c.startswith(op, i) and not c.startswith('<<', i) and not c.startswith('>>', i) \
                        and not (i > 0 and c[i - 1] in '<>!=') :
                    ops.append((i, op))
                    break
    if len(ops) == 1 and '&&' not in c and '||' not in c:
        i, op = ops[0]
        inv = {'==': '!=', '!=': '==', '<=': '>', '>=': '<', '<': '>=', '>': '<='}[op]
        return c[:i] + inv + c[i + len(op):]
    return f'!({c})'


def structure(nodes, resumes):
    changed = True
    while changed:
        changed = False
        nodes, changed = structure_once(nodes, resumes)
    return nodes


def structure_once(nodes, resumes):
    count = {}
    for t in jumps(nodes):
        count[t] = count.get(t, 0) + 1

    def referenced_inside(span):
        inner = {}
        for t in jumps(span):
            inner[t] = inner.get(t, 0) + 1
        return inner

    def free_of_outside(span):
        """No label of the span is jumped to from outside it."""
        inner = referenced_inside(span)
        return all(count.get(l, 0) == inner.get(l, 0) for l in labels_in(span))

    def resume_free(span):
        return not any(l in resumes for l in labels_in(span))

    # recurse into blocks first
    for n in nodes:
        if n.kind == 'if':
            n.then, c1 = structure_once(n.then, resumes)
            n.other, c2 = structure_once(n.other, resumes)
            if c1 or c2:
                return nodes, True
        elif n.kind == 'loop':
            n.body, c1 = structure_once(n.body, resumes)
            if c1:
                return nodes, True

    for i, n in enumerate(nodes):
        # a goto to the next label
        if n.kind == 'goto' and not n.check and i + 1 < len(nodes) and nodes[i + 1].kind == 'label' \
                and nodes[i + 1].pc == n.target:
            nodes[i:i + 1] = [Stmt(n.delay)] if n.delay else []
            return nodes, True
        # a label nobody jumps to (and no resume)
        if n.kind == 'label' and count.get(n.pc, 0) == 0 and n.pc not in resumes:
            del nodes[i]
            return nodes, True

    for i, n in enumerate(nodes):
        if n.kind != 'branch' or n.check:
            continue
        j = next((k for k in range(i + 1, len(nodes)) if nodes[k].kind == 'label' and nodes[k].pc == n.target), None)
        if j is None:
            continue
        # if / else: branch L1; A; goto L2; L1: B; L2:
        k = j - 1
        if k > i and nodes[k].kind == 'goto' and not nodes[k].check and count.get(n.target, 0) == 1:
            l2 = nodes[k].target
            m = next((q for q in range(j + 1, len(nodes)) if nodes[q].kind == 'label' and nodes[q].pc == l2), None)
            if m is not None and m > j + 1:
                a, b = nodes[i + 1:k], nodes[j + 1:m]
                hoist = hoistable(n.cond, n.delay)
                if free_of_outside(a) and free_of_outside(b) and (hoist or (resume_free(a) and resume_free(b))) \
                        and n.target not in resumes:
                    then = a + ([Stmt(nodes[k].delay)] if nodes[k].delay else [])
                    block = If(negate(n.cond), then, b) if hoist else If('!c', then, b, wrap=(n.cond, n.delay))
                    new = ([Stmt(n.delay)] if hoist and n.delay else []) + [block]
                    nodes[i:m] = new
                    return nodes, True
        # if: branch L; A; L:
        span = nodes[i + 1:j]
        if span and free_of_outside(span) and all(x.kind != 'label' or x.pc in resumes or count.get(x.pc, 0)
                                                  for x in span):
            hoist = hoistable(n.cond, n.delay)
            if not hoist and not resume_free(span):
                continue
            block = If(negate(n.cond), span) if hoist else If('!c', span, wrap=(n.cond, n.delay))
            nodes[i:j] = ([Stmt(n.delay)] if hoist and n.delay else []) + [block]
            return nodes, True

    # loops: L: body; branch/goto L (the back edge, with the original's checkpoint)
    for i, n in enumerate(nodes):
        if n.kind != 'label':
            continue
        back = None
        for j in range(len(nodes) - 1, i, -1):
            x = nodes[j]
            if x.kind in ('branch', 'goto') and x.target == n.pc:
                back = j
                break
        if back is None:
            continue
        body = nodes[i + 1:back]
        inner = referenced_inside(body + [nodes[back]])
        if count.get(n.pc, 0) != inner.get(n.pc, 0):
            continue   # entered from before the loop too
        if not free_of_outside(body):
            continue
        nodes[i:back + 1] = [Loop(n.pc, body, nodes[back])]
        return nodes, True
    return nodes, False


# --- output ------------------------------------------------------------------------------------------------------

def check_text(ck):
    return f'if(call.checkpoint({ck[0]},0x{ck[1]:x})){{call.left=true;return;}}'


def emit(nodes, names, out, depth=1, loop=None):
    pad = '    ' * depth
    for n in nodes:
        k = n.kind
        if k == 'stmt':
            out.append(f'{pad}{n.text}' + (f'   // {n.note}' if n.note else ''))
        elif k == 'label':
            out.append(f'{"    " * max(depth - 1, 0)}L_{n.pc:x}:;')
        elif k == 'branch':
            body = (check_text(n.check) + ' ' if n.check else '') + f'goto L_{n.target:x};'
            if hoistable(n.cond, n.delay):
                if n.delay:
                    out.append(f'{pad}{n.delay}')
                out.append(f'{pad}if({n.cond}){{{body}}}' if n.check else f'{pad}if({n.cond}) {body}')
            else:
                out.append(f'{pad}{{const bool c={n.cond}; {n.delay} if(c){{{body}}}}}')
        elif k == 'goto':
            if n.delay:
                out.append(f'{pad}{n.delay}')
            if n.check:
                out.append(f'{pad}{check_text(n.check)}')
            out.append(f'{pad}goto L_{n.target:x};')
        elif k == 'call':
            # The link register is written before the delay slot runs: a native site there checks it (24769c, 22f160).
            if n.delay and 'call.native(' in n.delay:
                out.append(f'{pad}ra = 0x{n.site:x};')
            if n.delay:
                out.append(f'{pad}{n.delay}' + (f'   // {n.note}' if getattr(n, 'note', '') else ''))
            cyc = '' if n.cycles == 8 else f',{n.cycles}'
            if n.register:
                out.append(f'{pad}if(call.guest({n.register},0x{n.site:x}{cyc}))return;')
            else:
                how = 'direct' if n.direct else 'guest'
                name = names.get(n.target)
                if getattr(n, 'self_call', False):
                    out.append(f'{pad}selfCalled=true;')
                out.append(f'{pad}if(call.{how}(0x{n.target:x},0x{n.site:x}{cyc}))return;' + (f'   // {name}' if name else ''))
        elif k == 'return':
            sites = getattr(n, 'self_sites', None)
            if sites:
                # the generated return of a routine that may have called itself: target read before the delay slot
                away = ''.join(f'target!=0x{x:x} && ' for x in sites)
                out.append(f'{pad}{{const uint32_t target=u32(ra);')
                if n.delay:
                    out.append(f'{pad}{n.delay}')
                out.append(f'{pad}if(selfCalled && {away}call.jump(target)){{call.left=true;return;}}}}')
            elif n.delay:
                out.append(f'{pad}{n.delay}')
            out.append(f'{pad}return;')
        elif k == 'lookup':
            out.append(f'{"    " * max(depth - 1, 0)}L_lookup_{n.sites[0]:x}:;')
            out.append(f'{pad}if(lookUpBlock(call,{n.block},kLookUp_{n.sites[0]:x},from))return;   // the block {n.block}')
            out.append(f'{pad}from=0;')
        elif k == 'switch':
            out.append(f'{pad}{n.text}')
        elif k == 'if':
            if not n.then and n.other and not n.wrap:
                n.cond, n.then, n.other = negate(n.cond), n.other, []
            if n.wrap:
                out.append(f'{pad}{{const bool c={n.wrap[0]}; {n.wrap[1]}')
                pad2 = pad + '    '
                d = depth + 1
            else:
                pad2, d = pad, depth
            out.append(f'{pad2}if({n.cond}){{')
            emit(n.then, names, out, d + 1)
            if n.other:
                out.append(f'{pad2}}}else{{')
                emit(n.other, names, out, d + 1)
            out.append(f'{pad2}}}')
            if n.wrap:
                out.append(f'{pad}}}')
        elif k == 'loop':
            out.append(f'{pad}for(;;){{')
            out.append(f'{pad}L_{n.label:x}:;')
            emit(n.body, names, out, depth + 1)
            t = n.tail
            p2 = pad + '    '
            if t.kind == 'goto':
                if t.delay:
                    out.append(f'{p2}{t.delay}')
                if t.check:
                    out.append(f'{p2}{check_text(t.check)}')
            elif hoistable(t.cond, t.delay):
                if t.delay:
                    out.append(f'{p2}{t.delay}')
                out.append(f'{p2}if({negate(t.cond)})break;')
                if t.check:
                    out.append(f'{p2}{check_text(t.check)}')
            else:
                out.append(f'{p2}{{const bool c={t.cond}; {t.delay} if(!c)break;}}')
                if t.check:
                    out.append(f'{p2}{check_text(t.check)}')
            out.append(f'{pad}}}')


def hand_written():
    """The routine sources written (or edited) by hand: not the lifted drafts."""
    return [p for p in (REPO / 'bozo/decomp').glob('*.cpp') if not p.name.startswith('lifted')]


def known_names():
    names = {}
    path = REPO / 'bozo/decomp/names.txt'
    if path.exists():
        for line in path.read_text(encoding='utf-8').splitlines():
            if line.strip() and not line.startswith('#'):
                a, n = line.split(None, 1)
                names[int(a, 16)] = n.strip()
    for src in hand_written():
        for m in re.finditer(r'VP2S_(?:RESUMABLE|RESUMABLE_GUARD_AT|ROUTINE)\((0x[0-9a-f]+),"([^"]+)"', src.read_text(encoding='utf-8')):
            names.setdefault(int(m[1], 16), m[2])
    return names


def lift(generated, module, address, symbol, guard, names, decomp=None, guard_at=0):
    # The decomp build's own tree when it has the module: there every routine's callee that is an override external
    # (the work lists) is called through the table, which the draft must do too (a direct call skips the override).
    tree = decomp if decomp and (decomp / module).is_dir() else generated
    lines, end = (whole_lines if (module, address) in WHOLE else body_lines)(tree, module, address)
    images = generated.parent / 'images'
    nodes, unknown = parse(lines, address, end, lambda a: image_word(images, module, a))
    for n in nodes:
        for field in ('delay', 'text'):
            if re.search(r'\brecursed\b', getattr(n, field, '') or ''):
                unknown += 1
    propagate(nodes, names)
    nodes, lookups = collapse_lookups(nodes)

    sites = []   # (pc, target, direct)

    def collect(ns):
        for n in ns:
            if n.kind == 'call':
                sites.append((n.site, n.target if not n.register else 0, n.direct))
            elif n.kind == 'lookup':
                sites.extend((s, t, False) for s, t in zip(n.sites, LOOKUP))
            elif n.kind in ('branch', 'goto') and n.check and address <= n.check[1] < end:
                sites.append((n.check[1], 0, False))
            elif n.kind == 'switch' and n.check:
                sites.extend((t, 0, False) for t in n.targets)   # a table jump may yield and resume at any target
    collect(nodes)
    seen, unique = set(), []
    for s in sites:
        if s[0] not in seen and s[0] != address:
            seen.add(s[0])
            unique.append(s)
    unique.sort()
    lookup_sites = {s: n for n in lookups for s in n.sites}
    resumes = {pc for pc, _, _ in unique if pc not in lookup_sites}
    self_calls = any(getattr(n, 'self_call', False) for n in nodes)
    nodes = structure(nodes, resumes)

    tag = f'{address:x}'
    text = []
    if unique or lookups:
        text.append('namespace {')
        if unique:
            text.append(f'constexpr vp2s::decomp::Site kSites_{tag}[]={{')
            for pc, t, direct in unique:
                text.append(f'    {{0x{pc:x},0x{t:x}{",true" if direct else ""}}},'.replace(',0x0}', ',0}').replace(',0x0,', ',0,'))
            text.append('};')
        for n in lookups:
            text.append(f'constexpr uint32_t kLookUp_{n.sites[0]:x}[3]={{{",".join(f"0x{s:x}" for s in n.sites)}}};')
        text.append('}')
    text.append(f'// {symbol} ({module} {tag}): lifted by tools/vp2_decomp_lift.py')
    if unique:
        if guard_at:
            text.append(f'VP2S_RESUMABLE_GUARD_AT(0x{tag},"{symbol}",0x{guard_at:x},0x{guard:08x}u,kSites_{tag})')
        else:
            text.append(f'VP2S_RESUMABLE(0x{tag},"{symbol}",0x{guard:08x}u,kSites_{tag})')
    else:
        if guard_at:
            text.append(f'VP2S_ROUTINE_GUARD_AT(0x{tag},"{symbol}",leaf,v0,0x{guard_at:x},0x{guard:08x}u)')
        else:
            text.append(f'VP2S_ROUTINE(0x{tag},"{symbol}",leaf,v0,0x{guard:08x}u)')
    text += ['{', '    VP2S_LIFTED_NAMES;']
    if self_calls:
        text.append('    bool selfCalled=false;   // the generated "recursed": this run called itself')
    if lookups:
        text.append('    uint32_t from=call.resumedAt;')
    if unique:
        text.append('    switch(call.resumedAt){')
        text.append(f'    case 0x{tag}:break;')
        for pc, _, _ in unique:
            if pc in lookup_sites:
                text.append(f'    case 0x{pc:x}:goto L_lookup_{lookup_sites[pc].sites[0]:x};')
            else:
                text.append(f'    case 0x{pc:x}:goto L_{pc:x};')
        text += ['    default:std::abort();', '    }']
    body = []
    emit(nodes, names, body)
    text += body
    text.append('}')
    return '\n'.join(text) + '\n', unknown


PIECE = 1 << 20      # characters: a compiler takes about 0.6 GB for one (3 GB for the whole field manager in one file)


def write_pieces(folder, stem, link, routines):
    """The routines of one work list in several files; the first one's link function calls the others'."""
    folder.mkdir(parents=True, exist_ok=True)
    files, size = [[]], 0
    for text in routines:
        if size > PIECE:
            files.append([])
            size = 0
        files[-1].append(text)
        size += len(text)
    names = [link] + [f'{link}_{n:02}' for n in range(1, len(files))]
    for n, (name, texts) in enumerate(zip(names, files)):
        others = names[1:] if n == 0 else []
        (folder / f'{stem}_{n:02}.cpp').write_text('\n'.join([
            '// Lifted by tools/vp2_decomp_lift.py: drafts, the generated code statement for statement.', '#include "decomp/lifted.h"', '',
            'using vp2s::decomp::lookUpBlock;', '', 'namespace vp2s::decomp {', *(f'void {x}();' for x in others),
            f'void {name}(){{' + ''.join(f'{x}();' for x in others) + '}', '}', '', *texts]), encoding='utf-8', newline='\n')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('generated', type=Path)
    p.add_argument('module', nargs='?')
    p.add_argument('address', nargs='?')
    p.add_argument('symbol', nargs='?')
    p.add_argument('--decomp', type=Path, help='the decomp build\'s regenerated modules (VP2S_DECOMP_GENERATED): '
                   'lifted from there when a module is in it')
    p.add_argument('--list', type=Path, help='a work list (module address per line): lift them all')
    p.add_argument('--skip-ported', action='store_true', help='with --list: leave out the routines already in bozo/decomp')
    p.add_argument('--overlays', action='store_true', help='with --list: overlay modules; a name or a port known by '
                   'its address alone is another module\'s routine')
    p.add_argument('--link', default='linkLiftedReaders', help='with --list: the file\'s link function (install.cpp '
                   'calls it so the static library keeps the file)')
    p.add_argument('-o', type=Path, help='write here (default: stdout)')
    p.add_argument('--pieces', type=Path, help='with --list and -o: the same routines also in files of about a megabyte there, to compile')
    p.add_argument('--check', type=Path, help='compare with this file instead (a test: the drafts are current)')
    a = p.parse_args()
    names = known_names()
    ported = set()
    for src in hand_written():
        ported |= {int(m, 16) for m in re.findall(r'VP2S_(?:RESUMABLE|RESUMABLE_GUARD_AT|ROUTINE)\((0x[0-9a-f]+),', src.read_text(encoding='utf-8'))}
    work = []
    if a.list:
        for line in a.list.read_text().splitlines():
            if line.strip() and not line.startswith('#') and '=' not in line:   # `= module`: a copy of that one
                module, addr = line.split()[:2]
                if in_whole(module, int(addr, 16)):
                    continue
                if a.overlays:
                    work.append((module, int(addr, 16), f'{module}::fn_{int(addr, 16):x}'))
                    continue
                if a.skip_ported and int(addr, 16) in ported:
                    continue
                if any(w[0] == module and w[1] == int(addr, 16) for w in work):
                    continue   # listed twice
                work.append((module, int(addr, 16), names.get(int(addr, 16), f'{module}::fn_{int(addr, 16):x}')))
    else:
        addr = int(a.address, 16)
        work.append((a.module, addr, a.symbol or names.get(addr, f'{a.module}::fn_{addr:x}')))
    parts = ['// Lifted by tools/vp2_decomp_lift.py: drafts, the generated code statement for statement.',
             '#include "decomp/lifted.h"', '', 'using vp2s::decomp::lookUpBlock;', '',
             'namespace vp2s::decomp {', f'void {a.link}(){{}}', '}', ''] if a.list else []
    routines, total = len(parts), 0
    # Overlays share addresses (the camp pages at 48ef00, 495500): routines at an address the list holds twice each go in
    # a namespace of their module, their macros' names being made of the address.
    counts = {}
    for _, addr, _ in work:
        counts[addr] = counts.get(addr, 0) + 1
    for module, addr, symbol in work:
        guard2 = None
        if module == 'main':
            guard_at, guard = 0, 0
        else:
            _, fn_end = body_lines(a.generated, module, addr)
            try:
                guard_at, guard = guard_place(a.generated.parent / 'images', module, addr, fn_end)
            except SystemExit:
                (guard_at, guard), guard2 = guard_pair(a.generated.parent / 'images', module, addr, fn_end)
        text, unknown = lift(a.generated, module, addr, symbol, guard, names, a.decomp, guard_at)
        if guard2 and not unknown:
            text += f'VP2S_GUARD2(0x{addr:x},0x{guard2[0]:x},0x{guard2[1]:08x}u)\n'
        total += unknown
        if unknown:
            print(f'{module} 0x{addr:x}: {unknown} lines to write by hand', file=sys.stderr)
            if a.list:
                parts.append(f'// {symbol} ({module} {addr:x}): {unknown} lines to write by hand, left out\n')
                continue
        if counts[addr] > 1:
            if symbol.split('::')[0] != module:
                text = text.replace(f'"{symbol}"', f'"{module}::fn_{addr:x}"')
            text = f'namespace lifted_{module} {{\n{text}}}  // namespace lifted_{module}\n'
        parts.append(text)
    out = '\n'.join(parts)
    # A run on into another generated function (a shared tail the recompiler split off, an `entry_` piece): run as
    # the generated code jumps to it, through the function table (the generated modules are not linked into every
    # program that holds the drafts).
    def through_the_table(text):
        return re.sub(r'\bvp2_\w+?_0x([0-9a-f]+)\(rdram, ctx, rt\)', r'call.runOn(0x\1)', text)
    out = through_the_table(out)
    if a.pieces:
        write_pieces(a.pieces, a.o.stem, a.link, [through_the_table(x) for x in parts[routines:]])
    if a.check:
        if a.check.read_text(encoding='utf-8') != out:
            sys.exit(f'{a.check} is not what the lifter writes now: lift again with -o {a.check}')
        print(f'{a.check}: current ({len(work)} routines)')
        return
    if a.o:
        a.o.write_text(out, encoding='utf-8', newline='\n')
    else:
        sys.stdout.write(out)
    print(f'{len(work)} lifted, {total} lines to write by hand', file=sys.stderr)


if __name__ == '__main__':
    main()
