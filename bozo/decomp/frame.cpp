// The frame object's routines (main image; the object is [0x35dda0], decomp/frame.h).
#include "decomp/frame.h"
#include "decomp/routine.h"

namespace vp2s::decomp {
void linkFrameRoutines(){}
}

// int Frame::takeVblanks(Frame *frame): the vblanks counted since the last call (the vblank handler adds to +10), and
// the count starts again. The field step (mod003 3d6df0) and the battle step (mod027 36c9e8) take it each frame.
// Original: lw v0, 10(a0); jr ra; sw zero, 10(a0). Leaves nothing else.
VP2S_ROUTINE(0x11f590,"Frame::takeVblanks",leaf,v0,0)
{
    const uint32_t frame=call.arg(0);
    const uint32_t vblanks=call.load<uint32_t>(frame+vp2s::decomp::FrameObject::kVblanks);
    call.ret(vblanks);
    call.store<uint32_t>(frame+vp2s::decomp::FrameObject::kVblanks,0);
}

// int Frame::waitVblanks(Frame *frame, int vblanks): wait for the vblank handler.
// - vblanks == -1: no wait;
// - vblanks <= 0: until the next vblank (the flag +0C, cleared here, set by the handler);
// - else: until +10 (vblanks since the last take) reaches `vblanks`, and at least one vblank from now if it has not.
// Returns the byte +2FA. Clears the word at 0x1d8f00 first, every time. Its spin loops' back edges are checkpoints
// (32 cycles, to 11f5d0 and 11f608) where the thread stops until the handler has run: a resumable routine, run on at
// those loop heads. The port's native site at 11f62c (no instruction: the vblank latch's wait end) runs at the end.
namespace {
constexpr vp2s::decomp::Site kWaitSites[]={{0x11f5d0,0},{0x11f608,0}};
constexpr uint32_t kWaitCleared=0x1d8f00;
}
VP2S_RESUMABLE(0x11f5a0,"Frame::waitVblanks",0,kWaitSites)
{
    using vp2s::decomp::Call;
    using vp2s::decomp::FrameObject;
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    const uint32_t frame=W(4);
    // The flag not yet set by the handler: v0 = (flag == 0).
    auto flagClear=[&]{R(2)=lw(frame+FrameObject::kVblankFlag);R(2)=(0<R(2)?1u:0u)^1u;return R(2)!=0;};

    // Only the handler sets the flag, and it runs where the thread stops: until then each turn finds the same. The turns
    // before the one that stops are counted, not made (a frame that is done early waited through 148,000 of them).
    auto waitOn=[&](uint32_t pc){
        if(ctx->cycleLimit!=~0ull && ctx->cycles<ctx->cycleLimit){
            const uint64_t turns=(ctx->cycleLimit-1-ctx->cycles)/32;ctx->cycles+=32*turns;ctx->checkpoints+=turns;}
        return call.checkpoint(32,pc);};

    switch(call.resumedAt){
    case 0x11f5a0:break;
    case 0x11f5d0:goto counting;
    case 0x11f608:goto next;
    default:std::abort();
    }
    R(1)=0x1e0000;
    R(2)=Call::sx32(0xffffffffu);
    call.store<uint32_t>(kWaitCleared,0);
    if(R(5)==R(2)){R(2)=call.load<uint8_t>(frame+FrameObject::kWaitResult);return;}   // -1: no wait (nor the native site)
    call.store<uint32_t>(frame+FrameObject::kVblankFlag,0);
    if(int64_t(R(5))<=0)goto next;
    R(2)=lw(frame+FrameObject::kVblanks);
    R(1)=int64_t(R(2))<int64_t(R(5))?1:0;
    if(R(1)==0)goto done;   // already counted enough
counting:
    for(;;){
        if(!flagClear()){
            R(2)=lw(frame+FrameObject::kVblanks);
            R(2)=int64_t(R(2))<int64_t(R(5))?1:0;
            if(R(2)==0)break;
        }
        if(waitOn(0x11f5d0)){call.left=true;return;}
    }
    goto done;
next:
    while(flagClear())
        if(waitOn(0x11f608)){call.left=true;return;}
done:
    R(2)=call.load<uint8_t>(frame+FrameObject::kWaitResult);
    call.native(0x11f62c);
}
