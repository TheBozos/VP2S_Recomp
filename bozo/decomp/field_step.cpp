// The field's frame step (mod003 3d6df0), decompiled as a resumable routine (routine.h, Kind::resumable): it decides
// how many vblanks this field update lasts and sets the frame's timestep from that; it waits for the vblank (11f5a0)
// when the field asks for more than it got, so the thread is run on at its sites. Its state between calls lives where
// the original keeps it: s0 (the vblanks asked), s1 (the field manager), s2 (the player's step object), its 0x40-byte
// frame. Every register is set as the original leaves it, at every call and native site and at its return.
//
//   void FieldManager::frameStep(FieldManager *this, int vblanks)
//
// The field manager (s1): +8 the player (+C4 its step object; +D5 bit 5), +98 the vblanks this update, +9C the field's
// own count (the rate it runs at minus one), +A0 those as a float (the update's length), +A4 the 10-update hold after
// a slow update, +A8 the speed, +DC an int8 factor, +DE bit 1 "holding", +DF bit 7 "fixed rate" (the 30-fps lock,
// tools: vp2s-game-30fps-lock).
// The field state flags (3d4fe0 on [0x48e048]): 0x10094F "no wait" (an event or menu), 0x800 "the player steps".
//
// Three ways through:
// - fixed rate (+DF bit 7, or the field flags 0x10094F, or the game-data block 3's +198 clear): the update lasts
//   +9C + 1 vblanks, no wait;
// - the field's count reached: s0 >= +9C + 1 frames already, or the hold running out: no wait, the update as long as
//   it was asked (no change);
// - else wait for the next vblank (11f5a0, then Frame::takeVblanks, its count unused): s0 becomes +9C + 1 and, when
//   the player steps and its step object says so (virtual +2C), the update lasts s0 + 1 vblanks (at most 4, at least
//   +9C + 1) and, if no hold runs, a hold of 10 updates starts.
// Then the timestep: 35DED8 = +A0 * +A8 * +DC, 35DEE8 = that / 60, and the timers' per-update count [35e170]+8E8 =
// +A0 while [35e170]+929 is set (the port's game rate scales that load: its native sites 3d6f0c, 3d7104, 3d71a4).
#include "decomp/routine.h"

#include "bozo/ops_fpu.h"

namespace vp2s::decomp {
void linkFieldRoutines(){}
}

namespace {
using vp2s::decomp::Call;

constexpr uint32_t kFieldState=0x48e048;   // mod003: the field state (a pointer; its address is 3d4fe0's object)
constexpr uint32_t kFrameObject=0x35dda0, kTimers=0x35e170;
constexpr uint32_t kStep=0x35ded8, kStepSeconds=0x35dee8;

constexpr vp2s::decomp::Site kFieldStepSites[]={
    {0x3d6e38,0x3d4fe0,true},   // FieldState::flags(0x10094F)
    {0x3d6e60,0x10d0f0},        // GameData::instance
    {0x3d6e68,0x1010a0},        // GameData::blocks
    {0x3d6e74,0x1012b0},        // BlockTable::find(3)
    {0x3d6fb0,0x11f5a0},        // the vblank wait
    {0x3d6fbc,0x11f590},        // Frame::takeVblanks
    {0x3d6ff0,0x3d4fe0,true},   // FieldState::flags(0x800)
    {0x3d7010,0},               // the step object's virtual +2C
};
}

