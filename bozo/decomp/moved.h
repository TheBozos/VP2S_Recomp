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
// see moved.cpp). Fixed storage: at() is on every decompiled access. New records go at the end (a state lists them in
// order). The field map object, the field camera, the field leader and the event interpreter (the field manager's +8 /
// +14 / +18 / +28, heap objects), the render camera (the pointer at 0x1ca090) and the field manager's 25 other heap
// objects (+4 .. +7c but the sub-heaps +74 / +78): heap records (moved.cpp). The camp menu and its list (step 7), the
// port's camp Cheats rows and Settings tabs (fixed, below the game's image), the shop (mod003 0x48eee0), the camp
// pages (the camp object's +24..+44, each with its class). Step 8: the battle object and its 20 unit slots.
constexpr unsigned kMax=125;
inline Record g_records[kMax]={{"story"},{"block 4"},{"battle record"},{"general record"},{"roster"},{"file table"},
                               {"field manager"},{"field map"},{"field camera"},
                               {"field leader"},{"event interpreter"},{"render camera"},
                               {"field object +4"},{"field object +c"},{"field object +10"},{"field object +1c"},{"field object +20"},{"field object +24"},{"field object +2c"},{"field object +30"},{"field object +34"},{"field object +38"},{"field object +3c"},
                               {"field object +40"},{"field object +44"},{"field object +48"},{"field object +4c"},{"field object +50"},{"field object +58"},{"field object +5c"},{"field object +60"},{"field object +68"},{"field object +6c"},
                               {"field object +70"},{"field object +7c"},
                               {"map collision"},{"camp menu"},{"camp menu list"},{"camp cheats"},{"settings tabs"},{"shop"},
                               {"items page"},{"equip page"},{"skills page"},{"attacks page"},{"party page"},{"status page"},{"settings page"},{"data page"},
                               {"battle object"},
                               {"party unit +34"},{"party unit +38"},{"party unit +3c"},{"party unit +40"},
                               {"enemy unit +44"},{"enemy unit +48"},{"enemy unit +4c"},{"enemy unit +50"},{"enemy unit +54"},{"enemy unit +58"},{"enemy unit +5c"},{"enemy unit +60"},{"enemy unit +64"},{"enemy unit +68"},{"enemy unit +6c"},{"enemy unit +70"},{"enemy unit +74"},{"enemy unit +78"},{"enemy unit +7c"},{"enemy unit +80"},
                               {"battle manager +50"},{"battle manager +54"},{"battle manager +64"},{"battle manager +a4"},{"battle manager +b0"},{"battle manager +e4"},{"battle manager +f0"},{"battle manager +104"},{"battle manager +108"},
                               {"battle system +7c"},{"battle system +94"},{"battle system +98"},{"battle system +9c"},{"battle system +a0"},{"battle system +a4"},{"battle system +dc"},{"battle system +ec"},{"battle system +f0"},{"battle system +f8"},{"battle system +fc"},{"battle system +114"},
                               {"battle manager +13c"},{"battle manager +140"},{"battle manager +148"},{"battle manager +150"},{"battle manager +158"},{"battle manager +15c"},{"battle manager +160"},{"battle manager +164"},{"battle manager +168"},{"battle manager +16c"},
                               {"party actor +34 +87c"},{"party actor +34 +880"},{"party actor +38 +87c"},{"party actor +38 +880"},{"party actor +3c +87c"},{"party actor +3c +880"},{"party actor +40 +87c"},{"party actor +40 +880"},{"enemy actor +44"},{"enemy actor +48"},{"enemy actor +4c"},{"enemy actor +50"},{"enemy actor +54"},{"enemy actor +58"},{"enemy actor +5c"},{"enemy actor +60"},{"enemy actor +64"},{"enemy actor +68"},{"enemy actor +6c"},{"enemy actor +70"},{"enemy actor +74"},{"enemy actor +78"},{"enemy actor +7c"},{"enemy actor +80"}};
inline bool g_any=false;
// The records out of RAM now (home set), refreshed whenever a home changes: at() scans these only.
inline Record *g_active[kMax];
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
struct PageSlot{uint8_t n;uint8_t k[7];};
inline constexpr uint8_t kPageMany=0xff;
inline PageSlot g_pages[0x2000];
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
inline uint8_t *at(uint32_t address,uint32_t n){
    if(!g_any)return nullptr;
    const uint32_t a=ramAddress(address);
    if(a>=0x2000000u && a+n>=a)return nullptr;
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
// The native bytes when [address, address + n) lies wholly in a moved record; nullptr otherwise (no abort). `touches`:
// whether the range overlaps any moved record at all.
inline uint8_t *within(uint32_t address,uint32_t n){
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
inline bool touches(uint32_t address,uint32_t n){
    if(!g_any || !n)return false;
    const uint32_t a=ramAddress(address);
    for(unsigned k=0;k<g_activeCount;++k){const Record &r=*g_active[k];if(a<r.home+r.size && a+n>r.home)return true;}
    return false;
}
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
