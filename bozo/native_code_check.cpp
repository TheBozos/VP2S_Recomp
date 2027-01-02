#include "decomp/guest_bytes.h"
#include "native_code_check.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
namespace vp2s {
namespace {
struct Loop{
    uint32_t pc,word;
    int state,index,pointer,counter,end;   // registers
    int polyRegister;int32_t polyStack;     // the polynomial: a register, else a word at SP + polyStack
    uint32_t bias;                          // the byte's address: pointer - bias
};
// 4319a0 / 431b58: `lui at, 0xffaa` (lbu at s3 + 0xffaa0000 + 0x4d00); 3ad560: `lui at, 0xfe9f` (s5 + 0xfe9f0000 + 0x5c0).
constexpr Loop kLoops[]={
    {0x4319a0,0x3c01ffaa,20,18,19,6,30,-1,0xb0,0x55b300},
    {0x431b58,0x3c01ffaa,20,18,19,6,30,-1,0xa0,0x55b300},
    {0x3ad560,0x3c01fe9f,22,18,21,2,20,19,0,0x160fa40},
};
constexpr int32_t kYield=0x12001;   // the count at which the loop yields, then starts it again from 0
struct Table{uint32_t poly=0;bool made=false;std::array<uint32_t,256> t{};};
const std::array<uint32_t,256> &table(uint32_t poly){
    static std::array<Table,8> tables;static unsigned next=0;
    for(auto &t:tables)if(t.made && t.poly==poly)return t.t;
    auto &t=tables[next++%tables.size()];t.poly=poly;t.made=true;
    for(uint32_t i=0;i<256;++i){uint32_t s=i<<24;for(int b=0;b<8;++b)s=s&0x80000000u?(s<<1)^poly:s<<1;t.t[i]=s;}
    return t.t;
}
int32_t lo(const R5900Context *c,int r){return int32_t(c->r[r].uw[0]);}
void set(R5900Context *c,int r,int32_t v){c->r[r].sd[0]=int64_t(v);}
}
uint32_t codeCheckCrcBits(uint32_t state,uint32_t poly,const uint8_t *bytes,size_t count){
    for(size_t i=0;i<count;++i){state^=uint32_t(bytes[i])<<24;for(int b=0;b<8;++b)state=state&0x80000000u?(state<<1)^poly:state<<1;}
    return state;
}
// The cheat flag (issue #10): bit 1 of byte +8 of the record at *(*(36d880) + 8c), inside the saved game data. Only
// mod028's code checks set it (3ad640 after the main code's CRC, 431cb8 after the others; both `sb v0, 8(a1)`), and
// only mod028 reads it (3c019c `lbu v1, 8(v1)`, 3d2644 `lbu v0, 8(a1)`: set, they take the penalty paths). The flag is
// never set here, and is cleared where it is read, so a save flagged elsewhere (PS2, PCSX2) is clean once saved again.
std::optional<bool> nativeCheatFlagInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    struct Site{uint32_t pc,word;int base;bool store;};
    static constexpr Site kSites[]={{0x3ad640,0xa0a20008,5,true},{0x431cb8,0xa0a20008,5,true},{0x3c019c,0x90630008,3,false},{0x3d2644,0x90a20008,5,false}};
    const Site *site=nullptr;for(const auto &s:kSites)if(s.pc==pc)site=&s;
    if(!site)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native cheat flag site has no CPU record");
    const auto *at=guestBytes(rt,pc,4);uint32_t word=0;if(!at)return false;std::memcpy(&word,at,4);
    if(word!=site->word)return false;   // another overlay's code
    auto *flags=static_cast<uint8_t *>(guestBytes(rt,c->r[site->base].uw[0]+8,1));if(!flags)return false;
    static const bool trace=std::getenv("VP2S_CODE_CHECK_TRACE")!=nullptr;
    if(site->store){
        if(trace && (c->r[2].uw[0]&2))std::fprintf(stderr,"[vp2s:code-check] %06x: cheat flag not set\n",unsigned(pc));
        *flags=uint8_t(c->r[2].uw[0]&~2u);return true;}
    if(trace && (*flags&2))std::fprintf(stderr,"[vp2s:code-check] %06x: cheat flag cleared\n",unsigned(pc));
    *flags&=uint8_t(~2u);return false;   // the load runs as compiled, on the cleared byte
}
// The over-level stall (issue #22): early in the story (bit 7 of the save record's byte +7b clear), 397a50 looks each frame
// for a party member at level 17 or more (the record's byte +12e, xor b9), takes it for a cheat, and on a random draw below
// 0x3701 of 0x10000 calls FlushCache 0xa64fca times: 1-3 frames a second. Extra fights (or the EXP cheat) reach that level
// honestly. 397c84 is `andi v0, v0, 0xffff` on the draw: the draw is still made (the random sequence is the game's), and
// always counts as one with no stall.
std::optional<bool> nativeOverLevelStallInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x397c84)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native over-level stall site has no CPU record");
    const auto *at=guestBytes(rt,pc,4);uint32_t word=0;if(!at)return false;std::memcpy(&word,at,4);
    if(word!=0x3042ffffu)return false;   // another overlay's code
    static const bool trace=std::getenv("VP2S_CODE_CHECK_TRACE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:code-check] 397c84: over-level draw %04x, no stall\n",unsigned(c->r[2].uw[0]&0xffffu));
    c->r[2].ud[0]=0xffff;return true;
}
// The disc check's countdown (issue #30): a map file holds checksums of the disc's executable, and where they do not match
// (a fan translation's own executable) the map's script sets the word *(35ebd8), 423940; a failed code check after a victory
// sets it too, 431c54. The field's three loops count it down once a frame and spin for ever at 0: some 300 frames after the
// map loads the game stops on a still picture. buildText (native_language.cpp) lays the USA checksums in where it finds them,
// which misses some discs. Each loop's first load of the count clears it, so a state saved while it runs goes on too.
std::optional<bool> nativeDiscCheckInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    struct Site{uint32_t pc,word;int base;};
    static constexpr Site kSites[]={{0x383fe8,0x8c620000,3},{0x3d935c,0x8c620000,3},{0x427e40,0x8c830000,4}};
    const Site *site=nullptr;for(const auto &s:kSites)if(s.pc==pc)site=&s;
    if(!site)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native disc check site has no CPU record");
    const auto *at=rt->memory.hostPointer(pc,4);uint32_t word=0;if(!at)return false;std::memcpy(&word,at,4);
    if(word!=site->word)return false;   // another overlay's code
    auto *count=rt->memory.hostPointer(c->r[site->base].uw[0],4);if(!count)return false;
    uint32_t left=0;std::memcpy(&left,count,4);
    if(left){std::fprintf(stderr,"[vp2s:code-check] the disc check's countdown (%u) taken off\n",unsigned(left));
        left=0;std::memcpy(count,&left,4);}
    return false;   // the load runs as compiled, on 0
}
std::optional<bool> nativeCodeCheckInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(auto disc=nativeDiscCheckInstruction(c,rt,pc))return disc;
    if(auto flag=nativeCheatFlagInstruction(c,rt,pc))return flag;
    if(auto stall=nativeOverLevelStallInstruction(c,rt,pc))return stall;
    const Loop *loop=nullptr;for(const auto &l:kLoops)if(l.pc==pc)loop=&l;
    if(!loop)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native code check site has no CPU record");
    const auto *at=guestBytes(rt,pc,4);uint32_t word=0;if(!at)return false;std::memcpy(&word,at,4);
    if(word!=loop->word)return false;   // another overlay's code
    const int32_t index=lo(c,loop->index),end=lo(c,loop->end),counter=lo(c,loop->counter);
    // All the bytes but the last before the end, and none that reach the yield: the loop does that byte as compiled.
    const int64_t take=std::min<int64_t>(int64_t(end)-index-1,int64_t(kYield-1)-counter);
    if(take<=0)return false;
    uint32_t poly=0;
    if(loop->polyRegister>=0)poly=c->r[loop->polyRegister].uw[0];
    else{const auto *p=guestBytes(rt,c->r[29].uw[0]+uint32_t(loop->polyStack),4);if(!p)return false;std::memcpy(&poly,p,4);}
    const uint32_t from=c->r[loop->pointer].uw[0]-loop->bias;
    const auto *bytes=guestBytes(rt,from,uint32_t(take));if(!bytes)return false;
    const auto &t=table(poly);uint32_t state=c->r[loop->state].uw[0];
    for(int64_t i=0;i<take;++i)state=(state<<8)^t[(state>>24)^bytes[i]];
    // VP2S_CODE_CHECK_TRACE=1: at the last chunk, the check's result (with the byte the loop still does) and the header's
    // words, to see the game's verdict (4319a0: +18; 431b58: +14; 3ad560: the word for the polynomial picked, s7 + s1 + 10).
    static const bool trace=std::getenv("VP2S_CODE_CHECK_TRACE")!=nullptr;
    if(trace && index+take==end-1){
        const auto *last=guestBytes(rt,from+uint32_t(take),1);const uint32_t done=last?~((state<<8)^t[(state>>24)^*last]):0;
        uint32_t expected=0;const uint32_t at=pc==0x3ad560?c->r[23].uw[0]+c->r[17].uw[0]+0x10:c->r[21].uw[0]+(pc==0x4319a0?0x18:0x14);
        if(const auto *e=guestBytes(rt,at,4))std::memcpy(&expected,e,4);
        std::fprintf(stderr,"[vp2s:code-check] %06x: %d bytes from %06x, poly %08x, CRC %08x, expected %08x%s\n",unsigned(pc),int(end),unsigned(from-uint32_t(index)),unsigned(poly),unsigned(done),unsigned(expected),done==expected?"":" MISMATCH");}
    set(c,loop->state,int32_t(state));set(c,loop->index,int32_t(index+take));
    set(c,loop->pointer,int32_t(c->r[loop->pointer].uw[0]+uint32_t(take)));set(c,loop->counter,int32_t(counter+take));
    return false;
}
}
