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

namespace {
constexpr uint32_t kRandomSeed=0x35da00;   // the game's LCG: seed * 1664525 + 1013904223 (main's random)
constexpr uint32_t kCameraManagerPointer=0x35de10,kCameraOwner=0x35de60,kSceneSlot=0x36d8d8,kSceneSource=0x35eb98;
constexpr uint32_t kRecordTimerLength=0xe0;
constexpr uint32_t kSceneCalls[3]={0x363c38,0x363c40,0x363c4c};
constexpr vp2s::decomp::Site kSceneSites[]={
    {0x363bf0,0},
    {0x363c38,0x10d0f0},{0x363c40,0x1010a0},{0x363c4c,0x1012b0},
    {0x363c64,0x100ab0},{0x363c7c,0x2092f0},{0x363c9c,0},
    {0x363d14,0x100ab0},{0x363d24,0x100ab0},{0x363d3c,0x100ab0},{0x363d4c,0x100ab0},
};
}

// BattleScene *BattleScene::BattleScene(this) (mod027 363b50): the class chain (16e110 .. 16e1b0), its fields cleared,
// 18 handles at +24..+68 set to -1, the battle record's timer length 1000, the battle camera (0x900 bytes, 2092f0 with
// [35de60]) made and handed to the camera manager (its virtual +24, and +94), two 0x20-byte buffers (+AC, +B0) made in
// an order the game's random coin picks, [35eb98] copied to 36d8d8. Returns this.
VP2S_RESUMABLE(0x363b50,"BattleScene::BattleScene",0x27bdffd0u,kSceneSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    switch(call.resumedAt){
    case 0x363b50:break;
    case 0x363bf0:goto handles;
    case 0x363c38:case 0x363c40:case 0x363c4c:goto lookUp;
    case 0x363c64:goto cameraMade;
    case 0x363c7c:goto cameraBuilt;
    case 0x363c9c:goto cameraHanded;
    case 0x363d14:call.store<uint32_t>(W(16)+0xac,W(2));goto headsSecond;
    case 0x363d24:goto headsDone;
    case 0x363d3c:call.store<uint32_t>(W(16)+0xb0,W(2));goto tailsSecond;
    case 0x363d4c:goto tailsDone;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x30);
    call.store<uint64_t>(W(29)+0x20,R(31));
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    // the constructors' chain, base first
    call.store<uint32_t>(W(4),0x16e110u);
    call.store<uint32_t>(W(4),0x16e120u);
    R(16)=R(4);
    call.store<uint32_t>(W(4)+0x4,0);
    call.store<uint32_t>(W(4)+0x8,0);
    call.store<uint32_t>(W(4),0x16e130u);
    call.store<uint8_t>(W(4)+0xe,0);
    call.store<uint8_t>(W(4)+0xf,0);
    call.store<uint32_t>(W(4)+0x10,0);
    call.store<uint32_t>(W(4),0x16e1b0u);
    call.store<uint32_t>(W(4)+0xa0,0);
    R(5)=call.load<uint16_t>(W(4)+0xaa);
    R(2)=R(5)&0xffffffffffff0001ull;   // +AA bits 1..15 cleared
    call.store<uint16_t>(W(4)+0xaa,uint16_t(W(2)));
    call.store<uint32_t>(W(4)+0x14,0);
    call.store<uint32_t>(W(4)+0x18,0);
    R(8)=Call::sx32(W(16)+0x1c);
    call.store<uint32_t>(W(8),0);
    call.store<uint32_t>(W(8)+4,0);
    R(7)=Call::sx32(W(16)+0x24);
    R(6)=0;
    R(3)=Call::sx32(0xffffffffu);
handles:
    for(;;){   // +24..+63: -1, four pairs a pass
        call.store<uint32_t>(W(7),W(3));call.store<uint32_t>(W(7)+4,W(3));
        R(6)=Call::sx32(W(6)+8);
        R(7)=Call::sx32(W(7)+8);
        R(2)=int64_t(R(6))<9?1:0;
        for(int pair=0;pair<3;++pair){
            call.store<uint32_t>(W(7),W(3));call.store<uint32_t>(W(7)+4,W(3));
            R(7)=Call::sx32(W(7)+8);
        }
        if(R(2)==0)break;
        if(call.checkpoint(32,0x363bf0)){call.left=true;return;}
    }
    call.store<uint32_t>(W(7),W(3));
    call.store<uint32_t>(W(16)+0x68,W(3));
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kBattleRecordBlock,kSceneCalls,call.resumedAt))return;
    R(2)=lw(W(2)+kRecordTimer);
    R(3)=1000;
    R(4)=0x900;R(5)=0;
    call.store<uint32_t>(W(2)+kRecordTimerLength,1000);
    if(call.guest(0x100ab0,0x363c64))return;   // new (0x900 bytes): the battle camera
