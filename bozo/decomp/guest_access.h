// Recompiled code's memory access when records move out of guest RAM (VP2S_DECOMP_WIDE, docs/DECOMP_PLAN.md "Every
// routine sees the moved records"). Forced in before each generated file: its bozo::load / store / load128 / store128 /
// lwl .. sdr become these, which ask the moved records first, as the decompiled code's Call::load / store do. A record
// can then move while its readers are still recompiled: no reader has to be found and lifted first.
//
// The cost for an access that meets no moved record: one byte of the page index (moved.h g_pages) and a branch.
#pragma once

#include "bozo/recomp.h"
#include "decomp/moved.h"

namespace bozo {
// The native bytes of [addr, addr + n), nullptr when they are in guest memory.
BOZO_INLINE uint8_t *vp2sMoved(uint32_t addr,uint32_t n){
    if(BOZO_LIKELY(addr<0x2000000u)){
        if(BOZO_LIKELY(!vp2s::decomp::moved::g_pages[addr>>12].n))return nullptr;
        return vp2s::decomp::moved::at(addr,n);
    }
    if(BOZO_LIKELY(addr-kScratchpadAt<kScratchpadSize))return nullptr;
    return vp2s::decomp::moved::at(addr,n);
}
template<typename T> BOZO_INLINE T vp2sLoad(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t addr){
    if(const uint8_t *p=vp2sMoved(addr,sizeof(T));BOZO_UNLIKELY(p!=nullptr))return loadRaw<T>(p);
    return load<T>(rdram,ctx,rt,addr);
}
template<typename T> BOZO_INLINE void vp2sStore(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t addr,T v){
    if(uint8_t *p=vp2sMoved(addr,sizeof(T));BOZO_UNLIKELY(p!=nullptr)){storeRaw<T>(p,v);return;}
    store<T>(rdram,ctx,rt,addr,v);
}
inline void vp2sLoad128(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t addr,void *out){
    if(const uint8_t *p=vp2sMoved(addr&~15u,16);BOZO_UNLIKELY(p!=nullptr)){std::memcpy(out,p,16);return;}
    load128(rdram,ctx,rt,addr,out);
}
inline void vp2sStore128(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t addr,const void *in){
    if(uint8_t *p=vp2sMoved(addr&~15u,16);BOZO_UNLIKELY(p!=nullptr)){std::memcpy(p,in,16);return;}
    store128(rdram,ctx,rt,addr,in);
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
// A call through the table can reach one of the port's native replacements, which read guest RAM directly: with a moved
// record's address in a0-a3 the records are back in RAM for it (GuestCallScope decides).
inline void vp2sCallIndirect(uint8_t *rdram,R5900Context *ctx,Runtime *rt,uint32_t target){
    if(BOZO_LIKELY(!vp2s::decomp::moved::g_any)){bozo_call_indirect(rdram,ctx,rt,target);return;}
    const vp2s::decomp::moved::GuestCallScope scope(rt,ctx,target);
    bozo_call_indirect(rdram,ctx,rt,target);
}

#define load vp2sLoad
#define store vp2sStore
#define load128 vp2sLoad128
#define store128 vp2sStore128
#define lwl vp2s_lwl
#define lwr vp2s_lwr
#define ldl vp2s_ldl
#define ldr vp2s_ldr
#define swl vp2s_swl
#define swr vp2s_swr
#define sdl vp2s_sdl
#define sdr vp2s_sdr
#define bozo_call_indirect vp2sCallIndirect
