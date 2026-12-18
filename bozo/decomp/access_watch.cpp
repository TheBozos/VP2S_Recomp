// The accessor scan's recorded half (docs/DECOMP_PLAN.md, "Before a record moves"): which code reads or writes a
// game-data block while the game runs. VP2S_DECOMP_WATCH_BLOCK=<block id> makes the host pages under that block
// no-access; a vectored handler records each fault inside the block (read or write, its offset, the host RIP and the
// first three callers in the executable), lets the instruction run by one single step, and protects the pages again.
// Faults on the same pages outside the block are stepped, not recorded. VP2S_DECOMP_WATCH_OUT=<file> (default
// stderr) receives the table at exit, as executable offsets; tools/vp2_decomp_accessors.py names them with nm (a
// generated function is a guest function, vp2s_routine_0x... a decompiled one).
//
// It finds what a static scan cannot: code that keeps a block pointer and reads through it later. It sees only what
// the runs reach, so the static scan stays the other half. Diagnostic only: Windows, off unless the variable is set.
#include "decomp/routine.h"
#include "decomp/game_data.h"

#include "native_env.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace vp2s::decomp {
namespace {

struct Entry{uint64_t key[4];uint32_t write,pc,ra;uint64_t count;uint32_t lo,hi;};   // key: RIP + 3 callers, guest pc and ra
constexpr size_t kEntries=1<<14;
Entry g_entries[kEntries];   // open addressing, no allocation inside the handler
size_t g_used=0;uint64_t g_lost=0,g_faults=0;

uintptr_t g_base=0;          // the executable's image base
uintptr_t g_pageLo=0,g_pageHi=0,g_lo=0,g_hi=0;   // protected host pages; the block's host bytes
uint32_t g_guest=0,g_size=0,g_id=0;
const R5900Context *g_ctx=nullptr;   // the EE thread's context: its pc and ra name the guest caller of a library call
thread_local bool t_stepping=false;
bool g_stopped=false;

void protect(DWORD how){DWORD old;if(g_pageHi>g_pageLo)VirtualProtect(reinterpret_cast<void *>(g_pageLo),g_pageHi-g_pageLo,how,&old);}

void note(const CONTEXT &c,uintptr_t address,bool write){
    uint64_t key[4]{c.Rip-g_base,0,0,0};
    {CONTEXT u=c;int found=1;NT_TIB *tib=reinterpret_cast<NT_TIB *>(NtCurrentTeb());
        for(int depth=0;depth<12 && found<4;++depth){
            if(u.Rsp<uintptr_t(tib->StackLimit) || u.Rsp+8>uintptr_t(tib->StackBase))break;
            DWORD64 image=0;const auto *entry=RtlLookupFunctionEntry(u.Rip,&image,nullptr);
            if(!entry){if(depth)break;u.Rip=*reinterpret_cast<DWORD64 *>(u.Rsp);u.Rsp+=8;}
            else{void *data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,u.Rip,const_cast<PRUNTIME_FUNCTION>(entry),&u,&data,&frame,nullptr);}
            if(!u.Rip)break;
            if(u.Rip-g_base<0x10000000)key[found++]=u.Rip-g_base;}}
    const uint32_t offset=uint32_t(address-g_lo);
    const uint32_t pc=g_ctx?g_ctx->pc:0,ra=g_ctx?g_ctx->r[31].uw[0]:0;
    uint64_t h=(key[0]*0x9e3779b97f4a7c15ull)^(key[1]*0xc2b2ae3d27d4eb4full)^(key[2]<<7)^(key[3]<<13)^write^(uint64_t(ra)<<20)^pc;
    for(size_t i=0;i<kEntries;++i){
        Entry &e=g_entries[(h+i)&(kEntries-1)];
        if(!e.count){std::memcpy(e.key,key,sizeof key);e.write=write;e.pc=pc;e.ra=ra;e.count=1;e.lo=e.hi=offset;++g_used;return;}
        if(!std::memcmp(e.key,key,sizeof key) && e.write==uint32_t(write) && e.pc==pc && e.ra==ra){
            ++e.count;if(offset<e.lo)e.lo=offset;if(offset>e.hi)e.hi=offset;return;}}
    ++g_lost;
}

