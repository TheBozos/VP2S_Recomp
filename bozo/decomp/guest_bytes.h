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

}  // namespace vp2s
