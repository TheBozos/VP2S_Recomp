#!/usr/bin/env python3
"""Which argument registers (a0..t1 = r4..r9) a routine of the main program reads before it writes them, from its
instructions and those of what it calls. Where a call's target is not known (a register, a system call) it says all that
are still untouched, so it may name too many, never too few. For argumentsRead in bozo/decomp/objects.cpp.

  python tools/vp2_library_arguments.py --elf build_usa/elf/main.elf 141f00 12a540
"""
import argparse
import struct
E=b""
def w(a): return struct.unpack_from('<I',E,a-0x100000+0x2e00)[0]
ARG=0x3f0; CALLER=sum(1<<r for r in (*range(1,16),24,25,31))
def rw(i):
    "(registers read, registers written, kind, target)"
    op=i>>26;s=i>>21&31;t=i>>16&31;d=i>>11&31;f=i&63;R=lambda *x:sum(1<<r for r in set(x))
    if op==0:
        if f==8: return R(s),0,'jr',None
        if f==9: return R(s),R(d),'jalr',None
        if f in(0,2,3,0x38,0x3a,0x3b,0x3c,0x3e,0x3f): return R(t),R(d),'',None
        if f in(0x10,0x12): return 0,R(d),'',None
        if f in(0x11,0x13): return R(s),0,'',None
        if f in(0x18,0x19,0x1a,0x1b): return R(s,t),R(d),'',None
        if f in(0xa,0xb): return R(s,t,d),0,'',None
        if f in(0xc,0xd,0xf): return (ARG if f==0xc else 0),0,'syscall' if f==0xc else '',None
        if f>=0x30 and f<=0x36: return R(s,t),0,'',None
        return R(s,t),R(d),'',None
    if op==1:
        if t in(0x18,0x19): return R(s),0,'',None
        return R(s),(1<<31 if t&0x10 else 0),'b',i&0xffff
    if op in(2,3): return 0,0,'j' if op==2 else 'jal',(i&0x3ffffff)<<2
    if op in(4,5,0x14,0x15): return R(s,t),0,'b' if not(op in(4,0x14) and s==0 and t==0) else 'ba',i&0xffff
    if op in(6,7,0x16,0x17): return R(s),0,'b',i&0xffff
    if op==0xf: return 0,R(t),'',None
    if 8<=op<=0xe or op in(0x18,0x19): return R(s),R(t),'',None
    if op==0x10: return (R(t) if s==4 else 0),(R(t) if s==0 else 0),'b' if s==8 else '',i&0xffff
    if op==0x11: return (R(t) if s in(4,6) else 0),(R(t) if s in(0,2) else 0),'b' if s==8 else '',i&0xffff
    if op==0x12: return (R(t) if s in(5,6) else 0),(R(t) if s in(1,2) else 0),'b' if s==8 else '',i&0xffff
    if op==0x1c: return R(s,t),R(d),'',None
    if op in(0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x2e,0x1f,0x3f): return R(s,t),0,'',None
    if op in(0x1a,0x1b,0x22,0x26): return R(s,t),0,'',None   # a part of the register stays
    if op in(0x31,0x39,0x36,0x3e,0x2f,0x33): return R(s),0,'',None
    if op in(0x20,0x21,0x23,0x24,0x25,0x27,0x37,0x1e): return R(s),R(t),'',None
    raise ValueError(hex(i))
memo={}; busy=set()
def live(at):
    if at in memo: return memo[at]
    if at in busy or not 0x100000<=at<0x149000: return ARG if at not in busy else 0
    busy.add(at); need=0; seen={}; todo=[(at,0)]
    while todo:
        pc,wr=todo.pop()
        if pc in seen and (seen[pc]&~wr)==0: continue
        wr=seen[pc]=wr if pc not in seen else seen[pc]&wr
        if not 0x100000<=pc<0x149000: need|=ARG&~wr; continue
        i=w(pc)
        try: r,x,k,t=rw(i)
        except ValueError: need|=ARG&~wr; continue
        if k=='syscall':                 # the number says nothing here: whatever is still untouched may be read
            need|=ARG&~wr; todo.append((pc+4,wr|CALLER)); continue
        need|=r&~wr&ARG; wr2=wr|x
        if k=='' : todo.append((pc+4,wr2)); continue
        dr,dx,dk,_=rw(w(pc+4)); need|=dr&~wr2&ARG; wd=wr2|dx
        if k=='jr':
            if (r>>31)&1: continue
            need|=ARG&~wd; continue
        if k=='jalr': need|=ARG&~wd; todo.append((pc+8,wd|CALLER)); continue
        if k=='jal': need|=live(t)&~wd; todo.append((pc+8,wd|CALLER)); continue
        if k=='j': todo.append((t,wd)); continue
        to=pc+4+((t^0x8000)-0x8000)*4
        todo.append((to,wd))
        if k=='b': todo.append((pc+8,wr2 if w(pc)>>26 in(0x14,0x15,0x16,0x17) else wd))
    busy.discard(at); memo[at]=need; return need
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--elf',required=True);p.add_argument('address',nargs='+');a=p.parse_args()
    E=open(a.elf,'rb').read()
    for at in a.address:
        m=live(int(at,16));print(at,' '.join(f'r{r}' for r in range(4,10) if m>>r&1) or 'none')
