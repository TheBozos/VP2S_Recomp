#include "decomp/port_wraps.h"
#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_cheats.h"
#include "native_env.h"
#include "native_frame.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"
#include <atomic>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace vp2s {
// Battle timestep (mod027 36c9e8..36ca88): count = 11f590(the frame object) = vblanks since the last battle frame,
// clamped to 1..4 after `cvt.s.w f2, f1` at 36ca00, then dt = count * speed / 60 to 35dee8. Diagnostics only, off by
// default: VP2S_BOZO_TRACE_BATTLE_VSYNCS=1 prints each count; VP2S_BOZO_DEBUG_BATTLE_VSYNCS=n replaces it (a pacing
// experiment). The original conversion always runs after.
void nativeBattleVsyncs(R5900Context *ctx,Runtime *rt){
    uint32_t word=0;if(const auto *p=rt?vp2s::guestBytes(rt,0x36ca00,4):nullptr)std::memcpy(&word,p,4);
    if(!ctx || word!=0x468008a0u)return;
    static const char *trace=VP2S_ENV("VP2S_BOZO_TRACE_BATTLE_VSYNCS");static const char *force=VP2S_ENV("VP2S_BOZO_DEBUG_BATTLE_VSYNCS");
    if(trace && *trace=='1')std::fprintf(stderr,"[vp2s:battle-vsyncs] %d\n",int32_t(ctx->fu[1]));
    if(force && *force)ctx->fu[1]=uint32_t(std::atoi(force));
}
// The game's own 30 fps lock on the field (user's pick 2026-12-09: 60 instead). Some maps' scripts (map 472: op handler
// 3acf00 -> 3ac860 mode 3|0x20 -> 3d4f60) set bit 7 of the field manager's byte +DF; the field loop (mod003 3d9540)
// then waits +98 = +9C + 1 vblanks a frame (+9C = 1: two, 30 pictures a second) and 3d6df0 steps the game by +A0 =
// 1 + 9C refreshes. With +9C back to 0 the field is as on any other map: one vblank a frame, a step of one. Applied at
// the frame wait, before 3d6df0 recomputes +98/+A0 in the same frame. The bit itself stays set: it means "a cutscene is
// running", and some twenty other places read it (issue #29: 3975c8 keeps an actor who stands where there is no floor
// from falling; without the bit the barmaid of map 469 fell for a minute off camera, then back in from above). Only
// 3d6df0's own two reads see it clear (nativeGameRateInstruction), for its adaptive skip when a frame runs over.
// VP2S_BOZO_KEEP_30FPS=1 keeps the PS2's lock (PCSX2 comparisons).
static bool keepFieldLock(){
    static const bool keep=[]{const char *v=VP2S_ENV("VP2S_BOZO_KEEP_30FPS");return v && *v=='1';}();
    return keep;
}
static void unlockFieldRate(Runtime *rt){
    if(keepFieldLock())return;
    const auto word=[&](uint32_t at){const auto *p=vp2s::guestBytes(rt,at,4);uint32_t v=0;if(p)std::memcpy(&v,p,4);return v;};
    // mod003 (the field engine) resident: its lock setter's store (sb v1, 0xDF(a3)) and the loop's second wait (jal 11f5a0).
    if(word(0x3d4f80)!=0xa0e300dfu || word(0x3d957c)!=0x0c047d68u)return;
    const uint32_t field=word(0x48e048);
    auto *flags=field?vp2s::guestBytes(rt,field+0xdf,1):nullptr;
    if(!flags || !(*flags&0x80u))return;
    auto *skip=vp2s::guestBytes(rt,field+0x9c,4);
    uint32_t now=0;if(skip)std::memcpy(&now,skip,4);
    if(!now)return;
    std::memset(skip,0,4);
    static const bool trace=VP2S_ENV("VP2S_BOZO_TRACE_FIELD_RATE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:field-rate] map %u: the game's 30 fps lock cleared (field %x)\n",word(0x58c60c),field);
}
// Game rate (Graphics > Game Rate; VP2S_GAME_RATE=120 for tests): 60 game updates a second as on the PS2, or 120 while
// the player is in control (walking on the field, in battle). Cutscenes, scripted scenes and map changes stay at 60:
// their actors' actions, waits and animations count updates, not time (event 533: ops 0x27 / 0xd3 wait on actions that
// take the same number of updates at either rate). The player in control = the field camera follows the leader
// (bit 0x40 of [[0x48e048]+14]+A0: set while walking, in towns and with the camp menu open, clear in every cutscene,
// tutorial window and map change seen), and not in battle or the camp menu: they count steps too (the Direct Assault
// afterimage piled up twice the copies, a digit template showed over the target, the menu cursor moved twice as fast).
// At 120 the kernel's field is 1/120 s (the vblanks the game waits for come twice as often, while the sound, the disc
// and every other clock keep the EE's real time), the window paces 120 frames a second, and each update moves the world
// half as far:
// - the field (mod003 3d6df0): step 35ded8 = +DC * +A0 * +A8 of the field manager [0x48e048], 35dee8 = that / 60: +A8
//   halved;
// - [35e170]+8E8, the "fields this update" count text delays, fades and other timers count down by: halved where it is
//   set (nativeGameRateInstruction);
// - battle (mod027 36c9e8..36ca88): step 35ded8 = vblanks since the last frame (1..4) * +60 of [[0x36d880]+68], / 60:
//   that count halved after its clamp, which halves the step and the per-update count it stores.
// The rate changes at a frame's end only, so a whole update runs with one field length and one set of factors.
namespace {
std::atomic<int> chosenRate{0};
std::atomic<int> runningRate{60};
std::atomic<uint32_t> siteHits{0};   // this frame: bit 0 a field site, bit 1 the battle one, bit 2 the camp menu
struct Scaled{uint32_t at=0;float own=1.f,written=0.f;bool held=false;};
// A factor the game sets itself (a value other than the one written here) is taken as its new own value.
void scaleFactor(Runtime *rt,Scaled &s,uint32_t at,float factor){
    auto *p=at?vp2s::guestBytes(rt,at,4):nullptr;if(!p){s.held=false;return;}
    float now;std::memcpy(&now,p,4);
    if(!s.held || s.at!=at || now!=s.written)s.own=now;   // the game's own value (first sight, another object, or set anew)
    s.at=at;s.held=true;s.written=s.own*factor;std::memcpy(p,&s.written,4);
}
}
// Cloth and hair (mod003 3f2840, one call per chain and update). The game only ever computes a chain with a step of two
// 1/60 s: at 30 every update (3f2f18), at 60 every second update with the step doubled (3f2d04), half of the chains on one
// update and half on the other (+60), while the update between puts the joints' poses of the last one back (3f2ec0, copies
// at +58). At 60 that trembled (issue #32): the cloth is carried stiffly with the body on one update and swings back on the
// next (the hem of Alicia's cloak), and of two strips that share a joint and take turns, one is placed from the other's
// outdated matrix (the light blue cloth at her side). The PS2 plays those cutscenes at 30. A step of one is no way out:
// the links are pulled straight and pushed out of the body once per calculation, and with a step they were never made for
// Lezard's cloak stayed bunched up in event 530. So here:
// - the calculation is the game's, step included, for all chains on the same update (its +60 set to match);
// - once the last chain of the update is done, the joints get the pose between the last calculation's and this one's
//   (one half, then the whole), one update late, and their matrices are made again (+61, +51 cleared as 1fe6d8 does).
// At 120 updates a second (step 1/2) one calculation in four, with four times the step.
// VP2S_BOZO_CHAIN_TURNS=1 keeps the game's turns (tests).
namespace {
struct ClothPose{float at[4],turn[4];};                  // a joint's +20 (position) and +30 (quaternion), in its parent
struct ClothJoint{ClothPose from;uint64_t round=0;};
std::unordered_map<uint32_t,ClothJoint> clothJoints;     // where each joint was before the round's calculation
std::vector<uint32_t> clothChains;                       // the chains of this update so far
uint64_t clothRound=0;uint32_t clothUpdate=0;int clothPart=0,clothParts=2;
struct ClothStep{bool held=false;uint32_t step=0,time=0;};
ClothStep clothStep;                                     // the globals' own values while a chain runs at 120
constexpr uint32_t kStep=0x35ded8,kFrameTime=0x35dee8;
uint32_t clothWord(Runtime *rt,uint32_t at){uint32_t v=0;if(const auto *p=rt->memory.hostPointer(at,4))std::memcpy(&v,p,4);return v;}
template<typename F> void eachClothJoint(Runtime *rt,uint32_t chain,F &&f){
    int16_t count=0;if(const auto *p=rt->memory.hostPointer(chain+0x14,2))std::memcpy(&count,p,2);
    const uint32_t links=clothWord(rt,chain+0x28);
    for(int i=0;links && i<count;++i)
        if(const uint32_t joint=clothWord(rt,links+uint32_t(i)*0xa0+4))
            if(auto *p=rt->memory.hostPointer(joint+0x20,0x42))f(joint,p,i);   // +20 pose, +50, +51, +61
}
std::optional<bool> clothTurn(R5900Context *ctx,Runtime *rt){
    static const bool turns=VP2S_ENV("VP2S_BOZO_CHAIN_TURNS")!=nullptr;
    if(turns || clothWord(rt,0x3f2ce4)!=0x8c83009cu)return false;
    const uint32_t manager=ctx->r[4].uw[0],chain=ctx->r[16].uw[0];
    if(int32_t(clothWord(rt,manager+0x9c))>0)return false;   // 30 updates a second: every chain, every update
    const uint32_t update=clothWord(rt,manager+0x94);
    auto *turn=rt->memory.hostPointer(chain+0x60,1);if(!turn)return false;
    if(clothChains.empty() || update!=clothUpdate){
        clothChains.clear();clothUpdate=update;
        clothParts=runningRate.load(std::memory_order_relaxed)/30;clothPart=int(update%uint32_t(clothParts));
        if(!clothPart){++clothRound;std::erase_if(clothJoints,[](const auto &j){return j.second.round+1<clothRound;});}
    }
    clothChains.push_back(chain);
    *turn=uint8_t((update&1u)^(clothPart?1u:0u));   // 3f2cfc: the same as the update's: calculated, else put back
    if(clothPart)return false;
    // From the chain's own copies of the last calculation (the body's animation has written the joints again since). Of
    // two strips that share a joint, the last one placed it.
    if(const uint32_t copies=clothWord(rt,chain+0x58))
        eachClothJoint(rt,chain,[&](uint32_t joint,const uint8_t *,int link){
            const auto *copy=rt->memory.hostPointer(copies+uint32_t(link)*0x20,sizeof(ClothPose));if(!copy)return;
            auto &j=clothJoints[joint];j.round=clothRound;std::memcpy(&j.from,copy,sizeof(ClothPose));});
    if(clothParts>2){   // the game doubles the step itself (3f2d18, from f20 and [35dee8]); the rest here, until clothDone
        clothStep={true,clothWord(rt,kStep),clothWord(rt,kFrameTime)};
        const float more=float(clothParts)/2.f;float f;
        std::memcpy(&f,&ctx->fu[20],4);f*=more;std::memcpy(&ctx->fu[20],&f,4);
        if(auto *p=rt->memory.hostPointer(kFrameTime,4)){std::memcpy(&f,p,4);f*=more;std::memcpy(p,&f,4);}
    }
    return false;
}
}
// After each entry of the update list (mod001 2bef20, its call returning at 2bf054): the last chain's end places them all.
// The models that follow in the list read the joints' matrices.
void nativeClothDone(R5900Context *ctx,Runtime *rt){
    if(clothStep.held){clothStep.held=false;
        if(auto *p=rt->memory.hostPointer(kStep,4))std::memcpy(p,&clothStep.step,4);
        if(auto *p=rt->memory.hostPointer(kFrameTime,4))std::memcpy(p,&clothStep.time,4);}
    if(clothChains.empty())return;
    const uint32_t list=ctx->r[16].uw[0],items=clothWord(rt,list+0x6c),count=clothWord(rt,list+0x60);
    for(uint32_t i=clothWord(rt,list+0x5c)+1;items && i<count;++i){
        const uint32_t item=clothWord(rt,items+4*i);if(!item)continue;
        const uint32_t flags=clothWord(rt,item+0xc)>>16;   // +E: active, +F: 1 skipped
        if(!(flags&0xffu) || (flags&0x100u))continue;
        if(clothWord(rt,clothWord(rt,item)+0x14)==0x3f2840u && (flags&0x400u))return;   // another chain follows
        break;
    }
    const float part=float(clothPart+1)/float(clothParts);
    std::unordered_set<uint32_t> placed;
    for(const uint32_t chain:clothChains)eachClothJoint(rt,chain,[&](uint32_t joint,uint8_t *p,int){
        if(!placed.insert(joint).second)return;
        const auto was=clothJoints.find(joint);
        if(part<1.f && was!=clothJoints.end() && was->second.round==clothRound){
            const ClothPose &a=was->second.from;ClothPose b;std::memcpy(&b,p,sizeof b);
            for(int k=0;k<3;++k)b.at[k]=a.at[k]+(b.at[k]-a.at[k])*part;
            float dot=0.f,size=0.f;for(int k=0;k<4;++k)dot+=a.turn[k]*b.turn[k];
            for(int k=0;k<4;++k){b.turn[k]=(dot<0.f?-a.turn[k]:a.turn[k])*(1.f-part)+b.turn[k]*part;size+=b.turn[k]*b.turn[k];}
            if(size>1.e-6f && size<4.f){size=std::sqrt(size);for(float &t:b.turn)t/=size;std::memcpy(p,&b,sizeof b);}
        }
        p[0x30]=1;p[0x31]=0;p[0x41]=0;});
    clothChains.clear();
}
// The loads of the field manager's +A0 that [35e170]+8E8 is set from (mod003, tools/vp2_bozo_kernel.py), and battle's
// vblank count after its 1..4 clamp (mod027 36ca38, before it is stored and multiplied into the step).
std::optional<bool> nativeGameRateInstruction(R5900Context *ctx,Runtime *rt,uint32_t pc){
    int base=-1;
    // 3d6df0: lbu v1, 0xDF(v1), the cutscene bit it picks its fixed step by (unlockFieldRate).
    if(pc==0x3d6e10 || pc==0x3d6e44){
        uint32_t word=0;if(const auto *p=vp2s::guestBytes(rt,pc,4))std::memcpy(&word,p,4);
        const auto *flags=vp2s::guestBytes(rt,ctx->r[3].uw[0]+0xdf,1);
        if(keepFieldLock() || word!=0x906300dfu || !flags)return false;
        ctx->r[3].ud[0]=*flags&0x7fu;return true;}
    if(pc==0x3f2ce4)return clothTurn(ctx,rt);
    // The debris of a falling floor (mod003 360eb0, Serdberg's ruins, issue #34): the game launches a piece without a colour,
    // and the step (360ac0) draws it once before giving it one. Not set yet: no colour, not what the heap held there.
    if(pc==0x360f54){
        uint32_t word=0;if(const auto *p=rt->memory.hostPointer(pc,4))std::memcpy(&word,p,4);
        if(word!=0xe4a00038u)return false;
        if(auto *piece=rt->memory.hostPointer(ctx->r[5].uw[0]+0x20,16))std::memset(piece,0,16);
        return false;}
    switch(pc){case 0x3d625c:base=4;break;case 0x3d6f0c:case 0x3d7104:case 0x3d71a4:base=17;break;case 0x3d94f0:base=20;break;
        case 0x36ca38:break;default:return std::nullopt;}
    siteHits.fetch_or(base<0?2u:1u,std::memory_order_relaxed);
    const float factor=60.f/float(runningRate.load(std::memory_order_relaxed));
    if(base<0){if(factor!=1.f){float f;std::memcpy(&f,&ctx->fu[2],4);f*=factor;std::memcpy(&ctx->fu[2],&f,4);}return false;}
    if(factor==1.f)return false;
    const auto *p=vp2s::guestBytes(rt,ctx->r[base].uw[0]+0xa0,4);if(!p)return false;
    float f;std::memcpy(&f,p,4);f*=factor;std::memcpy(&ctx->fu[0],&f,4);return true;   // lwc1 $f0, 0xa0(base), halved
}
// The camp menu (mod003 camp class, its step 461050 called through the vtable): its cursor repeat and animations count
// steps, so a frame it steps in is not "in control" (bit 2 of siteHits).
static void campStep(uint8_t *ram,R5900Context *c,Runtime *rt){
    const auto original=rt->functions.generated(0x461050);
    if(!original)throw std::runtime_error("native game rate: the camp step override has no generated function");
    uint32_t first=0;if(const auto *p=vp2s::guestBytes(rt,0x461050,4))std::memcpy(&first,p,4);
    if(first==0x27bdffe0u)siteHits.fetch_or(4u,std::memory_order_relaxed);
    if(vp2s::decomp::runBound(ram,c,rt,0x461050))return;   // decompiled (decomp/port_wraps.h)
    original(ram,c,rt);
}
void installGameRate(Runtime &rt){rt.functions.setOverride(0x461050,campStep);}
int gameRate(){   // VP2S_GAME_RATE (tests) over the player's choice (display.ini game_rate, Graphics > Game Rate)
    static const int env=[]{const char *v=VP2S_ENV("VP2S_GAME_RATE");return v?(std::atoi(v)==120?120:60):0;}();if(env)return env;
    const int chosen=chosenRate.load(std::memory_order_relaxed);return chosen?chosen:60;
}
void setGameRate(int rate){chosenRate.store(rate==120?120:60,std::memory_order_relaxed);}
int runningGameRate(){return runningRate.load(std::memory_order_relaxed);}
static void applyGameRate(Runtime *rt){
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);if(!d)return;
    const auto word=[&](uint32_t at){const auto *p=vp2s::guestBytes(rt,at,4);uint32_t w=0;if(p)std::memcpy(&w,p,4);return w;};
    const uint32_t hits=siteHits.exchange(0,std::memory_order_relaxed);
    const bool fieldLoaded=word(0x3d4f80)==0xa0e300dfu;
    const uint32_t manager=fieldLoaded?word(0x48e048):0,camera=manager?word(manager+0x14):0;
    const bool following=camera && (word(camera+0xa0)&0x40u);
    // An update the game's own frame skip stretches over two vblanks (3d9540's loop: +98 = 2) waits twice and comes here
    // twice, the first time before its step ran (no site): the rate it runs at is kept. Back to 60 there, that wait was
    // a long one, which made the game skip again: 45 pictures a second from one late frame to the next map, and the
    // music 8 ms late each time (issue #26).
    const bool waiting=!hits && d->kernel().field()==uint64_t(294912000ull)*1001/120000;   // the kernel's: in a save state
    const bool control=!(hits&6u) && ((hits&1u) || waiting) && following;   // battles and the camp menu stay at 60 (they count steps)
    const int rate=(onlineSession()?sessionSettings().gameRate:gameRate())==120 && control?120:60;   // online: the session's (the host's)
    static int traced=0;
    // VP2S_TRACE_GAME_RATE=1: each change of the rate, of the sites that ran or of the camera's flags.
    if(static const bool t=VP2S_ENV("VP2S_TRACE_GAME_RATE")!=nullptr;t){
        static uint64_t last=~0ull;const uint32_t flags=camera?word(camera+0xa0):0u;const uint64_t now=uint64_t(rate)<<40|uint64_t(hits)<<32|flags;
        if(now!=last){last=now;std::fprintf(stderr,"[vp2s:game-rate] vblank %llu: %d (sites %x camera %x)\n",(unsigned long long)d->kernel().vblankCount(),rate,hits,flags);}}
    runningRate.store(rate,std::memory_order_relaxed);
    const uint64_t want=uint64_t(294912000ull)*1001/(uint64_t(rate)*1000);   // the kernel's fieldCycles(rate*1000, 1001)
    if(d->kernel().field()!=want){d->kernel().fieldRate(uint32_t(rate)*1000,1001);
        if(rate==120 && !traced){traced=rate;std::fprintf(stderr,"[vp2s:game-rate] 120 updates a second while in control\n");}}
    static Scaled field;
    if(fieldLoaded){scaleFactor(rt,field,manager?manager+0xa8:0,60.f/float(rate));}else field.held=false;
}
bool nativeFrameInput(uint8_t *,R5900Context *ctx,Runtime *rt,uint32_t pc){
    if(pc==0x11f62c){
        if(!ctx || !rt || !rt->port)throw std::runtime_error("native game frame boundary requires its port host");
        // The original wait has completed and produced its return value.
        // Its query-only branch bypasses this site. Preserve all game state.
        unlockFieldRate(rt);
        applyGameRate(rt);
        bozo::port::frameEnd(rt,ctx);return true;
    }
    if(pc!=0x11fb50)return false;
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    if(!ctx || !d || !d->kernel().field())throw std::runtime_error("native frame phase requires a booted clock");
    if(VP2S_ENV("VP2S_BOZO_TRACE_FRAME")){
        static unsigned traced=0;
        if(traced++<12){const auto object=ctx->r[4].uw[0];uint32_t counters[3]={};
            for(unsigned i=0;i<3;++i)if(const auto *p=vp2s::guestBytes(rt,object+(i==2?0x300:0xc+i*4),4))std::memcpy(&counters[i],p,4);
            std::fprintf(stderr,"[vp2s:frame-input] object=%x wait=%u total=%u callbacks=%u native=%u\n",object,counters[0],counters[1],counters[2],d->kernel().vblankCount());
        }
    }
    // Logical parity from the native scheduler, directly. The original GS
    // load and >>13 extraction are gone; no CSR value/address is supplied.
    ctx->r[2].ud[0]=d->kernel().vblankCount()&1u;
    return true;
}
}
