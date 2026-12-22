"""A first draft of a resumable routine (bozo/decomp/routine.h, VP2S_RESUMABLE) from a generated function: the control
flow made explicit (its calls as call.guest / call.direct, its loop checkpoints, its returns, the resume switch over its
sites) and its other statements kept as the generated code writes them (BZ_D / bozo::load ...: valid inside a routine,
which names rdram, ctx and rt). The draft is what a port starts from: it runs and passes the trace check as is, then
its statements are rewritten as readable C++ over the views (decomp/*.h), one at a time, checked again each time.

    vp2_decomp_skeleton.py <generated dir> <module> <address> <symbol> [--guard 0x...]

Lines it does not know are kept and marked `SKELETON?` (a tail call, a jump through a register...).
"""
import argparse
import re
import struct
import sys
from pathlib import Path

# Every kind the recompiler names (FUN_, entry_ for a table-only function, linked_entry_, gap_entry_, event_state_ ...)
HEADER = re.compile(r'^// [A-Za-z_]\w* \[0x([0-9a-f]+), 0x([0-9a-f]+)\)')
CALL = re.compile(r'^(\s*)BZ_D\(31\) = 0x([0-9a-f]+)ull;(.*?)\s*if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), (0x[0-9a-f]+u|BZ_W\(\d+\))\)\) return; '
                  r'(bozo_call_indirect\(rdram, ctx, rt, (?:0x[0-9a-f]+u|BZ_W\(\d+\))\)|vp2_\w+\(rdram, ctx, rt\)); '
                  r'if \(BOZO_UNLIKELY\(ctx->pc != 0x([0-9a-f]+)u \|\| ctx->leaving\)\) return;(.*)$')
RETURN = re.compile(r'^(\s*)\{ const uint32_t target = BZ_W\(31\);(.*?)\s*ctx->pc = target; return; \}(.*)$')
CHECKPOINT = re.compile(r'if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), 0x([0-9a-f]+)u\)\) return;')
LABEL = re.compile(r'^L_([0-9a-f]+):;')
# jalr: the target register read before the delay slot.
CALL_REGISTER = re.compile(r'^(\s*)\{ const uint32_t target = (BZ_W\(\d+\)); BZ_D\(31\) = 0x([0-9a-f]+)ull;(.*?)\s*if \(bozo::checkpoint\(rdram, ctx, rt, (\d+), target\)\) return; '
                           r'bozo_call_indirect\(rdram, ctx, rt, target\); if \(BOZO_UNLIKELY\(ctx->pc != 0x([0-9a-f]+)u \|\| ctx->leaving\)\) return; \}(.*)$')


_bodies = {}


def _module_bodies(folder):
    """Every function of a generated module, by address: its lines and its end. Read once (a whole module's lift asked
    for each function by reading the module's files again)."""
    if folder not in _bodies:
        found = _bodies[folder] = {}
        for path in sorted(folder.glob('*.cpp')):
            lines = path.read_text(errors='replace').split('\n')
            for i, line in enumerate(lines):
                m = HEADER.match(line)
                if m and int(m[1], 16) not in found:
                    end = next(j for j in range(i, len(lines)) if lines[j] == '}')
                    found[int(m[1], 16)] = (lines[i:end + 1], int(m[2], 16))
    return _bodies[folder]


_ends = {}


def function_end(generated, module, address):
    """Where the module's function at the address ends; None when none starts there."""
    key = (str(generated), module)
    if key not in _ends:
        found = _ends[key] = {}
        for path in (generated / module).glob('*.cpp'):
            for m in re.finditer(HEADER.pattern, path.read_text(errors='replace'), re.M):
                found.setdefault(int(m[1], 16), int(m[2], 16))
    return _ends[key].get(address)


def ends_in_return(words):
    """Whether the routine's last instructions are `jr ra` and its delay slot (padding aside): it never runs on past its
    end, so it is right for a longer routine that starts with the same words too."""
    last = max((i for i, w in enumerate(words) if w == 0x03e00008), default=None)
    return last is not None and not any(words[last + 2:])


def body_lines(generated, module, address):
    body = _module_bodies(generated / module).get(address)
    if body is None:
        sys.exit(f'{module}: no function at 0x{address:x}')
    return list(body[0]), body[1]


