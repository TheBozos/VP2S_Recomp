// Port code's raw view of guest memory, aware of the records moved out of it (decomp/moved.h): the native bytes when
// [address, address + n) lies in a moved record, guest RAM otherwise. Port code that reads or writes game data by
// address (cheats, co-op, widescreen) goes through this rather than Runtime::memory.hostPointer, which would see the
// poisoned guest copy of a moved record.
#pragma once

#include "decomp/moved.h"

#include "bozo/runtime.h"

#include <cstdint>
#include <cstring>

namespace vp2s {

inline uint8_t *guestBytes(Runtime *rt,uint32_t address,uint32_t n){
    if(uint8_t *p=decomp::moved::at(address,n))return p;
    return rt?rt->memory.hostPointer(address,n):nullptr;
}

// A copy of guest [address, address + n) that may span moved records' edges: each byte from where it lives now (the
// record's native bytes, else guest RAM). For port code that hands a whole buffer on, as the hardware read it: the
// IOP command sender (13a3f0) sends a fixed 4 KB from a heap buffer whose tail can run into the next heap chunk, a
// moved record (maps 78 / 135 / 259 / 262: the render camera). False when a byte lies outside guest memory.
inline bool guestCopy(Runtime *rt,uint32_t address,uint32_t n,uint8_t *out){
    if(!decomp::moved::touches(address,n)){
        const uint8_t *p=rt?rt->memory.hostPointer(address,n):nullptr;
        if(!p)return false;
        std::memcpy(out,p,n);return true;
    }
    for(uint32_t i=0;i<n;++i){
        const uint8_t *p=decomp::moved::within(address+i,1);
        if(!p)p=rt?rt->memory.hostPointer(address+i,1):nullptr;
        if(!p)return false;
        out[i]=*p;
    }
    return true;
}

// Guest [lo, hi) as runs of bytes that lie together in one place (guest RAM, the native heap objects, a moved record),
// in address order: fn(address, bytes, count). For port code that searches all of memory: no single pointer holds it.
template<class F>inline void guestSpans(Runtime *rt,uint32_t lo,uint32_t hi,F &&fn){
    namespace m=decomp::moved;
    uint8_t *ram=rt?rt->memory.hostPointer(lo,hi-lo):nullptr;if(!ram)return;
    if(!m::g_any){fn(lo,ram,hi-lo);return;}
    const auto run=[&](uint32_t a,uint32_t end){   // no record in [a, end): RAM and heap objects, by 16-byte unit
        while(a<end){
            const bool object=m::g_objectBytes && m::g_objectAt[a>>4];
            uint32_t b=(a&~15u)+16;while(b<end && (m::g_objectBytes && m::g_objectAt[b>>4])==object)b+=16;
            b=b<end?b:end;fn(a,object?m::g_objectBytes+a:ram+(a-lo),b-a);a=b;}};
    for(uint32_t a=lo;a<hi;){
        const m::Record *next=nullptr;             // the record holding a, or the next one after it
        for(unsigned k=0;k<m::g_activeCount;++k){const m::Record &r=*m::g_active[k];
            if(r.home+r.size>a && r.home<hi && (!next || r.home<next->home))next=&r;}
        if(!next){run(a,hi);return;}
        if(next->home>a)run(a,next->home);
        const uint32_t from=next->home>a?next->home:a,end=next->home+next->size<hi?next->home+next->size:hi;
        fn(from,next->bytes+(from-next->home),end-from);a=end;}
}

}  // namespace vp2s
