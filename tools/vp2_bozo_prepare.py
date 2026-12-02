"""Prepare VP2S USA ELF metadata for BozoEngine without changing load bytes.

Inputs are the player's existing extracted ELFs and offline function/SDK maps.
Generated ELFs, identities and reports must stay in an ignored build directory.
"""
import argparse
import csv
import hashlib
import json
import re
import struct
from pathlib import Path

EH = struct.Struct('<16sHHIIIIIHHHHHH')
PH = struct.Struct('<8I')
SH = struct.Struct('<10I')
SY = struct.Struct('<IIIBBH')


def elf_parts(data):
    if len(data) < EH.size:
        raise ValueError('truncated ELF header')
    h = list(EH.unpack_from(data))
    if h[0][:7] != b'\x7fELF\x01\x01\x01' or h[2] != 8:
        raise ValueError('expected little-endian ELF32 MIPS image')
    if h[9] != PH.size or h[11] != SH.size:
        raise ValueError('unexpected ELF table entry size')
    segments = [PH.unpack_from(data, h[5] + i * PH.size) for i in range(h[10])]
    sections = [list(SH.unpack_from(data, h[6] + i * SH.size)) for i in range(h[12])]
    for s in segments:
        if s[0] == 1 and (s[1] + s[4] > len(data) or s[4] > s[5]):
            raise ValueError('invalid load segment')
    return h, segments, sections


def load_identity(data):
    _, segments, _ = elf_parts(data)
    return [(s[2], s[5], s[6], data[s[1]:s[1] + s[4]]) for s in segments if s[0] == 1]


def empty_stub_entries(data,rows):
    """Empty methods (jr ra plus its delay slot) on a 16-byte boundary after zero padding or another function's return that no listed function
    covers: the export omits them, and vtables built at run time reach them (the camp menu's Items page calls
    mod001 30c470). Original bytes, exposed to static compilation."""
    _,segments,_=elf_parts(data)
    spans=[(int(r['Start'],16),int(r['End'],16)) for r in rows if r.get('Start') and r.get('End')]
    covered=lambda pc:any(lo<=pc<hi for lo,hi in spans)
    entries=[]
    for kind,offset,vaddr,_,size,*_ in segments:
        if kind!=1:continue
        for at in range(16,size-8,16):
            word,=struct.unpack_from('<I',data,offset+at);before,=struct.unpack_from('<I',data,offset+at-4)
            ended,=struct.unpack_from('<I',data,offset+at-8)   # the previous function's jr ra + delay slot (30c230)
            if word==0x03e00008 and (before==0 or ended==0x03e00008) and not covered(vaddr+at):
                entries.append(dict(Name=f'empty_method_{vaddr+at:08x}',Start=hex(vaddr+at),End=hex(vaddr+at+8)))
    return entries

def slot_call_entries(data,rows,targets):
    """Calls the common images make to fixed addresses in an overlay slot (mod003 461138 calls 496110, the camp
    menu's Items overlay mod020, whose export omits that function): each overlay that has a clean function start
    there (16-byte aligned, after zero padding or another function's jr ra pair, no listed function covering it)
    takes the call. A target meant for another overlay of the same slot lands mid-code here and is not taken."""
    _,segments,_=elf_parts(data)
    spans=[(int(r['Start'],16),int(r['End'],16)) for r in rows if r.get('Start') and r.get('End')]
    entries=[]
    for target in sorted(targets):
        if target&15 or any(lo<=target<hi for lo,hi in spans):continue
        segment=next((s for s in segments if s[0]==1 and s[2]+16<=target<s[2]+s[4]),None)
        if segment is None:continue
        at=segment[1]+target-segment[2];word,before,ended=(struct.unpack_from('<I',data,at-k)[0] for k in (0,4,8))
        if word and (before==0 or ended==0x03e00008):entries.append(target)
    return entries