cameraMade:
    R(17)=R(2);
    R(1)=0x360000;
    if(R(17)!=0){
        R(5)=lw(kCameraOwner);
        R(4)=R(17);
        if(call.guest(0x2092f0,0x363c7c))return;
    cameraBuilt:
        R(17)=R(2);
    }
    R(1)=0x360000;
    R(4)=lw(kCameraManagerPointer);
    R(5)=R(17);
    R(25)=lw(W(4)+0x10);
    R(25)=lw(W(25)+0x24);
    R(6)=Call::sx32(0xffffffffu);
    if(call.guest(W(25),0x363c9c))return;   // the camera manager's virtual +24: add it
cameraHanded:
    {
        R(1)=0x360000;
        R(3)=lw(kCameraManagerPointer);
        call.store<uint32_t>(W(3)+0x94,W(17));
        call.store<uint32_t>(W(16)+0x78,W(17));
        // the random coin: seed * 1664525 + 1013904223 (as the original's shifts and adds)
        uint64_t a0=call.load<uint32_t>(kRandomSeed),v1;
        v1=a0<<6;v1+=a0;v1<<=6;v1+=a0;v1<<=2;v1+=a0;v1<<=2;a0=v1+a0;v1=a0<<2;a0+=v1;v1=a0<<2;v1=a0+v1;
        const uint64_t seed=uint64_t(int64_t(int32_t(uint32_t(v1+0x3c6ef35fu))));
        call.store<uint32_t>(kRandomSeed,uint32_t(seed));
        R(3)=v1;R(4)=a0;
        R(2)=seed&1;
        R(4)=0x20;
    }
    if(R(2)!=0){
        R(5)=0;
        if(call.guest(0x100ab0,0x363d14))return;
        call.store<uint32_t>(W(16)+0xac,W(2));
    headsSecond:
        R(4)=0x20;R(5)=0;
        if(call.guest(0x100ab0,0x363d24))return;
    headsDone:
        call.store<uint32_t>(W(16)+0xb0,W(2));
    }else{
        R(4)=0x20;R(5)=0;
        if(call.guest(0x100ab0,0x363d3c))return;
        call.store<uint32_t>(W(16)+0xb0,W(2));
    tailsSecond:
        R(4)=0x20;R(5)=0;
        if(call.guest(0x100ab0,0x363d4c))return;
    tailsDone:
        call.store<uint32_t>(W(16)+0xac,W(2));
    }
    call.store<uint32_t>(W(16)+0x88,0);
    call.store<uint32_t>(W(16)+0x8c,0);
    R(3)=lw(kSceneSource);
    R(2)=R(16);
    R(1)=0x370000;
    call.store<uint32_t>(kSceneSlot,W(3));
    call.store<uint8_t>(W(16)+0xb4,0);
    call.store<uint8_t>(W(16)+0xb5,0);
    R(31)=call.load<uint64_t>(W(29)+0x20);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x30);
}

namespace {
constexpr uint32_t kGeneralBlock=1;
constexpr uint32_t kActorCalls[3]={0x46fdd4,0x46fddc,0x46fde8};
constexpr vp2s::decomp::Site kActorSites[]={
    {0x46fc48,0x3cdee0,true},{0x46fc88,0x3cd8d0,true},{0x46fc94,0x100af0},{0x46fcac,0x145100},
    {0x46fd54,0x4303e0,true},{0x46fdd4,0x10d0f0},{0x46fddc,0x1010a0},{0x46fde8,0x1012b0},
    {0x46fe40,0x132e40},{0x46fe4c,0x100ab0},{0x46fe64,0x132e40},{0x46fe8c,0x132e40},{0x46fe94,0x137460},
};
}

