// Records moved out of guest RAM (moved.h).
#include "decomp/moved.h"

#include "decomp/game_data.h"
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

namespace {

// Each record's block id in the game-data table (blockWithId) and its native storage.
// The records (moved.h holds only the capacity): their names, in state order; new records go at the end.
constexpr const char *kNames[]={"story","block 4","battle record","general record","roster","file table",
                               "field manager","field map","field camera",
                               "field leader","event interpreter","render camera",
                               "field object +4","field object +c","field object +10","field object +1c","field object +20","field object +24","field object +2c","field object +30","field object +34","field object +38","field object +3c",
                               "field object +40","field object +44","field object +48","field object +4c","field object +50","field object +58","field object +5c","field object +60","field object +68","field object +6c",
                               "field object +70","field object +7c",
                               "map collision","camp menu","camp menu list","camp cheats","settings tabs","shop",
                               "items page","equip page","skills page","attacks page","party page","status page","settings page","data page",
                               "battle object",
                               "party unit +34","party unit +38","party unit +3c","party unit +40",
                               "enemy unit +44","enemy unit +48","enemy unit +4c","enemy unit +50","enemy unit +54","enemy unit +58","enemy unit +5c","enemy unit +60","enemy unit +64","enemy unit +68","enemy unit +6c","enemy unit +70","enemy unit +74","enemy unit +78","enemy unit +7c","enemy unit +80",
                               "battle manager +50","battle manager +54","battle manager +64","battle manager +a4","battle manager +b0","battle manager +e4","battle manager +f0","battle manager +104","battle manager +108",
                               "battle system +7c","battle system +94","battle system +98","battle system +9c","battle system +a0","battle system +a4","battle system +dc","battle system +ec","battle system +f0","battle system +f8","battle system +fc","battle system +114",
                               "battle manager +13c","battle manager +140","battle manager +148","battle manager +150","battle manager +158","battle manager +15c","battle manager +160","battle manager +164","battle manager +168","battle manager +16c",
                               "party actor +34 +87c","party actor +34 +880","party actor +38 +87c","party actor +38 +880","party actor +3c +87c","party actor +3c +880","party actor +40 +87c","party actor +40 +880","enemy actor +44","enemy actor +48","enemy actor +4c","enemy actor +50","enemy actor +54","enemy actor +58","enemy actor +5c","enemy actor +60","enemy actor +64","enemy actor +68","enemy actor +6c","enemy actor +70","enemy actor +74","enemy actor +78","enemy actor +7c","enemy actor +80",
                               "victory +ffc","victory +1000","victory +ffc list","victory +1000 list","victory +ffc child 0","victory +ffc child 1","victory +ffc child 2","victory +ffc child 3","victory +ffc child 4","victory +ffc child 5","victory +1000 child 0","victory +1000 child 1","victory +1000 child 2","victory +1000 child 3","victory +1000 child 4","victory +1000 child 5",
                               "battle +94 +4","battle +9c +8","battle +9c +f0","battle +9c +f4","battle +a0 +8","battle +a0 +1b4","battle +a0 +1b8","battle +a0 +204","battle +a0 +208","battle +a0 +254","battle +a0 +258","battle +a0 +2a4","battle +a0 +2a8","battle +a0 +2f4","battle +a0 +2f8","battle +a0 +344","battle +a0 +348","battle +ec +8","battle +f0 +190","battle +f8 +4","battle +f8 +350","battle +114 +4","battle +114 +8","battle +7c +8 +44","battle +94 +4 +4","battle +94 +10 +4","battle +94 +10 +8","battle +94 +10 +2e0","battle +94 +10 +300","battle +ec +8 +8","battle +f0 +8 +5b8","battle +7c +8 +40 +4","battle +7c +8 +40 +8e0","battle +7c +10 +8 +ec","battle +7c +10 +8 +f0","battle +94 +10 +4 +e4","battle +94 +10 +8 +8","battle +f8 +4 +480 +48","battle +f8 +4 +480 +a34","battle +f8 +4 +480 +c40","battle +f8 +4 +480 +c70","battle +f8 +4 +480 +cd0","battle +f8 +4 +484 +48","battle +f8 +4 +484 +a34","battle +f8 +4 +484 +c44"};
// The recompiled code sees the moved records too (guest_access.h): every game write reaches the native copy.
#ifdef VP2S_DECOMP_WIDE
constexpr bool kWide=true;
#else
constexpr bool kWide=false;
#endif
constexpr unsigned kMax=sizeof(kNames)/sizeof(kNames[0]);
static_assert(kMax<=kCap,"moved.h kCap");
const bool g_named=[]{for(unsigned i=0;i<kMax;++i)g_records[i].name=kNames[i];return true;}();
constexpr uint32_t kIds[kMax]={kStoryBlock,4,5,1,kRosterBlock,0,0,0,0,0,0,0};
// A record at a fixed address (no block id): its home and size. The file table is filled at boot by 11ec40 (decompiled:
// it writes the native copy once taken) and patched by the language code (guestBytes).
struct Fixed{uint32_t home,size;};
// The port's camp Cheats rows (0x82000, native_camp_cheats.h) and Settings tabs (0x83000, native_settings_tabs.cpp):
// port data the port parked below the game's image for game code to draw; written by the port (guestBytes), read
// by decompiled routines only.
constexpr std::array<Fixed,kMax> kFixed=[]{std::array<Fixed,kMax> f{};f[5]={0x1ca63c,0x9000};f[6]={0x48e1d0,0xf0};
    f[38]={0x82000,0xc40};f[39]={0x83000,0x1000};return f;}();
// An overlay's record (in its .bss): there while the overlay is resident (its word `guardWord` at `guardAt`) and set up
// (the word at `anchorAt` holds the record's home). Another overlay loaded over it (the battle cores mod027 / mod028
// over mod003) makes the guest bytes that overlay's: the record is let go then, never written back.
struct Bound{uint32_t guardAt,guardWord,anchorAt;};
constexpr Bound kBound[kMax]={{},{},{},{},{},{},{0x48dfa0,0x27bdfff0u,0x48e048},{},{},{},{},{}};
// A heap record: the object a kept pointer (the word at `anchorAt`, itself perhaps in a moved record) points at, to its
// heap chunk's end (blockSize). Taken while the pointer holds it; let go, never written back, when the pointer changes
// or the chunk's header does (the game freed it: the bytes there are the allocator's or a new object's), or when a
// disc read or a copy / fill lands on it (overwritten). The field map object, the field camera, the leader and the
// event interpreter: the field manager's +8, +14, +18 and +28. The render camera: the pointer at 0x1ca090 (main's data).
// Then the field manager's other heap objects, +4 to +7c, but +74 and +78: heap descriptors (the field's sub-heaps,
// 100c90 makes them current), which the allocator reads (it stays in guest code).
// field / then: the kept pointer is at [anchorAt]+field (in a record itself on the heap), or [[anchorAt]+field]+then.
// cls: the class (vtable, its word +0) the object at [anchorAt]+field must have, else no record (a slot that holds other
// jobs too: fm+34's +30 holds the camp while the menu is open).
// cls: the first link's class (or the object's, for a direct anchor); last: the chained object's own class (the camp
// pages: a slot keeps a freed page's pointer for a while, and the next page can be allocated at the same address).
// deep: one link more, [[[anchorAt]+field]+then]+deep, with mid the class the object at [[anchorAt]+field]+then must
// have (the battle units: slots of the battle object). last = kAnyClass: the object's class varies (a unit's class is
// its character's or enemy's), so only a word in the main image's class tables (0x100000..0x200000) is asked for.
constexpr uint32_t kAnyClass=1;
constexpr uint32_t kAt0=0x80000000u;   // a tail at +0 (tail 0 is none): the victory's child arrays
// tail: one link more again, [object]+tail, with tailCls the class that object must have: the battle actors, which the
// units (last kAnyClass) hold at +87c / +880.
struct Heap{uint32_t anchorAt,field=0,then=0,cls=0,last=0,deep=0,mid=0,tail=0,tailCls=0;};
constexpr Heap kHeap[kMax]={{},{},{},{},{},{},{},{0x48e1d8},{0x48e1e4},{0x48e1e8},{0x48e1f8},{0x1ca090},
    {0x48e1d4},{0x48e1dc},{0x48e1e0},{0x48e1ec},{0x48e1f0},{0x48e1f4},{0x48e1fc},{0x48e200},{0x48e204},{0x48e208},{0x48e20c},{0x48e210},{0x48e214},{0x48e218},{0x48e21c},{0x48e220},{0x48e228},{0x48e22c},{0x48e230},{0x48e238},{0x48e23c},{0x48e240},{},   // +7c: never (a sub-heap like +74 / +78, a child of +78 the allocator 118320 walks)
    {0x48e1d8,0xc4},{0x48e204,0x30,0,0x167590},{0x48e204,0x30,0x60,0x167590},{},{},
    {0x48eee0,0,0,0x168650},
    // The camp pages: Items, Equip, Skills, Attacks, Party, Status, Settings, Data (the camp object's slots +24..+44).
    {0x48e204,0x30,0x24,0x167590,0x16ba90},{0x48e204,0x30,0x28,0x167590,0x16a370},{0x48e204,0x30,0x2c,0x167590,0x16c728},
    {0x48e204,0x30,0x30,0x167590,0x16b3d0},{0x48e204,0x30,0x38,0x167590,0x16aaf0},{0x48e204,0x30,0x3c,0x167590,0x16b4c0},
    {0x48e204,0x30,0x40,0x167590,0x16af50},{0x48e204,0x30,0x44,0x167590,0x16af30},   // ... Settings; Data (+44)
    // The battle object (class 16f7a0, 0xa0): [[0x36d880]+68]+e8 (0x36d880 is mod027's battle system pointer; on the
    // field mod003 is loaded there, so only the object's class guards the chain).
    {0x36d880,0x68,0xe8,0,0x16f7a0},
    // The battle units, the battle object's slots: the party +34..+40, the enemies +44..+80 (each of its own class).
    {0x36d880,0x68,0xe8,0,kAnyClass,0x34,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x38,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x3c,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x40,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x44,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x48,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x4c,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x50,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x54,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x58,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x5c,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x60,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x64,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x68,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x6c,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x70,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x74,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x78,0x16f7a0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x7c,0x16f7a0},{0x36d880,0x68,0xe8,0,kAnyClass,0x80,0x16f7a0},
    // The battle manager's other objects ([[0x36d880]+68]+f, records 70-78) and the battle system's own ([0x36d880]+f,
    // 79-90), each of one class (found in b18, b2f, e89; another class there: no record). The manager's +a4 (73, class
    // 16e1f0) is never taken: the battle's file loader, whose own fields are the asset reads' descriptors (105a30 /
    // 105940 are given +68): the reads complete later through them, into guest RAM (the next overlay's constructor
    // table read 0 at 145810).
    {0x36d880,0x68,0x50,0,0x16e220},{0x36d880,0x68,0x54,0,0x16e1d0},{0x36d880,0x68,0x64,0,0x175ba0},{},
    {0x36d880,0x68,0xb0,0,0x16e150},{0x36d880,0x68,0xe4,0,0x16f2f0},{0x36d880,0x68,0xf0,0,0x16fc10},{0x36d880,0x68,0x104,0,0x16e500},
    {0x36d880,0x68,0x108,0,0x175b20},{0x36d880,0x7c,0,0,0x16e0f0},{0x36d880,0x94,0,0,0x1753a0},{0x36d880,0x98,0,0,0x175760},
    {0x36d880,0x9c,0,0,0x174260},{0x36d880,0xa0,0,0,0x174300},{0x36d880,0xa4,0,0,0x174180},{0x36d880,0xdc,0,0,0x1c1370},
    {0x36d880,0xec,0,0,0x175380},{0x36d880,0xf0,0,0,0x16eb20},{0x36d880,0xf8,0,0,0x1756b0},{0x36d880,0xfc,0,0,0x174e30},
    {0x36d880,0x114,0,0,0x174ce0},
    // The manager's next ten (records 91-100): +13c / +140 / +160 class 152060 (0xf0, 0xf0, 0x20), +148 (16f160), +150
    // (16f1c0), +158 / +15c (16ef10), +164 (175340), +168 (175360), +16c (175530): the same classes in b18, b2f, e89.
    {0x36d880,0x68,0x13c,0,0x152060},{0x36d880,0x68,0x140,0,0x152060},{0x36d880,0x68,0x148,0,0x16f160},
    {0x36d880,0x68,0x150,0,0x16f1c0},{0x36d880,0x68,0x158,0,0x16ef10},{0x36d880,0x68,0x15c,0,0x16ef10},
    {0x36d880,0x68,0x160,0,0x152060},{0x36d880,0x68,0x164,0,0x175340},{0x36d880,0x68,0x168,0,0x175360},
    {0x36d880,0x68,0x16c,0,0x175530},
    // The battle actors (records 101-124): a party unit's +87c (class 172b40, 0xa40) and +880 (16e3c0, 0xb00), an
    // enemy unit's +880 (16e3c0). Read through the units' own records when those are moved (gameWord).
    {0x36d880,0x68,0xe8,0,kAnyClass,0x34,0x16f7a0,0x87c,0x172b40},{0x36d880,0x68,0xe8,0,kAnyClass,0x34,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x38,0x16f7a0,0x87c,0x172b40},{0x36d880,0x68,0xe8,0,kAnyClass,0x38,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x3c,0x16f7a0,0x87c,0x172b40},{0x36d880,0x68,0xe8,0,kAnyClass,0x3c,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x40,0x16f7a0,0x87c,0x172b40},{0x36d880,0x68,0xe8,0,kAnyClass,0x40,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x44,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x48,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x4c,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x50,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x54,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x58,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x5c,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x60,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x64,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x68,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x6c,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x70,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x74,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x78,0x16f7a0,0x880,0x16e3c0},
    {0x36d880,0x68,0xe8,0,kAnyClass,0x7c,0x16f7a0,0x880,0x16e3c0},{0x36d880,0x68,0xe8,0,kAnyClass,0x80,0x16f7a0,0x880,0x16e3c0},
    // The victory objects (records 125-140): the battle manager's +ffc / +1000 (class 174910, 0x70; the interpreter
    // 15bee0 sits at the manager's +3b0, these are its +c4c / +c50), each with an array of six pointers at +68 (its own
    // chunk) to children of class 1748d0 (0x6f0; their +11c points back).
    {0x36d880,0x68,0xffc,0,0x174910},{0x36d880,0x68,0x1000,0,0x174910},
    {0x36d880,0x68,0xffc,0,0,0x68,0x174910},{0x36d880,0x68,0x1000,0,0,0x68,0x174910},
    {0x36d880,0x68,0xffc,0,0,0x68,0x174910,kAt0,0x1748d0},{0x36d880,0x68,0xffc,0,0,0x68,0x174910,0x4,0x1748d0},{0x36d880,0x68,0xffc,0,0,0x68,0x174910,0x8,0x1748d0},
    {0x36d880,0x68,0xffc,0,0,0x68,0x174910,0xc,0x1748d0},{0x36d880,0x68,0xffc,0,0,0x68,0x174910,0x10,0x1748d0},{0x36d880,0x68,0xffc,0,0,0x68,0x174910,0x14,0x1748d0},
    {0x36d880,0x68,0x1000,0,0,0x68,0x174910,kAt0,0x1748d0},{0x36d880,0x68,0x1000,0,0,0x68,0x174910,0x4,0x1748d0},{0x36d880,0x68,0x1000,0,0,0x68,0x174910,0x8,0x1748d0},
    {0x36d880,0x68,0x1000,0,0,0x68,0x174910,0xc,0x1748d0},{0x36d880,0x68,0x1000,0,0,0x68,0x174910,0x10,0x1748d0},{0x36d880,0x68,0x1000,0,0,0x68,0x174910,0x14,0x1748d0},
    // The rest of the battle (records 141-185): every object 4 links or fewer from the battle system ([0x36d880]) that
    // leads to the same class in b18, b2f, e89 and the victory (bt6 77500), presentation classes left out (scan/gen.py); left out too: the
    // interpreters' +2dc / +308 objects (inside the render camera block a native reads whole) and the battle UI text
    // (+a0 +d4 +b4 and its +8, class 15a8f0 text the port's native UI text reads at its guest home), and the battle's 3D scene (+94 +10, class 152060, 0xfb90 bytes: the renderer's
    // completion side clears its layer busy flags +40dc.. at the guest home, so mod001 221030's wait never ends), its other scene (+7c +10, the same class: mod001 2bef20 reads a pointer from it) and the
    // other scene object (+f0 +8, class 175800, the same layer fields; read by main 112150 and NativeModels::capture):
    // scenes move with the renderer (step 10).
    {0x36d880,0x94,0x4,0,0x1751c0},
    {0x36d880,0x9c,0x8,0,0x16ebd0},{0x36d880,0x9c,0xf0,0,0x15a660},{0x36d880,0x9c,0xf4,0,0x15a450},
    {0x36d880,0xa0,0x8,0,0x16ea80},{0x36d880,0xa0,0x1b4,0,0x15a450},{0x36d880,0xa0,0x1b8,0,0x15ac60},
    {0x36d880,0xa0,0x204,0,0x15a450},{0x36d880,0xa0,0x208,0,0x15ac60},{0x36d880,0xa0,0x254,0,0x15a450},
    {0x36d880,0xa0,0x258,0,0x15ac60},{0x36d880,0xa0,0x2a4,0,0x15a450},{0x36d880,0xa0,0x2a8,0,0x15ac60},
    {0x36d880,0xa0,0x2f4,0,0x15a450},{0x36d880,0xa0,0x2f8,0,0x15ac60},{0x36d880,0xa0,0x344,0,0x15a450},
    {0x36d880,0xa0,0x348,0,0x15ac60},{0x36d880,0xec,0x8,0,0x16eed0},
    {0x36d880,0xf0,0x190,0,0x15a450},{0x36d880,0xf8,0x4,0,0x16efb0},{0x36d880,0xf8,0x350,0,0x15a450},
    {0x36d880,0x114,0x4,0,0x174fb0},{0x36d880,0x114,0x8,0,0x16ee30},{0x36d880,0x7c,0x8,0,0x1545f0,0x44,0x16e150},
    {0x36d880,0x94,0x4,0,0x175450,0x4,0x1751c0},{0x36d880,0x94,0x10,0,0x15a93c,0x4,0x152060},{0x36d880,0x94,0x10,0,0x1529f0,0x8,0x152060},
    {0x36d880,0x94,0x10,0,0x15bee0,0x2e0,0x152060},
    {0x36d880,0x94,0x10,0,0x15bee0,0x300,0x152060},
    {0x36d880,0xec,0x8,0,0x16f140,0x8,0x16eed0},{0x36d880,0xf0,0x8,0,0x154690,0x5b8,0x175800},{0x36d880,0x7c,0x8,0,0,0x40,0x16e150,0x4,0x152060},
    {0x36d880,0x7c,0x8,0,0,0x40,0x16e150,0x8e0,0x153140},{0x36d880,0x7c,0x10,0,0,0x8,0x152060,0xec,0x175b40},{0x36d880,0x7c,0x10,0,0,0x8,0x152060,0xf0,0x175b40},
    {0x36d880,0x94,0x10,0,0,0x4,0x152060,0xe4,0x152060},{0x36d880,0x94,0x10,0,0,0x8,0x152060,0x8,0x16f680},
    {0x36d880,0xf8,0x4,0,0,0x480,0x16efb0,0x48,0x16f060},{0x36d880,0xf8,0x4,0,0,0x480,0x16efb0,0xa34,0x175500},
    {0x36d880,0xf8,0x4,0,0,0x480,0x16efb0,0xc40,0x16f310},{0x36d880,0xf8,0x4,0,0,0x480,0x16efb0,0xc70,0x16f310},{0x36d880,0xf8,0x4,0,0,0x480,0x16efb0,0xcd0,0x16f310},
    {0x36d880,0xf8,0x4,0,0,0x484,0x16efb0,0x48,0x16f060},{0x36d880,0xf8,0x4,0,0,0x484,0x16efb0,0xa34,0x175500},{0x36d880,0xf8,0x4,0,0,0x484,0x16efb0,0xc44,0x16f310}};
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
    g_any=g_activeCount!=0;
}

