#include "native_coop.h"
#include "native_env.h"
#if __has_include("bozo/net/rules.h")
#include "bozo/net/rules.h"
#define VP2S_HAS_NETPLAY 1
#endif
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <chrono>
#include <optional>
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
std::array<uint8_t,4> partyOwners(int players,int members){
    std::array<uint8_t,4> owners{};
    if(players<2 || members<1)return owners;
    if(members>=4){
        switch(players){
        case 2:return {0,0,1,1};
        case 3:return {0,0,1,2};
        default:return {0,1,2,3};
        }
    }
    // A smaller party (user 2026-12-16: "guest takes character 2"): each guest takes one character from the end of the
    // formation while the host keeps at least the first; the host has the rest. 2 players, 2 members: host 1, guest 2;
    // 3 members: host 1-2, guest 3. 3 players, 3 members: one each.
    const int guests=std::min(players-1,members-1),host=members-guests;
    for(int i=host;i<members && i<4;++i)owners[size_t(i)]=uint8_t(1+(i-host));
    return owners;
}
int players(){
    static const int forced=[]{const char *v=VP2S_ENV("VP2S_COOP_PLAYERS");return v?std::atoi(v):0;}();
    if(forced>=1 && forced<=4)return forced;
#ifdef VP2S_HAS_NETPLAY
#ifdef BOZO_NET_PLAYER_MASK
    return bozo::net::live()?std::clamp(bozo::net::playerCount(),2,4):1;
#else
    return bozo::net::live()?2:1;
#endif
#else
    return 1;
#endif
}
int slotOf(int index){
#if defined(VP2S_HAS_NETPLAY) && defined(BOZO_NET_PLAYER_MASK)
    if(const unsigned mask=bozo::net::playerMask())
        for(int slot=0,k=0;slot<4;++slot)if(mask&(1u<<slot)){if(k==index)return slot;++k;}
#endif
    return index;
}
void bind(Runtime *rt){memory.store(rt);}
Runtime *boundRuntime(){return memory.load();}
std::array<uint16_t,4> ownedButtons(){
    std::array<uint16_t,4> owned{};
    const int n=players();Runtime *rt=memory.load();
    if(n<2 || !rt)return owned;   // one player: the game as it is
    const uint32_t b=battle(rt);if(!b)return owned;
    int members=0;   // the battle's party units (formation order, the first empty slot ends it)
    for(uint32_t i=0;i<4;++i){uint32_t unit;if(!word(rt,b+kBattlePartyUnits+4*i,unit) || unit<0x100000 || unit>=0x2000000)break;++members;}
    const auto owners=partyOwners(n,members);
    for(uint32_t i=0;i<uint32_t(members);++i){
        uint32_t unit;if(!word(rt,b+kBattlePartyUnits+4*i,unit) || unit<0x100000 || unit>=0x2000000)continue;
        const auto *at=rt->memory.hostPointer(unit+kUnitButtons,2);if(!at)continue;
        uint16_t buttons;std::memcpy(&buttons,at,2);
        owned[owners[i]]|=uint16_t((buttons^kUnitButtonsKey)&0xf000);   // one face button per unit
    }
    owned[0]=0;   // the host's own buttons stay as they are
    return owned;
}
std::array<int8_t,4> buttonPlayers(){
    std::array<int8_t,4> out{-1,-1,-1,-1};
    const int n=players();Runtime *rt=memory.load();
    if(n<2 || !rt)return out;
    const uint32_t b=battle(rt);if(!b)return out;
    int members=0;
    for(uint32_t i=0;i<4;++i){uint32_t unit;if(!word(rt,b+kBattlePartyUnits+4*i,unit) || unit<0x100000 || unit>=0x2000000)break;++members;}
    const auto owners=partyOwners(n,members);
    for(uint32_t i=0;i<uint32_t(members);++i){
        uint32_t unit;if(!word(rt,b+kBattlePartyUnits+4*i,unit))continue;
        const auto *at=rt->memory.hostPointer(unit+kUnitButtons,2);if(!at)continue;
        uint16_t buttons;std::memcpy(&buttons,at,2);buttons=uint16_t((buttons^kUnitButtonsKey)&0xf000);
        for(int k=0;k<4;++k)if(buttons&(0x1000u<<k))out[size_t(k)]=int8_t(owners[i]);
    }
    return out;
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
// The field portraits (FIS 0x30327076, 64x64) by character id. Each sits in its character's own disc file (2085..2137);
// the table is measured (2026-12-16): a battle with the party made of copies of one character (VP2S_CHEAT_COPY) reads
// exactly that character's file (VP2S_BOZO_TRACE_DISC), and the file holds the portrait. Every einherjar (--join) and
// story character was run; Valkyrie (10) has the one file left over (2094, 481: no state of hers starts a battle).
// 1 Silmeria, 2 Brahms, 3 Rufus, 4 Lezard, 5 Arngrim, 6 Dylan, 7 Leone, 8 Hrist, 9 Lenneth, 10 Valkyrie, 11 Alicia, 30
// Lwyn, 31 Jessica, 32 Richelle, 33 Fraudir, 34 Celes, 35 Crescent, 36 Sylphide, 37 Tyrith, 38 Circe, 39 Rasheeka, 40
// Falx, 41 Gerald, 42 Guilm, 43 Roland, 44 Ehlen, 45 Adonis, 46 Aaron, 47 Dyn, 48 Kraad, 49 Zunde, 50 Atrasia, 51
// Phyress, 52 Chrystie, 53 Sha-kon, 54 Lylia, 55 Lydia, 56 Sophalla, 57 Millidia, 58 Arcana, 59 Ehrde, 60 Mithra, 61
// Aegis, 62 Psoron, 63 Khanon, 64 Farant, 65 Xehnon, 66 Alm, 67 Seluvia, 68 Masato, 69 Woltar.
constexpr uint16_t kPortraits[70]={
      0,484,526,479,478,477,476,475,474,503,   // 0..9
    481,483,  0,  0,  0,  0,  0,  0,  0,  0,   // 10..19
      0,  0,  0,  0,  0,  0,  0,  0,  0,  0,   // 20..29
    504,471,470,469,468,467,466,465,464,463,   // 30..39
    462,461,460,459,458,457,456,507,454,453,   // 40..49
    452,482,498,497,496,502,501,500,499,495,   // 50..59
    494,493,492,491,490,489,488,487,486,485,   // 60..69
};
uint16_t portraitById(int id){return id>=0 && id<70?kPortraits[id]:0;}
struct GhostRecord { float x,y,z; uint32_t active; };
// +0 magic, +4 the leader object they were placed for, +8 frames stepped, +c flags (bit 0: a side view, the guests'
// cameras only scroll), +10 the leader's position last frame, +20 the ghosts, +50 each guest camera's scroll in a side
// view (along the screen's x).
struct GhostArea { uint32_t magic,leader,frames,flags; float last[4]; GhostRecord ghost[3]; float scroll[4]; };
constexpr uint32_t kSideView=1;
static_assert(sizeof(GhostArea)==0x60);
GhostArea *area(Runtime *rt){return reinterpret_cast<GhostArea *>(rt->memory.hostPointer(kGhostBase,sizeof(GhostArea)));}
uint32_t leader(Runtime *rt){
    uint32_t field,object;
    if(!word(rt,kGhostLeader,field) || field<0x100000 || field>=0x2000000 || !word(rt,field+0x18,object) || object<0x100000 || object>=0x2000000-0xac)return 0;
    return object;
}
// The player is in control on the field: the field's camera follows the leader (manager [48e048] + 14, its +a0 bit
// 0x40, as the game rate reads it, native_frame.cpp). An event's camera does not: the ghosts wait out of sight then,
// and each guest watches the host's view. From RAM alone: every machine decides alike.
bool inControl(Runtime *rt){
    uint32_t code,manager,camera,flags;
    return word(rt,0x3d4f80,code) && code==0xa0e300dfu && word(rt,0x48e048,manager) && manager>=0x100000 && manager<0x2000000 &&
           word(rt,manager+0x14,camera) && camera>=0x100000 && camera<0x2000000 && word(rt,camera+0xa0,flags) && (flags&0x40u);
}
bool position(Runtime *rt,uint32_t object,float (&p)[3]){
    const auto *at=rt->memory.hostPointer(object+0xa0,12);if(!at)return false;std::memcpy(p,at,12);
    return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);
}
// The camera's axes in world space: the rows of its view matrix (row-major, as every game matrix: p' = M p).
bool cameraAxes(Runtime *rt,float (&right)[3],float (&up)[3],float (&forward)[3],float (&eye)[3]){
    uint32_t camera;if(!word(rt,kFieldCamera,camera) || camera<0x100000 || camera>=0x2000000-0x330)return false;
    float m[16];const auto *at=rt->memory.hostPointer(camera+0x2f0,64);if(!at)return false;std::memcpy(m,at,64);
    for(float v:m)if(!std::isfinite(v))return false;
    for(int i=0;i<3;++i){right[i]=m[i];up[i]=-m[4+i];forward[i]=m[8+i];}   // rows; view y points down the screen
    for(int j=0;j<3;++j)eye[j]=-(m[j]*m[3]+m[4+j]*m[7]+m[8+j]*m[11]);   // the camera's position: -R^T t
    return true;
}
// Where the screen's left and right edges cross the leader's depth and height, in the world: the field camera's view
// (+2f0, row-major), its screen matrix (+330, row-major: x, y, z, w rows) and viewport (+260: the left edge in GS x).
bool screenEdges(Runtime *rt,const float (&at)[3],float (&edges)[2][3]){
    uint32_t camera;if(!word(rt,kFieldCamera,camera) || camera<0x100000 || camera>=0x2000000-0x400)return false;
    float m[16],sc[16],vp[4];
    const auto *a=rt->memory.hostPointer(camera+0x2f0,64),*b=rt->memory.hostPointer(camera+0x330,64),*c=rt->memory.hostPointer(camera+0x260,16);
    if(!a || !b || !c)return false;
    std::memcpy(m,a,64);std::memcpy(sc,b,64);std::memcpy(vp,c,16);
    float v[3];for(int r=0;r<3;++r)v[r]=m[4*r]*at[0]+m[4*r+1]*at[1]+m[4*r+2]*at[2]+m[4*r+3];
    for(int k=0;k<2;++k){
        const float x=k?4096.f-vp[0]:vp[0];
        const float den=sc[0]-x*sc[12];if(!(std::fabs(den)>1e-6f))return false;
        const float vx=(x*(sc[13]*v[1]+sc[14]*v[2]+sc[15])-(sc[1]*v[1]+sc[2]*v[2]+sc[3]))/den;
        const float e[3]={vx,v[1],v[2]};
        for(int j=0;j<3;++j)edges[k][j]=m[j]*(e[0]-m[3])+m[4+j]*(e[1]-m[7])+m[8+j]*(e[2]-m[11]);
        for(float f:edges[k])if(!std::isfinite(f))return false;
    }
    return true;
}
constexpr float kSpeed=6.f,kLift=4.f,kReach=1500.f,kWarp=400.f;   // kWarp: a leader jump that is a warp, not a step
// Where each guest's ghost starts: beside the leader, in the camera's (right, up) units.
constexpr float kStart[3][2]={{-160,90},{160,90},{0,200}};
constexpr float kLow=40.f,kHigh=450.f,kClimb=60.f;
constexpr float kCentred=48.f,kOnScreen=60.f;   // side view: a leader this far off the screen's centre has stopped the scroll   // height kept over the floor; a floor up to kClimb above still carries
// The ghost on the map's floor: over a floor (column count > 0) and between kLow and kHigh above it, along the world's up
// (s: the sign of the camera's up in y). The floor is the highest surface at most kClimb above the ghost (stairs lift
// it; an upper storey far above does not). False when the column has no floor.
bool settle(const Column &column,float s,float (&q)[3]){
    if(!column)return true;
    float h[128];const int n=column(q,h,128);
    if(n<0)return true;
    if(n==0)return false;
    float floor=0;bool found=false;
    for(int k=0;k<n;++k)if((q[1]-h[k])*s>=-kClimb && (!found || h[k]*s>floor*s)){floor=h[k];found=true;}
    if(!found){floor=h[0];for(int k=1;k<n;++k)if(h[k]*s<floor*s)floor=h[k];}
    const float above=std::clamp((q[1]-floor)*s,kLow,kHigh);
    q[1]=floor+above*s;
    return true;
}
float stick(uint8_t v){const int d=int(v)-0x80;return std::abs(d)<0x20?0.f:float(d)/127.f;}
// The party's members on the field: roster records 0..3 until the first empty one (id 0).
int fieldMembers(Runtime *rt){
    int members=0;
    for(uint32_t slot=0;slot<4;++slot){const uint32_t record=rosterRecord(rt,slot);if(!record || characterId(rt,record)<=0)break;++members;}
    return members;
}
}
uint16_t portraitOf(Runtime *rt,int player){
    const auto owners=partyOwners(players(),fieldMembers(rt));
    if(!player)return 0;
    for(uint32_t slot=0;slot<4;++slot)if(owners[slot]==player){
        const uint32_t record=rosterRecord(rt,slot);if(!record)return 0;
        return portraitById(characterId(rt,record));}
    return 0;
}
void stepGhostsWith(Runtime *rt,const bozo::libs::PadInputState (&pads)[4],const Column &column){
    GhostArea *g=area(rt);if(!g)return;
    const int n=players();
    if(n<2){if(g->magic==kGhostMagic)std::memset(g,0,sizeof(*g));return;}
    const uint32_t who=leader(rt);float at[3];
    if(!who || battle(rt) || !position(rt,who,at))return;   // the ghosts wait (kept) until the field is back
    if(openCamp(rt))return;   // and while a camp menu is open (a guest's stick drives the menu then)
    if(!inControl(rt))return;   // and through an event
    float right[3],up[3],forward[3],eye[3];const bool axes=cameraAxes(rt,right,up,forward,eye);
    const float s=(axes && up[1]<0)?-1.f:1.f;
    // Where the host's camera stands over floor (towns), each guest's camera (eye + ghost - leader) must too, or it
    // looks out of the map from inside a wall. Side views keep their camera outside the walkable strip: there only
    // the ghost is held to the floor.
    const bool eyeOnFloor=axes && column && column(eye,nullptr,0)>0;
    // A side view (the host's camera stands off the floor, outside the walkable strip, as in the dungeons): a guest's
    // camera only scrolls along the screen's x, as the game's does; moving it in depth showed past the scenery.
    const bool side=axes && column && !eyeOnFloor;
    g->flags=side?kSideView:0;
    const auto along=[&](const float *v){return v[0]*right[0]+v[1]*right[1]+v[2]*right[2];};
    // The same for the screen's edges at the leader's depth: a side view's camera stops scrolling where the map's
    // floor ends at the screen's edge, so a guest's camera stops there too (else it shows past the modelled scenery).
    float edges[2][3];bool edgeOnFloor[2]={false,false};
    if(axes && column && screenEdges(rt,at,edges))for(int k=0;k<2;++k)edgeOnFloor[k]=column(edges[k],nullptr,0)>0;
    if(VP2S_ENV("VP2S_COOP_TRACE") && g->frames%60==0)
        std::fprintf(stderr,"[vp2s:coop] eye %.0f %.0f %.0f floor %d, screen edges %.0f %.0f %d / %.0f %.0f %d\n",eye[0],eye[1],eye[2],eyeOnFloor,
            edges[0][0],edges[0][2],edgeOnFloor[0],edges[1][0],edges[1][2],edgeOnFloor[1]);
    // A side view's scroll: the guest's camera follows the ghost along the screen's x, but not past a side where the
    // host's camera already stopped (the leader stands off the screen's centre: the game's own scroll limit), nor past
    // the floor's end at the screen's edge; the ghost stays on the guest's screen.
    float lead=0,edgeLeft=-300,edgeRight=300;
    if(side){const float rel[3]={at[0]-eye[0],at[1]-eye[1],at[2]-eye[2]};lead=along(rel);
        if(screenEdges(rt,at,edges)){const float a[3]={edges[0][0]-at[0],edges[0][1]-at[1],edges[0][2]-at[2]},
            b[3]={edges[1][0]-at[0],edges[1][1]-at[1],edges[1][2]-at[2]};edgeLeft=along(a);edgeRight=along(b);}}
    const float lowest=lead<-kCentred?0.f:-1e9f,highest=lead>kCentred?0.f:1e9f;
    const auto over=[&](const float (&p)[3],const float (&o)[3]){const float e[3]={p[0]+o[0],p[1]+o[1],p[2]+o[2]};return column(e,nullptr,0)!=0;};
    const auto edgesOver=[&](const float (&o)[3]){for(int k=0;k<2;++k)if(edgeOnFloor[k] && !over(edges[k],o))return false;return true;};
    const auto allowed=[&](float (&q)[3],float &scroll){
        if(!settle(column,s,q))return false;
        const float rel[3]={q[0]-at[0],q[1]-at[1],q[2]-at[2]};
        if(!side){
            if(eyeOnFloor && !over(eye,rel))return false;
            return edgesOver(rel);}
        const float want=along(rel);
        float d=std::clamp(want,lowest,highest);
        if(const float o[3]={right[0]*d,right[1]*d,right[2]*d};!edgesOver(o))d=scroll;   // the camera stops there
        if(want-d<edgeLeft+kOnScreen || want-d>edgeRight-kOnScreen)return false;
        scroll=d;return true;};
    const float jump=std::sqrt((at[0]-g->last[0])*(at[0]-g->last[0])+(at[1]-g->last[1])*(at[1]-g->last[1])+(at[2]-g->last[2])*(at[2]-g->last[2]));
    if(g->magic!=kGhostMagic || g->leader!=who || !(jump<kWarp)){
        // A new map (a new leader object) or a warp (the spawn point a map sets a few frames in): every ghost starts
        // beside the leader, as the camera sees it.
        std::memset(g,0,sizeof(*g));g->magic=kGhostMagic;g->leader=who;
        for(int p=1;p<n && p<4;++p){auto &r=g->ghost[p-1];float q[3];
            for(int i=0;i<3;++i)q[i]=at[i]+(axes?right[i]*kStart[p-1][0]+up[i]*kStart[p-1][1]:(i==0?kStart[p-1][0]:0.f));
            // Over floor: else above the leader, who always stands on it.
            if(!allowed(q,g->scroll[p-1])){for(int i=0;i<3;++i)q[i]=at[i]+(axes?up[i]*kStart[p-1][1]:0.f);settle(column,s,q);}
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
        // Kept in the map: a step onto no floor (a building, past the map's edge) slides along it, one axis at a time,
        // or stays.
        float x[3]={q[0],q[1],r.z},z[3]={r.x,q[1],q[2]},stay[3]={r.x,q[1],r.z};
        float &scroll=g->scroll[p-1];
        if(allowed(q,scroll)){}
        else if(std::fabs(d[0])>0.01f && allowed(x,scroll))std::memcpy(q,x,sizeof q);
        else if(std::fabs(d[2])>0.01f && allowed(z,scroll))std::memcpy(q,z,sizeof q);
        else{settle(column,s,stay);std::memcpy(q,stay,sizeof q);}
        r.x=q[0];r.y=q[1];r.z=q[2];
    }
}
std::vector<Ghost> ghosts(Runtime *rt){
    std::vector<Ghost> out;
    const GhostArea *g=rt?area(rt):nullptr;const int n=players();
    if(!g || n<2 || g->magic!=kGhostMagic || g->leader!=leader(rt) || battle(rt) || openCamp(rt) || !inControl(rt))return out;   // not over a menu or an event
    for(int p=1;p<n && p<4;++p){const auto &r=g->ghost[p-1];if(r.active)out.push_back({p,r.x,r.y,r.z,portraitOf(rt,p)});}
    return out;
}
namespace {
struct MenuArea { uint32_t magic,opener,seen,open,frame; };
MenuArea *menuArea(Runtime *rt){
    auto *m=reinterpret_cast<MenuArea *>(rt->memory.hostPointer(kMenuBase,sizeof(MenuArea)));
    if(m && m->magic!=kMenuMagic){std::memset(m,0,sizeof(*m));m->magic=kMenuMagic;}
    return m;
}
}
void campRunning(Runtime *rt,uint32_t campObject){
    if(players()<2 || !rt)return;
    if(auto *m=menuArea(rt))m->seen=campObject;
}
uint32_t openCamp(Runtime *rt){
    if(players()<2 || !rt)return 0;
    const auto *m=menuArea(rt);return m?m->open:0;
}
int menuOwner(Runtime *rt){
    if(!openCamp(rt))return 0;
    const int owner=int(menuArea(rt)->opener);return owner<players()?owner:0;   // a guest who left: back to the host
}
// A guest's menu: their own party members only (user 2026-12-15; 2026-12-16: a character in the party more than once is
// editable by every owner of one of its copies). Camp modes (+d0.+d4): 3.2 the main list (+c8 the action under the
// cursor), 3.4 the character picker (+b0 the 1-based party row), 4 and up the pages (Equip, Skills, ...), where L2 / R2
// change the character. The buttons that would reach someone else's character are taken out of the guest's pad.
void limitGuestMenu(Runtime *rt,uint32_t campObject,int owner,int players,bozo::libs::PadInputState &pad){
    uint32_t mode=0,sub=0,row=0,action=0,display=0,config=0;
    word(rt,campObject+0xd0,mode);word(rt,campObject+0xd4,sub);word(rt,campObject+0xb0,row);word(rt,campObject+0xc8,action);
    if(!word(rt,0x35e170,display) || !word(rt,display+0x814,config) || config<0x100000 || config>=0x2000000)return;
    uint16_t confirm=0;if(const auto *at=rt->memory.hostPointer(config+0x14,2)){std::memcpy(&confirm,at,2);confirm^=0x75fa;}
    const int members=fieldMembers(rt);const auto owners=partyOwners(players,members);
    const auto idOf=[&](int slot){const uint32_t record=rosterRecord(rt,uint32_t(slot));return record?characterId(rt,record):0;};
    const auto mine=[&](int slot){
        if(slot<0 || slot>=members)return false;
        const int id=idOf(slot);
        for(int k=0;k<members;++k)if(owners[k]==owner && idOf(k)==id)return true;   // its own slot or a copy it owns
        return false;};
    bool all=true;for(int k=0;k<members;++k)if(!mine(k))all=false;
    auto &b=pad.buttons;
    if(mode==3 && sub==2){
        // The host's actions: 5 Sealstones stays open to all; 6 Party (it changes who owns whom), 8 Settings, 9 Data, 10 Cheats.
        if(action==6 || action==8 || action==9 || action>=10)b&=uint16_t(~confirm);
    }
    else if(mode==3 && sub==4){
        if(!mine(int(row)-1))b&=uint16_t(~confirm);
        b&=uint16_t(~(bozo::libs::kPadL1|bozo::libs::kPadR1));   // no paging to the reserve
    }
    else if(mode>=4 && mode<0x100 && !all)b&=uint16_t(~(bozo::libs::kPadL2|bozo::libs::kPadR2));
    for(unsigned k=0;k<12;++k)if(!(b&bozo::libs::kPadPressureOrder[k]))pad.pressure[k]=0;
}
bool composeMenuPad(bozo::libs::PadInputState &host,const std::function<void(int,bozo::libs::PadInputState &)> &read,uint32_t frame){
    const int n=players();Runtime *rt=memory.load();
    if(n<2 || !rt)return false;
    auto *m=menuArea(rt);if(!m)return false;
    // Pad 0 is sampled once a frame, before the camp runs: what the camp marked last frame says whether it is open.
    // (Once a frame: the bridge may sample pad 0 again in the same frame.)
    if(m->frame!=frame){m->open=m->seen;m->seen=0;m->frame=frame;}
    if(battle(rt))return false;
    if(m->open){
        const int owner=int(m->opener);
        if(VP2S_ENV("VP2S_COOP_TRACE")){uint32_t mode=0,row=0,main=0,sub=0;word(rt,m->open+0xd4,sub);word(rt,m->open+0xd0,mode);word(rt,m->open+0xb0,row);word(rt,m->open+0xbc,main);
            std::fprintf(stderr,"[vp2s:coop] camp %x frame %u mode %x.%x row %u cursor %u opener %d\n",m->open,frame,mode,sub,row,main,owner);}
        if(owner>0 && owner<n){read(owner,host);limitGuestMenu(rt,m->open,owner,n,host);}   // the opener's whole pad
        return true;
    }
    // The field: SELECT opens the camp; whoever pressed it (the host first) owns the menu it opens.
    if(host.buttons&bozo::libs::kPadSelect){m->opener=0;return true;}
    for(int p=1;p<n && p<4;++p){bozo::libs::PadInputState guest;read(p,guest);
        if(guest.buttons&bozo::libs::kPadSelect){m->opener=uint32_t(p);host.buttons|=bozo::libs::kPadSelect;return true;}}
    return true;
}
int localPlayer(){
    static const int forced=[]{const char *v=VP2S_ENV("VP2S_COOP_LOCAL");return v?std::atoi(v):-1;}();
    if(forced>=0 && forced<=3)return forced;
#if defined(VP2S_HAS_NETPLAY) && defined(BOZO_NET_PLAYER_MASK)
    if(const unsigned mask=bozo::net::playerMask()){const int me=bozo::net::localPlayer();int k=0;
        for(int slot=0;slot<me && slot<4;++slot)if(mask&(1u<<slot))++k;
        return k;}
    return 0;
#elif defined(VP2S_HAS_NETPLAY)
    return bozo::net::guest()?1:0;
#else
    return 0;
#endif
}
// A guest's camera offset: ghost - leader; in a side view only its part along the screen's x.
void offsetFrom(Runtime *rt,const GhostArea &g,int index,const float (&at)[3],float *o){
    const auto &r=g.ghost[index];
    o[0]=r.x-at[0];o[1]=r.y-at[1];o[2]=r.z-at[2];
    float right[3],up[3],forward[3],eye[3];
    if((g.flags&kSideView) && cameraAxes(rt,right,up,forward,eye))for(int i=0;i<3;++i)o[i]=right[i]*g.scroll[index];
}
// Battle (user 2026-12-16: a guest's camera follows their own characters there too): each guest's offset is the centre
// of their characters minus the leader (the unit whose +2f8 is the battle's leader id, [[36d880]+70]); [p] for player p,
// none for a player without characters. Read from guest RAM: the same on every machine.
std::array<std::optional<std::array<float,3>>,4> battleOffsets(Runtime *rt){
    std::array<std::optional<std::array<float,3>>,4> out;
    const int n=players();const uint32_t b=battle(rt);if(n<2 || !b)return out;
    uint32_t units[4]={};int members=0;
    for(uint32_t i=0;i<4;++i){if(!word(rt,b+kBattlePartyUnits+4*i,units[i]) || units[i]<0x100000 || units[i]>=0x2000000)break;++members;}
    if(!members)return out;
    uint32_t control=0,leaderId=0,lead=units[0];
    if(word(rt,0x36d880,control) && word(rt,control+0x70,leaderId))
        for(int i=0;i<members;++i){uint32_t id;if(word(rt,units[i]+0x2f8,id) && id==leaderId){lead=units[i];break;}}
    const auto at=[&](uint32_t unit,float (&p)[3]){const auto *q=rt->memory.hostPointer(unit+0x150,12);if(!q)return false;std::memcpy(p,q,12);
        return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);};
    float l[3];if(!at(lead,l))return out;
    const auto owners=partyOwners(n,members);
    for(int p=1;p<n && p<4;++p){
        float sum[3]={0,0,0};int count=0;
        for(int i=0;i<members;++i){float q[3];if(owners[size_t(i)]==p && at(units[i],q)){for(int k=0;k<3;++k)sum[k]+=q[k];++count;}}
        if(count)out[size_t(p)]=std::array<float,3>{sum[0]/count-l[0],sum[1]/count-l[1],sum[2]/count-l[2]};
    }
    return out;
}
namespace {
float yawOf(float x,float z){return std::atan2(x,z);}
float wrapAngle(float a){while(a>3.14159265f)a-=6.2831853f;while(a<-3.14159265f)a+=6.2831853f;return a;}
// One player's side of a battle shot, from guest RAM alone (every machine alike): the leader, the centre of the player's
// characters, the enemy nearest that centre, the game camera's view (+2f0) and whether it is the follow shot.
struct BattleSide{float leader[3],centre[3],enemy[3],view[16];bool following=false,hasEnemy=false;};
std::optional<BattleSide> battleSide(Runtime *rt,int player){
    if(!rt || player<1 || player>3 || players()<=player)return std::nullopt;
    const uint32_t b=battle(rt);if(!b)return std::nullopt;
    const auto at=[&](uint32_t unit,float (&p)[3]){const auto *q=rt->memory.hostPointer(unit+0x150,12);if(!q)return false;std::memcpy(p,q,12);
        return std::isfinite(p[0]) && std::isfinite(p[1]) && std::isfinite(p[2]);};
    uint32_t units[4]={};int members=0;
    for(uint32_t i=0;i<4;++i){if(!word(rt,b+kBattlePartyUnits+4*i,units[i]) || units[i]<0x100000 || units[i]>=0x2000000)break;++members;}
    if(!members)return std::nullopt;
    uint32_t control=0,leaderId=0,lead=units[0];
    if(word(rt,0x36d880,control) && word(rt,control+0x70,leaderId))
        for(int i=0;i<members;++i){uint32_t id;if(word(rt,units[i]+0x2f8,id) && id==leaderId){lead=units[i];break;}}
    BattleSide s{};if(!at(lead,s.leader))return std::nullopt;
    const auto owners=partyOwners(players(),members);int count=0;float sum[3]={0,0,0};
    for(int i=0;i<members;++i){float q[3];if(owners[size_t(i)]==player && at(units[i],q)){for(int k=0;k<3;++k)sum[k]+=q[k];++count;}}
    if(!count)return std::nullopt;
    for(int k=0;k<3;++k)s.centre[k]=sum[k]/count;
    // Enemies: the battle's units from +44 (12 slots); the one nearest the player's characters.
    float best=0;
    for(uint32_t i=0;i<12;++i){uint32_t u;float q[3];
        if(!word(rt,b+0x44+4*i,u) || u<0x100000 || u>=0x2000000 || !at(u,q))continue;
        const float dx=q[0]-s.centre[0],dz=q[2]-s.centre[2],d=dx*dx+dz*dz;
        if(!s.hasEnemy || d<best){best=d;std::memcpy(s.enemy,q,12);s.hasEnemy=true;}}
    uint32_t camera;if(!word(rt,kFieldCamera,camera) || camera<0x100000 || camera>=0x2000000-0x330)return std::nullopt;
    const auto *v=rt->memory.hostPointer(camera+0x2f0,64);if(!v)return std::nullopt;std::memcpy(s.view,v,64);
    for(float f:s.view)if(!std::isfinite(f))return std::nullopt;
    float eye[3],fwd[3];for(int j=0;j<3;++j){eye[j]=-(s.view[j]*s.view[3]+s.view[4+j]*s.view[7]+s.view[8+j]*s.view[11]);fwd[j]=s.view[8+j];}
    float d[3];for(int k=0;k<3;++k)d[k]=s.leader[k]-eye[k];
    const float along=d[0]*fwd[0]+d[1]*fwd[1]+d[2]*fwd[2];
    float side=0;for(int k=0;k<3;++k){const float w=d[k]-along*fwd[k];side+=w*w;}
    // Following: the leader in front of the camera, within about 30 degrees of its line of sight (the game's camera lags
    // its walk) and near (the follow shot keeps about 410; battle 0x18's rhino turn sees the leader at 2100, along its
    // line): the attack and enemy-turn shots stay as the game frames them.
    s.following=along>0 && along<800.f && std::sqrt(side)<0.6f*along;
    return s;
}
// The turn from the game's shot to the player's (user 2026-12-16: "the host still controls the joined player's
// camera"; "players attack different sets of enemies"): the game frames the leader facing the enemies; the player's
// shot frames their characters facing the enemy nearest them, the same way: the angle between (enemy - leader) seen
// from the leader's enemy side and (their enemy - their centre).
float turnOf(const BattleSide &s){
    if(!s.hasEnemy)return 0;
    float eye[3];for(int j=0;j<3;++j)eye[j]=-(s.view[j]*s.view[3]+s.view[4+j]*s.view[7]+s.view[8+j]*s.view[11]);
    // The game's facing (from its eye toward the leader, whom it keeps ahead) turned to the player's (from their centre
    // toward their enemy).
    const float game=yawOf(s.leader[0]-eye[0],s.leader[2]-eye[2]),mine=yawOf(s.enemy[0]-s.centre[0],s.enemy[2]-s.centre[2]);
    return wrapAngle(mine-game);
}
}
std::vector<std::array<float,3>> ghostOffsets(Runtime *rt){
    std::vector<std::array<float,3>> out;
    // A battle guest's camera is the game's carried by their offset (battleView); the planes also reach twice it, which
    // holds what lies past their characters.
    if(rt && battle(rt)){for(const auto &o:battleOffsets(rt))if(o){out.push_back(*o);out.push_back({2*(*o)[0],2*(*o)[1],2*(*o)[2]});}
        // ... and toward the enemy each guest's camera faces.
        for(int p=1;p<4;++p)if(const auto s=battleSide(rt,p);s && s->hasEnemy)
            out.push_back({s->enemy[0]-s->leader[0],s->enemy[1]-s->leader[1],s->enemy[2]-s->leader[2]});
        return out;}
    const GhostArea *g=rt?area(rt):nullptr;const int n=players();
    if(!g || n<2 || g->magic!=kGhostMagic || g->leader!=leader(rt) || battle(rt) || !inControl(rt))return out;
    float at[3];if(!position(rt,g->leader,at))return out;
    for(int p=1;p<n && p<4;++p){const auto &r=g->ghost[p-1];if(r.active){std::array<float,3> o;offsetFrom(rt,*g,p-1,at,o.data());out.push_back(o);}}
    return out;
}
std::optional<std::array<float,2>> battleStick(Runtime *rt,int player,float x,float y){
    // The game turns a stick into a walk through its camera (39b400): seen through the player's turned camera, the stick
    // turns as much, so up walks away from their camera. From RAM alone (the follow shot only): every machine alike.
    const auto s=battleSide(rt,player);if(!s || !s->following || !s->hasEnemy)return std::nullopt;
    const float t=turnOf(*s);
    // Right is +-90 degrees from forward in yaw (the view's rows 0 and 2): its sign decides the stick's turn.
    const float sigma=wrapAngle(yawOf(s->view[0],s->view[2])-yawOf(s->view[8],s->view[10]))>0?1.f:-1.f;
    const float r=x,f=-y,c=std::cos(sigma*t),sn=std::sin(sigma*t);
    return std::array<float,2>{r*c+f*sn,-(f*c-r*sn)};
}
bool battleView(Runtime *rt,float (&view)[16]){
    const int me=localPlayer();
    // Eased toward 1 while the camera follows the leader and back to 0 for the game's other shots (attacks, an enemy's
    // turn), so those stay as the game frames them. Drawing only.
    static float share=0,turn=0,behind[3],centre[3];static bool primed=false;static auto last=std::chrono::steady_clock::now();
    const auto now=std::chrono::steady_clock::now();const float dt=std::min(0.1f,std::chrono::duration<float>(now-last).count());last=now;
    const auto s=battleSide(rt,me);if(!s){share=0;primed=false;return false;}
    float m[16];std::memcpy(m,view,64);
    float eye[3];for(int j=0;j<3;++j)eye[j]=-(m[j]*m[3]+m[4+j]*m[7]+m[8+j]*m[11]);
    const float keep=std::exp(-dt*6.f);share=(s->following?1.f:0.f)+(share-(s->following?1.f:0.f))*keep;
    if(share<0.001f){primed=false;return false;}
    // The guest's own follow camera: the game's shot of the leader, turned to face the enemy nearest the guest's
    // characters and carried to them. Its pivot is the game camera's place behind the leader averaged over about a
    // second (the camera lags the leader's walk: carried by the leader itself the view slid with each host step); the
    // centre and the turn eased as a follow camera.
    const float want=s->hasEnemy?turnOf(*s):0.f;
    // A cut (the game's camera jumps more than a few steps from its average place) starts the average again.
    float jump=0;for(int k=0;k<3;++k){const float v=eye[k]-s->leader[k]-behind[k];jump+=v*v;}
    if(!primed || jump>300.f*300.f){for(int k=0;k<3;++k){behind[k]=eye[k]-s->leader[k];if(!primed)centre[k]=s->centre[k];}if(!primed)turn=want;primed=true;}
    const float slow=1.f-std::exp(-dt*1.5f),quick=1.f-std::exp(-dt*8.f),turning=1.f-std::exp(-dt*4.f);
    for(int k=0;k<3;++k){behind[k]+=(eye[k]-s->leader[k]-behind[k])*slow;centre[k]+=(s->centre[k]-centre[k])*quick;}
    turn+=wrapAngle(want-turn)*turning;
    // M' = M T(P) Rot(-a) T(-C): the guest's surroundings (about C) seen as the game sees the leader's (about P).
    float pivot[3];for(int k=0;k<3;++k)pivot[k]=eye[k]-behind[k];
    float c[3];for(int k=0;k<3;++k)c[k]=pivot[k]+share*(centre[k]-pivot[k]);
    const float a=-share*turn,ca=std::cos(a),sa=std::sin(a);
    const float rot[9]={ca,0,sa, 0,1,0, -sa,0,ca};   // Rot(a): angle atan2(x,z) grows by a
    float rc[3];for(int r=0;r<3;++r)rc[r]=rot[3*r]*c[0]+rot[3*r+1]*c[1]+rot[3*r+2]*c[2];
    float out[16];std::memcpy(out,m,64);
    for(int r=0;r<3;++r){
        for(int j=0;j<3;++j)out[4*r+j]=m[4*r]*rot[j]+m[4*r+1]*rot[3+j]+m[4*r+2]*rot[6+j];
        out[4*r+3]=m[4*r]*(pivot[0]-rc[0])+m[4*r+1]*(pivot[1]-rc[1])+m[4*r+2]*(pivot[2]-rc[2])+m[4*r+3];}
    for(float f:out)if(!std::isfinite(f))return false;
    if(static const bool trace=VP2S_ENV("VP2S_COOP_CAM_TRACE");trace){
        const auto row=[&](int r){return out[4*r]*s->centre[0]+out[4*r+1]*s->centre[1]+out[4*r+2]*s->centre[2]+out[4*r+3];};
        std::fprintf(stderr,"[vp2s:coop] battle view: guests on screen at %.3f %.3f, turn %.0f deg (want %.0f), share %.2f, following %d\n",
                     row(0)/row(2),row(1)/row(2),turn*57.3f,want*57.3f,share,int(s->following));
        if(VP2S_ENV("VP2S_COOP_CAM_UNITS"))for(uint32_t i=0;i<4;++i){uint32_t u;float q[3];const uint32_t b=battle(rt);
            if(!word(rt,b+kBattlePartyUnits+4*i,u) || u<0x100000 || u>=0x2000000)break;
            if(const auto *h=rt->memory.hostPointer(u+0x150,12))std::memcpy(q,h,12);else break;
            const auto at=[&](const float *mm,int r){return mm[4*r]*q[0]+mm[4*r+1]*q[1]+mm[4*r+2]*q[2]+mm[4*r+3];};
            std::fprintf(stderr,"[vp2s:coop]   unit %u: game %.2f %.2f  guest %.2f %.2f\n",i,at(m,0)/at(m,2),at(m,1)/at(m,2),at(out,0)/at(out,2),at(out,1)/at(out,2));}}
    std::memcpy(view,out,64);return true;
}
bool calmMoment(Runtime *rt){return rt && (inControl(rt) || battle(rt));}
bool viewOffset(Runtime *rt,float (&offset)[3]){
    const int me=localPlayer();if(me<1 || me>3)return false;
    if(rt && battle(rt))return false;   // battle: battleView carries the camera instead
    const GhostArea *g=rt?area(rt):nullptr;
    if(!g || players()<=me || g->magic!=kGhostMagic || g->leader!=leader(rt) || battle(rt) || !inControl(rt))return false;
    float at[3];const auto &r=g->ghost[me-1];if(!r.active || !position(rt,g->leader,at))return false;
    offsetFrom(rt,*g,me-1,at,offset);
    return true;
}
}
}
