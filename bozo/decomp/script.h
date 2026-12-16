// The event script interpreter (mod003): its object, its fetch layout, and the story flags and variables. Views over
// guest RAM (decomp/guest.h).
#pragma once

#include "decomp/game_data.h"
#include "decomp/guest.h"

namespace vp2s::decomp {

// An interpreter object (0x608 bytes; the map's at the field manager's +28, the common one at 58c660).
// The step 3ee150 fetches at 3ee288 (`lw s1, 0(a1)`) the instruction at blob + 0x20 + 4 * pc; +604 is then a1 + 4
// (the handler's arguments). A handler that returns 1 advances +18 by 1 + the instruction's count (its low byte).
// An instruction: (op << 8) | count, then count argument words.
//   +18 the script pc (words)   +184 bits (variables 5000-5fff)   +194 variables 1000-1fff   +424 the condition
//   +428 / +42c variables 0-fff (var0, var1)   +600 the script blob   +604 the arguments pointer
// Variables 2000-4fff are story flags (StoryBlock); 3ed6a0 reads every kind.
struct Interpreter : View {
    using View::View;
    static constexpr uint32_t kSize=0x608,kFetchSite=0x3ee288;
    static constexpr uint32_t kPc=0x18,kBits=0x184,kVariables=0x194,kCondition=0x424,kVar0=0x428,kVar1=0x42c,kBlob=0x600,kArgs=0x604;
    static constexpr uint32_t kBlobCode=0x20;   // the blob's first instruction word
    uint32_t pc()const{return word(kPc);}
    uint32_t blob()const{return word(kBlob);}
    uint32_t args()const{return word(kArgs);}
    // The address of instruction `pc` of the blob (32-bit wrap, as the step's addu).
    uint32_t instructionAt(uint32_t scriptPc)const{return blob()+kBlobCode+4*scriptPc;}
    // The pc that puts the fetch at `address` (word aligned with the blob, else the result does not reach it).
    uint32_t pcFor(uint32_t address)const{return (address-blob()-kBlobCode)/4;}
};

// The story block (block id 3 of the block table): story flags 2000-4fff as bits at +4 + (n - 0x2000) / 8, story words
// below +0x600.
struct StoryBlock : View {
    using View::View;
    static constexpr uint32_t kFlags=0x4,kFirstFlag=0x2000,kLastFlag=0x4fff,kWords=0x600;
    static StoryBlock of(Runtime *rt){return StoryBlock(rt,blockWithId(rt,kStoryBlock));}
    bool flag(uint32_t n)const{const uint32_t bit=n-kFirstFlag;return get<uint8_t>(kFlags+bit/8)&(1u<<(bit&7));}
    void setFlag(uint32_t n)const{const uint32_t bit=n-kFirstFlag;set<uint8_t>(kFlags+bit/8,uint8_t(get<uint8_t>(kFlags+bit/8)|(1u<<(bit&7))));}
};

}