def skeleton(lines, address, end, symbol, guard):
    # The body after the entry's resume switch: the generated code starts with `ctx->pc = entry ? ...`, then the
    # `if (BOZO_UNLIKELY(entry != 0)) {...}` block.
    i = next(k for k, l in enumerate(lines) if 'BOZO_UNLIKELY(entry != 0)' in l)
    depth = 0
    for k in range(i + 1, len(lines)):
        depth += lines[k].count('{') - lines[k].count('}')
        if depth == 0:
            break
    statements = lines[k + 1:-1]
    sites, out, unknown = [], [], 0
    for line in statements:
        if (m := CALL.match(line)):
            indent, site, delay, cycles, target, callee, site2, rest = m.groups()
            assert site == site2
            direct = callee.startswith('vp2_')
            t = target[:-1] if target.endswith('u') else target
            sites.append((int(site, 16), t if t.startswith('0x') else '0', direct))
            how = 'direct' if direct else 'guest'
            cyc = '' if cycles == '8' else f',{cycles}'
            out.append(f'{indent}{delay.strip()} if(call.{how}({t},0x{site}{cyc}))return;{rest}'.replace('  ', ' ')
                       if delay.strip() else f'{indent}if(call.{how}({t},0x{site}{cyc}))return;{rest}')
            continue
        if (m := CALL_REGISTER.match(line)):
            indent, register, site, delay, cycles, site2, rest = m.groups()
            assert site == site2
            sites.append((int(site, 16), '0', False))
            cyc = '' if cycles == '8' else f',{cycles}'
            out.append(f'{indent}{{const uint32_t target={register}; {delay.strip()} if(call.guest(target,0x{site}{cyc}))return;}}{rest}')
            continue
        if (m := RETURN.match(line)):
            indent, delay, rest = m.groups()
            if 'BZ_D(31)' in delay or 'BZ_W(31)' in delay:
                out.append(f'{indent}SKELETON? the return\'s delay slot writes ra: {line.strip()}')
                unknown += 1
            out.append(f'{indent}{{{delay.strip()} return;}}{rest}')
            continue
        if re.match(r'^\s*(bozo_call_indirect|vp2_\w+)\(rdram, ctx, rt, 0x([0-9a-f]+)u\);$', line) or \
                re.match(r'^\s*vp2_\w+\(rdram, ctx, rt\);$', line):
            # the fall-through past the function's last instruction (unreachable after its return)
            if out and out[-1].strip().endswith('return;}'):
                continue
        line2 = line
        for c in CHECKPOINT.finditer(line):
            if int(c[2], 16) < address or int(c[2], 16) >= end:
                continue
            sites.append((int(c[2], 16), '0', False))
        line2 = CHECKPOINT.sub(lambda c: f'if(call.checkpoint({c[1]},0x{c[2]})){{call.left=true;return;}}', line2)
        if re.search(r'bozo_(tail_call|jump|leave|syscall|break|eret|unimplemented)\(|bozo_call_indirect|ctx->pc =', line2):
            line2 = '    SKELETON? ' + line2.strip()
            unknown += 1
        out.append(line2)
    seen, unique = set(), []
    for s in sites:
        if s[0] not in seen and s[0] != address:
            seen.add(s[0])
            unique.append(s)
    used = {int(m[1], 16) for l in out if (m := LABEL.match(l.strip()))}
    name = re.sub(r'\W', '', symbol.split('::')[-1]).capitalize() or 'Routine'
    table = f'k{name}Sites'
    text = [f'namespace {{',
            f'constexpr vp2s::decomp::Site {table}[]={{']
    for pc, t, direct in sorted(unique):
        text.append(f'    {{0x{pc:x},{t}{",true" if direct else ""}}},')
    text += ['};', '}',
             f'VP2S_RESUMABLE(0x{address:x},"{symbol}",0x{guard:08x}u,{table})',
             '{',
             '    [[maybe_unused]] uint8_t *const rdram=call.ram;',
             '    R5900Context *const ctx=call.ctx;',
             '    [[maybe_unused]] Runtime *const rt=call.rt;',
             '    switch(call.resumedAt){',
             f'    case 0x{address:x}:break;']
    for pc, _, _ in sorted(unique):
        if pc in used:
            text.append(f'    case 0x{pc:x}:goto L_{pc:x};')
        else:
            text.append(f'    case 0x{pc:x}:std::abort();   // SKELETON? no label')
    text += ['    default:std::abort();', '    }']
    text += out
    text.append('}')
    return '\n'.join(text) + '\n', unknown


_images = {}


