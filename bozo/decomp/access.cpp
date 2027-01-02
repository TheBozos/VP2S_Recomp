// The decompiled code's accesses to the game's memory (Call::load and store, routine.h): where the bytes live now, or RAM.
#include "decomp/routine.h"
#include "native_retired_sites.h"

#include <array>

namespace vp2s::decomp {
namespace {
template<class T> [[gnu::always_inline]] inline T in(const Call &c,uint32_t at){
    if(const uint8_t *p=moved::at(at,sizeof(T))){T v;std::memcpy(&v,p,sizeof(T));return v;}
    return bozo::load<T>(c.ram,c.ctx,c.rt,at);
}
template<class T> [[gnu::always_inline]] inline void out(const Call &c,uint32_t at,T v){
    if(uint8_t *p=moved::at(at,sizeof(T))){std::memcpy(p,&v,sizeof(T));return;}
    bozo::store<T>(c.ram,c.ctx,c.rt,at,v);
}
// The retired sites (native_retired_sites.h, mod001's) by address: their handler only says "done". The recompiled code has
// NOPs there; the drafts still ask (only mod001's have these addresses).
constexpr uint32_t kRetiredFrom=0x1f0000,kRetiredTo=0x2b0000;
constexpr auto kRetired=[]{
    std::array<uint8_t,((kRetiredTo-kRetiredFrom)>>5)> bits{};
    for(const uint32_t pc:kRetiredSites){const uint32_t i=(pc-kRetiredFrom)>>2;bits.at(i>>3)|=uint8_t(1u<<(i&7));}
    return bits;}();
}
bool Call::native(uint32_t pc)const{
    if(const uint32_t i=(pc-kRetiredFrom)>>2;pc>=kRetiredFrom && pc<kRetiredTo && (kRetired[i>>3]>>(i&7)&1))return true;
    return bozo_native_instruction(ram,ctx,rt,pc);
}
uint8_t Call::in8(uint32_t at)const{return in<uint8_t>(*this,at);}
uint16_t Call::in16(uint32_t at)const{return in<uint16_t>(*this,at);}
uint32_t Call::in32(uint32_t at)const{return in<uint32_t>(*this,at);}
uint64_t Call::in64(uint32_t at)const{return in<uint64_t>(*this,at);}
void Call::out8(uint32_t at,uint8_t v)const{out(*this,at,v);}
void Call::out16(uint32_t at,uint16_t v)const{out(*this,at,v);}
void Call::out32(uint32_t at,uint32_t v)const{out(*this,at,v);}
void Call::out64(uint32_t at,uint64_t v)const{out(*this,at,v);}
void Call::quadIn(uint32_t at,void *q)const{
    if(const uint8_t *p=moved::at(at,16)){std::memcpy(q,p,16);return;}
    bozo::load128(ram,ctx,rt,at,q);
}
void Call::quadOut(uint32_t at,const void *q)const{
    if(uint8_t *p=moved::at(at,16)){std::memcpy(p,q,16);return;}
    bozo::store128(ram,ctx,rt,at,q);
}
}