def overlay_entries(name,data):
    if not re.fullmatch(r'mod\d{3}',name):return []
    header,segments,sections=elf_parts(data)
    def span(lo,hi):
        s=next(s for s in segments if s[0]==1 and s[2]<=lo<hi<=s[2]+s[4]);at=s[1]+lo-s[2]
        return data[at:at+hi-lo]
    if name=='mod001':
        if hashlib.sha256(span(0x2075a0,0x2075e0)).hexdigest()!='b4f2072552d30100b174620bc445c64fa971d56c9776539660d3e632b2a939b2':
            raise ValueError('USA empty child publication epilogue mismatch')
        for lo,hi,expected in ((0x358200,0x358a10,'12379d6ed2c2638818509740c6a79294a47daab89c654152a5d9ca80ae864c79'),
                               (0x358a10,0x358a7c,'32428520c5199b05899bf79bd2e0966864f90648beeabb5bfa9548b5417e776e')):
            if hashlib.sha256(span(lo,hi)).hexdigest()!=expected:
                raise ValueError('USA mod001 static initializer signature mismatch')
        if hashlib.sha256(span(0x29e240,0x29e280)).hexdigest()!='1803abf64643018a89bfbd0e71271c70e86d09cdec797d8692b1fdd4602d48cf':
            raise ValueError('USA graphics resource entry signature mismatch')
        for lo,hi,expected in ((0x1e7fd0,0x1e8220,'ce0b9273fe9294c57b80a1fc698a25aadbcd67e3e2452ce48f630c87225673ba'),
                               (0x1fae30,0x1faeb0,'19049c76ab8ef6499d0b2b4d560a97b0b346d22665bcb5f628debd00ab5a8b51')):
            if hashlib.sha256(span(lo,hi)).hexdigest()!=expected:
                raise ValueError('USA camera vtable method signature mismatch')
        for lo,hi,expected in ((0x2ea350,0x2ea6f0,'db5089cb3d4094c6db42debc8a68945230f0780749f63fd079b4dc25aa72bb6b'),
                               (0x357960,0x357984,'e5b3abd3983d841925eebee0e8f5586772f330a742ba58cac73fe7216836565d')):
            if hashlib.sha256(span(lo,hi)).hexdigest()!=expected:
                raise ValueError('USA scalar UI transition jump-table signature mismatch')
    # Constructor sections are authoritative static entry metadata, independent
    # of whether the analysis export found every prologue. Never discover code
    # from runtime bytes or skip these application initializers.
    names_section=sections[header[13]]
    names=data[names_section[4]:names_section[4]+names_section[5]]
    targets=[]
    for section in sections:
        if names[section[0]:].split(b'\0')[0]!=b'.ctors':continue
        if section[5]%4 or section[4]+section[5]>len(data):raise ValueError('invalid constructor section')
        listed=[value[0] for value in struct.iter_unpack('<I',data[section[4]:section[4]+section[5]])]
        # Trailing zeros end the list (mod028's terminator, mod027's section padding).
        while listed and listed[-1]==0:listed.pop()
        targets += listed
    targets=sorted(set(targets));entries=[]
    for lo in targets:
        section=next((s for s in sections if s[2]&6==6 and s[3]<=lo<s[3]+s[5]),None)
        if lo&3 or section is None:raise ValueError(f'{name}: constructor target {lo:x} outside explicit code')
        hi=next((pc for pc in targets if pc>lo),section[3]+section[5]);hi=min(hi,section[3]+section[5])
        entries.append(dict(Name=f'module_initializer_{lo:08x}',Start=hex(lo),End=hex(hi)))
    if name=='mod001':
        entries.append(dict(Name='resource_upload_0029e240',Start='0x29e240',End='0x29e274'))
        # One scalar function, including all nine switch branches. The export
        # ended at its computed jump and omitted the intervening branch bodies.
        # Preserve original bytes; this only exposes them to static compilation.
        entries.append(dict(Name='ui_transition_002ea350',Start='0x2ea350',End='0x2ea6f0'))
        # Explicit methods referenced by the camera's original main-image
        # vtable (guarded by game_entries). Tiny setters/getters were omitted
        # by the analysis export; preserve their original CPU bodies.
        bounds=[0x1e7fd0,0x1e7fe0,0x1e8000,0x1e8010,0x1e8020,0x1e8030,
                0x1e8040,0x1e8060,0x1e8080,0x1e80a0,0x1e80c0,0x1e80e0,0x1e8100]
        bounds += [0x1e81a0,0x1e81c0,0x1e81e0,0x1e8200,0x1e8220]
        for lo,hi in zip(bounds,bounds[1:]):
            if lo==0x1e8100:continue # existing exported methods cover this span
            entries.append(dict(Name=f'camera_method_{lo:08x}',Start=hex(lo),End=hex(hi)))
        for lo in range(0x1fae30,0x1faeb0,16):
            entries.append(dict(Name=f'camera_accessor_{lo:08x}',Start=hex(lo),End=hex(lo+16)))
    if name=='mod001':entries.append(dict(Name='native_empty_child_draw',Start='0x2075a0',End='0x2075e0'))
    if name=='mod003':
        if hashlib.sha256(span(0x3d3620,0x3d3660)).hexdigest()!='fb483410366f6db0a0a09b4d1b6a178331a6e6be6ab08fb8083b3ecf01a2e150':
            raise ValueError('USA native fade publication epilogue mismatch')
        entries.append(dict(Name='native_flat_fade_draw',Start='0x3d3620',End='0x3d3660'))
        # Four this-adjustment thunks (j method; addiu a0,a0,-k) reached through
        # a vtable from mod001 246760; the analysis export omitted them.
        # Original bytes only; each is exposed as its own tiny entry.
        if hashlib.sha256(span(0x42a940,0x42a980)).hexdigest()!='717990ebc08151de598c6dca7f17f01b66abc95b54faddd0f534772b94a9cc23':
            raise ValueError('USA adjustment thunk run mismatch')
        for lo in range(0x42a940,0x42a980,16):
            entries.append(dict(Name=f'adjustment_thunk_{lo:08x}',Start=hex(lo),End=hex(lo+16)))
        # Omitted virtual leaf getter (packs record fields; jr ra), reached from 3cdd74.
        if hashlib.sha256(span(0x3cceb0,0x3cced8)).hexdigest()!='85c00c0b2f761810b3601ba167d0e2a6d19992d06dcf33344e69e443d07a1527':
            raise ValueError('USA omitted getter 3cceb0 mismatch')
        entries.append(dict(Name='virtual_getter_003cceb0',Start='0x3cceb0',End='0x3cced8'))
        # Omitted deleting destructor (slot 8 of main's vtable 15dd20), reached
        # from main 120480 when the town dialogue releases its object.
        if hashlib.sha256(span(0x386f60,0x387000)).hexdigest()!='d2fbfa9082025640baebbb8d01fb1416e16d4f88aac0750dd60d011c09654610':
            raise ValueError('USA omitted destructor 386f60 mismatch')
        entries.append(dict(Name='virtual_destructor_00386f60',Start='0x386f60',End='0x387000'))
        # Omitted leaf lookup (walks the 16-byte records at *(a0+600)+8 for key a1,
        # -1 ends; returns the record or 0), reached from mod010 4906cc's event code.
        if hashlib.sha256(span(0x3ed310,0x3ed380)).hexdigest()!='61d87acc1951ab91c033812a0c55336f8fa52e6d0b53446c0033453bf3220899':
            raise ValueError('USA omitted lookup 3ed310 mismatch')
        entries.append(dict(Name='record_lookup_003ed310',Start='0x3ed310',End='0x3ed380'))
        # One scalar state machine with a 7-way computed jump (table 48d9c0).
        # The export ended its first fragment at the jump and omitted case 0
        # (443780..443800); expose the whole original function.
        for lo,hi,expected in ((0x443720,0x443a70,'f204e15178f3050755ea3567727e1670bb46b84135bfcf1478cf11abed963793'),
                               (0x48d9c0,0x48d9dc,'0030f1ac35e2902beeb2346afcd2827f3f74302bbf783ca03d4a5034b923f716')):
            if hashlib.sha256(span(lo,hi)).hexdigest()!=expected:
                raise ValueError('USA event state machine 443720 signature mismatch')
        entries.append(dict(Name='event_state_00443720',Start='0x443720',End='0x443a70'))
    if name=='mod010':
        # Omitted virtual leaves 4949b0..494ab0, reached only through vtables
        # built at run time (no static reference): empty, +4a0 setter, return 0,
        # clear *t2, empty (4949f0: vtable +74, called by mod003 383de0 during
        # the Rufus event), clear +2bc bit 6, empty, three-float zero test, return 0.
        if hashlib.sha256(span(0x4949b0,0x494ab0)).hexdigest()!='d3376c1a470dcb5067358d7d4a3d6e781660be7b97e443b076de1b79637ee29c':
            raise ValueError('USA mod010 virtual leaves 4949b0 mismatch')
        for lo,hi in ((0x4949b0,0x4949c0),(0x4949c0,0x4949d0),(0x4949d0,0x4949e0),(0x4949e0,0x4949f0),(0x4949f0,0x494a00),
                      (0x494a00,0x494a20),(0x494a20,0x494a30),(0x494a30,0x494aa0),(0x494aa0,0x494ab0)):
            entries.append(dict(Name=f'virtual_leaf_{lo:08x}',Start=hex(lo),End=hex(hi)))
    if name=='mod028':
        # The screen lens's closing block 375c80 (called from its build 377180; native site 375d8c at its
        # commit), which the export omitted.
        if hashlib.sha256(span(0x375c80,0x375da4)).hexdigest()!='d44d48ea9de6ed6f4c005807578d6944ae6410bbd23522fb181495df1b2df188':
            raise ValueError('USA screen lens restore 375c80 mismatch')
        entries.append(dict(Name='lens_restore_00375c80',Start='0x375c80',End='0x375da4'))
    return entries


