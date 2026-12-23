// The game's heap objects out of guest RAM, all of them, by class (docs/DECOMP_PLAN.md step 10).
//
// The records of moved.cpp are found one by one, each through the pointer that holds it. The rest of the heap is a few
// thousand objects of about a hundred classes (render nodes, matrices, scene objects), so these are found where they are
// made: the game's allocator (main 118520 / 118320) returns a block, and at the end of that frame, once constructed, the
// block whose first word is a class (a pointer into main's class tables) is taken: its bytes go to a native image at the
// same offset (g_objectBytes), one flag per 16 bytes says so (g_objectAt), and the guest bytes are poisoned.
//
// It goes back to RAM when the game frees it (main 118230: freed memory keeps its last bytes, as in the original), and
// whenever something reads RAM that does not know of it: a library given its address, a disc read or copy over it, an
// access that covers it in part. Going back is always right; it only means that object is in RAM again. What stays in RAM
// besides: blocks that are no object (buffers, textures, packed files), objects over kLargest, and kStay.
//
// A block's header, 0x20 bytes before it: +0 its size with the header, +5 in use, +6 0x4058, +8 / +c the next and the
// previous block, +10 the heap, +14 / +18 the free list, +1c 0x4d655279 ("yReM").
#include "decomp/objects.h"

#include "decomp/moved.h"
#include "native_env.h"
#include "native_world.h"

#include "bozo/runtime.h"
#include "bozo/state.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace vp2s::decomp::moved {

