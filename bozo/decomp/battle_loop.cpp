// The battle frame loop (mod027 36c720), decompiled as a resumable routine (routine.h, Kind::resumable): it runs one
// battle frame per pass until the battle's phase reaches 8, and its callees stop (the frame's flip and vblank wait),
// so the thread is run on at its sites. Its state between calls lives where the original keeps it: s0 (the battle),
// f20 (the zoom being set), its 0x30-byte frame. Every register is set as the original leaves it, at every call and
// native site and at its return.
//
// What a frame does:
// - the phase byte (+4C of the battle state [kBattleSystem]+68) and its flags: +4D = +4E, less bit 4 unless the phase
//   is 3;
// - the zoom (+24 of the battle system): flags 9 pull it in (zoom - 134.6 * step, at least 83.8), else it goes out
//   (zoom + 329.5 * step, at most 1993.1); a change sets the camera's projection (10e030: screen distance 482.1);
// - the frame counter (+4 of [system+80], kept xor 0x3505e47b) is reported (114550) and counted;
// - the world (29c990), the scene draw list (221780), the camera view matrix (camera +330 x +2F0, also transposed to
//   the battle's +18 matrix), the step object's virtual +20, the data cache flush (137460), the frame's display
//   (120480), the battle report (113cb0);
// - the timestep: T0 cleared, then the vblanks since the last frame (Frame::takeVblanks), clamped to 1..4, are the
//   step (+30, [35e170]+8E8); step * speed (+60 of the state) to +2C and 35DED8, and / 60 to 35DEE8.
//
// The port's native sites inside it run at the same points: the view-matrix product (36c8d0..36c93c, VU0), T0's clear
// (36c9e0), the vblank count (36ca00, nativeBattleVsyncs), and the game rate's scale of the clamped count (36ca38).
#include "decomp/routine.h"

#include "bozo/ops_fpu.h"
#include "bozo/ops_mmi.h"
#include "bozo/ops_vu0.h"

namespace vp2s::decomp {
void linkBattleRoutines(){}
}

namespace {
using vp2s::decomp::Call;

constexpr uint32_t kBattleSystem=0x36d880;   // mod027: the battle system
constexpr uint32_t kCameraManager=0x35de10, kCamera=0x94;   // its camera (0 when none)
constexpr uint32_t kProjection=0x35ddb0, kReporter=0x35dd78, kSceneList=0x35ddf8, kStepObject=0x35dde8;
constexpr uint32_t kDisplay=0x35dda8, kFrameObject=0x35dda0, kTimers=0x35e170;
constexpr uint32_t kStep=0x35ded8, kStepSeconds=0x35dee8;
constexpr uint64_t kCounterKey=0x3505e47b;

// Where the thread runs it on: the loop's head (its back edge's checkpoint) and each call's return.
constexpr vp2s::decomp::Site kFrameLoopSites[]={
    {0x36c738,0},
    {0x36c83c,0x10e030},   // the camera's projection
    {0x36c874,0x114550},   // the frame counter report
    {0x36c8a4,0x29c990},   // the world
    {0x36c8b0,0x221780},   // the scene draw list
    {0x36c9a0,0},          // the step object's virtual +20
    {0x36c9a8,0x137460},   // FlushCache(0)
    {0x36c9b4,0x120480},   // the display
    {0x36c9dc,0x113cb0},   // the battle report
    {0x36c9f0,0x11f590},   // Frame::takeVblanks
};
}

