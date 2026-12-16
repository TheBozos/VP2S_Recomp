// Co-op battle movement (native_coop.h nativeMoveInstruction): kept apart from native_coop.cpp, which the controller
// checks build alone (this file needs the sticks and the session settings).
#include "native_coop.h"
#include "native_env.h"
#include "native_cast.h"
#include "native_cheats.h"
#include "native_sticks.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/runtime_api.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <stdexcept>
#include <string>
namespace vp2s {
namespace coop {
namespace {
bool word(Runtime *rt,uint32_t at,uint32_t &v){
    const auto *p=rt->memory.hostPointer(at,4);if(!p || at<0x100000 || at>0x1fffffc)return false;std::memcpy(&v,p,4);return true;}
// The scene's running battle (class 16f7a0), as native_coop.cpp finds it.
uint32_t battle(Runtime *rt){
    uint32_t scene,object,vtable;if(!word(rt,0x1d366c,scene) || scene<0x100000 || scene>=0x2000000)return 0;
    for(uint32_t at=scene+0xc000;at<scene+0xd800;at+=4)
        if(word(rt,at,object) && object>=0x100000 && object<0x2000000 && word(rt,object,vtable) && vtable==0x16f7a0)return object;
    return 0;
}
}
namespace {
std::function<void(int,bozo::libs::PadInputState &)> padReader;
}
void setPadReader(std::function<void(int slot,bozo::libs::PadInputState &)> read){padReader=std::move(read);}
std::optional<bool> nativeMoveInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc==kFollowSite){
        // 41e330(unit, state) sets a battle unit's state; its `move s0, a1` takes the new one. The follow AI (state 2:
        // back toward the leader past a leash of about 250) never takes a guest's unit in a session: it stands (1) where
        // its player left it (user 2026-12-16: "when the host moves and the joined player doesn't, the screen should NOT
        // change one bit"; their characters walked after the host's leader). The session's player count and the
        // formation decide, so every machine does the same.
        uint32_t w=0;if(!c || !rt || !word(rt,pc,w) || w!=0x00a0802du)return false;
        uint64_t state=c->r[5].ud[0];
        if(state==2 && players()>=2)if(const uint32_t b=battle(rt)){
            uint32_t units[4]={};int members=0;
            for(uint32_t i=0;i<4;++i){if(!word(rt,b+kBattlePartyUnits+4*i,units[i]) || units[i]<0x100000 || units[i]>=0x2000000)break;++members;}
            const auto owners=partyOwners(players(),members);
            for(int i=0;i<members;++i)if(units[i]==c->r[4].uw[0] && owners[size_t(i)]){
                // Kept as it is (a stick walk, 3, goes on); one already following stands.
                const auto *now=rt->memory.hostPointer(c->r[4].uw[0]+0xb9,1);
                state=now && *now!=2?*now:1;}}
        c->r[16].ud[0]=state;return true;
    }
    if(pc==kHideSite){
        uint32_t w=0;if(!c || !rt || !word(rt,pc,w) || w!=0x0080882du)return false;
        // 489380(unit, on), a battle unit's setVisible: `move s1, a0`. When a character attacks, the game hides the party
        // members who take no part (called from 3e3860, shown again from 3e35b0): in a co-op battle they are other
        // players' characters, seen through their own cameras (user 2026-12-16: "the joined player's character disappear
        // when an other one attacks a monster"), so that hide leaves party members shown. Battle-wide hides (3cab00,
        // enemies too) stay. Every machine does the same (the session's player count, RAM).
        c->r[17].ud[0]=c->r[4].ud[0];
        const uint32_t unit=c->r[4].uw[0],ra=c->r[31].uw[0];
        if(static const bool trace=VP2S_ENV("VP2S_COOP_HIDE_TRACE");trace)
            std::fprintf(stderr,"[vp2s:coop] setVisible %x %u ra=%x\n",unit,c->r[5].uw[0]&0xff,ra);
        if(players()>=2 && ra==0x3e3860 && (c->r[5].uw[0]&0xff)==0)if(const uint32_t b=battle(rt))
            for(uint32_t i=0;i<4;++i){uint32_t u=0;if(!word(rt,b+kBattlePartyUnits+4*i,u) || u<0x100000 || u>=0x2000000)break;
                if(u==unit){c->r[5].ud[0]=1;break;}}
        return true;
    }
    if(pc==kFadeSite){
        // 489340(unit, colour), a battle unit's colour method: `lwc1 f1, c(a1)` its alpha (visible while > 0). While the
        // leader walks the game fades the other party members out (0.1 a frame) so they do not hide the leader from its
        // camera; a guest's characters are seen through their own camera and stay (user 2026-12-16: theirs vanished
        // as the host walked). Every machine does the same (the session's player count, the formation).
        uint32_t w=0;if(!c || !rt || !word(rt,pc,w) || w!=0xc4a1000cu)return false;
        const uint32_t at=c->r[5].uw[0]+0xc;float alpha=0;
        if(const auto *p=rt->memory.hostPointer(at,4))std::memcpy(&alpha,p,4);else return false;
        if(players()>=2 && alpha<1.f)if(const uint32_t b=battle(rt)){
            uint32_t units[4]={};int members=0;
            for(uint32_t i=0;i<4;++i){if(!word(rt,b+kBattlePartyUnits+4*i,units[i]) || units[i]<0x100000 || units[i]>=0x2000000)break;++members;}
            const auto owners=partyOwners(players(),members);
            for(int i=0;i<members;++i)if(units[i]==c->r[4].uw[0] && owners[size_t(i)]){
                alpha=1.f;if(auto *p=rt->memory.hostPointer(at,4))std::memcpy(p,&alpha,4);}}
        c->f[1]=alpha;return true;
    }
    if(pc!=kMoveSite)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("co-op move site has no CPU record");
    uint32_t w=0;if(!word(rt,pc,w) || w!=0x27bdff80u)return false;   // another overlay's code
    const int n=players();if(n<2 || !padReader)return false;
    const uint32_t b=battle(rt);if(!b)return false;
    uint32_t units[4]={};int members=0;
    for(uint32_t i=0;i<4;++i){if(!word(rt,b+kBattlePartyUnits+4*i,units[i]) || units[i]<0x100000 || units[i]>=0x2000000)break;++members;}
    const auto owners=partyOwners(n,members);
    // The battle's pad record (port 0) the stick step reads through 35eed0: +48 / +4c the left stick, as 11fa00 left it.
    uint32_t control=0,record=0;if(!word(rt,0x36d880,control) || !word(rt,control+0x7c,record))return false;
    auto *stick=rt->memory.hostPointer(record+0x48,8);uint32_t pad=0;if(!stick || !word(rt,0x35dda0,pad))return false;
    const auto byteAt=[&](uint32_t at){const auto *p=rt->memory.hostPointer(at,1);return p?*p:uint8_t(0);};
    const unsigned gameZone=byteAt(pad+0x2a6);
    const int chosenZone=onlineSession()?sessionSettings().deadZone:stickDeadZone();
    const unsigned zone=chosenZone==kStickDeadZoneGame?gameZone:unsigned(chosenZone*128+50)/100;
    const auto axis=[&](uint8_t raw,unsigned a){return stickAxis(raw,int8_t(byteAt(pad+a+0x2ec)),gameZone,byteAt(pad+a+0x29e),zone);};
    auto *d=nativeCast<bozo::ee::Dispatcher>(rt->services);
    if(!d)throw std::runtime_error("co-op move site has no dispatcher");
    int32_t saved[2];std::memcpy(saved,stick,8);
    static thread_local bool inside=false;if(inside)return false;   // this site's own out-calls below
    const uint32_t leader=c->r[5].uw[0];   // its only caller 3a7448 passes the leader (3a68a0: the unit whose id is the leader id)
    static const bool trace=VP2S_ENV("VP2S_COOP_MOVE_TRACE")!=nullptr;
    if(trace){std::string line;for(int i=0;i<members;++i){const auto *u=rt->memory.hostPointer(units[i],0x200);float p[3];std::memcpy(p,u+0x150,12);
            line+=std::format(" {:x}:{}({:.0f},{:.0f})",units[i],u[0xb9],p[0],p[2]);}
        static uint32_t tick=0;std::fprintf(stderr,"[vp2s:coop] tick %u%s\n",tick++,line.c_str());}
    for(int i=0;i<members;++i){
        if(!owners[size_t(i)] || units[i]==leader)continue;
        bozo::libs::PadInputState guest;padReader(slotOf(owners[size_t(i)]),guest);
        int32_t own[2]={axis(guest.lx,2),axis(guest.ly,3)};
        // Seen through the guest's own turned camera (battleView), the stick turns as much (RAM only: every machine).
        if(own[0] || own[1])if(const auto turned=battleStick(rt,owners[size_t(i)],float(own[0]),float(own[1]))){
            const int32_t limit=std::max(std::abs(own[0]),std::abs(own[1]));
            for(int k=0;k<2;++k)own[k]=std::clamp(int32_t(std::lround((*turned)[size_t(k)])),-limit,limit);}
        std::memcpy(stick,own,8);
        const auto outcall=[&](uint32_t target,uint64_t a0,uint64_t a1){
            R5900Context call=*c;call.r[4].ud[0]=a0;call.r[5].ud[0]=a1;call.pc=target;call.r[31].ud[0]=0;
            inside=true;d->beginOutcall(&call);
            try{bozo_call_indirect(rt->memory.flat(),&call,rt,target);}catch(...){d->endOutcall(&call);inside=false;std::memcpy(stick,saved,8);throw;}
            d->endOutcall(&call);inside=false;
            if(call.pc!=0){std::memcpy(stick,saved,8);throw std::runtime_error(std::format("co-op move: {:x} did not return",target));}
            c->cycles=call.cycles;c->checkpoints=call.checkpoints;};
        // A unit already following when the session began stands (41e330 state 1; kFollowSite keeps it from following).
        const auto *state=rt->memory.hostPointer(units[i]+0xb9,1);
        if(state && *state==2)outcall(0x41e330,units[i],1);
        // 39b400(control, unit): for a unit standing (state 1) or walking by stick (3), the stick's direction through the
        // battle camera; past half travel it walks (state 3), below it stops. One out-call on a copy of the context.
        outcall(0x39b400,c->r[4].ud[0],units[i]);
        if(trace){const auto *u=rt->memory.hostPointer(units[i],0x200);float p[3];std::memcpy(p,u+0x150,12);
            std::fprintf(stderr,"[vp2s:coop] move unit %x (player %d) stick %d %d state %d at %.1f %.1f %.1f\n",units[i],owners[size_t(i)]+1,own[0],own[1],u[0xb9],p[0],p[1],p[2]);}
    }
    std::memcpy(stick,saved,8);
    return false;   // then the leader's own step, with the host's stick
}
// The cull pass (mod001 2202d0) tests each object its sphere test found partly in view against the host camera's view
// box (212950); a box outside drops it from the drawn list (s3 - 1), marks it hidden (+6a | 10), takes it out of the
// occluder list (4368/436c) and notifies it (23e000, +6a bit 2000). In a co-op session the guests look elsewhere
// (their own ghost, their battle characters): the object stays listed, as if its box were in view. Every machine runs
// the same (the session's player count), so lockstep RAM stays equal.
std::optional<bool> nativeKeepInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x220508 && pc!=0x220520 && pc!=0x220564 && pc!=0x220568)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("co-op cull keep site has no CPU record");
    thread_local bool keep=false;
    uint32_t w=0;if(!word(rt,pc,w))return false;
    switch(pc){
    case 0x220508:   // andi v1, s6, ffff (then andi 2000: the notify): the notify skipped
        keep=w==0x32c3ffffu && players()>=2;
        if(!keep)return false;
        c->r[3].ud[0]=c->r[22].ud[0]&0xffffu&~0x2000u;return true;
    case 0x220520:   // lw v1, 4368(s5): no occluder list to shorten
        if(!keep || w!=0x8ea34368u)return false;
        c->r[3].ud[0]=0;return true;
    case 0x220564:   // addiu s3, s3, -1: stays in the drawn list
        return keep && w==0x2673ffffu;
    default:         // ori v1, v1, 10: not hidden
        if(!keep || w!=0x34630010u)return false;
        keep=false;return true;
    }
}
}
}