// Battle171cf0 *Battle171cf0::Battle171cf0(this) (mod028 46fc30), a battle object of class 171cf0 (its interface at
// +C0: 171d74), on its base (3cdee0, 3cd8d0 with 1): a 0x18-byte list (100af0, 145100(.., 0, 0, 8, 1)) at +128; flag
// bits cleared, +65 / +BA set; the battle state's +140 at +11C; its two colour sets from 50c130 (5 words, +13C) and
// 50c150 (4 words, +150); from the general record (block 1, kept xor): +14 ^ 75fa, +16 ^ 5643, then 1, 0x20, 0x80,
// and +DA ^ 095b twice (+19C .. +1A8); a cleared 0x44-byte buffer at +124; +1B8..+1C0 -1; +1C8..+1F7 -1. Returns this.
VP2S_RESUMABLE(0x46fc30,"Battle171cf0::Battle171cf0",0x27bdffa0u,kActorSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    switch(call.resumedAt){
    case 0x46fc30:break;
    case 0x46fc48:goto based;
    case 0x46fc88:goto started;
    case 0x46fc94:goto listMade;
    case 0x46fcac:goto listBuilt;
    case 0x46fd54:goto registered;
    case 0x46fdd4:case 0x46fddc:case 0x46fde8:goto lookUp;
    case 0x46fe40:goto cleared;
    case 0x46fe4c:goto bufferMade;
    case 0x46fe64:goto bufferCleared;
    case 0x46fe8c:goto handlesSet;
    case 0x46fe94:goto flushed;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x60);
    call.store<uint64_t>(W(29)+0x20,R(31));
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    R(16)=R(4);
    if(call.direct(0x3cdee0,0x46fc48))return;   // the base
based:
    R(2)=0x171cf0;R(3)=0x171d74;
    call.store<uint32_t>(W(16),0x171cf0u);
    R(4)=R(16);
    call.store<uint32_t>(W(16)+0xc0,0x171d74u);
    R(2)=0x5a80;
    call.store<uint16_t>(W(16)+0x6c,0x5a80);
    call.store<uint32_t>(W(16)+0x110,0);
    R(3)=Call::sx32(W(16)+0x118);
    call.store<uint32_t>(W(16)+0x114,0);
    R(5)=1;
    call.store<uint32_t>(W(3),0);
    if(call.direct(0x3cd8d0,0x46fc88))return;
started:
    R(4)=0x18;R(5)=0;
    if(call.guest(0x100af0,0x46fc94))return;
listMade:
    R(4)=R(2);R(5)=0;R(6)=0;R(7)=8;R(8)=1;
    if(call.guest(0x145100,0x46fcac))return;
listBuilt:
    {
        call.store<uint32_t>(W(16)+0x128,W(2));
        R(12)=0;
        call.store<uint8_t>(W(16)+0x1fc,0);
        // +1FD bits 0..3 cleared, one store each
        R(13)=call.load<uint8_t>(W(16)+0x1fd);
        R(10)=0;R(8)=0;R(6)=0;
        R(2)=1;R(1)=0x370000;R(4)=R(16);R(5)=0xe4;
        R(11)=(R(13)&Call::sx32(0xfffffffeu))|R(12);
        call.store<uint8_t>(W(16)+0x1fd,uint8_t(W(11)));
        R(11)=call.load<uint8_t>(W(16)+0x1fd);
        R(9)=(R(11)&Call::sx32(0xfffffffdu))|R(10);
        call.store<uint8_t>(W(16)+0x1fd,uint8_t(W(9)));
        R(9)=call.load<uint8_t>(W(16)+0x1fd);
        R(7)=(R(9)&Call::sx32(0xfffffffbu))|R(8);
        call.store<uint8_t>(W(16)+0x1fd,uint8_t(W(7)));
        R(7)=call.load<uint8_t>(W(16)+0x1fd);
        R(3)=(R(7)&Call::sx32(0xfffffff7u))|R(6);
        call.store<uint8_t>(W(16)+0x1fd,uint8_t(W(3)));
        call.store<uint8_t>(W(16)+0x65,1);
        call.store<uint8_t>(W(16)+0xba,1);
        for(uint32_t at:{0x120u,0x12cu,0x130u,0x134u,0x1f8u})call.store<uint32_t>(W(16)+at,0);
        R(2)=lw(kBattleSystemPointer);
        R(2)=lw(W(2)+kSystemState);
        R(2)=lw(W(2)+0x140);
        call.store<uint32_t>(W(16)+0x11c,W(2));
    }
    if(call.direct(0x4303e0,0x46fd54))return;   // registered (0xe4)
registered:
    {
        R(3)=0x50c130;R(2)=0x50c150;
        R(5)=Call::sx32(W(29)+0x40);
        call.load128(0x50c130,4);
        ctx->fu[0]=call.load<uint32_t>(0x50c130+0x10);
        call.save128(W(5),4);
        R(3)=Call::sx32(W(29)+0x30);
        call.store<uint32_t>(W(5)+0x10,ctx->fu[0]);
        for(uint32_t i=0;i<5;++i){R(4)=lw(W(29)+0x40+4*i);call.store<uint32_t>(W(16)+0x13c+4*i,W(4));}
        call.load128(0x50c150,2);
        call.save128(W(3),2);
        for(uint32_t i=0;i<4;++i){R(2)=lw(W(29)+0x30+4*i);call.store<uint32_t>(W(16)+0x150+4*i,W(2));}
        call.store<uint32_t>(W(16)+0x138,0);
    }
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kGeneralBlock,kActorCalls,call.resumedAt))return;
    {
        const uint32_t general=W(2);
        R(8)=1;R(7)=0x20;R(3)=0x80;
        R(4)=Call::sx32(W(16)+0x1ac);R(5)=0;R(6)=0xc;
        R(9)=call.load<uint16_t>(general+0x14)^0x75fa;
        call.store<uint16_t>(W(16)+0x19c,uint16_t(W(9)));
        R(9)=call.load<uint16_t>(general+0x16)^0x5643;
        call.store<uint16_t>(W(16)+0x19e,uint16_t(W(9)));
        call.store<uint16_t>(W(16)+0x1a0,1);
        call.store<uint16_t>(W(16)+0x1a2,0x20);
        call.store<uint16_t>(W(16)+0x1a4,0x80);
        R(3)=call.load<uint16_t>(general+0xda)^0x95b;
        call.store<uint16_t>(W(16)+0x1a6,uint16_t(W(3)));
        R(2)=call.load<uint16_t>(general+0xda)^0x95b;
        call.store<uint16_t>(W(16)+0x1a8,uint16_t(W(2)));
    }
    if(call.guest(0x132e40,0x46fe40))return;   // memset(+1AC, 0, 12)
