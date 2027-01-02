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
#include "bozo/runtime_api.h"
#include "decomp/moved.h"

#include <iterator>

#include <bit>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace vp2s::decomp {

// What a routine does besides RAM and its results (the differential check, install.cpp).
enum class Kind {
    leaf,    // touches RAM / scratchpad and registers only, calls nothing; charges what its own loops charge
    calls,   // calls other routines (GuestCall) and charges the original's EE time at each call
    probe,   // no C++ yet: bound only to count its calls in a check run
    resumable, // calls guest code that may stop (a vblank wait, a thread switch): resumed at its call sites (below)
};
// The result registers a caller reads (the others are temporaries, still set as the original leaves them).
enum class Result { none, v0, f0 };

// The calling convention (the game's GCC EE ABI): integer and pointer arguments in a0-a3 then t0-t3, floats in
// f12-f19, results in v0 (v1) or f0; s0-s7, fp, gp, sp, ra and f20-f31 survive a call.
// Register numbers, for routines that keep their state where the original does (resumable ones).
enum Reg : int { at=1,v0=2,v1=3,a0=4,a1=5,a2=6,a3=7,t9=25,s0=16,s1=17,s2=18,s3=19,gp=28,sp=29,fp=30,ra=31 };

bool runDirect(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target);   // below
struct Call {
    uint8_t *ram;
    R5900Context *ctx;
    Runtime *rt;
    // Where the routine was entered: its own address for a call, or one of its call sites' return addresses when the
    // thread runs on after a stop inside that call (Kind::resumable).
    uint32_t resumedAt=0;
    // Set when the routine returned early because guest code it called left (the thread goes on at ctx->pc).
    mutable bool left=false;
    // ra when the routine was entered (a tail jump there is a return).
    uint32_t entryRa=ctx?ctx->r[31].uw[0]:0;

    // Registers as the generated code sees them: 64-bit doubleword, low word (a 32-bit result is sign-extended).
    uint64_t &d(int r)const{return ctx->r[r].ud[0];}
    uint32_t w(int r)const{return ctx->r[r].uw[0];}
    void setW(int r,uint32_t v)const{ctx->r[r].ud[0]=sx32(v);}
    uint32_t &fbits(int f)const{return ctx->fu[f];}
    // A 128-bit register to or from the stack (sq / lq: the original's saves).
    [[gnu::always_inline]] void save128(uint32_t at,int r)const{quadOut(at,&ctx->r[r]);}
    [[gnu::always_inline]] void load128(uint32_t at,int r)const{quadIn(at,&ctx->r[r]);}

    // 128 bits to or from any 16-byte register (a VU0 vector: lqc2 / sqc2).
    template<class Q> [[gnu::always_inline]] void loadQuad(uint32_t at,Q *q)const{static_assert(sizeof(Q)==16);quadIn(at,q);}
    template<class Q> [[gnu::always_inline]] void storeQuad(uint32_t at,const Q *q)const{static_assert(sizeof(Q)==16);quadOut(at,q);}

    uint32_t arg(int i)const{return ctx->r[(i<4?4:8)+(i&3)].uw[0];}
    uint64_t arg64(int i)const{return ctx->r[(i<4?4:8)+(i&3)].ud[0];}
    float farg(int i)const{float f;std::memcpy(&f,&ctx->fu[12+i],4);return f;}
    // Memory as the generated code reaches it (bozo::load / store: RAM, its mirrors, the scratchpad; a fault where the
    // original faults).
    // A record moved out of guest RAM (moved.h) is read and written where it lives now.
    // One call an access, to a function compiled for speed (access.cpp): the generated files are compiled at -Og, where a
    // plain inline function stays a call, and an access was two or three of them (a seventh of a cutscene's time, map 493).
    // Built into each caller instead, the program was 160 MB larger.
    template<class T> [[gnu::always_inline]] T load(uint32_t at)const{
        if constexpr(sizeof(T)==1)return std::bit_cast<T>(in8(at));
        else if constexpr(sizeof(T)==2)return std::bit_cast<T>(in16(at));
        else if constexpr(sizeof(T)==4)return std::bit_cast<T>(in32(at));
        else{static_assert(sizeof(T)==8);return std::bit_cast<T>(in64(at));}
    }
    template<class T> [[gnu::always_inline]] void store(uint32_t at,T v)const{
        if constexpr(sizeof(T)==1)out8(at,std::bit_cast<uint8_t>(v));
        else if constexpr(sizeof(T)==2)out16(at,std::bit_cast<uint16_t>(v));
        else if constexpr(sizeof(T)==4)out32(at,std::bit_cast<uint32_t>(v));
        else{static_assert(sizeof(T)==8);out64(at,std::bit_cast<uint64_t>(v));}
    }
    uint8_t in8(uint32_t at)const;
    uint16_t in16(uint32_t at)const;
    uint32_t in32(uint32_t at)const;
    uint64_t in64(uint32_t at)const;
    void out8(uint32_t at,uint8_t v)const;
    void out16(uint32_t at,uint16_t v)const;
    void out32(uint32_t at,uint32_t v)const;
    void out64(uint32_t at,uint64_t v)const;
    void quadIn(uint32_t at,void *q)const;
    void quadOut(uint32_t at,const void *q)const;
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