def static_call_targets(data,rows):
    _,segments,sections=elf_parts(data)
    spans=sorted((int(r['Start'],0),int(r['End'],0)) for r in rows
                 if any(s[2]&6==6 and s[3]<=int(r['Start'],0)<int(r['End'],0)<=s[3]+s[5] for s in sections))
    merged=[]
    for lo,hi in spans:
        if merged and lo<=merged[-1][1]:merged[-1][1]=max(hi,merged[-1][1])
        else:merged.append([lo,hi])
    targets=set()
    for lo,hi in merged:
        segment=next(s for s in segments if s[0]==1 and s[2]<=lo<hi<=s[2]+s[4])
        for pc in range(lo,hi,4):
            word=int.from_bytes(data[segment[1]+pc-segment[2]:segment[1]+pc-segment[2]+4],'little')
            if word>>26 in (2,3):targets.add(((pc+4)&0xf0000000)|((word&0x3ffffff)<<2))
    return targets


def literal_vtable_targets(callers,table_image):
    """Offline C++ method pointers, from literal vtable stores in admitted code.

    A table must have the original two-zero RTTI header and start with two
    method pointers into the input images' explicit code sections. Only a
    literal stored at a nonnegative aligned object offset is considered (base
    classes also have vptrs at nonzero offsets); arbitrary data words
    and runtime RAM never seed code. Constant tracking stops at control flow.
    """
    _,table_segments,_=elf_parts(table_image)
    code=[]
    for data,_ in callers:
        _,_,sections=elf_parts(data)
        code.extend((s[3],s[3]+s[5]) for s in sections if s[2]&6==6 and s[5])
    def executable(pointer):return pointer%4==0 and any(lo<=pointer<hi for lo,hi in code)
    def table_at(pointer):
        segment=next((s for s in table_segments if s[0]==1 and s[2]<=pointer< pointer+16<=s[2]+s[4]),None)
        if segment is None:return []
        at=segment[1]+pointer-segment[2];limit=segment[1]+segment[4]
        if table_image[at:at+8]!=bytes(8):return []
        first=struct.unpack_from('<2I',table_image,at+8)
        if not all(executable(value) for value in first):return []
        result=[]
        for offset in range(at+8,min(limit,at+8+1024),4):
            value=struct.unpack_from('<I',table_image,offset)[0]
            if value==0 and offset+8<=limit and executable(struct.unpack_from('<I',table_image,offset+4)[0]):
                continue # an unimplemented virtual slot inside this same table
            if not executable(value):break
            result.append(value)
        return result
    tables=set()
    for data,rows in callers:
        _,segments,sections=elf_parts(data)
        for row in rows:
            lo,hi=int(row['Start'],0),int(row['End'],0)
            if not any(s[2]&6==6 and s[3]<=lo<hi<=s[3]+s[5] for s in sections):continue
            segment=next(s for s in segments if s[0]==1 and s[2]<=lo<hi<=s[2]+s[4])
            constants={};clear_after=None
            for pc in range(lo,hi,4):
                if clear_after is not None and pc>=clear_after:
                    constants.clear();clear_after=None
                word=struct.unpack_from('<I',data,segment[1]+pc-segment[2])[0]
                op=word>>26;rs=(word>>21)&31;rt=(word>>16)&31;rd=(word>>11)&31;imm=word&65535
                if op==0x2b and imm<=0x1000 and imm%4==0 and rt in constants:
                    value,at=constants[rt]
                    if pc-at<=64 and table_at(value):tables.add(value)
                if op==15:
                    constants[rt]=(imm<<16,pc)
                elif op in (8,9,0x18,0x19,13) and (rs==0 or rs in constants):
                    value,at=(0,pc) if rs==0 else constants[rs]
                    value=(value+(imm-65536 if imm&32768 else imm))&0xffffffff if op!=13 else value|imm
                    constants[rt]=(value,at)
                elif word==0 or op in (0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x2e,0x1f,0x31,0x35,0x36,0x39,0x3d,0x3e,0x3f):
                    pass # stores/nop do not modify the tracked CPU constants
                elif op==0 and word&63 in (12,13):
                    constants.clear() # syscall/break has no delay-slot ABI
                elif op==0 and (word&63) not in (8,9):
                    constants.pop(rd,None)
                elif op==0x1c:
                    constants.pop(rd,None)
                elif op in (8,9,10,11,12,13,14,0x18,0x19,0x1a,0x1b,0x1e,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x37):
                    constants.pop(rt,None)
                elif op in (1,2,3,4,5,6,7,20,21,22,23) or (op==0 and word&63 in (8,9)) or (op in (16,17,18) and rs==8):
                    # The delay instruction still sees the caller's constants;
                    # destructors frequently store their vptr in a JAL delay.
                    if op==3:constants.pop(31,None)
                    elif op==0 and word&63==9:constants.pop(rd,None)
                    clear_after=pc+8
                elif op in (16,17,18) and rs in (0,1,2):
                    constants.pop(rt,None) # move/control result into a CPU register
                elif op in (16,17,18) and rs in (4,5,6):
                    pass # CPU-to-coprocessor move
                elif op in (17,18) and rs>=16:
                    pass # arithmetic outside the CPU register file
                else:
                    constants.clear() # no speculation across calls/branches/COP operations
                constants.pop(0,None)
    return {target for table in tables for target in table_at(table)}


