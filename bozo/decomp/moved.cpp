// Records moved out of guest RAM (moved.h).
#include "end_image.h"
#include "decomp/clean.h"
#include "decomp/moved.h"

#include "decomp/game_data.h"
#include "decomp/objects.h"
#include "decomp/routine.h"
#include "native_env.h"
#include "native_world.h"

#include "bozo/runtime.h"
#include "bozo/state.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <string>
#include <cstring>
#include <stdexcept>
#include <map>
#include <vector>

namespace vp2s::decomp::moved {
uint8_t *atRest(uint32_t address,uint32_t n){
    if(!g_any)return nullptr;
    const uint32_t a=ramAddress(address);
    if(a>=0x2000000u && a+n>=a)return nullptr;
    if(uint8_t *o=objectAt(a,n))return o;
    const PageSlot *p=pageOf(a,n);
    if(!p)return atScan(address,a,n);
    for(unsigned j=0;j<p->n;++j){
        const Record &r=*g_active[p->k[j]];
        const uint32_t o=a-r.home;
        if(o<r.size){if(n>r.size-o)straddle(address,n);return r.bytes+o;}
        if(a<r.home && a+n>r.home)straddle(address,n);
    }
    return nullptr;
}
PageSlot g_pages[0x2000];
uint8_t g_objectAt[0x200000];

namespace {

// Each record's block id in the game-data table (blockWithId) and its native storage.
// The records (moved.h holds only the capacity): their names, in state order; new records go at the end.
constexpr const char *kNames[]={"story","block 4","battle record","general record","roster","file table","field manager",
                               "camp cheats","settings tabs"};
// The recompiled code sees the moved records too (guest_access.h): every game write reaches the native copy.
#ifdef VP2S_DECOMP_WIDE
constexpr bool kWide=true;
#else
constexpr bool kWide=false;
#endif
constexpr unsigned kMax=sizeof(kNames)/sizeof(kNames[0]);
static_assert(kMax<=kCap,"moved.h kCap");
const bool g_named=[]{for(unsigned i=0;i<kMax;++i)g_records[i].name=kNames[i];return true;}();
constexpr uint32_t kIds[kMax]={kStoryBlock,4,5,1,kRosterBlock};
// A record at a fixed address (no block id): its home and size. The file table is filled at boot by 11ec40 (decompiled:
// it writes the native copy once taken) and patched by the language code (guestBytes).
struct Fixed{uint32_t home,size;};
// The port's camp Cheats rows (0x82000, native_camp_cheats.h) and Settings tabs (0x83000, native_settings_tabs.cpp):
// port data the port parked below the game's image for game code to draw; written by the port (guestBytes), read
// by decompiled routines only.
constexpr std::array<Fixed,kMax> kFixed=[]{std::array<Fixed,kMax> f{};f[5]={0x1ca63c,0x9000};f[6]={0x48e1d0,0xf0};
    f[7]={0x82000,0xc40};f[8]={0x83000,0x1000};return f;}();
// An overlay's record (in its .bss): there while the overlay is resident (its word `guardWord` at `guardAt`) and set up
// (the word at `anchorAt` holds the record's home). Another overlay loaded over it (the battle cores mod027 / mod028
// over mod003) makes the guest bytes that overlay's: the record is let go then, never written back.
struct Bound{uint32_t guardAt,guardWord,anchorAt;};
constexpr Bound kBound[kMax]={{},{},{},{},{},{},{0x48dfa0,0x27bdfff0u,0x48e048}};
// The heap's objects are not listed here: objects.cpp takes them all, by class.
uint32_t g_fixedSize=0;   // VP2S_DECOMP_FIXED_RANGE's size (a debug switch)
std::vector<uint8_t> g_storage[kMax];
bool g_on=false;
// Guest-call scopes open (the records back in RAM while > 0), each record's home while suspended, takes so far.
int g_depth=0;
uint32_t g_suspended[kMax];
unsigned g_takes=0;
uint64_t g_libraryBytes=0,g_libraryCalls=0;   // memcpy / memset done on the native copy
// The outermost open scope's callee and argument registers; frames that ended inside a scope, by that callee.
uint32_t g_outer=0,g_outerRa=0,g_outerRegs[8];
bool g_passPending=false;   // a frame's pass skipped inside a scope: run at its close
// The host stack address of the outermost open scope. A bozo_jump (a longjmp: a lifted tail jump, a recursive routine's
// unwind) leaves through scopes without their destructors: a scope whose host frame is gone (the stack is above it
// now) is closed by hand, else g_depth stays up for good and no record moves again (it hid the moves for whole runs).
uintptr_t g_scopeAt=0;uint64_t g_deadScopes=0;
std::map<std::pair<uint32_t,uint32_t>,uint64_t> g_framesFrom;   // (target, the decompiled caller's ra): frames
std::map<uint32_t,uint64_t> g_framesIn;
uint64_t g_frames=0;
// Guest calls made with an argument pointing into a moved record, by callee (other than the memory libraries): the
// readers still to decompile. Printed at exit.
std::map<uint32_t,uint64_t> g_calls;
// The game's memory libraries (main): they run natively over guest RAM, with the record put back for the call.
bool memoryLibrary(uint32_t target){return target==0x132c88 /* memcpy */ || target==0x132e40 /* memset */;}

// Kernel calls that take numbers only (a thread's or a semaphore's), or nothing. What the other argument registers
// still hold is no argument, and WaitSema and SleepThread wait: a thread must not be left inside a scope.
bool numbersOnly(uint32_t target){
    switch(target){
    case 0x1370d0:case 0x137100:case 0x137110:                         // GetThreadId, SleepThread, WakeupThread
    case 0x1371f0:case 0x137200:case 0x137210:case 0x137220:return true; // DeleteSema, SignalSema, iSignalSema, WaitSema
    default:return false;}
}

// The poison byte of record i: kPoison, or 0x80 + i with VP2S_DECOMP_POISON_ID (a debug switch: a poison pointer then
// names the record it was read from, 0x8b8b8b8b = record 11).
uint8_t poisonOf(unsigned i){static const bool id=VP2S_ENV("VP2S_DECOMP_POISON_ID")!=nullptr;return id?uint8_t(0x80+i):kPoison;}
uint8_t *host(Runtime *rt,uint32_t at,uint32_t n){return rt?rt->memory.hostPointer(at,n):nullptr;}
// The active list and its page index (moved.h): the pages the last refresh filled are cleared, then each active
// record entered on every page it covers.
uint16_t g_filled[0x2000];unsigned g_filledCount=0;
void refresh(){
    for(unsigned j=0;j<g_filledCount;++j)g_pages[g_filled[j]].n=0;
    g_filledCount=0;g_activeCount=0;
    for(Record &r:g_records)if(r.home){
        const unsigned k=g_activeCount++;g_active[k]=&r;
        if(!r.size || r.home>=0x2000000u)continue;
        const uint32_t last=std::min<uint32_t>(r.home+r.size-1,0x1ffffffu);
        for(uint32_t page=r.home>>12;page<=last>>12;++page){
            PageSlot &slot=g_pages[page];
            if(!slot.n)g_filled[g_filledCount++]=uint16_t(page);
            if(slot.n==kPageMany)continue;
            if(slot.n<sizeof slot.k/sizeof slot.k[0])slot.k[slot.n++]=uint16_t(k);else slot.n=kPageMany;
        }
    }
    refreshAny();
}

// The record taken from guest RAM: copied, then the guest bytes poisoned.
void take(Runtime *rt,unsigned i,uint32_t block){
    Record &r=g_records[i];r.home=0;refresh();
    const uint32_t size=kFixed[i].size?(g_fixedSize?g_fixedSize:kFixed[i].size):blockSize(rt,block);uint8_t *guest=host(rt,block,size);
    objectsBack(block,size,"a record's");
    if(!size || !guest){std::fprintf(stderr,"[vp2s:decomp] %s: block at 0x%06x has no size\n",r.name,block);std::abort();}
    g_storage[i].assign(guest,guest+size);
    r.bytes=g_storage[i].data();r.size=size;r.home=block&0x1fffffff;
    ++g_takes;
    std::memset(guest,poisonOf(i),size);
    refresh();
}
uint32_t guestWord(Runtime *rt,uint32_t at){uint32_t v=0;if(const uint8_t *p=host(rt,at,4))std::memcpy(&v,p,4);return v;}
// A word as the game sees it: from a moved record's native copy when it lies in one.
uint32_t gameWord(Runtime *rt,uint32_t at){uint32_t v=0;if(const uint8_t *p=within(at,4))std::memcpy(&v,p,4);else v=guestWord(rt,at);return v;}
// Whether an overlay's record is in place in guest RAM (always for the others).
bool resident(Runtime *rt,unsigned i,uint32_t home){
    const Bound &b=kBound[i];
    return !b.guardAt || (gameWord(rt,b.guardAt)==b.guardWord && (gameWord(rt,b.anchorAt)&0x1fffffff)==home);
}
uint64_t g_letGo=0;
// While a record is moved its guest bytes are poison and nothing writes there (a missed reader's write is the in-place
// proof's to find).
bool untouched(Runtime *rt,unsigned i){
    const Record &r=g_records[i];
    const uint8_t *guest=host(rt,r.home,r.size);
    if(!guest)return false;
    const uint8_t p=poisonOf(i);
    for(uint32_t k=0;k<r.size;++k)if(guest[k]!=p)return false;
    return true;
}
// An overlay's record whose overlay is gone is let go. `moved`: the record is out of RAM now (its home poison), not just put back for a guest call.
bool gone(Runtime *rt,unsigned i,bool moved){
    Record &r=g_records[i];
    if(!r.home)return false;
    if(resident(rt,i,r.home))return false;
    // Wide: whoever took the home over (the allocator, a new object's owner, the copy that loads another overlay there)
    // wrote the native copy: always written back, but for what the port itself wrote in RAM (no longer poison).
    if(kWide && moved){
        if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
    }
    r.home=0;++g_letGo;refresh();return true;
}
void putBack(Runtime *rt,unsigned i){
    Record &r=g_records[i];if(!r.home || gone(rt,i,true))return;
    if(uint8_t *guest=host(rt,r.home,r.size))std::memcpy(guest,r.bytes,r.size);
}
void takeBack(Runtime *rt,unsigned i){
    Record &r=g_records[i];if(!r.home || gone(rt,i,false))return;
    if(uint8_t *guest=host(rt,r.home,r.size)){std::memcpy(r.bytes,guest,r.size);std::memset(guest,poisonOf(i),r.size);}
}

void summary(){
    objectsSummary();
    if(g_on){
        std::fprintf(stderr,"[vp2s:decomp] moved records at exit: scope depth %d, %u takes, %llu library copies (%llu bytes) native;",
            g_depth,g_takes,(unsigned long long)g_libraryCalls,(unsigned long long)g_libraryBytes);
        std::fprintf(stderr," %llu overlay records let go;",(unsigned long long)g_letGo);
        for(unsigned i=0;i<kMax;++i)std::fprintf(stderr," %s %06x(%06x)",g_records[i].name,g_records[i].home,g_suspended[i]);
        std::fprintf(stderr,"\n");
    }
    if(g_deadScopes)std::fprintf(stderr,"[vp2s:decomp] %llu scopes left open by a jump, closed\n",(unsigned long long)g_deadScopes);
    for(const auto &[target,n]:g_framesIn)
        std::fprintf(stderr,"[vp2s:decomp] %llu of %llu frames ended inside a guest call to 0x%06x\n",(unsigned long long)n,(unsigned long long)g_frames,target);
    for(const auto &[key,n]:g_framesFrom)
        std::fprintf(stderr,"[vp2s:decomp]   %llu of them: the call to 0x%06x returning to 0x%06x\n",(unsigned long long)n,key.first,key.second);
    if(g_depth)std::fprintf(stderr,"[vp2s:decomp] open at exit: 0x%06x a0-t3 %08x %08x %08x %08x %08x %08x %08x %08x\n",g_outer,
        g_outerRegs[0],g_outerRegs[1],g_outerRegs[2],g_outerRegs[3],g_outerRegs[4],g_outerRegs[5],g_outerRegs[6],g_outerRegs[7]);
    if(g_calls.empty())return;
    for(const auto &[target,n]:g_calls)
        std::fprintf(stderr,"[vp2s:decomp] guest call to 0x%06x with a moved record's address: %llu times\n",target,(unsigned long long)n);
}

}  // namespace

// Debug (VP2S_DECOMP_POISON_CHECK): the first heap record whose home is no longer all poison while moved, by name;
// nullptr when none. install.cpp asks after each decompiled routine to find a stray writer.
const char *firstWritten(Runtime *rt){
    if(g_depth)return nullptr;
    for(unsigned i=0;i<kMax;++i)if(g_records[i].home && !untouched(rt,i))return g_records[i].name;
    return nullptr;
}
bool nativeLibrary(uint32_t target,const R5900Context *ctx){
    if(!g_any || !memoryLibrary(target))return false;
    const uint32_t a0=ctx->r[4].uw[0],a1=ctx->r[5].uw[0],n=ctx->r[6].uw[0];
    if(!n || n>0x2000000u)return false;
    // A side that heap objects hold in part goes back to RAM (both sides, when the copy cannot run natively).
    objectRange(ramAddress(a0),n);if(target!=0x132e40)objectRange(ramAddress(a1),n);
    const bool to=within(a0,n)!=nullptr,toOther=!to && touches(a0,n);
    const auto back=[&](bool natively){if(!natively){objectsBack(a0,n,"copy");if(target!=0x132e40)objectsBack(a1,n,"copy");}return natively;};
    if(target==0x132e40)return back(to);   // memset: the destination only
    const bool from=within(a1,n)!=nullptr,fromOther=!from && touches(a1,n);
    return back((to || from) && !toOther && !fromOther);
}
void libraryBytes(Runtime *rt,uint32_t target,uint32_t a0,uint32_t a1,uint32_t n){
    ++g_libraryCalls;g_libraryBytes+=n;
    uint8_t *to=within(a0,n);
    if(!to)to=host(rt,a0,n);
    if(!to)throw std::runtime_error("native record copy outside guest memory");
    if(target==0x132e40){std::memset(to,uint8_t(a1),n);return;}
    const uint8_t *from=within(a1,n);
    if(!from)from=host(rt,a1,n);
    if(!from)throw std::runtime_error("native record copy outside guest memory");
    std::memmove(to,from,n);
}

bool argumentsPoint(const R5900Context *ctx){
    // a0-a3 only: t0-t3 often hold a caller's leftovers (435a90, the field's long-running process, was entered with
    // t3 = the general record and kept the records suspended for 81% of the frames). A callee that does take a record
    // pointer in t0-t3 reads the poison, which the in-place proof shows.
    static const bool withT=VP2S_ENV("VP2S_DECOMP_SCOPE_T")!=nullptr;   // a debug switch: t0-t3 count too
    for(int r=4;r<(withT?12:8);++r){
        if(recordWithin(ctx->r[r].uw[0],1))return true;   // (heap objects: every reader sees them, no scope)
    }
    return false;
}

// While a scope is open the records are back in guest RAM and not moved: every access, decompiled code's included,
// reaches the one copy there (a decompiled callee writing the native bytes while guest code had the guest copy lost
// its writes). Scopes nest (a decompiled callee calls on with the pointer): the outermost one puts the records back
// and takes them again.
void pass(Runtime *rt);   // the frame's takes and let-gos (below)
// The table's records at home for a call into guest code, and out again (the heap objects stay out: that code sees them).
void recordsBack(Runtime *rt){for(unsigned i=0;i<kMax;++i)putBack(rt,i);}
void recordsOut(Runtime *rt){for(unsigned i=0;i<kMax;++i)takeBack(rt,i);}
// Closes the scopes a longjmp left open, when the host stack at `here` is above the outermost one.
void dropDeadScopes(Runtime *rt,uintptr_t here){
    if(!g_depth || here<=g_scopeAt)return;
    g_depth=0;g_scopeAt=0;++g_deadScopes;
    for(unsigned i=0;i<kMax;++i)g_records[i].home=g_suspended[i];
    refresh();
    recordsOut(rt);
}
GuestCallScope::GuestCallScope(Runtime *r):rt(r),active(g_any){
    if(active)dropDeadScopes(rt,reinterpret_cast<uintptr_t>(this));
    if(active && !g_depth++){
        g_scopeAt=reinterpret_cast<uintptr_t>(this);
        recordsBack(rt);
        for(unsigned i=0;i<kMax;++i){g_suspended[i]=g_records[i].home;g_records[i].home=0;}
        refresh();
    }
}
GuestCallScope::GuestCallScope(Runtime *r,const R5900Context *ctx,uint32_t target)
    // A decompiled callee needs no scope: it reads the native copy, and its own guest calls open theirs (the roster
    // builder 2f8770, entered with the roster in a0, kept every record un-moved for half the New Game frames).
    // Nor does a recompiled one when it sees the records too (kWide): only the port's native replacements do then.
    :rt(r),active(g_any && !numbersOnly(target) && argumentsPoint(ctx) && !nativeLibrary(target,ctx) && !runsDecompiled(r,target)
        && (!kWide || (r->functions.override(target) && !isDecompiled(target)))){
    beginTimed(ctx,r,target,this);
    if(!active)return;
    if(!memoryLibrary(target) && !isDecompiled(target))++g_calls[target];
    static const bool trace=VP2S_ENV("VP2S_DECOMP_MOVED_TRACE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:moved] call %06x ra %06x a0 %08x a1 %08x a2 %08x a3 %08x\n",target,
        ctx->r[31].uw[0],ctx->r[4].uw[0],ctx->r[5].uw[0],ctx->r[6].uw[0],ctx->r[7].uw[0]);
    dropDeadScopes(rt,reinterpret_cast<uintptr_t>(this));
    if(g_depth++)return;
    g_scopeAt=reinterpret_cast<uintptr_t>(this);
    g_outer=target;g_outerRa=ctx->r[31].uw[0];for(int k=0;k<8;++k)g_outerRegs[k]=ctx->r[4+k].uw[0];
    recordsBack(rt);
    for(unsigned i=0;i<kMax;++i){g_suspended[i]=g_records[i].home;g_records[i].home=0;}
    refresh();
}
unsigned scopesOpen(){return g_depth;}
uint32_t scopeTarget(){return g_outer;}
GuestCallScope::~GuestCallScope(){
    endTimed(this);
    if(!active || !g_depth || --g_depth)return;   // (!g_depth: closed by hand, dropDeadScopes)
    g_scopeAt=0;
    for(unsigned i=0;i<kMax;++i)g_records[i].home=g_suspended[i];
    refresh();
    recordsOut(rt);
    if(g_passPending)pass(rt);   // a frame ended inside: its pass now
}

void materialize(Runtime *rt){recordsBack(rt);objectsInPlace(true);}
void reclaim(Runtime *rt){objectsInPlace(false);recordsOut(rt);}

void frame(Runtime *rt){
    if(g_on){++g_frames;if(g_depth){++g_framesIn[g_outer];++g_framesFrom[{g_outer,g_outerRa}];}}
    if(!g_on)return;
    // A frame that ended inside a guest call (a wait, or the cycle budget running out in guest code a decompiled
    // routine called with a record's address: the object dispatcher 221260 hands the render camera to every draw
    // method): the records are back in RAM until it returns. The frame's pass (takes, let-gos) then runs when the
    // outermost scope closes; skipping it took nothing new, nor anything let go again, all frame long.
    dropDeadScopes(rt,reinterpret_cast<uintptr_t>(__builtin_frame_address(0)));
    if(g_depth){g_passPending=true;return;}
    pass(rt);
}

void pass(Runtime *rt){
    g_passPending=false;
    for(unsigned i=0;i<kMax;++i){
        // A debug switch: only these records move (bit i = g_records[i], a hex number of any length).
        static const std::array<bool,kMax> mask=[]{std::array<bool,kMax> m;m.fill(true);
            if(const char *e=VP2S_ENV("VP2S_DECOMP_MOVE_MASK")){m.fill(false);std::string x(e);if(x.rfind("0x",0)==0)x=x.substr(2);
                for(unsigned bit=0;bit<4*x.size() && bit<kMax;++bit){const char c=x[x.size()-1-bit/4];
                    const unsigned v=c>='a'?c-'a'+10:c>='A'?c-'A'+10:c-'0';m[bit]=v>>(bit%4)&1;}}
            return m;}();
        if(!mask[i])continue;
        uint32_t block=(kFixed[i].home?kFixed[i].home:blockWithId(rt,kIds[i]))&0x1fffffff;
        // A debug switch: VP2S_DECOMP_FIXED_RANGE=<lo>-<hi> (hex) moves that part of the fixed record instead.
        static const std::pair<uint32_t,uint32_t> part=[]{std::pair<uint32_t,uint32_t> r{0,0};
            if(const char *v=VP2S_ENV("VP2S_DECOMP_FIXED_RANGE")){char *e=nullptr;r.first=uint32_t(std::strtoul(v,&e,16));
                if(e && *e=='-')r.second=uint32_t(std::strtoul(e+1,nullptr,16));}return r;}();
        if(kFixed[i].home && part.second>part.first){block=part.first;g_fixedSize=part.second-part.first;}
        Record &r=g_records[i];
        if(kBound[i].guardAt){   // an overlay's record: taken while its overlay is resident and set up
            gone(rt,i,true);
            if(!r.home && resident(rt,i,block))take(rt,i,block);
            continue;
        }
        if(block==r.home)continue;
        // The game let the block go, or made another (the late story events swap the save record's block): its last bytes
        // stay in the freed memory, as in the original, but for what was written there since.
        if(r.home){if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
            r.home=0;refresh();}
        if(block)take(rt,i,block);
    }
    takeObjects();
}

void overwritten(Runtime *rt,uint32_t address,uint32_t n){
    if(!g_any || !n)return;
    const uint32_t a=ramAddress(address);
    objectsBack(address,n,"overwritten");
    for(unsigned i=0;i<kMax;++i){
        Record &r=g_records[i];
        if(kBound[i].guardAt && r.home && a<r.home+r.size && a+n>r.home){
            // Wide: the rest of the chunk may be other objects' by now, their bytes in the native copy.
            if(kWide)if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
            r.home=0;++g_letGo;refresh();}
    }
}

std::function<void(uint8_t *)> beforeEndImage;
bool writeInPlace(Runtime *rt,const char *path){
    // Always with the move on: a dump taken inside a guest-call scope finds the records at home already (none moved
    // just then), and the file must still be there for the proof.
    if(!g_on)return false;
    materialize(rt);
    if(beforeEndImage)beforeEndImage(rt->memory.flat());          // (the run is over)
    bool ok=false;
    if(std::FILE *f=std::fopen(path,"wb")){
        ok=std::fwrite(rt->memory.flat(),1,0x2000000,f)==0x2000000;std::fclose(f);}
    reclaim(rt);
    return ok;
}

void install(Runtime &rt,bool on){
    g_on=on && !VP2S_ENV("VP2S_DECOMP_NO_MOVE");
    Runtime *runtime=&rt;
    installObjects(rt,g_on);
    // The world part: each record's home, size and bytes (home 0: not moved). A state saved with the move loads into
    // a run without it (VP2S_DECOMP=off, VP2S_DECOMP_NO_MOVE) by putting the bytes back at their home.
    world::add({"moved-records",
        [runtime](bozo::state::Archive &a){
            // The record count first: a state from a build that moves fewer records loads (the rest stay in RAM).
            uint32_t count=kMax;bozo::state::io(a,count);
            if(count>kMax){std::fprintf(stderr,"[vp2s:decomp] moved-records: %u records in the state, %u here\n",count,kMax);std::abort();}
            if(a.loading())for(Record &r:g_records)r.home=0;
            for(unsigned i=0;i<count;++i){
                Record &r=g_records[i];
                uint32_t home=r.home,size=r.size;
                bozo::state::io(a,home);bozo::state::io(a,size);
                if(a.loading()){
                    std::vector<uint8_t> bytes(size);
                    if(size)a.raw(bytes.data(),size);
                    r.home=0;refresh();
                    if(!home)continue;
                    if(g_on){g_storage[i]=std::move(bytes);r.bytes=g_storage[i].data();r.size=size;r.home=home;}
                    else if(uint8_t *guest=host(runtime,home,size))std::memcpy(guest,bytes.data(),size);
                }else if(size)a.raw(r.bytes,size);
            }
            refresh();},
        // A state from before the move: the records are in guest RAM, taken now (or at the first frame).
        [](Runtime *rt){for(Record &r:g_records)r.home=0;refresh();frame(rt);},true});
    std::atexit(summary);
}

}  // namespace vp2s::decomp::moved
