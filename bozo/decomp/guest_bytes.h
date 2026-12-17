// Port code's raw view of guest memory, aware of the records moved out of it (decomp/moved.h): the native bytes when
// [address, address + n) lies in a moved record, guest RAM otherwise. Port code that reads or writes game data by
// address (cheats, co-op, widescreen) goes through this rather than Runtime::memory.hostPointer, which would see the
// poisoned guest copy of a moved record.
#pragma once

#include "decomp/moved.h"

#include "bozo/runtime.h"

#include <cstdint>

namespace vp2s {

inline uint8_t *guestBytes(Runtime *rt,uint32_t address,uint32_t n){
    if(uint8_t *p=decomp::moved::at(address,n))return p;
    return rt?rt->memory.hostPointer(address,n):nullptr;
}

}  // namespace vp2s