// The record taken from guest RAM: copied, then the guest bytes poisoned.
void take(Runtime *rt,unsigned i,uint32_t block){
    Record &r=g_records[i];r.home=0;refresh();
    const uint32_t size=kFixed[i].size?(g_fixedSize?g_fixedSize:kFixed[i].size):blockSize(rt,block);uint8_t *guest=host(rt,block,size);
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
// The word a heap record's kept pointer holds: at anchorAt, or at field in the object anchorAt points at (read
// through the moved records: the holder is usually one).
uint32_t heldPointer(Runtime *rt,unsigned i){
    const Heap &h=kHeap[i];uint32_t w=gameWord(rt,h.anchorAt);
    const uint32_t fields[2]={h.field,h.then};
    for(int k=0;k<2 && fields[k];++k){
        const uint32_t holder=w&0x1fffffff;if(holder<0x100000 || holder>=0x2000000)return 0;
        w=gameWord(rt,holder+fields[k]);
        if(k==0 && h.cls){const uint32_t o=w&0x1fffffff;
            static uint32_t seen[kMax];const uint32_t cls=o>=0x100000 && o<0x2000000?gameWord(rt,o):0;
            if(VP2S_ENV("VP2S_DECOMP_MOVED_TRACE") && seen[i]!=(o^cls)){seen[i]=o^cls;
                std::fprintf(stderr,"[vp2s:moved] %s holder %08x object %08x class %08x\n",g_records[i].name,holder,o,cls);}
            if(o<0x100000 || o>=0x2000000 || cls!=h.cls)return 0;}
    }
    // A direct anchor with a class: the object itself must hold it (the shop's 0x48eee0 is mod003 .bss).
    if(!h.field && h.cls){const uint32_t o=w&0x1fffffff;if(o<0x100000 || o>=0x2000000 || gameWord(rt,o)!=h.cls)return 0;}
    if(h.deep){const uint32_t o=w&0x1fffffff;if(o<0x100000 || o>=0x2000000 || gameWord(rt,o)!=h.mid)return 0;
        w=gameWord(rt,o+h.deep);}
    if(h.last==kAnyClass){const uint32_t o=w&0x1fffffff;if(o<0x100000 || o>=0x2000000)return 0;
        const uint32_t cls=gameWord(rt,o);if(cls<0x100000 || cls>=0x200000 || (cls&3))return 0;}
    else if(h.last){const uint32_t o=w&0x1fffffff;if(o<0x100000 || o>=0x2000000 || gameWord(rt,o)!=h.last)return 0;}
    if(h.tail){const uint32_t o=w&0x1fffffff;if(o<0x100000 || o>=0x2000000)return 0;w=gameWord(rt,o+(h.tail&~kAt0));
        const uint32_t t=w&0x1fffffff;if(t<0x100000 || t>=0x2000000 || gameWord(rt,t)!=h.tailCls)return 0;}
    return w;
}
// A heap record let go because its object was deleted while the kept pointer still held it (the battle entry deletes
// the field manager's +7c object with its sub-heap and leaves +7c as it was): that pointer is stale, and the chunk at
// that address soon holds another object (a battle object of 0x630 bytes, which the battle code reads). Not taken again
// until the pointer changes, or an overlay's record is taken anew (the field set up again).
uint32_t g_stale[kMax];
uint32_t heapPointer(Runtime *rt,unsigned i){
    const uint32_t w=heldPointer(rt,i);
    if(g_stale[i]){if((w&0x1fffffff)==g_stale[i])return 0;g_stale[i]=0;}
    return w;
}
void markStale(Runtime *rt,unsigned i){
    if(kHeap[i].anchorAt && (heldPointer(rt,i)&0x1fffffff)==g_records[i].home)g_stale[i]=g_records[i].home;
}
uint32_t g_heapSize[kMax];   // a heap record's chunk header when taken (size, tag, next folded): see chunkWord
uint32_t chunkWord(Runtime *rt,uint32_t home,uint32_t size){
    // The chunk header blockSize found (size with the header at its first word, the allocator's tag, the next chunk):
    // all three folded, so a free that keeps the size (and changes the tag or the link) reads as a different chunk.
    for(uint32_t back=0x20;back<=0x60;back+=0x10)
        if(guestWord(rt,home-back)==size+back){
            const uint32_t v=(size+back)^(guestWord(rt,home-back+4)*0x9e3779b1u)^(guestWord(rt,home-back+8)*0x85ebca6bu);
            return v?v:1;
        }
    return 0;
}
// Whether an overlay's record is in place in guest RAM (always for the others).
bool resident(Runtime *rt,unsigned i,uint32_t home){
    if(kHeap[i].anchorAt)
        return (heapPointer(rt,i)&0x1fffffff)==home && chunkWord(rt,home,g_records[i].size)==g_heapSize[i];
    const Bound &b=kBound[i];
    return !b.guardAt || (guestWord(rt,b.guardAt)==b.guardWord && (guestWord(rt,b.anchorAt)&0x1fffffff)==home);
}
uint64_t g_letGo=0;
// An overlay's record whose overlay is gone: dropped (the guest bytes are the new overlay's).
bool traceMoves(){static const bool on=VP2S_ENV("VP2S_DECOMP_MOVED_TRACE")!=nullptr;return on;}
void traceHeap(Runtime *rt,const char *what,unsigned i,uint32_t home){
    if(!traceMoves() || !kHeap[i].anchorAt)return;
    std::fprintf(stderr,"[vp2s:moved] %s %s %06x size %x anchor %08x header %08x %08x %08x\n",what,g_records[i].name,home,
        g_records[i].size,heapPointer(rt,i),guestWord(rt,home-0x20),guestWord(rt,home-0x1c),guestWord(rt,home-0x18));
}
// While a record is moved its guest bytes are poison and nothing writes there (a missed reader's write is the in-place
// proof's to find). A heap record's home with any other byte is someone else's: the game freed the object and the
// allocator, or a new object of the same size (the chunk header then reads the same), wrote there. The render camera:
// replaced in a battle, its chunk freed and split within the frame, the header the same.
bool untouched(Runtime *rt,unsigned i){
    const Record &r=g_records[i];
    const uint8_t *guest=host(rt,r.home,r.size);
    if(!guest)return false;
    const uint8_t p=poisonOf(i);
    for(uint32_t k=0;k<r.size;++k)if(guest[k]!=p)return false;
    return true;
}
// `moved`: the record is out of RAM now (its home poison), not just put back for a guest call.
bool gone(Runtime *rt,unsigned i,bool moved){
    Record &r=g_records[i];
    if(!r.home)return false;
    if(kHeap[i].anchorAt && moved && !untouched(rt,i)){traceHeap(rt,"let go (home written)",i,r.home);markStale(rt,i);
        // The bytes the game did not write since are the object's last ones in the original's RAM (freed memory keeps
        // them; an object carved from the chunk may read a field it never set): put back where the home is poison.
        if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
        if(traceMoves())if(const uint8_t *g=host(rt,r.home,r.size)){
            for(uint32_t k=0;k<r.size;k+=4)if(g[k]!=poisonOf(i)||g[k+1]!=poisonOf(i)||g[k+2]!=poisonOf(i)||g[k+3]!=poisonOf(i)){
                uint32_t w;std::memcpy(&w,g+k,4);std::fprintf(stderr,"[vp2s:moved]   +%03x %08x\n",k,w);}}r.home=0;++g_letGo;refresh();return true;}
    if(resident(rt,i,r.home))return false;
    const bool same=kHeap[i].anchorAt && chunkWord(rt,r.home,r.size)==g_heapSize[i];
    traceHeap(rt,same?"let go (written back)":"let go (dropped)",i,r.home);
    if(kHeap[i].anchorAt && !same)markStale(rt,i);
    // A heap record whose chunk is still the one taken and whose home nothing wrote (its pointer went away, the object
    // did not: the field manager holding it was let go): written back first. A changed chunk is dropped.
    // Not after a guest call (!moved, takeBack): then the RAM copy is the live one (the call wrote it; the camp step
    // sets the menu's +172 inside a scope that also clears its pointer), and writing the native bytes back lost those
    // writes.
    // Wide: whoever took the home over (the allocator, a new object's owner, the copy that loads another overlay there)
    // wrote the native copy: always written back, but for what the port itself wrote in RAM (no longer poison).
    if(kWide && moved){
        if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
    }else if(same && moved && untouched(rt,i))
        if(uint8_t *guest=host(rt,r.home,r.size))std::memcpy(guest,r.bytes,r.size);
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
    for(unsigned i=0;i<kMax;++i)if(kHeap[i].anchorAt && g_records[i].home && !untouched(rt,i))return g_records[i].name;
    return nullptr;
}
bool nativeLibrary(uint32_t target,const R5900Context *ctx){
    if(!g_any || !memoryLibrary(target))return false;
    const uint32_t a0=ctx->r[4].uw[0],a1=ctx->r[5].uw[0],n=ctx->r[6].uw[0];
    if(!n || n>0x2000000u)return false;
    const bool to=within(a0,n)!=nullptr,toOther=!to && touches(a0,n);
    if(target==0x132e40)return to;   // memset: the destination only
    const bool from=within(a1,n)!=nullptr,fromOther=!from && touches(a1,n);
    return (to || from) && !toOther && !fromOther;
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

// Owners of moved heap objects: the field manager's two sub-heaps (+74 / +78, never moved themselves) keep a child list
// that holds objects the records took (the +7c object is one); their destructor (main 118bc0) deletes each child from
// guest code. A guest call with one of them in a0 opens a scope like a record's address does, so the children are in
// RAM for it and the scope's close lets the deleted ones go. Read at each frame's pass.
uint32_t g_owners[2]={0,0};
bool argumentsPoint(const R5900Context *ctx){
    {const uint32_t a=ramAddress(ctx->r[4].uw[0]);if(a && (a==g_owners[0] || a==g_owners[1]))return true;}
    // a0-a3 only: t0-t3 often hold a caller's leftovers (435a90, the field's long-running process, was entered with
    // t3 = the general record and kept the records suspended for 81% of the frames). A callee that does take a record
    // pointer in t0-t3 reads the poison, which the in-place proof shows.
    static const bool withT=VP2S_ENV("VP2S_DECOMP_SCOPE_T")!=nullptr;   // a debug switch: t0-t3 count too
    for(int r=4;r<(withT?12:8);++r){
        if(within(ctx->r[r].uw[0],1))return true;
    }
    return false;
}

// While a scope is open the records are back in guest RAM and not moved: every access, decompiled code's included,
// reaches the one copy there (a decompiled callee writing the native bytes while guest code had the guest copy lost
// its writes). Scopes nest (a decompiled callee calls on with the pointer): the outermost one puts the records back
// and takes them again.
void pass(Runtime *rt);   // the frame's takes and let-gos (below)
// Closes the scopes a longjmp left open, when the host stack at `here` is above the outermost one.
void dropDeadScopes(Runtime *rt,uintptr_t here){
    if(!g_depth || here<=g_scopeAt)return;
    g_depth=0;g_scopeAt=0;++g_deadScopes;
    for(unsigned i=0;i<kMax;++i)g_records[i].home=g_suspended[i];
    refresh();
    reclaim(rt);
}
GuestCallScope::GuestCallScope(Runtime *r):rt(r),active(g_any){
    if(active)dropDeadScopes(rt,reinterpret_cast<uintptr_t>(this));
    if(active && !g_depth++){
        g_scopeAt=reinterpret_cast<uintptr_t>(this);
        materialize(rt);
        for(unsigned i=0;i<kMax;++i){g_suspended[i]=g_records[i].home;g_records[i].home=0;}
        refresh();
    }
}
GuestCallScope::GuestCallScope(Runtime *r,const R5900Context *ctx,uint32_t target)
    // A decompiled callee needs no scope: it reads the native copy, and its own guest calls open theirs (the roster
    // builder 2f8770, entered with the roster in a0, kept every record un-moved for half the New Game frames).
    // Nor does a recompiled one when it sees the records too (kWide): only the port's native replacements do then.
    :rt(r),active(g_any && argumentsPoint(ctx) && !nativeLibrary(target,ctx) && !runsDecompiled(r,target)
        && (!kWide || (r->functions.override(target) && !isDecompiled(target)))){
    if(!active)return;
    if(!memoryLibrary(target) && !isDecompiled(target))++g_calls[target];
    static const bool trace=VP2S_ENV("VP2S_DECOMP_MOVED_TRACE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:moved] call %06x ra %06x a0 %08x a1 %08x a2 %08x a3 %08x\n",target,
        ctx->r[31].uw[0],ctx->r[4].uw[0],ctx->r[5].uw[0],ctx->r[6].uw[0],ctx->r[7].uw[0]);
    dropDeadScopes(rt,reinterpret_cast<uintptr_t>(this));
    if(g_depth++)return;
    g_scopeAt=reinterpret_cast<uintptr_t>(this);
    g_outer=target;g_outerRa=ctx->r[31].uw[0];for(int k=0;k<8;++k)g_outerRegs[k]=ctx->r[4+k].uw[0];
    materialize(rt);
    for(unsigned i=0;i<kMax;++i){g_suspended[i]=g_records[i].home;g_records[i].home=0;}
    refresh();
}
GuestCallScope::~GuestCallScope(){
    if(!active || !g_depth || --g_depth)return;   // (!g_depth: closed by hand, dropDeadScopes)
    g_scopeAt=0;
    for(unsigned i=0;i<kMax;++i)g_records[i].home=g_suspended[i];
    refresh();
    reclaim(rt);
    if(g_passPending)pass(rt);   // a frame ended inside: its pass now
}

void materialize(Runtime *rt){for(unsigned i=0;i<kMax;++i)putBack(rt,i);}
void reclaim(Runtime *rt){for(unsigned i=0;i<kMax;++i)takeBack(rt,i);}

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
    for(int k=0;k<2;++k)g_owners[k]=g_records[6].home?ramAddress(gameWord(rt,0x48e244+4*k)):0;
    // Every heap record let go first, then the takes: the game moves an object from one kept pointer to another (the
    // victory objects: the +1000 one goes to +ffc), and the record of the new pointer, earlier in the table, took the
    // home while the old record still held it, its bytes the old record's poison (2bf2e0 then read 0xfefefefe links).
    for(unsigned i=0;i<kMax;++i)if(kHeap[i].anchorAt)gone(rt,i,true);
    for(unsigned i=0;i<kMax;++i){
        // A debug switch: only these records move (bit i = g_records[i], a hex number of any length).
        static const std::array<bool,kMax> mask=[]{std::array<bool,kMax> m;m.fill(true);
            if(const char *e=VP2S_ENV("VP2S_DECOMP_MOVE_MASK")){m.fill(false);std::string x(e);if(x.rfind("0x",0)==0)x=x.substr(2);
                for(unsigned bit=0;bit<4*x.size() && bit<kMax;++bit){const char c=x[x.size()-1-bit/4];
                    const unsigned v=c>='a'?c-'a'+10:c>='A'?c-'A'+10:c-'0';m[bit]=v>>(bit%4)&1;}}
            return m;}();
        if(!mask[i])continue;
        // A slot that names nothing (no fixed home, block id, overlay or kept pointer: record 34, the field manager's
        // +7c sub-heap, which stays in RAM) is never taken; blockWithId(0) took an unrelated block.
        if(!kFixed[i].home && !kIds[i] && !kBound[i].guardAt && !kHeap[i].anchorAt)continue;
        uint32_t block=(kFixed[i].home?kFixed[i].home:blockWithId(rt,kIds[i]))&0x1fffffff;
        // A debug switch: VP2S_DECOMP_FIXED_RANGE=<lo>-<hi> (hex) moves that part of the fixed record instead.
        static const std::pair<uint32_t,uint32_t> part=[]{std::pair<uint32_t,uint32_t> r{0,0};
            if(const char *v=VP2S_ENV("VP2S_DECOMP_FIXED_RANGE")){char *e=nullptr;r.first=uint32_t(std::strtoul(v,&e,16));
                if(e && *e=='-')r.second=uint32_t(std::strtoul(e+1,nullptr,16));}return r;}();
        if(kFixed[i].home && part.second>part.first){block=part.first;g_fixedSize=part.second-part.first;}
        Record &r=g_records[i];
        if(kHeap[i].anchorAt){   // a heap record: taken while the kept pointer holds it
            gone(rt,i,true);
            const uint32_t object=heapPointer(rt,i)&0x1fffffff;
            // Never a home another record holds (taken next pass, once that one lets it go).
            if(!r.home && object>=0x100000 && object<0x2000000 && blockSize(rt,object) && !touches(object,blockSize(rt,object))){
                take(rt,i,object);g_heapSize[i]=chunkWord(rt,object,r.size);traceHeap(rt,"take",i,object);
                if(!g_heapSize[i]){r.home=0;refresh();}
            }
            continue;
        }
        if(kBound[i].guardAt){   // an overlay's record: taken while its overlay is resident and set up
            gone(rt,i,true);
            if(!r.home && resident(rt,i,block)){take(rt,i,block);std::memset(g_stale,0,sizeof g_stale);}
            continue;
        }
        if(block==r.home)continue;
        // The game let the block go, or made another (the late story events swap the save record's block): its last bytes
        // stay in the freed memory, as in the original, but for what was written there since.
        if(r.home){if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
            r.home=0;refresh();}
        if(block)take(rt,i,block);
    }
}

void overwritten(Runtime *rt,uint32_t address,uint32_t n){
    if(!g_any || !n)return;
    const uint32_t a=ramAddress(address);
    for(unsigned i=0;i<kMax;++i){
        Record &r=g_records[i];
        if((kBound[i].guardAt || kHeap[i].anchorAt) && r.home && a<r.home+r.size && a+n>r.home){
            traceHeap(rt,"overwritten",i,r.home);
            // Wide: the rest of the chunk may be other objects' by now, their bytes in the native copy.
            if(kWide)if(uint8_t *g=host(rt,r.home,r.size))for(uint32_t k=0;k<r.size;++k)if(g[k]==poisonOf(i))g[k]=r.bytes[k];
            r.home=0;++g_letGo;refresh();}
    }
}

bool writeInPlace(Runtime *rt,const char *path){
    // Always with the move on: a dump taken inside a guest-call scope finds the records at home already (none moved
    // just then), and the file must still be there for the proof.
    if(!g_on)return false;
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