def jump_table_targets(data,segments,sections,start,end):
    """A switch in [start, end): `sltiu rX, rY, N` bounds the index, `lui`/`addiu` build the table base, and a `jr` through a
    register other than ra dispatches; the N words at the base that point into code are its cases (mod024 0x4988f8, the
    camp menu page's 43-case switch at 0x4a5000, Serdberg map 109)."""
    word_at=lambda a:next((int.from_bytes(data[s[1]+a-s[2]:s[1]+a-s[2]+4],'little') for s in segments
                           if s[0]==1 and s[2]<=a and a+4<=s[2]+s[4]),None)
    constants={};bound=None;targets=set()
    for pc in range(start,end,4):
        word=word_at(pc)
        if word is None:break
        op=word>>26;rs=(word>>21)&31;rt=(word>>16)&31;imm=word&0xffff
        if op==15:constants[rt]=imm<<16
        elif op==9 and rs in constants:constants[rt]=(constants[rs]+(imm-0x10000 if imm&0x8000 else imm))&0xffffffff
        elif op==11:bound=imm
        elif op==0 and word&63==8 and rs!=31 and bound and bound<=256:
            for base in constants.values():
                cases=[word_at(base+4*i) for i in range(bound)]
                if all(c is not None and not c&3 and any(s[2]&6==6 and s[3]<=c<s[3]+s[5] for s in sections) for c in cases):
                    targets|=set(cases)
    return targets