cleared:
    R(4)=0x44;R(5)=0;
    if(call.guest(0x100ab0,0x46fe4c))return;   // new (0x44 bytes)
bufferMade:
    R(17)=R(2);
    R(4)=R(17);
    if(R(17)!=0){
        R(5)=0;R(6)=0x44;
        if(call.guest(0x132e40,0x46fe64))return;
    }
bufferCleared:
    call.store<uint32_t>(W(16)+0x124,W(17));
    R(5)=Call::sx32(0xffffffffu);
    R(4)=Call::sx32(W(16)+0x1c8);
    call.store<uint32_t>(W(16)+0x1b8,W(5));
    R(6)=0x30;
    call.store<uint32_t>(W(16)+0x1bc,W(5));
    call.store<uint32_t>(W(16)+0x1c0,W(5));
    call.store<uint32_t>(W(16)+0x1c4,0);
    if(call.guest(0x132e40,0x46fe8c))return;   // memset(+1C8, -1, 0x30)
handlesSet:
    R(4)=0;
    if(call.guest(0x137460,0x46fe94))return;   // the data cache's flush
flushed:
    R(2)=R(16);
    R(31)=call.load<uint64_t>(W(29)+0x20);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x60);
}

namespace {
// The battle scene's phases (+14) and counters (+1C, +20); its end hands two keyed values to the battle state.
constexpr uint32_t kScenePhase=0x14,kSceneTicks=0x1c,kSceneStage=0x20;
constexpr uint32_t kTamperWord=0x100208,kTamperExpected=0x0c04008c,kTamperArea=0x1fff000;
constexpr uint32_t kSceneTable=0x35dde8;   // [..]+10: the scene list (virtual +24 adds)
constexpr uint32_t kStepCalls[3]={0x363824,0x36382c,0x363838};
constexpr vp2s::decomp::Site kStepSites[]={
    {0x363824,0x10d0f0},{0x36382c,0x1010a0},{0x363838,0x1012b0},{0x3638b8,0x363d90,true},{0x3638c0,0x361f90,true},
    {0x3638e8,0},{0x363948,0x360270},{0x363958,0x362e00},{0x363960,0x3617f0},{0x3639d0,0x100cb0},
    {0x3639e4,0x118520},{0x363a00,0x118230},{0x363a28,0x3627f0,true},{0x363a40,0x35fea0,true},
    {0x363a50,0x3627f0,true},{0x363a90,0x100ab0},{0x363aa0,0x3c1120},{0x363abc,0},{0x363b10,0x2bedb0},{0x363b20,0},
    {0x363b30,0x360dc0,true},{0x363b38,0x360bb0,true},
};
}

