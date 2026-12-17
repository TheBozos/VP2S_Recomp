// The lookup the game-data blocks' readers open with (tools/vp2_decomp_census.py lists them):
//     a0 = GameData::instance(); a0 = GameData::blocks(a0); v0 = BlockTable::find(a0, id)
// as three guest calls (each its call site's checkpoint, the thread may stop there), so a resumable reader lists the
// three return addresses as sites and runs the lookup on from the one it resumed at. The registers are left as the
// original's: a0 = the table, a1 = the id, v0 = the block (0 when absent).
#pragma once

#include "decomp/routine.h"

namespace vp2s::decomp {

constexpr uint32_t kGameDataInstance=0x10d0f0,kGameDataBlocks=0x1010a0,kBlockTableFind=0x1012b0;

// `sites`: the return addresses of the three calls; `from`: the routine's resume point (its own address, or a site).
// True when the routine must return at once (a stop or a leave in a call).
inline bool lookUpBlock(const Call &call,uint32_t id,const uint32_t (&sites)[3],uint32_t from){
    R5900Context *const ctx=call.ctx;
    const bool resumed=from==sites[0] || from==sites[1] || from==sites[2];
    if(!resumed && call.guest(kGameDataInstance,sites[0]))return true;
    if(!resumed || from==sites[0]){
        ctx->r[4].ud[0]=ctx->r[2].ud[0];
        if(call.guest(kGameDataBlocks,sites[1]))return true;
    }
    if(from!=sites[2]){
        ctx->r[4].ud[0]=ctx->r[2].ud[0];
        ctx->r[5].ud[0]=Call::sx32(id);
        if(call.guest(kBlockTableFind,sites[2]))return true;
    }
    return false;
}

}
