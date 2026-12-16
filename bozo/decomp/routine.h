// Decompiled routines (decomp step 3 on, docs/DECOMP_PLAN.md "Method", stage 2): the game's routines rewritten as
// readable C++, each replacing the recompiled one at its guest address, and checked against it call by call. The
// harness is Dark Cloud's (DC_Recomp decomp/, its README "Writing a routine" and "Verifying"), with what VP2S needs on
// top: overlays share addresses, so a routine in an overlay names a guard word (the instruction at its address in the
// module it belongs to) and any other code there runs as recompiled.
//
//   VP2S_ROUTINE(0x11f590, "Frame::takeVblanks", leaf, v0, 0)
//   {
//       ...
//   }
//
// The body sees `call` (vp2s::decomp::Call: arguments, results, memory as the generated code reaches it). Returning
// to the caller is done for it. Each file of routines has a `link<File>()` function that install.cpp calls, so the
// static library keeps its object (and the registrations in it).
//
// Binding is an override (Runtime::FunctionTable::setOverride): calls across modules and through pointers reach it;
// a direct call inside one module (a plain C++ call in the generated code) still runs the recompiled routine. A
// routine is ported only where every caller reaches it (the table in DECOMP_PLAN.md says how many direct calls each
// has), or the routine is the same either way while it is checked.
#pragma once

#include "bozo/context.h"
#include "bozo/ops_mem.h"
#include "bozo/recomp.h"
#include "bozo/runtime.h"

#include <cstdint>
#include <cstring>

namespace vp2s::decomp {

// What a routine does besides RAM and its results (the differential check, install.cpp).
enum class Kind {
    leaf,    // touches RAM / scratchpad and registers only, calls nothing; charges what its own loops charge
    calls,   // calls other routines (GuestCall) and charges the original's EE time at each call
    probe,   // no C++ yet: bound only to count its calls in a check run
};
// The result registers a caller reads (the others are temporaries, still set as the original leaves them).
enum class Result { none, v0, f0 };

// The calling convention (the game's GCC EE ABI): integer and pointer arguments in a0-a3 then t0-t3, floats in
// f12-f19, results in v0 (v1) or f0; s0-s7, fp, gp, sp, ra and f20-f31 survive a call.
struct Call {
    uint8_t *ram;
    R5900Context *ctx;
    Runtime *rt;

    uint32_t arg(int i)const{return ctx->r[(i<4?4:8)+(i&3)].uw[0];}
    uint64_t arg64(int i)const{return ctx->r[(i<4?4:8)+(i&3)].ud[0];}
    float farg(int i)const{float f;std::memcpy(&f,&ctx->fu[12+i],4);return f;}
    // Memory as the generated code reaches it (bozo::load / store: RAM, its mirrors, the scratchpad; a fault where the
    // original faults).
    template<class T> T load(uint32_t at)const{return bozo::load<T>(ram,ctx,rt,at);}
    template<class T> void store(uint32_t at,T v)const{bozo::store<T>(ram,ctx,rt,at,v);}
    // A word loaded as `lw` leaves it in a 64-bit register: sign-extended.
    static uint64_t sx32(uint32_t v){return uint64_t(int64_t(int32_t(v)));}

    void ret(uint32_t v)const{ctx->r[2].ud[0]=sx32(v);}
    void retFloat(float f)const{std::memcpy(&ctx->fu[0],&f,4);}
    uint32_t returnAddress()const{return ctx->r[31].uw[0];}
    uint32_t sp()const{return ctx->r[29].uw[0];}

    // The temporaries the original leaves (a dead register can still reach memory: a later routine spills it), set
    // in a block of their own at the routine's end.
    void leave(int r,uint32_t v)const{ctx->r[r].ud[0]=sx32(v);}
    void leave64(int r,uint64_t v)const{ctx->r[r].ud[0]=v;}
    void leaveF(int f,float v)const{std::memcpy(&ctx->fu[f],&v,4);}
    void leaveCondition(bool c)const{ctx->fcr31=c?(ctx->fcr31|(1u<<23)):(ctx->fcr31&~(1u<<23));}

