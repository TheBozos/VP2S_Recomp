// Records moved out of guest RAM (docs/DECOMP_PLAN.md, method stage 3): a record whose every reader is decompiled
// lives in a world part; its guest address stays as its handle (code still computes addresses from it, other records
// hold it), and the guest bytes there are no longer the record (filled with kPoison).
//
// Decompiled code reaches memory through Call::load / store (routine.h) and the views' load / store (guest.h): both
// ask moved::at first. A call from decompiled code into guest code (a library: memcpy, memset; a routine still
// recompiled) with an argument pointing into a moved record puts the record back in guest RAM for the call
// (materialize / reclaim), so the call runs exactly as before; a call other than the memory libraries is also counted
// (moved::summary): that callee is a reader still to decompile.
//
// Proof that a move is faithful: the trace records' memory hashes and the end-RAM dump's "in place" copy hash RAM with
// the moved records at their homes, so they must equal the references from before the move.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Runtime;
struct R5900Context;

namespace vp2s::decomp::moved {

constexpr uint8_t kPoison=0xee;

struct Record {
    const char *name;
    uint32_t home=0,size=0;   // guest address (physical) and size; home 0: not moved now
    uint8_t *bytes=nullptr;   // size bytes, native
};
// The records that can move: the story block (3), block 4, the battle record (5), the general record (1), the roster
// (2), the file table (in the CD manager, 0x1c8d00 + 0x17c0 + 0x17c: first sectors, then sizes at +0x3000, a third band
// at +0x6000), the field manager (mod003 .bss 0x48e1d0, its 0xf0 bytes before the event op table: an overlay's record,
// see moved.cpp), the port's camp Cheats rows and Settings tabs (fixed, below the game's image). Fixed storage: at() is
// on every decompiled access. New records go at the end (a state lists them in order). The heap's objects are not
// records: objects.cpp takes them all.
// Capacity only: the records themselves (their count kMax, names, how each is found) are in moved.cpp, so adding one
// rebuilds that file alone (this header is in every lifted file: a change here rebuilds all of them).
constexpr unsigned kCap=32;
inline Record g_records[kCap];
inline bool g_any=false;
// The records out of RAM now (home set), refreshed whenever a home changes: at() scans these only.
inline Record *g_active[kCap];
inline unsigned g_activeCount=0;

// The native bytes behind guest [address, address + n), or nullptr when that range is in guest RAM. A range across a
// record's edge aborts (no game access does that).
// Never inlined, so it can name its caller: the host return address, with its own address for nm (the image may be
// relocated; nm gives straddle at the preferred base). Found the map-78 4 KB access.
[[noreturn]] inline __attribute__((noinline)) void straddle(uint32_t address,uint32_t n){
    std::fprintf(stderr,"[vp2s:decomp] an access of %u bytes at 0x%08x crosses a moved record's edge (from %p; straddle %p)\n",
        n,address,__builtin_return_address(0),reinterpret_cast<void *>(&straddle));
    std::fflush(stderr);std::abort();
}
// The RAM address an EE address reaches: KSEG0 / KSEG1 (0x8 / 0xa) and the plain view drop the top three bits; the
// uncached and uncached-accelerated views (0x2 / 0x3: mod001 208ab0 writes the render camera through a0 | 0x30000000)
// the top nibble. Masking those with 0x1fffffff leaves 0x10..., the I/O registers, and missed the record.
inline uint32_t ramAddress(uint32_t address){
    const uint32_t segment=address>>28;
    return segment==2 || segment==3?address&0x0fffffff:address&0x1fffffff;
}
// The active records by 4 KB page of the 32 MB (refresh() rebuilds it): an access within one page looks at that page's
// records only. The linear scan over every active record cost each lifted load and store ~60 compares in a battle (the
// b18 bench 9.5 s with no record moved, 34.5 s with the 91). n: the records on the page; kPageMany: more than fit,
// scan them all.
// objects: a heap object moved whole (objects.cpp) lies on the page.
// held: one bit per 16 bytes of the page that an object holds (g_objectAt's answer): an access asks one cache line.
struct alignas(64) PageSlot{
    uint8_t n;uint8_t objects;uint16_t k[7];uint8_t held[32];
    bool holds(uint32_t a)const{return held[(a>>7)&31]>>((a>>4)&7)&1;}
};
inline constexpr uint8_t kPageMany=0xff;
extern PageSlot g_pages[0x2000];       // (in moved.cpp: `inline`, each of 2,000 object files held a copy of these two, 2.1 MB)
// The heap objects moved out (objects.cpp): their bytes live in a native image at the same offset (g_objectBytes), and
// one flag per 16 bytes of RAM says whether an object holds them. Any number of objects, one look-up.
inline uint8_t *g_objectBytes=nullptr;
extern uint8_t g_objectAt[0x200000];
// [a, a + n) longer than one 16-byte unit: the native bytes when objects hold all of it, nullptr when none does. A range
// held in part is put back in RAM first (always right: only the native copy goes), so the caller reads RAM.
uint8_t *objectRange(uint32_t a,uint32_t n);
inline uint8_t *objectAt(uint32_t a,uint32_t n){
    if(!g_pages[a>>12].objects && (a&0xfff)+n<=0x1000u)return nullptr;
    if((a&15)+n<=16u)return g_pages[a>>12].holds(a)?g_objectBytes+a:nullptr;
    return objectRange(a,n);
}
bool objectsHoldAll(uint32_t a,uint32_t n);
bool objectsHoldAny(uint32_t a,uint32_t n);
// The page slot answering [a, a + n) (a RAM address), or nullptr when the range is not within one page of the 32 MB
// or the page holds more records than its slot (the callers scan then). Above the 32 MB no record lies: the callers
// answer that first.
inline const PageSlot *pageOf(uint32_t a,uint32_t n){
    if(a>=0x2000000u)return nullptr;
    if((a&0xfff)+n>0x1000u)return nullptr;
    const PageSlot *p=&g_pages[a>>12];
    return p->n==kPageMany?nullptr:p;
}
inline uint8_t *atScan(uint32_t address,uint32_t a,uint32_t n){
    for(unsigned k=0;k<g_activeCount;++k){
        const Record &r=*g_active[k];
        const uint32_t o=a-r.home;
        if(o<r.size){if(n>r.size-o)straddle(address,n);return r.bytes+o;}
        if(a<r.home && a+n>r.home)straddle(address,n);
    }
    return nullptr;
}
// at() for what the short way below does not answer (moved.cpp, which is compiled for speed).
uint8_t *atRest(uint32_t address,uint32_t n);
// The two common answers, a moved heap object and a page nothing moved out of, need no call.
inline uint8_t *at(uint32_t address,uint32_t n){
    if(!g_any)return nullptr;
    const uint32_t a=(address>>28)==2 || (address>>28)==3?address&0x0fffffff:address&0x1fffffff;   // ramAddress
    if(a<0x2000000u && (a&15)+n<=16u){
        const PageSlot &p=g_pages[a>>12];
        if(p.holds(a))return g_objectBytes+a;
        if(!p.n)return nullptr;
    }else if(a>=0x2000000u && a+n>=a)return nullptr;   // the scratchpad, the hardware
    return atRest(address,n);
}
// The native bytes when [address, address + n) lies wholly in a moved record; nullptr otherwise (no abort). `touches`:
// whether the range overlaps any moved record at all.
inline uint8_t *recordWithin(uint32_t address,uint32_t n){
    if(!g_any)return nullptr;
    const uint32_t a=ramAddress(address);
    if(a>=0x2000000u && a+n>=a)return nullptr;
    if(const PageSlot *p=pageOf(a,n)){
        for(unsigned j=0;j<p->n;++j){const Record &r=*g_active[p->k[j]];if(a-r.home<r.size && n<=r.size-(a-r.home))return r.bytes+(a-r.home);}
        return nullptr;
    }
    for(unsigned k=0;k<g_activeCount;++k){const Record &r=*g_active[k];if(a-r.home<r.size && n<=r.size-(a-r.home))return r.bytes+(a-r.home);}
    return nullptr;
}
inline uint8_t *within(uint32_t address,uint32_t n){
    if(!g_any)return nullptr;
    const uint32_t a=ramAddress(address);
    if(n && a<0x2000000u && objectsHoldAll(a,n))return g_objectBytes+a;
    return recordWithin(address,n);
}
inline bool recordTouches(uint32_t address,uint32_t n){
    if(!g_any || !n)return false;
    const uint32_t a=ramAddress(address);
    for(unsigned k=0;k<g_activeCount;++k){const Record &r=*g_active[k];if(a<r.home+r.size && a+n>r.home)return true;}
    return false;
}
inline bool touches(uint32_t address,uint32_t n){
    return g_any && n && ((ramAddress(address)<0x2000000u && objectsHoldAny(ramAddress(address),n)) || recordTouches(address,n));
}
// Heap objects (objects.cpp). allocated: the game's allocator (main 118520 / 118320) returned this block; its object is
// taken at the next frame's pass, once constructed. objectsBack: the objects on [address, address + n) back in RAM
// (freed, overwritten, handed to a library). libraryArguments: the same for the objects a library call is given.
void allocated(uint32_t block);
void objectsBack(uint32_t address,uint32_t n,const char *why);
void libraryArguments(const R5900Context *ctx,uint32_t target);
// The C library's memcpy / memset (132c88 / 132e40) on a moved record: when the record side lies wholly in one record
// and the other side touches none, the bytes move on the native copy (libraryBytes) and the library itself runs with
// no bytes, for its return and clock; no put-back. The card image is written and read this way (mod016 49b210 /
// 49ad10: block 1, the roster, block 5 and the story block to and from the image), and so is every other copy.
bool nativeLibrary(uint32_t target,const R5900Context *ctx);
void libraryBytes(Runtime *rt,uint32_t target,uint32_t a0,uint32_t a1,uint32_t a2);
// Whether one of the argument registers a0-a3 points into a moved record.
bool argumentsPoint(const R5900Context *ctx);

// Around a call into guest code (Call::guest / direct): the records back in guest RAM, then taken back.
struct GuestCallScope {
    Runtime *rt;bool active;
    GuestCallScope(Runtime *rt,const R5900Context *ctx,uint32_t target);
    // Port code's own call into guest code (an outcall: warp, co-op): the records back whatever the arguments.
    explicit GuestCallScope(Runtime *rt);
    ~GuestCallScope();
};
// Every moved record copied to its home (a dump, a hash) / taken back from there and the guest bytes poisoned.
void materialize(Runtime *rt);
void reclaim(Runtime *rt);

// Binding (install.cpp): the world part, the mode. Moves happen only with the decompiled routines on.
void install(Runtime &rt,bool on);
// At each frame (main.cpp): a record that appeared, or moved to another home, is taken from guest RAM.
void frame(Runtime *rt);
const char *firstWritten(Runtime *rt);   // debug: VP2S_DECOMP_POISON_CHECK
// A write by the port's libraries over guest [address, address + n) (a disc read, a memcpy / memset not done on a
// record): an overlay's record it lands on is let go, its guest bytes being the new overlay's now (main.cpp).
void overwritten(Runtime *rt,uint32_t address,uint32_t n);
// The end-RAM dump with the records in place (main.cpp, VP2S_BOZO_END_RAM: <path>.inplace).
bool writeInPlace(Runtime *rt,const char *path);

}  // namespace vp2s::decomp::moved
