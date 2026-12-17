// The battle's readers of the game-data blocks (block 5: the battle record; tools/vp2_decomp_census.py), decompiled
// as resumable routines (block_lookup.h).
#include "decomp/block_lookup.h"

#include "bozo/ops_fpu.h"

namespace vp2s::decomp {
void linkBattleBlockRoutines(){}
}

namespace {
using vp2s::decomp::Call;

constexpr uint32_t kBattleRecordBlock=5;
constexpr uint32_t kBattleSystemPointer=0x36d880;   // mod027: the battle system ([..]+68 its state, +30 the step)
constexpr uint32_t kSystemState=0x68,kSystemStep=0x30,kStatePhase=0x4c,kStateFlags=0x4d,kStatePaused=0x08;
constexpr uint32_t kRecordTimer=0x190,kTimerStep=0xe8;   // the battle record's timer object, its step
// The countdown's fields in its owner: the time left (+22C, float), done (+4F3), armed (+4F4), started (+4F5).
constexpr uint32_t kLeft=0x22c,kDone=0x4f3,kArmed=0x4f4,kStarted=0x4f5;
constexpr uint32_t kTimerStart=0x307740,kPlaySound=0x505a10;
constexpr uint32_t kCountdownCalls[3]={0x3c0480,0x3c0488,0x3c0494};
constexpr vp2s::decomp::Site kCountdownSites[]={
    {0x3c0480,0x10d0f0},{0x3c0488,0x1010a0},{0x3c0494,0x1012b0},
    {0x3c04f8,0x307740},   // the timer's start (29 s)
    {0x3c054c,0x505a10,true},   // the sound
};
}

// void Battle::countdown(Owner *owner) (mod028 3c0460), once a battle frame until done: the battle record's timer
// object gets the frame's step (0 while the battle is paused); once armed (+4F4), the first frame starts the timer
// (29 s), sets 25 s left, the phase to 2 and plays sound 0x1e0; then the step counts the time left down, done at 0.
VP2S_RESUMABLE(0x3c0460,"Battle::countdown",0x27bdffe0u,kCountdownSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    auto system=[&]{R(1)=0x370000;return lw(kBattleSystemPointer);};
    switch(call.resumedAt){
    case 0x3c0460:break;
    case 0x3c0480:case 0x3c0488:case 0x3c0494:goto lookUp;
    case 0x3c04f8:goto started;
    case 0x3c054c:goto played;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x20);
    call.store<uint64_t>(W(29)+0x10,R(31));
    call.save128(W(29),16);
    R(3)=call.load<uint8_t>(W(4)+kDone);
    R(16)=R(4);
    if(R(3)!=0)goto done;
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kBattleRecordBlock,kCountdownCalls,call.resumedAt))return;
    R(4)=system();
    R(3)=lw(W(4)+kSystemState);
    R(3)=call.load<uint8_t>(W(3)+kStateFlags)&kStatePaused;
    if(R(3)!=0){
        R(3)=lw(W(2)+kRecordTimer);
        call.store<uint32_t>(W(3)+kTimerStep,0);
        goto done;
    }
    R(3)=lw(W(2)+kRecordTimer);
    ctx->fu[0]=call.load<uint32_t>(W(4)+kSystemStep);
    call.store<uint32_t>(W(3)+kTimerStep,ctx->fu[0]);
    R(3)=call.load<uint8_t>(W(16)+kArmed);
    if(R(3)==0)goto counting;
    R(3)=call.load<uint8_t>(W(16)+kStarted);
    if(R(3)!=0)goto counting;
    // the start: the timer for 29 s
    R(4)=lw(W(2)+kRecordTimer);
    R(2)=0x41e80000;   // 29.0f
    ctx->fu[12]=W(2);
    ctx->fu[13]=ctx->fu[12];
    if(call.guest(kTimerStart,0x3c04f8))return;
started:
    R(3)=0x41e80000;R(2)=0x40800000;   // 29.0f, 4.0f
    ctx->fu[0]=W(2);
    call.store<uint32_t>(W(16)+kLeft,W(3));
    ctx->fu[1]=W(3);
    R(1)=0x370000;
    R(5)=0x1e0;R(6)=0;
    ctx->fu[0]=bozo::fsub(ctx,ctx->fu[1],ctx->fu[0]);   // 25 s left
    R(3)=2;
    R(7)=0;R(8)=0x7f;R(9)=0x40;
    call.store<uint32_t>(W(16)+kLeft,ctx->fu[0]);
    R(2)=lw(kBattleSystemPointer);
    R(2)=lw(W(2)+kSystemState);
    call.store<uint8_t>(W(2)+kStatePhase,uint8_t(W(3)));
    R(4)=system();
    R(10)=0;
    if(call.direct(kPlaySound,0x3c054c))return;   // sound 0x1e0, volume 0x7f, pan 0x40
played:
    R(3)=1;
    call.store<uint8_t>(W(16)+kStarted,1);
counting:
    R(3)=call.load<uint8_t>(W(16)+kStarted);
    if(R(3)==0)goto done;
    R(3)=call.load<uint8_t>(W(16)+kDone);
    R(1)=0x370000;
    if(R(3)!=0)goto done;
    R(4)=lw(kBattleSystemPointer);
    R(3)=lw(W(4)+kSystemState);
    R(3)=call.load<uint8_t>(W(3)+kStateFlags)&kStatePaused;
    if(R(3)!=0)goto done;
    ctx->fu[2]=call.load<uint32_t>(W(4)+kSystemStep);
    ctx->fu[1]=call.load<uint32_t>(W(16)+kLeft);
    ctx->fu[0]=0;
    ctx->fu[1]=bozo::fsub(ctx,ctx->fu[1],ctx->fu[2]);
    bozo::fcompare(ctx,bozo::ps2f::le(ctx->fu[1],ctx->fu[0]));
    call.store<uint32_t>(W(16)+kLeft,ctx->fu[1]);
    if(bozo::fcond(ctx)){
        R(3)=1;
        call.store<uint8_t>(W(16)+kDone,1);
    }
done:
    R(31)=call.load<uint64_t>(W(29)+0x10);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x20);
}