// void BattleScene::step(this) (mod027 363810), once a battle frame: the battle record's timer gets the frame's step
// (0 while paused, and nothing else then). Phase 0: set up (363d90, 361f90), +1C = 1, a tamper check (the word at
// 100208 not the expected jal: 4008 bytes at 1fff000 cleared), on to 1. 1: 360270. 2: 362e00, 3617f0, on to 3.
// 3: +20 = 2 with the state's first entry (kept at +84, +B4 = 1) else 1; the loaded check (100cb0 when the state has
// no +A0, 118520 with 469538, 118230): found → 3627f0, on to 5; else on to 4. 4: 35fea0; once done 3627f0, +18 = 0,
// on to 5. Later phases end the scene once +20 >= 5 and +1C >= 3: a new 0x510-byte object (3c1120) joins the scene
// list, the state's phase = 1, the battle system's +E0 / +88 = +B0 ^ e873c9 / +AC ^ 15c97b1, 2bedb0, and the scene deletes itself
// (virtual +10). Otherwise each frame ends with 360dc0 and 360bb0.
VP2S_RESUMABLE(0x363810,"BattleScene::step",0x27bdffe0u,kStepSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    auto nextPhase=[&](uint32_t by){
        R(2)=lw(W(16)+kScenePhase);
        R(2)=Call::sx32(W(2)+by);
        call.store<uint32_t>(W(16)+kScenePhase,W(2));
    };
    switch(call.resumedAt){
    case 0x363810:break;
    case 0x363824:case 0x36382c:case 0x363838:goto lookUp;
    case 0x3638b8:goto setUp;
    case 0x3638c0:goto setUpDone;
    case 0x3638e8:goto clearing;
    case 0x363948:goto frameEnd;
    case 0x363958:goto loading;
    case 0x363960:goto loaded;
    case 0x3639d0:goto entry;
    case 0x3639e4:goto searched;
    case 0x363a00:goto found;
    case 0x363a28:goto startedFound;
    case 0x363a40:goto waited;
    case 0x363a50:goto startedWaited;
    case 0x363a90:goto made;
    case 0x363aa0:goto built;
    case 0x363abc:goto added;
    case 0x363b10:goto handed;
    case 0x363b20:goto done;
    case 0x363b30:goto frameEndSecond;
    case 0x363b38:goto done;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x20);
    call.store<uint64_t>(W(29)+0x10,R(31));
    call.save128(W(29),16);
    R(16)=R(4);
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kBattleRecordBlock,kStepCalls,call.resumedAt))return;
    R(1)=0x370000;
    R(4)=lw(kBattleSystemPointer);
    R(3)=lw(W(4)+kSystemState);
    R(3)=call.load<uint8_t>(W(3)+kStateFlags)&kStatePaused;
    if(R(3)!=0){
        R(3)=lw(W(2)+kRecordTimer);
        call.store<uint32_t>(W(3)+kTimerStep,0);
        goto done;
    }
    R(3)=lw(W(2)+kRecordTimer);
    ctx->fu[0]=call.load<uint32_t>(W(4)+kSystemStep);
    R(2)=4;
    call.store<uint32_t>(W(3)+kTimerStep,ctx->fu[0]);
    R(3)=lw(W(16)+kScenePhase);
    if(R(3)==4)goto waiting;
    R(2)=3;
    if(R(3)==3){R(2)=2;goto stage;}
    R(2)=2;
    if(R(3)==2)goto load;
    R(2)=1;
    if(R(3)==1){
        R(4)=R(16);
        if(call.guest(0x360270,0x363948))return;   // an override external (block_readers.txt)
        goto frameEnd;
    }
    if(R(3)!=0)goto ending;
    R(4)=R(16);
    if(call.direct(0x363d90,0x3638b8))return;
setUp:
    R(4)=R(16);
    if(call.direct(0x361f90,0x3638c0))return;
setUpDone:
    R(3)=1;
    R(2)=0xc040000;
    call.store<uint32_t>(W(16)+kSceneTicks,1);
    R(1)=0x100000;
    R(3)=lw(kTamperWord);
    R(2)=kTamperExpected;
    {
        const bool intact=R(3)==R(2);
        R(2)=0x1ff0000;
        if(intact)goto setUpEnd;
    }
    R(4)=0;
    R(3)=kTamperArea;
clearing:
    for(;;){
        for(uint32_t i=0;i<8;++i){
            call.store<uint32_t>(W(3)+4*i,0);
            if(i==2)R(4)=Call::sx32(W(4)+8);
            if(i==3)R(2)=int64_t(R(4))<994?1:0;
        }
        R(3)=Call::sx32(W(3)+0x20);
        if(R(2)==0)break;
        if(call.checkpoint(32,0x3638e8)){call.left=true;return;}
    }
    R(1)=kTamperArea;
    R(2)=Call::sx32(W(4)<<2);
    R(2)=Call::sx32(W(2)+W(1));
    call.store<uint32_t>(W(2),0);
    call.store<uint32_t>(W(2)+4,0);
setUpEnd:
    nextPhase(1);
    goto frameEnd;
load:
    R(4)=R(16);
    if(call.guest(0x362e00,0x363958))return;   // through the table: a decompiled routine (decomp/moved_accessors.txt)
loading:
    R(4)=R(16);
    if(call.guest(0x3617f0,0x363960))return;   // through the table: a decompiled routine (decomp/moved_accessors.txt)
loaded:
    nextPhase(1);
    goto frameEnd;
stage:
    R(1)=0x370000;
    R(2)=lw(kBattleSystemPointer);
    R(2)=lw(W(2)+kSystemState);
    R(2)=lw(W(2)+0x154);
    R(2)=lw(W(2));
    if(R(2)!=0){
        call.store<uint32_t>(W(16)+0x84,W(2));
        R(2)=1;
        call.store<uint8_t>(W(16)+0xb4,1);
        R(2)=2;
        call.store<uint32_t>(W(16)+kSceneStage,2);
    }else{
        R(2)=1;
        call.store<uint32_t>(W(16)+kSceneStage,1);
    }
    R(1)=0x370000;
    R(2)=lw(kBattleSystemPointer);
    R(2)=lw(W(2)+kSystemState);
    R(2)=lw(W(2)+0xa0);
    if(R(2)==0){
        if(call.guest(0x100cb0,0x3639d0))return;
    }
