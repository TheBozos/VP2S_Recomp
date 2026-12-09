#include "native_cast.h"
#include "native_env.h"
#include "native_frame.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"
#include <stdexcept>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace vp2s {
// Battle timestep (mod027 36c9e8..36ca88): count = 11f590(the frame object) = vblanks since the last battle frame,
// clamped to 1..4 after `cvt.s.w f2, f1` at 36ca00, then dt = count * speed / 60 to 35dee8. Diagnostics only, off by
// default: VP2S_BOZO_TRACE_BATTLE_VSYNCS=1 prints each count; VP2S_BOZO_DEBUG_BATTLE_VSYNCS=n replaces it (a pacing
// experiment). The original conversion always runs after.
void nativeBattleVsyncs(R5900Context *ctx,Runtime *rt){
    uint32_t word=0;if(const auto *p=rt?rt->memory.hostPointer(0x36ca00,4):nullptr)std::memcpy(&word,p,4);
    if(!ctx || word!=0x468008a0u)return;
    static const char *trace=VP2S_ENV("VP2S_BOZO_TRACE_BATTLE_VSYNCS");static const char *force=VP2S_ENV("VP2S_BOZO_DEBUG_BATTLE_VSYNCS");
    if(trace && *trace=='1')std::fprintf(stderr,"[vp2s:battle-vsyncs] %d\n",int32_t(ctx->fu[1]));
    if(force && *force)ctx->fu[1]=uint32_t(std::atoi(force));
}
// The game's own 30 fps lock on the field (user's pick 2026-12-09: 60 instead). Some maps' scripts (map 472: op handler
// 3acf00 -> 3ac860 mode 3|0x20 -> 3d4f60) set bit 7 of the field manager's byte +DF; the field loop (mod003 3d9540)
// then waits +98 = +9C + 1 vblanks a frame (+9C = 1: two, 30 pictures a second) and 3d6df0 steps the game by +A0 =
// 1 + 9C refreshes. Cleared here with +9C back to 0, the field is as on any other map: one vblank a frame, a step of
// one, the game's own adaptive skip (3d6df0) still there for a frame that runs over. Applied at the frame wait, before
// 3d6df0 recomputes +98/+A0 in the same frame. VP2S_BOZO_KEEP_30FPS=1 keeps the PS2's lock (PCSX2 comparisons).
static void unlockFieldRate(Runtime *rt){
    static const bool keep=[]{const char *v=VP2S_ENV("VP2S_BOZO_KEEP_30FPS");return v && *v=='1';}();
    if(keep)return;
    const auto word=[&](uint32_t at){const auto *p=rt->memory.hostPointer(at,4);uint32_t v=0;if(p)std::memcpy(&v,p,4);return v;};
    // mod003 (the field engine) resident: its lock setter's store (sb v1, 0xDF(a3)) and the loop's second wait (jal 11f5a0).
    if(word(0x3d4f80)!=0xa0e300dfu || word(0x3d957c)!=0x0c047d68u)return;
    const uint32_t field=word(0x48e048);
    auto *flags=field?rt->memory.hostPointer(field+0xdf,1):nullptr;
    if(!flags || !(*flags&0x80u))return;
    auto *skip=rt->memory.hostPointer(field+0x9c,4);
    if(!skip)return;
    *flags&=0x7fu;std::memset(skip,0,4);
    static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_FIELD_RATE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:field-rate] map %u: the game's 30 fps lock cleared (field %x)\n",word(0x58c60c),field);
}
bool nativeFrameInput(uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc){
    if(pc==0x11f62c){
        if(!ctx || !rt || !rt->port)throw std::runtime_error("native game frame boundary requires its port host");
        // The original wait has completed and produced its return value.
        // Its query-only branch bypasses this site. Preserve all game state.
        unlockFieldRate(rt);
        bozo::port::frameEnd(rt,ctx);return true;
    }
    if(pc!=0x11fb50)return false;
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    if(!ctx || !d || !d->kernel().field())throw std::runtime_error("native frame phase requires a booted clock");
    if(VP2S_ENV("VP2S_BOZO_TRACE_FRAME")){
        static unsigned traced=0;
        if(traced++<12){const auto object=ctx->r[4].uw[0];uint32_t counters[3]={};
            for(unsigned i=0;i<3;++i)if(const auto *p=rt->memory.hostPointer(object+(i==2?0x300:0xc+i*4),4))std::memcpy(&counters[i],p,4);
            std::fprintf(stderr,"[vp2s:frame-input] object=%x wait=%u total=%u callbacks=%u native=%u\n",object,counters[0],counters[1],counters[2],d->kernel().vblankCount());
        }
    }
    // Logical parity from the native scheduler, directly. The original GS
    // load and >>13 extraction are gone; no CSR value/address is supplied.
    ctx->r[2].ud[0]=d->kernel().vblankCount()&1u;
    return true;
}
}
