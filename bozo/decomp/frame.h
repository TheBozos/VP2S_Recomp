// The frame object ([0x35dda0], main image): the vblank counter the game paces its frames by, and the pad settings
// (decomp/battle.h PadConfig is a view of the same object). Its routines: decomp/frame.cpp.
#pragma once

#include "decomp/guest.h"

namespace vp2s::decomp {

// +0c the vblank flag (11f5a0 clears it, then spins until the vblank handler sets it)
// +10 vblanks since the last take (11f590)
// +2fa a byte 11f5a0 returns (meaning unknown)   +29e.. / +2a6 / +2ec.. the pad settings (PadConfig)
struct FrameObject : View {
    using View::View;
    static constexpr uint32_t kPointer=0x35dda0;
    static constexpr uint32_t kVblankFlag=0x0c,kVblanks=0x10,kWaitResult=0x2fa;
    static FrameObject of(Runtime *rt){return globalPointer<FrameObject>(rt,kPointer);}
    uint32_t vblanks()const{return word(kVblanks);}
};

}