    // A call to guest code exactly as the generated code makes it (jal / jalr): ra = `site`, the call's checkpoint
    // (`cycles`, where the thread may stop before the call), the callee through the call table (its override if it
    // has one), then on only if it came back to `site`. True when the routine must return at once: a stop or a
    // leave inside (the thread goes on at ctx->pc; a stop resumes the routine at `site`, which it must list).
    bool guest(uint32_t target,uint32_t site,uint32_t cycles=8)const{
        ctx->r[31].ud[0]=site;
        if(bozo::checkpoint(ram,ctx,rt,cycles,target)){left=true;return true;}
        {const moved::GuestCallScope scope(rt,ctx,target);bozo_call_indirect(ram,ctx,rt,target);}
        if(ctx->pc!=site || ctx->leaving){left=true;return true;}
        if(target==0x118520u || target==0x118320u)moved::allocated(ctx->r[2].uw[0]);   // the game's allocator
        return false;
    }
    // A direct call (`jal` to a function of the same module, which the generated code calls as C++): no override (the
    // original reaches none), but a decompiled callee runs decompiled (a recompiled one would write a moved record's
    // guest bytes: mod001 216a60 under 208ab0 wrote the render camera's +810..+89f there); else the recompiled function.
    bool direct(uint32_t target,uint32_t site,uint32_t cycles=8)const{
        ctx->r[31].ud[0]=site;
        if(bozo::checkpoint(ram,ctx,rt,cycles,target)){left=true;return true;}
        if(runDirect(ram,ctx,rt,target)){
            if(ctx->pc!=site || ctx->leaving){left=true;return true;}
            return false;
        }
        const RecompiledFunction fn=rt->functions.generated(target);
        if(!fn)std::abort();
        {const moved::GuestCallScope scope(rt,ctx,target);fn(ram,ctx,rt);}
        if(ctx->pc!=site || ctx->leaving){left=true;return true;}
        if(target==0x118520u || target==0x118320u)moved::allocated(ctx->r[2].uw[0]);   // the game's allocator
        return false;
    }
    // A run on (a jump, no link) into another function: a shared tail the recompiler split off as its own function, a
    // this-adjusting thunk's jump to its method. Through the call table, so a decompiled target runs as such. It ends the
    // routine as the original's tail does (a return to ra, or a stop or leave inside), so the context is left as it
    // sets it.
    // A jump through a register that is not a return (bozo_jump): true when the engine took it over (outside an
    // out-call it stops the thread; the dispatcher runs on from the target), the routine then done.
    bool jump(uint32_t target)const{return bozo_jump(ram,ctx,rt,target);}
    // A target still recompiled, entered with a moved record's address, gets the records back as a guest call does.
    void runOn(uint32_t target)const{
        {const moved::GuestCallScope scope(rt,ctx,target);bozo_call_indirect(ram,ctx,rt,target);}
        left=true;
    }
    // A port's native instruction site inside the original (bozo_native_instruction): true when the port replaced it.
    bool native(uint32_t pc)const;   // (access.cpp)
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

// A place a resumable routine is run on from after a stop: a guest call's return address (`target` the callee, 0 for
// an indirect call) or a loop's head (its back edge's checkpoint; `target` 0). `direct`: the original calls the target
// directly (same module: a plain C++ call in the generated code, no override reached; Call::direct).
struct Site {
    uint32_t pc;
    uint32_t target;
    bool direct=false;
};

struct Routine {
    uint32_t address;
    const char *symbol;
    Kind kind;
    Result result;
    uint32_t guard;   // the instruction word at `address` in the routine's module; 0 for the main image (always there)
    void (*body)(const Call &call);
    Routine *next;
    // Kind::resumable: where the thread may run it on after a stop (Site).
    const Site *sites=nullptr;
    size_t siteCount=0;
    // Where the guard word is, from `address`: 0, or further in when another module has the same word at the entry
    // (overlays sharing a prologue at the same address: mod035 / mod036 at 51ae20).
    uint32_t guardAt=0;
    // A second word that must be there too (VP2S_GUARD2), when no single word tells the module from every other: the
    // enemy overlays (~130 of them at the same addresses) share most of their code word for word.
    uint32_t guard2At=0,guard2=0;
};
struct Add { explicit Add(Routine &routine); };

// Binds every routine (main.cpp, after the port's own overrides). VP2S_DECOMP=off binds them but runs the recompiled
// originals (the binding alone must change nothing); VP2S_DECOMP=check runs both at sampled calls and compares.
void install(Runtime &rt);
// How many routines are bound (tests).
size_t boundCount();
// Whether `address` is a bound routine's entry (moved.cpp: a call to it is no reader left in guest code).
bool isDecompiled(uint32_t address);
// Whether a call to `address` now runs a decompiled routine (bound, its module resident, not skipped, decomp on).
bool runsDecompiled(Runtime *rt,uint32_t address);
// A direct call to a routine that runs decompiled (runsDecompiled): its body run in place, true; false otherwise.
bool runDirect(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target);
// The accessor watch (decomp/access_watch.cpp, VP2S_DECOMP_WATCH_BLOCK): called at each frame.
void watchFrame(Runtime *rt,const R5900Context *ctx);
// Ends the watch (its pages readable again); the table is still written at exit.
void watchStop();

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
// A routine that calls guest code which may stop (Kind::resumable): `sites` is a constexpr Site array, every place
// the thread may run it on from (call.resumedAt tells which). Its state between calls stays where the original keeps
// it (registers, its stack frame), never in C++ locals.
// A second guard word for the routine at `address` (after its body): its module is resident only when both words are
// there.
#define VP2S_GUARD2(address,at,word)                                                                                    \
    [[maybe_unused]] static const bool VP2S_DECOMP_CAT(vp2s_guard2_,address)=                                           \
        (VP2S_DECOMP_CAT(vp2s_routine_entry_,address).guard2At=at,VP2S_DECOMP_CAT(vp2s_routine_entry_,address).guard2=word,true);
// A leaf whose guard word is further in (overlays sharing the entry word: the enemy overlays' 5340a0).
#define VP2S_ROUTINE_GUARD_AT(address,symbol,kind,result,guardAt,guard)                                                 \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)(const ::vp2s::decomp::Call &call);                              \
    static ::vp2s::decomp::Routine VP2S_DECOMP_CAT(vp2s_routine_entry_,address){                                        \
        address,symbol,::vp2s::decomp::Kind::kind,::vp2s::decomp::Result::result,guard,                                  \
        &VP2S_DECOMP_CAT(vp2s_routine_,address),nullptr,nullptr,0,guardAt};                                              \
    static ::vp2s::decomp::Add VP2S_DECOMP_CAT(vp2s_routine_add_,address){VP2S_DECOMP_CAT(vp2s_routine_entry_,address)}; \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)([[maybe_unused]] const ::vp2s::decomp::Call &call)

