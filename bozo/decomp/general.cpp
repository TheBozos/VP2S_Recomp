// The readers of the general record (game-data block 1; tools/vp2_decomp_census.py), decompiled as resumable
// routines (block_lookup.h).
#include "decomp/block_lookup.h"
#include "decomp/game_data.h"

namespace vp2s::decomp {
void linkGeneralRoutines(){}
}

namespace {
using vp2s::decomp::Call;

constexpr uint32_t kGeneralBlock=1;
// The general record keeps the pad configuration as halfwords, each xored with its own key.
struct KeptButton { uint16_t offset,key; };
// The configurable actions 33..59 (action - 33): the halfword whose button it is, and whether the action is the
// button's second code (+0x11 instead of +1). {0,0}: no button (4..6).
struct ActionButton { KeptButton button; bool second; };
constexpr ActionButton kActionButtons[27]={
    {{0x14,0x75fa},false},{{0x16,0x5643},false},{{0x14,0x75fa},true},{{0x16,0x5643},true},
    {{0,0},false},{{0,0},false},{{0,0},false},
    {{0x0e,0x1806},false},{{0x0a,0x93ac},false},{{0x0c,0xa5b5},false},{{0x10,0x0f47},false},
    {{0x0e,0x1806},true},{{0x0a,0x93ac},true},{{0x0c,0xa5b5},true},{{0x10,0x0f47},true},
    {{0x12,0x63af},false},{{0x12,0x63af},true},
    {{0xd8,0x25d2},false},{{0xda,0x095b},false},{{0xd8,0x25d2},true},{{0xda,0x095b},true},
    {{0xdc,0x65b8},false},{{0xde,0x1384},false},{{0xe0,0xd80a},false},{{0xe2,0x98a5},false},
    {{0xe4,0x3ace},false},{{0xe6,0xb4f9},false},
};
constexpr uint32_t kActionJumps=0x357c40;
constexpr uint32_t kPadButtons=0x314760,kPadButtonCount=16;   // the 16 pad bits in the game's order
constexpr uint32_t kButtonCalls[3]={0x2f29a8,0x2f29b0,0x2f29bc};
constexpr vp2s::decomp::Site kButtonSites[]={
    {0x2f29a8,0x10d0f0},{0x2f29b0,0x1010a0},{0x2f29bc,0x1012b0},{0x2f2bc0,0},
};
}

// int Pad::actionCode(int action) (mod001 2f2970): a code below 33 is itself; an action 33..59 the code of the
// button the general record assigns it: 1 + the button's place among the 16 pad bits (0x11 + for the second
// code), 0 for none or a button not found.
VP2S_RESUMABLE(0x2f2970,"Pad::actionCode",0x27bdffc0u,kButtonSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    switch(call.resumedAt){
    case 0x2f2970:break;
    case 0x2f29a8:case 0x2f29b0:case 0x2f29bc:goto lookUp;
    case 0x2f2bc0:goto search;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x40);
    call.store<uint64_t>(W(29)+0x30,R(31));
    call.save128(W(29)+0x20,18);
    R(18)=R(4);
    call.save128(W(29)+0x10,17);
    R(1)=int64_t(R(18))<33?1:0;
    call.save128(W(29),16);
    R(17)=0;
    if(R(1)!=0){R(17)=R(18);goto done;}
    R(16)=0;
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kGeneralBlock,kButtonCalls,call.resumedAt))return;
    {
        const uint32_t action=Call::sx32(W(18)-33);
        R(3)=action;
        R(1)=action<27?1:0;
        R(4)=0x350000;
        if(R(1)==0)goto done;
        R(4)=kActionJumps;
        R(3)=Call::sx32(call.load<uint32_t>(kActionJumps+action*4));
        const ActionButton &entry=kActionButtons[action];
        if(entry.button.key==0){goto done;}   // jumps to the end (v1 = its address)
        if(entry.second)R(16)=1;
        R(2)=(call.load<uint16_t>(W(2)+entry.button.offset)^entry.button.key)&0xffff;
        R(5)=kPadButtons;
        R(3)=R(2)&0xffff;
        R(4)=0;
    }
search:
    for(;;){
        R(2)=call.load<uint16_t>(W(5));
        if(R(2)==R(3))break;
        R(4)=Call::sx32(W(4)+1);
        R(2)=int64_t(R(4))<int64_t(kPadButtonCount)?1:0;
        R(5)=Call::sx32(W(5)+2);
        if(R(2)==0)break;
        if(call.checkpoint(32,0x2f2bc0)){call.left=true;return;}
    }
    R(1)=int64_t(R(4))<int64_t(kPadButtonCount)?1:0;
    R(3)=0x11;
    if(R(1)==0)goto done;
    R(2)=1;
    if(R(16)==0)R(3)=R(2);
    R(17)=Call::sx32(W(3)+W(4));
done:
    R(2)=R(17);
    R(31)=call.load<uint64_t>(W(29)+0x30);
    call.load128(W(29)+0x20,18);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x40);
}