entry:
    R(4)=R(2);
    R(2)=0x460000;
    R(6)=0;
    R(5)=0x469538;
    if(call.guest(0x118520,0x3639e4))return;
searched:
    if(R(2)==0){R(2)=0;goto checked;}
    R(4)=R(2);
    if(call.guest(0x118230,0x363a00))return;
found:
    R(2)=1;
checked:
    if(R(2)==0){
        nextPhase(1);
        goto waiting;
    }
    R(4)=R(16);
    if(call.direct(0x3627f0,0x363a28))return;
startedFound:
    nextPhase(2);
    goto frameEnd;
waiting:
    R(4)=R(16);
    if(call.direct(0x35fea0,0x363a40))return;
waited:
    R(4)=R(16);
    if(R(2)==0)goto frameEnd;
    if(call.direct(0x3627f0,0x363a50))return;
startedWaited:
    call.store<uint32_t>(W(16)+0x18,0);
    nextPhase(1);
    goto frameEnd;
ending:
    R(2)=lw(W(16)+kSceneStage);
    R(2)=int64_t(R(2))<5?1:0;
    if(R(2)!=0)goto frameEnd;
    R(2)=lw(W(16)+kSceneTicks);
    R(2)=int64_t(R(2))<3?1:0;
    R(4)=0x510;
    if(R(2)!=0)goto frameEnd;
    R(5)=0;
    if(call.guest(0x100ab0,0x363a90))return;   // new (0x510 bytes)
made:
    R(4)=R(2);
    if(R(2)!=0){
        if(call.guest(0x3c1120,0x363aa0))return;
    }
built:
    R(1)=0x360000;
    R(4)=lw(kSceneTable);
    R(5)=R(2);
    R(25)=lw(W(4)+0x10);
    R(25)=lw(W(25)+0x24);
    R(6)=Call::sx32(0xffffffffu);
    if(call.guest(W(25),0x363abc))return;
added:
    R(1)=0x370000;
    R(3)=0xe80000;
    R(6)=lw(kBattleSystemPointer);
    R(2)=0x15c0000;
    R(5)=0xe873c9;
    R(7)=1;
    R(3)=0x15c97b1;
    R(4)=R(16);
    R(2)=lw(W(6)+kSystemState);
    call.store<uint8_t>(W(2)+kStatePhase,1);
    R(6)=lw(W(16)+0xb0);
    R(2)=lw(kBattleSystemPointer);
    R(5)=R(6)^R(5);
    call.store<uint32_t>(W(2)+0xe0,W(5));
    R(5)=lw(W(16)+0xac);
    R(2)=lw(kBattleSystemPointer);
    R(3)=R(5)^R(3);
    call.store<uint32_t>(W(2)+0x88,W(3));
    if(call.guest(0x2bedb0,0x363b10))return;
handed:
    R(25)=lw(W(16));
    R(25)=lw(W(25)+0x10);
    R(4)=R(16);
    if(call.guest(W(25),0x363b20))return;   // the scene's delete
    goto done;
frameEnd:
    R(4)=R(16);
    if(call.direct(0x360dc0,0x363b30))return;
frameEndSecond:
    R(4)=R(16);
    if(call.direct(0x360bb0,0x363b38))return;
done:
    R(31)=call.load<uint64_t>(W(29)+0x10);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x20);
}

namespace {
// A battle stage loader (mod003): +15 its state, +1C its parts (32 bytes each: +0 size, +4 buffer, +8 bit 0 loaded,
// +16 bit 0 skip), +2D / +2E the part count / the next part, +3C a delay, +20 its owner, +10 the object list.
constexpr uint32_t kLoaderState=0x15,kLoaderParts=0x1c,kLoaderCount=0x2d,kLoaderNext=0x2e,kLoaderDelay=0x3c;
constexpr uint32_t kRecordLoadFlag=0x1227,kFieldManager=0x48e048;
constexpr uint32_t kDiscState=0x35dd88,kDiscReader=0x35dd90;   // [..]+9183: busy; the reader's +30: busy
constexpr uint32_t kLoaderCalls[3]={0x39a914,0x39a91c,0x39a928};
constexpr vp2s::decomp::Site kLoaderSites[]={
    {0x39a914,0x10d0f0},{0x39a91c,0x1010a0},{0x39a928,0x1012b0},{0x39a96c,0x3d4fe0,true},{0x39a9a4,0x102ba0},
    {0x39aa18,0},{0x39aa38,0},{0x39aa58,0},{0x39aa80,0},{0x39aaa8,0},{0x39ab10,0x137460},{0x39ab18,0x100cb0},
    {0x39ab44,0x118320},{0x39ab88,0},{0x39abbc,0x3d4fe0,true},{0x39abf4,0x102ba0},{0x39ac44,0},
    {0x39ac70,0x39b450,true},
};
}

