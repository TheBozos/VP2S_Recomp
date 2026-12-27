// The parts of a map file on another language's disc (native_language_parts.h, issue #30).
#include "native_language_parts.h"

#include <cstdio>

using namespace vp2s;
static int failures=0;
static void check(bool ok,const char *what){if(!ok){std::printf("FAIL %s\n",what);++failures;}}
static std::array<uint32_t,16> head(uint32_t entries,uint32_t first,uint32_t tag){
    std::array<uint32_t,16> w{0,entries,first,0};for(uint32_t i=4;i<16;++i)w[i]=tag+i;return w;}

int main(){
    // A last part without chains after shorter text: 0x157158 -> 0x157046 ends in the same sector, so the part does not
    // move. The guess from the text's end is one sector early (map 93 in Portuguese: the orb's block read as garbage).
    PartLayout usa{0x17a800,{{0x100,0x157140}},{{0x157800,head(1,0x20,0x1000)}}},pt{0x17a800,{{0x100,0x15702e}},{{0x157800,head(1,0x20,0x1000)}}};
    auto p=placeParts(usa,pt,{{0x157800,0x22ca0}},{0x157000});
    check(p.size()==1 && p[0].offset==0x157800 && p[0].bytes==0x22ca0,"a last part keeps its start and byte count");

    // Longer text moves every part; heads alike in their first 16 bytes are told apart by the rest.
    PartLayout u2{0x10000,{{0x1100,0x2ff0},{0x4100,0x5000}},{{0x1000,head(1,0x20,0x10)},{0x4000,head(1,0x20,0x20)}}};
    PartLayout o2{0x11000,{{0x1900,0x3800},{0x5100,0x6000}},{{0x1800,head(1,0x20,0x10)},{0x5000,head(1,0x20,0x20)}}};
    p=placeParts(u2,o2,{{0x1000,0x2000},{0x4000,0x1010}},{0x5000,0x1800});
    check(p[0].offset==0x1800 && p[1].offset==0x5000,"parts found by their heads, not by the guess");
    check(p[0].bytes==0x2010 && p[1].bytes==0x1010,"a part ends as far after its last chain as on the USA disc");

    // Chains that would run into the next part leave the byte count alone; a part without a head keeps the guess.
    PartLayout o3=o2;o3.chains[0].second=0x5800;
    check(placeParts(u2,o3,{{0x1000,0x2000},{0x4000,0x1010}},{0x1800,0x5000})[0].bytes==0x2000,"no part runs into the next");
    p=placeParts(u2,o2,{{0x8000,0x10}},{0x8800});
    check(p[0].offset==0x8800 && p[0].bytes==0x10,"no head: the guess and the USA byte count");
    std::printf("language parts: %s\n",failures?"FAILED":"ok");
    return failures?1:0;
}
