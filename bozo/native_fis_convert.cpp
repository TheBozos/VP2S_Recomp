#include "native_fis_convert.h"
#include <algorithm>
#include <cstring>
// The GS stores a picture in pages of 2048 words, swizzled in blocks and columns; VP2 keeps many 4- and 8-bit textures
// as the CT32 picture of that memory (info flag 0x2000). These tables are the GS layout, measured against the offline
// converter port/vp2s_texconv (which used the comparison GS's memory code): byte for byte equal on the French place
// cards (disc file 654). They only reorder the file's own bytes: no GS state, no emulation.
namespace vp2s {
namespace {
constexpr uint8_t kBlock32[4][8]={
    {0,1,4,5,16,17,20,21},
    {2,3,6,7,18,19,22,23},
    {8,9,12,13,24,25,28,29},
    {10,11,14,15,26,27,30,31}};
constexpr uint8_t kColumn32[8][8]={
    {0,1,4,5,8,9,12,13},
    {2,3,6,7,10,11,14,15},
    {16,17,20,21,24,25,28,29},
    {18,19,22,23,26,27,30,31},
    {32,33,36,37,40,41,44,45},
    {34,35,38,39,42,43,46,47},
    {48,49,52,53,56,57,60,61},
    {50,51,54,55,58,59,62,63}};
constexpr uint8_t kColumn8[16][16]={
    {0,4,16,20,32,36,48,52,2,6,18,22,34,38,50,54},
    {8,12,24,28,40,44,56,60,10,14,26,30,42,46,58,62},
    {33,37,49,53,1,5,17,21,35,39,51,55,3,7,19,23},
    {41,45,57,61,9,13,25,29,43,47,59,63,11,15,27,31},
    {96,100,112,116,64,68,80,84,98,102,114,118,66,70,82,86},
    {104,108,120,124,72,76,88,92,106,110,122,126,74,78,90,94},
    {65,69,81,85,97,101,113,117,67,71,83,87,99,103,115,119},
    {73,77,89,93,105,109,121,125,75,79,91,95,107,111,123,127},
    {128,132,144,148,160,164,176,180,130,134,146,150,162,166,178,182},
    {136,140,152,156,168,172,184,188,138,142,154,158,170,174,186,190},
    {161,165,177,181,129,133,145,149,163,167,179,183,131,135,147,151},
    {169,173,185,189,137,141,153,157,171,175,187,191,139,143,155,159},
    {224,228,240,244,192,196,208,212,226,230,242,246,194,198,210,214},
    {232,236,248,252,200,204,216,220,234,238,250,254,202,206,218,222},
    {193,197,209,213,225,229,241,245,195,199,211,215,227,231,243,247},
    {201,205,217,221,233,237,249,253,203,207,219,223,235,239,251,255}};
constexpr uint16_t kColumn4[16][32]={
    {0,8,32,40,64,72,96,104,2,10,34,42,66,74,98,106,4,12,36,44,68,76,100,108,6,14,38,46,70,78,102,110},
    {16,24,48,56,80,88,112,120,18,26,50,58,82,90,114,122,20,28,52,60,84,92,116,124,22,30,54,62,86,94,118,126},
    {65,73,97,105,1,9,33,41,67,75,99,107,3,11,35,43,69,77,101,109,5,13,37,45,71,79,103,111,7,15,39,47},
    {81,89,113,121,17,25,49,57,83,91,115,123,19,27,51,59,85,93,117,125,21,29,53,61,87,95,119,127,23,31,55,63},
    {192,200,224,232,128,136,160,168,194,202,226,234,130,138,162,170,196,204,228,236,132,140,164,172,198,206,230,238,134,142,166,174},
    {208,216,240,248,144,152,176,184,210,218,242,250,146,154,178,186,212,220,244,252,148,156,180,188,214,222,246,254,150,158,182,190},
    {129,137,161,169,193,201,225,233,131,139,163,171,195,203,227,235,133,141,165,173,197,205,229,237,135,143,167,175,199,207,231,239},
    {145,153,177,185,209,217,241,249,147,155,179,187,211,219,243,251,149,157,181,189,213,221,245,253,151,159,183,191,215,223,247,255},
    {256,264,288,296,320,328,352,360,258,266,290,298,322,330,354,362,260,268,292,300,324,332,356,364,262,270,294,302,326,334,358,366},
    {272,280,304,312,336,344,368,376,274,282,306,314,338,346,370,378,276,284,308,316,340,348,372,380,278,286,310,318,342,350,374,382},
    {321,329,353,361,257,265,289,297,323,331,355,363,259,267,291,299,325,333,357,365,261,269,293,301,327,335,359,367,263,271,295,303},
    {337,345,369,377,273,281,305,313,339,347,371,379,275,283,307,315,341,349,373,381,277,285,309,317,343,351,375,383,279,287,311,319},
    {448,456,480,488,384,392,416,424,450,458,482,490,386,394,418,426,452,460,484,492,388,396,420,428,454,462,486,494,390,398,422,430},
    {464,472,496,504,400,408,432,440,466,474,498,506,402,410,434,442,468,476,500,508,404,412,436,444,470,478,502,510,406,414,438,446},
    {385,393,417,425,449,457,481,489,387,395,419,427,451,459,483,491,389,397,421,429,453,461,485,493,391,399,423,431,455,463,487,495},
    {401,409,433,441,465,473,497,505,403,411,435,443,467,475,499,507,405,413,437,445,469,477,501,509,407,415,439,447,471,479,503,511}};
constexpr uint8_t kBlock4[8][4]={
    {0,2,8,10},
    {1,3,9,11},
    {4,6,12,14},
    {5,7,13,15},
    {16,18,24,26},
    {17,19,25,27},
    {20,22,28,30},
    {21,23,29,31}};
// Word address of (x, y) in a CT32 buffer `bw` pages of 64 wide.
uint32_t word32(uint32_t x,uint32_t y,uint32_t bw){
    return ((y/32)*bw+x/64)*2048+kBlock32[(y%32)/8][(x%64)/8]*64+kColumn32[y%8][x%8];}
// Byte address of an 8-bit texel (pages 128 x 64, buffer width in 64-pixel units: bw/2 pages a row).
uint32_t byte8(uint32_t x,uint32_t y,uint32_t bw){
    return ((y/64)*(bw/2)+x/128)*8192+kBlock32[(y%64)/16][(x%128)/16]*256+kColumn8[y%16][x%16];}
// Nibble address of a 4-bit texel (pages 128 x 128).
uint32_t nibble4(uint32_t x,uint32_t y,uint32_t bw){
    return ((y/128)*(bw/2)+x/128)*16384+kBlock4[(y%128)/16][(x%128)/32]*512+kColumn4[y%16][x%32];}
template<class T>bool get(const uint8_t *d,size_t size,size_t at,T &v){if(at+sizeof(T)>size)return false;std::memcpy(&v,d+at,sizeof(T));return true;}
// A transfer packet (tools/vp2_textures.py block()): its A+D registers, then the IMAGE tag right after them or after
// a PATH2 packet's VIF codes.
struct Block{uint32_t format=0,bw=0,w=0,h=0;size_t data=0;bool ok=false;};
Block block(const uint8_t *d,size_t size,size_t at){
    Block b;uint64_t tag;if(!get(d,size,at,tag))return b;
    const uint32_t nloop=tag&0x7fff;uint64_t bitblt=0,trxreg=0;
    for(uint32_t k=0;k<nloop;++k){uint64_t value,address;
        if(!get(d,size,at+16+16*k,value) || !get(d,size,at+24+16*k,address))return b;
        if((address&0xff)==0x50)bitblt=value;else if((address&0xff)==0x52)trxreg=value;}
    size_t image=at+16+16*size_t(nloop);
    for(int step=0;step<3;++step){uint64_t lo;if(!get(d,size,image+16*step,lo))break;
        if(((lo>>58)&3)==2 && (lo&0x7fff)){image+=16*step;break;}}
    b.format=uint32_t(bitblt>>56)&0x3f;b.bw=uint32_t(bitblt>>48)&0x3f;b.w=uint32_t(trxreg&0xfff);b.h=uint32_t((trxreg>>32)&0xfff);b.data=image+16;
    uint64_t ilo;b.ok=get(d,size,b.data-16,ilo) && ((ilo>>58)&3)==2 && b.w && b.h;return b;
}
// The transfer packets after a texture header (tools/vp2_textures.py transfers()).
std::vector<std::pair<size_t,Block>> transfers(const uint8_t *d,size_t size,size_t at,size_t span){
    std::vector<std::pair<size_t,Block>> found;
    const size_t end=std::min(size>0x60?size-0x60:0,at+span);
    for(size_t p=at+16;p<end;){
        uint64_t lo,hi;get(d,size,p,lo);get(d,size,p+8,hi);
        if(((lo>>58)&3)==0 && ((lo>>60)&15)==1 && (hi&15)==0xe && (lo&0x7fff)>=4 && (lo&0x7fff)<=6){
            const auto b=block(d,size,p);uint64_t ilo=0;
            if(b.ok && get(d,size,b.data-16,ilo)){found.emplace_back(p,b);p=b.data+(ilo&0x7fff)*16;continue;}}
        p+=16;}
    return found;
}
uint32_t bitsPerPixel(uint32_t f){return f==0x01?24:f==0x02?16:f==0x13?8:f==0x14?4:32;}
}
std::optional<std::vector<uint8_t>> convertFisTexture(const uint8_t *d,size_t size){
    uint32_t magic,info;
    if(!get(d,size,0,magic) || magic!=0x534946 || !get(d,size,0x1c,info))return std::nullopt;
    const size_t at=0x10+size_t(info);
    uint16_t w,h,psm;uint32_t bytes,o8;uint8_t tw,th;
    if(!get(d,size,at,w) || !get(d,size,at+2,h) || !get(d,size,at+4,bytes) || !get(d,size,at+8,o8) || !get(d,size,at+12,psm) ||
       !get(d,size,at+14,tw) || !get(d,size,at+15,th))return std::nullopt;
    if(psm!=0 && psm!=0x13 && psm!=0x14)return std::nullopt;
    const Block *pixels=nullptr;
    const auto blocks=transfers(d,size,at,size_t(bytes)*2+0x2000);
    for(const auto &[p,b]:blocks)if(size_t(b.w)*b.h*bitsPerPixel(b.format)/8==bytes || (b.w==w && b.h==h)){pixels=&b;break;}
    if(!pixels)return std::nullopt;
    // The palette: its own packet before the header, at header + 0x100 - [header + 8] (a 16 x 16, 16 x 2 or 8 x 2 CT32
    // picture in CSM1 order).
    std::vector<uint8_t> table(1024,0);
    if(at+0x100>=o8+16){const size_t where=at+0x100-o8;
        for(const auto &[p,b]:transfers(d,size,where-16,32))
            if(p==where && b.format==0 && b.w<=16){
                for(uint32_t k=0;k<256;++k){const uint32_t x=(k&7)|((k&0x10)>>1),y=((k>>5)<<1)|((k>>3)&1);
                    if(x<b.w && y<b.h && b.data+4*(y*b.w+x)+4<=size)std::memcpy(&table[4*k],d+b.data+4*(y*b.w+x),4);}
                break;}}
    uint32_t outW=w,outH=h;std::vector<uint8_t> texels;
    const size_t pw=pixels->w,ph=pixels->h,src=pixels->data;
    if((psm==0x13 || psm==0x14) && pixels->format==0){
        // 4- or 8-bit texels kept as a CT32 picture in GS memory order: lay the words out, read the texels back with a
        // buffer as wide as the texture (TEX0's), 1 << log2 w by 1 << log2 h.
        outW=1u<<tw;outH=1u<<th;
        if(outW>1024 || outH>1024 || src+pw*ph*4>size)return std::nullopt;
        const uint32_t sbw=std::max<uint32_t>(pixels->bw,1),tbw=std::max<uint32_t>(2,(outW+63)/64);
        std::vector<uint8_t> memory(4u*1024u*1024u,0);
        for(uint32_t y=0;y<ph;++y)for(uint32_t x=0;x<pw;++x){const size_t a=size_t(word32(x,y,sbw))*4;
            if(a+4<=memory.size())std::memcpy(&memory[a],d+src+4*(y*pw+x),4);}
        texels.resize(size_t(outW)*outH);
        for(uint32_t y=0;y<outH;++y)for(uint32_t x=0;x<outW;++x){
            uint8_t v=0;
            if(psm==0x13){const size_t a=byte8(x,y,tbw);if(a<memory.size())v=memory[a];}
            else{const size_t n=nibble4(x,y,tbw);if(n/2<memory.size())v=(memory[n/2]>>(4*(n&1)))&15;}
            texels[size_t(y)*outW+x]=v;}
    }else{
        if(pixels->format!=psm || !w || !h || w>1024 || h>1024)return std::nullopt;
        const size_t need=psm==0?pw*ph*4:psm==0x13?pw*ph:(pw*ph+1)/2;
        if(src+need>size || w>pw)return std::nullopt;
        texels.reserve(size_t(w)*h*(psm==0?4:1));
        for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x){const size_t k=y*pw+x;
            if(k>=pw*ph)return std::nullopt;
            if(psm==0x13)texels.push_back(d[src+k]);
            else if(psm==0x14)texels.push_back((d[src+k/2]>>(4*(k&1)))&15);
            else texels.insert(texels.end(),d+src+4*k,d+src+4*k+4);}
    }
    std::vector<uint8_t> out(12);const uint32_t head[3]={outW,outH,psm};std::memcpy(out.data(),head,12);
    out.insert(out.end(),texels.begin(),texels.end());out.insert(out.end(),table.begin(),table.end());
    return out;
}
}