def linked_call_entries(data,rows,targets,known=()):
    """Admit cross-image static references, bounded by the original code/map.

    This is offline metadata discovery, never a runtime instruction path.
    Existing covered interiors become labels; omitted leaves stop at return/tail
    transfer after all forward branches, or at the next declared function.
    """
    _,segments,sections=elf_parts(data)
    declared={int(r['Start'],0) for r in rows}|set(known)
    ranges=[(int(r['Start'],0),int(r['End'],0)) for r in rows]
    pending=set(targets)-declared;entries=[]
    while pending:
        start=min(pending);pending.remove(start)
        if start in declared:continue
        section=next((s for s in sections if s[2]&6==6 and s[3]<=start<s[3]+s[5]),None)
        if section is None or start&3:continue
        covered=next((hi for lo,hi in ranges if lo<start<hi),None)
        if covered is not None:end=min(start+4,covered)
        else:
            limit=min([section[3]+section[5]]+[pc for pc in declared|pending if start<pc<section[3]+section[5]])
            segment=next(s for s in segments if s[0]==1 and s[2]<=start<limit<=s[2]+s[4])
            end=limit;forward=start
            for pc in range(start,limit,4):
                at=segment[1]+pc-segment[2];word=int.from_bytes(data[at:at+4],'little');op=word>>26
                if op in (1,4,5,6,7,20,21,22,23) or (op in (16,17,18) and (word>>21)&31==8):
                    offset=word&0xffff;offset=offset-0x10000 if offset&0x8000 else offset
                    target=pc+4+offset*4
                    if start<=target<limit:forward=max(forward,target)
                terminal=(op==0 and word&63==8) or op==2
                if terminal and forward<=pc+4:
                    end=min(pc+8,limit);break
        row=dict(Name=f'linked_entry_{start:08x}',Start=hex(start),End=hex(end))
        entries.append(row);declared.add(start);ranges.append((start,end))
        pending |= static_call_targets(data,[row])-declared
        pending |= jump_table_targets(data,segments,sections,start,end)-declared
        if len(entries)>4096:raise ValueError('static linked entry discovery exceeded its bound')
    return entries


def link_static_images(inputs,known):
    """Complete literal calls without mixing overlapping overlay code.

    Later overlays retain their own entry provenance. Alternating common-image
    call chains converge offline; there is no runtime code discovery.
    """
    counts={name:0 for name in inputs}
    for _ in range(32):
        references=set().union(*(static_call_targets(data,rows) for data,rows in inputs.values()))
        added=0
        for name,(data,rows) in inputs.items():
            targets=references if name in ('main','mod001') else static_call_targets(data,rows)
            entries=linked_call_entries(data,rows,targets,known.get(name,()))
            rows+=entries;counts[name]+=len(entries);added+=len(entries)
        if not added:return counts
        if sum(counts.values())>4096:raise ValueError('common-image linking exceeded its entry bound')
    raise ValueError('common-image linking did not converge')