def _image(images, module):
    """A module image's code and data segments, read once: [(address, words)]."""
    key = (str(images), module)
    if key not in _images:
        raw = (images / f'{module}.elf').read_bytes()
        ph = struct.unpack_from('<I', raw, 0x1c)[0]
        parts = _images[key] = []
        for i in range(struct.unpack_from('<H', raw, 0x2c)[0]):
            t, off, va, _, fs, *_ = struct.unpack_from('<8I', raw, ph + i * 32)
            if t == 1:
                parts.append((va, struct.unpack_from(f'<{fs // 4}I', raw, off)))
    return _images[key]


def _modules(images):
    key = str(images)
    if key not in _images:
        _images[key] = sorted(p.stem for p in images.glob('*.elf'))
    return _images[key]


def image_word(images, module, address):
    for va, words in _image(images, module):
        if va <= address < va + 4 * len(words) and not (address - va) % 4:
            return words[(address - va) // 4]
    return None


def image_words(images, module, address, end):
    """The words of [address, end), None where the module has none."""
    for va, words in _image(images, module):
        if va <= address and end <= va + 4 * len(words) and not (address - va) % 4:
            return words[(address - va) // 4:(end - va) // 4]
    return tuple(image_word(images, module, a) for a in range(address, end, 4))


def guard_word(images, module, address):
    return image_word(images, module, address) or 0


def guard_place(images, module, address, end):
    """(offset, word): the routine's guard, the instruction word that tells its module resident (routine.h). At the
    entry when no other module image has that word there; else the first offset in the function where this module's
    word differs from every other module that has the same entry word (overlays can share a prologue)."""
    word = guard_word(images, module, address)
    others = [o for o in _modules(images) if o != module and image_word(images, o, address) == word]
    # A 0 word at the entry (a leading nop: mod028 498430) cannot be the guard: (0, 0) reads as "unguarded" (main's
    # routines), and mod028's routine ran in the camp's module there (pages79 wrote past the end of RAM).
    if not others and word:
        return 0, word
    if not word:
        others = [o for o in _modules(images) if o != module]
    # The guard checks that one word alone: it must differ from every other module image there, not only from those
    # with the same entry word (mod008 48ef80's word at +4 is mod010's too, whose entry differs: mod010's map 1 ran
    # mod008's routine).
    # Overlays with the routine byte for byte (mod037 and mod039 5153e0, battle effects): one lifted routine is right
    # for each of them, so the guard need only tell that group from every other module (list the routine once).
    body = image_words(images, module, address, end)
    rest = [w for o in _modules(images) if o != module and (w := image_words(images, o, address, end)) != body]
    for k in range(1, len(body)):
        if all(w[k] != body[k] for w in rest):
            return 4 * k, body[k]
    raise SystemExit(f'{module} 0x{address:x}: no word tells it from {others}')


def guard_pair(images, module, address, end):
    """((offset, word), (offset2, word2)) when no single word tells the module from every other (the enemy overlays):
    two words that together do (each other module differs at one of them at least); the second is VP2S_GUARD2.
    Byte-for-byte copies (guard_place's `same`) need not be told."""
    body = image_words(images, module, address, end)
    rest = {o: w for o in _modules(images) if o != module and (w := image_words(images, o, address, end)) != body}
    mine = dict(zip(range(address, end, 4), body))
    differs = {4 * k: {o for o, w in rest.items() if w[k] != body[k]} for k in range(len(body))}
    for first, told in sorted(differs.items(), key=lambda kv: -len(kv[1])):
        left = set(rest) - told
        second = next((o for o, t in differs.items() if o != first and left <= t), None)
        if second is not None:
            return (first, mine[address + first]), (second, mine[address + second])
    raise SystemExit(f'{module} 0x{address:x}: no two words tell it from the others')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('generated', type=Path)
    p.add_argument('module')
    p.add_argument('address')
    p.add_argument('symbol')
    p.add_argument('--guard', help='the guard word (default: read from images/<module>.elf; main: 0)')
    a = p.parse_args()
    address = int(a.address, 16)
    lines, end = body_lines(a.generated, a.module, address)
    if a.guard:
        guard = int(a.guard, 16)
    elif a.module == 'main':
        guard = 0
    else:
        guard = guard_word(a.generated.parent / 'images', a.module, address)
    text, unknown = skeleton(lines, address, end, a.symbol, guard)
    sys.stdout.write(text)
    if unknown:
        print(f'{unknown} lines marked SKELETON?', file=sys.stderr)


if __name__ == '__main__':
    main()
