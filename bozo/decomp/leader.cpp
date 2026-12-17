// The leader's readers of the story block (game-data block 3; tools/vp2_decomp_census.py), decompiled as resumable
// routines (block_lookup.h).
#include "decomp/block_lookup.h"
#include "decomp/game_data.h"

#include "bozo/ops_fpu.h"

namespace vp2s::decomp {
void linkLeaderRoutines(){}
}

namespace {
using vp2s::decomp::Call;
using vp2s::decomp::kStoryBlock;
}

namespace {
constexpr uint32_t kFieldManagerPointer=0x48e048,kPadKeyPointer=0x48e04c;   // the field manager; the keyed button
constexpr uint32_t kStepPointer=0x35ded8;   // the frame's step (float)
constexpr uint32_t kTalkWait=0x900,kTalkCount=0x7c6,kTalkTimer=0x908,kTalkShown=0x912,kTalkFlags=0x917,kTalkVoice=0x858;
constexpr uint32_t kStoryNoTalk=0x198;   // story word: nonzero, no talking
constexpr uint32_t kTalkCalls[3]={0x415890,0x415898,0x4158a4};
constexpr vp2s::decomp::Site kTalkSites[]={
    {0x415890,0x10d0f0},{0x415898,0x1010a0},{0x4158a4,0x1012b0},
    {0x4158b8,0x41b4b0,true},{0x4158e4,0x100ab0},{0x4158f4,0x3741e0,true},{0x415940,0x374400,true},
    {0x415958,0x3ed380},   // Script::condition: through the call table (an override external)
    {0x41596c,0x10c740},{0x415980,0x10c740},{0x4159a8,0x3eedf0},{0x4159d0,0},{0x4159f0,0x415310,true},
};
}

// void Leader::talk(Leader *leader) (mod003 415820), each field frame: while the talk wait (+900) is above 0 it counts
// down by the frame's step; otherwise, on the keyed talk button and unless the story forbids it (+198), the leader
// turns (41b4b0), sets 20 / 13.0 / 0 (+7C6, +908, +912), and unless a line is playing (+917 bit 0) makes the line's
// object (0x78 bytes, class 162150, started with 2), picks one of two lines by a coin (0x144 + coin, or 0x147 + coin
// once story condition 0x1bf holds), says it (3eedf0, volume 0x7f) at the leader's voice (+858), hands it to the
// field's line list (virtual +58 of [manager]+48) and marks a line playing. Then 415310 (the leader's talk update).
VP2S_RESUMABLE(0x415820,"Leader::talk",0x27bdffd0u,kTalkSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    switch(call.resumedAt){
    case 0x415820:break;
    case 0x415890:case 0x415898:case 0x4158a4:goto lookUp;
    case 0x4158b8:goto turned;
    case 0x4158e4:goto made;
    case 0x4158f4:goto built;
    case 0x415940:goto started;
    case 0x415958:goto tested;
    case 0x41596c:goto coinLate;
    case 0x415980:goto coinEarly;
    case 0x4159a8:goto said;
    case 0x4159d0:goto listed;
    case 0x4159f0:goto done;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x30);
    call.store<uint64_t>(W(29)+0x20,R(31));
    ctx->fu[0]=0;
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    ctx->fu[1]=call.load<uint32_t>(W(4)+kTalkWait);
    bozo::fcompare(ctx,bozo::ps2f::le(ctx->fu[1],ctx->fu[0]));
    R(17)=R(4);
    if(!bozo::fcond(ctx)){   // still waiting
        R(1)=0x360000;
        ctx->fu[0]=call.load<uint32_t>(kStepPointer);
        ctx->fu[0]=bozo::fsub(ctx,ctx->fu[1],ctx->fu[0]);
        call.store<uint32_t>(W(17)+kTalkWait,ctx->fu[0]);
        goto done;
    }
    R(1)=0x490000;
    R(4)=lw(kFieldManagerPointer);
    R(4)=lw(W(4)+0x10);
    R(3)=lw(kPadKeyPointer);
    R(4)=call.load<uint16_t>(W(4)+0x1c);   // the buttons pressed
    R(3)=call.load<uint16_t>(W(3)+0xa);
    R(3)=(R(3)^0x93ac)&0xffff;              // the talk button (kept xor 0x93ac)
    R(3)&=R(4);
    if(R(3)==0)goto done;
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kTalkCalls,call.resumedAt))return;
    R(3)=lw(W(2)+kStoryNoTalk);
    R(4)=R(17);
    if(R(3)!=0)goto done;
    R(5)=0;
    if(call.direct(0x41b4b0,0x4158b8))return;