def prepare(data, rows, sdk):
    h, segments, sections = elf_parts(data)
    code = [(s[3], s[3] + s[5], i) for i, s in enumerate(sections) if s[2] & 6 == 6 and s[5]]
    if not code:
        raise ValueError('input needs explicit executable sections')
    entries = {}
    skipped = 0
    for row in rows:
        start, end = int(row['Start'], 0), int(row['End'], 0)
        region = next((r for r in code if r[0] <= start < r[1]), None)
        if region is None:
            skipped += 1
            continue
        if end > region[1]:
            raise ValueError(f'function crosses executable section: {start:x}..{end:x}')
        if start & 3 or end & 3 or end <= start:
            raise ValueError(f'invalid function span {start:x}..{end:x}')
        old = entries.get(start)
        if old is None or end > old[0]:
            entries[start] = (end, row['Name'], region[2])
    # Ghidra exports carved entries inside larger functions. Merge overlapping
    # extents into the primary function, keeping each interior address as a label.
    # BozoEngine otherwise truncates a function at every overlapping STT_FUNC.
    primaries = []
    for start, (end, name, section) in sorted(entries.items()):
        if primaries and section == primaries[-1][3] and start < primaries[-1][1]:
            primaries[-1][1] = max(end, primaries[-1][1])
        else:
            primaries.append([start, end, name, section])
    primary_by_start = {p[0]: p for p in primaries}
    symbols = []
    for start, (end, name, section) in sorted(entries.items()):
        primary = primary_by_start.get(start)
        symbols.append((sdk.get(start, name), start, primary[1] - start if primary else 0,
                        0x12 if primary else 0x10, section))
    # A zero-size SDK function symbol binds native libraries without splitting
    # a containing game function. Never mark symbols outside this image as code.
    for start, name in sorted(sdk.items()):
        region = next((r for r in code if r[0] <= start < r[1]), None)
        if region is None:
            raise ValueError(f'SDK symbol outside executable image: {name}@{start:x}')
        if start not in entries or start not in primary_by_start:
            symbols.append((name, start, 0, 0x12, region[2]))
    # The retail executable sections also contain embedded data/VU images.
    # Describe only the offline EE function-map coverage as executable. Unknown
    # addresses stay unsupported rather than being guessed as runnable code.
    ee_code = []
    for start, end, _, section in primaries:
        if ee_code and start == ee_code[-1][1] and section == ee_code[-1][2]:
            ee_code[-1][1] = end
        else:
            ee_code.append([start, end, section])
    # Replace only metadata; original segment offsets and bytes remain intact.
    if h[13] >= len(sections):
        raise ValueError('invalid section-name table index')
    old_names = sections[h[13]]
    names = (bytearray(data[old_names[4]:old_names[4] + old_names[5]])
             if h[13] and old_names[1] == 3 else bytearray(b'\0'))
    out = bytearray(data)
    new_code = []
    for index, (start, end, section) in enumerate(ee_code):
        original = sections[section]
        n = len(names); names.extend(f'.vp2s.ee{index}'.encode() + b'\0')
        new_code.append((start, end, len(sections)))
        sections.append([n, 1, 6, start, original[4] + start - original[3], end - start, 0, 0, 4, 0])
    for _, _, section in code:
        sections[section][2] &= ~4
    strings = bytearray(b'\0')
    table = bytearray(SY.size)
    for name, start, size, kind, section in symbols:
        section = next((i for lo, hi, i in new_code if lo <= start < hi), section)
        offset = len(strings)
        strings += name.encode('utf-8') + b'\0'
        table += SY.pack(offset, start, size, kind, 0, section)
    # Remove stale symbol tables without renumbering the original sections.
    for s in sections:
        if s[1] == 2:
            s[1] = 0; s[5] = 0
    def add_section(name, kind, payload, link=0, info=0, entry=0):
        out.extend(bytes((-len(out)) % 4))
        offset = len(out); out.extend(payload)
        n = len(names); names.extend(name.encode() + b'\0')
        sections.append([n, kind, 0, 0, offset, len(payload), link, info, 4, entry])
        return len(sections) - 1
    strings_index = add_section('.vp2s.strtab', 3, strings)
    add_section('.vp2s.symtab', 2, table, strings_index, 1, SY.size)
    out.extend(bytes((-len(out)) % 4))
    n = len(names); names.extend(b'.vp2s.shstrtab\0')
    h[13] = len(sections)
    sections.append([n, 3, 0, 0, len(out), len(names), 0, 0, 1, 0])
    out.extend(names); out.extend(bytes((-len(out)) % 4))
    h[6] = len(out); h[12] = len(sections)
    out.extend(b''.join(SH.pack(*s) for s in sections))
    EH.pack_into(out, 0, *h)
    result = bytes(out)
    if load_identity(result) != load_identity(data):
        raise ValueError('prepared ELF changed a load segment')
    return result, dict(functions=len(primaries), entries=len(entries), sdk=len(sdk),
                        entry_addresses=sorted(entries),
                        skipped_outside_code=skipped, code=[[a, b] for a, b, _ in ee_code],
                        original_code=[[a, b] for a, b, _ in code])


