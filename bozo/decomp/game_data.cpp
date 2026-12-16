// The game-data manager's routines (main image; decomp/game_data.h).
#include "decomp/game_data.h"
#include "decomp/routine.h"

namespace vp2s::decomp {
void linkGameDataRoutines(){}
}

// GameData *GameData::instance(): the one game-data manager, 0x1c8d00 (its block table at +a990 = 0x1d3690).
// Original: lui v0, 0x1d; jr ra; addiu v0, v0, -0x7300.
VP2S_ROUTINE(0x10d0f0,"GameData::instance",leaf,v0,0)
{
    call.ret(0x1c8d00);
}

// BlockTable *GameData::blocks(GameData *this): its block table, this + 0xa990.
// Original: ori at, zero, 0xa990; jr ra; addu v0, a0, at. Leaves at = 0xa990.
VP2S_ROUTINE(0x1010a0,"GameData::blocks",leaf,v0,0)
{
    call.ret(call.arg(0)+0xa990u);

    call.leave64(1,0xa990);   // at: the offset, as `ori` leaves it
}

// void *BlockTable::find(BlockTable *table, int id): the block whose id (+40 + 4 i) is `id`, of the 16; 0 when none.
// The original compares the loaded id, sign-extended, with all 64 bits of a1. Its loop's back edge (to 1012b8) is a
// checkpoint of 32 cycles where the thread may stop: there a2 is the next index, v0 = 1 (index < 16) and v1 the next
// slot, as below. Leaves a2 = the slot index (16 when not found) and v1 = table + 4 * index.
VP2S_ROUTINE(0x1012b0,"BlockTable::find",leaf,v0,0)
{
    const uint32_t table=call.arg(0);
    const uint64_t id=call.arg64(1);
    uint32_t index=0,slot=table;
    uint32_t block=0;
    for(;;){
        const uint64_t slotId=vp2s::decomp::Call::sx32(call.load<uint32_t>(slot+vp2s::decomp::kBlockIds));
        if(slotId==id){block=call.load<uint32_t>(table+(index<<2));break;}
        ++index;slot+=4;
        if(index>=vp2s::decomp::kBlockCount)break;
        call.leave(6,index);call.leave(2,1);call.leave(3,slot);   // the original's registers at its back edge
        if(call.checkpoint(32,0x1012b8))return;
    }
    call.ret(block);

    call.leave(6,index);   // a2: the slot index
    if(index)call.leave(3,slot);           // v1: the slot's address (addiu: sign-extended)
    else call.leave64(3,call.arg64(0));    // the first slot: v1 is a0 as it came (a 64-bit move)
}
