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
