// The cleaned routines' registry, the scrub that lets a run with them be compared, and their proof (clean.h).
#include "decomp/clean.h"

#include "decomp/objects.h"
#include "decomp/port_wraps.h"
#include "native_env.h"
#include "native_cast.h"
#include "native_math.h"
#include "native_random.h"

#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <memory>
#include <random>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <atomic>
#include <vector>

namespace vp2s { extern void (*g_untimedCount)(uint64_t (&)[2],bool); }   // native_particle_draws.cpp
namespace vp2s::decomp::clean {
// VU0's matrix inverse (its program at 0x2d0): Gauss and Jordan's way, a row at a time in its place, with no search for a
// pivot. One nearer to 0 than 0.00001 is taken as that far from it. (The last pivot's limit below 0 is another register's in
// the original, by a slip: minus the second row's x as it was given.)
Rows inverse(const q128 &a,const q128 &b,const q128 &c,const q128 &d){
    namespace vu=bozo::vu0;auto *ctx=g_call->ctx;uint32_t flags=0;
    Vector rows[4]={lanes(a),lanes(b),lanes(c),lanes(d)};
    constexpr uint32_t least=0x3727c5ac,one=0x3f800000,sign=0x80000000;
    const uint32_t slip=vu::subf(0,rows[1].u[0],flags);
    for(int n=0;n<4;++n){
        const uint32_t p=rows[n].u[n];
        const uint32_t pivot=bozo::ps2f::lt(p,sign)?bozo::ps2f::min(p,n==3?slip:least|sign):bozo::ps2f::max(p,least);
        const uint32_t part=vu::div(ctx,one,pivot);
        Vector &row=rows[n];uint32_t take[4];
        for(int k=0;k<4;++k)take[k]=vu::subf(0,rows[k].u[n],flags);
        vu::mul(ctx,row,row,vu::broadcast(part),XYZW);row.u[n]=vu::addf(0,part,flags);
        for(int k=0;k<4;++k)if(k!=n){
            const uint32_t others=XYZW&~(8u>>n);Vector of;
            vu::mul(ctx,of,row,vu::broadcast(take[k]),others);vu::add(ctx,rows[k],rows[k],of,others);
            rows[k].u[n]=vu::mulf(take[k],part,flags);}}
    return {{packed(rows[0]),packed(rows[1]),packed(rows[2]),packed(rows[3])}};
}
}
namespace vp2s::decomp {
bool (*g_portSites)(uint8_t *,R5900Context *,Runtime *,uint32_t)=nullptr;
namespace {
CleanRoutine *g_clean=nullptr;
std::vector<const CleanRoutine *> g_sorted;

auto key(const CleanRoutine &c){return std::tuple(c.address,c.guardAt,c.guard,c.guard2At,c.guard2);}
}

AddClean::AddClean(CleanRoutine &routine){routine.next=g_clean;g_clean=&routine;}

const CleanRoutine *findClean(const Routine &d){
    if(g_sorted.empty()){
        for(const CleanRoutine *c=g_clean;c;c=c->next)g_sorted.push_back(c);
        std::sort(g_sorted.begin(),g_sorted.end(),[](auto *a,auto *b){return key(*a)<key(*b);});
    }
    CleanRoutine want{};
    want.address=d.address;want.guardAt=d.guardAt;want.guard=d.guard;want.guard2At=d.guard2At;want.guard2=d.guard2;
    auto it=std::lower_bound(g_sorted.begin(),g_sorted.end(),&want,[](auto *a,auto *b){return key(*a)<key(*b);});
    if(it==g_sorted.end() || key(**it)!=key(want))return nullptr;
    if(static const char *const part=VP2S_ENV("VP2S_DECOMP_CLEAN_PART");part){   // lo-hi of the sorted list, to find the one that matters: the others enter as drafts
        static const auto range=[]{std::pair<size_t,size_t> r{0,0};std::sscanf(part,"%zu-%zu",&r.first,&r.second);return r;}();
        const size_t n=it-g_sorted.begin();
        if(n<range.first || n>=range.second)return nullptr;
        if(range.second-range.first==1)std::fprintf(stderr,"[vp2s:decomp] clean alone: 0x%06x guard %08x\n",d.address,d.guard);
    }
    return *it;
}

// VP2S_DECOMP_CLEAN_ONLY=lo-hi of the sorted list, with VP2S_DECOMP_SCRUB=1 and VP2S_DECOMP_DRAFTS=1: those run cleaned, the
// others as in the reference run, so that the one whose end state differs can be searched for.
bool cleanAnyway(const CleanRoutine &clean){
    static const char *const part=VP2S_ENV("VP2S_DECOMP_CLEAN_ONLY");
    if(!part)return false;
    static const auto range=[]{std::pair<size_t,size_t> r{0,0};std::sscanf(part,"%zu-%zu",&r.first,&r.second);return r;}();
    const size_t n=std::lower_bound(g_sorted.begin(),g_sorted.end(),&clean,[](auto *a,auto *b){return key(*a)<key(*b);})-g_sorted.begin();
    if(n<range.first || n>=range.second)return false;
    if(range.second-range.first==1){static bool once=false;if(!once){once=true;std::fprintf(stderr,"[vp2s:decomp] clean alone: 0x%06x guard %08x\n",clean.address,clean.guard);}}
    return true;
}

bool scrubbing(){static const char *const v=VP2S_ENV("VP2S_DECOMP_SCRUB");static const bool on=v && *v!='0';return on;}

void scrub(const CleanRoutine &clean,const Call &call){
    if(static const char *const part=VP2S_ENV("VP2S_DECOMP_SCRUB_PART");part){   // lo-hi of the sorted list: to find the one that matters
        static const auto range=[]{std::pair<size_t,size_t> r{0,0};std::sscanf(part,"%zu-%zu",&r.first,&r.second);return r;}();
        static bool told=false;if(!told){told=true;std::fprintf(stderr,"[vp2s:decomp] scrub %zu-%zu of %zu\n",range.first,range.second,g_sorted.size());}
        const size_t n=std::lower_bound(g_sorted.begin(),g_sorted.end(),&clean,[](auto *a,auto *b){return key(*a)<key(*b);})-g_sorted.begin();
        if(n<range.first || n>=range.second)return;
        if(range.second-range.first==1){static bool once=false;if(!once){once=true;std::fprintf(stderr,"[vp2s:decomp] scrub alone: 0x%06x guard %08x\n",clean.address,clean.guard);}}
    }
    R5900Context &c=*call.ctx;
    for(int r=1;r<32;++r){
        if(!(clean.wrote>>r&1) || (r>=16 && r<=23) || r>=26)continue;
        if(r==2 && clean.result=='i'){c.r[2].ud[1]=0;continue;}
        c.r[r].ud[0]=0x5c5c0000u+uint32_t(r);c.r[r].ud[1]=0;
    }
    for(int f=0;f<20;++f)if((clean.wroteFloats>>f&1) && (f || clean.result!='f'))c.fu[f]=0x3f800000u+uint32_t(f);
    if(clean.wrote&1)c.hi=c.lo=0x5c;
    if(clean.wrote>>26&1)c.facc=0;
    if(clean.wrote>>27&1)c.fcr31&=~(1u<<23);
    const uint32_t sp=call.sp();
    for(uint32_t at=4;at<=clean.frame;at+=4)call.store<uint32_t>(sp-at,0);
}

// ---- Calls out of the cleaned routines ---------------------------------------------------------------------------
namespace moved { unsigned scopesOpen();uint32_t scopeTarget(); }
namespace {
std::set<std::pair<uint32_t,uint32_t>> &tails(){static std::set<std::pair<uint32_t,uint32_t>> all;return all;}
const Routine *g_drafts=nullptr;       // proving: every bound draft: a jump into a shared tail runs that tail's
bozo::ee::Dispatcher *g_dispatcher=nullptr;
void provedCall(const Call &outer,uint32_t target,uint32_t site,uint32_t ints,uint32_t floats);
struct Free {R5900Context *ctx;uint64_t cycles,checkpoints;uint32_t ra,address;};
Free *g_free=nullptr;                  // the draft run free of time whose own code runs (none: timed code)
Timed *g_timed=nullptr;                // the calls out of such drafts
void keep(bool on){if(g_dispatcher && !g_drafts)g_dispatcher->keepStack(on);}
[[noreturn]] void lost(uint32_t target,uint32_t pc){
    std::fprintf(stderr,"[vp2s:decomp] a cleaned routine's call to 0x%06x went on at 0x%06x\n",target,pc);
    std::fflush(stderr);std::abort();}
}
// VP2S_DECOMP_TRACE_KEPT=1: the kept stacks a frame ended with (each keeps a state from being saved), by how the thread
// got there: host return addresses, as offsets into the executable.
namespace {
std::map<uint64_t,std::string> g_parked;uint64_t g_nextParked=1;
std::map<std::string,uint64_t> g_parkedAtFrames;
}
std::string hostChain(){
    std::string s;
#ifdef _WIN32
    void *p[48];const int n=RtlCaptureStackBackTrace(1,48,p,nullptr);const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    char text[24];for(int i=0;i<n;++i){std::snprintf(text,sizeof text," %llx",(unsigned long long)(reinterpret_cast<uintptr_t>(p[i])-base));s+=text;}
#endif
    return s;
}
bool tracingKept(){static const bool on=VP2S_ENV("VP2S_DECOMP_TRACE_KEPT")!=nullptr;return on;}
void sampleKept(){
    if(!tracingKept())return;
    static const bool once=[]{std::atexit([]{for(const auto &[chain,n]:g_parkedAtFrames)std::fprintf(stderr,"[vp2s:kept] %llu frames:%s\n",(unsigned long long)n,chain.c_str());});return true;}();(void)once;
    for(const auto &[id,chain]:g_parked)++g_parkedAtFrames[chain];
}
void installClean(Runtime &rt){
    g_untimedCount=[](uint64_t (&n)[2],bool back){if(g_free){auto &a=back?g_free->cycles:n[0],&b=back?g_free->checkpoints:n[1];a=back?n[0]:g_free->cycles;b=back?n[1]:g_free->checkpoints;}};
    g_dispatcher=static_cast<bozo::ee::Dispatcher *>(rt.services);
    g_dispatcher->keepStacks=true;
    g_dispatcher->stackSwitched=[](uint64_t (&w)[8],bool leaving){
        if(leaving){
            if(moved::scopesOpen()){std::fprintf(stderr,"[vp2s:decomp] a thread waits inside a moved-record scope (call to 0x%06x)\n",moved::scopeTarget());std::fflush(stderr);std::abort();}
            w[0]=reinterpret_cast<uintptr_t>(clean::g_call);w[1]=clean::g_stack;w[2]=reinterpret_cast<uintptr_t>(g_free);w[3]=reinterpret_cast<uintptr_t>(g_timed);
            if(tracingKept())w[4]=g_nextParked,g_parked[g_nextParked++]=hostChain();
            clean::g_call=nullptr;clean::g_stack=0;g_free=nullptr;g_timed=nullptr;
        }else{clean::g_call=reinterpret_cast<const Call *>(w[0]);clean::g_stack=uint32_t(w[1]);g_free=reinterpret_cast<Free *>(w[2]);g_timed=reinterpret_cast<Timed *>(w[3]);if(tracingKept())g_parked.erase(w[4]);}
    };
}
void runFree(const Routine &draft,const Call &call){
    R5900Context &c=*call.ctx;Free *const outer=g_free;const uint64_t limit=c.cycleLimit;
    Free f{&c,outer?outer->cycles:c.cycles,outer?outer->checkpoints:c.checkpoints,c.r[31].uw[0],draft.address};
    g_free=&f;c.cycleLimit=~0ull;keep(true);
    draft.body(call);
    keep(false);g_free=outer;
    c.cycles=f.cycles;c.checkpoints=f.checkpoints;
    if(outer){outer->cycles=f.cycles;outer->checkpoints=f.checkpoints;c.cycleLimit=~0ull;}
    else if(g_dispatcher)g_dispatcher->updateLimit(&c);
    else c.cycleLimit=limit;
}
bool beginTimed(const R5900Context *ctx,Runtime *rt,uint32_t target,const void *key){
    // (ra as on entry: a run on into a shared tail, if the cleaned routine has that in its own code. Else it makes a call of it, timed.)
    if(!g_free || (ctx->r[31].uw[0]==g_free->ra && tails().count({g_free->address,target})) || isPlain(rt,target))return false;
    R5900Context &c=*g_free->ctx;
    c.cycles=g_free->cycles;c.checkpoints=g_free->checkpoints;
    g_timed=new Timed{g_timed,key,g_free};g_free=nullptr;
    if(g_dispatcher)g_dispatcher->updateLimit(&c);
    bozo::checkpoint(rt->memory.flat(),&c,rt,0,target);   // as Bridge's
    return true;
}
void endTimed(const void *key){
    if(!g_timed || g_timed->key!=key)return;
    Timed *const t=g_timed;g_timed=t->outer;g_free=static_cast<Free *>(t->free);delete t;
    g_free->cycles=g_free->ctx->cycles;g_free->checkpoints=g_free->ctx->checkpoints;
    g_free->ctx->cycleLimit=~0ull;
}
namespace {
struct Changes {uint32_t ints,floats;bool returns;};
std::map<uint32_t,Changes> &changes(){static std::map<uint32_t,Changes> all;return all;}
std::multimap<uint32_t,std::vector<uint32_t>> &tables(){static std::multimap<uint32_t,std::vector<uint32_t>> all;return all;}
std::map<std::pair<std::string,uint32_t>,std::string> &homes(){static std::map<std::pair<std::string,uint32_t>,std::string> m;return m;}
std::map<uint32_t,std::map<std::string,int>> &ports(){static std::map<uint32_t,std::map<std::string,int>> all;return all;}   // (overlays share addresses)
extern std::string g_here;
// The register a site sets: the running module's own site there; -5000 when that module has none (`any`: then any module's).
constexpr int kNoSite=-5000;
int portOf(uint32_t pc,bool any){
    const auto at=ports().find(pc);if(at==ports().end())return kNoSite;
    if(at->second.size()>1 || !any)if(const auto own=at->second.find(g_here);own!=at->second.end())return own->second;
    return any?at->second.begin()->second:kNoSite;
}
// The one register more a site's handler sets (0: none).
std::map<uint32_t,std::map<std::string,int>> &gives(){static std::map<uint32_t,std::map<std::string,int>> all;return all;}
int givesAt(uint32_t pc){
    const auto at=gives().find(pc);if(at==gives().end())return 0;
    const auto own=at->second.find(g_here);return own!=at->second.end()?own->second:ports()[pc].size()==1?at->second.begin()->second:0;
}
void provedPort(R5900Context *ctx,uint32_t pc,uint32_t sp,uint32_t ints,uint32_t floats,const uint64_t *r,const uint32_t *f,bool &taken,uint64_t &left);
[[noreturn]] void provedForever();
uint32_t provedDraw();
uint64_t g_portLeft=0,g_portGave=0;
}
namespace clean {
PortSite::PortSite(const char *module,u32 pc,int to,int more){ports()[pc][module]=to;if(more)gives()[pc][module]=more;}
i64 portGave(){return i64(g_portGave);}
i64 portLeft(){return i64(g_portLeft);}
f32 portLeftReal(){return f32::raw(u32(g_portLeft));}
f32 randomDraw(){
    if(g_drafts)return f32::raw(provedDraw());
    auto *const dispatcher=vp2s::nativeCast<bozo::ee::Dispatcher>(g_call->rt->services);
    auto *const owner=dispatcher?vp2s::nativeCast<RandomOwner>(&dispatcher->host()):nullptr;
    if(!owner)throw std::runtime_error("a random draw needs the port's stream");
    return f32(owner->proceduralRandom().next());
}
i32 portRun(u32 pc,u32 at,u32 own,u32 sp,u32 ints,u32 floats,const u64 *given){
    R5900Context &c=*g_call->ctx;
    const int to=portOf(pc,true),more=givesAt(pc);
    uint64_t r[32]={};uint32_t f[32]={};
    for(int i=1;i<32;++i)if(ints>>i&1)r[i]=*given++;
    for(int i=0;i<32;++i)if(floats>>i&1)f[i]=uint32_t(*given++);
    bool taken=false;
    if(g_drafts){provedPort(&c,pc,sp,ints,floats,r,f,taken,g_portLeft);return taken;}
    struct Kept {R5900Context &c;decltype(c.r) r;uint32_t fu[32],pc;
        explicit Kept(R5900Context &x):c(x),pc(x.pc){std::memcpy(&r,&x.r,sizeof r);std::memcpy(fu,x.fu,sizeof fu);}
        ~Kept(){std::memcpy(&c.r,&r,sizeof r);std::memcpy(c.fu,fu,sizeof fu);c.pc=pc;}} kept(c);
    const bool mark=scrubbing();
    // (gp, k0, k1 are the game's one value; ra is known once a call has come back: the pc it came back to.)
    for(int i=1;i<32;++i)if(i<26 || i==30){if(ints>>i&1)c.r[i].ud[0]=r[i];else if(mark)c.r[i].ud[0]=0x5c5c5c00u+uint32_t(i);}
    for(int i=0;i<32;++i){if(floats>>i&1)c.fu[i]=f[i];else if(mark)c.fu[i]=0x5c5c5c00u+uint32_t(i);}
    c.r[29].ud[0]=Call::sx32(sp);c.pc=at;
    // At a call's own place the return address is set already; and these ask from where their routine was called (all calls to it go
    // through a table, which tells: runBound).
    static const std::unordered_map<u32,u32> coming{{0x22f160,0x22f164},{0x24769c,0x2476a0}};
    static const std::unordered_set<u32> asks{0x2bd9b0,0x2bdac0};
    if(const auto call=coming.find(pc);call!=coming.end())c.r[31].ud[0]=call->second;
    else if(asks.contains(pc)){}
    else if(!at || at==own){if(mark)c.r[31].ud[0]=0x5c5c5c1fu;}else c.r[31].ud[0]=Call::sx32(at);
    uint64_t was[32];uint32_t wasReal[32];
    for(int i=0;i<32;++i)was[i]=c.r[i].ud[0];
    std::memcpy(wasReal,c.fu,sizeof wasReal);
    taken=bozo_native_instruction(g_call->ram,&c,g_call->rt,pc);
    // The image loader's entry and exit do their instruction themselves: its frame made, its return address read back.
    if(pc==0x29cc30 || pc==0x29cf30){const int n=pc==0x29cc30?29:31;c.r[n].ud[0]=was[n];taken=false;}
    const auto bad=[&](const char *what,int n){std::fprintf(stderr,"[vp2s:decomp] the port's handler at 0x%06x %s%d\n",pc,what,n);std::fflush(stderr);std::abort();};
    if(taken && to==-2)bad("took an instruction that is always done, ",to);
    for(int i=1;i<32;++i)if(c.r[i].ud[0]!=was[i] && i!=to && i!=more)bad("changed register ",i);
    for(int i=0;i<32;++i)if(c.fu[i]!=wasReal[i] && i+32!=to)bad("changed float register ",i);
    if(more)g_portGave=c.r[more].ud[0];
    g_portLeft=to>=32?c.fu[to-32]:to>=0?c.r[to].ud[0]:0;
    return taken;
}
AddTail::AddTail(u32 address,u32 end){tails().emplace(address,end);}
AddHome::AddHome(const char *module,u32 address,const char *symbol){homes().emplace(std::pair(std::string(module),address),symbol);}
AddTable::AddTable(u32 address,std::initializer_list<u32> targets){tables().emplace(address,std::vector<uint32_t>(targets));}
AddOut::AddOut(u32 address,u32 ints,u32 floats,bool returns){changes()[address]={ints,floats,returns};}
void neverBack(){
    std::fprintf(stderr,"[vp2s:decomp] a C++ exception the game does not handle came back to its thrower\n");
    std::fflush(stderr);std::abort();
}
void stopsHere(i32 pc){
    if(g_drafts)provedForever();
    char text[80];std::snprintf(text,sizeof text,"the game stopped itself at 0x%06x (its own endless loop)",u32(pc));
    throw std::runtime_error(text);
}
void interrupts(i32 on){bozo_set_interrupts(g_call->ram,g_call->ctx,g_call->rt,on!=0);}
void waitWhile(i32 at){
    if(U8[at]==0)return;
    if(g_drafts)provedForever();
    Bridge draft{0x29e080};draft.whole(4)=at-0x50;draft.run();          // mod001 29e080, kept as the draft: just this loop, at a0 + 50
}
// The prover: what the cleaned side called through its bridges this round (told with a difference in memory).
static std::vector<std::pair<u32,u32>> g_asked;
// VP2S_DECOMP_POINTERS=FILE: each call through a pointer once, with the arguments given: "call's return address, routine, its address,
// integer registers, float registers". tools/vp2_check_pointers.py holds them against what the routines read: the proof does not
// see an argument that is missing.
static void notePointer(Runtime *rt,u32 site,u32 target,u32 ints,u32 floats){
    static const char *const path=VP2S_ENV("VP2S_DECOMP_POINTERS");
    if(!path || site==target)return;
    static std::set<std::tuple<u32,std::string,u32,u32>> seen;
    const char *const name=symbolAt(rt,target);
    if(!seen.emplace(site,name[0]=='-'?std::to_string(target):name,ints,floats).second)return;
    if(FILE *const f=std::fopen(path,"a")){std::fprintf(f,"%x %s %x %x %x\n",site,name,target,ints,floats);std::fclose(f);}
}
const bool g_noteWide=VP2S_ENV("VP2S_DECOMP_NOT_WORDS")!=nullptr;
void noteWide(const Call &call,void (*run)(const Call &),u32 ints,u32 whole){
    const CleanRoutine *routine=nullptr;
    static std::set<std::pair<void (*)(const Call &),u32>> seen;
    for(u32 i=0;i<ints;++i){
        const uint64_t v=call.arg64(int(i));
        if(v==uint64_t(Call::sx32(uint32_t(v))) || !seen.emplace(run,i).second)continue;
        static const std::unordered_map<void *,const CleanRoutine *> all=[]{
            std::unordered_map<void *,const CleanRoutine *> m;for(const CleanRoutine *c=g_clean;c;c=c->next)m.emplace(reinterpret_cast<void *>(c->run),c);return m;}();
        if(!routine){const auto it=all.find(reinterpret_cast<void *>(run));if(it==all.end())return;routine=it->second;}
        if(FILE *const f=std::fopen(VP2S_ENV("VP2S_DECOMP_NOT_WORDS"),"a")){
            std::fprintf(f,"%x %x %x %u %s %llx %x\n",routine->address,routine->guard,routine->guard2,i,whole>>i&1?"i64":"i32",(unsigned long long)v,uint32_t(call.ctx->r[31].ud[0]));std::fclose(f);}}
}
void Bridge::noteResult(int r){
    static std::set<std::pair<u32,u32>> seen;
    const uint64_t v=regs_.r[r].ud[0];
    if(v==uint64_t(Call::sx32(uint32_t(v))) || g_drafts || !seen.emplace(site_,target_).second)return;
    if(FILE *const f=std::fopen(VP2S_ENV("VP2S_DECOMP_NOT_WORDS"),"a")){
        std::fprintf(f,"%x 0 0 8 result %llx %x\n",target_,(unsigned long long)v,site_);std::fclose(f);}
}
Bridge::Bridge(u32 target,bool direct):regs_(*g_call->ctx),target_(target),direct_(direct),site_(target),sp_(regs_.r[29].uw[0]),ra_(regs_.r[31].uw[0]){}
Bridge::~Bridge()=default;
void Bridge::run(){
    const Call *const outer=g_call;const u32 stack=g_stack;
    regs_.r[29].ud[0]=Call::sx32(stack);
    const Call call{outer->ram,&regs_,outer->rt};
    if(g_drafts){
        if(g_marking)regs_.r[2].ud[0]=uint64_t(int64_t(kLeftover));    // (a callee that gives nothing back leaves what was there)
        if(g_marking && !(floats_&1))regs_.fu[0]=u32(kLeftover);
        g_asked.emplace_back(target_,site_);
        provedCall(*outer,target_,site_,ints_,floats_);regs_.r[29].ud[0]=Call::sx32(sp_);regs_.r[31].ud[0]=Call::sx32(ra_);g_call=outer;g_stack=stack;return;}
    notePointer(outer->rt,site_,target_,ints_,floats_);
    keep(true);
    bool left;
    if(!g_drafts && isPlain(outer->rt,target_)){      // cleaned too (a method): as a call from one to the other
        regs_.r[31].ud[0]=site_;
        left=!runBound(outer->ram,&regs_,outer->rt,target_) || regs_.pc!=site_;
    }else left=direct_?call.direct(target_,site_,0):call.guest(target_,site_,0);
    keep(false);
    if(left)lost(target_,regs_.pc);
    regs_.r[29].ud[0]=Call::sx32(sp_);regs_.r[31].ud[0]=Call::sx32(ra_);
    g_call=outer;g_stack=stack;
}
}

// ---- The proof ---------------------------------------------------------------------------------------------------
namespace {
// Why a round ended early. Only a draft's read outside memory may leave the clean one running on (it drops reads whose
// value nothing uses); anything else that is not the same on both sides is a difference.
enum class Why {none,read,write,runsOn,noDraft,other,call};
// "unread TARGET REGISTER reason" lines of tools/vp2_clean_wrong_methods.txt: what a handler or a routine is given there by
// the cleaned side is nothing that it reads (a caller that knows so gives 0). "reads TARGET REGISTER...": a handler that reads
// these and no other (32 and up: the floats). For a method the site of the call may stand in the target's place.
bool unread(uint32_t target,int reg){
    static const std::set<std::pair<uint32_t,int>> all=[]{
        std::set<std::pair<uint32_t,int>> got;const char *const path=VP2S_ENV("VP2S_DECOMP_PROVE_WRONG");
        if(FILE *const f=path?std::fopen(path,"r"):nullptr){
            char line[300];unsigned at;int r;
            while(std::fgets(line,sizeof line,f)){
                int n=0;
                if(std::sscanf(line,"unread %x r%d",&at,&r)==2)got.emplace(at,r);
                else if(std::sscanf(line,"reads %x%n",&at,&n)==1){
                    std::set<int> these;
                    for(int more=0;std::sscanf(line+n," r%d%n",&r,&more)==1;n+=more)these.insert(r);
                    for(r=1;r<64;++r)if(r!=29 && !these.count(r))got.emplace(at,r);}}
            std::fclose(f);}
        return got;}();
    return all.count({target,reg})!=0;
}
// Whether a call by an address in memory leads to a method that the original would not ask for there: a made-up object can be
// of any class, or a word that only happens to be a routine's address. Such a routine may read what its caller never gives, so
// it does not run: both forms go on from the same made-up answer, and what they gave it is compared.
// VP2S_DECOMP_PROVE_SLOTS (tools/vp2_method_slots.py) tells the slot each site asks for, the slots each method lies in, what
// the classes of the object's type have there where the text tells the type, and ("loose") the sites that nothing tells about.
// VP2S_DECOMP_PROVE_WRONG=<file>: more of them by hand, "site target" lines (tools/vp2_clean_wrong_methods.txt).
bool wrongMethod(uint32_t site,uint32_t target){
    static const std::set<std::pair<uint32_t,uint32_t>> wrong=[]{
        std::set<std::pair<uint32_t,uint32_t>> all;const char *const path=VP2S_ENV("VP2S_DECOMP_PROVE_WRONG");
        if(FILE *const f=path?std::fopen(path,"r"):nullptr){
            char line[300];unsigned site,target;
            while(std::fgets(line,sizeof line,f))if(std::sscanf(line,"%x %x",&site,&target)==2)all.emplace(site,target);
            std::fclose(f);}
        return all;}();
    static std::map<uint32_t,std::set<uint32_t>> methods,sites,families;
    static std::set<uint32_t> loose;
    static std::set<std::pair<uint32_t,uint32_t>> fixed;   // (another overlay's call to a fixed place, with the same return address)
    static const bool known=[]{
        const char *const path=VP2S_ENV("VP2S_DECOMP_PROVE_SLOTS");
        FILE *const f=path?std::fopen(path,"r"):nullptr;
        if(path && !f){std::fprintf(stderr,"[prove] no slots file %s\n",path);std::_Exit(5);}
        if(!f)return false;
        char kind[8];unsigned at,slot;
        while(std::fscanf(f," %7s %x %x",kind,&at,&slot)==3){
            if(kind[0]=='l')loose.insert(at);else if(kind[1]=='i' && kind[2]=='x')fixed.emplace(at,slot);
            else (kind[0]=='m'?methods:kind[0]=='s'?sites:families)[at].insert(slot);}
        std::fclose(f);return true;}();
    if(wrong.count({site,target}))return true;
    if(!known || fixed.count({site,target}))return false;
    if(loose.count(site))return true;
    const auto asked=sites.find(site);
    if(asked==sites.end())return false;
    const auto has=methods.find(target);
    if(has==methods.end() || std::none_of(asked->second.begin(),asked->second.end(),[&](uint32_t slot){return has->second.count(slot)!=0;}))return true;
    const auto of=families.find(site);
    return of!=families.end() && !of->second.count(target);
}
struct Nowhere {Why why;};
std::string g_module;                  // the module of the routine being proven ("mod001::")
std::string g_here;                    // ... and of the draft that runs
std::string moduleOf(const Routine &r){
    const std::string s=r.symbol;      // "mod001::fn_...": the hand-written ones name a class, and are the main program's
    return s.starts_with("mod") && s.find("::")==6?s.substr(0,8):"main::";
}
std::map<uint32_t,std::vector<const Routine *>> g_at;
// The big program part an overlay runs beside (an enemy's: the battle), told by whom its calls go to most. An address of
// several parts is that one's, whoever asks: the draft's side asks from inside it, the cleaned side from the overlay.
const std::string &companion(){
    static std::map<std::string,std::string> all;
    const auto [it,fresh]=all.try_emplace(g_module);
    if(fresh){
        std::map<std::string,int> votes;int most=0;
        for(const auto &[key,symbol]:homes())if(key.first==g_module && symbol.starts_with("mod") && !symbol.starts_with("mod001::") && !symbol.starts_with(g_module))++votes[symbol.substr(0,8)];
        for(const auto &[module,n]:votes)if(n>most){most=n;it->second=module;}}
    return it->second;
}
const Routine *draftAt(uint32_t address){
    if(g_at.empty())for(const Routine *r=g_drafts;r;r=r->next)if(!std::string_view(r->symbol).starts_with("census:"))g_at[r->address].push_back(r);
    const auto it=g_at.find(address);
    if(it==g_at.end())return nullptr;
    const Routine *main=nullptr;
    const auto home=homes().find({g_here,address}),proven=homes().find({g_module,address});
    const Routine *beside=nullptr;
    const Routine *own=nullptr;            // a pointer into the proven routine's module that a routine of main's was given
    for(const Routine *r:it->second){
        if(std::string_view(r->symbol).starts_with(g_here) || (home!=homes().end() && home->second==r->symbol))return r;
        if(std::string_view(r->symbol).starts_with("main::"))main=r;
        if(std::string_view(r->symbol).starts_with(g_module) || (proven!=homes().end() && proven->second==r->symbol))own=r;
        if(!companion().empty() && std::string_view(r->symbol).starts_with(companion()))beside=r;
    }
    return main?main:own?own:beside?beside:it->second.size()==1?it->second.front():nullptr;
}
// A call out of what is proven (a draft with no cleaned form, a method, a library): nothing runs. The draft's side logs
// it; the cleaned side must make the same calls with the same arguments; both go on from the same made-up results.
struct Out {bool own;uint32_t target;uint64_t r[32];uint32_t f[32];uint64_t after[32];uint32_t fafter[32];};
std::vector<Out> g_outs;
size_t g_outAt=0;
uint64_t g_a0=0;                       // a0 as the draft found it (on entry, after a call)
bool g_second=false;                   // the cleaned side runs
// The last read outside memory: where it read, after how many calls out, and (VP2S_DECOMP_PROVE_LOG) from where.
uint32_t g_badRead=0;size_t g_badCalls=0;
size_t g_lostRounds=0;                 // rounds given up because the draft's own saved return address was written over
size_t g_wrongRounds=0;                // rounds given up because a made-up object asked for a method no class has there
size_t g_leftoverRounds=0;             // rounds given up because a callee followed a leftover (the mark) as a place
std::vector<std::string> g_cleanCalls;  // VP2S_DECOMP_PROVE_LOG: the cleaned side's calls out of this round
bool g_trail=false;void *g_badFrom[12]={};unsigned g_badDepth=0;
std::string g_callDiffers;
bool isTemporary(int r){return (r>0 && r<16) || r==24 || r==25;}
// `drafted`: made by a draft's code (a method the cleaned side reaches through the call table): its arguments are not told.
void outCall(uint8_t *ram,R5900Context *ctx,uint32_t target,uint32_t ints,uint32_t floats,bool drafted=false){
    const auto known=changes().find(target);
    const Changes change=known==changes().end()?Changes{4u,1u,true}:known->second;
    if(!change.returns)throw Nowhere{Why::other};
    if(!g_second){
        if(g_outs.size()>=4000)throw Nowhere{Why::runsOn};
        Out o{};o.target=target;o.own=ctx->r[4].ud[0]!=g_a0;
        for(int r=0;r<32;++r)o.r[r]=ctx->r[r].ud[0];
        for(int f=0;f<32;++f)o.f[f]=ctx->fu[f];
        const uint64_t seed=(uint64_t(target)<<20^g_outs.size())*0x9e3779b97f4a7c15ull;
        if(change.ints>>2&1)ctx->r[2].ud[0]=Call::sx32((seed>>60)<6?uint32_t(seed>>40&1):(seed>>60)<12?0x100000u+(uint32_t(seed>>30)%0x1e00000u&~15u):uint32_t(seed>>32)&0xffu);
        const float v=float(int32_t(seed>>33&0xffffu)-0x8000)/64.f;if(change.floats&1)std::memcpy(&ctx->fu[0],&v,4);
        for(int r=0;r<32;++r)o.after[r]=ctx->r[r].ud[0];
        for(int f=0;f<32;++f)o.fafter[f]=ctx->fu[f];
        g_outs.push_back(o);g_a0=o.after[4];
    }else{
        char text[160];
        if(g_trail){std::snprintf(text,sizeof text,"\n   clean %zu 0x%x from 0x%x a0 0x%llx a1 0x%llx",g_outAt,target,uint32_t(ctx->r[31].ud[0]),(unsigned long long)ctx->r[4].ud[0],(unsigned long long)ctx->r[5].ud[0]);
            g_cleanCalls.push_back(text);}
        if(g_outAt>=g_outs.size() || g_outs[g_outAt].target!=target){
            std::snprintf(text,sizeof text,"call %zu goes to 0x%x, the draft's to 0x%x",g_outAt,target,g_outAt<g_outs.size()?g_outs[g_outAt].target:0u);
            g_callDiffers=text;
#ifdef _WIN32
            if(g_trail){void *from[14]={};const unsigned n=CaptureStackBackTrace(1,14,from,nullptr);
                for(unsigned i=0;i<n;++i){std::snprintf(text,sizeof text,"\n   from %llx",(unsigned long long)((char *)from[i]-(char *)GetModuleHandleA(nullptr)+0x140000000ull));g_cleanCalls.push_back(text);}}
#endif
            throw Nowhere{Why::call};}
        const Out &o=g_outs[g_outAt++];
        for(int r=1;r<32;++r)if((ints>>r&1) && o.r[r]!=ctx->r[r].ud[0] && ctx->r[r].ud[0]!=uint64_t(clean::kLeftover) && !unread(target,r) && !unread(uint32_t(o.r[31]),r)){
            std::snprintf(text,sizeof text,"call %zu to 0x%x: r%d draft 0x%llx clean 0x%llx, by the call before 0x%x",g_outAt-1,target,r,(unsigned long long)o.r[r],(unsigned long long)ctx->r[r].ud[0],uint32_t(o.r[31]));
            g_callDiffers=text;throw Nowhere{Why::call};}
        if(!drafted && o.own && !(ints>>4&1) && known==changes().end() && !unread(uint32_t(o.r[31]),4)){      // a method's object, set and not handed over
            std::snprintf(text,sizeof text,"call %zu to 0x%x: a0 is not given",g_outAt-1,target);
            g_callDiffers=text;throw Nowhere{Why::call};}
        for(int f=0;f<32;++f)if((floats>>f&1) && o.f[f]!=ctx->fu[f] && ctx->fu[f]!=uint32_t(clean::kLeftover) && !unread(target,32+f) && !unread(uint32_t(o.r[31]),32+f)){
            std::snprintf(text,sizeof text,"call %zu to 0x%x: f%d draft 0x%x clean 0x%x",g_outAt-1,target,f,o.f[f],ctx->fu[f]);
            g_callDiffers=text;throw Nowhere{Why::call};}
        if((ints>>29&1)==0 && uint32_t(o.r[29])!=ctx->r[29].uw[0]){
            std::snprintf(text,sizeof text,"call %zu to 0x%x: sp draft 0x%x clean 0x%x",g_outAt-1,target,uint32_t(o.r[29]),ctx->r[29].uw[0]);
            g_callDiffers=text;throw Nowhere{Why::call};}
        for(int r=1;r<32;++r)if(isTemporary(r))ctx->r[r].ud[0]=o.after[r];
        for(int f=0;f<20;++f)ctx->fu[f]=o.fafter[f];
    }
    // It writes where its first arguments point: a value read before the call is not the one after it.
    const Out &o=g_second?g_outs[g_outAt-1]:g_outs.back();
    for(int r=4;r<6;++r){
        const uint32_t p=uint32_t(o.r[r])&~3u;
        if(p<0x100000u || p>0x1f00000u)continue;
        const auto table=[](uint32_t at){for(const auto &[t,to]:tables())if(at>=t && at<t+4*to.size())return true;return false;};
        // A place on the caller's own stack is a result to fill in: one slot, all of it. What it left unwritten would be read
        // as whatever each form had there before, and a word past it can be a register the draft saved.
        const bool local=p>=0x1f70000u && p<0x1f80000u;
        for(uint32_t k=0;k<(local?0x10u-(p&15u):0x20u);k+=4)if((local || ((o.after[2]>>(k/4)^k/4)&1)) && !table(p+k)){const uint32_t w=uint32_t((o.target+k+r)*0x9e3779b1u)>>20;std::memcpy(ram+p+k,&w,4);}
    }
    ctx->pc=ctx->r[31].uw[0];
}
bool memoryCall(uint32_t target){return target==0x132c88 || target==0x132e40 || target==0x137460;}
// Nothing but memory: an access outside it ends that round. For the routines that so end every time (they follow a pointer in
// a pointer in a pointer), rounds where the outside is memory too: a word there is made up from its address, the same for both
// forms, and what is written there is kept apart and compared.
bool g_outside=false;
uint32_t outsideWord(uint32_t address);
constexpr uint32_t kDraftFrame=0x2000u;
void fillFresh(uint8_t *ram,uint32_t from,uint32_t to);
struct Outside {
    std::map<uint32_t,uint32_t> written;   // by word
    unsigned accesses=0;
    uint32_t word(uint32_t at)const{const auto it=written.find(at);return it==written.end()?outsideWord(at):it->second;}
    void read(uint32_t address,uint32_t size,void *to){
        if(++accesses>20000)throw Nowhere{Why::runsOn};
        for(uint32_t i=0;i<size;++i){const uint32_t a=address+i,w=word(a&~3u);static_cast<uint8_t *>(to)[i]=uint8_t(w>>(8*(a&3u)));}
    }
    void write(uint32_t address,uint32_t size,const void *from){
        if(++accesses>20000)throw Nowhere{Why::runsOn};
        for(uint32_t i=0;i<size;++i){const uint32_t a=address+i,shift=8*(a&3u);
            written[a&~3u]=(word(a&~3u)&~(255u<<shift))|uint32_t(static_cast<const uint8_t *>(from)[i])<<shift;}
    }
    void clear(){written.clear();accesses=0;}
};
struct ProofServices : bozo::RuntimeServices {
    int depth=0;
    Outside outside;
    uint32_t running=0;                    // the routine whose draft runs (its shared ends are its own)
    void unknownTarget(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target)override{
        if(memoryCall(target)){   // copy, fill, cache flush: the engine's own
            const uint32_t to=ctx->r[4].uw[0],from=ctx->r[5].uw[0],n=ctx->r[6].uw[0];
            // (Outside, where a word is made up: a length or a place that is no memory's does nothing, in both forms.)
            const bool nowhere=g_outside && (n>0x100000u || to<0x100000u || to>0x1e00000u || (target==0x132c88 && (from<0x100000u || from>0x1e00000u)));
            if(target!=0x137460 && !nowhere){
                if(n>0x100000u || to<0x100000u || to>0x1f00000u)throw Nowhere{Why::write};
                if(target==0x132e40)std::memset(ram+to,int(from&255u),n);
                else{if(from<0x100000u || from>0x1f00000u)throw Nowhere{Why::read};std::memmove(ram+to,ram+from,n);}
            }
            ctx->r[2].ud[0]=Call::sx32(to);ctx->pc=ctx->r[31].uw[0];return;
        }
        const Routine *r=draftAt(target);
        // A run on into a shared end, not a call: unless it comes back into the routine itself (another program part has
        // the run on, at the same two addresses).
        const uint32_t back=ctx->r[31].uw[0];const auto after=g_at.upper_bound(running);
        const bool jump=tails().count({running,target})!=0 && !(back>running && after!=g_at.end() && back<after->first);
        if(!r || !r->body || (!jump && (!findClean(*r) || wrongMethod(ctx->r[31].uw[0],target)))){
            if(jump)throw Nowhere{Why::noDraft};
            outCall(ram,ctx,target,0,0,true);return;}
        if(depth>400)throw Nowhere{Why::runsOn};   // tails that jump to each other: a loop
        Call call{ram,ctx,rt};call.resumedAt=target;
        const uint32_t outer=running;if(!jump)running=target;
        fillFresh(ram,ctx->r[29].uw[0]-kDraftFrame,ctx->r[29].uw[0]);
        const std::string here=g_here;g_here=moduleOf(*r);
        ++depth;r->body(call);--depth;
        g_here=here;
        running=outer;
        if(!call.left)ctx->pc=ctx->r[31].uw[0];   // back at its caller
    }
    bool jump(uint8_t *,R5900Context *c,Runtime *,uint32_t target)override{   // through a table: its words must be there still
        static const std::set<uint32_t> known=[]{std::set<uint32_t> s;for(const auto &[at,t]:tables())s.insert(t.begin(),t.end());return s;}();
        if(target==c->r[31].uw[0])return false;   // a routine that called itself goes back to its caller
        if(!known.count(target))throw Nowhere{Why::other};
        return false;
    }
    void yield(uint8_t *,R5900Context *,Runtime *)override{throw Nowhere{Why::runsOn};}
    void syscall(uint8_t *,R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    void breakpoint(uint8_t *,R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    void trap(uint8_t *,R5900Context *,Runtime *)override{throw Nowhere{Why::other};}
    void unimplemented(uint8_t *,R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    void eret(uint8_t *,R5900Context *,Runtime *)override{throw Nowhere{Why::other};}
    uint32_t cop0Read(R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    void cop0Write(R5900Context *,Runtime *,uint32_t,uint32_t)override{throw Nowhere{Why::other};}
    bool cop0Condition(R5900Context *,Runtime *)override{throw Nowhere{Why::other};}
    void vu0CallMicroprogram(uint8_t *,R5900Context *c,Runtime *,uint32_t entry)override{if(!vu0Program(c,entry))throw Nowhere{Why::other};}
    uint32_t vu0ControlRead(R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    void vu0ControlWrite(R5900Context *,Runtime *,uint32_t,uint32_t)override{throw Nowhere{Why::other};}
    void ioRead(R5900Context *,Runtime *,uint32_t address,uint32_t size,uint64_t *value)override{
        if(g_outside){value[0]=0;if(size>8)value[1]=0;outside.read(address,size,value);return;}
        g_badRead=address;g_badCalls=g_second?g_outAt:g_outs.size();
#ifdef _WIN32
        if(g_trail)g_badDepth=CaptureStackBackTrace(1,12,g_badFrom,nullptr);
#endif
        throw Nowhere{Why::read};}
    void ioWrite(R5900Context *,Runtime *,uint32_t address,uint32_t size,const uint64_t *value)override{
        if(g_outside){outside.write(address,size,value);return;}
        g_badRead=address;g_badCalls=g_second?g_outAt:g_outs.size();
#ifdef _WIN32
        if(g_trail)g_badDepth=CaptureStackBackTrace(1,12,g_badFrom,nullptr);
#endif
        throw Nowhere{Why::write};}
};

// The port's handlers do not run: the draft's side writes down the registers and gets a made-up answer, the cleaned side must
// give the same registers (those it says it knows) at the same handlers, and gets the same.
void provedForever(){throw Nowhere{Why::runsOn};}
void provedPort(R5900Context *ctx,uint32_t pc,uint32_t sp,uint32_t ints,uint32_t floats,const uint64_t *r,const uint32_t *f,bool &taken,uint64_t &left){
    const int to=portOf(pc,true);
    char text[160];
    if(!g_second){
        if(g_outs.size()>=4000)throw Nowhere{Why::runsOn};
        Out o{};o.target=pc;
        for(int i=0;i<32;++i){o.r[i]=ctx->r[i].ud[0];o.f[i]=ctx->fu[i];}
        const uint64_t seed=(uint64_t(pc)<<20^g_outs.size())*0x9e3779b97f4a7c15ull;
        o.after[0]=to!=-2 && (seed>>62)==1;o.after[1]=to>=32?uint32_t(seed>>40&0xffffu)|0x3f800000u:Call::sx32(uint32_t(seed>>36&0xffu));
        g_outs.push_back(o);
        taken=o.after[0];left=o.after[1];
        if(const int more=givesAt(pc))g_outs.back().after[2]=ctx->r[more].ud[0]=(seed>>60&3)?o.r[more]:Call::sx32(uint32_t(seed>>20&0xffu));
        return;
    }
    if(g_outAt>=g_outs.size() || g_outs[g_outAt].target!=pc){
        std::snprintf(text,sizeof text,"the port's handler %zu is at 0x%x, the draft's at 0x%x",g_outAt,pc,g_outAt<g_outs.size()?g_outs[g_outAt].target:0u);
        g_callDiffers=text;throw Nowhere{Why::call};}
    const Out &o=g_outs[g_outAt++];
    for(int i=1;i<32;++i)if((ints>>i&1) && o.r[i]!=r[i] && r[i]!=uint64_t(clean::kLeftover) && !unread(pc,i)){
        std::snprintf(text,sizeof text,"the port's handler at 0x%x: r%d draft 0x%llx clean 0x%llx",pc,i,(unsigned long long)o.r[i],(unsigned long long)r[i]);
        g_callDiffers=text;throw Nowhere{Why::call};}
    for(int i=0;i<32;++i)if((floats>>i&1) && o.f[i]!=f[i] && f[i]!=uint32_t(clean::kLeftover) && !unread(pc,32+i)){
        std::snprintf(text,sizeof text,"the port's handler at 0x%x: f%d draft 0x%x clean 0x%x",pc,i,o.f[i],f[i]);
        g_callDiffers=text;throw Nowhere{Why::call};}
    if(uint32_t(o.r[29])!=sp){
        std::snprintf(text,sizeof text,"the port's handler at 0x%x: sp draft 0x%x clean 0x%x",pc,uint32_t(o.r[29]),sp);
        g_callDiffers=text;throw Nowhere{Why::call};}
    taken=o.after[0];left=o.after[1];
    if(const int more=givesAt(pc)){g_portGave=o.after[2];if(!ints)ctx->r[more].ud[0]=o.after[2];}
}
// A random draw: any number from 1 up to 2, the same for both sides, in the same order among all they ask for.
uint32_t provedDraw(){
    constexpr uint32_t kDraw=0x4b1f043c;
    if(!g_second){
        if(g_outs.size()>=4000)throw Nowhere{Why::runsOn};
        Out o{};o.target=kDraw;o.after[1]=uint32_t(((uint64_t(kDraw)<<20^g_outs.size())*0x9e3779b97f4a7c15ull)>>41)|0x3f800000u;
        g_outs.push_back(o);return uint32_t(o.after[1]);
    }
    if(g_outAt>=g_outs.size() || g_outs[g_outAt].target!=kDraw){g_callDiffers="a random draw the draft does not make there";throw Nowhere{Why::call};}
    return uint32_t(g_outs[g_outAt++].after[1]);
}
// VP2S_DECOMP_PROVE_HANDLERS=<images dir>,<file of "address module" lines>: only those routines, each over its module's own
// code (the port's maths handlers know their places by it), the draft with those handlers and the cleaned one without.
struct Handlers {
    std::string images;
    std::set<std::string> routines;        // "mod001::fn_1fa9e0"
    uint64_t served=0,refused=0;
    std::set<std::string> met;             // the handlers that answered in this round
    std::map<std::string,std::pair<uint64_t,uint64_t>> rounds;   // each: rounds that ended alike, and not
    void round(bool alike){for(const std::string &n:met)++(alike?rounds[n].first:rounds[n].second);met.clear();}
    std::string refusal;                   // the last handler that would not work on what is made up
    Handlers(){
        const char *spec=VP2S_ENV("VP2S_DECOMP_PROVE_HANDLERS");if(!spec)return;
        const std::string text=spec;const size_t comma=text.rfind(',');images=text.substr(0,comma);
        std::ifstream in(text.substr(comma+1));std::string at,module;
        while(in>>at>>module)routines.insert(module+"::fn_"+at);
    }
    void load(uint8_t *ram,const std::string &module)const{
        std::ifstream in(images+"/"+module+".elf",std::ios::binary);
        const std::vector<char> d((std::istreambuf_iterator<char>(in)),{});
        const auto get=[&](size_t at,int size){uint32_t v=0;std::memcpy(&v,d.data()+at,size);return v;};
        if(d.size()<0x34){std::fprintf(stderr,"[prove] no image of %s\n",module.c_str());std::_Exit(5);}
        for(unsigned i=0;i<get(0x2c,2);++i){
            const size_t h=get(0x1c,4)+i*size_t(get(0x2a,2));
            const uint32_t from=get(h+4,4),to=get(h+8,4),n=get(h+16,4);
            if(get(h,4)==1 && from+uint64_t(n)<=d.size() && to+uint64_t(n)<=bozo::kFlatBytes)std::memcpy(ram+to,d.data()+from,n);}
    }
};
Handlers &handlers(){static Handlers h;return h;}
struct ProofPort : bozo::port::Host {
    bozo::libs::Libraries &libraries()override{throw Nowhere{Why::other};}
    void frameEnd(Runtime *,R5900Context *)override{throw Nowhere{Why::other};}
    bool callLibrary(Runtime *,R5900Context *,uint32_t)override{throw Nowhere{Why::other};}
    bool nativeInstruction(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t pc)override{
        if(portOf(pc,false)==kNoSite){                 // (one no cleaned routine asks: none of what is proven)
            if(handlers().routines.empty())return false;
            try{const bool did=g_portSites && g_portSites(ram,ctx,rt,pc);handlers().served+=did;if(did)handlers().met.insert(vp2s::nativeMathName());return did;}
            catch(const std::exception &e){++handlers().refused;handlers().refusal=e.what();throw Nowhere{Why::other};}
        }
        if(const int to=portOf(pc,false);to==-3)return true;
        else if(to<-3){ctx->r[-4-to]={};ctx->r[-4-to].uw[0]=provedDraw();return true;}
        bool taken=false;uint64_t left=0;       // (the cleaned side gets here in a draft it reached through the call table)
        provedPort(ctx,pc,ctx->r[29].uw[0],0,0,ctx->r[0].ud,ctx->fu,taken,left);
        if(const int to=portOf(pc,false);taken && to>=32)ctx->fu[to-32]=uint32_t(left);else if(taken && to>=0)ctx->r[to].ud[0]=left;
        return taken;
    }
};

void provedCall(const Call &outer,uint32_t target,uint32_t site,uint32_t ints,uint32_t floats){
    const Routine *r=memoryCall(target)?nullptr:draftAt(target);
    // (site==target: a jump, its place not told. The number can be some call's return address in another program part.)
    if(!memoryCall(target) && (!r || !r->body || !findClean(*r) || (site!=target && wrongMethod(site,target))))return outCall(outer.ram,outer.ctx,target,ints,floats);
    outer.ctx->r[31].ud[0]=8;             // (not the proven routine's own return)
    outer.rt->services->unknownTarget(outer.ram,outer.ctx,outer.rt,target);
}

using Random=std::mt19937_64;
// A jump table within an object's reach: read as a class's table it would give a real routine for a method.
bool nearTable(uint32_t p){
    static const std::set<uint32_t> at=[]{std::set<uint32_t> s;for(const auto &[t,to]:tables())s.insert(t);return s;}();
    const auto next=at.lower_bound(p>=0x400u?p-0x400u:0u);
    return next!=at.end() && *next<p+0x400u;
}
uint32_t place(uint32_t v,uint32_t range){uint32_t p=0x100000u+(v%range&~15u);while(nearTable(p))p+=0x400u;return p;}
// A word as the game's memory has them: mostly pointers to somewhere mapped, small numbers, floats, flags.
uint32_t g_pointers=0;   // more of the words pointers, for the routines that follow several (the second pass)
uint32_t g_small=0;      // more of them small numbers, for the routines that count up to one
uint32_t g_floats=0;     // more of them floats, for the routines with vector maths (Handlers)
uint32_t word(Random &g){
    const uint64_t r=g();const uint32_t v=uint32_t(r>>32);uint32_t kind=uint32_t(r&15);
    if((r>>8&15)<g_small)return v&3u;
    if((r>>12&15)<g_floats)kind=13;
    if((r>>4&15)<g_pointers)kind=0;
    if(kind<8){const uint32_t p=place(v,0x1e00000u);return g_at.count(p) || changes().count(p) || memoryCall(p)?p+4:p;}   // (no routine's: a method that ran for real)
    if(kind<11)return v&15u;
    if(kind<12)return v&255u;
    if(kind<13)return uint32_t(-int32_t(v&31u));
    if(kind<15){const float f=float(int32_t(v&0xffffu)-0x8000)/float(1u<<(v>>28));uint32_t b;std::memcpy(&b,&f,4);return b;}
    return v;
}

// The stack's made-up words from `from` to `to`, by their address (Frame; and under a draft's stack as it is entered, for its
// frame of whatever size): a local that a stand-in callee left unset is then the same in both forms.
constexpr uint32_t kStackTop=0x1f80000u,kStackSize=0x10000u;
void fillFresh(uint8_t *ram,uint32_t from,uint32_t to){
    static const std::vector<uint32_t> words=[]{Random g(20261224);std::vector<uint32_t> w(kStackSize/4);for(uint32_t &x:w)x=word(g);return w;}();
    from=std::max(from,kStackTop-kStackSize);to=std::min(to,kStackTop);
    if(from<to)std::memcpy(ram+from,reinterpret_cast<const uint8_t *>(words.data())+(from-(kStackTop-kStackSize)),to-from);
}

uint32_t outsideWord(uint32_t address){
    static std::map<uint32_t,uint32_t> made;
    static uint32_t of=0;if(const uint32_t how=g_pointers<<8|g_small;how!=of){of=how;made.clear();}
    const auto it=made.find(address);if(it!=made.end())return it->second;
    if(made.size()>200000)made.clear();
    Random g(address*0x9e3779b97f4a7c15ull);return made[address]=word(g);
}

struct Side {
    Runtime rt;ProofServices services;ProofPort port;R5900Context ctx;
    uint8_t *ram(){return rt.memory.flat();}
    Side(){rt.services=&services;rt.port=&port;}
};

constexpr uint32_t kProofStack=0x1f80000u;

// The pages either memory has written since the two were last equal, so that making them equal again (tens of thousands of
// times) copies and compares those, not 32 MB. The whole pages of both are read-only until their first write, which the
// proof's handler notes here (Windows; elsewhere everything counts as written).
struct Pages {
    static constexpr size_t kPage=4096,kCount=bozo::kFlatBytes/kPage+2;
    uint8_t *ram[2]={};
    std::vector<uint32_t> list;            // pages counted from each memory's own start, in the order of their first write
    std::vector<uint8_t> dirty=std::vector<uint8_t>(kCount);   // 4: in the list
    bool on=false;
    // The page of the host's `page` within a memory: the copies are apart by any distance, so a guest page may lie over two.
    static uint8_t *hostPage(uint8_t *p){return reinterpret_cast<uint8_t *>(uintptr_t(p)&~uintptr_t(kPage-1));}
    void add(uint32_t page){if(page<kCount && !(dirty[page]&4)){dirty[page]|=4;list.push_back(page);}}
#ifdef _WIN32
    void protect(uint8_t *at,DWORD how){DWORD was;if(!VirtualProtect(at,kPage,how,&was))std::abort();}
#endif
    void start(uint8_t *a,uint8_t *b){
        ram[0]=a;ram[1]=b;std::memcpy(b,a,bozo::kFlatBytes);
#ifdef _WIN32
        list.reserve(kCount);
        for(uint8_t *m:ram){
            uint8_t *from=hostPage(m+kPage-1),*to=hostPage(m+bozo::kFlatBytes);DWORD was;
            if(!VirtualProtect(from,size_t(to-from),PAGE_READONLY,&was))std::abort();
        }
        on=true;
#endif
    }
#ifdef _WIN32
    // A write to a page of ours still read-only: noted, and let through.
    bool fault(uint8_t *at){
        if(!on)return false;
        for(uint8_t *m:ram){
            uint8_t *from=hostPage(m+kPage-1),*to=hostPage(m+bozo::kFlatBytes);
            if(at<from || at>=to)continue;
            uint8_t *const page=hostPage(at);
            protect(page,PAGE_READWRITE);
            const uint32_t first=uint32_t(page-m);
            add(first/kPage);add((first+kPage-1)/kPage);
            return true;
        }
        return false;
    }
#endif
    // Each written page, `f(start,bytes)`; with the ends of the memories, which share host pages with others' data.
    template<class F> void each(F &&f)const{
        if(!on){f(0u,uint32_t(bozo::kFlatBytes));return;}
        for(const uint32_t page:list){const uint32_t at=page*uint32_t(kPage);if(at<bozo::kFlatBytes)f(at,std::min<uint32_t>(kPage,bozo::kFlatBytes-at));}
        if(!(dirty[0]&4))f(0u,uint32_t(kPage));
        const uint32_t last=uint32_t(bozo::kFlatBytes-1)/uint32_t(kPage);
        for(uint32_t page=last-1;page<=last;++page)if(!(dirty[page]&4))f(page*uint32_t(kPage),std::min<uint32_t>(kPage,bozo::kFlatBytes-page*uint32_t(kPage)));
    }
    // Both as they were at `keep`: each routine starts from the same memory, whatever was proven before it, so that its
    // verdict is its own (and its callees').
    std::vector<uint8_t> first,changed=std::vector<uint8_t>(kCount);
    std::vector<uint32_t> since;
    void keep(){level();first.assign(ram[0],ram[0]+bozo::kFlatBytes);for(const uint32_t p:since)changed[p]=0;since.clear();}
    void restart(){
        level();
        if(!on){std::memcpy(ram[0],first.data(),bozo::kFlatBytes);std::memcpy(ram[1],first.data(),bozo::kFlatBytes);return;}
        const std::vector<uint32_t> pages=since;
        const auto back=[&](uint32_t at,uint32_t n){for(uint8_t *m:ram)if(std::memcmp(m+at,first.data()+at,n))std::memcpy(m+at,first.data()+at,n);};
        for(const uint32_t page:pages){const uint32_t at=page*uint32_t(kPage);if(at<bozo::kFlatBytes)back(at,std::min<uint32_t>(kPage,bozo::kFlatBytes-at));}
        back(0,uint32_t(kPage));back(uint32_t(bozo::kFlatBytes-2*kPage),uint32_t(2*kPage));   // (the ends, whose writes are not all noted)
        level();
        for(const uint32_t p:since)changed[p]=0;
        since.clear();
        static unsigned turns=0;
        if(++turns%500==0 && std::memcmp(ram[0],first.data(),bozo::kFlatBytes)){std::fprintf(stderr,"[prove] the page notes missed a write (restart)\n");std::fflush(stderr);std::_Exit(5);}
    }
    // Where the two first differ (bozo::kFlatBytes: nowhere).
    uint32_t differ()const{
        uint32_t first=bozo::kFlatBytes;
        each([&](uint32_t at,uint32_t n){if(at<first && std::memcmp(ram[0]+at,ram[1]+at,n)){while(ram[0][at]==ram[1][at])++at;first=at;}});
        return first;
    }
    // The second as the first again.
    void level(){
        if(!on){std::memcpy(ram[1],ram[0],bozo::kFlatBytes);return;}
#ifdef _WIN32
        std::vector<uint32_t> ends;                 // (apart: the copies may add a neighbour, equal in both)
        each([&](uint32_t at,uint32_t){ends.push_back(at);});
        for(const uint32_t at:ends){const uint32_t n=std::min<uint32_t>(kPage,bozo::kFlatBytes-at);if(std::memcmp(ram[1]+at,ram[0]+at,n))std::memcpy(ram[1]+at,ram[0]+at,n);}
        for(uint8_t *m:ram){
            uint8_t *from=hostPage(m+kPage-1),*to=hostPage(m+bozo::kFlatBytes);
            for(const uint32_t page:list)for(uint8_t *h=hostPage(m+page*kPage);h<m+(page+1)*kPage;h+=kPage)if(h>=from && h<to)protect(h,PAGE_READONLY);
        }
        for(const uint32_t page:list){dirty[page]=0;if(!(changed[page])){changed[page]=1;since.push_back(page);}}
        list.clear();
        // Now and then the whole of both, against a write that was not noted.
        static unsigned turns=0;
        if(++turns%1000==0 && std::memcmp(ram[0],ram[1],bozo::kFlatBytes)){std::fprintf(stderr,"[prove] the page notes missed a write\n");std::fflush(stderr);std::_Exit(5);}
#endif
    }
}g_pages;

// VP2S_DECOMP_PROVE_MEMORY=<image>[,<image>...]: the game's own memory at some scene's end (VP2S_BOZO_END_RAM's .inplace),
// for the routines that made-up memories never bring to their end (they walk lists and rows whose ends are not there). The
// arguments are then objects found in it: mostly of the classes whose tables name the routine.
struct RealMemory {
    static constexpr uint32_t kTables=0x151c80u,kTablesEnd=0x1c8000u,kFrom=0x1c8b80u,kTo=0x1f00000u;
    std::vector<uint32_t> any,mine;        // places holding a class table's address, and those of the routine's own classes
    bool on=false;
    static uint32_t at(const uint8_t *m,uint32_t p){uint32_t w;std::memcpy(&w,m+p,4);return w;}
    void read(const uint8_t *m){
        any.clear();on=true;
        for(uint32_t p=kFrom;p<kTo;p+=4){const uint32_t w=at(m,p);if(w>=kTables && w<kTablesEnd && !(w&3) && at(m,w+8)>=0x100000u && at(m,w+8)<0x560000u)any.push_back(p);}
    }
    // The table pointer is not always an object's first word (sub-objects, bases with fields before it): the object's
    // start is guessed as the nearest heap block head before it, one time in three.
    void choose(const uint8_t *m,uint32_t routine){
        mine.clear();std::vector<uint32_t> in;
        for(uint32_t p=kTables;p<kTablesEnd;p+=4)if(at(m,p)==routine)in.push_back(p);
        if(!in.empty())for(const uint32_t p:any){const uint32_t t=at(m,p);for(const uint32_t q:in)if(t<=q && q-t<0x180u){mine.push_back(p);break;}}
    }
    static uint32_t start(const uint8_t *m,uint32_t p){
        for(uint32_t q=p&~15u;q>kFrom && p-q<0x4000u;q-=16)if(at(m,q-4)==0x4d655279u)return q;   // (a block's head ends in this)
        return p;
    }
    uint64_t argument(const uint8_t *m,Random &g,int r){
        const uint32_t how=uint32_t(g())&15u,pick=uint32_t(g());
        if(r==4 && !mine.empty() && how<13){const uint32_t p=mine[pick%mine.size()];return how<9?p:start(m,p);}
        if(how<8 && !any.empty()){const uint32_t p=any[pick%any.size()];return how<4?p:start(m,p);}
        if(how<10 && !any.empty()){const uint32_t p=start(m,any[pick%any.size()]),w=at(m,p+(uint32_t(g())&0x1fcu));if(w>=kFrom && w<kTo)return w&~3u;}
        return pick%(how&1?4u:40u);
    }
}g_real;

// "judged SYMBOL TEXT reason" lines there: a difference that was read, and what it says; any other of that routine still counts.
bool judged(const char *symbol,const std::string &what){
    static const std::multimap<std::string,std::string> all=[]{
        std::multimap<std::string,std::string> got;const char *const path=VP2S_ENV("VP2S_DECOMP_PROVE_WRONG");
        if(FILE *const f=path?std::fopen(path,"r"):nullptr){
            char line[300],name[80],text[80];
            while(std::fgets(line,sizeof line,f))if(std::sscanf(line,"judged %79s %79s",name,text)==2){std::replace(text,text+std::strlen(text),'_',' ');got.emplace(name,text);}
            std::fclose(f);}
        return got;}();
    for(auto [at,end]=all.equal_range(symbol);at!=end;++at)if(what.find(at->second)!=std::string::npos)return true;
    return false;
}
// "unset SYMBOL REGISTER reason" lines there: a saved register that the routine reads before it sets it, on a way that only a
// made-up state takes. The cleaned one has 0 there, so the original starts with 0 in it too.
const std::vector<int> &unset(const char *symbol){
    static const auto all=[]{
        std::map<std::string,std::vector<int>> got;const char *const path=VP2S_ENV("VP2S_DECOMP_PROVE_WRONG");
        if(FILE *const f=path?std::fopen(path,"r"):nullptr){
            char line[300],name[80];int r;
            while(std::fgets(line,sizeof line,f))if(std::sscanf(line,"unset %79s r%d",name,&r)==2)got[name].push_back(r);
            std::fclose(f);}
        return got;}();
    static const std::vector<int> none;const auto it=all.find(symbol);return it==all.end()?none:it->second;
}
struct Verdict {bool ok=true;unsigned savedLost=0,ran=0,ended=0,unread=0,why[7]={};std::string what;};

// VP2S_DECOMP_PROVE_WATCH=<symbol>: where the two memories differ before each of its rounds, and at its difference.
void tellMemory(const Routine &draft,const char *when,unsigned round,Side &a,Side &b){
    static const char *const watch=VP2S_ENV("VP2S_DECOMP_PROVE_WATCH");
    if(!watch || std::string_view(draft.symbol)!=watch || !std::memcmp(a.ram(),b.ram(),bozo::kFlatBytes))return;
    int told=0;
    for(uint32_t at=0;at<bozo::kFlatBytes && told<16;at+=4){uint32_t x,y;std::memcpy(&x,a.ram()+at,4);std::memcpy(&y,b.ram()+at,4);
        if(x!=y){++told;std::fprintf(stderr,"[prove] %s round %u: 0x%x draft 0x%x clean 0x%x\n",when,round,at,x,y);}}
}
// VP2S_DECOMP_PROVE_LOG: the draft's calls out of the round, for a difference.
std::string callLog(){
    std::string all;if(!g_trail)return all;char text[200];
    for(size_t i=0;i<clean::g_asked.size() && i<60;++i){
        std::snprintf(text,sizeof text,"\n   asks 0x%x from 0x%x",clean::g_asked[i].first,clean::g_asked[i].second);all+=text;}
    for(size_t i=0;i<g_outs.size() && i<60;++i){const Out &o=g_outs[i];
        std::snprintf(text,sizeof text,"\n   call %zu 0x%x from 0x%x sp 0x%x a0 0x%llx a1 0x%llx a2 0x%llx gives 0x%llx",i,o.target,uint32_t(o.r[31]),uint32_t(o.r[29]),(unsigned long long)o.r[4],(unsigned long long)o.r[5],(unsigned long long)o.r[6],(unsigned long long)o.after[2]);all+=text;}
    return all;
}
Verdict proveOne(const Routine &draft,const CleanRoutine &clean,Side &a,Side &b,unsigned rounds,unsigned seed=0){
    Verdict v;
    Random g((draft.address+uint64_t(seed)*0x100000000ull)*0x9e3779b97f4a7c15ull+draft.guard);
    auto start=std::make_unique<R5900Context>();
    // The jump tables near its own code (several modules have one at an address: theirs whose code is nearest).
    for(auto it=tables().begin();it!=tables().end();){
        const uint32_t at=it->first;const std::vector<uint32_t> *best=&it->second;
        const auto away=[&](const std::vector<uint32_t> &t){return std::abs(int64_t(t[0])-int64_t(draft.address));};
        for(;it!=tables().end() && it->first==at;++it)if(away(it->second)<away(*best))best=&it->second;
        std::memcpy(a.ram()+at,best->data(),best->size()*4);std::memcpy(b.ram()+at,best->data(),best->size()*4);
    }
    for(unsigned round=0;round<rounds;++round){
        R5900Context &c=*start;handlers().met.clear();
        for(int r=1;r<32;++r){c.r[r].ud[0]=Call::sx32(word(g));c.r[r].ud[1]=g();}
        // Every other round the first arguments are surely places.
        if(round&1)for(int r=4;r<6;++r)c.r[r].ud[0]=place(uint32_t(g()),0x1d00000u);
        for(int f=0;f<32;++f)c.fu[f]=word(g);
        if(g_real.on)for(int r=4;r<12;++r)c.r[r].ud[0]=g_real.argument(a.ram(),g,r);
        c.r[29].ud[0]=kProofStack;c.r[31].ud[0]=0x100000;
        for(const int r:unset(draft.symbol))if(r<32)c.r[r].ud[0]=0;else c.fu[r-32]=0;
        c.hi=g();c.lo=g();
        a.rt.cop0Status=b.rt.cop0Status=round>>1&1?0x70010001u:0x70000001u;   // interrupts let in, or not
        c.cycleLimit=320000;   // a draft's loop that runs on ends here (yield): 10,000 turns
        // Fresh words around the first arguments, some equal to each other so that equality tests go both ways.
        for(int r=4;r<8 && !g_real.on;++r){
            const uint32_t p=uint32_t(c.r[r].ud[0])&~3u;
            if(p<0x100000u || p>0x1f00000u)continue;
            for(uint32_t k=0;k<0x400;k+=4){const uint32_t w=(g()&7)?word(g):0u;
                std::memcpy(a.ram()+p+k,&w,4);std::memcpy(b.ram()+p+k,&w,4);}
        }
        tellMemory(draft,"before",round,a,b);
        a.ctx=c;b.ctx=c;a.services.depth=b.services.depth=0;a.services.running=b.services.running=draft.address;g_here=g_module;a.services.outside.clear();b.services.outside.clear();g_outs.clear();g_a0=c.r[4].ud[0];g_outAt=0;g_second=false;g_callDiffers.clear();g_cleanCalls.clear();
        Why enda=Why::none,endb=Why::none;
        Call ca{a.ram(),&a.ctx,&a.rt};const Call cb{b.ram(),&b.ctx,&b.rt};
        ca.resumedAt=draft.address;
        fillFresh(a.ram(),kProofStack-kDraftFrame,kProofStack);fillFresh(b.ram(),kProofStack-kDraftFrame,kProofStack);clean::g_freshFrames=true;
        try{draft.body(ca);}catch(const Nowhere &e){enda=e.why;}
        ++v.why[int(enda)];
        const bool on=enda==Why::runsOn || enda==Why::noDraft || enda==Why::other;   // nothing to compare with (and a loop that runs on would not end)
        clean::g_asked.clear();g_second=true;g_here=g_module;b.services.depth=0;      // (a draft that ended early left them as they were there)
        if(!on)try{clean.run(cb);}catch(const Nowhere &e){endb=e.why;}
        clean::g_call=nullptr;clean::g_freshFrames=false;
        char text[160];
        // A made-up pointer into the draft's own stack: a return address written over, and the draft came back elsewhere
        // (the cleaned one has none there). It did not run to its end: no round to compare.
        if(ca.left && enda==Why::none && a.ctx.pc!=0x100000u){++v.ended;++g_lostRounds;g_pages.level();continue;}
        // Whether the two did something else in this round.
        const unsigned ranBefore=v.ran,endedBefore=v.ended;
        bool nowhere=false;                    // the two differ below the program: what lies behind a pointer that is nothing
        const auto differs=[&]{
            if(!on && enda==Why::none && endb==Why::none && g_outAt!=g_outs.size())g_callDiffers="it makes fewer calls than the draft";
            // (After a read outside memory that ended the draft alone, the cleaned one goes on to calls the log does not have.)
            if(!g_callDiffers.empty() && (enda!=Why::read || g_outAt<g_outs.size())){
                tellMemory(draft,"at the difference in",round,a,b);
                std::snprintf(text,sizeof text,"round %u: %s (ended %d and %d; call %zu of the draft's %zu)",round,g_callDiffers.c_str(),int(enda),int(endb),g_outAt,g_outs.size());v.ok=false;v.what=text;
                std::snprintf(text,sizeof text,"; the draft %s at 0x%x, ra 0x%x, sp 0x%x, %llu cycles",ca.left?"left":"ended",uint32_t(a.ctx.pc),uint32_t(a.ctx.r[31].ud[0]),uint32_t(a.ctx.r[29].ud[0]),(unsigned long long)a.ctx.cycles);v.what+=text;
                if(VP2S_ENV("VP2S_DECOMP_PROVE_LOG"))for(size_t i=0;i<g_outs.size() && i<g_outAt+2;++i){const Out &o=g_outs[i];
                    std::snprintf(text,sizeof text,"\n   call %zu 0x%x from 0x%x (s0 %x s1 %x s4 %x) a0 0x%llx a1 0x%llx a2 0x%llx a3 0x%llx own %d",i,o.target,uint32_t(o.r[31]),uint32_t(o.r[16]),uint32_t(o.r[17]),uint32_t(o.r[20]),
                        (unsigned long long)o.r[4],(unsigned long long)o.r[5],(unsigned long long)o.r[6],(unsigned long long)o.r[7],o.own);v.what+=text;}
                if(g_trail)for(const std::string &t:g_cleanCalls)v.what+=t;
                v.what+=callLog();
                return true;}
            // A made-up method pointer can be some routine that follows a register the call only had left over: the draft's leftover
            // is a place by chance, the cleaned side's is the mark. Nothing the original's caller meant: no round to compare.
            // (That place by chance can be outside memory too: the draft then ends at a write there, the cleaned one at the mark.)
            if(!on && (enda==Why::none || enda==Why::write) && (endb==Why::read || endb==Why::write) && g_badRead-(uint32_t(clean::kLeftover)-0x8000u)<0x10000u){
                ++v.ended;++g_leftoverRounds;g_pages.level();return false;}
            if(!on && enda!=endb && enda!=Why::read){
                std::snprintf(text,sizeof text,"round %u: the draft ended early for %d, the clean one for %d",round,int(enda),int(endb));
                v.ok=false;v.what=text;
                std::snprintf(text,sizeof text," (the last bad access at 0x%x after %zu calls of the draft's %zu)",g_badRead,g_badCalls,g_outs.size());v.what+=text;
                v.what+=callLog();
    #ifdef _WIN32
                if(g_trail)for(unsigned i=0;i<g_badDepth;++i){std::snprintf(text,sizeof text,"\n   from %llx",(unsigned long long)((char *)g_badFrom[i]-(char *)GetModuleHandleA(nullptr)+0x140000000ull));v.what+=text;}
    #endif
                return true;}
            if(enda!=Why::none){
                ++v.ended;v.unread+=enda==Why::read && endb==Why::none;
                // The writes made before it may be in another order: start both again from the same memory.
                g_pages.level();return false;}
            ++v.ran;
            // Below the stack nothing is alive any more, and a pointer into it kept somewhere would find the two forms' own locals.
            std::memcpy(b.ram()+kProofStack-0x10000,a.ram()+kProofStack-0x10000,0x10000);
            scrub(clean,ca);scrub(clean,cb);
            // A made-up pointer into the draft's stack again: a register it saved was written over there, and the cleaned one gives
            // it back as it was. Twice at most: a routine that does not give one back at all is a difference.
            bool lostSaved=false;
            for(int r=16;r<31;++r)if((r<24 || r==30) && a.ctx.r[r].ud[0]!=c.r[r].ud[0] && b.ctx.r[r].ud[0]==c.r[r].ud[0])lostSaved=true;
            if(lostSaved && v.savedLost<2){++v.savedLost;--v.ran;++v.ended;++g_lostRounds;g_pages.level();return false;}
            for(int r=1;r<32;++r)if(a.ctx.r[r].ud[0]!=b.ctx.r[r].ud[0] && b.ctx.r[r].ud[0]!=uint64_t(clean::kLeftover)){
                std::snprintf(text,sizeof text,"round %u: r%d draft 0x%llx clean 0x%llx",round,r,
                    (unsigned long long)a.ctx.r[r].ud[0],(unsigned long long)b.ctx.r[r].ud[0]);
                v.ok=false;v.what=text;std::snprintf(text,sizeof text," (0x%llx at the start)",(unsigned long long)c.r[r].ud[0]);v.what+=text;v.what+=callLog();return true;}
            for(int f=0;f<32;++f)if(a.ctx.fu[f]!=b.ctx.fu[f] && b.ctx.fu[f]!=uint32_t(clean::kLeftover)){
                std::snprintf(text,sizeof text,"round %u: f%d draft 0x%08x clean 0x%08x",round,f,a.ctx.fu[f],b.ctx.fu[f]);
                v.ok=false;v.what=text;for(const Out &o:g_outs){std::snprintf(text,sizeof text," [call 0x%x f0 0x%x]",o.target,o.fafter[0]);v.what+=text;}v.what+=callLog();return true;}
            if(a.ctx.fcr31!=b.ctx.fcr31){std::snprintf(text,sizeof text,"round %u: fcr31 0x%x 0x%x",round,a.ctx.fcr31,b.ctx.fcr31);
                v.ok=false;v.what=text;return true;}
            if(a.services.outside.written!=b.services.outside.written){
                const auto &x=a.services.outside.written,&y=b.services.outside.written;
                uint32_t at=0;for(const auto &[k,w]:x)if(!at && b.services.outside.word(k)!=w)at=k;
                for(const auto &[k,w]:y)if(!at && a.services.outside.word(k)!=w)at=k;
                if(at){std::snprintf(text,sizeof text,"round %u: outside memory at 0x%x: draft 0x%08x clean 0x%08x (after %zu calls)",round,at,a.services.outside.word(at),b.services.outside.word(at),g_outs.size());
                    v.ok=false;v.what=text;v.what+=callLog();return true;}
            }
            if(const uint32_t at=g_pages.differ();at<bozo::kFlatBytes){
                uint32_t x,y;std::memcpy(&x,a.ram()+(at&~3u),4);std::memcpy(&y,b.ram()+(at&~3u),4);
                nowhere=at<0x80000u;
                std::snprintf(text,sizeof text,"round %u: memory at 0x%x: draft 0x%08x clean 0x%08x (after %zu calls)",round,at&~3u,x,y,g_outs.size());
                v.ok=false;v.what=text;
                v.what+=callLog();
                return true;}
            handlers().round(true);
            g_pages.level();
            return false;
        };
        if(!differs())continue;
        // A difference behind a pointer that is nothing, or after a call to nowhere, tells nothing. (Rounds alike count.)
        if(!nowhere && !judged(draft.symbol,v.what) && std::none_of(g_outs.begin(),g_outs.end(),[](const Out &o){return o.target<0x80000u;}))return v;
        v.ok=true;v.what.clear();v.ran=ranBefore;v.ended=endedBefore+1;++g_wrongRounds;g_pages.level();
    }
    return v;
}
}

namespace clean {
bool g_freshFrames=false;
void freshFrame(u32 from,u32 to){fillFresh(g_call->ram,from,to);}
}

bool proveCall(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target){
    if(!g_drafts)return false;
    rt->services->unknownTarget(ram,ctx,rt,target);return true;
}

void prove(Routine *drafts){
#ifdef _WIN32
    AddVectoredExceptionHandler(1,[](EXCEPTION_POINTERS *e)->LONG{
        if(e->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION && e->ExceptionRecord->ExceptionInformation[0]==1
            && g_pages.fault(reinterpret_cast<uint8_t *>(e->ExceptionRecord->ExceptionInformation[1])))return EXCEPTION_CONTINUE_EXECUTION;
        if(e->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION && e->ExceptionRecord->ExceptionCode!=EXCEPTION_STACK_OVERFLOW)return EXCEPTION_CONTINUE_SEARCH;
        std::fprintf(stderr,"[prove] crashed: code %lx at image+0x%llx, address 0x%llx\n",e->ExceptionRecord->ExceptionCode,
            (unsigned long long)((char *)e->ExceptionRecord->ExceptionAddress-(char *)GetModuleHandleA(nullptr)),(unsigned long long)e->ExceptionRecord->ExceptionInformation[1]);
        const uint64_t base=uint64_t(GetModuleHandleA(nullptr)),*const sp=reinterpret_cast<const uint64_t *>(e->ContextRecord->Rsp);
        for(int i=0,n=0;i<4000 && n<12;++i)if(sp[i]>base+0x1000 && sp[i]<base+0x20000000u){
            std::fprintf(stderr,"[prove]   on the stack: %llx\n",(unsigned long long)(sp[i]-base+0x140000000ull));++n;}
        std::fflush(stderr);std::_Exit(3);});
#endif
    const unsigned rounds=std::max(1,std::atoi(VP2S_ENV("VP2S_DECOMP_PROVE")));
    std::vector<std::pair<const Routine *,const CleanRoutine *>> work;
    for(const Routine *r=drafts;r;r=r->next)if(const CleanRoutine *c=r->body?findClean(*r):nullptr)work.emplace_back(r,c);
    std::sort(work.begin(),work.end(),[](auto &x,auto &y){return x.first->address<y.first->address;});
    clean::g_marking=true;g_trail=VP2S_ENV("VP2S_DECOMP_PROVE_LOG")!=nullptr;
    g_drafts=drafts;draftAt(0);                            // fills g_at
    if(const char *part=VP2S_ENV("VP2S_DECOMP_PROVE_PART")){   // k/n: a share of them, for several processes
        unsigned k=0,n=1;std::sscanf(part,"%u/%u",&k,&n);
        std::vector<std::pair<const Routine *,const CleanRoutine *>> mine;
        for(size_t i=k;i<work.size();i+=n)mine.push_back(work[i]);
        work=std::move(mine);
    }
    size_t registered=0;for(const CleanRoutine *c=g_clean;c;c=c->next)++registered;
    // One pair of memories, one thread: clean::g_call and the moved look-up are the process's.
    Random g(20261222);
    if(!handlers().routines.empty())g_floats=7;
    auto a=std::make_unique<Side>(),b=std::make_unique<Side>();
    for(uint32_t at=0;at<bozo::kFlatBytes;at+=4){const uint32_t w=word(g);std::memcpy(a->ram()+at,&w,4);}
    g_pages.start(a->ram(),b->ram());g_pages.keep();
    if(!handlers().routines.empty()){
        std::erase_if(work,[](const auto &x){return !handlers().routines.count(x.first->symbol);});
        std::stable_sort(work.begin(),work.end(),[](auto &x,auto &y){return moduleOf(*x.first)<moduleOf(*y.first);});}
    const std::vector<uint8_t> blank=handlers().routines.empty()?std::vector<uint8_t>{}:g_pages.first;
    std::string loaded;
    size_t failed=0,never=0;uint64_t ran=0,ended=0,unread=0;
    unsigned why[7]={};
    struct Left {const Routine *d;const CleanRoutine *c;Verdict v;};
    std::vector<Left> left;                // ran to their end in no round: a place they follow holds no place
    // A cleaned routine that loops for ever would hold the proof up for ever: after a minute on one it is named, and the
    // process ends. VP2S_DECOMP_PROVE_SKIP=<symbol>[,<symbol>...]: those left out, to prove the rest after it.
    static std::atomic<const Routine *> now{nullptr};
    static std::atomic<uint64_t> turn{0};
    std::thread([]{
        uint64_t last=0;int same=0;
        for(;;){
            std::this_thread::sleep_for(std::chrono::seconds(1));
            const uint64_t t=turn;same=t==last?same+1:0;last=t;
            if(const Routine *r=now;r && same>=60){
                std::fprintf(stderr,"[prove] STUCK 0x%06x %s: a minute without an end\n",r->address,r->symbol);
                std::fflush(stderr);std::_Exit(4);}
        }}).detach();
    if(const char *skip=VP2S_ENV("VP2S_DECOMP_PROVE_SKIP")){
        const std::string names=","+std::string(skip)+",";
        std::erase_if(work,[&](const auto &x){return names.find(","+std::string(x.first->symbol)+",")!=std::string::npos;});
    }
    if(const char *only=VP2S_ENV("VP2S_DECOMP_PROVE_ONLY"))   // one routine alone, over the first memory (seconds)
        if(*only=='@'){                                      // @file: lines "address guard", the changed ones (all memories)
            std::set<std::pair<uint32_t,uint32_t>> want;
            if(std::FILE *f=std::fopen(only+1,"r")){
                for(unsigned at,guard;std::fscanf(f," %x %x",&at,&guard)==2;)want.emplace(at,guard);
                std::fclose(f);}
            std::erase_if(work,[&](const auto &x){return !want.contains({x.second->address,x.second->guard});});
        }else std::erase_if(work,[&](const auto &x){return std::string_view(x.first->symbol)!=only;});
    // VP2S_DECOMP_PROVE_EVERY=1 (a few changed routines): every one of them over the other memories and the game's own too, not
    // only those that never came to their end. A made-up memory can hide a fault: a frame's step that reads as nothing, say.
    const bool every=VP2S_ENV("VP2S_DECOMP_PROVE_EVERY")!=nullptr;
    for(auto [d,c]:work){
        now=d;++turn;
        g_module=g_here=moduleOf(*d);
        g_pointers=0;g_pages.restart();
        if(!blank.empty() && loaded!=g_module){
            loaded=g_module;std::memcpy(a->ram(),blank.data(),blank.size());
            const std::string module=g_module.substr(0,g_module.find(':'));
            for(const std::string &m:{std::string("main"),std::string("mod001"),module})if(m!="mod001" || module!="main")handlers().load(a->ram(),m);
            g_pages.keep();
        }
        handlers().served=handlers().refused=0;
        Verdict v=proveOne(*d,*c,*a,*b,rounds);
        if(!v.ok)handlers().round(false);
        if(!blank.empty())std::fprintf(stderr,"[prove] HANDLERS %s ran %u served %llu refused %llu %s\n",d->symbol,v.ran,
            (unsigned long long)handlers().served,(unsigned long long)handlers().refused,handlers().refused?handlers().refusal.c_str():"");
        if(v.ok && v.ran<rounds/4){g_pointers=14;const Verdict w=proveOne(*d,*c,*a,*b,rounds);
            v.ok=w.ok;v.what=w.what;v.ran+=w.ran;v.ended+=w.ended;v.unread+=w.unread;
            for(int k=0;k<6;++k)v.why[k]+=w.why[k];}
        ran+=v.ran;ended+=v.ended;unread+=v.unread;
        for(int k=0;k<6;++k)why[k]+=v.why[k];
        if(v.ok && (!v.ran || every))left.push_back({d,c,v});
        if(!v.ok){
            ++failed;
            if(failed<=200)std::fprintf(stderr,"[prove] DIFFERS 0x%06x %s: %s\n",d->address,d->symbol,v.what.c_str());
            g_pages.level();
        }
    }
    // Those again over other memories: the words a routine starts from (the game's variables) are the same in every round.
    for(unsigned fill=1;fill<=(every?8u:60u) && !left.empty();++fill){
        static constexpr uint32_t kMore[]={10,0,14,6};
        g_pointers=kMore[fill%4];g_outside=fill&1;g_small=fill%8>=5?8:0;
        for(uint32_t at=0;at<bozo::kFlatBytes;at+=4){const uint32_t w=word(g);std::memcpy(a->ram()+at,&w,4);}
        g_pages.keep();
        std::vector<Left> still;
        for(Left &l:left){
            now=l.d;++turn;
            g_module=g_here=moduleOf(*l.d);g_pages.restart();
            const Verdict w=proveOne(*l.d,*l.c,*a,*b,12,fill);
            ran+=w.ran;if(every)l.v.ran+=w.ran;
            for(int k=0;k<6;++k)l.v.why[k]+=w.why[k];
            if(!w.ok){
                ++failed;std::fprintf(stderr,"[prove] DIFFERS 0x%06x %s: %s\n",l.d->address,l.d->symbol,w.what.c_str());
                g_pages.level();
            }else if(!w.ran || every)still.push_back(l);
        }
        left=std::move(still);
    }
    // And over the game's own memory; at least 8 rounds to the end there, as its rounds are more alike.
    g_outside=false;g_small=0;g_pointers=0;
    if(const char *files=VP2S_ENV("VP2S_DECOMP_PROVE_MEMORY"))for(const char *at=files;*at && !left.empty();){
        const char *end=std::strchr(at,',');const std::string file=end?std::string(at,end):std::string(at);at=end?end+1:at+std::strlen(at);
        std::vector<uint8_t> image(bozo::kFlatBytes);
        FILE *in=std::fopen(file.c_str(),"rb");
        if(!in || std::fread(image.data(),1,image.size(),in)<0x2000000u){std::fprintf(stderr,"[prove] no memory image %s\n",file.c_str());std::_Exit(5);}
        std::fclose(in);
        std::memcpy(a->ram(),image.data(),image.size());g_pages.keep();g_real.read(a->ram());
        std::vector<Left> still;size_t done=0;
        for(Left &l:left){
            now=l.d;++turn;
            g_module=g_here=moduleOf(*l.d);g_pages.restart();g_real.choose(a->ram(),l.d->address);
            const Verdict w=proveOne(*l.d,*l.c,*a,*b,every?320:96,1000);
            ran+=w.ran;l.v.ran+=w.ran;
            for(int k=0;k<6;++k)l.v.why[k]+=w.why[k];
            if(!w.ok){
                ++failed;std::fprintf(stderr,"[prove] DIFFERS 0x%06x %s: %s\n",l.d->address,l.d->symbol,w.what.c_str());
                g_pages.level();
            }else if(l.v.ran<8 || every)still.push_back(l);
            else{++done;std::fprintf(stderr,"[prove] REAL %s ran %u (%zu objects of its own)\n",l.d->symbol,l.v.ran,g_real.mine.size());}
        }
        std::fprintf(stderr,"[prove] %zu ran to their end over %s\n",done,file.c_str());
        left=std::move(still);
    }
    now=nullptr;g_real.on=false;
    for(const Left &l:left)if(l.v.ran && l.v.ran<8)std::fprintf(stderr,"[prove] few rounds: 0x%06x %s %u\n",l.d->address,l.d->symbol,unsigned(l.v.ran));
    std::erase_if(left,[](const Left &l){return l.v.ran!=0;});
    never=left.size();
    for(const auto &[name,n]:handlers().rounds)std::fprintf(stderr,"[prove] HANDLER %s alike %llu not %llu\n",name.c_str(),(unsigned long long)n.first,(unsigned long long)n.second);
    for(const Left &l:left)std::fprintf(stderr,"[prove] never ran to its end: 0x%06x %s (read %u, write %u, runs on %u, no draft %u, other %u)\n",
        l.d->address,l.d->symbol,l.v.why[1],l.v.why[2],l.v.why[3],l.v.why[4],l.v.why[5]);
    std::fprintf(stderr,"[prove] %zu cleaned routines (%zu registered): %zu differ, %zu never ran to their end; %llu rounds compared, %llu ended outside memory (%llu the draft only: a read nothing uses)\n",
        work.size(),registered,failed,never,(unsigned long long)ran,(unsigned long long)ended,(unsigned long long)unread);
    std::fprintf(stderr,"[prove] %zu rounds not compared: a callee followed a leftover register\n",g_leftoverRounds);
    std::fprintf(stderr,"[prove] %zu rounds not compared: the draft's return address or a register it saved was written over\n",g_lostRounds);
    std::fprintf(stderr,"[prove] %zu rounds not compared: a method that no class has in that slot\n",g_wrongRounds);
    std::fprintf(stderr,"[prove] drafts ended early: read %u, write %u, runs on %u, no draft %u, other %u\n",why[1],why[2],why[3],why[4],why[5]);
    std::fflush(stderr);
    std::_Exit(failed || (registered!=work.size() && !VP2S_ENV("VP2S_DECOMP_PROVE_PART"))?1:0);
}

}