namespace {

constexpr uint32_t kRam=0x2000000u,kMagic=0x4d655279u;
constexpr uint32_t kLargest=0x40000u;                       // a bigger "object" is a pool with other blocks in it
constexpr uint32_t kClassesFrom=0x140000u,kClassesTo=0x1d0000u;   // main's class tables
// Classes that stay: the battle's file loader, whose fields are the asset reads' descriptors (moved.cpp, record 73).
// And 15bee0, the root of the class tree: a constructor writes it before the object's own class, a destructor last, so a
// block that says it is a destroyed object's memory (a file unpacked there was taken for one: states s177990 and e494).
constexpr uint32_t kStay[]={0x16e1f0u,0x15bee0u};

Runtime *g_runtime=nullptr;
bool g_objectsOn=false;
std::unique_ptr<uint8_t[]> g_image;
// A block the allocator returned and its first word then. That is the last owner's, class and all, until someone writes
// there: a file buffer still being unpacked at the frame's end looked like the object that lay there before (warp to map
// 13). A block whose first word is as it was is not taken: at worst a new object of the last one's class stays in RAM.
struct Pending{uint32_t at;bool compare;uint32_t before;};
std::vector<Pending> g_pending;
uint32_t g_out=0;                                           // 16-byte units held
uint64_t g_taken=0;
std::map<std::pair<std::string,uint32_t>,uint64_t> g_back;  // (why, class) of the objects put back
std::map<uint32_t,uint64_t> g_strayWrites;                  // class: RAM at the home written while the object was out

uint8_t *ram(){return g_runtime->memory.flat();}
uint32_t ramWord(uint32_t a){uint32_t v;std::memcpy(&v,ram()+a,4);return v;}
uint32_t objectWord(uint32_t a){uint32_t v;std::memcpy(&v,g_objectBytes+a,4);return v;}

void pageFlags(uint32_t a,uint32_t n){
    for(uint32_t page=a>>12;page<=(a+n-1)>>12;++page)g_pages[page].objects=std::memchr(g_objectAt+(page<<8),1,256)!=nullptr;
}
void hold(uint32_t a,uint32_t n){
    homeGuardOpen(a,n);std::memset(ram()+a,kPoison,n);std::memset(g_objectAt+(a>>4),1,n>>4);g_out+=n>>4;pageFlags(a,n);refreshAny();homeGuardClose(a,n);
}
// The object that holds the unit at `a`: blocks have headers between them, so an object is one run of flags.
std::pair<uint32_t,uint32_t> objectOf(uint32_t a){
    uint32_t lo=a>>4,hi=lo;
    while(lo && g_objectAt[lo-1])--lo;
    while(hi<kRam>>4 && g_objectAt[hi])++hi;
    return {lo<<4,(hi-lo)<<4};
}
bool logged(){static const bool on=VP2S_ENV("VP2S_DECOMP_OBJECTS_LOG")!=nullptr;return on;}   // each take and return
// Something wrote guest RAM at an object's home while the object was out (it does not see the native copy).
void strayCheck(uint32_t a,uint32_t n){
    for(uint32_t k=0;k<n;++k)if(ram()[a+k]!=kPoison){++g_strayWrites[objectWord(a)];
        if(logged())std::fprintf(stderr,"[vp2s:objects] stray write at %x+%x (class %x, size %x)\n",a,k,objectWord(a),n);
        break;}
}
void back(uint32_t a,uint32_t n,const char *why){
    ++g_back[{why,objectWord(a)}];homeGuardOpen(a,n);strayCheck(a,n);
    if(logged())std::fprintf(stderr,"[vp2s:objects] back %x size %x class %x: %s\n",a,n,objectWord(a),why);
    std::memcpy(ram()+a,g_objectBytes+a,n);std::memset(g_objectAt+(a>>4),0,n>>4);g_out-=n>>4;pageFlags(a,n);refreshAny();homeGuardClose(a,n);
}
// The units of [a, a + n), within RAM.
bool units(uint32_t a,uint32_t n,uint32_t &from,uint32_t &count){
    if(!n || a>=kRam)return false;
    from=a>>4;count=uint32_t((std::min<uint64_t>(uint64_t(a)+n,kRam)+15)>>4)-from;return true;
}
bool classWanted(uint32_t cls){
    // Debug switches: VP2S_DECOMP_OBJECTS=<class,...> moves these only, VP2S_DECOMP_SKIP_OBJECTS all but these (hex).
    static const auto list=[](const char *v){std::set<uint32_t> s;for(char *e=nullptr;v && *v;v=*e?e+1:e){s.insert(uint32_t(std::strtoul(v,&e,16)));if(e==v)break;}return s;};
    static const auto only=list(VP2S_ENV("VP2S_DECOMP_OBJECTS")),skip=list(VP2S_ENV("VP2S_DECOMP_SKIP_OBJECTS"));
    if(cls<kClassesFrom || cls>=kClassesTo || (cls&7))return false;
    // A class table: two zero words, then the destructor (tools/vp2_class_map.py). A number in that range is none (a
    // buffer that starts with 0x150000).
    if(ramWord(cls) || ramWord(cls+4) || ramWord(cls+8)<0x100000u || ramWord(cls+8)>=0x600000u)return false;
    if(std::find(std::begin(kStay),std::end(kStay),cls)!=std::end(kStay))return false;
    return (only.empty() || only.count(cls)) && !skip.count(cls);
}
// Every other block too (VP2S_DECOMP_NO_BLOCKS=1: objects only): buffers, tables, packed files. Not a pool, which
// holds blocks of its own that the allocator, guest code, walks.
bool blocksToo(){static const bool on=VP2S_ENV("VP2S_DECOMP_NO_BLOCKS")==nullptr;return on;}
bool pool(uint32_t a,uint32_t size){
    for(uint32_t k=0xc;k<size;k+=16)if(ramWord(a+k)==kMagic)return true;
    return false;
}
// Every block in use, after a state is loaded: walked through the game's own block lists. A heap is its own list's head:
// +0 4, +8 / +c its first and last block, +20 itself; the heaps are found as the owners (+10) of the blocks. Headers alone
// do not do: freed memory keeps them, in-use flag and all, and an object taken there wrote its old bytes over whatever
// the game had put in that memory since (map 13).
void pendingFromHeaps(){
    g_pending.clear();std::set<uint32_t> heaps;
    for(uint32_t a=0x100000;a<kRam-0x40;a+=16)if(ramWord(a+0x1c)==kMagic){
        const uint32_t heap=ramWord(a+0x10);
        if(!(heap&15) && heap>=0x100000 && heap<kRam-0x40 && ramWord(heap+0x20)==heap && ramWord(heap)==4)heaps.insert(heap);}
    for(const uint32_t heap:heaps){
        std::vector<uint32_t> blocks;uint32_t last=heap,b=ramWord(heap+8);bool whole=true;
        while(b!=heap){
            if((b&15) || b<0x100000 || b>=kRam-0x40 || ramWord(b+0xc)!=last || blocks.size()>kRam>>5){whole=false;break;}
            blocks.push_back(b);last=b;b=ramWord(b+8);}
        if(!whole)continue;   // an old heap whose memory holds other things now
        for(const uint32_t at:blocks)if(ram()[at+5]==1 && ramWord(at+0x1c)==kMagic && !g_objectAt[at>>4])g_pending.push_back({at+0x20,false,0});
    }
}

}  // namespace

void refreshAny(){g_any=g_activeCount!=0 || g_out!=0;}

