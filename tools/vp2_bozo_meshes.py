"""Offline VPM5 -> semantic native mesh records. Never used by the game runner."""
import argparse
import os
import struct
from multiprocessing import Pool
from pathlib import Path


def convert(data):
    at = 0
    def take(fmt):
        nonlocal at
        size=struct.calcsize('<'+fmt)
        if at+size>len(data):raise ValueError('truncated mesh pack')
        result=struct.unpack_from('<'+fmt,data,at);at+=size
        return result
    def words(n):  # copied as they are
        nonlocal at
        if at+4*n>len(data):raise ValueError('truncated mesh pack')
        result=data[at:at+4*n];at+=4*n
        return result
    if take('4s')[0]!=b'VPM5':raise ValueError('VPM5 required')
    count,=take('I');out=bytearray(struct.pack('<4sI',b'VPN3',count))
    for _ in range(count):
        offset,nv,ns,flags,group,*rest=take('4Ii8i3fI20I')
        routines=rest[:4];material=rest[11]
        # Named semantic fields: blend enabled, texture enabled, texture alpha,
        # texture function, lighting mode, backface suppression, fog enabled,
        # then four independent native blend factors. No transport words remain.
        if material:
            m=take('16I');alpha,mode,_,tex,prim,cull=m[:6]
            semantics=[bool(prim&64),bool(prim&16),bool(tex&4),(tex>>3)&3,
                       mode,cull==0,bool(prim&32),alpha&3,(alpha>>2)&3,(alpha>>4)&3,(alpha>>6)&3]
        else:semantics=[0]*11
        # Algorithm identities are asset metadata. Unsupported algorithms are
        # rejected by the native builder when reached, never interpreted.
        out+=struct.pack('<4I4i12I',offset,nv,ns,group&0xffffffff,*routines,material,*semantics)
        strips=take(f'{ns}H');out+=struct.pack(f'<{ns}H',*strips)
        at=(at+3)&~3
        if sum(strips)!=nv:raise ValueError('strip vertices differ')
        out+=words(nv*10)
        if 4 in routines:out+=words(nv*4)
        if 26 in routines:out+=struct.pack('<fif',*take('fif'))
        if 40 in routines:out+=struct.pack('<5f',*take('5f'))
        if 48 in routines:out+=struct.pack('<i',*take('i'))
        if 50 in routines:out+=struct.pack('<i',*take('i'))
        for r in (12,14):
            if r in routines:out+=words(8)
        if 18 in routines:out+=words(nv*2)
        if 28 in routines:out+=struct.pack('<fif',*take('fif'))
        size,=take('I');block=words(nv*2);sources=struct.unpack(f'<{nv*2}I',block)
        if max((s for s in sources if s!=0xffffffff),default=-12)+12>size:raise ValueError('vertex source outside mesh')
        out+=struct.pack('<I',size)+block
    if at!=len(data):raise ValueError('trailing mesh pack bytes')
    return bytes(out)


def convert_file(job):
    source,target=job
    converted=convert(source.read_bytes())
    if not target.is_file() or target.read_bytes()!=converted:target.write_bytes(converted)
    else:target.touch()


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--source',type=Path,required=True);ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--jobs',type=int,default=os.cpu_count() or 1,help='processes (default: one per CPU)')
    args=ap.parse_args();args.out.mkdir(parents=True,exist_ok=True)
    count=0;jobs=[]
    for source in sorted(args.source.glob('*.msh')):
        target=args.out/(source.stem+'.mesh')
        if target.is_file() and target.stat().st_mtime_ns>=max(source.stat().st_mtime_ns,Path(__file__).stat().st_mtime_ns):
            count+=1;continue
        jobs.append((source,target));count+=1
    if args.jobs>1 and len(jobs)>1:
        with Pool(args.jobs) as pool:
            for _ in pool.imap_unordered(convert_file,jobs,chunksize=8):pass
    else:
        for job in jobs:convert_file(job)
    if not count:raise SystemExit('no offline mesh packs')
    print(f'{count} semantic native mesh packs')
    # One file for the port to open (tools/vp2_asset_pack.py: a first open of each file stalled map changes).
    import sys;sys.path.insert(0,str(Path(__file__).parent));import vp2_asset_pack
    print('%s: %d files'%vp2_asset_pack.pack(args.out)[:2])


if __name__=='__main__':main()
