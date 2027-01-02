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
// besides: blocks that are no object (buffers, textures, packed files), and objects over kLargest.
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

void objectsBack(uint32_t address,uint32_t n,const char *why);
void codeLoaded();

namespace {

constexpr uint32_t kRam=0x2000000u,kMagic=0x4d655279u;
constexpr uint32_t kLargest=0x40000u;                       // a bigger "object" is a pool with other blocks in it
constexpr uint32_t kClassesFrom=0x140000u,kClassesTo=0x1d0000u;   // main's class tables

Runtime *g_runtime=nullptr;
bool g_objectsOn=false;
std::unique_ptr<uint8_t[]> g_image;
// A block the allocator returned and its first word then. That is the last owner's, class and all, until someone writes
// there: a file buffer still being unpacked at the frame's end looked like the object that lay there before (warp to map
// 13). A block whose first word is as it was is not taken: at worst a new object of the last one's class stays in RAM.
struct Pending{uint32_t at;bool compare;uint32_t before;uint32_t gap=1;};   // gap: frames until a pool is looked at again
std::vector<Pending> g_pending;
uint32_t g_out=0;                                           // 16-byte units held
uint64_t g_taken=0;
// The library call at work fills the blocks it is given and is done with them when it returns (a disc read, a copy): what
// went back to RAM for it is taken again at the frame's end.
bool g_again=false;
// Blocks that looked like pools, to be looked at again: a pool freed whole keeps its lists until its memory is written.
struct Later{uint32_t at,frames,gap;};
std::vector<Later> g_later;
std::map<std::pair<std::string,uint32_t>,uint64_t> g_back;  // (why, class) of the objects put back
std::map<uint32_t,uint64_t> g_strayWrites;                  // class: RAM at the home written while the object was out

// The program's fixed data (its tables and globals) is held in the same image, flagged kFixed: no allocator gives it back,
// and what a library or the kernel is given stays in RAM from then on (g_stay), so only pieces of it ever go back.
constexpr uint8_t kFixed=2;
// Where the game loads its modules, one at a time in each place (the program's own list, main fd250). A module starts with
// a header: +4 its number, +8 where it lies, +c how long header and code are, +10 its data, +14 what it only clears.
constexpr uint32_t kPlaces[]={0x1e7e00,0x35ec80,0x36d900,0x48ef00,0x495500,0x4aeb80,0x514080,0x523200,0x526e00,0x52aa00,0x52e600,
    0x532200,0x53a380,0x53d800,0x540c80,0x542a80,0x544400,0x545d80,0x547700};
constexpr uint32_t kPlaceCount=sizeof kPlaces/sizeof *kPlaces;
struct Part{uint32_t id=0,from=0,to=0;} g_part[kPlaceCount+1];   // the module that lies there, once taken; last: the main program
// The main program: its code, then its class tables, texts and variables, up to the first module.
constexpr uint32_t kMainFrom=0x100000u,kMainCodeTo=0x146000u,kMainTo=0x1e7e00u;
// A module's first bytes stay: by them the engine tells which module lies at a place (FunctionTable::addModule).
constexpr uint32_t kHeadBytes=0x40;
bool head(uint32_t a){for(const uint32_t home:kPlaces)if(a-home<kHeadBytes)return true;return false;}
std::vector<bool> g_stay(0x200000);
uint32_t g_fixedOut=0;

uint8_t *ram(){return g_runtime->memory.flat();}
uint32_t ramWord(uint32_t a){uint32_t v;std::memcpy(&v,ram()+a,4);return v;}
uint32_t objectWord(uint32_t a){uint32_t v;std::memcpy(&v,g_objectBytes+a,4);return v;}
uint32_t wordNow(uint32_t a){return g_objectAt[a>>4]?objectWord(a):ramWord(a);}   // where it lives now

// The first held unit among n flags.
const uint8_t *firstHeld(const uint8_t *p,size_t n){
    const auto *object=static_cast<const uint8_t *>(std::memchr(p,1,n));
    const auto *fixed=static_cast<const uint8_t *>(std::memchr(p,kFixed,object?size_t(object-p):n));
    return fixed?fixed:object;
}
void pageFlags(uint32_t a,uint32_t n){
    for(uint32_t page=a>>12;page<=(a+n-1)>>12;++page){
        PageSlot &slot=g_pages[page];const uint8_t *flags=g_objectAt+(page<<8);uint8_t any=0;
        for(unsigned i=0;i<32;++i){uint8_t bits=0;for(unsigned j=0;j<8;++j)bits|=uint8_t((flags[8*i+j]!=0)<<j);slot.held[i]=bits;any|=bits;}
        slot.objects=any!=0;}
}
void hold(uint32_t a,uint32_t n,uint8_t how=1){
    homeGuardOpen(a,n);std::memset(ram()+a,kPoison,n);std::memset(g_objectAt+(a>>4),how,n>>4);g_out+=n>>4;pageFlags(a,n);refreshAny();homeGuardClose(a,n);
}
// The object that holds the unit at `a`: blocks have headers between them, so an object is one run of flags.
std::pair<uint32_t,uint32_t> objectOf(uint32_t a){
    uint32_t lo=a>>4,hi=lo;
    while(lo && g_objectAt[lo-1]==1)--lo;
    while(hi<kRam>>4 && g_objectAt[hi]==1)++hi;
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
    if(g_again || !std::strcmp(why,"copy"))g_pending.push_back({a,false,0});
}
// The runs of fixed data out of RAM.
template<class F> void fixedRuns(F &&each){
    if(!g_fixedOut)return;
    for(uint32_t at=0;at<kRam>>4;){
        const auto *p=static_cast<const uint8_t *>(std::memchr(g_objectAt+at,kFixed,(kRam>>4)-at));if(!p)break;
        const uint32_t from=uint32_t(p-g_objectAt);at=from;
        while(at<kRam>>4 && g_objectAt[at]==kFixed)++at;
        each(from<<4,(at-from)<<4);
    }
}
void fixedBack(uint32_t a,uint32_t n,const char *why,bool stays){
    ++g_back[{why,a&~0xfffu}];homeGuardOpen(a,n);
    if(logged())std::fprintf(stderr,"[vp2s:objects] fixed data back %x+%x: %s\n",a,n,why);
    for(uint32_t k=0;k<n;++k)if(ram()[a+k]!=kPoison){++g_strayWrites[a&~0xfffu];break;}
    std::memcpy(ram()+a,g_objectBytes+a,n);std::memset(g_objectAt+(a>>4),0,n>>4);g_out-=n>>4;g_fixedOut-=n>>4;
    if(stays)for(uint32_t u=a>>4;u<(a+n)>>4;++u)g_stay[u]=true;
    pageFlags(a,n);refreshAny();homeGuardClose(a,n);
}
// The header of the module at one of the places; false when none lies there whole.
bool moduleAt(uint32_t home,Part &part,uint32_t &codeTo){
    uint32_t h[6];std::memcpy(h,ram()+home,sizeof h);
    const uint32_t id=h[1],code=h[3],data=h[4],cleared=h[5];
    if(h[2]!=home || !id || id>0x400 || code<0x80 || code>0x200000 || data>0x100000 || cleared>0x100000)return false;
    codeTo=home+code;part={id,home+kHeadBytes,(home+code+data+cleared)&~15u};return true;
}
// Whether the game's code lies at `a`, which nobody reads by address: a handler or a thread's start given to the kernel.
bool isCode(uint32_t a){
    if(a>=kMainFrom && a<kMainCodeTo)return true;
    for(const uint32_t home:kPlaces){Part p;uint32_t to;if(a>=home && moduleAt(home,p,to) && a<to)return true;}
    return false;
}
// A pointer into fixed data given away: how long the thing is, nobody says, so what lies around it goes back too.
void givenAway(uint32_t a,const char *why){
    if(isCode(a))return;
    if(g_objectAt[a>>4]==kFixed){const uint32_t from=(a&~0xffu)-0x100;objectsBack(from,0x1100,why);}
    else objectsBack(a,1,why);
}
// Another module's bytes come in over [a, a + n), a disc sector or more: what lies there is looked at afresh.
bool loadedOver(uint32_t a,uint32_t n,const char *why){
    if(n<0x800 || std::strcmp(why,"overwritten"))return false;
    for(uint32_t i=0;i<kPlaceCount;++i){
        Part &p=g_part[i];
        if(p.to && ((a<p.to && a+n>p.from) || (a<kPlaces[i]+0x80 && a+n>kPlaces[i])))p={};}
    if(a<kRam)for(uint32_t u=a>>4;u<std::min<uint64_t>((uint64_t(a)+n+15)>>4,kRam>>4);++u)g_stay[u]=false;
    return true;
}
void takeRange(uint32_t a,uint32_t end){
    while(a<end){
        uint32_t n=0;
        while(a+n<end && !g_stay[(a+n)>>4] && !g_objectAt[(a+n)>>4] && !head(a+n) && !recordTouches(a+n,16))n+=16;
        if(!n){a+=16;continue;}
        std::memcpy(g_objectBytes+a,ram()+a,n);hold(a,n,kFixed);g_fixedOut+=n>>4;a+=n;
    }
}
void takeFixed(){
    static const bool on=VP2S_ENV("VP2S_DECOMP_NO_FIXED")==nullptr;
    if(!on)return;
    codeLoaded();
    // Debug: VP2S_DECOMP_FIXED_PART=<lo>-<hi> (hex) moves that part alone.
    static const std::pair<uint32_t,uint32_t> part=[]{std::pair<uint32_t,uint32_t> r{0,kRam};
        if(const char *v=VP2S_ENV("VP2S_DECOMP_FIXED_PART")){char *e=nullptr;r.first=uint32_t(std::strtoul(v,&e,16));
            if(e && *e=='-')r.second=uint32_t(std::strtoul(e+1,nullptr,16));}return r;}();
    if(Part &p=g_part[kPlaceCount];!p.to){
        p={1,kMainFrom,kMainTo};
        takeRange(std::max(kMainFrom,part.first&~15u),std::min(kMainTo,part.second));
    }
    for(uint32_t i=0;i<kPlaceCount;++i){
        Part p;uint32_t codeTo;
        if(g_part[i].to || recordTouches(kPlaces[i],0x20) || !moduleAt(kPlaces[i],p,codeTo))continue;
        if(logged())std::fprintf(stderr,"[vp2s:objects] module %u at %x: code to %x, data to %x\n",p.id,kPlaces[i],codeTo,p.to);
        g_part[i]=p;
        takeRange(std::max(p.from,part.first&~15u),std::min(p.to,part.second));
    }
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
    if(wordNow(cls) || wordNow(cls+4) || wordNow(cls+8)<0x100000u || wordNow(cls+8)>=0x600000u)return false;
    return (only.empty() || only.count(cls)) && !skip.count(cls);
}
// Every other block too (VP2S_DECOMP_NO_BLOCKS=1: objects only): buffers, tables, packed files. Not a pool, which
// holds blocks of its own that the allocator, guest code, walks.
bool blocksToo(){static const bool on=VP2S_ENV("VP2S_DECOMP_NO_BLOCKS")==nullptr;return on;}
bool pool(uint32_t a,uint32_t size){
    // A header alone says little: a buffer keeps those of the blocks that lay there before. A living heap's own list says
    // whether its first or last block lies in here (the list's head may lie elsewhere, in an object).
    const auto word=[](uint32_t at){uint32_t v=0;std::memcpy(&v,(g_objectAt[at>>4]?g_objectBytes:ram())+at,4);return v;};
    const auto inside=[&](uint32_t b){return b-a<size;};
    uint32_t last=0;
    for(uint32_t k=0xc;k<size;k+=16)if(ramWord(a+k)==kMagic){
        const uint32_t heap=ramWord(a+k-0xc);if(heap==last)continue;last=heap;
        if((heap&15) || heap<0x100000 || heap>=kRam-0x40 || word(heap+0x20)!=heap || word(heap)!=4)continue;
        if(!inside(heap) && !inside(word(heap+8)) && !inside(word(heap+0xc)))continue;
        uint32_t at=word(heap+8),before=heap;bool whole=true;
        for(uint32_t n=0;at!=heap;++n){
            if((at&15) || at<0x100000 || at>=kRam-0x40 || word(at+0xc)!=before || n>kRam>>5){whole=false;break;}
            before=at;at=word(at+8);}
        if(whole)return true;}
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

// Another module at a place (its bytes were written into the native image where the last one's lay): what it covers beyond
// that is taken at the frame's end.
void codeLoaded(){
    for(uint32_t i=0;i<kPlaceCount;++i){
        Part p;uint32_t codeTo;
        if(g_part[i].to && moduleAt(kPlaces[i],p,codeTo) && (p.id!=g_part[i].id || p.to!=g_part[i].to))g_part[i]={};}
}

void refreshAny(){g_any=g_activeCount!=0 || g_out!=0;}

bool objectsHoldAny(uint32_t a,uint32_t n){
    uint32_t from,count;if(!g_out || !units(a,n,from,count))return false;
    if(count<=16){uint8_t any=0;for(uint32_t i=0;i<count;++i)any|=g_objectAt[from+i];return any!=0;}   // most: a vector, a matrix
    return firstHeld(g_objectAt+from,count);
}
bool objectsHoldAll(uint32_t a,uint32_t n){
    uint32_t from,count;if(!g_out || !units(a,n,from,count))return false;
    if(count<=16){for(uint32_t i=0;i<count;++i)if(!g_objectAt[from+i])return false;return true;}
    return !std::memchr(g_objectAt+from,0,count);
}
uint8_t *objectRange(uint32_t a,uint32_t n){
    if(!objectsHoldAny(a,n))return nullptr;
    if(objectsHoldAll(a,n))return g_objectBytes+a;
    objectsBack(a,n,"partly covered");return nullptr;
}
void objectsBack(uint32_t address,uint32_t n,const char *why){
    const uint32_t lo=ramAddress(address);
    if(logged() && n>0x40)std::fprintf(stderr,"[vp2s:objects] range %x+%x %s\n",lo,n,why);
    if(!g_again && std::strcmp(why,"copy") && !g_pending.empty() && lo<kRam)std::erase_if(g_pending,[&](const Pending &b){return b.at-lo<n;});   // not taken this frame
    const bool loaded=loadedOver(lo,n,why);
    uint32_t from,count;if(!g_out || !units(lo,n,from,count))return;
    const uint8_t *end=g_objectAt+from+count;
    for(const uint8_t *p=g_objectAt+from;p<end && (p=firstHeld(p,size_t(end-p)));){
        if(*p==kFixed){uint32_t run=0;while(p+run<end && p[run]==kFixed)++run;fixedBack(uint32_t(p-g_objectAt)<<4,run<<4,why,!loaded);continue;}
        const auto [home,size]=objectOf(uint32_t(p-g_objectAt)<<4);back(home,size,why);}
}
// Which of a kernel call's a0, a1 are pointers: bits 4 and 5. Most take thread or semaphore numbers, and what the other
// register holds is left over. A wrapper sets the call's number first (addiu v1, zero, n; the i- calls negative).
uint32_t kernelPointers(const R5900Context *ctx,uint32_t target){
    const uint32_t first=target<kRam?wordNow(target):0;
    const int number=std::abs(first>>16==0x2403u?int(int16_t(first)):int(ctx->r[3].sw[0]));
    switch(number){
    case 35:case 36:case 37:case 38:case 41:case 42:case 43:case 44:case 45:case 46:case 47:   // threads: end, priority, turn, own number
    case 50:case 51:case 52:case 53:case 54:case 55:case 56:case 57:case 58:                   // threads: sleep, wake, suspend, resume
    case 65:case 66:case 67:case 68:case 69:case 70:case 100:case 104:return 0;                // semaphores; the caches flushed
    case 34:case 48:case 49:case 71:case 72:return 1u<<5;   // a thread started (its argument); a thread's, a semaphore's state asked
    default:return 1u<<4|1u<<5;}
}
void kernelArguments(const R5900Context *ctx,uint32_t target){
    if(!g_out)return;
    const uint32_t pointers=kernelPointers(ctx,target);
    for(int r=4;r<6;++r){if(!(pointers>>r&1))continue;
        const uint32_t a=ramAddress(ctx->r[r].uw[0]);
        if(a>=kRam || !g_objectAt[a>>4])continue;
        if(logged())std::fprintf(stderr,"[vp2s:objects] kernel %x is given %x in r%d (from %x)\n",target,a,r,ctx->r[31].uw[0]);
        givenAway(a,"given to the kernel");}
}
// Which of r4..r9 a library routine reads before it writes them, for those the game calls with a block's address left over
// in another (from the routines' instructions: tools/vp2_library_arguments.py). The rest: any of them may be an argument.
uint32_t argumentsRead(uint32_t target){
    switch(target){
    case 0x141f00u:return 0;                // a timer set again: r4 is a time, which looks like an address
    case 0x132d38u:return 1u<<4|1u<<5;
    case 0x12a540u:return 0;                // sceCdGetError
    case 0x1423f8u:return 0;                // the time
    case 0x13a3f0u:return 0;                // _sceSifSendCmd: the port's reads what it sends where it lives (native_modules.cpp)
    case 0x12c2e0u:return 1u<<4;
    case 0x105b80u:return 0x3f0u&~(1u<<5|1u<<6);   // makes a thread: r6 is its stack, which only the game's own code reads
    default:return 0x3f0u;}
}
void libraryArguments(const R5900Context *ctx,uint32_t target){
    const bool copies=target==0x132c88u || target==0x132e40u || target==0x132d38u;   // memcpy, memset, memmove
    g_again=copies || target==0x12a360u;   // sceCdRead: the bytes are there when it returns
    if(!g_out || (copies && target!=0x132d38u))return;   // memcpy / memset: nativeLibrary
    const uint32_t reads=argumentsRead(target);
    for(int r=4;r<10;++r){if(!(reads>>r&1))continue;const uint32_t a=ramAddress(ctx->r[r].uw[0]);
        if(a>=kRam || !g_objectAt[a>>4])continue;
        if(logged())std::fprintf(stderr,"[vp2s:objects] library %x is given %x in r%d (from %x)\n",target,a,r,ctx->r[31].uw[0]);
        givenAway(a,"given to a library");}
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
void libraryGiven(){g_again=false;}
void takeObjects(){
    if(g_objectsOn)takeFixed();
    if(g_objectsOn && !g_later.empty())std::erase_if(g_later,[](Later &l){
        if(--l.frames)return false;
        g_pending.push_back({l.at,false,0,l.gap});return true;});
    if(!g_objectsOn || g_pending.empty())return;
    for(const Pending &p:g_pending){
        const uint32_t a=p.at;
        if(g_objectAt[a>>4] || g_objectAt[(a-0x20)>>4] || ramWord(a-4)!=kMagic || ram()[a-0x20+5]!=1)continue;   // freed since
        const uint32_t size=ramWord(a-0x20)-0x20;
        if((a&15) || !size || (size&15) || size>kRam-a)continue;
        const uint32_t cls=ramWord(a);
        const bool object=size<=kLargest && classWanted(cls) && !(p.compare && cls==p.before);
        if((!object && !blocksToo()) || recordTouches(a,size) || objectsHoldAny(a,size))continue;
        if(!object && pool(a,size)){if(p.gap<=512)g_later.push_back({a,p.gap,8*p.gap});continue;}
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
    fixedRuns([&](uint32_t home,uint32_t size){
        if(in)std::memcpy(ram()+home,g_objectBytes+home,size);else std::memset(ram()+home,kPoison,size);});
    if(!in)homeGuardClose(0,kRam);
}
void objectsSummary(){
    if(!g_objectsOn)return;
    uint32_t n=0;std::map<uint32_t,uint32_t> classes;
    for(uint32_t at=0;at<kRam>>4;){
        const auto *p=static_cast<const uint8_t *>(std::memchr(g_objectAt+at,1,(kRam>>4)-at));if(!p)break;
        const auto [home,size]=objectOf(uint32_t(p-g_objectAt)<<4);++n;++classes[objectWord(home)];at=(home+size)>>4;}
    std::fprintf(stderr,"[vp2s:objects] %u heap objects of %zu classes native at exit (%u bytes), %llu taken in all\n",n,classes.size(),
        (g_out-g_fixedOut)<<4,(unsigned long long)g_taken);
    std::fprintf(stderr,"[vp2s:objects] %u bytes of the program's fixed data native at exit\n",g_fixedOut<<4);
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
    const auto clear=[]{homeGuardOpen(0,kRam);std::memset(g_objectAt,0,sizeof g_objectAt);for(auto &p:g_pages){p.objects=0;std::memset(p.held,0,sizeof p.held);}g_out=0;g_pending.clear();g_later.clear();
        g_fixedOut=0;for(Part &p:g_part)p={};std::fill(g_stay.begin(),g_stay.end(),false);refreshAny();};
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
            constexpr uint32_t kExact=0x80000000u,kLater=0x40000000u;     // kLater: with the blocks to be looked at again
            uint32_t count=uint32_t(all.size())|(g_objectsOn?kExact|kLater:0);bozo::state::io(a,count);
            const bool exact=count&kExact,later=count&kLater;count&=~(kExact|kLater);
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
                for(Pending &b:g_pending){uint32_t compare=b.compare;bozo::state::io(a,b.at);bozo::state::io(a,compare);bozo::state::io(a,b.before);b.compare=compare!=0;
                    if(later)bozo::state::io(a,b.gap);}
                if(later){
                    uint32_t m=uint32_t(g_later.size());bozo::state::io(a,m);
                    if(a.loading() && m>kRam>>5){std::fprintf(stderr,"[vp2s:objects] a bad block list in the state\n");std::abort();}
                    if(a.loading())g_later.assign(m,{});
                    for(Later &l:g_later){bozo::state::io(a,l.at);bozo::state::io(a,l.frames);bozo::state::io(a,l.gap);}
                    for(Part &p:g_part)bozo::state::io(a,p.id);      // (their places: with the fixed data)
                }
                if(!g_objectsOn){g_pending.clear();g_later.clear();}
            }
            if(a.loading() && g_objectsOn && !exact)pendingFromHeaps();},
        [clear](Runtime *){clear();if(g_objectsOn)pendingFromHeaps();},true});
    // The fixed data out of RAM, and which parts of it stay there. Loaded after the objects (which clear the flags).
    world::add({"fixed-data",
        [](bozo::state::Archive &a){
            std::vector<std::pair<uint32_t,uint32_t>> out,stay;
            if(!a.loading()){
                fixedRuns([&](uint32_t home,uint32_t size){out.push_back({home,size});});
                for(uint32_t u=0;u<g_stay.size();++u)if(g_stay[u]){if(!stay.empty() && stay.back().first+stay.back().second==u)++stay.back().second;else stay.push_back({u,1});}}
            uint32_t counts[2]={uint32_t(out.size()),uint32_t(stay.size())};
            for(Part &p:g_part){bozo::state::io(a,p.from);bozo::state::io(a,p.to);}
            bozo::state::io(a,counts[0]);bozo::state::io(a,counts[1]);
            if(counts[0]>kRam>>5 || counts[1]>kRam>>5){std::fprintf(stderr,"[vp2s:objects] bad fixed data in the state\n");std::abort();}
            out.resize(counts[0]);stay.resize(counts[1]);
            for(auto &[home,size]:out){
                bozo::state::io(a,home);bozo::state::io(a,size);
                if((home&15) || (size&15) || !size || home>=kRam || size>kRam-home){std::fprintf(stderr,"[vp2s:objects] bad fixed data in the state\n");std::abort();}
                if(!a.loading()){a.raw(g_objectBytes+home,size);continue;}
                if(g_objectsOn){a.raw(g_objectBytes+home,size);hold(home,size,kFixed);g_fixedOut+=size>>4;}
                else a.raw(ram()+home,size);   // a run without the move: at its home
            }
            for(auto &[from,count]:stay){
                bozo::state::io(a,from);bozo::state::io(a,count);
                if(a.loading())for(uint32_t u=from;u<from+count && u<g_stay.size();++u)g_stay[u]=true;}
            if(a.loading() && !g_objectsOn)for(Part &p:g_part)p={};},
        [](Runtime *){},true});
}

}  // namespace vp2s::decomp::moved