bool objectsHoldAny(uint32_t a,uint32_t n){
    uint32_t from,count;return g_out && units(a,n,from,count) && std::memchr(g_objectAt+from,1,count);
}
bool objectsHoldAll(uint32_t a,uint32_t n){
    uint32_t from,count;return g_out && units(a,n,from,count) && !std::memchr(g_objectAt+from,0,count);
}
uint8_t *objectRange(uint32_t a,uint32_t n){
    if(!objectsHoldAny(a,n))return nullptr;
    if(objectsHoldAll(a,n))return g_objectBytes+a;
    objectsBack(a,n,"partly covered");return nullptr;
}
void objectsBack(uint32_t address,uint32_t n,const char *why){
    const uint32_t lo=ramAddress(address);
    if(logged() && n>0x40)std::fprintf(stderr,"[vp2s:objects] range %x+%x %s\n",lo,n,why);
    if(!g_pending.empty() && lo<kRam)std::erase_if(g_pending,[&](const Pending &b){return b.at-lo<n;});   // not taken this frame
    uint32_t from,count;if(!g_out || !units(lo,n,from,count))return;
    const uint8_t *end=g_objectAt+from+count;
    for(const uint8_t *p=g_objectAt+from;p<end && (p=static_cast<const uint8_t *>(std::memchr(p,1,size_t(end-p))));){
        const auto [home,size]=objectOf(uint32_t(p-g_objectAt)<<4);back(home,size,why);}
}
void kernelArguments(const R5900Context *ctx){
    for(int r=4;g_out && r<6;++r){const uint32_t a=ramAddress(ctx->r[r].uw[0]);
        if(a<kRam && g_objectAt[a>>4])objectsBack(a,1,"given to the kernel");}
}
void libraryArguments(const R5900Context *ctx,uint32_t target){
    if(!g_out || target==0x132c88u || target==0x132e40u)return;   // memcpy / memset: nativeLibrary
    for(int r=4;r<10;++r){const uint32_t a=ramAddress(ctx->r[r].uw[0]);
        if(a<kRam && g_objectAt[a>>4])objectsBack(a,1,"given to a library");}
}

void allocated(uint32_t block){
    if(!g_objectsOn || !block)return;
    const uint32_t a=ramAddress(block);if(a<0x100020 || a>=kRam)return;
    if(logged())std::fprintf(stderr,"[vp2s:objects] allocated %x size %x\n",a,ramWord(a-0x20));
    // A block over an object that was never freed one by one (its whole pool was, or a state's dead block).
    if(g_objectAt[(a-0x20)>>4])objectsBack(a-0x20,0x20,"allocated over");
    const uint32_t size=ramWord(a-0x20);if(size>0x20 && size<=kRam-a)objectsBack(a,size-0x20,"allocated over");
    g_pending.push_back({a,true,ramWord(a)});
}
void takeObjects(){
    if(!g_objectsOn || g_pending.empty())return;
    for(const Pending &p:g_pending){
        const uint32_t a=p.at;
        if(g_objectAt[a>>4] || g_objectAt[(a-0x20)>>4] || ramWord(a-4)!=kMagic || ram()[a-0x20+5]!=1)continue;   // freed since
        const uint32_t size=ramWord(a-0x20)-0x20;
        if((a&15) || !size || (size&15) || size>kRam-a)continue;
        const uint32_t cls=ramWord(a);
        const bool object=size<=kLargest && classWanted(cls) && !(p.compare && cls==p.before);
        if((!object && (!blocksToo() || std::find(std::begin(kStay),std::end(kStay),cls)!=std::end(kStay) || pool(a,size))) || recordTouches(a,size) || objectsHoldAny(a,size))continue;
        std::memcpy(g_objectBytes+a,ram()+a,size);hold(a,size);++g_taken;
        if(logged())std::fprintf(stderr,"[vp2s:objects] take %x size %x class %x\n",a,size,objectWord(a));
    }
    g_pending.clear();
}
void objectsInPlace(bool in){
    if(in)homeGuardOpen(0,kRam);
    for(uint32_t at=0;g_out && at<kRam>>4;){
        const auto *p=static_cast<const uint8_t *>(std::memchr(g_objectAt+at,1,(kRam>>4)-at));if(!p)break;
        const auto [home,size]=objectOf(uint32_t(p-g_objectAt)<<4);
        if(in)strayCheck(home,size);
        if(in)std::memcpy(ram()+home,g_objectBytes+home,size);else std::memset(ram()+home,kPoison,size);
        at=(home+size)>>4;
    }
    if(!in)homeGuardClose(0,kRam);
}
void objectsSummary(){
    if(!g_objectsOn)return;
    uint32_t n=0;std::map<uint32_t,uint32_t> classes;
    for(uint32_t at=0;at<kRam>>4;){
        const auto *p=static_cast<const uint8_t *>(std::memchr(g_objectAt+at,1,(kRam>>4)-at));if(!p)break;
        const auto [home,size]=objectOf(uint32_t(p-g_objectAt)<<4);++n;++classes[objectWord(home)];at=(home+size)>>4;}
    std::fprintf(stderr,"[vp2s:objects] %u heap objects of %zu classes native at exit (%u bytes), %llu taken in all\n",n,classes.size(),
        g_out<<4,(unsigned long long)g_taken);
    std::map<std::string,uint64_t> why;for(const auto &[key,k]:g_back)why[key.first]+=k;
    for(const auto &[w,k]:why){std::fprintf(stderr,"[vp2s:objects]   back in RAM, %s: %llu",w.c_str(),(unsigned long long)k);
        if(w!="freed" && w!="allocated over")for(const auto &[key,c]:g_back)if(key.first==w)std::fprintf(stderr," %x*%llu",key.second,(unsigned long long)c);
        std::fprintf(stderr,"\n");}
    for(const auto &[cls,k]:g_strayWrites)
        std::fprintf(stderr,"[vp2s:objects]   class %x: RAM at its home written while it was out, %llu times\n",cls,(unsigned long long)k);
}

