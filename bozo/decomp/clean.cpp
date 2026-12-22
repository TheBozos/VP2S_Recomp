// The cleaned routines' registry, the scrub that lets a run with them be compared, and their proof (clean.h).
#include "decomp/clean.h"

#include "native_env.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <string_view>
#include <thread>
#include <atomic>
#include <vector>

namespace vp2s::decomp {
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
    return it!=g_sorted.end() && key(**it)==key(want)?*it:nullptr;
}

bool scrubbing(){static const char *const v=VP2S_ENV("VP2S_DECOMP_SCRUB");static const bool on=v && *v!='0';return on;}

void scrub(const CleanRoutine &clean,const Call &call){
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

// ---- The proof ---------------------------------------------------------------------------------------------------
namespace {
// Why a round ended early. Only a draft's read outside memory may leave the clean one running on (it drops reads whose
// value nothing uses); anything else that is not the same on both sides is a difference.
enum class Why {none,read,write,runsOn,noDraft,other};
struct Nowhere {Why why;};
const Routine *g_drafts=nullptr;       // every bound draft: a jump into a shared tail runs that tail's
std::string g_module;                  // the module of the routine being proven ("mod001::")
std::map<uint32_t,std::vector<const Routine *>> g_at;
const Routine *draftAt(uint32_t address){
    if(g_at.empty())for(const Routine *r=g_drafts;r;r=r->next)g_at[r->address].push_back(r);
    const auto it=g_at.find(address);
    if(it==g_at.end())return nullptr;
    const Routine *main=nullptr;
    for(const Routine *r:it->second){
        if(std::string_view(r->symbol).starts_with(g_module))return r;
        if(std::string_view(r->symbol).starts_with("main::"))main=r;
    }
    return main?main:it->second.size()==1?it->second.front():nullptr;
}
// Nothing but memory: an access outside it ends that round.
struct ProofServices : bozo::RuntimeServices {
    int depth=0;
    void unknownTarget(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target)override{
        const Routine *r=draftAt(target);
        if(!r || !r->body)throw Nowhere{Why::noDraft};
        if(depth>400)throw Nowhere{Why::runsOn};   // tails that jump to each other: a loop
        Call call{ram,ctx,rt};call.resumedAt=target;
        ++depth;r->body(call);--depth;
        if(!call.left)ctx->pc=ctx->r[31].uw[0];   // back at its caller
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
    void vu0CallMicroprogram(uint8_t *,R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    uint32_t vu0ControlRead(R5900Context *,Runtime *,uint32_t)override{throw Nowhere{Why::other};}
    void vu0ControlWrite(R5900Context *,Runtime *,uint32_t,uint32_t)override{throw Nowhere{Why::other};}
    void ioRead(R5900Context *,Runtime *,uint32_t,uint32_t,uint64_t *)override{throw Nowhere{Why::read};}
    void ioWrite(R5900Context *,Runtime *,uint32_t,uint32_t,const uint64_t *)override{throw Nowhere{Why::write};}
};

using Random=std::mt19937_64;
// A word as the game's memory has them: mostly pointers to somewhere mapped, small numbers, floats, flags.
uint32_t g_pointers=0;   // more of the words pointers, for the routines that follow several (the second pass)
uint32_t word(Random &g){
    const uint64_t r=g();const uint32_t v=uint32_t(r>>32);uint32_t kind=uint32_t(r&15);
    if((r>>4&15)<g_pointers)kind=0;
    if(kind<8)return 0x100000u+(v%0x1e00000u&~15u);
    if(kind<11)return v&15u;
    if(kind<12)return v&255u;
    if(kind<13)return uint32_t(-int32_t(v&31u));
    if(kind<15){const float f=float(int32_t(v&0xffffu)-0x8000)/float(1u<<(v>>28));uint32_t b;std::memcpy(&b,&f,4);return b;}
    return v;
}

struct Side {
    Runtime rt;ProofServices services;R5900Context ctx;
    uint8_t *ram(){return rt.memory.flat();}
    Side(){rt.services=&services;}
};

constexpr uint32_t kProofStack=0x1f80000u;

struct Verdict {bool ok=true;unsigned ran=0,ended=0,unread=0,why[6]={};std::string what;};

Verdict proveOne(const Routine &draft,const CleanRoutine &clean,Side &a,Side &b,unsigned rounds){
    Verdict v;
    Random g(draft.address*0x9e3779b97f4a7c15ull+draft.guard);
    auto start=std::make_unique<R5900Context>();
    for(unsigned round=0;round<rounds;++round){
        R5900Context &c=*start;
        for(int r=1;r<32;++r){c.r[r].ud[0]=Call::sx32(word(g));c.r[r].ud[1]=g();}
        // Every other round the first arguments are surely places.
        if(round&1)for(int r=4;r<6;++r)c.r[r].ud[0]=0x100000u+(uint32_t(g())%0x1d00000u&~15u);
        for(int f=0;f<32;++f)c.fu[f]=word(g);
        c.r[29].ud[0]=kProofStack;c.r[31].ud[0]=0x100000;
        c.hi=g();c.lo=g();
        c.cycleLimit=320000;   // a draft's loop that runs on ends here (yield): 10,000 turns
        // Fresh words around the first arguments, some equal to each other so that equality tests go both ways.
        for(int r=4;r<8;++r){
            const uint32_t p=uint32_t(c.r[r].ud[0])&~3u;
            if(p<0x100000u || p>0x1f00000u)continue;
            for(uint32_t k=0;k<0x400;k+=4){const uint32_t w=(g()&7)?word(g):0u;
                std::memcpy(a.ram()+p+k,&w,4);std::memcpy(b.ram()+p+k,&w,4);}
        }
        a.ctx=c;b.ctx=c;a.services.depth=0;
        Why enda=Why::none,endb=Why::none;
        Call ca{a.ram(),&a.ctx,&a.rt};const Call cb{b.ram(),&b.ctx,&b.rt};
        ca.resumedAt=draft.address;
        try{draft.body(ca);}catch(const Nowhere &e){enda=e.why;}
        ++v.why[int(enda)];
        const bool on=enda==Why::runsOn || enda==Why::noDraft || enda==Why::other;   // nothing to compare with (and a loop that runs on would not end)
        if(!on)try{clean.run(cb);}catch(const Nowhere &e){endb=e.why;}
        clean::g_call=nullptr;
        char text[160];
        if(!on && enda!=endb && enda!=Why::read){
            std::snprintf(text,sizeof text,"round %u: the draft ended early for %d, the clean one for %d",round,int(enda),int(endb));
            v.ok=false;v.what=text;return v;}
        if(enda!=Why::none){
            ++v.ended;v.unread+=enda==Why::read && endb==Why::none;
            // The writes made before it may be in another order: start both again from the same memory.
            std::memcpy(b.ram(),a.ram(),bozo::kFlatBytes);continue;}
        ++v.ran;
        scrub(clean,ca);scrub(clean,cb);
        for(int r=1;r<32;++r)if(a.ctx.r[r].ud[0]!=b.ctx.r[r].ud[0]){
            std::snprintf(text,sizeof text,"round %u: r%d draft 0x%llx clean 0x%llx",round,r,
                (unsigned long long)a.ctx.r[r].ud[0],(unsigned long long)b.ctx.r[r].ud[0]);
            v.ok=false;v.what=text;return v;}
        for(int f=0;f<32;++f)if(a.ctx.fu[f]!=b.ctx.fu[f]){
            std::snprintf(text,sizeof text,"round %u: f%d draft 0x%08x clean 0x%08x",round,f,a.ctx.fu[f],b.ctx.fu[f]);
            v.ok=false;v.what=text;return v;}
        if(a.ctx.fcr31!=b.ctx.fcr31){std::snprintf(text,sizeof text,"round %u: fcr31 0x%x 0x%x",round,a.ctx.fcr31,b.ctx.fcr31);
            v.ok=false;v.what=text;return v;}
    }
    if(std::memcmp(a.ram(),b.ram(),bozo::kFlatBytes)!=0){
        uint32_t at=0;while(a.ram()[at]==b.ram()[at])++at;
        char text[160];uint32_t x,y;std::memcpy(&x,a.ram()+(at&~3u),4);std::memcpy(&y,b.ram()+(at&~3u),4);
        std::snprintf(text,sizeof text,"memory at 0x%x: draft 0x%08x clean 0x%08x",at&~3u,x,y);
        v.ok=false;v.what=text;
    }
    return v;
}
}

bool proveCall(uint8_t *ram,R5900Context *ctx,Runtime *rt,uint32_t target){
    if(!g_drafts)return false;
    rt->services->unknownTarget(ram,ctx,rt,target);return true;
}

void prove(Routine *drafts){
    const unsigned rounds=std::max(1,std::atoi(VP2S_ENV("VP2S_DECOMP_PROVE")));
    std::vector<std::pair<const Routine *,const CleanRoutine *>> work;
    for(const Routine *r=drafts;r;r=r->next)if(const CleanRoutine *c=findClean(*r))work.emplace_back(r,c);
    std::sort(work.begin(),work.end(),[](auto &x,auto &y){return x.first->address<y.first->address;});
    size_t registered=0;for(const CleanRoutine *c=g_clean;c;c=c->next)++registered;
    // One pair of memories, one thread: clean::g_call and the moved look-up are the process's.
    Random g(20261222);
    auto a=std::make_unique<Side>(),b=std::make_unique<Side>();
    for(uint32_t at=0;at<bozo::kFlatBytes;at+=4){const uint32_t w=word(g);std::memcpy(a->ram()+at,&w,4);}
    std::memcpy(b->ram(),a->ram(),bozo::kFlatBytes);
    size_t failed=0,never=0;uint64_t ran=0,ended=0,unread=0;
    unsigned why[6]={};g_drafts=drafts;
    const char *watch=VP2S_ENV("VP2S_DECOMP_PROVE_LOG");   // each routine's address before it runs (one that hangs)
    for(auto [d,c]:work){
        if(watch)std::fprintf(stderr,"[prove] 0x%06x\n",d->address);
        g_module=d->symbol;   // "mod001::fn_...": the hand-written ones name a class, and are the main program's
        g_module=g_module.starts_with("mod") && g_module.find("::")==6?g_module.substr(0,8):"main::";
        g_pointers=0;
        Verdict v=proveOne(*d,*c,*a,*b,rounds);
        if(v.ok && v.ran<rounds/4){g_pointers=14;const Verdict w=proveOne(*d,*c,*a,*b,rounds);
            v.ok=w.ok;v.what=w.what;v.ran+=w.ran;v.ended+=w.ended;v.unread+=w.unread;
            for(int k=0;k<6;++k)v.why[k]+=w.why[k];}
        ran+=v.ran;ended+=v.ended;unread+=v.unread;never+=v.ok && !v.ran;
        for(int k=0;k<6;++k)why[k]+=v.why[k];
        if(!v.ran && v.ok)std::fprintf(stderr,"[prove] never ran to its end: 0x%06x %s (read %u, write %u, runs on %u, no draft %u, other %u)\n",
            d->address,d->symbol,v.why[1],v.why[2],v.why[3],v.why[4],v.why[5]);
        if(!v.ok){
            ++failed;
            if(failed<=200)std::fprintf(stderr,"[prove] DIFFERS 0x%06x %s: %s\n",d->address,d->symbol,v.what.c_str());
            std::memcpy(b->ram(),a->ram(),bozo::kFlatBytes);
        }
    }
    std::fprintf(stderr,"[prove] %zu cleaned routines (%zu registered): %zu differ, %zu never ran to their end; %llu rounds compared, %llu ended outside memory (%llu the draft only: a read nothing uses)\n",
        work.size(),registered,failed,never,(unsigned long long)ran,(unsigned long long)ended,(unsigned long long)unread);
    std::fprintf(stderr,"[prove] drafts ended early: read %u, write %u, runs on %u, no draft %u, other %u\n",why[1],why[2],why[3],why[4],why[5]);
    std::fflush(stderr);
    std::_Exit(failed || registered!=work.size()?1:0);
}

}
