"""The static half of the accessor scan (docs/DECOMP_PLAN.md, "Before a record moves"): every instruction in every
module image that reaches a constant address in a range, by a lui pair (lui then a load, store or addiu/ori on that
register, as the compiler emits them) or gp-relative; or, with --calls, every function that calls one of the given
functions (jal). Prints the functions they are in (their ranges from the generated code's `// FUN_` headers).

    vp2_decomp_static_refs.py <images dir> <generated dir> <lo> <hi> [--decomp <bozo/decomp>]
    vp2_decomp_static_refs.py <images dir> <generated dir> --calls <hex,hex,...> [--decomp <bozo/decomp>]
    vp2_decomp_static_refs.py <images dir> <generated dir> --via <global>:<offset>[:<offset>...] [--decomp ...]

--via follows a kept pointer: the word at the global, then at each offset from what was loaded (36d880:f4 is the
story block the battle system keeps at +f4); every load or store through the result is listed.

A record reached only through a pointer an accessor returns (the game data blocks: GameData::instance 10d0f0) has no
constant address: then the callers of the accessor are the list (--calls).

With --decomp, functions already decompiled (VP2S_RESUMABLE / VP2S_ROUTINE in bozo/decomp, by module guard) are
marked; the others are what must be decompiled before the range can move. A linear scan per function (no control
flow): a lui pair split across a branch is still found, a register reused between them could hide one (rare; the
recorded half, access_watch.cpp, is the check that sees the runs).
"""
import bisect
import re
import struct
import sys
from pathlib import Path

LOADS = {0x20: 'lb', 0x24: 'lbu', 0x21: 'lh', 0x25: 'lhu', 0x23: 'lw', 0x27: 'lwu', 0x37: 'ld', 0x1e: 'lq',
         0x31: 'lwc1', 0x36: 'lqc2', 0x22: 'lwl', 0x26: 'lwr', 0x1a: 'ldl', 0x1b: 'ldr'}
STORES = {0x28: 'sb', 0x29: 'sh', 0x2b: 'sw', 0x3f: 'sd', 0x1f: 'sq', 0x39: 'swc1', 0x3e: 'sqc2', 0x2a: 'swl',
          0x2e: 'swr', 0x2c: 'sdl', 0x2d: 'sdr'}


def segments(path):
    raw = path.read_bytes()
    ph = struct.unpack_from('<I', raw, 0x1c)[0]
    out = []
    for i in range(struct.unpack_from('<H', raw, 0x2c)[0]):
        t, off, va, _, fs, *_ = struct.unpack_from('<8I', raw, ph + i * 32)
        if t == 1 and fs:
            out.append((va, raw[off:off + fs]))
    return out


def gp_value(images):
    """The value main's start-up loads into gp (lui gp / addiu or ori gp)."""
    for va, data in segments(images / 'main.elf'):
        hi = None
        for i in range(0, min(len(data), 0x400), 4):
            w = struct.unpack_from('<I', data, i)[0]
            op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
            if op == 0x0f and rt == 28:
                hi = imm << 16
            elif hi is not None and rt == 28 and rs == 28 and op in (0x09, 0x0d):
                return (hi + (imm - 0x10000 if op == 0x09 and imm & 0x8000 else imm)) & 0xffffffff
    return None


def decompiled(decomp):
    done = set()
    if not decomp:
        return done
    for src in Path(decomp).glob('*.cpp'):
        text = src.read_text(encoding='utf-8')
        for m in re.finditer(r'VP2S_(?:RESUMABLE|ROUTINE)\((0x[0-9a-f]+),"[^"]*",(?:\w+,\w+,)?(0x[0-9a-f]+|0)u?', text):
            done.add((int(m[1], 16), 0, int(m[2], 16)))
        for m in re.finditer(r'VP2S_RESUMABLE_GUARD_AT\((0x[0-9a-f]+),"[^"]*",(0x[0-9a-f]+),(0x[0-9a-f]+)u?', text):
            done.add((int(m[1], 16), int(m[2], 16), int(m[3], 16)))   # the guard further in
    return done


def functions(generated, module):
    starts, ends = [], []
    for path in sorted((generated / module).glob('*.cpp')):
        for m in re.finditer(r'^// (?:FUN|linked_entry|entry)_[0-9a-f]+ \[0x([0-9a-f]+), 0x([0-9a-f]+)\)', path.read_text(errors='replace'), re.M):
            starts.append(int(m[1], 16))
            ends.append(int(m[2], 16))
    order = sorted(range(len(starts)), key=starts.__getitem__)
    return [starts[i] for i in order], [ends[i] for i in order]


def option(args, name):
    if name not in args:
        return None
    i = args.index(name)
    value = args[i + 1]
    del args[i:i + 2]
    return value


