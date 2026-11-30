#pragma once
// Scene effect 1545f0 (scene +4440, constructor mod001 2369d0): the afterimage trail of a battle spell cast.
// mod028 sets +96 for about 45 frames per cast (4e5884; 418084 clears it); while it is set the builder 2350a0
// writes a VIF1 DIRECT packet into its writer (+12c) and the enqueue 235070 queues the job (+90, start
// 235000). Per frame the packet:
//   1. draws the 2^+9b x 2^+9c image (256 x 128, FBP 1ed) onto itself with RGBAQ alpha `decay` and ALPHA 0x44:
//      the colour stays, the image's alpha is scaled by decay / 0x80;
//   2. shrinks the frame (TBP 1760, 576 x 416) into it in 18 strips with TEST ATST LESS 0x80 on the frame's
//      alpha and ALPHA 0x29 (FIX `gain`): colour = frame + old * gain / 0x80, alpha = the frame's;
//   3. draws the image back over the frame with RGBAQ alpha `opacity`, ALPHA 0x44, ATST GREATER 0 and
//      DATE / DATM 1: only frame pixels whose alpha is >= 0x80 change.
// On the GS every scene draw sets FBA (alpha >= 0x80), the cast's particles included: a PCSX2 GS dump of a
// battle 0x8f Heal cast (2026-11-30, started by a pnach) writes FBA_1 = 0 only for the frame clear and the
// trail's own passes, and its trail image stays empty: the frame is unchanged. The host keeps the frame's GS
// alpha in an image of its own (0x80 everywhere) and runs the three passes on it, with the same result.
// (Mirroring the particles' own alpha into it, as first ported, drew their quads' outlines as afterimages.)
#include "bozo/runtime.h"
#include <cstdint>
#include <optional>
namespace vp2s {
struct NativeTrail {
    uint32_t object=0;
    uint32_t width=0,height=0;           // the trail image (2^+9b x 2^+9c)
    uint32_t frameWidth=0,frameHeight=0; // the frame it reads and draws over (SCISSOR of pass 3)
    uint8_t decay=0,gain=0,opacity=0;    // pass 1 RGBAQ alpha, pass 2 ALPHA FIX, pass 3 RGBAQ alpha (0x80 is 1.0)
    bool clear=false;                    // a cast's first frame: pass 1 clears the image instead (decay unused)
};
// Reads the packet the builder wrote (writer +12c, its buffer + 0x40); throws on any other layout.
NativeTrail nativeTrail(Runtime *,uint32_t object);
class TrailOwner {
public:
    virtual ~TrailOwner()=default;
    virtual void drawNativeTrail(const NativeTrail &)=0;
};
// The enqueue 235070 at 235088 (a0 = the object), before its patched call: the kernel makes that call
// the job's completion 235050 instead of the VIF1 queue 201f20; this site draws the trail natively.
std::optional<bool> nativeTrailInstruction(R5900Context *,Runtime *,uint32_t pc);
}