    // The original's own checkpoint (a loop's back edge): the same cycles, and the thread may stop there as it does
    // in the original. Before it, the routine puts every register the original has live at that point as the original
    // has them, and `pc` is the original's label: a stop there resumes in the recompiled original, which runs on
    // exactly as if it had never been left. True when the routine must return at once (guest code leaving a port's
    // out-call, BozoEngine docs/specs/kernel.md 3b: ctx->pc already says where the thread goes on).
    // Charging without the stop (the cycles alone) moved the bench's RAM: map 416 stopped inside BlockTable::find.
    bool checkpoint(uint32_t cycles,uint32_t pc)const{return bozo::checkpoint(ram,ctx,rt,cycles,pc);}
    // EE time charged where the original makes a call (GuestCall): no stop there (kernel.md 3b, guest code on an
    // override's own context).
    void charge(uint32_t cycles)const{ctx->cycles+=cycles;++ctx->checkpoints;}
};

// A call to guest code from a routine, as its original makes it: the original's charge at the call site, then the
// callee run to its return on a copy of the context (no event taken, no stop), its registers and clock copied back.
class GuestCall {
public:
    // `cycles`: the original's charge at the call; `site`: the original's return address there.
    GuestCall(const Call &call,uint32_t target,uint32_t site,uint32_t cycles);
    ~GuestCall();
    GuestCall(const GuestCall &)=delete;
    GuestCall &arg(int i,uint32_t v);
    GuestCall &farg(int i,float v);
    // The callee's sp: the original's frame size (`addiu sp, sp, -size` at its entry).
    GuestCall &frame(uint32_t size);
    GuestCall &run();
    uint32_t v0()const;
    float f0()const;
private:
    const Call &call_;
    R5900Context *regs_;
    uint32_t target_,site_,cycles_;
};

struct Routine {
    uint32_t address;
    const char *symbol;
    Kind kind;
    Result result;
    uint32_t guard;   // the instruction word at `address` in the routine's module; 0 for the main image (always there)
    void (*body)(const Call &call);
    Routine *next;
};
struct Add { explicit Add(Routine &routine); };

// Binds every routine (main.cpp, after the port's own overrides). VP2S_DECOMP=off binds them but runs the recompiled
// originals (the binding alone must change nothing); VP2S_DECOMP=check runs both at sampled calls and compares.
void install(Runtime &rt);
// How many routines are bound (tests).
size_t boundCount();

}

#define VP2S_DECOMP_CAT2(a,b) a##b
#define VP2S_DECOMP_CAT(a,b) VP2S_DECOMP_CAT2(a,b)
#define VP2S_ROUTINE(address,symbol,kind,result,guard)                                                                 \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)(const ::vp2s::decomp::Call &call);                              \
    static ::vp2s::decomp::Routine VP2S_DECOMP_CAT(vp2s_routine_entry_,address){                                        \
        address,symbol,::vp2s::decomp::Kind::kind,::vp2s::decomp::Result::result,guard,                                  \
        &VP2S_DECOMP_CAT(vp2s_routine_,address),nullptr};                                                                \
    static ::vp2s::decomp::Add VP2S_DECOMP_CAT(vp2s_routine_add_,address){VP2S_DECOMP_CAT(vp2s_routine_entry_,address)}; \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)([[maybe_unused]] const ::vp2s::decomp::Call &call)
#define VP2S_PROBE(address,symbol,guard)                                                                                \
    static ::vp2s::decomp::Routine VP2S_DECOMP_CAT(vp2s_routine_entry_,address){                                        \
        address,symbol,::vp2s::decomp::Kind::probe,::vp2s::decomp::Result::none,guard,nullptr,nullptr};                  \
    static ::vp2s::decomp::Add VP2S_DECOMP_CAT(vp2s_routine_add_,address){VP2S_DECOMP_CAT(vp2s_routine_entry_,address)}