turned:
    R(3)=0x14;R(2)=0x41500000;
    call.store<uint8_t>(W(17)+kTalkCount,0x14);
    call.store<uint32_t>(W(17)+kTalkTimer,0x41500000u);   // 13.0f
    call.store<uint8_t>(W(17)+kTalkShown,0);
    R(2)=call.load<uint8_t>(W(17)+kTalkFlags)&1;
    R(4)=0x78;
    if(R(2)!=0)goto update;   // a line playing
    R(5)=0;
    if(call.guest(0x100ab0,0x4158e4))return;   // new (0x78 bytes)
made:
    R(16)=R(2);
    if(R(2)==0)goto noLine;
    R(4)=R(16);
    if(call.direct(0x3741e0,0x4158f4))return;   // its base constructor
built:
    {
        R(2)=0x162150;   // its class
        R(7)=0;R(6)=Call::sx32(0xfffffffeu);
        call.store<uint32_t>(W(16),0x162150u);
        R(3)=0;
        call.store<uint32_t>(W(16)+0x5c,0);
        R(2)=Call::sx32(0xfffffffdu);
        R(8)=call.load<uint8_t>(W(16)+0x75);
        R(4)=R(16);R(5)=2;
        R(6)=(R(8)&R(6))|R(7);   // bit 0 cleared
        call.store<uint8_t>(W(16)+0x75,uint8_t(W(6)));
        R(6)=call.load<uint8_t>(W(16)+0x75);
        R(2)=(R(6)&R(2))|R(3);   // bit 1 cleared
        call.store<uint8_t>(W(16)+0x75,uint8_t(W(2)));
    }
    if(call.direct(0x374400,0x415940))return;   // started with 2
started:
noLine:
    R(1)=0x490000;
    if(R(16)==0)goto update;
    R(2)=lw(kFieldManagerPointer);
    R(4)=lw(W(2)+0x28);   // the field's script object
    R(5)=0x1bf;
    if(call.guest(0x3ed380,0x415958))return;   // Script::condition(object, 0x1bf)
tested:
    R(2)&=0xff;
    if(R(2)!=0){
        if(call.guest(0x10c740,0x41596c))return;   // a random number
    coinLate:
        R(2)&=1;
        R(8)=Call::sx32(W(2)+0x147);
    }else{
        if(call.guest(0x10c740,0x415980))return;
    coinEarly:
        R(2)&=1;
        R(8)=Call::sx32(W(2)+0x144);
    }
    R(4)=R(16);R(5)=Call::sx32(0xffffffffu);R(6)=R(17);R(7)=0;R(9)=0x7f;R(10)=0;R(11)=0;
    if(call.guest(0x3eedf0,0x4159a8))return;    // say line t0 (a decompiled routine: decomp/event_ops.txt)
said:
    R(2)=Call::sx32(W(17)+kTalkVoice);
    R(1)=0x490000;
    call.store<uint32_t>(W(16)+0x54,W(2));
    R(5)=R(16);
    R(2)=lw(kFieldManagerPointer);
    R(4)=lw(W(2)+0x48);   // the field's line list
    R(25)=lw(W(4));
    R(25)=lw(W(25)+0x58);
    R(6)=Call::sx32(0xffffffffu);
    if(call.guest(W(25),0x4159d0))return;   // its virtual +58: add the line
listed:
    R(4)=call.load<uint8_t>(W(17)+kTalkFlags);
    R(2)=Call::sx32(0xfffffffeu);R(3)=1;
    R(2)=(R(4)&R(2))|R(3);
    call.store<uint8_t>(W(17)+kTalkFlags,uint8_t(W(2)));   // a line playing
update:
    R(4)=R(17);
    if(call.direct(0x415310,0x4159f0))return;
done:
    R(31)=call.load<uint64_t>(W(29)+0x20);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x30);
}

