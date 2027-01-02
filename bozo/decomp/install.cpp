// Binding the decompiled routines, and the differential check (bozo/decomp/routine.h). Dark Cloud's harness
// (DC_Recomp decomp/core/install.cpp), with the original found at each call (overlays come and go) and a routine's
// guard word deciding whether its module is the one resident.
#include "decomp/clean.h"
#include "decomp/port_wraps.h"
#include "decomp/routine.h"

#include "native_env.h"

#include "bozo/runtime_api.h"

#include <array>
#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace vp2s::decomp::moved { void dropDeadScopes(Runtime *rt,uintptr_t here); }   // moved.cpp

namespace vp2s::decomp {
// Every file of routines (install() calls them, so the static library links their objects).
void linkFrameRoutines();
void linkGameDataRoutines();
void linkBattleRoutines();
void linkFieldRoutines();
void linkCensusProbes();
void linkStoryRoutines();
void linkBattleBlockRoutines();
void linkLeaderRoutines();
void linkGeneralRoutines();
#ifdef VP2S_DECOMP_LISTS
void linkLiftedReaders();
void linkLiftedStory();
void linkLiftedMoved();
void linkLiftedEvents();
void linkLiftedField();
void linkLiftedBattleCore();
void linkLiftedBattleEnemies();
#else
void linkLiftedReaders(){}
void linkLiftedStory(){}
void linkLiftedMoved(){}
void linkLiftedEvents(){}
void linkLiftedField(){}
void linkLiftedBattleCore(){}
void linkLiftedBattleEnemies(){}
#endif
#ifdef VP2S_DECOMP_MODULES
void linkLiftedModules();   // <VP2S_DECOMP_GENERATED>/lifted/links.cpp (tools/vp2_decomp_modules.py)
#else
void linkLiftedModules(){}
bool vu0Program(R5900Context *,uint32_t){return false;}
#endif
#ifdef VP2S_DECOMP_CLEAN
void linkCleanRoutines();   // <VP2S_DECOMP_GENERATED>/clean/links.cpp (tools/vp2_decomp_clean.py)
#else
void linkCleanRoutines(){}
#endif

namespace {
Routine *g_routines=nullptr;

enum class Mode {
    on,     // the decompiled routines run
    off,    // bound, each calls the recompiled original (the binding alone must change nothing)
    check,  // both run on the same state at sampled calls; the original's outcome is kept
};
Mode g_mode=Mode::on;
Runtime *g_runtime=nullptr;

struct Bound {
    Routine *routine;
    uint64_t calls=0,checked=0,skipped=0,failed=0,elsewhere=0,resumed=0;
    bool skip=false,trace=false;
    bool there=false;   // its module was found loaded and is one that nothing replaces (kOverlays)
    const CleanRoutine *clean=nullptr;   // the draft written as plain C++ (clean.h), run in its place
};
std::vector<Bound> g_bound;   // sorted by address
std::vector<std::pair<uint32_t,size_t>> g_sites;   // a resumable routine's sites (Site::pc) -> g_bound index, sorted

// A module's start-up code lies behind its data, which is held out of RAM with it (objects.cpp).
const uint8_t *codeAt(Runtime *rt,uint32_t at){const uint8_t *p=moved::within(at,4);return p?p:rt->memory.hostPointer(at,4);}
bool resident(Runtime *rt,const Routine &r){
    // A guard word of 0 is a guard too when it sits further in (guardAt): mod148 534740, a leaf whose word at +4 is 0,
    // read as unguarded ran in mod164's battles whenever the bound order put it first (the 0xbb / 0xba sweep drift).
    // Nor with a second word (mod112 533230, padding whose words are 0, ran for mod138's routine in battle 0x2f).
    if(!r.guard && !r.guardAt && !r.guard2At)return true;
    uint32_t word=0;if(const auto *p=codeAt(rt,r.address+r.guardAt))std::memcpy(&word,p,4);
    if(word!=r.guard)return false;
    if(!r.guard2At)return true;
    word=0;if(const auto *p=codeAt(rt,r.address+r.guard2At))std::memcpy(&word,p,4);
    return word==r.guard2;
}
// The overlays lie from here on. Below are main and mod001, which stay once loaded: one look at the code is enough.
constexpr uint32_t kOverlays=0x35ed00;
bool here(Runtime *rt,Bound &b){
    if(b.there)return true;
    if(!resident(rt,*b.routine))return false;
    b.there=b.routine->address<kOverlays;return true;
}
// Several routines may share an address: the overlays (mod003, mod027, mod028 ...) take the same addresses at
// different times, so a routine's entry or one of its sites can be another module's routine's too. The one whose
// module is resident (its guard word) is the one; none when no such module is loaded.
// The first routine bound at each code address (+1; 0: none): every call asks several times, and a search of 22,755 showed
// in the frame's time. Addresses outside the table are searched.
constexpr uint32_t kFirstFrom=0x100000,kFirstTo=0x600000;
std::vector<uint16_t> g_first;
void indexBound(){
    g_first.clear();
    if(g_bound.size()>=0xffff)return;   // (searched, then)
    g_first.assign((kFirstTo-kFirstFrom)>>2,0);
    for(size_t i=g_bound.size();i--;){const uint32_t a=g_bound[i].routine->address;if(a>=kFirstFrom && a<kFirstTo && !(a&3))g_first[(a-kFirstFrom)>>2]=uint16_t(i+1);}
}
Bound *find(Runtime *rt,uint32_t address){
    auto it=g_bound.end();
    if(!g_first.empty() && address>=kFirstFrom && address<kFirstTo && !(address&3)){
        const uint16_t k=g_first[(address-kFirstFrom)>>2];if(!k)return nullptr;
        it=g_bound.begin()+(k-1);
    }else it=std::lower_bound(g_bound.begin(),g_bound.end(),address,[](const Bound &b,uint32_t a){return b.routine->address<a;});
    for(;it!=g_bound.end() && it->routine->address==address;++it)if(here(rt,*it))return &*it;
    return nullptr;
}
Bound *findSite(Runtime *rt,uint32_t pc){
    auto it=std::lower_bound(g_sites.begin(),g_sites.end(),pc,[](const auto &s,uint32_t a){return s.first<a;});
    for(;it!=g_sites.end() && it->first==pc;++it)if(resident(rt,*g_bound[it->second].routine))return &g_bound[it->second];
    return nullptr;
}
// Any routine at `pc` (entry or site), resident or not.
Bound *anyAt(uint32_t pc){
    auto it=std::lower_bound(g_bound.begin(),g_bound.end(),pc,[](const Bound &b,uint32_t a){return b.routine->address<a;});
    if(it!=g_bound.end() && it->routine->address==pc)return &*it;
    auto st=std::lower_bound(g_sites.begin(),g_sites.end(),pc,[](const auto &s,uint32_t a){return s.first<a;});
    return st!=g_sites.end() && st->first==pc?&g_bound[st->second]:nullptr;
}
RecompiledFunction original(Runtime *rt,uint32_t address){
    const auto fn=rt->functions.generated(address);
    if(!fn){std::fprintf(stderr,"[vp2s:decomp] no recompiled function at 0x%06x\n",address);std::fflush(stderr);std::abort();}
    return fn;
}
// The return, unless the routine left (a stop at a checkpoint, guest code it called going on elsewhere): ctx->pc then
// says where the thread goes on.
void finish(const Call &call){if(!call.left && !call.ctx->leaving)call.ctx->pc=call.ctx->r[31].uw[0];}
// The routine's C++: the cleaned one when there is one, else the draft.
// A cleaned routine takes no EE time of its own; what it calls does, and may wait. VP2S_DECOMP_SCRUB=1 makes a run comparable: what a
// caller may not read is set to fixed values after each; with VP2S_DECOMP_DRAFTS=1 too, the drafts run in their place,
// timed and scrubbed the same: the reference of the first run.
bool g_drafts=false;
void runBodyOf(const Bound &b,const Call &call);
void runBody(const Bound &b,const Call &call){
    // VP2S_DECOMP_TRACE_ROUTINE=<hex>: that routine's arguments and result, call by call. VP2S_DECOMP_TRACE_WORDS=
    // <places>: also 16 words at each, before and after ("a0+30,a1+38*+30": a register, then +hex, or * for the word there).
    static const uint32_t traced=[]{const char *v=VP2S_ENV("VP2S_DECOMP_TRACE_ROUTINE");return v?uint32_t(std::strtoul(v,nullptr,16)):0u;}();
    if(!traced || b.routine->address!=traced)return runBodyOf(b,call);
    const R5900Context &c=*call.ctx;const auto r=[&](int n){return (unsigned long long)c.r[n].ud[0];};
    static const std::string spec=[]{const char *v=VP2S_ENV("VP2S_DECOMP_TRACE_WORDS");return std::string(v?v:"");}();
    const auto peek=[&](uint32_t at){const uint8_t *p=moved::at(at,4);uint32_t w;std::memcpy(&w,p?p:call.ram+at,4);return w;};
    std::vector<uint32_t> places;
    for(size_t at=0;at<spec.size();){
        const size_t end=std::min(spec.find(',',at),spec.size());const std::string p=spec.substr(at,end-at);at=end+1;
        if(p.size()<2)continue;
        const int number=p[1]-'0';uint32_t place=c.r[p[0]=='a'?4+number:p[0]=='s' && p[1]=='p'?29:p[0]=='s'?16+number:8+number].uw[0];
        for(size_t i=2;i<p.size();){
            if(p[i]=='*'){place=place && place<0x2000000u?peek(place):0;++i;continue;}
            size_t used=0;place+=uint32_t(std::stoul(p.substr(i+1),&used,16));i+=1+used;}
        if(place && place<0x2000000u)places.push_back(place);}
    // VP2S_DECOMP_TRACE_TWIN=1: both forms run on what each call finds at those places; only the calls that differ are shown.
    static const bool twin=VP2S_ENV("VP2S_DECOMP_TRACE_TWIN")!=nullptr;
    if(twin && b.clean){
        using Words=std::vector<std::array<uint32_t,16>>;
        const auto get=[&]{Words w(places.size());for(size_t k=0;k<places.size();++k)for(uint32_t i=0;i<16;++i)w[k][i]=peek(places[k]+4*i);return w;};
        const auto put=[&](const Words &w){for(size_t k=0;k<places.size();++k)for(uint32_t i=0;i<16;++i){
            uint8_t *to=moved::at(places[k]+4*i,4);std::memcpy(to?to:call.ram+places[k]+4*i,&w[k][i],4);}};
        static uint64_t calls=0,differ=0;++calls;
        const auto before=get();const R5900Context at=*call.ctx;
        if(b.clean)runFree(*b.routine,call);const auto draft=get();if(scrubbing())scrub(*b.clean,call);const R5900Context after=*call.ctx;
        put(before);*call.ctx=at;b.clean->run(call);const auto clean=get();if(scrubbing())scrub(*b.clean,call);const auto result=call.ctx->r[2].ud[0];const R5900Context cleaned=*call.ctx;
        const bool value=b.routine->result!=Result::none && result!=after.r[2].ud[0];
        put(draft);*call.ctx=after;
        // VP2S_DECOMP_TRACE_LEFT=<hex>: what the plain C++ leaves of these stays: 1 the CPU's registers, 2 its floats, 4 hi, lo and
        // the float flags, 8 VU0's registers, 10 its accumulator and Q, 20 its flags, 40 memory, 80 everything of the context.
        static const uint32_t left=[]{const char *v=VP2S_ENV("VP2S_DECOMP_TRACE_LEFT");return v?uint32_t(std::strtoul(v,nullptr,16)):0u;}();
        R5900Context &c=*call.ctx;
        if(left&1)std::memcpy(&c.r,&cleaned.r,sizeof c.r);
        if(left&2)std::memcpy(c.fu,cleaned.fu,sizeof c.fu);
        if(left&4){c.hi=cleaned.hi;c.lo=cleaned.lo;c.hi1=cleaned.hi1;c.lo1=cleaned.lo1;c.fcr31=cleaned.fcr31;c.facc=cleaned.facc;}
        if(left&8)std::memcpy(&c.vu0_vf,&cleaned.vu0_vf,sizeof c.vu0_vf);
        if(left&16){c.vu0_acc=cleaned.vu0_acc;c.vu0_q_bits=cleaned.vu0_q_bits;}
        if(left&32){c.vu0_status=cleaned.vu0_status;c.vu0_mac=cleaned.vu0_mac;c.vu0_clip_flags=cleaned.vu0_clip_flags;}
        if(left&64)put(clean);
        if(left&128)c=cleaned;
        if((draft!=clean || value) && ++differ<=6){
            std::fprintf(stderr,"[vp2s:twin] %x call %llu ra %x f12 %08x f13 %08x v0 %llx %llx\n",traced,(unsigned long long)calls,at.r[31].uw[0],at.fu[12],at.fu[13],
                (unsigned long long)after.r[2].ud[0],(unsigned long long)result);
            for(size_t k=0;k<places.size();++k)for(const auto &[name,w]:{std::pair{"in   ",&before},std::pair{"draft",&draft},std::pair{"clean",&clean}}){
                std::fprintf(stderr,"  %s %x:",name,places[k]);for(uint32_t x:(*w)[k])std::fprintf(stderr," %08x",x);std::fputc('\n',stderr);}}
        if(!(calls&(calls-1)))std::fprintf(stderr,"[vp2s:twin] %x: %llu of %llu calls differ\n",traced,(unsigned long long)differ,(unsigned long long)calls);
        return;}
    std::fprintf(stderr,"[vp2s:call] %x ra %x: a0 %llx a1 %llx a2 %llx a3 %llx t0 %llx t1 %llx",traced,c.r[31].uw[0],r(4),r(5),r(6),r(7),r(8),r(9));
    std::fprintf(stderr," f12 %08x f13 %08x f14 %08x",c.fu[12],c.fu[13],c.fu[14]);
    const auto words=[&](const char *when){for(uint32_t at:places){std::fprintf(stderr,"\n    %s %x:",when,at);
        for(unsigned i=0;i<64;i+=4)std::fprintf(stderr," %08x",peek(at+i));}};
    words("in ");
    runBodyOf(b,call);
    words("out");
    std::fprintf(stderr," -> v0 %llx v1 %llx f0 %08x pc %x\n",r(2),r(3),c.fu[0],c.pc);
}
void runBodyOf(const Bound &b,const Call &call){
    static const bool alike=VP2S_ENV("VP2S_DECOMP_SCRUB")!=nullptr;   // (=0: the drafts untimed, nothing scrubbed)
    // A run on from the middle (a thread stopped inside the draft, a save state) is the draft's to finish.
    const bool fresh=!call.resumedAt || call.resumedAt==b.routine->address;
    if(!b.clean || !fresh || (g_drafts && !alike)){b.routine->body(call);return;}
    if(g_drafts && !cleanAnyway(*b.clean))runFree(*b.routine,call);else b.clean->run(call);
    if(scrubbing())scrub(*b.clean,call);
}
// The recompiled original run from `pc`: its entry, or one of its labels (a resumable routine's site).
// Another module's code at the address (an overlay not the routine's): its function there, or its label.
void runOriginalAt(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t address,uint32_t pc){
    if(pc==address){original(rt,address)(ram,ctx,rt);return;}
    if(const auto fn=rt->functions.generated(pc)){fn(ram,ctx,rt);return;}
    const BozoResumeEntry *e=rt->functions.resumeEntry(pc);
    if(!e){std::fprintf(stderr,"[vp2s:decomp] no recompiled code holds 0x%06x\n",pc);std::fflush(stderr);std::abort();}
    e->resume(ram,ctx,rt);
}

// ---- The trace check of resumable routines -----------------------------------------------------------------------
// A resumable routine's callees may stop, so a call is not run twice and compared (the check below). Instead a run
// records the state at each of the routine's entries and exits and at each guest call it makes (a tap on the
// callee: ra one of its sites), and two deterministic runs, one with the originals (VP2S_DECOMP=off) and one with the
// decompiled routines, are compared record by record (tools/vp2_decomp_trace.py). VP2S_DECOMP_RECORD=file.
// Every register at 128 bits, the FPRs, FCR31, HI/LO, the EE time, and a hash of all memory at sampled records.
struct Record {
    uint32_t kind,pc,target,routine;   // kind: 1 entry, 2 run on at a site, 3 exit (the C++ came back), 4 guest call
    uint64_t index,cycles,checkpoints,memory;
    uint64_t gpr[64];
    uint32_t fpr[32];
    uint32_t fcr31,pad;
    uint64_t hi,lo,hi1,lo1;
};
std::FILE *g_record=nullptr;
uint64_t g_records=0;
// The compact record (the default): the registers folded into one hash (k0/k1 left out, as the compare does), 56 bytes
// instead of 720; a trace of a scene was 5-14 GB. VP2S_DECOMP_RECORD_FULL=1 writes the whole register file, to see which
// register differs. A compact file starts with kCompactMagic.
struct Compact {uint32_t kind,pc,target,routine;uint64_t index,cycles,checkpoints,memory,registers;};
constexpr char kCompactMagic[8]={'V','P','2','D','T','R','C','2'};
bool g_full=false;
uint64_t registerHash(const Record &r){
    uint64_t h=0xcbf29ce484222325ull;
    auto mix=[&h](uint64_t v){h^=v;h*=0x100000001b3ull;h^=h>>29;};
    for(int i=0;i<64;++i)if(i/2!=26 && i/2!=27)mix(r.gpr[i]);
    for(int i=0;i<32;++i)mix(r.fpr[i]);
    mix(r.fcr31);mix(r.hi);mix(r.lo);mix(r.hi1);mix(r.lo1);
    return h;
}
// Four independent FNV lanes over 32-byte strides (one dependency chain was the trace check's cost: ~10 ms a hash),
// folded at the end. The sampled records: the first 256, then every 512th (registers are compared at every record).
uint64_t memoryHash(const uint8_t *ram){
    uint64_t h[4]={0xcbf29ce484222325ull,0x84222325cbf29ce4ull,0x9e3779b97f4a7c15ull,0xc2b2ae3d27d4eb4full};
    const uint32_t end=bozo::kScratchpadInFlat+bozo::kScratchpadSize;
    for(uint32_t at=0;at<end;at+=32)
        for(int k=0;k<4;++k){uint64_t w;std::memcpy(&w,ram+at+8*k,8);h[k]=(h[k]^w)*0x100000001b3ull;}
    return (h[0]^(h[1]*31))^((h[2]*0x9e3779b97f4a7c15ull)^(h[3]>>7));
}
void record(uint32_t kind,const Bound &b,const R5900Context *ctx,uint8_t *ram,uint32_t pc,uint32_t target){
    if(!g_record)return;
    Record r{};
    r.kind=kind;r.pc=pc;r.target=target;r.routine=b.routine->address;
    r.index=g_records++;r.cycles=ctx->cycles;r.checkpoints=ctx->checkpoints;
    // RAM with the moved records at their homes: equal to the trace from before the move, record for record.
    if(r.index<256 || (r.index&511u)==0){moved::materialize(g_runtime);r.memory=memoryHash(ram);
        // A debug switch: VP2S_DECOMP_RECORD_DUMP=<index> writes that record's RAM (records in place) to <record file>.ram.
        static const uint64_t dumpAt=VP2S_ENV("VP2S_DECOMP_RECORD_DUMP")?std::strtoull(VP2S_ENV("VP2S_DECOMP_RECORD_DUMP"),nullptr,0):~0ull;
        if(r.index==dumpAt)if(std::FILE *f=std::fopen((std::string(VP2S_ENV("VP2S_DECOMP_RECORD"))+".ram").c_str(),"wb")){
            std::fwrite(ram,1,bozo::kScratchpadInFlat+bozo::kScratchpadSize,f);std::fclose(f);}
        moved::reclaim(g_runtime);}else r.memory=0;
    for(int i=0;i<32;++i){r.gpr[2*i]=ctx->r[i].ud[0];r.gpr[2*i+1]=ctx->r[i].ud[1];}
    std::memcpy(r.fpr,ctx->fu,sizeof r.fpr);
    r.fcr31=ctx->fcr31;r.hi=ctx->hi;r.lo=ctx->lo;r.hi1=ctx->hi1;r.lo1=ctx->lo1;
    if(g_full){std::fwrite(&r,sizeof r,1,g_record);return;}
    const Compact c{r.kind,r.pc,r.target,r.routine,r.index,r.cycles,r.checkpoints,r.memory,registerHash(r)};
    std::fwrite(&c,sizeof c,1,g_record);
}
// A tap on a resumable routine's callee: records the call when it comes from one of the routine's sites, then runs
// what a call to the target runs (the override the tap replaced, or the recompiled function).
struct Tap {uint32_t target;RecompiledFunction prior;};
std::vector<Tap> g_taps;   // sorted by target
void tap(uint8_t *ram,R5900Context *ctx,Runtime *rt){
    const uint32_t target=ctx->pc;
    auto it=std::lower_bound(g_taps.begin(),g_taps.end(),target,[](const Tap &t,uint32_t a){return t.target<a;});
    if(it==g_taps.end() || it->target!=target)std::abort();
    const uint32_t ra=ctx->r[31].uw[0];
    if(const Bound *b=findSite(rt,ra))
        for(size_t i=0;i<b->routine->siteCount;++i)
            if(b->routine->sites[i].pc==ra && b->routine->sites[i].target==target && !b->routine->sites[i].direct){
                record(4,*b,ctx,ram,ra,target);break;}
    if(it->prior)it->prior(ram,ctx,rt);
    else original(rt,target)(ram,ctx,rt);
}
[[noreturn]] void fault(const char *what,uint32_t address,uint32_t pc){
    std::fprintf(stderr,"[vp2s:decomp] %s 0x%06x: came back at 0x%08x, not its return address\n",what,address,pc);
    std::fflush(stderr);std::abort();
}

// Guest code run to its return on a copy of the context (GuestCall, and the original of a routine that calls
// others): no event taken, no stop made (BozoEngine kernel.md 3b). Everything it changes is then the thread's but the
// scheduling fields.
void runToReturn(RecompiledFunction fn,uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t address,R5900Context &copy,uint32_t ra){
    copy.cycleLimit=~0ull;copy.leaving=0;
    fn(ram,&copy,rt);
    if(copy.leaving || copy.pc!=ra)fault("guest code at",address,copy.pc);
    const uint64_t limit=ctx->cycleLimit;
    const uint32_t outcall=ctx->outcall,noStop=ctx->noStop,inPlace=ctx->inPlace,stopDue=ctx->stopDue,leaving=ctx->leaving;
    *ctx=copy;
    ctx->cycleLimit=limit;ctx->outcall=outcall;ctx->noStop=noStop;ctx->inPlace=inPlace;ctx->stopDue=stopDue;ctx->leaving=leaving;
}
void runOriginal(const Bound &b,uint8_t *ram,R5900Context *ctx,Runtime *rt){
    const auto fn=original(rt,b.routine->address);
    if(b.routine->kind!=Kind::calls){fn(ram,ctx,rt);return;}   // a leaf: in place, as when unbound
    auto copy=std::make_unique<R5900Context>(*ctx);
    runToReturn(fn,ram,ctx,rt,b.routine->address,*copy,ctx->r[31].uw[0]);
}
int g_checking=0;    // a sampled check's decompiled side running (its nested bound calls are compared with it)
int g_reference=0;   // the check's original running: the routines it calls run their originals too

// ---- The differential check ----------------------------------------------------------------------------------
// At a sampled call the state before (RAM, scratchpad, registers) is kept; the decompiled routine runs and its outcome
// is kept; the state is put back and the original runs; the two are compared. The run goes on from the original's
// outcome. Compared: all of memory but the stack under the caller's sp (the original's dead frame), every GPR at 128
// bits, every FPR, HI/LO, FCR31, the pc (the return), the EE time (cycles, checkpoints). VU0 is counted apart.
constexpr uint32_t kFlatSize=bozo::kScratchpadInFlat+bozo::kScratchpadSize;
constexpr uint32_t kDeadStack=0x10000u;
std::unique_ptr<uint8_t[]> g_before,g_decompiled;
uint64_t g_vu0Diffs=0;
uint32_t g_reportsLeft=40;
bool g_every=false;

bool sampled(const Bound &b){
    if(g_every || b.calls<=64)return true;
    return b.checked+b.skipped<1000?(b.calls&255u)==0:(b.calls&65535u)==0;
}
bool sameMemory(const uint8_t *a,const uint8_t *b,uint32_t sp,uint32_t &where){
    const uint32_t deadLow=sp>kDeadStack?sp-kDeadStack:0u;
    auto differ=[&](uint32_t from,uint32_t to){
        if(from>=to || std::memcmp(a+from,b+from,to-from)==0)return false;
        for(where=from;a[where]==b[where];++where){}
        return true;};
    const uint32_t spLow=std::min(deadLow,bozo::kRamSize),spHigh=std::min(sp,bozo::kRamSize);
    return !differ(0,spLow) && !differ(spHigh,kFlatSize);
}
void report(const Bound &b,const char *what,uint64_t original,uint64_t decompiled){
    if(!g_reportsLeft)return;
    --g_reportsLeft;
    std::fprintf(stderr,"[vp2s:decomp] MISMATCH %s @0x%06x call %" PRIu64 ": %s original 0x%" PRIx64 " decompiled 0x%" PRIx64 "\n",
                 b.routine->symbol,b.routine->address,b.calls,what,original,decompiled);
}
// Routines check mode cannot compare: they feed host state that the RAM rewind does not undo (the native graphics
// builder: a second run of the same submission is refused). They run decompiled only, counted as skipped; the routes
// and the trace check cover them.
bool uncheckable(uint32_t address){
    return address==0x120eb0;   // main: a graphics builder submission (native site 120f4c)
}
// Routines that end in a jump through a register (the member-pointer thunk main 145870): the engine stops the thread
// there (a longjmp to the dispatcher, Dispatcher::jump), which would leave a comparison, and the depth count, halfway.
// Check mode runs them as on mode does, outside the count, counted as skipped (what they jump to is checked as called).
bool jumpsAway(uint32_t address){
    return address==0x145870;
}
void check(Bound &b,uint8_t *ram,R5900Context *ctx,Runtime *rt){
    if(uncheckable(b.routine->address)){const Call call{ram,ctx,rt};runBody(b,call);finish(call);++b.skipped;return;}
    if(!g_before){g_before.reset(new uint8_t[kFlatSize]);g_decompiled.reset(new uint8_t[kFlatSize]);}
    const uint32_t sp=ctx->r[29].uw[0];
    std::memcpy(g_before.get(),ram,kFlatSize);
    auto before=std::make_unique<R5900Context>(*ctx);
    const uint32_t status=rt->cop0Status;   // outside the context: ei / di (main 1412f0 returns what it was)

    ++g_checking;{const Call call{ram,ctx,rt};runBody(b,call);finish(call);}--g_checking;
    std::memcpy(g_decompiled.get(),ram,kFlatSize);
    auto decompiled=std::make_unique<R5900Context>(*ctx);
    const uint32_t decompiledStatus=rt->cop0Status;

    std::memcpy(ram,g_before.get(),kFlatSize);
    *ctx=*before;
    rt->cop0Status=status;
    ++g_reference;runOriginal(b,ram,ctx,rt);--g_reference;
    if(ctx->leaving || ctx->pc!=before->r[31].uw[0]){++b.skipped;return;}   // the original left on an event: not comparable
    ++b.checked;
    bool ok=true;uint32_t where=0;
    if(!sameMemory(ram,g_decompiled.get(),sp,where)){
        uint32_t o=0,d=0;std::memcpy(&o,ram+(where&~3u),4);std::memcpy(&d,g_decompiled.get()+(where&~3u),4);
        char what[64];std::snprintf(what,sizeof what,"memory at 0x%08x",where&~3u);report(b,what,o,d);ok=false;}
    for(int r=1;r<32;++r)for(int half=0;half<2;++half)
        if(r!=26 && r!=27 && ctx->r[r].ud[half]!=decompiled->r[r].ud[half]){
            char what[48];std::snprintf(what,sizeof what,"r%d.ud[%d] (ra 0x%x)",r,half,before->r[31].uw[0]);
            report(b,what,ctx->r[r].ud[half],decompiled->r[r].ud[half]);ok=false;}
    for(int f=0;f<32;++f)if(ctx->fu[f]!=decompiled->fu[f]){
        char what[48];std::snprintf(what,sizeof what,"f%d (ra 0x%x)",f,before->r[31].uw[0]);report(b,what,ctx->fu[f],decompiled->fu[f]);ok=false;}
    if(ctx->hi!=decompiled->hi || ctx->lo!=decompiled->lo || ctx->hi1!=decompiled->hi1 || ctx->lo1!=decompiled->lo1){report(b,"hi/lo",ctx->lo,decompiled->lo);ok=false;}
    if(ctx->fcr31!=decompiled->fcr31){report(b,"fcr31",ctx->fcr31,decompiled->fcr31);ok=false;}
    if(rt->cop0Status!=decompiledStatus){report(b,"cop0 status",rt->cop0Status,decompiledStatus);ok=false;}
    if(ctx->pc!=decompiled->pc){report(b,"pc",ctx->pc,decompiled->pc);ok=false;}
    if(ctx->cycles!=decompiled->cycles){report(b,"cycles",ctx->cycles,decompiled->cycles);ok=false;}
    if(ctx->checkpoints!=decompiled->checkpoints){report(b,"checkpoints",ctx->checkpoints,decompiled->checkpoints);ok=false;}
    if(!ok)++b.failed;
    g_vu0Diffs+=std::memcmp(ctx->vu0_vf,decompiled->vu0_vf,sizeof ctx->vu0_vf)!=0 || std::memcmp(&ctx->vu0_acc,&decompiled->vu0_acc,sizeof ctx->vu0_acc)!=0 ||
                ctx->vu0_q_bits!=decompiled->vu0_q_bits || ctx->vu0_status!=decompiled->vu0_status || ctx->vu0_mac!=decompiled->vu0_mac ||
                ctx->vu0_clip_flags!=decompiled->vu0_clip_flags;
}

// Every routine is reached here: the runtime sets ctx->pc to the address called before an override runs.
void entry(uint8_t *ram,R5900Context *ctx,Runtime *rt){
    // The dispatcher runs a thread on here after a stop that left through open guest-call scopes (their host frames
    // are gone): close them (moved.cpp).
    moved::dropDeadScopes(rt,reinterpret_cast<uintptr_t>(__builtin_frame_address(0)));
    const uint32_t pc=ctx->pc;
    Bound *b=find(rt,pc);
    const bool atSite=!b;
    if(atSite)b=findSite(rt,pc);
    // An overlay's routine: another module's code is at this address now.
    if(!b){Bound *any=anyAt(pc);if(!any)std::abort();++any->elsewhere;runOriginalAt(ram,ctx,rt,0,pc);return;}
    if(b->routine->kind==Kind::resumable){
        // Run on its own context like the recompiled code: its callees stop in place (the thread is later run on at
        // one of its sites); in check mode too (its calls are compared by the trace check).
        atSite?++b->resumed:++b->calls;
        record(atSite?2:1,*b,ctx,ram,pc,0);
        if(g_mode==Mode::off || b->skip)runOriginalAt(ram,ctx,rt,b->routine->address,pc);
        else{Call call{ram,ctx,rt};call.resumedAt=pc;runBody(*b,call);finish(call);}
        record(3,*b,ctx,ram,ctx->pc,0);
        return;
    }
    ++b->calls;
    if(b->trace && b->calls<=16)
        std::fprintf(stderr,"[vp2s:decomp] trace %s call %" PRIu64 ": sp 0x%08x ra 0x%08x\n",b->routine->symbol,b->calls,ctx->r[29].uw[0],ctx->r[31].uw[0]);
    if(b->routine->kind==Kind::probe){original(rt,b->routine->address)(ram,ctx,rt);return;}
    if(g_mode==Mode::off || b->skip || g_reference>0){runOriginal(*b,ram,ctx,rt);return;}
    if(g_mode!=Mode::check){
        static const bool poison=VP2S_ENV("VP2S_DECOMP_POISON_CHECK")!=nullptr;
        static bool reported=false;
        const char *before=poison && !reported?moved::firstWritten(rt):nullptr;
        {const Call call{ram,ctx,rt};runBody(*b,call);finish(call);}
        if(poison && !reported && !before)if(const char *name=moved::firstWritten(rt)){
            reported=true;std::fprintf(stderr,"[vp2s:decomp] poison check: %s's home written during %s (0x%06x, ra 0x%08x)\n",
                name,b->routine->symbol,b->routine->address,ctx->r[31].uw[0]);}
        return;
    }
    if(jumpsAway(b->routine->address)){++b->skipped;const Call call{ram,ctx,rt};runBody(*b,call);finish(call);return;}
    // Check mode: no stop inside a bound routine (its checkpoints charge, the stop waits for the caller's next one), so
    // both sides of a comparison run to their return. A check run's timing is therefore its own, not the reference's.
    const uint64_t limit=ctx->cycleLimit;ctx->cycleLimit=~0ull;
    // Sampled wherever it is called from, but inside a check: most routines are only ever called by lifted ones now.
    if(!g_checking && sampled(*b))check(*b,ram,ctx,rt);
    else{
        // Inside a sampled check's decompiled side: compared as part of its caller (counted as skipped, not as
        // never checked: routines whose callers are all decompiled are only ever called nested).
        if(g_checking)++b->skipped;
        const Call call{ram,ctx,rt};runBody(*b,call);finish(call);}
    ctx->cycleLimit=limit;
}

void summary(){
    if(g_record)std::fclose(g_record),g_record=nullptr;
    if(const char *path=VP2S_ENV("VP2S_DECOMP_PROBES"))if(std::FILE *f=std::fopen(path,"a")){
        for(const Bound &b:g_bound)std::fprintf(f,"0x%06x %s %" PRIu64 "%s\n",b.routine->address,b.routine->symbol,b.calls+b.resumed,b.routine->kind==Kind::probe?" probe":"");
        std::fclose(f);}
    if(g_mode==Mode::on)return;
    uint64_t failed=0,checked=0;size_t called=0;
    for(const Bound &b:g_bound){
        failed+=b.failed;checked+=b.checked;called+=b.calls!=0;
        if(g_mode==Mode::check && (b.calls || VP2S_ENV("VP2S_DECOMP_ALL")) && b.routine->kind!=Kind::probe)
            std::fprintf(stderr,"[vp2s:decomp] %-40s 0x%06x calls %9" PRIu64 " checked %6" PRIu64 " skipped %" PRIu64 " failed %" PRIu64 " other module %" PRIu64 "%s\n",
                         b.routine->symbol,b.routine->address,b.calls,b.checked,b.skipped,b.failed,b.elsewhere,
                         b.routine->kind==Kind::resumable?" (resumable: trace check)":"");
    }
    std::fprintf(stderr,"[vp2s:decomp] %s: %zu routines bound, %zu called, %" PRIu64 " checks, %" PRIu64 " failed, %" PRIu64 " with VU0 state differing\n",
                 g_mode==Mode::check?"check":"off",g_bound.size(),called,checked,failed,g_vu0Diffs);
    std::fflush(stderr);
}
}

GuestCall::GuestCall(const Call &call,uint32_t target,uint32_t site,uint32_t cycles)
    :call_(call),regs_(new R5900Context(*call.ctx)),target_(target),site_(site),cycles_(cycles){regs_->r[31].ud[0]=site;}
GuestCall::~GuestCall(){delete regs_;}
GuestCall &GuestCall::arg(int i,uint32_t v){regs_->r[(i<4?4:8)+(i&3)].ud[0]=Call::sx32(v);return *this;}
GuestCall &GuestCall::farg(int i,float v){std::memcpy(&regs_->fu[12+i],&v,4);return *this;}
GuestCall &GuestCall::frame(uint32_t size){regs_->r[29].ud[0]=Call::sx32(call_.sp()-size);return *this;}
GuestCall &GuestCall::run(){
    call_.charge(cycles_);
    regs_->cycles=call_.ctx->cycles;regs_->checkpoints=call_.ctx->checkpoints;regs_->pc=target_;
    auto copy=std::make_unique<R5900Context>(*regs_);
    copy->cycleLimit=~0ull;
    {const moved::GuestCallScope scope(call_.rt,copy.get(),target_);bozo_call_indirect(call_.ram,copy.get(),call_.rt,target_);}
    if(copy->leaving || copy->pc!=site_)fault("a call to",target_,copy->pc);
    *regs_=*copy;
    // What the callee leaves, as if run in place: the registers (but sp and ra), HI/LO, FCR31, VU0; the clock.
    R5900Context &t=*call_.ctx;
    for(int r=1;r<32;++r)if(r!=29 && r!=31)t.r[r]=regs_->r[r];
    std::memcpy(t.fu,regs_->fu,sizeof t.fu);
    t.cycles=regs_->cycles;t.checkpoints=regs_->checkpoints;
    t.hi=regs_->hi;t.lo=regs_->lo;t.hi1=regs_->hi1;t.lo1=regs_->lo1;t.sa=regs_->sa;
    t.fcr31=regs_->fcr31;t.facc=regs_->facc;
    std::memcpy(t.vu0_vf,regs_->vu0_vf,sizeof t.vu0_vf);
    t.vu0_acc=regs_->vu0_acc;
    std::memcpy(t.vi,regs_->vi,sizeof t.vi);
    t.vu0_q_bits=regs_->vu0_q_bits;t.vu0_i_bits=regs_->vu0_i_bits;t.vu0_p_bits=regs_->vu0_p_bits;
    t.vu0_r=regs_->vu0_r;t.vu0_status=regs_->vu0_status;t.vu0_mac=regs_->vu0_mac;
    t.vu0_clip_flags=regs_->vu0_clip_flags;t.vu0_cmsar0=regs_->vu0_cmsar0;
    return *this;
}
uint32_t GuestCall::v0()const{return regs_->r[2].uw[0];}
float GuestCall::f0()const{float f;std::memcpy(&f,&regs_->fu[0],4);return f;}

Add::Add(Routine &routine){routine.next=g_routines;g_routines=&routine;}

size_t boundCount(){return g_bound.size();}
bool runsDecompiled(Runtime *rt,uint32_t address){
    if(g_mode!=Mode::on || g_reference>0)return false;
    const Bound *b=find(rt,address);
    return b && !b->skip;
}

bool runDirect(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target){
    if(proveCall(ram,ctx,rt,target))return true;
    // Check mode: a decompiled caller's direct call goes through entry() (counted, sampled, checked) as a call through
    // the override does. Run recompiled instead, a routine whose callers are all decompiled was never checked (mod003
    // 381560 and five more once their callers 3748f0 ... were lifted: the check test's "called but never checked").
    if(g_mode==Mode::check && g_reference==0){
        Bound *b=find(rt,target);
        if(!b || b->skip)return false;
        ctx->pc=target;entry(ram,ctx,rt);return true;
    }
    if(g_mode!=Mode::on || g_reference>0)return false;
    Bound *b=find(rt,target);
    if(!b || b->skip)return false;
    // As the original's direct call: no entry bookkeeping and no trace record (the recompiled caller reaches no
    // override), the decompiled body in place of the recompiled one.
    ++b->calls;
    // The context's pc is the callee's entry while it runs, as the generated function sets it first thing: the port's
    // native sites check it (the three-sine sites in mod001 2150f0 want 0x2150f0; a lifted caller left its own site).
    const bool timed=beginTimed(ctx,rt,target,&b);
    ctx->pc=target;
    Call call{ram,ctx,rt};call.resumedAt=target;runBody(*b,call);finish(call);
    if(timed)endTimed(&b);
    return true;
}

bool runBound(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t address){
    if(!g_runtime || !find(rt,address))return false;
    ctx->pc=address;entry(ram,ctx,rt);return true;
}

bool isPlain(Runtime *rt,uint32_t address){const Bound *b=find(rt,address);return b && !b->skip && b->clean;}
const char *symbolAt(Runtime *rt,uint32_t address){const Bound *b=find(rt,address);return b?b->routine->symbol:"-";}

bool isDecompiled(uint32_t address){
    auto it=std::lower_bound(g_bound.begin(),g_bound.end(),address,[](const Bound &b,uint32_t a){return b.routine->address<a;});
    return it!=g_bound.end() && it->routine->address==address;
}

void install(Runtime &rt){
    linkFrameRoutines();linkGameDataRoutines();linkBattleRoutines();linkFieldRoutines();linkStoryRoutines();linkBattleBlockRoutines();linkLeaderRoutines();linkGeneralRoutines();linkLiftedReaders();linkLiftedStory();linkLiftedMoved();linkLiftedEvents();linkLiftedField();linkLiftedBattleCore();linkLiftedBattleEnemies();linkLiftedModules();linkCleanRoutines();linkCensusProbes();
    if(!g_bound.empty())return;   // once
    if(const char *env=VP2S_ENV("VP2S_DECOMP")){const std::string v=env;
        g_mode=v=="off" || v=="0"?Mode::off:v=="check"?Mode::check:Mode::on;}
    if(const char *n=VP2S_ENV("VP2S_DECOMP_REPORTS"))g_reportsLeft=uint32_t(std::atoi(n));
    g_every=VP2S_ENV("VP2S_DECOMP_EVERY")!=nullptr;
    const bool census=VP2S_ENV("VP2S_DECOMP_CENSUS")!=nullptr;
    // VP2S_DECOMP_OVERRIDES=<lo>-<hi> (hex): the port's own overrides there, to leave out of a module's list.
    if(const char *range=VP2S_ENV("VP2S_DECOMP_OVERRIDES")){
        char *e=nullptr;const uint32_t lo=uint32_t(std::strtoul(range,&e,16)),hi=e && *e=='-'?uint32_t(std::strtoul(e+1,nullptr,16)):lo;
        for(uint32_t a=lo;a<=hi;a+=4)if(rt.functions.override(a))
            std::fprintf(stderr,"[vp2s:decomp] port override 0x%06x%s\n",a,wrappedByPort(a)?" (wrapped)":"");
    }
    if(VP2S_ENV("VP2S_DECOMP_PROVE"))prove(g_routines);
    // A comparison with the original, register by register, is the drafts': a cleaned routine keeps no dead register.
    g_drafts=VP2S_ENV("VP2S_DECOMP_DRAFTS")!=nullptr || g_mode==Mode::check
        || (VP2S_ENV("VP2S_DECOMP_RECORD")!=nullptr && !scrubbing());
    unsigned conflicts=0;
    for(Routine *r=g_routines;r;r=r->next){
        // Census probes (census_probes.cpp): only in a census run, and never over a routine of their address.
        if(std::strncmp(r->symbol,"census:",7)==0){
            if(!census)continue;
            bool taken=false;for(Routine *o=g_routines;o;o=o->next)taken|=o!=r && o->address==r->address && std::strncmp(o->symbol,"census:",7)!=0;
            if(taken)continue;
        }
        if(rt.functions.override(r->address) && !wrappedByPort(r->address)){   // every one listed, then the abort
            std::fprintf(stderr,"[vp2s:decomp] %s @0x%06x: already overridden by the port\n",r->symbol,r->address);++conflicts;continue;}
        g_bound.push_back(Bound{r});
        g_bound.back().clean=findClean(*r);
    }
    if(conflicts){std::fflush(stderr);std::abort();}
    // VP2S_DECOMP_SKIP=a,b,...: routines whose symbol contains one of them, or at one of these addresses (0x...), keep
    // their original; VP2S_DECOMP_ONLY=...: the other way round; VP2S_DECOMP_TRACE=...: their first calls' sp and ra.
    auto listed=[](const char *env,const Routine &r){
        const std::string list=env?env:"";size_t at=0;
        while(at<=list.size()){
            const size_t end=std::min(list.find(',',at),list.size());const std::string item=list.substr(at,end-at);
            if(!item.empty() && (std::strstr(r.symbol,item.c_str()) || (item.rfind("0x",0)==0 && std::strtoul(item.c_str(),nullptr,16)==r.address)))return true;
            at=end+1;}
        return false;};
    const char *skipList=VP2S_ENV("VP2S_DECOMP_SKIP"),*onlyList=VP2S_ENV("VP2S_DECOMP_ONLY"),*traceList=VP2S_ENV("VP2S_DECOMP_TRACE");
    for(Bound &b:g_bound){b.skip=listed(skipList,*b.routine) || (onlyList && !listed(onlyList,*b.routine));b.trace=listed(traceList,*b.routine);}
    // Stable: routines sharing an address keep their registration order (the guards choose among them; an unstable
    // order made which one ran depend on the build when two guards both passed).
    std::stable_sort(g_bound.begin(),g_bound.end(),[](const Bound &a,const Bound &b){return a.routine->address<b.routine->address;});
    indexBound();
    for(size_t i=0;i<g_bound.size();++i)
        for(size_t k=0;k<g_bound[i].routine->siteCount;++k)g_sites.emplace_back(g_bound[i].routine->sites[k].pc,i);
    std::sort(g_sites.begin(),g_sites.end());
    for(const Bound &b:g_bound)if(!wrappedByPort(b.routine->address))rt.functions.setOverride(b.routine->address,&entry);
    // A place already bound by the port (an override of its own). Another routine at the same address is another
    // module's (the overlays): its guard word tells them apart, and tools/vp2_decomp_guards.py (a test) makes sure no
    // guard word is found at its address in more than one module.
    auto conflict=[&](uint32_t pc,size_t){
        const RecompiledFunction existing=rt.functions.override(pc);
        return existing && existing!=&entry;};
    for(const auto &[pc,i]:g_sites){
        if(conflict(pc,i)){
            std::fprintf(stderr,"[vp2s:decomp] %s: site 0x%06x already bound\n",g_bound[i].routine->symbol,pc);std::fflush(stderr);std::abort();}
        rt.functions.setOverride(pc,&entry);}
    if(const char *path=VP2S_ENV("VP2S_DECOMP_RECORD")){
        g_record=std::fopen(path,"wb");
        if(!g_record){std::fprintf(stderr,"[vp2s:decomp] cannot write %s\n",path);std::fflush(stderr);std::abort();}
        g_full=VP2S_ENV("VP2S_DECOMP_RECORD_FULL")!=nullptr;
        if(!g_full)std::fwrite(kCompactMagic,1,sizeof kCompactMagic,g_record);
        // Taps on the resumable routines' callees with code of their own (a library stub is left alone).
        for(const Bound &b:g_bound)for(size_t k=0;k<b.routine->siteCount;++k){
            const uint32_t target=b.routine->sites[k].target;
            if(!target || b.routine->sites[k].direct || std::any_of(g_taps.begin(),g_taps.end(),[&](const Tap &t){return t.target==target;}))continue;
            const RecompiledFunction prior=rt.functions.override(target);
            if(!prior && !rt.functions.generated(target))continue;
            g_taps.push_back(Tap{target,prior});}
        std::sort(g_taps.begin(),g_taps.end(),[](const Tap &a,const Tap &b){return a.target<b.target;});
        for(const Tap &t:g_taps)rt.functions.setOverride(t.target,&tap);
        std::atexit(summary);
    }
    if((g_mode!=Mode::on || VP2S_ENV("VP2S_DECOMP_PROBES")) && !g_record)std::atexit(summary);
    installClean(rt);
    // Records move out of guest RAM only with every routine on (an original reads the guest bytes).
    g_runtime=&rt;
#ifdef VP2S_DECOMP_WIDE
    const bool allRun=true;   // a skipped routine's recompiled original sees the moved records too (guest_access.h)
#else
    const bool allRun=std::none_of(g_bound.begin(),g_bound.end(),[](const Bound &b){return b.skip;});
#endif
    moved::install(rt,g_mode==Mode::on && allRun);
    std::fprintf(stderr,"[vp2s:decomp] %zu routines bound, %zu of them plain C++ (%s)\n",g_bound.size(),
        size_t(std::count_if(g_bound.begin(),g_bound.end(),[](const Bound &b){return b.clean!=nullptr;})),g_mode==Mode::on?"on":g_mode==Mode::off?"off":"check");
}

}
