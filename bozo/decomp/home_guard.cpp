// Who still touches guest RAM where a moved heap block used to be (objects.cpp): VP2S_DECOMP_HOME_GUARD=<file>. The pages
// that hold such homes are no-access; each access inside a home (a port native or the engine that does not ask moved::at
// first) is counted by its host address and three callers, then let through by one single step. The report at exit names
// them by executable offset, for tools/vp2_home_guard.py. Diagnostic only: Windows, off unless the variable is set.
#include "decomp/objects.h"

#include "decomp/moved.h"
#include "native_env.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace vp2s::decomp::moved {
namespace {

struct Entry{uint64_t key[4];uint32_t write,home,first,lo,hi;uint64_t count;};
constexpr size_t kEntries=1<<13;
Entry g_entries[kEntries];uint64_t g_lost=0;
uint8_t *g_ram=nullptr;uintptr_t g_base=0;
thread_local uintptr_t t_page=0;

void protect(uintptr_t page,DWORD how){DWORD old;VirtualProtect(reinterpret_cast<void *>(page),0x1000,how,&old);}

void note(const CONTEXT &c,uint32_t a,bool write){
    uint64_t key[4]{c.Rip-g_base,0,0,0};
    CONTEXT u=c;int found=1;NT_TIB *tib=reinterpret_cast<NT_TIB *>(NtCurrentTeb());
    for(int depth=0;depth<12 && found<4;++depth){
        if(u.Rsp<uintptr_t(tib->StackLimit) || u.Rsp+8>uintptr_t(tib->StackBase))break;
        DWORD64 image=0;const auto *entry=RtlLookupFunctionEntry(u.Rip,&image,nullptr);
        if(!entry){if(depth)break;u.Rip=*reinterpret_cast<DWORD64 *>(u.Rsp);u.Rsp+=8;}
        else{void *data=nullptr;DWORD64 frame=0;RtlVirtualUnwind(UNW_FLAG_NHANDLER,image,u.Rip,const_cast<PRUNTIME_FUNCTION>(entry),&u,&data,&frame,nullptr);}
        if(!u.Rip)break;
        if(u.Rip-g_base<0x10000000)key[found++]=u.Rip-g_base;}
    uint32_t home=a>>4;while(home && g_objectAt[home-1])--home;
    home<<=4;const uint32_t offset=a-home;
    const uint64_t h=(key[0]*0x9e3779b97f4a7c15ull)^(key[1]*0xc2b2ae3d27d4eb4full)^(key[2]<<7)^(key[3]<<13)^write;
    for(size_t i=0;i<kEntries;++i){
        Entry &e=g_entries[(h+i)&(kEntries-1)];
        if(!e.count){std::memcpy(e.key,key,sizeof key);e.write=write;e.home=home;std::memcpy(&e.first,g_objectBytes+home,4);e.lo=e.hi=offset;e.count=1;return;}
        if(!std::memcmp(e.key,key,sizeof key) && e.write==uint32_t(write)){++e.count;if(offset<e.lo)e.lo=offset;if(offset>e.hi)e.hi=offset;return;}}
    ++g_lost;
}
LONG CALLBACK handler(EXCEPTION_POINTERS *x){
    const DWORD code=x->ExceptionRecord->ExceptionCode;
    if(code==EXCEPTION_SINGLE_STEP && t_page){
        const uintptr_t page=t_page;t_page=0;
        if(g_pages[(page-uintptr_t(g_ram))>>12].objects)protect(page,PAGE_NOACCESS);
        return EXCEPTION_CONTINUE_EXECUTION;}
    if(code!=EXCEPTION_ACCESS_VIOLATION || x->ExceptionRecord->NumberParameters<2)return EXCEPTION_CONTINUE_SEARCH;
    const uintptr_t address=x->ExceptionRecord->ExceptionInformation[1],offset=address-uintptr_t(g_ram);
    if(offset>=0x2000000u)return EXCEPTION_CONTINUE_SEARCH;
    if(t_page)protect(t_page,PAGE_NOACCESS);   // one instruction on two pages: the last is stepped, the first faults again
    const uintptr_t page=address&~uintptr_t(0xfff);protect(page,PAGE_READWRITE);
    if(g_objectAt[offset>>4])note(*x->ContextRecord,uint32_t(offset),x->ExceptionRecord->ExceptionInformation[0]==1);
    x->ContextRecord->EFlags|=0x100;t_page=page;
    return EXCEPTION_CONTINUE_EXECUTION;
}
void report(){
    homeGuardOpen(0,0x2000000);
    std::FILE *f=std::fopen(VP2S_ENV("VP2S_DECOMP_HOME_GUARD"),"w");if(!f)return;
    std::fprintf(f,"# rw count lo hi home first-word rip caller1 caller2 caller3 (executable offsets); %llu not kept\n",(unsigned long long)g_lost);
    for(const Entry &e:g_entries)if(e.count)
        std::fprintf(f,"%c %llu %x %x %x %x %llx %llx %llx %llx\n",e.write?'w':'r',(unsigned long long)e.count,e.lo,e.hi,e.home,e.first,
            (unsigned long long)e.key[0],(unsigned long long)e.key[1],(unsigned long long)e.key[2],(unsigned long long)e.key[3]);
    std::fclose(f);
}

}  // namespace

void homeGuardInstall(uint8_t *ram){
    if(!VP2S_ENV("VP2S_DECOMP_HOME_GUARD") || g_ram)return;
    g_ram=ram;g_base=uintptr_t(GetModuleHandleW(nullptr));AddVectoredExceptionHandler(1,handler);std::atexit(report);
}
void homeGuardOpen(uint32_t a,uint32_t n){
    if(!g_ram || !n)return;
    DWORD old;const uint32_t lo=a&~0xfffu,hi=(a+n+0xfffu)&~0xfffu;VirtualProtect(g_ram+lo,hi-lo,PAGE_READWRITE,&old);
}
void homeGuardClose(uint32_t a,uint32_t n){
    if(!g_ram || !n)return;
    for(uint32_t page=a>>12;page<=(a+n-1)>>12;++page)if(g_pages[page].objects)protect(uintptr_t(g_ram)+(uintptr_t(page)<<12),PAGE_NOACCESS);
}

}  // namespace vp2s::decomp::moved
#else
namespace vp2s::decomp::moved {
void homeGuardInstall(uint8_t *){}
void homeGuardOpen(uint32_t,uint32_t){}
void homeGuardClose(uint32_t,uint32_t){}
}
#endif