LONG CALLBACK handler(EXCEPTION_POINTERS *x){
    const DWORD code=x->ExceptionRecord->ExceptionCode;
    if(code==EXCEPTION_SINGLE_STEP && t_stepping){t_stepping=false;protect(PAGE_NOACCESS);return EXCEPTION_CONTINUE_EXECUTION;}
    if(code!=EXCEPTION_ACCESS_VIOLATION || x->ExceptionRecord->NumberParameters<2)return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t address=x->ExceptionRecord->ExceptionInformation[1];
    if(address<g_pageLo || address>=g_pageHi)return EXCEPTION_CONTINUE_SEARCH;
    protect(PAGE_READWRITE);
    if(address>=g_lo && address<g_hi){++g_faults;note(*x->ContextRecord,address,x->ExceptionRecord->ExceptionInformation[0]==1);}
    x->ContextRecord->EFlags|=0x100;t_stepping=true;   // one instruction, then protected again
    return EXCEPTION_CONTINUE_EXECUTION;
}

void report(){
    protect(PAGE_READWRITE);
    std::FILE *f=stderr;if(const char *path=VP2S_ENV("VP2S_DECOMP_WATCH_OUT"))if(std::FILE *o=std::fopen(path,"a"))f=o;
    std::fprintf(f,"# block %u at 0x%06x, 0x%x bytes: %llu accesses, %zu places, %llu not kept\n",g_id,g_guest,g_size,
        (unsigned long long)g_faults,g_used,(unsigned long long)g_lost);
    std::fprintf(f,"# rw count lo hi rip caller1 caller2 caller3 (executable offsets) guest-pc guest-ra\n");
    for(const Entry &e:g_entries)if(e.count)
        std::fprintf(f,"%c %llu %x %x %llx %llx %llx %llx %x %x\n",e.write?'w':'r',(unsigned long long)e.count,e.lo,e.hi,
            (unsigned long long)e.key[0],(unsigned long long)e.key[1],(unsigned long long)e.key[2],(unsigned long long)e.key[3],e.pc,e.ra);
    if(f!=stderr)std::fclose(f);
}

}  // namespace

// Called at each frame (main.cpp): arms the watch once the block is there; follows it if it moves.
void watchFrame(Runtime *rt,const R5900Context *ctx){
    if(ctx)g_ctx=ctx;
    static const uint32_t id=[]{const char *v=VP2S_ENV("VP2S_DECOMP_WATCH_BLOCK");return v?uint32_t(std::strtoul(v,nullptr,0)):0u;}();
    // VP2S_DECOMP_WATCH_RANGE=<lo>-<hi> (hex): a fixed range instead (a table at a constant address: the file table,
    // the field file list), watched from the first frame.
    static const std::pair<uint32_t,uint32_t> range=[]{std::pair<uint32_t,uint32_t> r{0,0};
        if(const char *v=VP2S_ENV("VP2S_DECOMP_WATCH_RANGE")){char *e=nullptr;r.first=uint32_t(std::strtoul(v,&e,16));
            if(e && *e=='-')r.second=uint32_t(std::strtoul(e+1,nullptr,16));}return r;}();
    // VP2S_DECOMP_WATCH_ANCHOR=<hex>: the heap object a kept pointer holds (the word there), to its chunk's end, followed
    // wherever the game allocates it (a heap record: its address differs between scenes, New Game included).
    static const uint32_t anchor=[]{const char *v=VP2S_ENV("VP2S_DECOMP_WATCH_ANCHOR");return v?uint32_t(std::strtoul(v,nullptr,16)):0u;}();
    if(!id && !anchor && range.second<=range.first)return;
    uint32_t block=id?blockWithId(rt,id):range.first;
    if(anchor){block=0;loadWord(rt,anchor,block);block&=0x1fffffff;if(block<0x100000 || block>=0x2000000)block=0;}
    if(g_stopped)return;
    if(!block || block==g_guest)return;
    // To its heap chunk's end (game_data.h blockSize).
    const uint32_t size=id || anchor?blockSize(rt,block):range.second-range.first;if(!size)return;
    uint8_t *host=rt->memory.hostPointer(block,size);if(!host)return;
    if(!g_base){g_base=uintptr_t(GetModuleHandleW(nullptr));AddVectoredExceptionHandler(1,handler);std::atexit(report);}
    protect(PAGE_READWRITE);
    g_id=id;g_guest=block;g_size=size;g_lo=uintptr_t(host);g_hi=g_lo+size;
    g_pageLo=g_lo&~uintptr_t(0xfff);g_pageHi=(g_hi+0xfff)&~uintptr_t(0xfff);
    std::fprintf(stderr,"[vp2s:decomp] watching block %u at 0x%06x (0x%x bytes)\n",id,block,size);std::fflush(stderr);
    protect(PAGE_NOACCESS);
}

void watchStop(){protect(PAGE_READWRITE);g_pageLo=g_pageHi=g_lo=g_hi=0;g_stopped=true;}

}  // namespace vp2s::decomp
#else
namespace vp2s::decomp { void watchFrame(Runtime *,const R5900Context *){} void watchStop(){} }
#endif
