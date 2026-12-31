#include "decomp/guest_bytes.h"
#include "native_warp.h"
#include "decomp/field.h"
#include "decomp/script.h"
#include "native_env.h"
#include "native_cast.h"
#include "native_cheats.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/runtime_api.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <climits>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <deque>
#include <format>
#include <fstream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace vp2s {
namespace {
std::mutex requests;   // the F2 panel arms from the window's thread; the game's thread takes the request
std::optional<WarpRequest> pending;
std::optional<BattleRequest> battlePending;
std::atomic<bool> battleHeld{false};   // holdBattleForSession
bool nativeBattleFromCommandLine=false;   // --battle with --load-state: the state (saved without one) keeps it armed
std::optional<int32_t> zonePending;
std::optional<std::array<float,3>> movePending;
std::deque<uint32_t> joinPending;
// After the battle words the snippet holds kResumeTag and the interpreter's own pc: the handler
// leaves the pc after the battle words (kSnippet + 4 * snippetWords), whose fetch restores it. Guest RAM, so save states keep it.
constexpr uint32_t kResumeTag=0x42325056u;   // "VP2B"
// Below the game's image (0x100000): the PS2 kernel's RAM, unused by the native kernel.
constexpr uint32_t kSnippet=0x80000;
}
BattleRequest parseBattle(const std::string &text){
    std::vector<uint32_t> v;std::stringstream in(text);std::string item;
    while(std::getline(in,item,',')){size_t used=0;unsigned long long n=0;
        try{n=std::stoull(item,&used,0);}catch(const std::exception &){used=0;}
        if(item.empty() || item[0]=='-' || used!=item.size() || n>UINT32_MAX)throw std::runtime_error("malformed --battle value: "+item);v.push_back(uint32_t(n));}
    if(v.empty() || v.size()>3)throw std::runtime_error("--battle takes ID[,stage[,flags]]");
    if(v[0]>0xfffe)throw std::runtime_error("--battle id outside 0..0xfffe");
    BattleRequest r;r.battle=v[0];
    if(v.size()>1){if(v[1]>0x7fff)throw std::runtime_error("--battle stage outside 0..0x7fff");r.stage=v[1];}
    if(v.size()>2){if((v[2]&0xff)==0xff && ((v[2]>>24)<1 || (v[2]>>24)>7))throw std::runtime_error("--battle flags 0xff take an enemy count 1..7 in the top byte");r.flags=v[2];}
    return r;
}
// Online co-op: one machine's teleport or injection would make its game differ from the others' (native_cheats.h).
static bool refusedOnline(const char *what){
    if(!onlineSession())return false;
    std::fprintf(stderr,"[vp2s:warp] %s refused: an online co-op session is live\n",what);
    return true;
}
void armNativeBattle(const BattleRequest &request);
void armCommandLineBattle(const BattleRequest &request){armNativeBattle(request);nativeBattleFromCommandLine=true;}
void armedBattleFollowsStates(){nativeBattleFromCommandLine=false;}
void armNativeBattle(const BattleRequest &request){if(refusedOnline("battle"))return;std::lock_guard lock(requests);battlePending=request;}
void holdBattleForSession(bool hold){battleHeld.store(hold);}
bool nativeBattlePending(){std::lock_guard lock(requests);return battlePending.has_value();}
void serializeNativeBattle(bozo::state::Archive &a){
    std::lock_guard lock(requests);
    bool armed=battlePending.has_value();BattleRequest r=armed?*battlePending:BattleRequest{};
    bozo::state::fields(a,armed,r.battle,r.stage,r.flags);
    if(a.loading()){if(armed)battlePending=r;else if(!nativeBattleFromCommandLine)battlePending.reset();nativeBattleFromCommandLine=false;}
}
std::vector<uint32_t> battleInstruction(const BattleRequest &r){
    if((r.flags&0xff)!=0xff)return {0x3802u,(r.stage<<16)|r.battle,r.flags};
    // A field encounter's record (tools/vp2_encounters.py): one group of four entries, here the battle alone with
    // weight 1 in the first pool and the count from the flags' top byte; the other ids empty (0xffff).
    const uint32_t count=r.flags>>24;
    return {0x3806u,(r.stage<<16)|r.battle,r.flags,0xffff0000u|r.battle,0xffffffffu,count,1u};
}
// Words in the last injected snippet (the resume tag follows them).
uint32_t snippetWords=3;
WarpRequest parseWarp(const std::string &text,const std::string &table){
    std::vector<int32_t> v;std::stringstream in(text);std::string item;
    while(std::getline(in,item,',')){size_t used=0;long long n=0;
        try{n=std::stoll(item,&used,0);}catch(const std::exception &){used=0;}
        if(item.empty() || used!=item.size() || n<INT32_MIN || n>INT32_MAX)throw std::runtime_error("malformed --warp value: "+item);v.push_back(int32_t(n));}
    if(v.size()!=1 && (v.size()<4 || v.size()>6))throw std::runtime_error("--warp takes MAP, or map,x,y,z[,facing[,entry]]");
    if(v[0]<0 || v[0]>0xffff)throw std::runtime_error("--warp map outside 0..65535");
    WarpRequest r;r.map=v[0];
    if(v.size()==1){
        // The map's most used entry point in the game's own scripts (tools/vp2_warps.py, sorted by uses).
        std::ifstream file(table);if(!file)throw std::runtime_error("--warp MAP needs "+table+" (tools/vp2_warps.py)");
        std::string line;
        while(std::getline(file,line)){if(line.empty() || line[0]=='#')continue;std::stringstream row(line);
            int32_t map,entry,x,y,z,facing;if(!(row>>map>>entry>>x>>y>>z>>facing))throw std::runtime_error("malformed warp table line: "+line);
            if(map==r.map){r.entry=entry;r.x=x;r.y=y;r.z=z;r.facing=facing;return r;}}
        throw std::runtime_error(std::format("map {} has no entry point in {}",r.map,table));
    }
    r.x=v[1];r.y=v[2];r.z=v[3];if(v.size()>4)r.facing=v[4];if(v.size()>5)r.entry=v[5];
    return r;
}
void armNativeWarp(const WarpRequest &request){if(refusedOnline("warp"))return;std::lock_guard lock(requests);pending=request;}
void armNativeZone(int32_t id){if(refusedOnline("zone"))return;std::lock_guard lock(requests);zonePending=id;}
void armNativeMove(float x,float y,float z){if(refusedOnline("move"))return;std::lock_guard lock(requests);movePending=std::array<float,3>{x,y,z};}
bool nativeZonePending(){std::lock_guard lock(requests);return zonePending.has_value();}
void armNativeJoin(uint32_t id,bool fromGame){
    if(id<30 || id>69)throw std::runtime_error(std::format("einherjar join: id {} outside 30..69",id));
    if(!fromGame && refusedOnline("einherjar join"))return;   // the camp page's runs on every machine alike
    std::lock_guard lock(requests);joinPending.push_back(id);
}
bool nativeJoinPending(){std::lock_guard lock(requests);return !joinPending.empty();}
bool nativeJoinQueued(uint32_t id){std::lock_guard lock(requests);return std::find(joinPending.begin(),joinPending.end(),id)!=joinPending.end();}
std::vector<uint32_t> joinInstructions(uint32_t id,uint32_t var0,uint32_t var1){
    // var n = value: op 0x80 pushes (n, 0) and (value, 0), op 0x81 0x11 assigns (the spots' own sequence before 6c 17).
    const auto assign=[](std::vector<uint32_t> &w,uint32_t n,uint32_t value){for(uint32_t v:{0x8002u,n,0u,0x8002u,value,0u,0x8101u,0x11u})w.push_back(v);};
    std::vector<uint32_t> w;assign(w,0,1);assign(w,1,id-30);w.push_back(0x6c01u);w.push_back(17);assign(w,0,var0);assign(w,1,var1);
    return w;
}
std::optional<bool> joinEinherjarNow(R5900Context *c,Runtime *rt,uint32_t id){
    if(id<30 || id>69)throw std::runtime_error(std::format("einherjar join: id {} outside 30..69",id));
    if(!c || !rt)throw std::runtime_error("native einherjar join has no CPU record");
    const auto word=[&](uint32_t at){const auto *p=vp2s::guestBytes(rt,at,4);uint32_t v=0;if(p)std::memcpy(&v,p,4);return v;};
    // mod003 resident (field mode): both functions compiled and their prologues in RAM (addiu sp, sp, -0x50 / -0x70).
    if(!rt->functions.generated(0x3c1d20) || !rt->functions.generated(0x3b5d50) || word(0x3c1d20)!=0x27bdffb0u || word(0x3b5d50)!=0x27bdff90u)
        return std::nullopt;
    // One out-call on a copy of the context (the engine's kernel.md 3b): the guest code runs to its return, no event
    // taken and no stop made. Without it a stop inside 3b5d50 dropped this frame and the menu called again on resume:
    // the same einherjar written into every free roster record until "roster full" (2026-12-03).
    auto *d=nativeCast<bozo::ee::Dispatcher>(rt->services);
    if(!d)throw std::runtime_error("native einherjar join has no dispatcher");
    R5900Context call=*c;
    const auto run=[&](uint32_t target){
        call.pc=target;call.r[31].ud[0]=0;
        decomp::moved::GuestCallScope moved(rt);   // records moved out of RAM back for the guest code
        d->beginOutcall(&call);
        try{bozo_call_indirect(rt->memory.flat(),&call,rt,target);}catch(...){d->endOutcall(&call);throw;}
        d->endOutcall(&call);
        if(call.pc!=0)throw std::runtime_error(std::format("native einherjar join: {:x} did not return",target));
    };
    call.r[4].ud[0]=0;run(0x3c1d20);
    const int32_t level=int32_t(call.r[2].uw[0]);
    call.r[4].ud[0]=0;call.r[5].sd[0]=int32_t(id);call.r[6].sd[0]=level;run(0x3b5d50);
    c->cycles=call.cycles;c->checkpoints=call.checkpoints;
    const bool took=call.r[2].uw[0]!=0;
    std::fprintf(stderr,"[vp2s:join] einherjar %u %s at level %d (camp menu, at once)\n",id,took?"joins":"refused (roster full)",level);
    return took;
}
namespace {
// The zone teleport (native_warp.h): at a step of the map interpreter (field manager +28).
void moveLeaderToZone(R5900Context *c,Runtime *rt,int32_t id){
    auto &m=rt->memory;
    const auto word=[&](uint32_t at){const auto *p=vp2s::guestBytes(rt,at,4);if(!p)throw std::runtime_error("native zone teleport outside RAM");uint32_t v;std::memcpy(&v,p,4);return v;};
    const auto real=[&](uint32_t at){const uint32_t v=word(at);float f;std::memcpy(&f,&v,4);return f;};
    const uint32_t manager=word(decomp::FieldManager::kPointer);
    if(!manager || word(manager+decomp::FieldManager::kInterpreter)!=c->r[16].uw[0])return;   // another interpreter: wait for the map's own
    const uint32_t leader=word(manager+decomp::FieldManager::kLeader),ring=word(manager+decomp::FieldManager::kZones);
    if(!leader || !ring)throw std::runtime_error("native zone teleport: the field has no leader or zone list");
    std::string seen;uint32_t zone=0;
    for(uint32_t z=word(ring+8),n=0;z!=ring;z=word(z+8)){
        if(++n>4096 || !z)throw std::runtime_error("native zone teleport: the zone ring does not close");
        const int32_t zid=int32_t(word(z+0x18));const auto *kind=vp2s::guestBytes(rt,z+0x90,1);
        seen+=std::format(" {}(kind {:x}, class {:x}{})",zid,kind?*kind:0,word(z),(word(z+0x1c)&2)?"":", off");
        if(zid==id && !zone)zone=z;
    }
    std::lock_guard lock(requests);zonePending.reset();
    if(!zone){std::fprintf(stderr,"[vp2s:zone] no zone %d on this map; zones:%s\n",id,seen.c_str());return;}
    // Inside 3aa5f0: centre x / z; y within [zone y - depth, zone y + the leader's height]: the zone's own y, which
    // is the floor the zone stands on (a clamp to the range's top dropped her above the floor, out of the map).
    const float x=real(zone+0x20),y=real(zone+0x24),z=real(zone+0x28);
    const float ly=y;
    for(auto [at,v]:{std::pair{leader+0xa0,x},{leader+0xa4,ly},{leader+0xa8,z}}){auto *p=vp2s::guestBytes(rt,at,4);std::memcpy(p,&v,4);}
    std::fprintf(stderr,"[vp2s:zone] leader %x moved into zone %d (kind %x, target %u) at (%.0f,%.0f,%.0f)\n",
        leader,id,*vp2s::guestBytes(rt,zone+0x90,1),word(zone+0x34),x,ly,z);
}
void moveLeaderTo(R5900Context *c,Runtime *rt,const std::array<float,3> &to){
    auto &m=rt->memory;
    const auto word=[&](uint32_t at){const auto *p=vp2s::guestBytes(rt,at,4);if(!p)throw std::runtime_error("native move outside RAM");uint32_t v;std::memcpy(&v,p,4);return v;};
    const uint32_t manager=word(decomp::FieldManager::kPointer);
    if(!manager || word(manager+decomp::FieldManager::kInterpreter)!=c->r[16].uw[0])return;   // the map interpreter's step only
    const uint32_t leader=word(manager+decomp::FieldManager::kLeader);if(!leader)throw std::runtime_error("native move: the field has no leader");
    {std::lock_guard lock(requests);movePending.reset();}
    for(unsigned i=0;i<3;++i)std::memcpy(vp2s::guestBytes(rt,leader+0xa0+4*i,4),&to[i],4);
    std::fprintf(stderr,"[vp2s:move] leader %x moved to (%.0f,%.0f,%.0f)\n",leader,to[0],to[1],to[2]);
}
}
bool nativeWarpPending(){std::lock_guard lock(requests);return pending.has_value();}
std::vector<WarpRow> loadWarpTable(const std::string &table){
    std::vector<WarpRow> rows;std::ifstream file(table);
    for(std::string line;std::getline(file,line);){if(line.empty() || line[0]=='#')continue;std::stringstream in(line);WarpRow r;
        if(in>>r.map>>r.entry>>r.x>>r.y>>r.z>>r.facing>>r.uses)rows.push_back(r);}
    return rows;
}
std::array<uint32_t,8> warpInstruction(const WarpRequest &r){
    return {0x3a07u,uint32_t(r.map),uint32_t(r.entry),uint32_t(r.x),uint32_t(r.y),uint32_t(r.z),uint32_t(r.camera),uint32_t(r.facing)};
}
// Step 3ee150 at the fetch "lw s1,0(a1)": a1 = the instruction, interpreter
// +604 = a1 + 4 (the handler's argument pointer), +18 = the script pc, which
// the step advances by 1 + count after a handler that returns 1 (op 0x3a does).
std::optional<bool> nativeWarpInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x3ee288)return std::nullopt;
    // Diagnostic: VP2S_BOZO_TRACE_SCRIPT_OP=HEX prints every instruction of that op any interpreter fetches (100: all ops).
    static const int traced=[]{const char *v=VP2S_ENV("VP2S_BOZO_TRACE_SCRIPT_OP");return v?int(std::strtol(v,nullptr,16)):-1;}();
    if(traced>=0 && rt)if(const auto *word=vp2s::guestBytes(rt,c->r[5].uw[0],4)){
        uint32_t w;std::memcpy(&w,word,4);
        if(int((w>>8)&0xff)==traced || traced==0x100){   // 100: every op
            std::string args;const unsigned count=w&0xff;
            for(unsigned i=0;i<count && i<8;++i)if(const auto *p=vp2s::guestBytes(rt,c->r[5].uw[0]+4+4*i,4)){uint32_t a;std::memcpy(&a,p,4);args+=std::format(" {:08x}",a);}
            uint32_t type=0;if(const auto *p=vp2s::guestBytes(rt,c->r[16].uw[0],4))std::memcpy(&type,p,4);
            auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);
            std::fprintf(stderr,"[vp2s:script] vblank %llu interpreter %x (class %x) op %x at %x:%s\n",d?(unsigned long long)d->kernel().vblankCount():0ull,
                         c->r[16].uw[0],type,unsigned((w>>8)&0xff),c->r[5].uw[0],args.c_str());
        }
    }
    if(c->r[5].uw[0]==kSnippet+4*snippetWords)if(auto *resume=vp2s::guestBytes(rt,kSnippet+4*snippetWords,8)){
        uint32_t tag,resumePc;std::memcpy(&tag,resume,4);std::memcpy(&resumePc,resume+4,4);
        if(tag==kResumeTag){
            // The battle handler advanced the injected pc and yielded; resume the script.
            auto *fields=vp2s::guestBytes(rt,c->r[16].uw[0],0x608);if(!fields)throw std::runtime_error("native battle outside owned RAM");
            uint32_t blob;std::memcpy(&blob,fields+0x600,4);
            const uint32_t at=blob+0x20+4*resumePc,args=at+4,cleared=0;
            std::memcpy(fields+0x18,&resumePc,4);std::memcpy(fields+0x604,&args,4);c->r[5].uw[0]=at;std::memcpy(resume,&cleared,4);
        }
    }
    std::optional<int32_t> zone;std::optional<std::array<float,3>> move;{std::lock_guard lock(requests);zone=zonePending;move=movePending;}
    if(zone)moveLeaderToZone(c,rt,*zone);
    if(move)moveLeaderTo(c,rt,*move);
    std::unique_lock lock(requests);
    if(!joinPending.empty()){
        // The map interpreter only (field manager +28), so a join armed in the camp menu runs once the field steps again.
        const uint32_t object=c->r[16].uw[0],at=c->r[5].uw[0];uint32_t manager=0,mapInterpreter=0;
        if(const auto *p=vp2s::guestBytes(rt,0x48e048,4))std::memcpy(&manager,p,4);
        if(manager)if(const auto *p=vp2s::guestBytes(rt,manager+0x28,4))std::memcpy(&mapInterpreter,p,4);
        // Not while it still runs an injected snippet (one join at a time; the next waits for the resumed script).
        if(manager && mapInterpreter==object && (at<kSnippet || at>=kSnippet+0x100)){
            auto *snippet=vp2s::guestBytes(rt,kSnippet,0x100);auto *fields=vp2s::guestBytes(rt,object,0x608);
            if(!snippet || !fields)throw std::runtime_error("native join outside owned RAM");
            uint32_t args,scriptPc,blob,var0,var1;std::memcpy(&args,fields+0x604,4);std::memcpy(&scriptPc,fields+0x18,4);std::memcpy(&blob,fields+0x600,4);
            std::memcpy(&var0,fields+0x428,4);std::memcpy(&var1,fields+0x42c,4);
            if(args!=at+4 || at!=blob+0x20+4*scriptPc)throw std::runtime_error("native join: interpreter fetch escaped step 3ee150's layout");
            const uint32_t id=joinPending.front();joinPending.pop_front();
            const auto words=joinInstructions(id,var0,var1);snippetWords=uint32_t(words.size());
            if(4*words.size()+8>0x100)throw std::runtime_error("native join snippet too long");
            std::memcpy(snippet,words.data(),4*words.size());
            std::memcpy(snippet+4*words.size(),&kResumeTag,4);std::memcpy(snippet+4*words.size()+4,&scriptPc,4);
            const uint32_t snippetPc=(kSnippet-blob-0x20)/4,newArgs=kSnippet+4;
            if(blob+0x20+4*snippetPc!=kSnippet)throw std::runtime_error("native join: blob not word aligned");
            std::memcpy(fields+0x18,&snippetPc,4);std::memcpy(fields+0x604,&newArgs,4);c->r[5].uw[0]=kSnippet;
            std::fprintf(stderr,"[vp2s:join] interpreter %x (script pc %x) joins einherjar %u\n",object,scriptPc,id);
            return false; // The compiled fetch and op handlers run the injected words as the game's own script.
        }
    }
    if(battlePending && !(battleHeld.load() && !onlineSession())){
        const uint32_t object=c->r[16].uw[0],at=c->r[5].uw[0];
        auto *snippet=vp2s::guestBytes(rt,kSnippet,40);auto *fields=vp2s::guestBytes(rt,object,0x608);
        if(!snippet || !fields)throw std::runtime_error("native battle outside owned RAM");
        uint32_t args,scriptPc,blob;std::memcpy(&args,fields+0x604,4);std::memcpy(&scriptPc,fields+0x18,4);std::memcpy(&blob,fields+0x600,4);
        if(args!=at+4 || at!=blob+0x20+4*scriptPc)throw std::runtime_error("native battle: interpreter fetch escaped step 3ee150's layout");
        const auto words=battleInstruction(*battlePending);snippetWords=uint32_t(words.size());
        std::memcpy(snippet,words.data(),4*words.size());
        std::memcpy(snippet+4*words.size(),&kResumeTag,4);std::memcpy(snippet+4*words.size()+4,&scriptPc,4);
        // pc such that blob + 0x20 + 4*pc = the snippet (32-bit wrap, as the handler's addu).
        const uint32_t snippetPc=(kSnippet-blob-0x20)/4,newArgs=kSnippet+4;
        if(blob+0x20+4*snippetPc!=kSnippet)throw std::runtime_error("native battle: blob not word aligned");
        std::memcpy(fields+0x18,&snippetPc,4);std::memcpy(fields+0x604,&newArgs,4);c->r[5].uw[0]=kSnippet;
        std::fprintf(stderr,"[vp2s:battle] interpreter %x (script pc %x) starts battle %u stage %u flags %08x\n",
            object,scriptPc,battlePending->battle,battlePending->stage,battlePending->flags);
        nativeBattleFromCommandLine=false;battlePending.reset();
        return false; // The compiled fetch, dispatch and op 0x38 handler run as the game's own code.
    }
    if(!pending)return false;
    const uint32_t object=c->r[16].uw[0],at=c->r[5].uw[0];
    auto *snippet=vp2s::guestBytes(rt,kSnippet,32);auto *fields=vp2s::guestBytes(rt,object,0x608);
    if(!snippet || !fields)throw std::runtime_error("native warp outside owned RAM");
    uint32_t args,scriptPc;std::memcpy(&args,fields+0x604,4);std::memcpy(&scriptPc,fields+0x18,4);
    if(args!=at+4)throw std::runtime_error("native warp: interpreter fetch escaped step 3ee150's layout");
    const auto words=warpInstruction(*pending);std::memcpy(snippet,words.data(),32);
    const uint32_t newArgs=kSnippet+4,rewound=scriptPc-8;
    std::memcpy(fields+0x604,&newArgs,4);std::memcpy(fields+0x18,&rewound,4);c->r[5].uw[0]=kSnippet;
    std::fprintf(stderr,"[vp2s:warp] interpreter %x (script pc %x) runs map change %d at (%d,%d,%d) facing %d entry %d\n",
        object,scriptPc,pending->map,pending->x,pending->y,pending->z,pending->facing,pending->entry);
    // Debug: VP2S_BOZO_WARP_FLAGS=hex[,hex...] sets those story flags (script variables 2000..4fff, bit n - 2000) with the
    // warp, so an arrival gated on the story (common script area 61 reads 259a) runs. The bits live in the save block
    // whose id is 3 in the table at 1d3690 (16 pointers, ids at +40), at +4 + n / 8 (3ed6a0's 2000-4fff case).
    if(const char *list=VP2S_ENV("VP2S_BOZO_WARP_FLAGS")){
        const uint32_t block=decomp::blockWithId(rt,decomp::kStoryBlock);
        if(!block)throw std::runtime_error("native warp flags: no story flag block (id 3) at 1d3690");
        for(const char *s=list;*s;){char *end;const auto flag=uint32_t(std::strtoul(s,&end,16));if(end==s)break;
            if(flag<0x2000 || flag>0x4fff)throw std::runtime_error("native warp flags: outside 2000..4fff");
            const uint32_t bit=flag-0x2000;   // through decomp::load / store: the story block may have moved out of RAM
            decomp::store<uint8_t>(rt,block+4+bit/8,uint8_t(decomp::load<uint8_t>(rt,block+4+bit/8)|(1u<<(bit&7))));std::fprintf(stderr,"[vp2s:warp] story flag %x set\n",flag);s=*end==','?end+1:end;}
    }
    // Debug: VP2S_BOZO_WARP_STORY=off:val[,off:val...] (hex) writes those words of the same story block (offsets from the
    // block, below 0x600: flags and story variables) with the warp, to replay a later story point from an earlier save
    // (PCSX2 parity: tools/pcsx2_warp_pnach.py takes the same list in STORY).
    if(const char *list=VP2S_ENV("VP2S_BOZO_WARP_STORY")){
        const uint32_t block=decomp::blockWithId(rt,decomp::kStoryBlock);
        if(!block)throw std::runtime_error("native warp story: no story block (id 3) at 1d3690");
        unsigned count=0;
        for(const char *s=list;*s;){char *end;const auto offset=uint32_t(std::strtoul(s,&end,16));
            if(end==s || *end!=':')throw std::runtime_error("native warp story: expected off:val");
            const char *v=end+1;const auto value=uint32_t(std::strtoul(v,&end,16));if(end==v)throw std::runtime_error("native warp story: expected off:val");
            if(offset>=0x600 || offset%4)throw std::runtime_error("native warp story: offset outside the block's flags and variables");
            decomp::store<uint32_t>(rt,block+offset,value);++count;s=*end==','?end+1:end;}
        std::fprintf(stderr,"[vp2s:warp] %u story block words written\n",count);
    }
    pending.reset();
    return false; // The compiled fetch, dispatch and op 0x3a handler run as the game's own code.
}
}