#define VP2S_RESUMABLE_GUARD_AT(address,symbol,guardAt,guard,sites)                                                    \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)(const ::vp2s::decomp::Call &call);                              \
    static ::vp2s::decomp::Routine VP2S_DECOMP_CAT(vp2s_routine_entry_,address){                                        \
        address,symbol,::vp2s::decomp::Kind::resumable,::vp2s::decomp::Result::none,guard,                               \
        &VP2S_DECOMP_CAT(vp2s_routine_,address),nullptr,sites,std::size(sites),guardAt};                                \
    static ::vp2s::decomp::Add VP2S_DECOMP_CAT(vp2s_routine_add_,address){VP2S_DECOMP_CAT(vp2s_routine_entry_,address)}; \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)([[maybe_unused]] const ::vp2s::decomp::Call &call)

#define VP2S_RESUMABLE(address,symbol,guard,sites)                                                                     \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)(const ::vp2s::decomp::Call &call);                              \
    static ::vp2s::decomp::Routine VP2S_DECOMP_CAT(vp2s_routine_entry_,address){                                        \
        address,symbol,::vp2s::decomp::Kind::resumable,::vp2s::decomp::Result::none,guard,                               \
        &VP2S_DECOMP_CAT(vp2s_routine_,address),nullptr,sites,std::size(sites)};                                        \
    static ::vp2s::decomp::Add VP2S_DECOMP_CAT(vp2s_routine_add_,address){VP2S_DECOMP_CAT(vp2s_routine_entry_,address)}; \
    static void VP2S_DECOMP_CAT(vp2s_routine_,address)([[maybe_unused]] const ::vp2s::decomp::Call &call)
#define VP2S_PROBE(address,symbol,guard)                                                                                \
    static ::vp2s::decomp::Routine VP2S_DECOMP_CAT(vp2s_routine_entry_,address){                                        \
        address,symbol,::vp2s::decomp::Kind::probe,::vp2s::decomp::Result::none,guard,nullptr,nullptr};                  \
    static ::vp2s::decomp::Add VP2S_DECOMP_CAT(vp2s_routine_add_,address){VP2S_DECOMP_CAT(vp2s_routine_entry_,address)}
