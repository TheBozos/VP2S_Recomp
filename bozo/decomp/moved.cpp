// Records moved out of guest RAM (moved.h).
#include "decomp/moved.h"

#include "decomp/game_data.h"
#include "decomp/routine.h"
#include "native_env.h"
#include "native_world.h"

#include "bozo/runtime.h"
#include "bozo/state.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

namespace vp2s::decomp::moved {

namespace {

// Each record's block id in the game-data table (blockWithId) and its native storage.
constexpr uint32_t kIds[kMax]={kStoryBlock,4,5};
std::vector<uint8_t> g_storage[kMax];
bool g_on=false;
// Guest calls made with an argument pointing into a moved record, by callee (other than the memory libraries): the
// readers still to decompile. Printed at exit.
std::map<uint32_t,uint64_t> g_calls;
// The game's memory libraries (main): they run natively over guest RAM, with the record put back for the call.
bool memoryLibrary(uint32_t target){return target==0x132c88 /* memcpy */ || target==0x132e40 /* memset */;}

uint8_t *host(Runtime *rt,uint32_t at,uint32_t n){return rt?rt->memory.hostPointer(at,n):nullptr;}
void refresh(){g_any=false;for(const Record &r:g_records)g_any|=r.home!=0;}

// The chunk's size from the allocator's header (0x20 bytes before the block; it counts the header, and the next
// chunk's header is the last 0x20 bytes).
uint32_t blockSize(Runtime *rt,uint32_t block){
    uint32_t size=0;if(!loadWord(rt,block-0x20,size) || size<=0x20 || size>0x100000)return 0;
    return size-0x20;
}
// The record taken from guest RAM: copied, then the guest bytes poisoned.
void take(Runtime *rt,unsigned i,uint32_t block){
    Record &r=g_records[i];r.home=0;refresh();
    const uint32_t size=blockSize(rt,block);uint8_t *guest=host(rt,block,size);
    if(!size || !guest){std::fprintf(stderr,"[vp2s:decomp] %s: block at 0x%06x has no size\n",r.name,block);std::abort();}
    g_storage[i].assign(guest,guest+size);
    r.bytes=g_storage[i].data();r.size=size;r.home=block&0x1fffffff;
    std::memset(guest,kPoison,size);
    refresh();
}
void putBack(Runtime *rt,unsigned i){
    Record &r=g_records[i];if(!r.home)return;
    if(uint8_t *guest=host(rt,r.home,r.size))std::memcpy(guest,r.bytes,r.size);
}
void takeBack(Runtime *rt,unsigned i){
    Record &r=g_records[i];if(!r.home)return;
    if(uint8_t *guest=host(rt,r.home,r.size)){std::memcpy(r.bytes,guest,r.size);std::memset(guest,kPoison,r.size);}
}

void summary(){
    if(g_calls.empty())return;
    for(const auto &[target,n]:g_calls)
        std::fprintf(stderr,"[vp2s:decomp] guest call to 0x%06x with a moved record's address: %llu times\n",target,(unsigned long long)n);
}

}  // namespace

bool argumentsPoint(const R5900Context *ctx){
    for(int r:{4,5,6,7,8,9,10,11}){
        const uint32_t a=ctx->r[r].uw[0]&0x1fffffff;
        for(const Record &rec:g_records)if(rec.home && a-rec.home<rec.size)return true;
    }
    return false;
}

// While a scope is open the records are back in guest RAM and not moved: every access, decompiled code's included,
// reaches the one copy there (a decompiled callee writing the native bytes while guest code had the guest copy lost
// its writes). Scopes nest (a decompiled callee calls on with the pointer): the outermost one puts the records back
// and takes them again.
namespace {
int g_depth=0;
uint32_t g_suspended[kMax];
}
GuestCallScope::GuestCallScope(Runtime *r,const R5900Context *ctx,uint32_t target):rt(r),active(g_any && argumentsPoint(ctx)){
    if(!active)return;
    if(!memoryLibrary(target) && !isDecompiled(target))++g_calls[target];
    static const bool trace=VP2S_ENV("VP2S_DECOMP_MOVED_TRACE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:moved] call %06x ra %06x a0 %08x a1 %08x a2 %08x a3 %08x\n",target,
        ctx->r[31].uw[0],ctx->r[4].uw[0],ctx->r[5].uw[0],ctx->r[6].uw[0],ctx->r[7].uw[0]);
    if(g_depth++)return;
    materialize(rt);
    for(unsigned i=0;i<kMax;++i){g_suspended[i]=g_records[i].home;g_records[i].home=0;}
    refresh();
}
GuestCallScope::~GuestCallScope(){
    if(!active || --g_depth)return;
    for(unsigned i=0;i<kMax;++i)g_records[i].home=g_suspended[i];
    refresh();
    reclaim(rt);
}

void materialize(Runtime *rt){for(unsigned i=0;i<kMax;++i)putBack(rt,i);}
void reclaim(Runtime *rt){for(unsigned i=0;i<kMax;++i)takeBack(rt,i);}

void frame(Runtime *rt){
    if(!g_on || g_depth)return;   // a frame ended inside a guest call (a wait): the records are back in RAM until it returns
    for(unsigned i=0;i<kMax;++i){
        const uint32_t block=blockWithId(rt,kIds[i])&0x1fffffff;
        Record &r=g_records[i];
        if(!block){if(r.home){r.home=0;refresh();}continue;}   // the game let it go
        if(block!=r.home)take(rt,i,block);                    // a new record (boot, or the game made another)
    }
}

bool writeInPlace(Runtime *rt,const char *path){
    if(!g_any)return false;
    materialize(rt);
    bool ok=false;
    if(std::FILE *f=std::fopen(path,"wb")){
        ok=std::fwrite(rt->memory.flat(),1,0x2000000,f)==0x2000000;std::fclose(f);}
    reclaim(rt);
    return ok;
}

void install(Runtime &rt,bool on){
    g_on=on && !VP2S_ENV("VP2S_DECOMP_NO_MOVE");
    Runtime *runtime=&rt;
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
        [](Runtime *rt){for(Record &r:g_records)r.home=0;refresh();frame(rt);}});
    std::atexit(summary);
}

}  // namespace vp2s::decomp::moved
