#include "decomp/guest_bytes.h"
#include "native_glyphs.h"
#include "native_picture_source.h"
#include "native_env.h"
#include "native_language.h"
#include <cstdio>
#include <set>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <format>
#include <string_view>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace vp2s {
namespace {
std::atomic<uint64_t> serial{1};
uint32_t word(Runtime *rt,uint32_t address){
    address=NativeAssets::address(address);
    if(!rt || address<0x100000 || address>0x2000000-4)throw std::runtime_error("native glyph metadata outside EE RAM");
    uint32_t result;std::memcpy(&result,guestBytes(rt,address,4),4);return result;
}
uint32_t cellSize(uint32_t n){uint32_t result=1;while(result<n)result*=2;return result;}
}
// `part` is the palette part (1 or 2), plus a minimum picture width << 8: a glyph drawn with a UV span past its image
// gets a picture padded with transparent texels to the power of two holding that span (nothing follows a glyph natively).
namespace {
// A European glyph (the system font's 224: index = Windows-1252 byte - 0x21 past '~') asked of a font without it (the
// USA system font, 95 glyphs, kept in RAM by a save state made in English while the text is a European disc's):
// the plain letter's glyph (è -> e), else the space.
uint32_t plainGlyph(uint32_t glyph){
    static constexpr std::string_view kFold=   // Windows-1252 0xC0..0xFF
        "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
    const uint32_t cp=glyph+0x21;
    char c=' ';
    if(cp>=0xC0 && cp<=0xFF)c=kFold[cp-0xC0];
    else if(cp==0x8C)c='O';else if(cp==0x9C)c='o';else if(cp==0x9F)c='Y';else if(cp==0x8A)c='S';else if(cp==0x9A)c='s';
    else if(cp==0x91 || cp==0x92)c='\'';else if(cp==0x93 || cp==0x94 || cp==0xAB || cp==0xBB)c='"';
    else if(cp==0x85)c='.';else if(cp==0x96 || cp==0x97)c='-';
    return uint32_t(c)-0x20;
}
}
uint32_t plainLatinGlyph(uint32_t glyph){return plainGlyph(glyph);}
std::shared_ptr<const bozo::render::Texture> NativeGlyphFont::picture(uint32_t glyph,uint32_t part)const{
    const uint32_t palettePart=part&0xff,minimum=part>>8;
    if(glyph>=count && count>=95 && glyph<224)glyph=plainGlyph(glyph);
    if(glyph>=count || palettePart<1 || palettePart>2 || minimum>1024)throw std::runtime_error(std::format("native glyph index/palette part outside converted font (glyph {} of {}, part {}, font {:x}/{:x}+{:x})",glyph,count,palettePart,key.disc,key.part,key.offset));
    uint32_t width=cellWidth;while(width<minimum)width*=2;
    const uint32_t stored=palettePart|(width>cellWidth?width<<8:0u);
    const uint64_t key=uint64_t(stored)<<16|glyph;
    if(auto it=pictures.find(key);it!=pictures.end())if(auto held=it->second.lock())return held;
    auto texture=std::make_shared<bozo::render::Texture>();texture->width=width;texture->height=cellHeight;
    texture->key=(uint64_t(1)<<63)|(identity<<36)|key;texture->version=identity;
    const size_t pixels=size_t(cellWidth)*cellHeight,first=(size_t(palettePart-1)*count+glyph)*pixels;
    if(first>rgba.size() || pixels>rgba.size()-first)throw std::runtime_error("native glyph pixels outside converted font");
    texture->rgba.assign(size_t(width)*cellHeight,0);
    for(uint32_t y=0;y<cellHeight;++y)std::copy_n(rgba.begin()+first+size_t(y)*cellWidth,cellWidth,texture->rgba.begin()+size_t(y)*width);
    pictures[key]=texture;
    notePicture(texture,PictureSource{.kind=PictureSource::Kind::Glyph,.font=this->key,.index=glyph,.part=stored});return texture;
}
NativeGlyphs::NativeGlyphs(std::filesystem::path directory):root(std::move(directory)),pack(root){
    if(root.empty())return;
    std::ifstream input(root/"manifest.txt");std::string line;
    if(!std::getline(input,line) || line!="VPGFM1")throw std::runtime_error("native glyph manifest unavailable/version mismatch");
    while(std::getline(input,line)){
        if(line.empty())continue;std::istringstream row(line);GlyphFontKey key;std::string name,extra;
        if(!(row>>std::hex>>key.disc>>key.part>>key.offset>>name) || row>>extra || name.size()!=46 ||
           name.substr(0,2)!="g_" || name.substr(42)!=".vpg" || name.find_first_not_of("0123456789abcdef",2)<42 ||
           !files.emplace(key,name).second)throw std::runtime_error("invalid/duplicate native glyph manifest entry");
    }
    if(!input.eof())throw std::runtime_error("native glyph manifest read failed");
}
std::shared_ptr<const NativeGlyphFont> NativeGlyphs::load(GlyphFontKey key){
    if(auto it=converted.find(key);it!=converted.end())return it->second;
    const auto found=files.find(key);if(found==files.end())throw std::runtime_error(std::format("font provenance requires offline glyph conversion ({:x}/{:x}+{:x})",key.disc,key.part,key.offset));
    if(auto it=loaded.find(found->second);it!=loaded.end())return it->second;
    const auto bytes=pack.read(found->second);char magic[8];uint32_t h[9];
    if(!bytes || bytes->size()<8+sizeof(h))throw std::runtime_error("invalid/truncated native glyph pack");
    std::memcpy(magic,bytes->data(),8);std::memcpy(h,bytes->data()+8,sizeof(h));
    if(std::memcmp(magic,"VPGF0001",8))throw std::runtime_error("invalid/truncated native glyph pack");
    if(!h[0] || h[0]>256 || !h[1] || h[1]>256 || !h[2] || h[2]>16384 || h[3]<(h[0]*h[1]+1)/2 ||
       h[4]!=cellSize(h[0]) || h[5]!=cellSize(h[1]) || h[6]>16 || !h[7] || h[7]>h[1] || h[8]!=2)
        throw std::runtime_error("invalid native glyph pack dimensions/metrics");
    const uint64_t words=uint64_t(h[2])*h[4]*h[5]*2;
    if(words>128*1024*1024/4)throw std::runtime_error("native glyph pack exceeds converted size bound");
    auto font=std::make_shared<NativeGlyphFont>();font->width=h[0];font->height=h[1];font->count=h[2];font->stride=h[3];
    font->cellWidth=h[4];font->cellHeight=h[5];font->border=h[6];font->lineHeight=h[7];font->identity=serial.fetch_add(1);font->key=key;
    if(bytes->size()!=8+sizeof(h)+words*4)throw std::runtime_error("native glyph pack payload size mismatch");
    font->rgba.resize(words);
    std::memcpy(font->rgba.data(),bytes->data()+8+sizeof(h),words*4);
    loaded.emplace(found->second,font);return font;
}
std::shared_ptr<const NativeGlyphFont> NativeGlyphs::convert(Runtime *rt,uint32_t base,GlyphFontKey key){
    if(auto it=converted.find(key);it!=converted.end())return it->second;
    const auto colours=palette?palette():std::nullopt;
    if(!colours)throw std::runtime_error("native glyph palette unavailable for a font converted in RAM");
    // The mcps header as tools/vp2_glyphs.py reads it: +20 size, +30 pixels, count, -, stride, line height, width,
    // height, border; 4-bit glyphs, palette parts 1 and 2 (entries 16.. and 32..).
    const auto *head=guestBytes(rt,NativeAssets::address(base),0x80);
    if(!head || std::memcmp(head,"mcps2lib",8))throw std::runtime_error("native glyph font in RAM is not an mcps bundle");
    uint32_t size,h[8];std::memcpy(&size,head+0x20,4);std::memcpy(h,head+0x30,sizeof(h));
    const uint32_t offset=h[0],count=h[1],stride=h[3],lineHeight=h[4],width=h[5],height=h[6],border=h[7];
    if(!(width && width<=256 && height && height<=256 && count && count<=16384 && lineHeight && lineHeight<=height && border<=16 &&
         stride>=(width*height+1)/2 && offset>=0x80 && uint64_t(offset)+uint64_t(count)*stride<=size && size<=0x400000))
        throw std::runtime_error("native glyph font in RAM has invalid metrics");
    const auto *data=guestBytes(rt,NativeAssets::address(base),size);
    if(!data)throw std::runtime_error("native glyph font in RAM outside EE RAM");
    auto font=std::make_shared<NativeGlyphFont>();font->width=width;font->height=height;font->count=count;font->stride=stride;
    font->cellWidth=cellSize(width);font->cellHeight=cellSize(height);font->border=border;font->lineHeight=lineHeight;
    font->identity=serial.fetch_add(1);font->key=key;
    const size_t cell=size_t(font->cellWidth)*font->cellHeight;font->rgba.assign(2*count*cell,0);
    for(uint32_t csa=1;csa<=2;++csa)for(uint32_t g=0;g<count;++g){
        const uint8_t *glyph=data+offset+size_t(g)*stride;uint32_t *out=font->rgba.data()+((csa-1)*count+g)*cell;
        for(uint32_t y=0;y<height;++y)for(uint32_t x=0;x<width;++x){
            const uint32_t k=y*width+x,packed=glyph[k/2],index=(k&1)?packed>>4:packed&15;
            out[y*font->cellWidth+x]=(*colours)[csa*16+index];}}
    std::fprintf(stderr,"[vp2s:glyphs] font %llx/%x+%x converted in RAM: %u glyphs %ux%u\n",(unsigned long long)key.disc,key.part,key.offset,count,width,height);
    converted.emplace(key,font);return font;
}
std::shared_ptr<const NativeGlyphFont> NativeGlyphs::restore(Runtime *rt,const NativeAssets *assets,GlyphFontKey key){
    if(files.contains(key) || converted.contains(key) || !rt || !assets || !palette)return load(key);
    for(const auto &[begin,end,origin]:assets->held()){
        if(origin.disc!=key.disc || origin.part!=key.part)continue;
        for(uint32_t base=(begin+15)&~15u;base+0x80<=end;base+=16){
            const auto *head=guestBytes(rt,base,0x34);
            if(!head || std::memcmp(head,"mcps2lib",8))continue;
            uint32_t pixels=0;std::memcpy(&pixels,head+0x30,4);
            if(origin.offset+(base-begin)+pixels==key.offset)return convert(rt,base,key);
        }
    }
    return load(key);   // not in RAM: the offline error names the font
}
std::shared_ptr<const NativeGlyphFont> NativeGlyphs::font(Runtime *rt,const NativeAssets &assets,uint32_t object){
    const auto pixels=word(rt,object+0x10),base=word(rt,object);
    const auto origin=assets.origin(pixels),source=assets.origin(base);
    // The Japanese disc keeps some event fonts uncompressed (maps 500, 504, 518): read straight from the disc, their
    // place there names them, and they are converted in RAM like the other language fonts.
    if(!origin || !source || origin->kind!=source->kind ||
       source->disc!=origin->disc || source->part!=origin->part ||
       // A font embedded in a larger decompressed file (e.g. a model container)
       // starts at a 16-byte boundary with its own header: pixels at base+[+30].
       (source->offset && ((source->offset&15) || std::memcmp(guestBytes(rt,base,8),"mcps2lib",8) ||
                           origin->offset!=source->offset+word(rt,base+0x30))))
    {
        const auto describe=[](const std::optional<AssetOrigin> &o){if(!o)return std::string("none");
            return std::format("{} disc={:x} part={:x} offset={:x}",o->kind==AssetOrigin::Kind::Part?"part":"disc",o->disc,o->part,o->offset);};
        throw std::runtime_error(std::format("native glyph font has no complete decompressed-file provenance: object={:x} base={:x} ({}) pixels={:x} ({})",
            object,base,describe(source),pixels,describe(origin)));
    }
    std::shared_ptr<const NativeGlyphFont> result;
    const GlyphFontKey key{origin->disc,origin->part,origin->offset};
    // A font in a language add-on's mixed chain (the battle text block, file 1781, carries its font): the other disc's
    // font (more glyphs, accented letters), not the offline USA conversion under the same key.
    const bool mixed=languageMixedChain(key.disc);
    try{result=(!files.contains(key) || mixed) && palette?convert(rt,base,key):load(key);
        // Diagnostic (VP2S_BOZO_GLYPH_CHECK=1): an offline font converted in RAM too, the pixels compared.
        static const bool check=VP2S_ENV("VP2S_BOZO_GLYPH_CHECK")!=nullptr;
        if(check && files.contains(key) && palette && !checked.contains(key)){checked.insert(key);
            const auto ram=convert(rt,base,key);converted.erase(key);
            std::fprintf(stderr,"[vp2s:glyphs] font %llx/%x+%x: RAM conversion %s the offline one (%u glyphs)\n",(unsigned long long)key.disc,key.part,key.offset,
                         ram->rgba==result->rgba?"matches":"DIFFERS from",result->count);}}
    catch(const std::runtime_error &e){throw std::runtime_error(std::format("{}: font at {:x} (part offset {:x}), pixels at {:x}",e.what(),base,source->offset,pixels));}
    if(word(rt,object+0x14)!=result->lineHeight || word(rt,object+0x18)!=result->count || word(rt,object+0x20)!=result->stride ||
       word(rt,object+0x24)!=result->width || word(rt,object+0x28)!=result->height || word(rt,object+0x2c)!=result->border)
        throw std::runtime_error("native font metrics differ from converted provenance");
    return result;
}
}