# The battle modules were captured from memory (not in the disc's archive), and
# Ghidra's export leaves gaps in them: functions only reached through vtables the
# modules fill in main's data at run time (mod027 0x35edc0..0x35f1f0). The old
# pipeline's static entry finder (tools/find_entry_points.py, build/entries)
# lists them; each spans to the next known function start in its code section.
CAPTURED_BATTLE_MODULES={'mod027','mod028','mod030','mod060','mod068','mod112','mod129','mod133','mod144','mod169','mod175','mod179','mod191','mod220','mod271','mod119','mod134','mod157','mod176','mod206','mod287','mod117','mod120','mod128','mod174','mod132','mod141','mod197','mod121','mod178','mod115','mod172','mod180','mod135','mod182','mod189','mod217','mod225','mod272','mod125','mod138','mod158','mod201','mod136','mod137','mod192','mod111','mod139','mod282','mod276','mod130','mod171','mod140','mod170','mod236','mod142','mod218','mod289','mod291','mod147','mod146','mod285','mod274','mod150','mod131','mod183','mod113','mod114','mod173','mod124','mod280','mod185','mod181','mod145','mod122','mod123','mod186','mod244','mod116','mod034','mod040','mod043','mod044','mod118','mod127','mod151','mod152','mod184','mod198','mod200','mod202','mod231','mod126','mod219','mod046','mod149','mod049','mod037','mod033','mod036','mod039','mod041','mod042','mod045','mod048','mod153','mod155','mod156','mod159','mod162','mod163','mod164','mod204','mod207','mod210','mod286','mod279','mod281','mod288','mod031','mod143','mod148','mod166','mod177','mod187','mod194','mod195','mod199','mod211','mod214','mod222','mod223','mod224','mod242','mod277','mod284','mod270','mod292','mod275','mod221','mod278','mod100','mod268','mod243','mod035','mod226','mod047','mod084','mod245','mod097','mod059','mod032'}


# The disc's field overlays in slot 0x48ef00 (mod004-mod013): the same gaps (maps 289-321 call mod008's 0x48f2b0, reached only
# through a vtable). The core modules (main, mod001-mod003) keep Ghidra's boundaries, which the native sites are written against.
FIELD_OVERLAY_MODULES={f'mod{i:03d}' for i in range(4,14)}
# mod003 keeps its boundaries, but code between Ghidra's functions that only a pointer or another module reaches is
# added (Coriander's shop, mod023, calls 0x46bae0, right after FUN_0046ba60): entries outside every function only.
CORE_GAP_MODULES={'mod003'}


def outside_gap_entries(path,rows,data):
    spans=[(int(r['Start'],0),int(r['End'],0)) for r in rows]
    return [r for r in gap_entries(path,rows,data) if not any(lo<=int(r['Start'],0)<hi for lo,hi in spans)]


def gap_entries(path,rows,data):
    if not path.exists():return []
    _,_,sections=elf_parts(data)
    code=[(s[3],s[3]+s[5]) for s in sections if s[2]&6==6 and s[5]]
    known={int(r['Start'],0) for r in rows}
    listed=[int(v,0) for v in path.read_text().split()]
    starts=sorted(known|set(listed))
    result=[]
    for at in listed:
        if at in known:continue
        region=next((r for r in code if r[0]<=at<r[1]),None)
        if region is None or at&3:raise ValueError(f'{path.name}: entry {at:x} outside explicit code')
        end=min([s for s in starts if s>at]+[region[1]]);end=min(end,region[1])
        result.append(dict(Name=f'gap_entry_{at:08x}',Start=hex(at),End=hex(end)))
    return result