VP2S_RESUMABLE(0x3d6df0,"FieldManager::frameStep",0x27bdffc0u,kFieldStepSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto F=[ctx](int f)->uint32_t&{return ctx->fu[f];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    auto lbu=[&call](uint32_t at)->uint64_t{return call.load<uint8_t>(at);};
    auto sx=[](uint32_t v){return Call::sx32(v);};
    auto bit=[](uint64_t byte,int b){return (byte<<(63-b))>>63;};   // dsll32 / dsrl32: one bit of a byte

    // The update lasts the field's own count: +98 = +9C + 1, +A0 = that as a float when above 0.
    auto fixedLength=[&]{
        R(4)=lw(W(17)+0x9c);
        R(3)=0x3f800000;
        F(1)=W(3);
        F(0)=W(0);
        R(3)=sx(W(4)+1);
        call.store<uint32_t>(W(17)+0x98,W(3));
        F(2)=call.load<uint32_t>(W(17)+0x9c);
        F(2)=bozo::ps2f::fromInt(F(2));
        F(1)=bozo::fadd(ctx,F(1),F(2));
        bozo::fcompare(ctx,bozo::ps2f::le(F(1),F(0)));
        if(!bozo::fcond(ctx))call.store<uint32_t>(W(17)+0xa0,F(1));
    };
    // The timestep from +A0; `native`: the port's site at the timers' count load.
    auto publishStep=[&](uint32_t native){
        R(3)=0x42700000;   // 60
        F(2)=call.load<uint32_t>(W(17)+0xa0);
        R(1)=0x360000;
        F(0)=call.load<uint32_t>(W(17)+0xa8);
        R(4)=lw(kTimers);
        F(1)=W(3);
        R(3)=uint64_t(int64_t(int8_t(call.load<uint8_t>(W(17)+0xdc))));
        F(2)=bozo::fmul(ctx,F(2),F(0));
        R(1)=0x360000;
        F(0)=W(3);
        F(0)=bozo::ps2f::fromInt(F(0));
        F(0)=bozo::fmul(ctx,F(0),F(2));
        call.store<uint32_t>(kStep,F(0));
        R(1)=0x360000;
        F(0)=bozo::fdiv(ctx,F(0),F(1));
        call.store<uint32_t>(kStepSeconds,F(0));
        R(3)=lbu(W(4)+0x929);
        if(R(3)==0){call.store<uint32_t>(W(4)+0x8e8,0);return;}
        if(!call.native(native))F(0)=call.load<uint32_t>(W(17)+0xa0);
        call.store<uint32_t>(W(4)+0x8e8,F(0));
    };

    switch(call.resumedAt){
    case 0x3d6df0:break;
    case 0x3d6e38:goto flagsTaken;
    case 0x3d6e60:goto haveGameData;
    case 0x3d6e68:goto haveBlocks;
    case 0x3d6e74:goto haveBlock;
    case 0x3d6fb0:goto waited;
    case 0x3d6fbc:goto counted;
    case 0x3d6ff0:goto stepFlagTaken;
    case 0x3d7010:goto stepAsked;
    default:std::abort();
    }

    // Its frame: ra at +30, s2 / s1 / s0 (all 128 bits) at +20 / +10 / +0.
    R(29)=sx(W(29)-0x40);
    R(1)=0x490000;
    call.store<uint64_t>(W(29)+0x30,R(31));
    call.save128(W(29)+0x20,18);
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    R(17)=R(4);   // s1: the field manager
    R(3)=lw(kFieldState);
    R(3)=bit(lbu(W(3)+0xdf),7);
    R(16)=R(5);   // s0: the vblanks asked
    if(R(3)!=0)goto fixedRate;
    R(4)=0x490000;
    R(2)=0x100000;
    R(4)=sx(W(4)+0xffffe048u);
    R(5)=R(2)|0x94f;
    if(call.direct(0x3d4fe0,0x3d6e38))return;
flagsTaken:
    R(1)=0x490000;
    if(R(2)!=0)goto fixedRate;
    R(3)=lw(kFieldState);
    R(3)=bit(lbu(W(3)+0xdf),7);
    if(R(3)!=0)goto measured;
    if(call.guest(0x10d0f0,0x3d6e60))return;
haveGameData:
    R(4)=R(2);
    if(call.guest(0x1010a0,0x3d6e68))return;
haveBlocks:
    R(4)=R(2);
    R(5)=3;
    if(call.guest(0x1012b0,0x3d6e74))return;
haveBlock:
    R(3)=lw(W(2)+0x198);
    if(R(3)==0)goto measured;

fixedRate:
    fixedLength();
    publishStep(0x3d6f0c);
    goto done;

measured:
    R(3)=lw(W(17)+0x9c);
    R(1)=int64_t(R(3))<int64_t(R(16))?1:0;
    R(6)=0;
    if(R(1)!=0){R(6)=1;goto decided;}   // already more vblanks than the field's count
    R(3)=bit(lbu(W(17)+0xde),1);
    if(R(3)==0)goto decided;
    {   // The hold: one less; run out, it ends (bit 1 cleared, +A4 = 0) and the update is as asked.
        F(2)=call.load<uint32_t>(W(17)+0xa4);
        R(3)=0x3f800000;
        F(1)=W(3);
        F(0)=W(0);
        F(1)=bozo::fsub(ctx,F(2),F(1));
        bozo::fcompare(ctx,bozo::ps2f::le(F(1),F(0)));
        call.store<uint32_t>(W(17)+0xa4,F(1));
        if(bozo::fcond(ctx)){
            R(5)=lbu(W(17)+0xde);
            R(3)=0;
            R(4)=sx(W(3)<<1);
            R(3)=sx(0xfffffffdu);
            R(3)=R(5)&R(3);
            R(3)|=R(4);
            call.store<uint8_t>(W(17)+0xde,uint8_t(W(3)));
            call.store<uint32_t>(W(17)+0xa4,F(0));
            goto decided;
        }
    }
    // Wait for the next vblank, then take the vblanks since the last update.
    R(1)=0x360000;
    R(4)=lw(kFrameObject);
    R(5)=0;
    if(call.guest(0x11f5a0,0x3d6fb0))return;
waited:
    R(1)=0x360000;
    R(4)=lw(kFrameObject);
    if(call.guest(0x11f590,0x3d6fbc))return;
counted:
    R(3)=lw(W(17)+0x9c);
    R(6)=1;
    R(16)=sx(W(3)+1);

decided:
    if(R(6)==0){
        fixedLength();
        publishStep(0x3d71a4);
        goto done;
    }
    R(2)=lw(W(17)+0x8);
    R(18)=0;
    if(R(2)!=0)R(18)=lw(W(2)+0xc4);   // s2: the player's step object
    R(4)=0x490000;
    R(4)=sx(W(4)+0xffffe048u);
    R(5)=0x800;
    if(call.direct(0x3d4fe0,0x3d6ff0))return;
stepFlagTaken:
    if(R(2)!=0)goto done;
    if(R(18)==0)goto done;
    R(25)=lw(W(18));
    R(25)=lw(W(25)+0x2c);
    R(4)=R(18);
    if(call.guest(W(25),0x3d7010))return;
stepAsked:
    if(R(2)==0)goto done;
    R(3)=lw(W(17)+0x8);
    R(3)=bit(lbu(W(3)+0xd5),5);
    if(R(3)==0)goto done;
    R(4)=lbu(W(17)+0xde);
    R(3)=bit(R(4),1);
    {
        const bool holding=R(3)!=0;
        R(3)=sx(0xfffffffdu);
        if(!holding){   // a slow update: hold for 10
            R(5)=2;
            R(4)&=R(3);
            R(4)|=R(5);
            R(3)=0x41200000;   // 10
            call.store<uint8_t>(W(17)+0xde,uint8_t(W(4)));
            call.store<uint32_t>(W(17)+0xa4,W(3));
        }
    }
    // The update's length: s0 + 1, at most 4, at least +9C + 1.
    R(4)=sx(W(16)+1);
    R(1)=int64_t(R(4))<5?1:0;
    if(R(1)==0)R(4)=sx(4);
    R(3)=lw(W(17)+0x9c);
    R(3)=sx(W(3)+1);
    R(1)=int64_t(R(4))<int64_t(R(3))?1:0;
    if(R(1)!=0)R(4)=R(3);
    F(1)=W(4);
    F(0)=W(0);
    F(1)=bozo::ps2f::fromInt(F(1));
    bozo::fcompare(ctx,bozo::ps2f::le(F(1),F(0)));
    call.store<uint32_t>(W(17)+0x98,W(3));
    if(!bozo::fcond(ctx))call.store<uint32_t>(W(17)+0xa0,F(1));
    publishStep(0x3d7104);

done:
    R(31)=call.load<uint64_t>(W(29)+0x30);
    call.load128(W(29)+0x20,18);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=sx(W(29)+0x40);
}