def main():
    args = sys.argv[1:]
    decomp = option(args, '--decomp')
    calls = option(args, '--calls')
    calls = {int(c, 16) for c in calls.split(',')} if calls else set()
    gp_arg = option(args, '--gp')   # gp when start-up's is not found (VP2: 1d0b70, the threads' gp)
    via = option(args, '--via')
    via = [int(v, 16) for v in via.split(':')] if via else None
    images, generated = Path(args[0]), Path(args[1])
    lo, hi = (int(args[2], 16), int(args[3], 16)) if not calls and not via else (1, 0)
    gp = int(gp_arg, 16) if gp_arg else gp_value(images)
    done = decompiled(decomp)
    if via:
        print('# through the pointer ' + ' -> '.join(f'{v:x}' for v in via))
    elif calls:
        print('# callers of ' + ', '.join(f'{c:x}' for c in sorted(calls)))
    else:
        print(f'# range 0x{lo:x}..0x{hi:x}, gp 0x{gp:x}' if gp else f'# range 0x{lo:x}..0x{hi:x}, gp unknown')
    total = left = 0
    for elf in sorted(images.glob('*.elf')):
        module = elf.stem
        entries, ends = functions(generated, module)
        if not entries:
            continue
        hits = {}
        for va, data in segments(elf):
            regs, tags = {}, {}
            current = None
            for i in range(0, len(data) - 3, 4):
                pc = va + i
                k = bisect.bisect_right(entries, pc) - 1
                fn = entries[k] if k >= 0 and pc < ends[k] else None
                if fn != current:
                    current, regs, tags = fn, {}, {}
                w = struct.unpack_from('<I', data, i)[0]
                op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xffff
                simm = imm - 0x10000 if imm & 0x8000 else imm
                address = None
                kind = None
                if op == 0x03 and calls and ((w & 0x3ffffff) << 2) in calls and fn is not None:
                    hits.setdefault(fn, []).append((pc, 'jal', (w & 0x3ffffff) << 2))
                if op == 0x0f:
                    regs[rt] = imm << 16
                    tags.pop(rt, None)
                    continue
                if via:
                    # depth d: the register holds the pointer after d steps of the path (0: none)
                    if op in LOADS or op in STORES:
                        depth = tags.get(rs, 0)
                        if depth == len(via) and fn is not None:
                            hits.setdefault(fn, []).append((pc, LOADS.get(op) or STORES.get(op), simm & 0xffffffff))
                        if op in LOADS:
                            base = gp if rs == 28 and gp is not None else regs.get(rs)
                            new = 0
                            if depth == 0 and base is not None and (base + simm) & 0xffffffff == via[0] and op in (0x23, 0x27, 0x37):
                                new = 1
                            elif 0 < depth < len(via) and simm == via[depth] and op in (0x23, 0x27, 0x37):
                                new = depth + 1
                            regs.pop(rt, None)
                            if new:
                                tags[rt] = new
                            else:
                                tags.pop(rt, None)
                    elif op in (0x09, 0x19) and tags.get(rs) == len(via):
                        tags[rt] = len(via)     # a pointer inside the record: still the record
                    elif op in (0x09, 0x19, 0x0d):
                        base = regs.get(rs)
                        if base is not None:
                            regs[rt] = (base + simm) & 0xffffffff if op != 0x0d else base | imm
                        else:
                            regs.pop(rt, None)
                        tags.pop(rt, None)
                    elif op == 0 and (w & 0x3f) in (0x21, 0x2d, 0x25):
                        d, a, b = (w >> 11) & 31, rs, rt
                        if (w & 0x3f) == 0x25 and b == 0 and tags.get(a):     # move
                            tags[d] = tags[a]
                        elif (w & 0x3f) in (0x21, 0x2d) and (tags.get(a) == len(via) or tags.get(b) == len(via)):
                            tags[d] = len(via)
                        else:
                            tags.pop(d, None)
                        regs.pop(d, None)
                    continue
                base = gp if rs == 28 and gp is not None else regs.get(rs)
                if op in LOADS or op in STORES:
                    if base is not None:
                        address, kind = (base + simm) & 0xffffffff, LOADS.get(op) or STORES.get(op)
                    if op in LOADS and rt in regs:
                        del regs[rt]
                elif op in (0x09, 0x19, 0x0d):   # addiu, daddiu, ori: a pointer made
                    if base is not None:
                        value = (base + simm) & 0xffffffff if op != 0x0d else base | imm
                        address, kind = value, 'addr'
                        regs[rt] = value
                    elif rt in regs:
                        del regs[rt]
                elif op == 0 and (w & 0x3f) in (0x21, 0x2d, 0x25):   # addu/daddu/or: drop the destination
                    regs.pop((w >> 11) & 31, None)
                if address is not None and lo <= address < hi and fn is not None:
                    hits.setdefault(fn, []).append((pc, kind, address))
        for fn, list_ in sorted(hits.items()):
            def word_at(a):
                for va, data in segments(elf):
                    if va <= a < va + len(data) - 3:
                        return struct.unpack_from('<I', data, a - va)[0]
                return None
            is_done = any(a == fn and (word_at(fn + at) == g or g == 0 and module == 'main') for a, at, g in done)
            total += 1
            left += not is_done
            places = ' '.join(f'{pc:x}:{kind}@{address:x}' for pc, kind, address in list_[:6])
            more = f' (+{len(list_) - 6})' if len(list_) > 6 else ''
            print(f'{"decompiled" if is_done else "GUEST":10} {module:7} {fn:06x}  {places}{more}')
    print(f'{total} functions, {left} still recompiled')


if __name__ == '__main__':
    main()