namespace {
// The field's objects (mod003 45d2a0's `this`): the leader's place, its mode, and the objects it owns.
constexpr uint32_t kLeaderPosition=0x15d0,kLeaderAngle=0x15f0,kLeaderPitch=0x15f4,kLeaderDirection=0x15f8,kLeaderStance=0x15f9;
constexpr uint32_t kFieldMode=0x1681,kFieldFlags=0x1683;
constexpr uint32_t kOwnedFollower=0x162c,kOwnedCamera=0x1630,kOwnedA=0x1638,kOwnedB=0x163c,kOwnedEmbedded=0x1634;
constexpr uint32_t kOwnedC=0x1640,kOwnedD=0x1650,kOwnedArrayA=0x1644,kOwnedArrayB=0x164c;
// The story block keeps the leader's place for the save: position (+27C0), angle, pitch, direction, stance.
constexpr uint32_t kSavedPosition=0x27c0,kSavedAngle=0x27d4,kSavedPitch=0x27d8,kSavedDirection=0x27dd,kSavedStance=0x27de;
constexpr uint32_t kLeaveCalls[3]={0x45d2b4,0x45d2bc,0x45d2c8};
constexpr vp2s::decomp::Site kLeaveSites[]={
    {0x45d2b4,0x10d0f0},{0x45d2bc,0x1010a0},{0x45d2c8,0x1012b0},
    {0x45d31c,0x4216b0,true},{0x45d330,0x43ae50,true},{0x45d344,0x2bedb0},
    {0x45d358,0},{0x45d394,0},{0x45d3d8,0},{0x45d3fc,0},{0x45d41c,0},{0x45d43c,0},{0x45d45c,0},
    {0x45d47c,0x100be0},{0x45d4a4,0x100be0},
};
}

// void Field::leave(Field *field) (mod003 45d2a0): the leader's place kept in the story block (what a save holds:
// position, angle, pitch, direction, stance); in mode 4 the field's two managers told (4216b0(+8, 1), 43ae50(+44, 0));
// then every object the field owns deleted (virtual +10, the follower's +8 with 1 unless flag bit 0 says it is
// borrowed, the embedded one's at +78) and the two arrays freed (100be0 at -16), each pointer cleared.
VP2S_RESUMABLE(0x45d2a0,"Field::leave",0x27bdffe0u,kLeaveSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    // An owned object's delete (its virtual +10), then its pointer cleared; `at` the pointer's offset.
    auto destroy=[&](uint32_t at,uint32_t site)->bool{
        R(4)=lw(W(16)+at);
        if(R(4)==0)return false;
        R(25)=lw(W(4));
        R(25)=lw(W(25)+0x10);
        if(call.guest(W(25),site))return true;
        call.store<uint32_t>(W(16)+at,0);
        return false;
    };
    auto freeArray=[&](uint32_t at,uint32_t site)->bool{
        R(3)=lw(W(16)+at);
        if(R(3)==0)return false;
        R(4)=Call::sx32(W(3)-0x10);
        if(call.guest(0x100be0,site))return true;
        call.store<uint32_t>(W(16)+at,0);
        return false;
    };
    switch(call.resumedAt){
    case 0x45d2a0:break;
    case 0x45d2b4:case 0x45d2bc:case 0x45d2c8:goto lookUp;
    case 0x45d31c:goto toldFirst;
    case 0x45d330:goto told;
    case 0x45d344:goto cameraStopped;
    case 0x45d358:call.store<uint32_t>(W(16)+kOwnedCamera,0);goto cameraGone;
    case 0x45d394:goto followerGone;
    case 0x45d3d8:call.store<uint32_t>(W(16)+kOwnedA,0);goto aGone;
    case 0x45d3fc:call.store<uint32_t>(W(16)+kOwnedB,0);goto bGone;
    case 0x45d41c:call.store<uint32_t>(W(16)+kOwnedEmbedded,0);goto embeddedGone;
    case 0x45d43c:call.store<uint32_t>(W(16)+kOwnedC,0);goto cGone;
    case 0x45d45c:call.store<uint32_t>(W(16)+kOwnedD,0);goto dGone;
    case 0x45d47c:call.store<uint32_t>(W(16)+kOwnedArrayA,0);goto arrayAGone;
    case 0x45d4a4:call.store<uint32_t>(W(16)+kOwnedArrayB,0);goto done;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x20);
    call.store<uint64_t>(W(29)+0x10,R(31));
    call.save128(W(29),16);
    R(16)=R(4);
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kLeaveCalls,call.resumedAt))return;
    call.load128(W(16)+kLeaderPosition,3);
    call.save128(W(2)+kSavedPosition,3);
    ctx->fu[0]=call.load<uint32_t>(W(16)+kLeaderAngle);
    call.store<uint32_t>(W(2)+kSavedAngle,ctx->fu[0]);
    ctx->fu[0]=call.load<uint32_t>(W(16)+kLeaderPitch);
    call.store<uint32_t>(W(2)+kSavedPitch,ctx->fu[0]);
    R(3)=uint64_t(int64_t(int8_t(call.load<uint8_t>(W(16)+kLeaderDirection))));
    call.store<uint8_t>(W(2)+kSavedDirection,uint8_t(W(3)));
    R(3)=uint64_t(int64_t(int8_t(call.load<uint8_t>(W(16)+kLeaderStance))));
    call.store<uint8_t>(W(2)+kSavedStance,uint8_t(W(3)));
    R(4)=uint64_t(int64_t(int8_t(call.load<uint8_t>(W(16)+kFieldMode))));
    R(3)=int64_t(R(4))<4?1:0;
    R(1)=int64_t(R(4))<5?1:0;
    if(R(3)==0 && R(1)!=0){   // mode 4
        R(1)=0x490000;
        R(2)=lw(0x48e048);
        R(4)=lw(W(2)+0x8);
        R(5)=1;
        if(call.direct(0x4216b0,0x45d31c))return;
    toldFirst:
        R(1)=0x490000;
        R(2)=lw(0x48e048);
        R(4)=lw(W(2)+0x44);
        R(5)=0;
        if(call.direct(0x43ae50,0x45d330))return;
    }
