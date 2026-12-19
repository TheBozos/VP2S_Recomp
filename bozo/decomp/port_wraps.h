// A port override that wraps a listed routine (does its own bookkeeping, then runs the routine): the decomp leaves
// that override in place and binds the routine's resume sites as usual; the wrapper runs the routine through
// runBound, which takes the decompiled body (or the original, decomp off or the routine skipped).
#pragma once

#include "bozo/context.h"
#include "bozo/runtime.h"

#include <cstdint>

namespace vp2s::decomp {
// The routines a port override wraps: the camp step 461050 (native_frame.cpp campStep counts its frames).
inline bool wrappedByPort(uint32_t address){return address==0x461050;}
// Runs the bound routine at `address` (ctx->pc set to it) as the decomp's own override would; false: not bound (the
// caller runs the generated function).
bool runBound(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t address);
}