def sdk_names(path):
    # Only the actual stub list, not the analyzer's untracked candidates.
    text = path.read_text()
    match = re.search(r'^stubs\s*=\s*\[(.*?)\]', text, re.M | re.S)
    result = {}
    for name, address in re.findall(r'"([^"@]+)@(0x[0-9a-fA-F]+)"', match[1] if match else ''):
        address = int(address, 16)
        if address in result and result[address] != name:
            raise ValueError(f'ambiguous SDK name at {address:x}')
        result[address] = name
    return result


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', type=Path, default=Path('build_usa'))
    ap.add_argument('--out', type=Path, default=Path('build_usa/bozo/images'))
    ap.add_argument('--inputs', default='main,mod001')
    args = ap.parse_args()
    if not args.out.resolve().is_relative_to(args.build.resolve()) or args.out.resolve() == (args.build/'elf').resolve():
        raise ValueError('generated images must remain in a separate directory inside the build tree')
    main_image = (args.build/'elf/main.elf').read_bytes()
    if main_image != (args.build/'extract/iso/SLUS_214.52').read_bytes():
        raise ValueError('expected unchanged SLUS-21452 USA main ELF')
    names = args.inputs.split(',') if args.inputs != 'all' else ['main'] + sorted(p.stem for p in (args.build/'elf').glob('mod*.elf'))
    if len(names) != len(set(names)) or any(not re.fullmatch(r'main|mod\d{3}', n) for n in names):
        raise ValueError('invalid/duplicate image names')
    args.out.mkdir(parents=True, exist_ok=True)
    report = {}
    inputs={}
    for name in names:
        data=(args.build/'elf'/f'{name}.elf').read_bytes()
        with (args.build/'ghidra/export'/f'{name}_functions.csv').open(newline='') as stream:
            rows=list(csv.DictReader(stream))
        rows+=overlay_entries(name,data)
        rows+=empty_stub_entries(data,rows)
        if name in CAPTURED_BATTLE_MODULES or name in FIELD_OVERLAY_MODULES:rows+=gap_entries(args.build/'entries'/f'{name}.txt',rows,data)
        elif name in CORE_GAP_MODULES:rows+=outside_gap_entries(args.build/'entries'/f'{name}.txt',rows,data)
        if name=='main':
            from vp2_bozo_kernel import game_entries,bootstrap_tables
            rows+=game_entries(data)
            (args.out/'bootstrap.bin').write_bytes(bootstrap_tables(data))
        inputs[name]=(data,rows)
    common_calls=set().union(*(static_call_targets(data,rows) for key,(data,rows) in inputs.items() if key in ('main','mod001','mod003','mod027')))
    for name,(data,rows) in inputs.items():
        if name in ('main','mod001','mod003','mod027'):continue
        slot=slot_call_entries(data,rows,common_calls)
        if slot:
            rows+=linked_call_entries(data,rows,slot,sdk_names(args.build/'sdk'/f'{name}.toml'))
            print(f'{name}: {len(slot)} slot call entries exposed')
    vtable_references={}
    for name,(data,rows) in inputs.items():
        # Only this image's constructor stores nominate its virtual methods.
        # The common images supply legal base-class code ranges, without their
        # constructors nominating methods in an overlapping overlay.
        shared=[(other,[]) for key,(other,_) in inputs.items() if key in ('main','mod001') and key!=name]
        vtable_references[name]=literal_vtable_targets([(data,rows)]+shared,main_image)
    common_references=set().union(*vtable_references.values())
    for name,(data,rows) in inputs.items():
        references=common_references if name in ('main','mod001') else vtable_references[name]
        additions=linked_call_entries(data,rows,references,sdk_names(args.build/'sdk'/f'{name}.toml'))
        rows+=additions
        print(f'{name}: {len(additions)} static vtable entries exposed')
    linked=link_static_images(inputs,{name:sdk_names(args.build/'sdk'/f'{name}.toml') for name in names})
    for name,count in linked.items():print(f'{name}: {count} static call entries exposed')
    for name in names:
        data,rows=inputs[name]
        prepared, metadata = prepare(data, rows, sdk_names(args.build/'sdk'/f'{name}.toml'))
        target = args.out/f'{name}.elf'
        if not target.exists() or target.read_bytes() != prepared:
            target.write_bytes(prepared)
        metadata['sha256'] = hashlib.sha256(data).hexdigest()
        (args.out/f'{name}.entries').write_text(''.join(f'0x{a:x}\n' for a in metadata['entry_addresses']))
        if name != 'main':
            loads = load_identity(data)
            if len(loads) != 1 or len(loads[0][3]) < 128:
                raise ValueError('overlay needs a complete module header')
            metadata['load'] = loads[0][0]
            metadata['end'] = loads[0][0] + loads[0][1]
            identity = loads[0][3][:64]
            (args.out/f'{name}.identity').write_bytes(identity)
        report[name] = metadata
        print(f'{name}: {metadata["functions"]} primary functions, {metadata["entries"]} entries, {metadata["sdk"]} SDK names; load bytes unchanged')
    (args.out/'manifest.json').write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