void installObjects(Runtime &rt,bool on){
    g_runtime=&rt;g_objectsOn=on && !VP2S_ENV("VP2S_DECOMP_NO_OBJECTS");
    if(g_objectsOn){g_image=std::make_unique<uint8_t[]>(kRam);g_objectBytes=g_image.get();homeGuardInstall(ram());}
    const auto clear=[]{homeGuardOpen(0,kRam);std::memset(g_objectAt,0,sizeof g_objectAt);for(auto &p:g_pages)p.objects=0;g_out=0;g_pending.clear();refreshAny();};
    world::add({"heap-objects",
        [clear](bozo::state::Archive &a){
            std::vector<std::pair<uint32_t,uint32_t>> all;
            if(!a.loading())for(uint32_t at=0;g_out && at<kRam>>4;){
                const auto *p=static_cast<const uint8_t *>(std::memchr(g_objectAt+at,1,(kRam>>4)-at));if(!p)break;
                all.push_back(objectOf(uint32_t(p-g_objectAt)<<4));at=(all.back().first+all.back().second)>>4;}
            else clear();
            // The top bit: the blocks moved are listed as they are, with those the next frame's end looks at, so that whoever
            // loads it (an online player) holds the same ones, and the same RAM. Without it (an older state, a run without
            // the move) the blocks in use are looked for.
            constexpr uint32_t kExact=0x80000000u;
            uint32_t count=uint32_t(all.size())|(g_objectsOn?kExact:0);bozo::state::io(a,count);
            const bool exact=count&kExact;count&=~kExact;
            for(uint32_t i=0;i<count;++i){
                uint32_t home=0,size=0;if(!a.loading()){home=all[i].first;size=all[i].second;}
                bozo::state::io(a,home);bozo::state::io(a,size);
                if(!a.loading()){a.raw(g_objectBytes+home,size);continue;}
                if((home&15) || (size&15) || !size || home>=kRam || size>kRam-home){std::fprintf(stderr,"[vp2s:objects] a bad object in the state\n");std::abort();}
                if(g_objectsOn){a.raw(g_objectBytes+home,size);hold(home,size);}
                else a.raw(ram()+home,size);   // a run without the move: at its home
            }
            if(exact){
                uint32_t n=uint32_t(g_pending.size());bozo::state::io(a,n);
                if(a.loading() && n>kRam>>5){std::fprintf(stderr,"[vp2s:objects] a bad block list in the state\n");std::abort();}
                if(a.loading())g_pending.assign(n,{});
                for(Pending &b:g_pending){uint32_t compare=b.compare;bozo::state::io(a,b.at);bozo::state::io(a,compare);bozo::state::io(a,b.before);b.compare=compare!=0;}
                if(!g_objectsOn)g_pending.clear();
            }
            if(a.loading() && g_objectsOn && !exact)pendingFromHeaps();},
        [clear](Runtime *){clear();if(g_objectsOn)pendingFromHeaps();},true});
}

}  // namespace vp2s::decomp::moved
