// The names a lifted draft uses (tools/vp2_decomp_lift.py): the routine's registers by their MIPS names, the
// loads and stores as the instructions are named, and the value helpers. A draft is the generated function rewritten
// statement for statement over these names, so it runs exactly as the original and passes the trace check as is;
// it is then edited into named fields (decomp/*.h), checked again each time.
#pragma once

#include "decomp/block_lookup.h"

#include "bozo/ops_fpu.h"
#include "decomp/unaligned.h"
#include "native_math.h"

#include <cstring>

namespace vp2s::decomp::lifted {
inline uint32_t u32(uint64_t v){return uint32_t(v);}
inline int32_t s32(uint64_t v){return int32_t(uint32_t(v));}
inline int64_t s64(uint64_t v){return int64_t(v);}
inline uint64_t sx32(uint32_t v){return Call::sx32(v);}
// An instruction the recompiler decoded but did not translate (a VU0 macro op the port runs natively at its site):
// the generated code's fallback when the port has no native for it.
// mfc0 (the Status register, read around a DI / EI section): the generated code's own read, its pc set first.
inline uint32_t cop0Read(const Call &call,uint32_t pc,int reg){call.ctx->pc=pc;return bozo_cop0_read(call.ctx,call.rt,reg);}
inline void untranslated(const Call &call,uint32_t pc,uint32_t word){call.ctx->pc=pc;bozo_unimplemented(call.ram,call.ctx,call.rt,word);}
// A VU0 program by its address, where the port has no native for the site (the proof). The matrix inverse is the port's
// own: the engine's interpreter rounds to nearest, and that one has to round towards 0 (issue 34).
inline void vu0Program(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t address){
    if(address!=0x2d0)return bozo_vu0_callms(ram,ctx,rt,address);
    std::array<std::array<uint32_t,4>,4> m;
    static_assert(sizeof m==4*sizeof ctx->vu0_vf[1]);
    std::memcpy(m.data(),&ctx->vu0_vf[1],sizeof m);m=invertRows(m);std::memcpy(&ctx->vu0_vf[1],m.data(),sizeof m);}
}
#define bozo_vu0_callms ::vp2s::decomp::lifted::vu0Program

// The body's first line: ctx / rdram / rt as the generated code names them, every GPR as a reference (zero is the
// literal 0), the FPU registers' bits (f0..f31), and the memory accessors.
#define VP2S_LIFTED_NAMES                                                                                               \
    using namespace ::vp2s::decomp::lifted;                                                                             \
    R5900Context *const ctx=call.ctx;                                                                                   \
    [[maybe_unused]] uint8_t *const rdram=call.ram;                                                                     \
    [[maybe_unused]] Runtime *const rt=call.rt;                                                                         \
    [[maybe_unused]] uint64_t &at=ctx->r[1].ud[0],&v0=ctx->r[2].ud[0],&v1=ctx->r[3].ud[0];                              \
    [[maybe_unused]] uint64_t &a0=ctx->r[4].ud[0],&a1=ctx->r[5].ud[0],&a2=ctx->r[6].ud[0],&a3=ctx->r[7].ud[0];          \
    [[maybe_unused]] uint64_t &t0=ctx->r[8].ud[0],&t1=ctx->r[9].ud[0],&t2=ctx->r[10].ud[0],&t3=ctx->r[11].ud[0];        \
    [[maybe_unused]] uint64_t &t4=ctx->r[12].ud[0],&t5=ctx->r[13].ud[0],&t6=ctx->r[14].ud[0],&t7=ctx->r[15].ud[0];      \
    [[maybe_unused]] uint64_t &s0=ctx->r[16].ud[0],&s1=ctx->r[17].ud[0],&s2=ctx->r[18].ud[0],&s3=ctx->r[19].ud[0];      \
    [[maybe_unused]] uint64_t &s4=ctx->r[20].ud[0],&s5=ctx->r[21].ud[0],&s6=ctx->r[22].ud[0],&s7=ctx->r[23].ud[0];      \
    [[maybe_unused]] uint64_t &t8=ctx->r[24].ud[0],&t9=ctx->r[25].ud[0],&k0=ctx->r[26].ud[0],&k1=ctx->r[27].ud[0];      \
    [[maybe_unused]] uint64_t &gp=ctx->r[28].ud[0],&sp=ctx->r[29].ud[0],&fp=ctx->r[30].ud[0],&ra=ctx->r[31].ud[0];      \
    [[maybe_unused]] auto &fu=ctx->fu;                                                                                  \
    [[maybe_unused]] auto lb=[&call](uint32_t a){return uint64_t(int64_t(int8_t(call.load<uint8_t>(a))));};          \
    [[maybe_unused]] auto lbu=[&call](uint32_t a){return uint64_t(call.load<uint8_t>(a));};                           \
    [[maybe_unused]] auto lh=[&call](uint32_t a){return uint64_t(int64_t(int16_t(call.load<uint16_t>(a))));};        \
    [[maybe_unused]] auto lhu=[&call](uint32_t a){return uint64_t(call.load<uint16_t>(a));};                          \
    [[maybe_unused]] auto lw=[&call](uint32_t a){return ::vp2s::decomp::Call::sx32(call.load<uint32_t>(a));};          \
    [[maybe_unused]] auto lwu=[&call](uint32_t a){return call.load<uint32_t>(a);};                                    \
    [[maybe_unused]] auto ld=[&call](uint32_t a){return call.load<uint64_t>(a);};                                     \
    [[maybe_unused]] auto sb=[&call](uint32_t a,uint32_t v){call.store<uint8_t>(a,uint8_t(v));};                      \
    [[maybe_unused]] auto sh=[&call](uint32_t a,uint32_t v){call.store<uint16_t>(a,uint16_t(v));};                    \
    [[maybe_unused]] auto sw=[&call](uint32_t a,uint32_t v){call.store<uint32_t>(a,v);};                              \
    [[maybe_unused]] auto sd=[&call](uint32_t a,uint64_t v){call.store<uint64_t>(a,v);}
