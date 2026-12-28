#include "decomp/guest_bytes.h"
#include "native_sticks.h"
#include "native_env.h"
#include "native_cheats.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
namespace vp2s {
namespace {
std::atomic<int> chosen{kStickDeadZoneGame};
std::atomic<void(*)(float)> engineZone{nullptr};
int fromEnv(){   // VP2S_STICK_DEAD_ZONE (tests): game or a percent
    const char *v=VP2S_ENV("VP2S_STICK_DEAD_ZONE");if(!v)return -2;
    return std::string(v)=="game"?kStickDeadZoneGame:std::clamp(std::atoi(v),0,20);
}
uint8_t byteAt(Runtime *rt,uint32_t at){const auto *p=guestBytes(rt,at,1);return p?*p:0;}
void store(Runtime *rt,uint32_t at,int32_t value){if(auto *p=guestBytes(rt,at,4))std::memcpy(p,&value,4);}
void sticks(uint8_t *ram,R5900Context *c,Runtime *rt){
    const int zone=onlineSession()?sessionSettings().deadZone:stickDeadZone();   // online: the session's (the host's)
    if(zone==kStickDeadZoneGame){
        static const auto original=rt->functions.generated(0x11fa00);
        if(!original)throw std::runtime_error("native sticks: 11fa00 has no generated function");
        original(ram,c,rt);return;
    }
    // 11FA00(pad, port, &rx, &ry, &lx, &ly): 0 and all four 0 while the port's pad is not ready (+294), else 1.
    const uint32_t pad=c->r[4].uw[0],port=c->r[5].uw[0];
    const uint32_t out[4]={c->r[6].uw[0],c->r[7].uw[0],c->r[8].uw[0],c->r[9].uw[0]};
    const bool ready=byteAt(rt,pad+port+0x294)!=0;
    const unsigned gameZone=byteAt(rt,pad+port+0x2a6),own=unsigned(zone*128+50)/100;
    // The scratch registers as 11FA00 leaves them (the game's thread switches save them to RAM).
    auto set=[&](unsigned r,int64_t v){c->r[r].sd[0]=v;};
    if(!ready){for(const uint32_t to:out)store(rt,to,0);set(3,int32_t(pad+port));set(2,0);c->pc=c->r[31].uw[0];return;}
    int32_t last=0;bool below=false;
    for(unsigned axis=0;axis<4;++axis){const uint32_t at=pad+port*4+axis;const unsigned limit=byteAt(rt,at+0x29e);
        const uint8_t raw=byteAt(rt,at+0x274);const int8_t centre=int8_t(byteAt(rt,at+0x2ec));
        last=stickAxis(raw,centre,gameZone,limit,own);store(rt,out[axis],last);
        below=stickAxis(raw,centre,gameZone,255,own)<-int32_t(limit);}   // 11fae4's slt, before the clamp
    set(1,below);set(3,last);set(4,1);set(5,2);set(10,int32_t(pad+port*4+4));set(11,int32_t(out[3]));set(12,4);set(13,gameZone);
    set(2,1);c->pc=c->r[31].uw[0];
}
}
int32_t stickAxis(uint8_t raw,int8_t centre,unsigned gameZone,unsigned limit,unsigned zone){
    const int v=int(raw)-0x80-centre,size=v<0?-v:v;
    if(size<int(zone))return 0;
    // The game's own: size - gameZone. Here the travel past `zone` spread over the game's range, so all the way (128)
    // gives 128 - gameZone as before.
    const int range=128-int(gameZone),travel=128-int(zone);
    int out=gameZone>=128 || travel<=0?0:((size-int(zone))*range+travel/2)/travel;
    out=std::min(out,int(limit));
    return v<0?-out:out;
}
int stickDeadZone(){static const int env=fromEnv();return env!=-2?env:chosen.load(std::memory_order_relaxed);}
void setStickDeadZone(int percent){
    const int zone=percent<0?kStickDeadZoneGame:std::clamp(percent,0,20);chosen.store(zone,std::memory_order_relaxed);
    const int used=stickDeadZone();
    static std::atomic<int> logged{-3};
    if(logged.exchange(used)!=used){if(used==kStickDeadZoneGame)std::fprintf(stderr,"[vp2s:sticks] dead zone: the game's (25%%)\n");
        else std::fprintf(stderr,"[vp2s:sticks] dead zone: %d%%\n",used);}
    if(const auto hook=engineZone.load())hook(used==kStickDeadZoneGame?0.1f:float(used)/100.f);
}
void setEngineStickDeadZone(void (*hook)(float)){engineZone.store(hook);setStickDeadZone(chosen.load(std::memory_order_relaxed));}
namespace {std::atomic<int> range{100};}
int stickRange(){   // VP2S_STICK_RANGE (tests): a percent
    static const int env=[]{const char *v=VP2S_ENV("VP2S_STICK_RANGE");return v?std::clamp(std::atoi(v),50,100):0;}();
    return env?env:range.load(std::memory_order_relaxed);}
void setStickRange(int percent){
    const int used=std::clamp(percent,50,100);
    if(range.exchange(used,std::memory_order_relaxed)!=used)std::fprintf(stderr,"[vp2s:sticks] range: %d%% of the travel is a full push\n",used);
}
void rangedStick(uint8_t &x,uint8_t &y,int percent){
    if(percent>=100)return;
    const auto axis=[&](uint8_t raw){const int v=(int(raw)-0x80)*100;
        return uint8_t(0x80+std::clamp((v+(v<0?-percent/2:percent/2))/percent,-128,127));};
    x=axis(x);y=axis(y);
}
void RangedPads::read(uint32_t frame,int player,bozo::libs::PadInputState &out){
    devices_.read(frame,player,out);
    if(player==0){
        const float dx=float(out.lx)-128.f,dy=float(out.ly)-128.f;
        const int step=std::min(10,int(std::sqrt(dx*dx+dy*dy)/12.7f));
        if(step>reached_){reached_=step;std::fprintf(stderr,"[vp2s:sticks] left stick pushed %d%% of its travel so far\n",step*10);}
    }
    rangedStick(out.lx,out.ly,stickRange());rangedStick(out.rx,out.ry,stickRange());
}
void installStickDeadZone(Runtime &rt){
    if(!rt.functions.generated(0x11fa00))throw std::runtime_error("native sticks: 11fa00 has no generated function");
    rt.functions.setOverride(0x11fa00,sticks);
    setStickDeadZone(chosen.load(std::memory_order_relaxed));
}
}