told:
    R(4)=lw(W(16)+kOwnedCamera);
    if(R(4)!=0){
        if(call.guest(0x2bedb0,0x45d344))return;
    cameraStopped:   // deleted without a second test, as the original
        R(4)=lw(W(16)+kOwnedCamera);
        R(25)=lw(W(4));
        R(25)=lw(W(25)+0x10);
        if(call.guest(W(25),0x45d358))return;
        call.store<uint32_t>(W(16)+kOwnedCamera,0);
    }
cameraGone:
    R(3)=call.load<uint8_t>(W(16)+kFieldFlags)&1;
    if(R(3)==0){
        R(4)=lw(W(16)+kOwnedFollower);
        if(R(4)!=0){
            R(25)=lw(W(4)+4);
            R(25)=lw(W(25)+8);
            R(5)=1;
            if(call.guest(W(25),0x45d394))return;   // the follower's virtual +8 (1: delete)
        followerGone:
            call.store<uint32_t>(W(16)+kOwnedFollower,0);
        }
    }
    call.store<uint32_t>(W(16)+kOwnedFollower,0);
    R(5)=call.load<uint8_t>(W(16)+kFieldFlags);
    R(4)=0;
    R(3)=(R(5)&Call::sx32(0xfffffffeu))|R(4);   // flag bit 0 cleared
    call.store<uint8_t>(W(16)+kFieldFlags,uint8_t(W(3)));
    if(destroy(kOwnedA,0x45d3d8))return;
aGone:
    if(destroy(kOwnedB,0x45d3fc))return;
bGone:
    R(3)=lw(W(16)+kOwnedEmbedded);
    if(R(3)!=0){
        R(25)=lw(W(3)+0x78);
        R(25)=lw(W(25)+0x10);
        R(4)=Call::sx32(W(3)+0x78);
        if(call.guest(W(25),0x45d41c))return;
        call.store<uint32_t>(W(16)+kOwnedEmbedded,0);
    }
embeddedGone:
    if(destroy(kOwnedC,0x45d43c))return;
cGone:
    if(destroy(kOwnedD,0x45d45c))return;
dGone:
    if(freeArray(kOwnedArrayA,0x45d47c))return;
arrayAGone:
    if(freeArray(kOwnedArrayB,0x45d4a4))return;
done:
    R(31)=call.load<uint64_t>(W(29)+0x10);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x20);
}