VP2S_RESUMABLE(0x36c720,"Battle::frameLoop",0x27bdffd0u,kFrameLoopSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto F=[ctx](int f)->uint32_t&{return ctx->fu[f];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    auto lbu=[&call](uint32_t at)->uint64_t{return call.load<uint8_t>(at);};
    auto sx=[](uint32_t v){return Call::sx32(v);};
    // A native site: the port's handler, else the original's instruction.
    auto site=[&call](uint32_t pc,auto &&instruction){if(!call.native(pc))instruction();};

    switch(call.resumedAt){
    case 0x36c720:break;
    case 0x36c738:goto frame;
    case 0x36c83c:goto projected;
    case 0x36c874:goto reported;
    case 0x36c8a4:goto worldDone;
    case 0x36c8b0:goto listed;
    case 0x36c9a0:goto stepped;
    case 0x36c9a8:goto flushed;
    case 0x36c9b4:goto displayed;
    case 0x36c9dc:goto battleReported;
    case 0x36c9f0:goto counted;
    default:std::abort();
    }

    // Its frame: ra at +20, s0 (all 128 bits) at +10, f20 at +0.
    R(29)=sx(W(29)-0x30);
    call.store<uint64_t>(W(29)+0x20,R(31));
    call.save128(W(29)+0x10,16);
    call.store<uint32_t>(W(29),F(20));
    R(16)=R(4);   // s0: the battle

frame:
    {   // The phase's flags: +4D = +4E, less bit 4 unless the phase is 3.
        R(1)=0x370000;
        R(3)=lw(kBattleSystem);
        R(2)=3;
        R(3)=lw(W(3)+0x68);
        R(4)=lbu(W(3)+0x4e);
        R(3)=lbu(W(3)+0x4c);
        const bool phase3=R(3)==R(2);
        R(2)=R(4)&0xef;
        if(!phase3)R(4)=R(2)&0xff;
        R(1)=0x370000;
        R(3)=lw(kBattleSystem);
        R(2)=R(4)&0xff;
        R(2)&=9;
        R(3)=lw(W(3)+0x68);
        R(1)=0x370000;
        call.store<uint8_t>(W(3)+0x4d,uint8_t(W(4)));
        R(3)=lw(kBattleSystem);
    }
    {   // The zoom: flags 9 pull it in, else it goes out, by the last step.
        const bool in=R(2)!=0;
        F(20)=call.load<uint32_t>(W(3)+0x24);
        if(in){
            F(2)=call.load<uint32_t>(W(3)+0x30);
            R(2)=0x43060000;
            R(3)=R(2)|0x999a;                       // 134.6
            F(1)=W(3);
            R(2)=0x42a70000;
            R(2)|=0x999a;                           // 83.8
            F(1)=bozo::fmul(ctx,F(1),F(2));
            F(20)=bozo::fsub(ctx,F(20),F(1));
            F(0)=W(2);
            bozo::fcompare(ctx,bozo::ps2f::lt(F(20),F(0)));
            if(bozo::fcond(ctx))F(20)=F(0);
        }else{
            R(2)=0x44f90000;
            F(2)=call.load<uint32_t>(W(3)+0x30);
            R(2)|=0x2333;                           // 1993.1
            F(0)=W(2);
            R(3)=0x43a40000;
            R(3)|=0xc000;                           // 329.5
            F(1)=W(3);
            F(1)=bozo::fmul(ctx,F(1),F(2));
            F(20)=bozo::fadd(ctx,F(20),F(1));
            bozo::fcompare(ctx,bozo::ps2f::le(F(20),F(0)));
            if(!bozo::fcond(ctx))F(20)=F(0);
        }
        R(1)=0x370000;
        R(2)=lw(kBattleSystem);
        F(0)=call.load<uint32_t>(W(2)+0x24);
        bozo::fcompare(ctx,bozo::ps2f::eq(F(20),F(0)));
        R(1)=0x360000;
        if(bozo::fcond(ctx))goto counter;
        // Changed: the camera's projection (screen distance 482.1, the zoom), then the zoom kept.
        R(2)=0x43f10000;
        R(3)=lw(kCameraManager);
        R(2)|=0xccd;
        F(12)=W(2);
        R(1)=0x360000;
        R(5)=lw(W(3)+kCamera);
        R(4)=lw(kProjection);
        F(13)=F(20);
        if(call.guest(0x10e030,0x36c83c))return;
    }
projected:
    R(1)=0x370000;
    R(2)=lw(kBattleSystem);
    call.store<uint32_t>(W(2)+0x24,F(20));

counter:
    // The frame counter (kept xor kCounterKey): reported, then counted.
    R(1)=0x370000;
    R(3)=lw(kBattleSystem);
    R(2)=0x35050000;
    R(4)=lw(W(16)+0x8);
    R(2)|=0xe47b;
    R(3)=lw(W(3)+0x80);
    R(1)=0x360000;
    R(6)=lw(kReporter);
    R(3)=lw(W(3)+0x4);
    R(5)=R(3)^R(2);
    if(call.guest(0x114550,0x36c874))return;
reported:
    R(1)=0x370000;
    R(2)=0x35050000;
    R(5)=lw(kBattleSystem);
    R(3)=R(2)|0xe47b;
    R(4)=lw(W(5)+0x80);
    R(2)=lw(W(5)+0x80);
    R(4)=lw(W(4)+0x4);
    R(4)^=R(3);
    R(4)=sx(W(4)+1);
    R(3)=R(4)^R(3);
    call.store<uint32_t>(W(2)+0x4,W(3));
    if(call.guest(0x29c990,0x36c8a4))return;
worldDone:
    R(1)=0x360000;
    R(4)=lw(kSceneList);
    if(call.guest(0x221780,0x36c8b0))return;
listed:
    // The camera's view matrix: +330 x +2F0 into the battle's +18 matrix, then that transposed in place.
    R(1)=0x360000;
    R(2)=lw(kCameraManager);
    R(2)=lw(W(2)+kCamera);
    if(R(2)!=0){
        R(4)=lw(W(16)+0x18);
        R(3)=sx(W(2)+0x330);
        R(2)=sx(W(2)+0x2f0);
        auto &vf=ctx->vu0_vf;auto &acc=ctx->vu0_acc;
        for(int i=0;i<4;++i)site(0x36c8d0+4*i,[&]{bozo::load128(call.ram,ctx,call.rt,W(3)+0x10*i,&vf[1+i]);});
        for(int i=0;i<4;++i)site(0x36c8e0+4*i,[&]{bozo::load128(call.ram,ctx,call.rt,W(2)+0x10*i,&vf[5+i]);});
        for(int i=0;i<4;++i){
            const uint32_t pc=0x36c8f0+0x10*i;
            site(pc,[&]{bozo::vu0::mul(ctx,acc,vf[5],bozo::vu0::bc(vf[1+i],0),15);});
            site(pc+4,[&]{bozo::vu0::madd(ctx,acc,acc,vf[6],bozo::vu0::bc(vf[1+i],1),15);});
            site(pc+8,[&]{bozo::vu0::madd(ctx,acc,acc,vf[7],bozo::vu0::bc(vf[1+i],2),15);});
            site(pc+12,[&]{bozo::vu0::madd(ctx,vf[1+i],acc,vf[8],bozo::vu0::bc(vf[1+i],3),15);});
        }
        for(int i=0;i<4;++i)site(0x36c930+4*i,[&]{bozo::store128(call.ram,ctx,call.rt,W(4)+0x10*i,&vf[1+i]);});
        R(3)=lw(W(16)+0x18);
        R(2)=lw(W(16)+0x18);
        auto &q=ctx->r;
        for(int i=0;i<4;++i)bozo::load128(call.ram,ctx,call.rt,W(3)+0x10*i,&q[8+i]);
        q[12]=bozo::mmi::pextlw(q[9],q[8]);
        q[13]=bozo::mmi::pextuw(q[9],q[8]);
        q[14]=bozo::mmi::pextlw(q[11],q[10]);
        q[15]=bozo::mmi::pextuw(q[11],q[10]);
        q[8]=bozo::mmi::pcpyld(q[14],q[12]);
        q[9]=bozo::mmi::pcpyud(q[12],q[14]);
        q[10]=bozo::mmi::pcpyld(q[15],q[13]);
        q[11]=bozo::mmi::pcpyud(q[13],q[15]);
        for(int i=0;i<4;++i)bozo::store128(call.ram,ctx,call.rt,W(2)+0x10*i,&q[8+i]);
    }
    // The step object's virtual +20.
    R(1)=0x360000;
    R(4)=lw(kStepObject);
    R(25)=lw(W(4)+0x10);
    R(25)=lw(W(25)+0x20);
    if(call.guest(W(25),0x36c9a0))return;
stepped:
    R(4)=0;
    if(call.guest(0x137460,0x36c9a8))return;
flushed:
    R(1)=0x360000;
    R(4)=lw(kDisplay);
    if(call.guest(0x120480,0x36c9b4))return;
displayed:
    R(1)=0x370000;
    R(2)=0x35050000;
    R(3)=lw(kBattleSystem);
    R(2)|=0xe47b;
    R(4)=lw(W(16)+0x8);
    R(6)=0;
    R(3)=lw(W(3)+0x80);
    R(3)=lw(W(3)+0x4);
    R(5)=R(3)^R(2);
    if(call.guest(0x113cb0,0x36c9dc))return;
battleReported:
    // The timestep: T0 cleared, the vblanks since the last frame clamped to 1..4.
    R(1)=0x10000000;
    site(0x36c9e0,[&]{call.store<uint32_t>(W(1),W(0));});
    R(1)=0x360000;
    R(4)=lw(kFrameObject);
    if(call.guest(0x11f590,0x36c9f0))return;
counted:
    F(1)=W(2);
    R(3)=0x3f800000;   // 1
    F(0)=W(3);
    site(0x36ca00,[&]{F(2)=bozo::ps2f::fromInt(F(1));});
    bozo::fcompare(ctx,bozo::ps2f::lt(F(2),F(0)));
    if(bozo::fcond(ctx))F(2)=F(0);
    else{
        R(3)=0x40800000;   // 4
        F(0)=W(3);
        bozo::fcompare(ctx,bozo::ps2f::le(F(2),F(0)));
        if(!bozo::fcond(ctx))F(2)=F(0);
    }
    site(0x36ca38,[&]{R(1)=0x370000;});
    {   // The step: +30 and the timers' per-update count; * speed to +2C and kStep, / 60 to kStepSeconds.
        R(4)=lw(W(1)+0xffffd880u);
        R(3)=0x42700000;   // 60
        F(0)=W(3);
        call.store<uint32_t>(W(4)+0x30,F(2));
        R(1)=0x360000;
        R(3)=lw(kTimers);
        call.store<uint32_t>(W(3)+0x8e8,F(2));
        R(1)=0x370000;
        R(4)=lw(kBattleSystem);
        R(3)=lw(W(4)+0x68);
        R(1)=0x360000;
        F(1)=call.load<uint32_t>(W(3)+0x60);
        F(2)=bozo::fmul(ctx,F(2),F(1));
        F(0)=bozo::fdiv(ctx,F(2),F(0));
        call.store<uint32_t>(W(4)+0x2c,F(2));
        call.store<uint32_t>(kStep,F(2));
        R(1)=0x370000;
        R(3)=lw(kBattleSystem);
        R(1)=0x360000;
        call.store<uint32_t>(kStepSeconds,F(0));
        R(3)=lw(W(3)+0x68);
        R(3)=lbu(W(3)+0x4c);
        R(3)=int64_t(R(3))<8?1:0;
    }
    if(R(3)!=0){   // the phase below 8: the next frame
        if(call.checkpoint(32,0x36c738)){call.left=true;return;}
        goto frame;
    }

    R(31)=call.load<uint64_t>(W(29)+0x20);
    F(20)=call.load<uint32_t>(W(29));
    call.load128(W(29)+0x10,16);
    R(29)=sx(W(29)+0x30);
}

// void Battle::run(Battle *battle): the battle from start to end, reached through a pointer (the battle module's
// entry): its setup (36cac0, a call inside mod027), the frame loop above, then the battle's end (mod028 430ad0).
// s0 holds the battle across the calls; its 0x20-byte frame keeps ra (+10) and s0 (+0).
namespace {
constexpr vp2s::decomp::Site kRunSites[]={
    {0x36d424,0x36cac0,true},   // the setup
    {0x36d42c,0x36c720},        // Battle::frameLoop (through the call table in the regenerated module)
    {0x36d434,0x430ad0},        // the battle's end
};
}
VP2S_RESUMABLE(0x36d410,"Battle::run",0x27bdffe0u,kRunSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    switch(call.resumedAt){
    case 0x36d410:break;
    case 0x36d424:goto setUp;
    case 0x36d42c:goto played;
    case 0x36d434:goto ended;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x20);
    call.store<uint64_t>(W(29)+0x10,R(31));
    call.save128(W(29),16);
    R(16)=R(4);
    if(call.direct(0x36cac0,0x36d424))return;
setUp:
    R(4)=R(16);
    if(call.guest(0x36c720,0x36d42c))return;
played:
    R(4)=R(16);
    if(call.guest(0x430ad0,0x36d434))return;
ended:
    R(31)=call.load<uint64_t>(W(29)+0x10);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x20);
}
