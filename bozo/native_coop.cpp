#include "native_coop.h"
#include "native_env.h"
#if __has_include("bozo/net/rules.h")
#include "bozo/net/rules.h"
#define VP2S_HAS_NETPLAY 1
#endif
#include <atomic>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
namespace vp2s {
namespace coop {
namespace {
std::atomic<Runtime *> memory{nullptr};
bool word(Runtime *rt,uint32_t at,uint32_t &v){
    const auto *p=rt->memory.hostPointer(at,4);if(!p || at<0x100000 || at>0x1fffffc)return false;std::memcpy(&v,p,4);return true;}
// The scene's running battle (class 16f7a0, found in the scene's +c000..+d800 like the cheats do), 0 outside battle.
uint32_t battle(Runtime *rt){
    uint32_t scene,object,vtable;if(!word(rt,0x1d366c,scene) || scene<0x100000 || scene>=0x2000000)return 0;
    for(uint32_t at=scene+0xc000;at<scene+0xd800;at+=4)
        if(word(rt,at,object) && object>=0x100000 && object<0x2000000 && word(rt,object,vtable) && vtable==0x16f7a0)return object;
    return 0;
}
}
std::array<uint8_t,4> partyOwners(int players){
    switch(players){
    case 2:return {0,0,1,1};
    case 3:return {0,0,1,2};
    case 4:return {0,1,2,3};
    default:return {0,0,0,0};
    }
}
int players(){
    static const int forced=[]{const char *v=VP2S_ENV("VP2S_COOP_PLAYERS");return v?std::atoi(v):0;}();
    if(forced>=1 && forced<=4)return forced;
#ifdef VP2S_HAS_NETPLAY
    return bozo::net::live()?2:1;
#else
    return 1;
#endif
}
void bind(Runtime *rt){memory.store(rt);}
Runtime *boundRuntime(){return memory.load();}
std::array<uint16_t,4> ownedButtons(){
    std::array<uint16_t,4> owned{};
    const int n=players();Runtime *rt=memory.load();
    if(n<2 || !rt)return owned;   // one player: the game as it is
    const uint32_t b=battle(rt);if(!b)return owned;
    const auto owners=partyOwners(n);
    for(uint32_t i=0;i<4;++i){
        uint32_t unit;if(!word(rt,b+kBattlePartyUnits+4*i,unit) || unit<0x100000 || unit>=0x2000000)continue;
        const auto *at=rt->memory.hostPointer(unit+kUnitButtons,2);if(!at)continue;
        uint16_t buttons;std::memcpy(&buttons,at,2);
        owned[owners[i]]|=uint16_t((buttons^kUnitButtonsKey)&0xf000);   // one face button per unit
    }
    owned[0]=0;   // the host's own buttons stay as they are
    return owned;
}

namespace {
// The roster (block id 2 of the block table 0x1d3690; 36 records of 0x140): the battle party is records 0..3.
uint32_t rosterRecord(Runtime *rt,uint32_t slot){
    for(uint32_t i=0;i<16;++i){uint32_t id,first;
        if(!word(rt,0x1d3690+0x40+4*i,id) || id!=2)continue;
        if(!word(rt,0x1d3690+4*i,first) || first<0x100000 || first+0x140*36>0x2000000)return 0;
        return first+0x140*slot;}
    return 0;
}
int characterId(Runtime *rt,uint32_t record){
    uint32_t salt;const auto *p=rt->memory.hostPointer(record,2);if(!p || !word(rt,record+0x1c,salt))return -1;
    uint16_t raw;std::memcpy(&raw,p,2);
    return int(uint16_t((raw^0x3f97)^((salt&0x7fff)^0x3b9a)));
}
// The field portraits (FIS 0x30327076, 64x64, indices ~452..526) by character id: matched texel for texel with what the
// battle draws (no table in the game was found: each portrait sits in its character's own pack).
uint16_t portraitById(int id){
    switch(id){
    case 3:return 494;    // Rufus
    case 11:return 483;   // Alicia
    case 32:return 479;   // Richelle
    case 60:return 470;   // Mithra
    default:return 0;
    }
}
struct GhostRecord { float x,y,z; uint32_t active; };
// +0 magic, +4 the leader object they were placed for, +8 frames stepped, +10 the leader's position last frame.
struct GhostArea { uint32_t magic,leader,frames,pad; float last[4]; GhostRecord ghost[3]; };
static_assert(sizeof(GhostArea)==0x50);
GhostArea *area(Runtime *rt){return reinterpret_cast<GhostArea *>(rt->memory.hostPointer(kGhostBase,sizeof(GhostArea)));}
uint32_t leader(Runtime *rt){
    uint32_t field,object;
    if(!word(rt,kGhostLeader,field) || field<0x100000 || field>=0x2000000 || !word(rt,field+0x18,object) || object<0x100000 || object>=0x2000000-0xac)return 0;
    return object;
}
bool position(Runtime *rt,uint32_t object,float (&p)[3]){
    const auto *at=rt->memory.hostPointer(object+0xa0,12);if(!at)return false;std::memcpy(p,at,12);
    return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
}
// The camera's axes in world space: the rows of its view matrix (row-major, as every game matrix: p' = M p).
bool cameraAxes(Runtime *rt,float (&right)[3],float (&up)[3],float (&forward)[3]){
    uint32_t camera;if(!word(rt,kFieldCamera,camera) || camera<0x100000 || camera>=0x2000000-0x330)return false;
    float m[16];const auto *at=rt->memory.hostPointer(camera+0x2f0,64);if(!at)return false;std::memcpy(m,at,64);
    for(int i=0;i<3;++i){right[i]=m[i];up[i]=-m[4+i];forward[i]=m[8+i];}   // rows; view y points down the screen
    for(float v:m)if(!std::isfinite(v))return false;
    return true;
}
constexpr float kSpeed=6.f,kLift=4.f,kReach=1500.f,kWarp=400.f;   // kWarp: a leader jump that is a warp, not a step
// Where each guest's ghost starts: beside the leader, in the camera's (right, up) units.
constexpr float kStart[3][2]={{-160,90},{160,90},{0,200}};
float stick(uint8_t v){const int d=int(v)-0x80;return std::abs(d)<0x20?0.f:float(d)/127.f;}
}
uint16_t portraitOf(Runtime *rt,int player){
    const auto owners=partyOwners(players());
    for(uint32_t slot=0;slot<4;++slot)if(owners[slot]==player){
        const uint32_t record=rosterRecord(rt,slot);if(!record)return 0;
        return portraitById(characterId(rt,record));}
    return 0;
}
void stepGhostsWith(Runtime *rt,const bozo::libs::PadInputState (&pads)[4]){
    GhostArea *g=area(rt);if(!g)return;
    const int n=players();
    if(n<2){if(g->magic==kGhostMagic)std::memset(g,0,sizeof(*g));return;}
    const uint32_t who=leader(rt);float at[3];
    if(!who || battle(rt) || !position(rt,who,at))return;   // the ghosts wait (kept) until the field is back
    float right[3],up[3],forward[3];const bool axes=cameraAxes(rt,right,up,forward);
    const float jump=std::sqrt((at[0]-g->last[0])*(at[0]-g->last[0])+(at[1]-g->last[1])*(at[1]-g->last[1])+(at[2]-g->last[2])*(at[2]-g->last[2]));
    if(g->magic!=kGhostMagic || g->leader!=who || !(jump<kWarp)){
        // A new map (a new leader object) or a warp (the spawn point a map sets a few frames in): every ghost starts
        // beside the leader, as the camera sees it.
        std::memset(g,0,sizeof(*g));g->magic=kGhostMagic;g->leader=who;
        for(int p=1;p<n && p<4;++p){auto &r=g->ghost[p-1];float q[3];
            for(int i=0;i<3;++i)q[i]=at[i]+(axes?right[i]*kStart[p-1][0]+up[i]*kStart[p-1][1]:(i==0?kStart[p-1][0]:0.f));
            r.x=q[0];r.y=q[1];r.z=q[2];r.active=1;}
    }
    ++g->frames;g->last[0]=at[0];g->last[1]=at[1];g->last[2]=at[2];
    for(int p=1;p<n && p<4;++p){
        auto &r=g->ghost[p-1];if(!r.active)continue;
        const auto &pad=pads[p];
        const float sx=stick(pad.lx),sy=stick(pad.ly);
        const float lift=((pad.buttons&bozo::libs::kPadR1)?1.f:0.f)-((pad.buttons&bozo::libs::kPadL1)?1.f:0.f);
        float d[3]={0,0,0};
        if(axes)for(int i=0;i<3;++i)d[i]=(right[i]*sx-forward[i]*sy)*kSpeed+up[i]*lift*kLift;
        else{d[0]=sx*kSpeed;d[2]=-sy*kSpeed;d[1]=-lift*kLift;}
        float q[3]={r.x+d[0],r.y+d[1],r.z+d[2]};
        // Not farther than kReach from the leader: a ghost that the camera cannot show is no help.
        float o[3]={q[0]-at[0],q[1]-at[1],q[2]-at[2]};const float len=std::sqrt(o[0]*o[0]+o[1]*o[1]+o[2]*o[2]);
        if(len>kReach)for(int i=0;i<3;++i)q[i]=at[i]+o[i]*(kReach/len);
        r.x=q[0];r.y=q[1];r.z=q[2];
    }
}
std::vector<Ghost> ghosts(Runtime *rt){
    std::vector<Ghost> out;
    const GhostArea *g=rt?area(rt):nullptr;const int n=players();
    if(!g || n<2 || g->magic!=kGhostMagic || g->leader!=leader(rt) || battle(rt))return out;
    for(int p=1;p<n && p<4;++p){const auto &r=g->ghost[p-1];if(r.active)out.push_back({p,r.x,r.y,r.z,portraitOf(rt,p)});}
    return out;
}
}
}
