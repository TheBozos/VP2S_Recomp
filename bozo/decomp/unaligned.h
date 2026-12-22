// The unaligned loads and stores (lwl .. sdr) where records and heap blocks live out of guest RAM: for recompiled code
// (guest_access.h) and the lifted drafts (lifted.h), whose bozo::ldl .. become these. The unpacker main 1013f0 works by
// them alone.
#pragma once

#include "bozo/recomp.h"
#include "decomp/moved.h"

namespace bozo {
// The native bytes of [addr, addr + n), nullptr when they are in guest memory.
BOZO_INLINE uint8_t *vp2sMoved(uint32_t addr,uint32_t n){
    if(BOZO_LIKELY(addr<0x2000000u)){
        const auto &page=vp2s::decomp::moved::g_pages[addr>>12];
        if(BOZO_LIKELY(!(page.n|page.objects)))return nullptr;
        return vp2s::decomp::moved::at(addr,n);
    }
    if(BOZO_LIKELY(addr-kScratchpadAt<kScratchpadSize))return nullptr;
    return vp2s::decomp::moved::at(addr,n);
}
// The unaligned forms on a moved record: the engine's own operation (ops_mem.h) on the aligned word or doubleword,
// copied to a small block that stands for guest memory (the address's low bits kept).
#define VP2S_WIDE_LEFT_RIGHT(name,Word) \
    inline uint64_t vp2s_##name(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t addr,uint64_t old){ \
        const uint32_t low=uint32_t(sizeof(Word))-1; \
        if(uint8_t *p=vp2sMoved(addr&~low,sizeof(Word));BOZO_UNLIKELY(p!=nullptr)){return name(p,ctx,rt,addr&low,old);} \
        return name(rdram,ctx,rt,addr,old);}
#define VP2S_WIDE_STORE_LEFT_RIGHT(name,Word) \
    inline void vp2s_##name(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t addr,uint64_t value){ \
        const uint32_t low=uint32_t(sizeof(Word))-1; \
        if(uint8_t *p=vp2sMoved(addr&~low,sizeof(Word));BOZO_UNLIKELY(p!=nullptr)){name(p,ctx,rt,addr&low,value);return;} \
        name(rdram,ctx,rt,addr,value);}
VP2S_WIDE_LEFT_RIGHT(lwl,uint32_t)
VP2S_WIDE_LEFT_RIGHT(lwr,uint32_t)
VP2S_WIDE_LEFT_RIGHT(ldl,uint64_t)
VP2S_WIDE_LEFT_RIGHT(ldr,uint64_t)
VP2S_WIDE_STORE_LEFT_RIGHT(swl,uint32_t)
VP2S_WIDE_STORE_LEFT_RIGHT(swr,uint32_t)
VP2S_WIDE_STORE_LEFT_RIGHT(sdl,uint64_t)
VP2S_WIDE_STORE_LEFT_RIGHT(sdr,uint64_t)
#undef VP2S_WIDE_LEFT_RIGHT
#undef VP2S_WIDE_STORE_LEFT_RIGHT
}
#define lwl vp2s_lwl
#define lwr vp2s_lwr
#define ldl vp2s_ldl
#define ldr vp2s_ldr
#define swl vp2s_swl
#define swr vp2s_swr
#define sdl vp2s_sdl
#define sdr vp2s_sdr