// void StageLoader::step(this, int hold) (mod003 39a8f0), once a frame. State 0: unless the battle record's +1227
// is 1, waits for the field manager's check (3d4fe0 with 12); with `hold` the delay is set to 10; else, once the disc
// is free, counts the delay down, then waits until no other object in the list reports kind 1 / 2 with state 2
// (virtuals +28, +20), skips parts flagged +16, and reads the next part into a fresh 2 KB-rounded buffer (118320),
// marks it loaded and tells itself (virtual +3C); with no part left the state is 2. State 1: waits on the same check.
// State 2: once the disc is free, tells the owner (+20, virtual +0C) and the state is 5. Any state other than 0 and 2
// then runs 39b450(this, hold).
VP2S_RESUMABLE(0x39a8f0,"StageLoader::step",0x27bdffb0u,kLoaderSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    auto discMarker=[&]{   // v1 = the disc state's busy byte
        R(3)=lw(kDiscState);
        R(1)=Call::sx32(W(3)+0x10000);
        R(3)=call.load<uint8_t>(W(1)-0x6e7d);
    };
    auto readerBusy=[&]{   // after 102ba0: v1 = 1 while busy
        if(R(2)!=0){R(3)=1;return;}
        R(3)=lw(kDiscReader);
        R(3)=call.load<uint8_t>(W(3)+0x30);
        R(3)=R(3)!=0?1:0;
    };
    auto virtualCall=[&](uint32_t object,uint32_t slot,uint32_t site)->bool{
        R(25)=lw(object);
        R(25)=lw(W(25)+slot);
        return call.guest(W(25),site);
    };
    switch(call.resumedAt){
    case 0x39a8f0:break;
    case 0x39a914:case 0x39a91c:case 0x39a928:goto lookUp;
    case 0x39a96c:goto checkedFirst;
    case 0x39a9a4:goto readerFirst;
    case 0x39aa18:goto scan;
    case 0x39aa38:goto kindOne;
    case 0x39aa58:goto kindTwo;
    case 0x39aa80:goto stateAsked;
    case 0x39aaa8:goto nextPart;
    case 0x39ab10:goto flushed;
    case 0x39ab18:goto allocated;
    case 0x39ab44:goto read;
    case 0x39ab88:goto done;
    case 0x39abbc:goto checkedWaiting;
    case 0x39abf4:goto readerLoaded;
    case 0x39ac44:goto ownerTold;
    case 0x39ac70:goto done;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x50);
    call.store<uint64_t>(W(29)+0x40,R(31));
    call.save128(W(29)+0x30,19);
    call.save128(W(29)+0x20,18);
    R(19)=R(4);
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    R(16)=R(5);
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kBattleRecordBlock,kLoaderCalls,call.resumedAt))return;
    R(5)=call.load<uint8_t>(W(19)+kLoaderState);
    R(3)=2;
    R(4)=1;
    if(R(5)==2)goto loaded;
    if(R(5)==1)goto waiting;
    if(R(5)!=0)goto tail;
    // state 0
    R(3)=call.load<uint8_t>(W(2)+kRecordLoadFlag);
    if(R(3)!=R(4)){
        R(4)=kFieldManager;
        R(5)=12;
        if(call.direct(0x3d4fe0,0x39a96c))return;
checkedFirst:
        if(R(2)!=0)goto tail;
    }
    R(1)=0x360000;
    if(R(16)!=0){
        R(3)=10;
        call.store<uint32_t>(W(19)+kLoaderDelay,10);
        goto done;
    }
    discMarker();
    if(R(3)==0){
        R(1)=0x360000;
        R(4)=lw(kDiscReader);
        if(call.guest(0x102ba0,0x39a9a4))return;
readerFirst:
        R(1)=0x360000;
        readerBusy();
    }else R(3)=1;
    if(R(3)!=0)goto done;
    R(3)=call.load<uint8_t>(W(19)+kLoaderNext);
    if(R(3)!=0)goto parts;
    R(3)=lw(W(19)+kLoaderDelay);
    if(int64_t(R(3))>0){
        R(3)=Call::sx32(W(3)-1);
        call.store<uint32_t>(W(19)+kLoaderDelay,W(3));
        goto done;
    }
    R(18)=lw(W(19)+0x10);
    if(R(18)!=0)R(18)=Call::sx32(W(18)-0x14);
    R(17)=Call::sx32(W(18)+0x14);
    R(16)=0;
scan:   // the list's other objects: any of kind 1 / 2 in state 2 holds the load
    R(17)=lw(W(17)+8);
    R(3)=Call::sx32(W(18)+0x14);
    if(R(3)==R(17)){
        if(R(16)==0)goto parts;
        goto done;
    }
    R(4)=R(17);
    if(virtualCall(W(17),0x28,0x39aa38))return;
