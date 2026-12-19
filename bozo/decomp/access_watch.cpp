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
#include <vector>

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
// The watched blocks (one, or one per anchor of VP2S_DECOMP_WATCH_ANCHOR=a,b,...): host bytes, protected pages.
struct Range{uintptr_t lo,hi,pageLo,pageHi;uint32_t guest,size;};
constexpr int kRanges=64;
Range g_ranges[kRanges];int g_rangeCount=0;
uint32_t g_guest=0,g_size=0,g_id=0;   // the first block (the report's header)
const R5900Context *g_ctx=nullptr;   // the EE thread's context: its pc and ra name the guest caller of a library call
thread_local bool t_stepping=false;
bool g_stopped=false;

void protect(DWORD how){
    for(int i=0;i<g_rangeCount;++i){const Range &r=g_ranges[i];DWORD old;
        if(r.pageHi>r.pageLo)VirtualProtect(reinterpret_cast<void *>(r.pageLo),r.pageHi-r.pageLo,how,&old);}
}
const Range *pageRange(uintptr_t address){
    for(int i=0;i<g_rangeCount;++i)if(address>=g_ranges[i].pageLo && address<g_ranges[i].pageHi)return &g_ranges[i];
    return nullptr;
}
const Range *byteRange(uintptr_t address){
    for(int i=0;i<g_rangeCount;++i)if(address>=g_ranges[i].lo && address<g_ranges[i].hi)return &g_ranges[i];
    return nullptr;
}

void note(const CONTEXT &c,uint32_t offset,bool write){
    uint64_t key[4]{c.Rip-g_base,0,0,0};
    {CONTEXT u=c;int found=1;NT_TIB *tib=reinterpret_cast<NT_TIB *>(NtCurrentTeb());
        for(int depth=0;depth<12 && found<4;++depth){
            if(u.Rsp<uintptr_t(tib->StackLimit) || u.Rsp+8>uintptr_t(tib->StackBase))break;
            DWORD64 image=0;const auto *entry=RtlLookupFunctionEntry(u.Rip,&image,nullptr);
            if(!entry){if(depth)break;u.Rip=*reinterpret_cast<DWORD64 *>(u.Rsp);u.Rsp+=8;}
            else{void *data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,u.Rip,const_cast<PRUNTIME_FUNCTION>(entry),&u,&data,&frame,nullptr);}
            if(!u.Rip)break;
            if(u.Rip-g_base<0x10000000)key[found++]=u.Rip-g_base;}}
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
    if(!pageRange(address))return EXCEPTION_CONTINUE_SEARCH;
    protect(PAGE_READWRITE);
    if(const Range *r=byteRange(address)){++g_faults;note(*x->ContextRecord,uint32_t(address-r->lo),x->ExceptionRecord->ExceptionInformation[0]==1);}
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
    // VP2S_DECOMP_WATCH_ANCHOR=<hex>[,<hex>...]: the heap objects kept pointers hold (the word at each), each to its
    // chunk's end, followed wherever the game allocates them (heap records: their addresses differ between scenes).
    // An anchor `a+f` is chained: the pointer at +f in the object the word at a points at (the map's collision).
    // `a+f+g`: chained twice (the camp menu's list: [[[48e204]+30]+60]). `...=cls`: only while the object holds that
    // class at +0 (the camp pages: a slot keeps a freed page's pointer for a while, its chunk merged with free space).
    static std::vector<uint32_t> classes;
    static const std::vector<std::vector<uint32_t>> anchors=[]{std::vector<std::vector<uint32_t>> v;
        if(const char *e=VP2S_ENV("VP2S_DECOMP_WATCH_ANCHOR"))for(char *p=const_cast<char *>(e);*p;){
            char *end=nullptr;const unsigned long a=std::strtoul(p,&end,16);if(end==p)break;p=end;
            std::vector<uint32_t> chain{uint32_t(a)};
            while(*p=='+'){chain.push_back(uint32_t(std::strtoul(p+1,&end,16)));p=end;}
            uint32_t cls=0;if(*p=='='){cls=uint32_t(std::strtoul(p+1,&end,16));p=end;}
            classes.push_back(cls);
            v.push_back(chain);if(*p==',')++p;}
        return v;}();
    if(!id && anchors.empty() && range.second<=range.first)return;
    if(g_stopped)return;
    // The blocks now: (guest address, size) each.
    std::vector<std::pair<uint32_t,uint32_t>> blocks;
    if(!anchors.empty()){
        for(size_t ci=0;ci<anchors.size();++ci){const auto &chain=anchors[ci];uint32_t b=0;loadWord(rt,chain[0],b);b&=0x1fffffff;bool lost=false;
            for(size_t k=1;k<chain.size() && !lost;++k){
                if(b<0x100000 || b>=0x2000000){lost=true;break;}uint32_t c=0;loadWord(rt,b+chain[k],c);b=c&0x1fffffff;}
            if(lost)continue;
            if(b<0x100000 || b>=0x2000000)continue;
            if(classes[ci]){uint32_t c=0;loadWord(rt,b,c);if(c!=classes[ci])continue;}
            if(const uint32_t n=blockSize(rt,b))blocks.emplace_back(b,n);}
    }else{
        const uint32_t block=id?blockWithId(rt,id):range.first;
        if(!block)return;
        const uint32_t size=id?blockSize(rt,block):range.second-range.first;if(!size)return;
        blocks.emplace_back(block,size);
    }
    if(blocks.empty() || int(blocks.size())>kRanges)return;
    bool same=int(blocks.size())==g_rangeCount;
    for(int i=0;same && i<g_rangeCount;++i)same=g_ranges[i].guest==blocks[i].first && g_ranges[i].size==blocks[i].second;
    if(same)return;
    if(!g_base){g_base=uintptr_t(GetModuleHandleW(nullptr));AddVectoredExceptionHandler(1,handler);std::atexit(report);}
    protect(PAGE_READWRITE);
    g_rangeCount=0;
    for(const auto &[guest,size]:blocks){
        uint8_t *host=rt->memory.hostPointer(guest,size);if(!host)continue;
        Range &r=g_ranges[g_rangeCount++];
        r.guest=guest;r.size=size;r.lo=uintptr_t(host);r.hi=r.lo+size;
        r.pageLo=r.lo&~uintptr_t(0xfff);r.pageHi=(r.hi+0xfff)&~uintptr_t(0xfff);
        std::fprintf(stderr,"[vp2s:decomp] watching block %u at 0x%06x (0x%x bytes)\n",id,guest,size);}
    std::fflush(stderr);
    if(g_rangeCount){g_id=id;g_guest=g_ranges[0].guest;g_size=g_ranges[0].size;}
    protect(PAGE_NOACCESS);
}

void watchStop(){protect(PAGE_READWRITE);g_rangeCount=0;g_stopped=true;}

}  // namespace vp2s::decomp
#else
namespace vp2s::decomp { void watchFrame(Runtime *,const R5900Context *){} void watchStop(){} }
#endif