kindOne:
    R(4)=R(2)&0xff;
    R(3)=1;
    if(R(4)!=1){
        R(4)=R(17);
        if(virtualCall(W(17),0x28,0x39aa58))return;
kindTwo:
        R(4)=R(2)&0xff;
        R(3)=2;
        if(R(4)!=2)goto scanNext;
    }
    if(R(19)==R(17))goto scanNext;
    R(4)=R(17);
    if(virtualCall(W(17),0x20,0x39aa80))return;
stateAsked:
    R(3)=2;
    if(R(2)==R(3))R(16)=1;
scanNext:
    if(call.checkpoint(32,0x39aa18)){call.left=true;return;}
    goto scan;
nextPart:   // skip the parts flagged +16
    R(3)=R(6)&0xff;
    R(4)=Call::sx32(W(3)<<5);
    R(3)=lw(W(19)+kLoaderParts);
    R(3)=Call::sx32(W(3)+W(4));
    R(3)=call.load<uint8_t>(W(3)+0x16)&1;
    if(R(3)==0)goto partChosen;
    R(3)=call.load<uint8_t>(W(19)+kLoaderNext);
    R(3)=Call::sx32(W(3)+1);
    call.store<uint8_t>(W(19)+kLoaderNext,uint8_t(W(3)));
parts:
    R(5)=call.load<uint8_t>(W(19)+kLoaderCount);
    R(6)=call.load<uint8_t>(W(19)+kLoaderNext);
    R(3)=int64_t(R(6))<int64_t(R(5))?1:0;
    if(R(3)!=0){
        if(call.checkpoint(32,0x39aaa8)){call.left=true;return;}
        goto nextPart;
    }
partChosen:
    R(3)=int64_t(R(6))<int64_t(R(5))?1:0;
    {
        const bool more=R(3)!=0;
        R(3)=2;
        if(!more){
            call.store<uint8_t>(W(19)+kLoaderState,2);
            goto done;
        }
    }
    R(4)=0;
    if(call.guest(0x137460,0x39ab10))return;   // the data cache's flush
flushed:
    if(call.guest(0x100cb0,0x39ab18))return;
allocated:
    R(7)=call.load<uint8_t>(W(19)+kLoaderNext);
    R(4)=R(2);
    R(5)=lw(W(19)+kLoaderParts);
    R(3)=Call::sx32(0xfffff800u);
    R(6)=0x80;
    R(2)=Call::sx32(W(7)<<5);
    R(2)=Call::sx32(W(5)+W(2));
    R(2)=lw(W(2));
    R(2)=Call::sx32(W(2)+0x7ff);
    R(5)=R(2)&R(3);
    if(call.guest(0x118320,0x39ab44))return;   // the part's buffer (size rounded to 2 KB, 128-aligned)
read:
    if(R(2)==0)goto done;
    R(7)=call.load<uint8_t>(W(19)+kLoaderNext);
    R(3)=Call::sx32(0xfffffffeu);
    R(6)=lw(W(19)+kLoaderParts);
    R(5)=0;
    R(7)=Call::sx32(W(7)<<5);
    R(6)=Call::sx32(W(6)+W(7));
    call.store<uint32_t>(W(6)+4,W(2));
    R(2)=call.load<uint8_t>(W(6)+8);
    R(2)=(R(2)&R(3))|R(5);
    call.store<uint8_t>(W(6)+8,uint8_t(W(2)));
    R(4)=R(19);
    if(virtualCall(W(19),0x3c,0x39ab88))return;
    goto done;
waiting:   // state 1
    R(3)=call.load<uint8_t>(W(2)+kRecordLoadFlag);
    if(R(3)==R(4))goto tail;
    R(4)=kFieldManager;
    R(5)=12;
    if(call.direct(0x3d4fe0,0x39abbc))return;
checkedWaiting:
    if(R(2)==0)goto tail;
    goto done;
loaded:   // state 2
    R(1)=0x360000;
    discMarker();
    R(1)=0x360000;
    if(R(3)==0){
        R(4)=lw(kDiscReader);
        if(call.guest(0x102ba0,0x39abf4))return;
readerLoaded:
        R(1)=0x360000;
        readerBusy();
    }else R(3)=1;
    if(R(3)!=0)goto done;
    R(4)=lw(W(19)+0x20);
    if(R(4)!=0){
        R(5)=R(19);
        if(virtualCall(W(4),0x0c,0x39ac44))return;
    }
ownerTold:
    R(3)=5;
    call.store<uint8_t>(W(19)+kLoaderState,5);
tail:
    R(4)=call.load<uint8_t>(W(19)+kLoaderState);
    R(3)=2;
    if(R(4)==0||R(4)==2)goto done;
    R(4)=R(19);
    R(5)=R(16);
    if(call.direct(0x39b450,0x39ac70))return;
done:
    R(31)=call.load<uint64_t>(W(29)+0x40);
    call.load128(W(29)+0x30,19);
    call.load128(W(29)+0x20,18);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x50);
}
