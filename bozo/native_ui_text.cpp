#include "native_cast.h"
#include "decomp/guest_bytes.h"
#include "native_env.h"
#include "native_ui_text.h"
#include "native_widescreen.h"
#include "native_ui_windows.h"
#include "native_ui_anchor.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/ops_fpu.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <format>
namespace vp2s {
namespace {
const uint8_t *record(Runtime *rt,uint32_t at,uint32_t size){
    if(!rt || at<0x100000 || at>=0x2000000 || size>0x2000000-at)throw std::runtime_error("native UI text metadata outside EE RAM");
    return vp2s::guestBytes(rt,at,size);
}
template<class T>T value(Runtime *rt,uint32_t at){T result;std::memcpy(&result,record(rt,at,sizeof(T)),sizeof(T));return result;}
// 165ae0 (mod003) derives from 15a2f0 (mod001, the reveal text), which derives
// from 15a450; both keep the emitter 2e74f0, the item
// callbacks (+2c 2e7e90, +30 2e76a0, checked per item), placement and draw
// (+10 2f32d0); its own +1c/+20 (2ed050/2ecfa0) only decide when to rebuild
// the 0x30-byte item array at +70..+74 and hand it to the same emitter.
// 15a350 (mod001) is a sibling of 15a450 on the base 15a170: the same emitter,
// item callbacks, placement and draw; its +20 (2eed90) lays out and emits once
// (+3b), its +1c does nothing, and +100 is a layout scale, not a reveal
// control. Its destructor 2eeb80 calls the base 2e9490 without 2f0de0.
// 15a600 (mod001) derives from 15a2f0 too: the same methods but for its
// destructor 2f2780 (type back to 15a2f0, then 2eeb00) and the hooks +3c..+54,
// which only set request flags (+678..+681) on the owning layer at +3b0; the
// layer's completion 2f2390 acts on them (scalar, compiled). Map 79's layer 15fef0.
// 167ac0 (mod003, map 446) is 15a600's pattern on 15a2f0: the same methods but for its destructor 3b0bf0 (type back to
// itself, then 2eeb00) and the hooks +3c..+50 (4682f0..468390), which only set request flags (+744..+74a, +730..+73a)
// on the owning layer at +3b0, the layer 15fd30 whose completion 467f30 acts on them (scalar, compiled).
void type(Runtime *rt,uint32_t element){const auto actual=value<uint32_t>(rt,element);if(!nativeUiTextClass(actual))throw std::runtime_error(std::format("unported native UI text class {:x} at {:x}",actual,element));}
}
// 16ed70 is mod028's battle copy of 15a600: the same build 2ecfa0 and text core (2e9320..2e75c0,
// +2c 2ed7e0), word-identical deferred-flag setters at +3c..+54, and a +1c (3837c0) that only
// gates the base update 2ed050 on the battle's pause flags (compiled).
// 1748d0 (mod028 battle text, a 15a450 subclass) is admitted with its own item callback 4c8fb0, read
// back at 4c9f78 (NativeUiTexts::battleGlyph); its +24 4ca080 only calls 2e9320 with a1 << 2.
// 168b30 (map 2's overlay text, a 15a450 subclass): the base emitter, build 2efba0, item callbacks 2e7e90 / 2e76a0 and draw
// 2f32d0; its +4 / +c / +10 are word-identical copies of 1e8200 / 1e8210 / 1ea760, and its +1c (4908b0) calls the base
// update 2efce0 first, then only sets the rebuild / reveal flags (+12d, +3c) and calls the base 2ef860 (compiled).
// 176510 (mod030, stage 4: battle 0x11) is the battle label 16ed70 with its module copies: +1c 519fd0 = 3837c0 (the same flag gate,
// then the base 2ed050).
// 16acd0 (the chapter 5 forced party configuration, after event 525: its help text) is 168b30's pattern: a 15a450 subclass
// with the base emitter, build 2efba0, item callbacks 2e7e90 / 2e76a0 / 2e75c0 and draw 2f32d0; its +c / +14 / +18 are
// word-identical copies of 1e8200 / 1e8210 / 1ea760, its +8 (49c490) sets the type back and calls the base destructor
// 2f0de0, and its +1c (4a1500) only steps its own timer state (+110..+12c, a 75.0 countdown by the frame time 35e170) and
// the reveal flags +3c / +3f, then calls the base update 2efce0 (compiled).
// 16a0b0 (mod014, the Equip page) is the same pattern: base emitter, build 2efba0, item callbacks and draw 2f32d0; its
// +c / +14 / +18 (495a10 / 495a20 / 49b6a0) are word-identical copies of 1e8200 / 1e8210 / 1ea760, its +8 (49b900) sets
// the type back (and +154, a second interface 16a0e8) and calls 2f0de0, and its +1c (49c040) only steps its own
// animation (+11c..+164, through 30c130..30c480), then calls the base update 2efce0 (compiled). Its sibling 16a110 likewise:
// the same +c / +14 / +18, +8 49c7d0 (second interface 16a148), +1c 49c3d0 (its animation through 49c4d0 / 49c640, which
// also call 2144c0), then 2efce0.
// 16b4e0 (mod019, Status > Background) and 165bd0 (mod003) are 167ac0's pattern: base update 2ed050 and build 2ecfa0, +c / +14
// / +18 word-identical copies of 1e8200 / 1e8210 / 1ea760 (496c40.. / 35edd0..), and a destructor (496000 / 3b19b0) that
// sets its class and calls the 15a2f0 base destructor 2eeb00.
// 15bd70 (mod002, the opening movie's staff credits) is 168b30's pattern: base emitter, build 2efba0, item callbacks 2e7e90 /
// 2e76a0 / 2e75c0 and draw 2f32d0; its +c / +14 / +18 (35eec0 / 360520 / 35eed0) are word-identical copies of 1e8200 /
// 1e8210 / 1ea760, its +8 (373eb0) sets the type back and calls 2f0de0, and its +1c (373840) calls the base update 2efce0,
// then only fades +28 by its state +124, against the movie's shown-picture count (compiled).
bool nativeUiTextClass(uint32_t type){return type==0x1748d0 || type==0x15a450 || type==0x15a2f0 || type==0x165ae0 || type==0x15a350 || type==0x15a600 || type==0x16ed70 || type==0x176510 || type==0x168b30 || type==0x167ac0 ||
                                             type==0x16acd0 || type==0x16a0b0 || type==0x16a110 || type==0x16b4e0 || type==0x165bd0 || type==0x15bd70;}
void NativeUiTexts::enter(Runtime *rt,uint32_t stack,uint32_t element,uint32_t items,int32_t count){
    type(rt,element);
    if(count>8192 || builds.contains(stack))throw std::runtime_error("native UI text count/stack outside admitted lifetime");
    if(count>0)record(rt,items,uint32_t(count)*0x30);
    builds.emplace(stack,Build{NativeUiText{.element=element,.type=value<uint32_t>(rt,element)},items,count});
}
void NativeUiTexts::activate(uint32_t stack,uint32_t element,uint32_t items,int32_t count){
    auto &build=builds.at(stack);
    if(build.active || build.text.element!=element || build.items!=items || build.count!=count)
        throw std::runtime_error("native UI text changed through setup callback");
    build.active=true;
}
void NativeUiTexts::capture(Runtime *rt,NativeGlyphs &glyphs,const NativeAssets &assets,uint32_t stack,uint32_t element,uint32_t item,uint32_t index,bool image){
    auto &build=builds.at(stack);type(rt,element);
    if(!build.active || build.count<=0 || build.text.element!=element || index>=uint32_t(build.count) ||
       item!=build.items+index*0x30 || (build.hasLast && index<=build.last))
        throw std::runtime_error("native UI text item escaped its emitter lifetime");
    const auto code=value<uint16_t>(rt,item+0x2c);
    if(image){
        if(code!=0x4010)throw std::runtime_error("native inline image has no matching text item");
        build.text.inlineImages=true;
    }else{
        if(code&0x4000)throw std::runtime_error("native glyph capture received a control item");
        NativeUiGlyph result;
        std::memcpy(result.box.data(),record(rt,item,16),16);std::memcpy(result.scale.data(),record(rt,item+0x10,8),8);
        for(float f:result.box)if((std::bit_cast<uint32_t>(f)&0x7f800000)==0x7f800000)throw std::runtime_error("nonfinite native glyph bounds");
        for(float f:result.scale)if((std::bit_cast<uint32_t>(f)&0x7f800000)==0x7f800000)throw std::runtime_error("nonfinite native glyph scale");
        result.cellWidth=value<int32_t>(rt,item+0x1c);result.index=value<uint16_t>(rt,item+0x2e);
        result.colour=value<uint32_t>(rt,item+0x20);result.shadowMode=value<uint32_t>(rt,item+0x24);result.shadowColour=value<uint32_t>(rt,item+0x28);
        if(result.shadowMode>2 || result.cellWidth<0)throw std::runtime_error("unported native glyph shadow/width");
        result.font=glyphs.font(rt,assets,value<uint32_t>(rt,item+0x18));
        // The span the draw samples (NativeUiTexts::place): the glyph's advance + both borders, at least its image.
        const uint32_t span=uint32_t(result.cellWidth)+2*result.font->border,minimum=span>result.font->width?span<<8:0u;
        if(span>1024)throw std::runtime_error("native glyph advance outside admitted range");
        result.picture=result.font->picture(result.index,1|minimum);
        if(result.shadowMode)result.shadow=result.font->picture(result.index,(result.shadowMode==1?1:2)|minimum);
        build.text.glyphs.push_back(std::move(result));
    }
    build.last=index;build.hasLast=true;build.lastIsGlyph=!image;
}
void NativeUiTexts::place(uint32_t stack,uint32_t element,const NativeUiGlyphPlacement &placement){
    auto &build=builds.at(stack);
    if(!build.active || build.text.element!=element || !build.lastIsGlyph || build.text.glyphs.empty() || build.text.glyphs.back().placed)
        throw std::runtime_error("native glyph placement escaped its original CPU callback");
    for(auto p:placement.fixedBox)if(p<0 || p>65535)throw std::runtime_error("native glyph position outside admitted fixed-point range");
    for(unsigned i=0;i<4;++i){
        const auto shifted=int64_t(placement.fixedBox[i])+placement.fixedShadowOffset[i&1];
        if(shifted<0 || shifted>65535)throw std::runtime_error("native glyph shadow outside admitted fixed-point range");
    }
    if(placement.depth>0xffffff)throw std::runtime_error("native glyph depth outside admitted range");
    auto &glyph=build.text.glyphs.back();
    // A UV span past the glyph's image (31 / 35 + 2 x 2 in a 32-wide glyph, maps 473 / 521 / 528) reads, on the GS, what
    // the game's glyph cache holds next to it. Natively nothing follows a glyph's image: its picture is padded with
    // transparent texels to the span (NativeGlyphFont::picture's minimum width, set at capture).
    const uint64_t span=uint64_t(glyph.cellWidth)+2*glyph.font->border;
    if(span>glyph.picture->width || (glyph.shadow && span>glyph.shadow->width) || uint64_t(glyph.font->lineHeight)+2*glyph.font->border>glyph.font->height)
        throw std::runtime_error(std::format("native glyph UV extent exceeds its converted cell (glyph {:x} width {} line {} border {}, cell {}x{})",
            glyph.index,glyph.cellWidth,glyph.font->lineHeight,glyph.font->border,glyph.font->width,glyph.font->height));
    glyph.placement=placement;glyph.placed=true;
}
void NativeUiTexts::beginBattleGlyph(Runtime *rt,uint32_t stack,uint32_t element,uint32_t item,uint32_t index){
    auto &build=builds.at(stack);
    if(value<uint32_t>(rt,element)!=0x1748d0 || !build.active || build.count<=0 || build.text.element!=element || index>=uint32_t(build.count) ||
       item!=build.items+index*0x30 || (build.hasLast && index<=build.last) || battleGlyphs.contains(element))
        throw std::runtime_error("native battle glyph escaped its emitter lifetime");
    if(value<uint16_t>(rt,item+0x2c)&0x4000)throw std::runtime_error("native battle glyph received a control item");
    battleGlyphs[element]=BattleGlyph{stack,item,index,value<uint32_t>(rt,element+0x58),value<uint32_t>(rt,element+0x60)};
}
void NativeUiTexts::battleGlyph(Runtime *rt,NativeGlyphs &glyphs,const NativeAssets &assets,uint32_t element,uint32_t end){
    const auto it=battleGlyphs.find(element);
    if(it==battleGlyphs.end())throw std::runtime_error("native battle glyph commit without its item");
    const auto pending=it->second;battleGlyphs.erase(it);auto &build=builds.at(pending.stack);
    // The lists are written through the uncached segment (0x30000000): read them physically.
    const auto q=[&](uint32_t at){if((at>>28)!=0 && (at>>28)!=2 && (at>>28)!=3)throw std::runtime_error("native battle glyph list outside EE RAM");return value<uint64_t>(rt,at&0x1ffffff);};
    // The upload block (0x80 bytes at the +58 cursor): DMA cnt 6; A+D BITBLTBUF (PSMT4HL), TRXPOS (the
    // cache cell), TRXREG (the glyph cell), TRXDIR host-to-local; IMAGE tag; DMA ref to the glyph.
    const auto up=pending.uploads;
    if(value<uint32_t>(rt,element+0x58)!=up+0x80 || q(up)!=0x10000006ull || q(up+0x10)!=0x1000000000000004ull || q(up+0x18)!=0xe ||
       q(up+0x28)!=0x50 || q(up+0x38)!=0x51 || q(up+0x48)!=0x52 || q(up+0x50)!=0 || q(up+0x58)!=0x53)
        throw std::runtime_error(std::format("unported native battle glyph upload form (element {:x})",element));
    const auto bitblt=q(up+0x20),trxpos=q(up+0x30),trxreg=q(up+0x40),image=q(up+0x60),ref=q(up+0x70);
    const uint32_t dsax=uint32_t(trxpos>>32)&0x7ff,dsay=uint32_t(trxpos>>48)&0x7ff,w=uint32_t(trxreg)&0xfff,h=uint32_t(trxreg>>32)&0xfff;
    const uint32_t qwc=uint32_t(ref)&0xffff,address=uint32_t(ref>>32);
    const auto font=glyphs.font(rt,assets,value<uint32_t>(rt,pending.item+0x18));const auto fontObject=value<uint32_t>(rt,pending.item+0x18);
    const auto index=uint32_t(value<uint16_t>(rt,pending.item+0x2e));
    if(((bitblt>>56)&0x3f)!=0x24 || (trxpos&0xffffffffull) || ((ref>>28)&7)!=3 || image!=(0x0800000000008000ull|qwc) ||
       w!=font->width || h!=font->height || (uint64_t(w)*h/2+15)/16!=qwc ||   // 4-bit pixels, padded to quadwords
       address!=value<uint32_t>(rt,fontObject+0x10)+index*value<uint32_t>(rt,fontObject+0x20))
        throw std::runtime_error(std::format("native battle glyph upload is not the item's font cell (element {:x}, glyph {})",element,index));
    // The sprite tags (REGLIST TEX0_2, RGBAQ, UV, XYZ2, UV, XYZ2 per sprite) from the +60 cursor to `end`.
    std::vector<NativeUiSprite> sprites;uint32_t at=pending.sprites;
    while(at<end){
        const auto tag=q(at),regs=q(at+8);const uint32_t loops=uint32_t(tag)&0x7fff,count=uint32_t(tag>>60)?uint32_t(tag>>60):16;
        if(((tag>>58)&3)!=1 || count%6 || (tag>>46)&1)throw std::runtime_error(std::format("unported native battle glyph sprite tag {:x}",tag));
        for(uint32_t r=0;r<count;++r)if(((regs>>(4*r))&15)!=uint64_t(std::array<uint32_t,6>{7,1,3,5,3,5}[r%6]))
            throw std::runtime_error(std::format("unported native battle glyph register list {:x}",regs));
        const uint32_t words=loops*count;at+=16;
        for(uint32_t s=0;s<words;s+=6){
            const auto tex=q(at+8*s),rgba=q(at+8*s+8),uv0=q(at+8*s+16),xyz0=q(at+8*s+24),uv1=q(at+8*s+32),xyz1=q(at+8*s+40);
            const uint32_t csa=uint32_t(tex>>56)&0x1f,z=uint32_t(xyz0>>32);
            if(((tex>>20)&0x3f)!=0x24 || (csa!=1 && csa!=2) || z!=uint32_t(xyz1>>32) || z>0xffffff)
                throw std::runtime_error("unported native battle glyph sprite format");
            NativeUiSprite sprite{.sprite=element,.colour=uint32_t(rgba),.depth=z};
            // The converted picture holds the width x height cell at its top-left, padded to a power of two.
            const auto texel=[&](uint64_t uv,unsigned shift,uint32_t origin,uint32_t size,uint32_t picture){
                const float t=float(uint32_t(uv>>shift)&0x3fff)/16-float(origin);
                if(t<0 || t>float(size))throw std::runtime_error("native battle glyph sprite samples outside its cache cell");
                return t/float(picture);};
            sprite.uv={texel(uv0,0,dsax,w,font->cellWidth),texel(uv0,16,dsay,h,font->cellHeight),texel(uv1,0,dsax,w,font->cellWidth),texel(uv1,16,dsay,h,font->cellHeight)};
            const int32_t x0=int32_t(xyz0&0xffff),y0=int32_t((xyz0>>16)&0xffff),x1=int32_t(xyz1&0xffff),y1=int32_t((xyz1>>16)&0xffff);
            sprite.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
            sprite.picture=font->picture(index,csa);sprites.push_back(std::move(sprite));
        }
        at+=(words*8+15)/16*16;
    }
    if(at!=end)throw std::runtime_error("native battle glyph sprites overrun their commit");
    for(auto &s:sprites)build.text.icons.push_back(std::move(s));
    build.last=pending.index;build.hasLast=true;build.lastIsGlyph=false;
}
std::array<bozo::render::Vertex,6> nativeUiGlyphVertices(const NativeUiGlyph &glyph,bool shadow){
    if(!glyph.placed || (shadow && !glyph.shadow))throw std::runtime_error("native glyph has no completed placement/picture");
    const auto &p=glyph.placement;
    const bool right[6]={false,true,false,true,true,false},bottom[6]={false,false,true,false,true,true};
    std::array<bozo::render::Vertex,6> vertices;
    for(unsigned i=0;i<6;++i){
        auto &v=vertices[i];
        v.x=(float(p.fixedBox[right[i]?2:0])+(shadow?float(p.fixedShadowOffset[0]):0.f))/16.f;
        v.y=(float(p.fixedBox[bottom[i]?3:1])+(shadow?float(p.fixedShadowOffset[1]):0.f))/16.f;
        v.z=float(shadow?(p.depth-1)&0xffffff:p.depth);v.rgba=shadow?p.shadowColour:p.colour;
        v.u=(right[i]?float(glyph.cellWidth+2*glyph.font->border)-0.5f:0.5f)/glyph.picture->width;
        v.v=(bottom[i]?float(glyph.font->lineHeight+2*glyph.font->border)-0.5f:0.5f)/glyph.picture->height;
    }
    return vertices;
}
void NativeUiTexts::finish(uint32_t stack,uint32_t element){
    auto it=builds.find(stack);if(it==builds.end() || !it->second.active || it->second.text.element!=element)
        throw std::runtime_error("native UI text finished outside its original callback return");
    auto result=std::make_shared<NativeUiText>(std::move(it->second.text));
    if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:UI] captured text=%x glyphs=%zu inline=%u\n",element,result->glyphs.size(),result->inlineImages);
    texts[element]=std::move(result);builds.erase(it);
}
void NativeUiTexts::release(uint32_t element){
    for(const auto &[stack,build]:builds)if(build.text.element==element)throw std::runtime_error("native UI text destroyed during capture");
    texts.erase(element);
}
std::shared_ptr<const NativeUiText> NativeUiTexts::text(uint32_t element)const{
    auto it=texts.find(element);return it==texts.end()?nullptr:it->second;
}
void NativeUiTexts::icons(uint32_t element,std::vector<NativeUiSprite> icons){
    const auto old=text(element);if(!old)throw std::runtime_error("native text icons have no finished glyph snapshot");
    // A battle-font text's glyphs are sprites too (battleGlyph: tagged with the text element itself); the inline icon
    // pass that follows (2efe40..2effe8) only adds its button sprites, so they stay (battle 0xd5's "Target" label over
    // the target arrow was wiped by that pass's empty capture). Button sprites carry their own element.
    auto result=std::make_shared<NativeUiText>(*old);
    std::vector<NativeUiSprite> kept;for(auto &s:result->icons)if(s.sprite==element)kept.push_back(std::move(s));
    for(auto &s:icons)kept.push_back(std::move(s));
    result->icons=std::move(kept);result->iconsCaptured=true;
    texts[element]=std::move(result);
}
void NativeUiTexts::spriteElement(uint32_t element,std::vector<NativeUiSprite> icons){
    auto result=std::make_shared<NativeUiText>();result->element=element;result->icons=std::move(icons);result->iconsCaptured=true;
    texts[element]=std::move(result);
}
// Chapter title bar, element class 168940: the arithmetic of its packet builder
// mod004 48fa00 (FPU definitions from the engine spec), emitted as native
// vertices instead of a GS packet. Title record T = element+54: shown when
// T+392 bit 0; centre x = T+40 + T+340 + 0.5*T+348, width T+348 * T+38c,
// both scaled 512/640 around 0x800 - screenW/2; rows T+44 + T+344 (+ T+34c)
// scaled 512.96/480 around 0x800 - screenH/2; opacity T+e0 * T+350 / 128.
// A 4x3 Gouraud grid: the last tenth at each end fades to 0.65 on the middle
// row and to colour 0 on the edge rows; colour f0f0f0; depth T+c4.
std::vector<bozo::render::Vertex> nativeChapterBar(Runtime *rt,uint32_t element){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto add=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};const auto sub=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto mul=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};const auto div=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto title=value<uint32_t>(rt,element+0x54);if(title<0x100000)throw std::runtime_error("native chapter bar has no title record");
    record(rt,title,0x3a0);
    if(!(value<uint8_t>(rt,title+0x392)&1))return {};
    const auto display=value<uint32_t>(rt,0x35de60);if(display<0x100000)throw std::runtime_error("native chapter bar has no display record");
    const int32_t screenWidth=value<int16_t>(rt,display+0x3c6c),screenHeight=value<int16_t>(rt,display+0x3c6e);
    const auto at=[&](uint32_t offset){const auto bits=value<uint32_t>(rt,title+offset);
        if((bits&0x7f800000)==0x7f800000)throw std::runtime_error("unqualified native chapter bar parameter");return bits;};
    constexpr uint32_t half=0x3f000000,f512=0x44000000,f640=0x44200000,f480=0x43f00000,f128=0x43000000,f16=0x41800000,
                       yScale=0x44003d70,tenth=0x3dcccccd,endShade=0x3f266666;
    const auto width=mul(at(0x348),at(0x38c));
    const auto left=div(mul(f512,sub(add(mul(half,at(0x348)),add(at(0x40),at(0x340))),mul(half,width))),f640);
    const auto x0=add(F::fromInt(uint32_t(0x800-screenWidth/2)),left),x1=add(x0,div(mul(f512,width),f640));
    const auto top=add(at(0x44),at(0x344)),originY=F::fromInt(uint32_t(0x800-screenHeight/2));
    const auto y0=add(originY,div(mul(yScale,top),f480)),y1=add(originY,div(mul(yScale,add(at(0x34c),top)),f480));
    const auto opacity=div(mul(at(0xe0),at(0x350)),f128);
    // cvt.w.s and the >= 2^31 path both keep the low byte in bits 24..31.
    const auto alphaByte=[&](uint32_t v){
        const uint32_t i=(!(v&0x80000000u) && v>=0x4f000000u)?(F::toInt(F::sub(v,0x4f000000,flags))|0x80000000u):F::toInt(v);return i<<24;};
    const uint32_t full=alphaByte(opacity)|0xf0f0f0,end=alphaByte(mul(opacity,endShade))|0xf0f0f0;
    const auto fade=mul(tenth,sub(x1,x0));
    const uint32_t xs[4]={x0,add(x0,fade),sub(x1,fade),x1},ys[3]={y0,add(y0,mul(half,sub(y1,y0))),y1};
    const uint32_t colours[3][4]={{0,full,full,0},{end,full,full,end},{0,full,full,0}};
    const auto fixed=[&](uint32_t v){return float(int32_t(F::toInt(mul(f16,v))))/16;};
    const float depth=float(value<uint32_t>(rt,title+0xc4));
    std::vector<bozo::render::Vertex> triangles;
    const auto vertex=[&](unsigned col,unsigned row){bozo::render::Vertex v{};v.x=fixed(xs[col]);v.y=fixed(ys[row]);v.z=depth;v.rgba=colours[row][col];return v;};
    for(unsigned row=0;row<2;++row)for(unsigned col=0;col<3;++col){
        const auto a=vertex(col,row),b=vertex(col+1,row),c=vertex(col,row+1),d=vertex(col+1,row+1);
        triangles.insert(triangles.end(),{a,b,c,b,d,c});
    }
    return triangles;
}
std::array<bozo::render::Vertex,6> nativeUiSpriteVertices(const NativeUiSprite &sprite){
    const unsigned corners[6]={0,1,2,1,3,2};std::array<bozo::render::Vertex,6> vertices;
    for(unsigned i=0;i<6;++i){const auto corner=corners[i];auto &v=vertices[i];
        v.x=float(sprite.fixedCorners[corner][0])/16;v.y=float(sprite.fixedCorners[corner][1])/16;
        v.z=float(sprite.depth);v.rgba=sprite.gouraud?sprite.cornerColours[corner]:sprite.colour;v.u=sprite.uv[corner&1?2:0];v.v=sprite.uv[corner>=2?3:1];
        if(sprite.freeUv){v.u=sprite.cornerUv[corner][0];v.v=sprite.cornerUv[corner][1];}
    }
    return vertices;
}
void uiNarrowSprite(NativeUiSprite &s,float by){
    int32_t low=s.fixedCorners[0][0],high=low;for(const auto &c:s.fixedCorners){low=std::min(low,c[0]);high=std::max(high,c[0]);}
    const float middle=(float(low)+float(high))/2;
    for(auto &c:s.fixedCorners)c[0]=int32_t(std::lround(middle+(float(c[0])-middle)*by));}
NativeUiLayer NativeUiTexts::layer(Runtime *rt,uint32_t layer)const{
    record(rt,layer,0xe4);
    const auto layerType=value<uint32_t>(rt,layer+0x10),objectType=value<uint32_t>(rt,layer+0x20),jobType=value<uint32_t>(rt,layer+0xb0);
    // The story/skip dialogue layer has the same original draw/build/completion
    // methods, via the mod002 adjustment thunks. Child admission is unchanged.
    const bool base=layerType==0x15ba00 && objectType==0x15ba1c && jobType==0x15ba98;
    const bool story=layerType==0x15bca0 && objectType==0x15bcbc && jobType==0x15bd38;
    // The mod004 field layer (168970) also forwards to the same mod002-resident
    // methods; its object +10 method only adds a resource release after the
    // base one (teardown), which the native draw/completion does not use.
    const bool field=layerType==0x168970 && objectType==0x16898c && jobType==0x168a08;
    // The mod003 town/message layer (15fe10/15fe2c/15fea8): its object +18 and
    // job +c are thunks 3b3150 (j 2ec9c0) and 3b31c0 (j 2ec9a0), the base
    // producer/build; its completion (job +10, 447680) calls the base 2eca00
    // and then runs its own scalar flags, unchanged. Thunk words are checked.
    const auto thunk=[&](uint32_t at,uint32_t target,uint16_t adjust){
        return value<uint32_t>(rt,at)==(0x08000000u|(target>>2)) && value<uint32_t>(rt,at+4)==(0x24840000u|adjust);};
    const bool message=layerType==0x15fe10 && objectType==0x15fe2c && jobType==0x15fea8 &&
        value<uint32_t>(rt,objectType+0x18)==0x3b3150 && value<uint32_t>(rt,jobType+0x0c)==0x3b31c0 &&
        thunk(0x3b3150,0x2ec9c0,0xffe0) && thunk(0x3b31c0,0x2ec9a0,0xff50);
    // The mod003 event layer (167850/16786c/1678e8, constructor 466c80): the same
    // producer/build thunks as the message layer, the base completion 2eca00 as
    // job +14, and object +10 = thunk 466ef0 -> 466c10, the base 2ef0f0 followed
    // by two releases (teardown; the native draw/completion does not use it).
    const bool event=layerType==0x167850 && objectType==0x16786c && jobType==0x1678e8 &&
        value<uint32_t>(rt,objectType+0x18)==0x3b3150 && value<uint32_t>(rt,jobType+0x0c)==0x3b31c0 && value<uint32_t>(rt,jobType+0x14)==0x2eca00 &&
        value<uint32_t>(rt,objectType+0x10)==0x466ef0 && thunk(0x3b3150,0x2ec9c0,0xffe0) && thunk(0x3b31c0,0x2ec9a0,0xff50) &&
        thunk(0x466ef0,0x466c10,0xffe0) && value<uint32_t>(rt,0x466c20)==(0x0c000000u|(0x2ef0f0u>>2));
    // Another mod003 layer (165d30/165d4c/165dc8): the same thunks, the base
    // teardown 2ef0f0 as object +10, and its own completion 44a540, which brackets
    // the base 2eca00 with two 100c90 calls (a context saved and restored around
    // it); that completion stays compiled.
    // Its sibling 165c60/165c7c/165cf8 (the town prompt layer) has the same entries.
    const bool bracketed=((layerType==0x165d30 && objectType==0x165d4c && jobType==0x165dc8) ||
                          (layerType==0x165c60 && objectType==0x165c7c && jobType==0x165cf8)) &&
        value<uint32_t>(rt,objectType+0x18)==0x3b3150 && value<uint32_t>(rt,jobType+0x0c)==0x3b31c0 && value<uint32_t>(rt,jobType+0x14)==0x44a540 &&
        value<uint32_t>(rt,objectType+0x10)==0x2ef0f0 && thunk(0x3b3150,0x2ec9c0,0xffe0) && thunk(0x3b31c0,0x2ec9a0,0xff50) &&
        value<uint32_t>(rt,0x44a58c)==(0x0c000000u|(0x2eca00u>>2));
    // The field pause's layer (166fe0/166ffc/167078): the event layer's job entries
    // (3b31c0, 3b31d0 -> 2eca00, the base completion 2eca00) and the base teardown
    // 2ef0f0 as object +10; only its destructors (+8) are its own.
    // Its sibling 166f20/166f3c/166fb8 (the pause's second layer) has the same entries.
    // The camp menu's layers (types 167730, 167470, 167380, 1682f0, each with
    // its own object/job types) carry exactly these entries too: the entries,
    // not the type addresses, define the layer, so any layer with them is one.
    const auto slots=[&](uint32_t type,std::initializer_list<std::pair<uint32_t,uint32_t>> expected){
        for(const auto &[at,entry]:expected)if(value<uint32_t>(rt,type+at)!=entry)return false;return true;};
    // The town exit prompt's layer (15fc60/15fc7c/15fcf8, "Exit" at the city's
    // left edge) has these entries too, except that its producer is 3afca0
    // (object +18 = thunk 3b31b0): FlushCache(0) (137460, a native kernel call),
    // then the base producer 2ec9c0. Both jal words are checked.
    const auto jal=[&](uint32_t at,uint32_t target){return value<uint32_t>(rt,at)==(0x0c000000u|(target>>2));};
    // Map 446's layer (15fd30/15fd4c/15fdc8) has a second copy of that producer, 3b2fd0 behind thunk 3b3180, word for word:
    // the producer is admitted by its code (prologue, both calls, the argument moves), wherever it is.
    const auto flushing=[&](uint32_t at){return value<uint32_t>(rt,at)==0x27bdffe0u && value<uint32_t>(rt,at+4)==0xffbf0010u && value<uint32_t>(rt,at+8)==0x7fb00000u &&
        value<uint32_t>(rt,at+0xc)==0x0080802du && jal(at+0x10,0x137460) && value<uint32_t>(rt,at+0x14)==0x0000202du && jal(at+0x18,0x2ec9c0) && value<uint32_t>(rt,at+0x1c)==0x0200202du;};
    const uint32_t producer=value<uint32_t>(rt,jobType+0x18),producerThunk=value<uint32_t>(rt,objectType+0x18);
    const bool flushingProducer=producer>=0x100000 && producer<0x2000000 && producerThunk>=0x100000 && producerThunk<0x2000000 &&
        thunk(producerThunk,producer,0xffe0) && flushing(producer);
    // Overlays carry their own copies of these entries (mod010's layer 1693d0:
    // helpers at 494c10.., thunks at 495140..): an entry is admitted by its code,
    // the helper's exact words or a thunk's target and adjustment, wherever it is.
    const auto code=[&](uint32_t entry,std::initializer_list<uint32_t> words){uint32_t at=entry;
        for(auto word:words){if(value<uint32_t>(rt,at)!=word)return false;at+=4;}return true;};
    const auto returns3=[&](uint32_t at){return code(at,{0x03e00008u,0x24020003u});};
    const auto empty=[&](uint32_t at){return code(at,{0x03e00008u,0x00000000u});};
    const auto colourSetter=[&](uint32_t at){return code(at,{0x24030001u,0xa0830050u,0xe48c0020u,0x3c033f80u,0xe48d0024u,0xe48e0028u,0x03e00008u,0xac83002cu});};
    const auto thunkAt=[&](uint32_t slot,uint32_t target,uint16_t adjust){const auto at=value<uint32_t>(rt,slot);return at>=0x100000 && at<0x2000000 && thunk(at,target,adjust);};
    const bool baseProducer=thunkAt(objectType+0x18,0x2ec9c0,0xffe0) && value<uint32_t>(rt,jobType+0x18)==0x2ec9c0;
    // The completion is the base 2eca00, or the mod001 layer 15a510's 2f2390 (the
    // mod003 layer 15fef0 on map 79 of the Lost Forest: job +10 = thunk 3b3130):
    // the base 2eca00 first, then the layer's deferred actions by flag (+678..+680,
    // its type's +bc..+e0 methods), scalar and compiled. Its prologue is checked.
    const bool baseCompletion=value<uint32_t>(rt,jobType+0x14)==0x2eca00 && thunkAt(jobType+0x10,0x2eca00,0xffe0);
    // mod028's battle layer 16ec80 (16ec9c/16ed18) has its own copy of that completion, 3830d0
    // (the same prologue, base call and +678..+680 flags), behind thunk 44d570.
    const auto deferredAt=[&](uint32_t completion){return value<uint32_t>(rt,jobType+0x14)==completion && thunkAt(jobType+0x10,completion,0xffe0) &&
        code(completion,{0x27bdffe0u,0xffbf0010u,0x7fb00000u,0x0c0bb280u,0x0080802du});};
    // Map 446's layer 15fd30 has a third copy, 467f30 behind thunk 3b3190 (its flags at +744..+749): a completion is
    // admitted by that prologue and base call wherever it is.
    const uint32_t completionAt=value<uint32_t>(rt,jobType+0x14);
    const bool deferredCompletion=deferredAt(0x2f2390) || deferredAt(0x3830d0) || (completionAt>=0x100000 && completionAt<0x2000000 && deferredAt(completionAt));
    // The bracketed completion 44a540 (two 100c90 calls around the base 2eca00, kept compiled; see the layer 165d30 above)
    // behind thunk 44a710: maps 329, 333, 432, 433's layer 168010/16802c/1680a8, otherwise the pause's entries.
    // mod024's Spring page (Serdberg map 109, layer 16db40) has a copy at 4a45d0 behind thunk 4a4d30, word for word: the
    // completion is admitted by its whole code wherever it is.
    const auto bracketedCode=[&](uint32_t at){return at>=0x100000 && at<0x2000000 && code(at,{0x27bdffa0u,0x3c010049u,0xffbf0050u,0x7fb40040u,0x7fb30030u,
        0x0080a02du,0x7fb20020u,0x00a0982du,0x7fb10010u,0x00c0902du,0x7fb00000u,0x8c22e048u,0x8c440078u,0x0c040324u,0x00e0882du,0x0040802du,0x0280202du,
        0x0260282du,0x0240302du,0x0c0bb280u,0x0220382du,0x0c040324u,0x0200202du,0xdfbf0050u,0x7bb40040u,0x7bb30030u,0x7bb20020u,0x7bb10010u,0x7bb00000u,
        0x03e00008u,0x27bd0060u});};
    const bool bracketedCompletion=(value<uint32_t>(rt,jobType+0x14)==0x44a540 && thunkAt(jobType+0x10,0x44a540,0xffe0) && jal(0x44a58c,0x2eca00)) ||
        (thunkAt(jobType+0x10,completionAt,0xffe0) && bracketedCode(completionAt));
    // Object +10, the teardown: the base 2ef0f0, or (map 2's overlay layer 168b70) a thunk to a wrapper that only calls
    // 2ef0f0 on the same object (a0 + 20 undoing the thunk's - 20).
    const uint32_t teardown=value<uint32_t>(rt,objectType+0x10);uint32_t wrapper=0;
    if(teardown>=0x100000 && teardown<0x2000000 && (value<uint32_t>(rt,teardown)>>26)==2)wrapper=(teardown&0xf0000000u)|((value<uint32_t>(rt,teardown)&0x3ffffffu)<<2);
    // The Sealstones guide's layer 16c5a0 (mod021, Sealstones > Guide > a topic): a wrapper 49ebb0 that calls 2ef0f0 on the
    // same object first (s1 = a0, a0 = s1 + 20), then releases its own resources (+7cc, +7dc, +7c8; teardown only).
    const bool baseTeardown=teardown==0x2ef0f0 || (wrapper>=0x100000 && wrapper<0x2000000 && thunk(teardown,wrapper,0xffe0) &&
        (code(wrapper,{0x27bdfff0u,0xffbf0000u,0x0c000000u|(0x2ef0f0u>>2),0x24840020u,0xdfbf0000u,0x03e00008u}) ||
         code(wrapper,{0x27bdffb0u,0xffbf0040u,0x7fb30030u,0x7fb20020u,0x7fb10010u,0x0080882du,0x7fb00000u,0x0c000000u|(0x2ef0f0u>>2),0x26240020u})));
    const bool pause=slots(layerType,{{0xc,0x2c00a0},{0x10,0x2c0070},{0x14,0x2c0040},{0x18,0x2bffe0}}) &&
        returns3(value<uint32_t>(rt,objectType+0xc)) && empty(value<uint32_t>(rt,objectType+0x14)) && colourSetter(value<uint32_t>(rt,objectType+0x1c)) &&
        empty(value<uint32_t>(rt,jobType+0x8)) && value<uint32_t>(rt,jobType+0x1c)==0x2ec9a0 &&
        (baseProducer || flushingProducer) && baseTeardown &&
        thunkAt(jobType+0x0c,0x2ec9a0,0xff50) && (baseCompletion || deferredCompletion || bracketedCompletion);
    if(value<uint32_t>(rt,layer)!=0x152060 || (!base && !story && !field && !message && !event && !bracketed && !pause) ||
       value<uint8_t>(rt,layer+0x83)!=1 || value<uint8_t>(rt,layer+0xca)!=2)
        throw std::runtime_error(std::format("unported native UI layer type/build mode: layer={:x} types={:x}/{:x}/{:x}/{:x} mode83={} modeca={}",
            layer,value<uint32_t>(rt,layer),value<uint32_t>(rt,layer+0x10),value<uint32_t>(rt,layer+0x20),value<uint32_t>(rt,layer+0xb0),
            value<uint8_t>(rt,layer+0x83),value<uint8_t>(rt,layer+0xca)));
    const auto current=value<uint32_t>(rt,0x35ddf8),object=layer+0x20;
    if(value<uint8_t>(rt,object+0x65)!=1 || value<uint32_t>(rt,current+0x40ac)!=object || value<uint8_t>(rt,current+0x40dd)!=1)
        throw std::runtime_error("native UI layer escaped its pending scene object");
    NativeUiLayer result{layer,object};result.type=layerType;std::set<uint32_t> seen;
    for(uint32_t element=value<uint32_t>(rt,layer+8);element!=layer;element=value<uint32_t>(rt,element+8)){
        if(!seen.insert(element).second || seen.size()>4096)throw std::runtime_error("native UI layer has an invalid child cycle");
        record(rt,element,0x40);
        if(value<uint32_t>(rt,element+0x14)!=layer)throw std::runtime_error("native UI element has a different layer owner");
        // 2eca00 builds a child only with +39, +3d and +3f set; +3b stays from an earlier build when +3f hides it.
        if(!value<uint8_t>(rt,element+0x39) || !value<uint8_t>(rt,element+0x3d) || !value<uint8_t>(rt,element+0x3f) || !value<uint8_t>(rt,element+0x3b))continue;
        if(value<uint32_t>(rt,element)==0x15a1b0 || value<uint32_t>(rt,element)==0x15ac30 ||
           value<uint32_t>(rt,element)==0x15aa20 || value<uint32_t>(rt,element)==0x167560 || value<uint32_t>(rt,element)==0x171ab0 || value<uint32_t>(rt,element)==0x1713b0 || value<uint32_t>(rt,element)==0x15a200 || value<uint32_t>(rt,element)==0x15a660 || value<uint32_t>(rt,element)==0x15ad60 ||
           value<uint32_t>(rt,element)==0x168410 || value<uint32_t>(rt,element)==0x168440 || value<uint32_t>(rt,element)==0x169fc0 || value<uint32_t>(rt,element)==0x169f90 || value<uint32_t>(rt,element)==0x169f60 ||
           value<uint32_t>(rt,element)==0x169f00 || value<uint32_t>(rt,element)==0x169f30 || value<uint32_t>(rt,element)==0x16a5e0 || value<uint32_t>(rt,element)==0x15a420 ||
           value<uint32_t>(rt,element)==0x15a4e0 || value<uint32_t>(rt,element)==0x15ac60 || value<uint32_t>(rt,element)==0x15fff0 || ((value<uint32_t>(rt,element)==0x16edd0 || value<uint32_t>(rt,element)==0x176570) && value<uint32_t>(rt,value<uint32_t>(rt,element)+0x20)==0x2f1230) ||
           ((value<uint32_t>(rt,element)==0x16ee00 || value<uint32_t>(rt,element)==0x1765a0) && value<uint32_t>(rt,value<uint32_t>(rt,element)+0x20)==0x2e9640)){   // the battle window, stage 4's 1765a0 (base builder 2e9640)
            auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);auto *o=d?vp2s::nativeCast<UiWindowOwner>(&d->host()):nullptr;
            const auto captured=o?o->nativeUiWindows().window(element):nullptr;
            if(!captured)throw std::runtime_error("native window has no finished scalar snapshot");
            auto item=std::make_shared<NativeUiText>();item->element=element;item->window=captured;result.texts.push_back(std::move(item));continue;
        }
        if(value<uint32_t>(rt,element)==0x168940){
            auto item=std::make_shared<NativeUiText>();item->element=element;item->additiveTriangles=nativeChapterBar(rt,element);
            result.texts.push_back(std::move(item));continue;
        }
        if(value<uint32_t>(rt,element)==0x167820 || value<uint32_t>(rt,element)==0x1688e0 || value<uint32_t>(rt,element)==0x168910 || value<uint32_t>(rt,element)==0x165e00 || value<uint32_t>(rt,element)==0x165c30 || value<uint32_t>(rt,element)==0x1683e0 || value<uint32_t>(rt,element)==0x167cf0 || value<uint32_t>(rt,element)==0x167ef0 || value<uint32_t>(rt,element)==0x167c00 || value<uint32_t>(rt,element)==0x167df0 || value<uint32_t>(rt,element)==0x16d010 || value<uint32_t>(rt,element)==0x16d040 || value<uint32_t>(rt,element)==0x168e10 ||
           value<uint32_t>(rt,element)==0x166ef0 || value<uint32_t>(rt,element)==0x1670a0 || value<uint32_t>(rt,element)==0x167b50 || value<uint32_t>(rt,element)==0x167b80 ||
           value<uint32_t>(rt,element)==0x167fe0 || value<uint32_t>(rt,element)==0x167b20 || value<uint32_t>(rt,element)==0x167bd0 || value<uint32_t>(rt,element)==0x16d780 || value<uint32_t>(rt,element)==0x16d5b0 || value<uint32_t>(rt,element)==0x16be30 || value<uint32_t>(rt,element)==0x16c4a0 || value<uint32_t>(rt,element)==0x16c2e0 || value<uint32_t>(rt,element)==0x16c190 || value<uint32_t>(rt,element)==0x16d7e0 || value<uint32_t>(rt,element)==0x16d7b0 || value<uint32_t>(rt,element)==0x16c2b0 || value<uint32_t>(rt,element)==0x16b100){
            auto captured=plate(element);if(!captured)throw std::runtime_error("native name plate has no finished snapshot");
            // Widescreen: a shop's category icons (16d040) in their own shape. The game draws their 29 x 29 pictures 30 x 30 on
            // its 512-wide frame, whose pixels are 7/6 as wide as high, in 4:3 as well: the orb was no circle.
            if(value<uint32_t>(rt,element)==0x16d040 && widescreenRequested()){auto icon=std::make_shared<NativeUiText>(*captured);
                for(auto &s:icon->icons)uiNarrowSprite(s,6.f/7.f);captured=std::move(icon);}
            result.texts.push_back(std::move(captured));continue;
        }
        if(value<uint32_t>(rt,element)==0x15a690){
            auto captured=text(element);if(!captured || !captured->iconsCaptured || !captured->glyphs.empty())throw std::runtime_error("native image element has no finished sprite snapshot");
            result.texts.push_back(std::move(captured));continue;
        }
        if(value<uint32_t>(rt,element)==0x15a8f0){   // the "reading from the disc" sign's dim, panel and frame
            const auto sign=value<uint32_t>(rt,0x35ec00),display=value<uint32_t>(rt,0x35de60);
            if(sign<0x100000 || value<uint32_t>(rt,sign)!=0x15a9e0 || display<0x100000)throw std::runtime_error("native disc sign has no owner");
            auto parts=nativeDiscSign({value<uint32_t>(rt,sign+0x14),value<uint32_t>(rt,sign+0x18),value<uint32_t>(rt,sign+0x1c),value<uint32_t>(rt,sign+0x20),
                value<uint32_t>(rt,sign+0x30),value<int16_t>(rt,display+0x3c6c),value<int16_t>(rt,display+0x3c6e)});
            for(auto &part:parts){part.element=element;part.type=0x15a8f0;part.iconsCaptured=true;result.texts.push_back(std::make_shared<NativeUiText>(std::move(part)));}
            continue;
        }
        type(rt,element);auto captured=text(element);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES")){
            static unsigned traced=0;
            if(traced++<4){
                const auto control=value<uint32_t>(rt,element)==0x15a350?0u:value<uint32_t>(rt,element+0x100);
                if(control){
                    const auto count=value<uint32_t>(rt,control+0x28),sprites=value<uint32_t>(rt,control+0x24);
                    std::fprintf(stderr,"[vp2s:UI] text=%x reveal=%x inline-count=%u capacity=%u sprites=%x\n",element,value<uint32_t>(rt,element+0x74),count,value<uint32_t>(rt,control+0x2c),sprites);
                    if(count && count<=16){record(rt,sprites,count*0x70);
                        for(uint32_t i=0;i<count;++i){const auto sprite=sprites+i*0x70;
                            std::fprintf(stderr,"[vp2s:UI] inline sprite=%x enabled=%u item=%x fis=%x dtt=%x parts=%x part=%u\n",sprite,value<uint8_t>(rt,sprite+0x66),value<uint32_t>(rt,sprite+0x68),value<uint32_t>(rt,sprite),value<uint32_t>(rt,sprite+4),value<uint32_t>(rt,sprite+8),value<uint16_t>(rt,sprite+0x54));}
                    }
                }
            }
        }
        if(!captured || captured->inlineImages)throw std::runtime_error("native UI layer has uncaptured text/inline images");
        const auto control=value<uint32_t>(rt,element)==0x15a350?0u:value<uint32_t>(rt,element+0x100);
        if(control && value<int32_t>(rt,control+0x2c)>0 && value<int32_t>(rt,control+0x28)>0 && !captured->iconsCaptured)
            throw std::runtime_error("native UI layer has uncaptured button sprites");
        for(const auto &glyph:captured->glyphs)if(!glyph.placed)throw std::runtime_error("native UI layer has an unfinished glyph placement");
        result.texts.push_back(std::move(captured));
    }
    return result;
}
// Event name plate, builder 465150 path A (from 4653e8 to the join 465ee0),
// transcribed operation by operation on PS2 float words (FPU add/sub truncate,
// mul/div/cvt as ps2f defines them). Four SPRITEs (PRIM 356) over the
// resource image: [X, X+L+16] x [Y-4, Y-4+h1] (rect +b0), a cap of width
// f29 = 0.85*w, times 0.75 with the half-width flag (rect +150), then the
// second row shifted left by f29 (rect +140 and the cap again). Two flat
// strips (PRIM 244) from the rectangle writer 475050, dark then light.
NativeUiText nativeNamePlate(const NativeNamePlateInputs &in,std::shared_ptr<const bozo::render::Texture> picture,std::shared_ptr<const bozo::render::Texture> iconPicture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto W=[](float v){return std::bit_cast<uint32_t>(v);};
    const auto U=[](uint16_t v){return F::fromInt(v);};
    const uint32_t k16=W(16.f),k4=W(4.f),k2=W(2.f),k28=W(28.f),k512=W(512.f),k640=W(640.f),k085=0x3f59999au,k075=0x3f400000u;
    const auto &r1=in.rects[0],&r3=in.rects[1],&r2=in.rects[2];
    // UV helper 410c30: (1<<log2)/256 times each table coordinate, truncated.
    const auto su=D(F::fromInt(1u<<in.log2Width),W(256.f)),sv=D(F::fromInt(1u<<in.log2Height),W(256.f));
    const auto uv=[&](const std::array<uint16_t,6> &r){return std::array<int32_t,4>{I(M(su,U(r[0]))),I(M(sv,U(r[1]))),I(M(su,U(r[2]))),I(M(sv,U(r[3])))};};
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    NativeUiText out;
    const auto sprite=[&](int32_t x0,int32_t y0,int32_t x1,int32_t y1,const std::array<uint16_t,6> &r){
        const auto t=uv(r);NativeUiSprite s;s.colour=in.colour;s.depth=in.depth;s.picture=picture;
        s.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
        s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));};
    const auto X=in.x,Y=in.y,L=in.length;
    if(in.pathB){
        // 465b38: rect +140 over [X, X+L] (reversed when mirrored) and rows [Y-4, Y-4+h];
        // then the cap, rect +150, 0.85*h150 wide (x0.75 with the flag), at the far end over
        // the same rows. No strips; the tail at 465ee0 is shared with path A.
        const auto f20=A(X,L);const auto f26=in.mirror?f20:X,far=in.mirror?X:f20;
        const auto f28=S(Y,k4),f27=A(f28,U(r3[5]));const auto y0=I(M(k16,f28)),y1=I(M(k16,f27));
        sprite(I(M(k16,f26)),y0,I(M(k16,far)),y1,r3);
        const auto cap=in.narrowCap?M(k075,M(k085,U(r2[5]))):M(k085,U(r2[5]));
        sprite(I(M(k16,far)),y0,I(M(k16,in.mirror?S(far,cap):A(far,cap))),y1,r2);
        if(!in.icon)return out;
    }else{
    const auto f20=A(X,L);auto f25=S(Y,k4);auto f26=A(k16,f20);const auto f27=A(f25,U(r1[5]));
    const auto row1y0=I(M(k16,f25));
    sprite(I(M(k16,X)),row1y0,I(M(k16,f26)),I(M(k16,f27)),r1);
    const auto f29=in.narrowCap?M(k075,M(k085,U(r2[4]))):M(k085,U(r2[4]));
    {const auto x0=I(M(k16,f26));f26=A(f26,f29);sprite(x0,row1y0,I(M(k16,f26)),I(M(k16,A(f25,U(r2[5])))),r2);}
    const auto g27=S(X,f29);f25=A(S(Y,k4),U(r1[5]));f26=A(k16,A(g27,L));const auto f28=A(f25,U(r3[5]));
    const auto row2y0=I(M(k16,f25));
    sprite(I(M(k16,g27)),row2y0,I(M(k16,f26)),I(M(k16,f28)),r3);
    {const auto x0=I(M(k16,f26));f26=A(f26,f29);sprite(x0,row2y0,I(M(k16,f26)),I(M(k16,A(f25,U(r2[5])))),r2);}
    // Strips: integer writer coordinates; the writer adds the screen origin.
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const int32_t ox=0x800-half(in.frameWidth),oy=0x800-half(in.frameHeight);
    const auto fox=F::fromInt(uint32_t(ox)),foy=F::fromInt(uint32_t(oy));
    const auto s27=S(A(X,D(M(k512,A(k16,in.tailOffset)),k640)),fox);
    const auto s26=S(f20,fox),s25=S(A(k28,Y),foy),s2=A(k2,s25);
    const float depth=float(in.depth);const uint32_t alpha=in.colour&0xff000000u;
    const auto strip=[&](int32_t x0,int32_t y0,int32_t x1,int32_t y1,uint32_t rgb){
        const auto v=[&](int32_t x,int32_t y){bozo::render::Vertex p{};p.x=float(x+ox);p.y=float(y+oy);p.z=depth;p.rgba=alpha|rgb;return p;};
        const auto a=v(x0,y0),b=v(x1,y0),c=v(x0,y1),d=v(x1,y1);out.alphaTriangles.insert(out.alphaTriangles.end(),{a,b,c,b,d,c});};
    strip(I(A(k2,s27)),I(s2),I(A(k2,s26)),I(A(k2,s2)),0x010101u);
    strip(I(s27),I(s25),I(s26),I(s2),0xf8f8f8u);
    }
    if(in.icon){
        // x0 = 16+X, x1 = x0 + 0.85*w (w x0.75 with the flag); y0 = ((Y + s0/2) - 0.85*h/2) - 8, y1 = y0 + h.
        const auto &r=in.iconRect;
        const auto iu=D(F::fromInt(1u<<in.iconLog2Width),W(256.f)),iv=D(F::fromInt(1u<<in.iconLog2Height),W(256.f));
        const std::array<int32_t,4> t{I(M(iu,U(r[0]))),I(M(iv,U(r[1]))),I(M(iu,U(r[2]))),I(M(iv,U(r[3])))};
        auto w=U(r[4]);if(in.narrowCap)w=M(w,k075);
        const auto half=in.textSize>=0?in.textSize>>1:(in.textSize+1)>>1;
        // Mirrored (layer +2ac bit 0, 4660f4): at the far end, x0 = (X+L) - (16 + w), width w (no 0.85),
        // y0 = (Y + s0/2) - (h >> 1) (integer halving, no -8).
        const auto x0=in.mirror?S(A(X,L),A(k16,w)):A(k16,X),x1=in.mirror?A(x0,w):A(x0,M(k085,w));
        const auto y0=in.mirror?S(A(Y,F::fromInt(uint32_t(half))),F::fromInt(uint32_t(r[5]>>1))):S(S(A(Y,F::fromInt(uint32_t(half))),D(M(k085,U(r[5])),k2)),W(8.f));
        const auto y1=A(y0,U(r[5]));
        const uint32_t alpha=(F::toInt(M(in.alpha,in.alphaScale))&0xff)<<24;
        const float iw=float(1u<<in.iconLog2Width)*16,ih=float(1u<<in.iconLog2Height)*16;
        NativeUiSprite s;s.colour=alpha|0x808080u;s.depth=in.depth;s.picture=std::move(iconPicture);
        s.fixedCorners={std::array<int32_t,2>{I(M(k16,x0)),I(M(k16,y0))},{I(M(k16,x1)),I(M(k16,y0))},{I(M(k16,x0)),I(M(k16,y1))},{I(M(k16,x1)),I(M(k16,y1))}};
        s.uv={float(t[0])/iw,float(t[1])/ih,float(t[2])/iw,float(t[3])/ih};out.lateIcons.push_back(std::move(s));
    }
    return out;
}
// Builder 449580 (after 449790), on PS2 float words: y0 = 16*(top-6), y1 = y0 +
// 16*(h+5) (h of rect +a0); the centre is rect +a0 from left to the middle
// 0.5*(left+right) and mirrored (u1..u0) from there to right; the wings are
// rect +90 over [left-w, left] and, mirrored, [right, right+w].
NativeUiText nativeOrnament(const NativeOrnamentInputs &in,std::shared_ptr<const bozo::render::Texture> picture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto W=[](float v){return std::bit_cast<uint32_t>(v);};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    const uint32_t k16=W(16.f),k6=W(6.f),kHalf=W(0.5f);
    const auto &centre=in.rects[0],&wing=in.rects[1];
    const auto su=D(F::fromInt(1u<<in.log2Width),W(256.f)),sv=D(F::fromInt(1u<<in.log2Height),W(256.f));
    const auto uv=[&](const std::array<uint16_t,6> &r){return std::array<int32_t,4>{I(M(su,U(r[0]))),I(M(sv,U(r[1]))),I(M(su,U(r[2]))),I(M(sv,U(r[3])))};};
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    const auto y0f=M(k16,S(in.top,k6));const auto y0=I(y0f),y1=I(A(y0f,M(k16,U(uint32_t(centre[5])+5))));
    const auto xL=I(M(k16,in.left)),xR=I(M(k16,in.right)),xM=I(M(k16,M(kHalf,A(in.left,in.right))));
    const auto xC=I(M(k16,S(in.left,U(wing[4])))),xD=I(M(k16,A(in.right,U(wing[4]))));
    NativeUiText out;
    const auto sprite=[&](int32_t x0,int32_t x1,const std::array<uint16_t,6> &r,bool mirrored){
        const auto t=uv(r);NativeUiSprite s;s.colour=in.colour;s.depth=in.depth;s.picture=picture;
        s.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
        s.uv={float(mirrored?t[2]:t[0])/texW,float(t[1])/texH,float(mirrored?t[0]:t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));};
    sprite(xL,xM,centre,false);sprite(xM,xR,centre,true);sprite(xC,xL,wing,false);sprite(xR,xD,wing,true);
    return out;
}
// Builder 4489b0 after 448d70: the cap (rect +160) over [x1-cap, x1] and the
// body (rect +170) over [x1, right], both over [y0, y1], on PS2 float words.
NativeUiText nativeBar(const NativeBarInputs &in,std::shared_ptr<const bozo::render::Texture> picture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto W=[](float v){return std::bit_cast<uint32_t>(v);};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    const uint32_t k16=W(16.f);
    const auto su=D(F::fromInt(1u<<in.log2Width),W(256.f)),sv=D(F::fromInt(1u<<in.log2Height),W(256.f));
    const auto uv=[&](const std::array<uint16_t,6> &r){return std::array<int32_t,4>{I(M(su,U(r[0]))),I(M(sv,U(r[1]))),I(M(su,U(r[2]))),I(M(sv,U(r[3])))};};
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    const auto y0=I(M(k16,in.y0)),y1=I(M(k16,in.y1));
    const auto xa=I(M(k16,S(in.x1,in.cap))),xb=I(M(k16,in.x1)),xc=I(M(k16,in.right));
    NativeUiText out;
    const auto sprite=[&](int32_t x0,int32_t x1,const std::array<uint16_t,6> &r){
        const auto t=uv(r);NativeUiSprite s;s.colour=in.colour;s.depth=in.depth;s.picture=picture;
        s.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
        s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));};
    sprite(xa,xb,in.rects[0]);sprite(xb,xc,in.rects[1]);
    return out;
}
// Pause logo 4514f0 on PS2 float words: x0 = 16x, y0 = 16y, x1 = 16(x + w),
// y1 = 16(y + h) with w, h of rect +30; UVs as 410c30.
NativeUiText nativePauseLogo(const NativePauseLogoInputs &in,std::shared_ptr<const bozo::render::Texture> picture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto W=[](float v){return std::bit_cast<uint32_t>(v);};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    const uint32_t k16=W(16.f);const auto &r=in.rect;
    const auto su=D(F::fromInt(1u<<in.log2Width),W(256.f)),sv=D(F::fromInt(1u<<in.log2Height),W(256.f));
    const std::array<int32_t,4> t{I(M(su,U(r[0]))),I(M(sv,U(r[1]))),I(M(su,U(r[2]))),I(M(sv,U(r[3])))};
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    const auto x0=I(M(k16,in.x)),y0=I(M(k16,in.y)),x1=I(M(k16,A(in.x,U(r[4])))),y1=I(M(k16,A(in.y,U(r[5]))));
    NativeUiText out;NativeUiSprite s;s.colour=in.colour;s.depth=in.depth;s.picture=std::move(picture);
    s.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
    s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));
    return out;
}
std::array<int32_t,4> nativePictureUv(const std::array<uint16_t,6> &r,unsigned log2Width,unsigned log2Height){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    const uint32_t k256=std::bit_cast<uint32_t>(256.f);
    const auto su=F::div(F::fromInt(1u<<log2Width),k256,flags),sv=F::div(F::fromInt(1u<<log2Height),k256,flags);
    // 410c30 stores each with sh: the low 16 bits, read back by lh.
    const auto h=[](int32_t v){return int32_t(int16_t(v));};
    return {h(I(M(su,U(r[0])))),h(I(M(sv,U(r[1])))),h(I(M(su,U(r[2])))),h(I(M(sv,U(r[3]))))};
}
// Picture 4689f0 on PS2 float words, in its order.
NativeUiText nativePicture(const NativePictureInputs &in,std::shared_ptr<const bozo::render::Texture> picture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    constexpr uint32_t k08=0x3f4ccccdu,kY=0x3f88ca11u,k16=0x41800000u,k128=0x43000000u,k2p31=0x4f000000u;
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const auto ox=U(uint32_t(0x800-half(in.frameWidth))),oy=U(uint32_t(0x800-half(in.frameHeight)));
    const auto x=A(in.layerX,in.x),y=A(in.layerY,in.y);
    const auto w=M(U(in.rect[4]),in.scale),h=M(U(in.rect[5]),in.scale);
    const auto x1=A(ox,M(k08,A(x,w))),y1=A(oy,M(kY,A(y,h)));
    const auto x0=A(ox,M(k08,x)),y0=A(oy,M(kY,y));
    // Alpha: (element +28 x layer +e0) / 128, converted unsigned (c.ole 2^31), its low byte in the top of the colour.
    const auto a=D(M(in.alpha,in.layerAlpha),k128);
    const uint32_t alpha=std::bit_cast<float>(k2p31)<=std::bit_cast<float>(a)?uint32_t(I(S(a,k2p31)))|0x80000000u:uint32_t(I(a));
    const auto t=nativePictureUv(in.rect,in.log2Width,in.log2Height);
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    NativeUiText out;NativeUiSprite s;s.colour=0x808080u|alpha<<24;s.depth=in.depth;s.picture=std::move(picture);
    const auto X0=I(M(k16,x0)),Y0=I(M(k16,y0)),X1=I(M(k16,x1)),Y1=I(M(k16,y1));
    if(X0<0 || Y0<0 || X1<0 || Y1<0 || X0>0xffff || Y0>0xffff || X1>0xffff || Y1>0xffff)throw std::runtime_error("native picture element outside the GS window");
    s.fixedCorners={std::array<int32_t,2>{X0,Y0},{X1,Y0},{X0,Y1},{X1,Y1}};
    s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));
    return out;
}
NativeNameTabEdges nativeNameTabEdges(const NativeNameTabInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    constexpr uint32_t k512=0x44000000u,k640=0x44200000u;
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const auto ox=F::fromInt(uint32_t(0x800-half(in.frameWidth)));
    const auto right=A(in.extra,A(in.layerX,in.width));
    return {A(D(M(k512,in.layerX),k640),ox),A(ox,D(M(k512,right),k640))};
}
std::vector<bozo::render::Vertex> nativeNameTabStrip(const NativeNameTabInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    constexpr uint32_t k16=0x41800000u,k24=0x41c00000u,k48=0x42400000u,k384=0x43c00000u,kY=0x44003d70u,k480=0x43f00000u,k2p31=0x4f000000u;
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const auto oy=F::fromInt(uint32_t(0x800-half(in.frameHeight)));
    const auto e=nativeNameTabEdges(in);const auto L=e.left,R=e.right;
    const auto Yf=A(D(M(kY,in.layerY),k480),oy);
    const uint32_t a=in.alpha;
    const uint32_t alpha=std::bit_cast<float>(k2p31)<=std::bit_cast<float>(a)?uint32_t(I(S(a,k2p31)))|0x80000000u:uint32_t(I(a));
    const uint32_t inner=(alpha<<24)|0x2b41adu,outer=0x2b41adu;
    const auto left=M(k16,S(L,k24)),top=M(k16,A(k24,Yf));
    const int32_t xs[4]={I(left),I(A(k384,left)),I(M(k16,R)),I(M(k16,A(k24,R)))},yt=I(top),yb=I(A(k48,top));
    for(auto v:{xs[0],xs[1],xs[2],xs[3],yt,yb})if(v<0 || v>0xffff)throw std::runtime_error("native name tab strip outside the GS window");
    bozo::render::Vertex v[8]{};
    for(unsigned k=0;k<8;++k){v[k].x=float(xs[k/2])/16;v[k].y=float(k&1?yb:yt)/16;v[k].z=float(in.depth);v[k].rgba=k<2 || k>=6?outer:inner;}
    std::vector<bozo::render::Vertex> out;for(unsigned i=0;i+2<8;++i)out.insert(out.end(),{v[i],v[i+1],v[i+2]});
    return out;
}
// 46cb50 path B on PS2 float words, in its order.
NativeUiText nativeNameTab(const NativeNameTabInputs &in,std::shared_ptr<const bozo::render::Texture> picture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    constexpr uint32_t k16=0x41800000u,k2=0x40000000u,k128=0x43000000u,kY=0x44003d70u,k480=0x43f00000u,k2p31=0x4f000000u;
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const auto oy=U(uint32_t(0x800-half(in.frameHeight)));
    const auto e=nativeNameTabEdges(in);const auto L=e.left,R=e.right;
    const auto Yf=A(D(M(kY,in.layerY),k480),oy);
    const uint32_t a=in.alpha;
    const uint32_t alpha=std::bit_cast<float>(k2p31)<=std::bit_cast<float>(a)?uint32_t(I(S(a,k2p31)))|0x80000000u:uint32_t(I(a));
    const auto top=M(k16,S(Yf,k2));const auto Y0=I(top),Y1=I(A(top,M(k16,U(in.cap[5]))));
    const auto wA=U(in.cap[4]);
    int32_t ax0,ax1,bx0,bx1;
    if(in.mirrored){ax0=I(M(k16,A(R,wA)));ax1=I(M(k16,R));bx0=ax1;bx1=I(M(k16,L));}
    else{ax0=I(M(k16,S(L,wA)));ax1=I(M(k16,L));bx0=ax1;bx1=I(M(k16,A(k128,R)));}
    for(auto v:{ax0,ax1,bx1,Y0,Y1})if(v<0 || v>0xffff)throw std::runtime_error("native name tab outside the GS window");
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    NativeUiText out;
    const auto sprite=[&](int32_t x0,int32_t x1,const std::array<uint16_t,6> &r){
        const auto t=nativePictureUv(r,in.log2Width,in.log2Height);NativeUiSprite s;s.colour=0x808080u|alpha<<24;s.depth=in.depth;s.picture=picture;
        s.fixedCorners={std::array<int32_t,2>{x0,Y0},{x1,Y0},{x0,Y1},{x1,Y1}};
        s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));};
    sprite(ax0,ax1,in.cap);sprite(bx0,bx1,in.body);
    return out;
}
NativeSymbolEdges nativeSymbolEdges(const NativeSymbolInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto U=[](uint32_t v){return F::fromInt(v);};
    constexpr uint32_t k16=0x41800000u;
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const auto ox=U(uint32_t(0x800-half(in.frameWidth))),oy=U(uint32_t(0x800-half(in.frameHeight)));
    const auto zero=[](uint32_t v){return (v&0x7fffffffu)==0;};   // c.eq.s with 0
    const auto w=zero(in.width)?U(in.rect[4]):in.width,h=zero(in.height)?U(in.rect[5]):in.height;
    const uint32_t sx=in.wide?0x3f800000u:0x3f4ccccdu,sy=in.wide?0x3f6eeeefu:0x3f88ca11u;
    const auto x=A(in.layerX,in.x),y=A(in.layerY,in.y);
    const auto y0=A(oy,M(sy,y)),y1=A(oy,M(sy,A(h,y))),x0=A(ox,M(sx,x)),x1=A(ox,M(sx,A(w,x)));
    const bool flipped=in.type==1;
    return {sx,M(k16,x0),M(k16,x1),M(k16,flipped?y1:y0),M(k16,flipped?y0:y1)};
}
NativeUiText nativeSymbol(const NativeSymbolInputs &in,std::shared_ptr<const bozo::render::Texture> picture){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    constexpr uint32_t k128=0x43000000u,k2p31=0x4f000000u;
    const auto e=nativeSymbolEdges(in);
    const auto a=D(M(in.alpha,in.layerAlpha),k128);
    const uint32_t alpha=std::bit_cast<float>(k2p31)<=std::bit_cast<float>(a)?uint32_t(I(S(a,k2p31)))|0x80000000u:uint32_t(I(a));
    const uint32_t tint=in.type==1?0x804040u:in.type==0?0x404080u:0x808080u;
    const int32_t X0=I(e.x0),X1=I(e.x1),Ya=I(e.ya),Yb=I(e.yb);
    for(auto v:{X0,X1,Ya,Yb})if(v<0 || v>0xffff)throw std::runtime_error("native symbol outside the GS window");
    const auto t=nativePictureUv(in.rect,in.log2Width,in.log2Height);
    const float texW=float(1u<<in.log2Width)*16,texH=float(1u<<in.log2Height)*16;
    NativeUiText out;NativeUiSprite s;s.colour=tint|alpha<<24;s.depth=in.depth;s.picture=std::move(picture);
    s.fixedCorners={std::array<int32_t,2>{X0,Ya},{X1,Ya},{X0,Yb},{X1,Yb}};
    s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out.icons.push_back(std::move(s));
    return out;
}
NativePlateLine nativePlateLineEdges(const NativePlateLineInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    constexpr uint32_t k16=0x41800000u,k128=0x43000000u,k2p31=0x4f000000u;
    const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
    const uint32_t ox=F::fromInt(uint32_t(0x800-half(in.frameWidth))),oy=F::fromInt(uint32_t(0x800-half(in.frameHeight)));
    const uint32_t sx=in.wide?0x3f800000u:0x3f4ccccdu,sy=in.wide?0x3f6eeeefu:0x3f88ca11u;
    NativePlateLine out;
    out.x0=A(ox,M(sx,A(in.x,in.layerX)));const auto y0=A(oy,M(sy,A(in.y,in.layerY)));
    out.x1=A(out.x0,M(in.width,sx));const auto y1=A(y0,M(in.height,sy));
    out.X0=I(M(k16,out.x0));out.X1=I(M(k16,out.x1));out.Y0=I(M(k16,y0));out.Y1=I(M(k16,y1));
    const auto a=D(M(in.alpha,in.layerAlpha),k128);
    const uint32_t alpha=std::bit_cast<float>(k2p31)<=std::bit_cast<float>(a)?uint32_t(I(S(a,k2p31)))|0x80000000u:uint32_t(I(a));
    out.colour=alpha<<24|0xc0c0c0u;
    return out;
}
std::vector<bozo::render::Vertex> nativePlateLine(const NativePlateLineInputs &in){
    const auto e=nativePlateLineEdges(in);
    for(auto v:{e.X0,e.X1,e.Y0,e.Y1})if(v<0 || v>0xffff)throw std::runtime_error("native plate line outside the GS window");
    bozo::render::Vertex v[4]{};const int32_t xs[4]={e.X0,e.X0,e.X1,e.X1},ys[4]={e.Y0,e.Y1,e.Y0,e.Y1};
    for(unsigned k=0;k<4;++k){v[k].x=float(xs[k])/16;v[k].y=float(ys[k])/16;v[k].z=float(in.depth);v[k].rgba=e.colour;}
    return {v[0],v[1],v[2],v[1],v[2],v[3]};
}
NativeHighlight nativeHighlightEdges(const NativeHighlightInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    constexpr uint32_t k128=0x43000000u,kFifth=0x3e4ccccdu,kQuarter=0x3e800000u;
    const auto a=I(D(M(in.layerAlpha,in.alpha),k128));const auto outer=I(M(kFifth,F::fromInt(uint32_t(a))));
    const auto y=A(in.layerY,in.y),x=A(in.layerX,in.x);
    NativeHighlight out;
    out.y={I(A(in.offsetY,M(in.scaleY,A(y,in.height)))),I(A(in.offsetY,M(y,in.scaleY)))};
    out.x={I(A(in.offsetX,M(x,in.scaleX))),I(A(in.offsetX,M(in.scaleX,A(x,M(kQuarter,in.width))))),I(A(in.offsetX,M(in.scaleX,A(x,in.width))))};
    out.outer=uint32_t(outer)<<24|0x2b51bdu;out.inner=uint32_t(a)<<24|0x2b51bdu;
    return out;
}
std::vector<bozo::render::Vertex> nativeHighlight(const NativeHighlightInputs &in){
    const auto e=nativeHighlightEdges(in);
    for(auto v:{e.x[0],e.x[1],e.x[2],e.y[0],e.y[1]})if(v<0 || v>0xffff)throw std::runtime_error("native highlight outside the GS window");
    bozo::render::Vertex v[6]{};
    for(unsigned k=0;k<6;++k){v[k].x=float(e.x[k/2])/16;v[k].y=float(e.y[k&1])/16;v[k].z=float(in.depth);v[k].rgba=k/2==1?e.inner:e.outer;}
    std::vector<bozo::render::Vertex> out;for(unsigned i=0;i+2<6;++i)out.insert(out.end(),{v[i],v[i+1],v[i+2]});
    return out;
}
NativeShadowFrame nativeShadowFrameEdges(const NativeShadowFrameInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    constexpr uint32_t k8=0x41000000u,kHalf=0x3f000000u,k128=0x43000000u;
    const auto x=A(in.layerX,in.x),y=A(in.layerY,in.y),right=A(x,in.width),bottom=A(y,in.height);
    NativeShadowFrame out;
    out.x={I(A(in.offsetX,M(S(x,k8),in.scaleX))),I(A(in.offsetX,M(x,in.scaleX))),I(A(in.offsetX,M(in.scaleX,right))),I(A(in.offsetX,M(in.scaleX,A(k8,right))))};
    out.y={I(A(in.offsetY,M(S(y,k8),in.scaleY))),I(A(in.offsetY,M(y,in.scaleY))),I(A(in.offsetY,M(in.scaleY,bottom))),I(A(in.offsetY,M(in.scaleY,A(k8,bottom))))};
    out.alpha=uint32_t(I(M(kHalf,D(M(in.layerAlpha,in.alpha),k128))))<<24;
    return out;
}
// 468620's strips, from its table 48dd50: per vertex (x index, y index, colour index), colour 0 transparent black and
// 1 the frame's alpha. Each strip of four is two triangles.
NativeUiText nativeShadowFrame(const NativeShadowFrameInputs &in){
    static constexpr uint8_t table[9][4][3]={
        {{1,0,0},{0,0,0},{1,1,1},{0,1,0}},{{0,1,0},{1,1,1},{0,2,0},{1,2,1}},{{0,2,0},{1,2,1},{0,3,0},{1,3,0}},
        {{1,0,0},{2,0,0},{1,1,1},{2,1,1}},{{1,1,1},{2,1,1},{1,2,1},{2,2,1}},{{1,2,1},{2,2,1},{1,3,0},{2,3,0}},
        {{2,0,0},{3,0,0},{2,1,1},{3,1,0}},{{2,1,1},{3,1,0},{2,2,1},{3,2,0}},{{3,2,0},{2,2,1},{3,3,0},{2,3,0}}};
    const auto e=nativeShadowFrameEdges(in);
    for(unsigned k=0;k<4;++k)if(e.x[k]<0 || e.y[k]<0 || e.x[k]>0xffff || e.y[k]>0xffff)throw std::runtime_error("native shadow frame outside the GS window");
    NativeUiText out;
    for(const auto &strip:table){
        bozo::render::Vertex v[4]{};
        for(unsigned k=0;k<4;++k){v[k].x=float(e.x[strip[k][0]])/16;v[k].y=float(e.y[strip[k][1]])/16;v[k].z=float(in.depth);v[k].rgba=strip[k][2]?e.alpha:0u;}
        out.alphaTriangles.insert(out.alphaTriangles.end(),{v[0],v[1],v[2],v[1],v[2],v[3]});
    }
    return out;
}
// Pause bar 451a60 on PS2 float words. The rectangle writer 475050 (ABE):
// black 0x80000000 from (int x, int y) to (512, int(128 + y)), plus the origin,
// at the layer's depth. Then a Gouraud strip (PRIM 24c) at depth 0xffffaa with
// X = x + originX, Y = y + originY: from 16X (dark 802b1243) through 16X + 2560
// (light 802b51bd) to 16(512 + Y) (dark), the game's own right end, rows 16Y and
// 16Y + 64.
NativeUiText nativePauseBar(const NativePauseBarInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto I=[](uint32_t x){return int32_t(F::toInt(x));};
    const auto W=[](float v){return std::bit_cast<uint32_t>(v);};
    NativeUiText out;
    const auto vertex=[&](float x,float y,uint32_t z,uint32_t rgba){bozo::render::Vertex v{};v.x=x;v.y=y;v.z=float(z);v.rgba=rgba;return v;};
    {const auto x0=I(in.x)+in.originX,y0=I(in.y)+in.originY,x1=0x200+in.originX,y1=I(A(W(128.f),in.y))+in.originY;
     const auto a=vertex(float(x0),float(y0),in.depth,0x80000000u),b=vertex(float(x1),float(y0),in.depth,0x80000000u),
                c=vertex(float(x0),float(y1),in.depth,0x80000000u),d=vertex(float(x1),float(y1),in.depth,0x80000000u);
     out.alphaTriangles.insert(out.alphaTriangles.end(),{a,b,c,b,d,c});}
    const auto X=A(in.x,F::fromInt(uint32_t(in.originX))),Y=A(in.y,F::fromInt(uint32_t(in.originY)));
    const auto k16=W(16.f),x16=M(k16,X),y16=M(k16,Y);
    const auto x0=I(x16),xm=I(A(x16,W(2560.f))),xe=I(M(k16,A(W(512.f),Y))),y0=I(y16),y1=I(A(W(64.f),y16));
    constexpr uint32_t dark=0x802b1243u,light=0x802b51bdu,depth=0xffffaa;
    const bozo::render::Vertex strip[6]={vertex(x0/16.f,y0/16.f,depth,dark),vertex(x0/16.f,y1/16.f,depth,dark),vertex(xm/16.f,y0/16.f,depth,light),
                                          vertex(xm/16.f,y1/16.f,depth,light),vertex(xe/16.f,y0/16.f,depth,dark),vertex(xe/16.f,y1/16.f,depth,dark)};
    for(unsigned i=0;i+2<6;++i)out.alphaTriangles.insert(out.alphaTriangles.end(),{strip[i],strip[i+1],strip[i+2]});
    return out;
}
std::array<NativeUiText,2> nativeDiscSign(const NativeDiscSignInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto W=[](float v){return std::bit_cast<uint32_t>(v);};
    const int32_t screenX=0x800-in.frameWidth/2,screenY=0x800-in.frameHeight/2;
    const auto ox=F::fromInt(uint32_t(screenX)),oy=F::fromInt(uint32_t(screenY));
    // 12.4 positions, truncated as cvt.w.s does; the offsets are added before the frame's origin, as the builder does.
    const auto X=[&](uint32_t v){return float(int32_t(F::toInt(F::mul(W(16.f),A(v,ox),flags))))/16;};
    const auto Y=[&](uint32_t v){return float(int32_t(F::toInt(F::mul(W(16.f),A(v,oy),flags))))/16;};
    const auto vertex=[&](float x,float y,uint32_t rgba){bozo::render::Vertex v{};v.x=x;v.y=y;v.z=float(in.depth);v.rgba=rgba;return v;};
    const auto quad=[&](NativeUiText &out,float x0,float y0,float x1,float y1,uint32_t rgba){
        const auto a=vertex(x0,y0,rgba),b=vertex(x1,y0,rgba),c=vertex(x0,y1,rgba),d=vertex(x1,y1,rgba);
        out.alphaTriangles.insert(out.alphaTriangles.end(),{a,b,c,b,d,c});};
    std::array<NativeUiText,2> out;
    quad(out[0],float(screenX),float(screenY),float(0x800+in.frameWidth/2),float(0x800+in.frameHeight/2),0x60010611u);
    auto &panel=out[1];constexpr uint32_t outer=0x400a0f22u,middle=0x40102152u,line=0x802c499fu;
    const auto half=F::mul(W(0.5f),S(in.bottom,in.top),flags),wide=W(20.f),high=W(6.f);
    const auto l=S(in.left,wide),r=A(wide,in.right),t=S(in.top,high),b=A(high,in.bottom);
    const auto x0=X(l),x1=X(r),y0=Y(t),y1=Y(b),tip0=X(A(in.left,half)),tip1=X(S(in.right,half)),yMiddle=Y(A(in.top,half));
    const bozo::render::Vertex upper[6]={vertex(x0,y1,outer),vertex(x0,y0,outer),vertex(tip0,yMiddle,middle),vertex(x1,y0,outer),vertex(tip1,yMiddle,middle),vertex(x1,y1,outer)};
    const bozo::render::Vertex lower[4]={vertex(x1,y1,outer),vertex(tip1,yMiddle,middle),vertex(x0,y1,outer),vertex(tip0,yMiddle,middle)};
    for(unsigned i=0;i+2<6;++i)panel.alphaTriangles.insert(panel.alphaTriangles.end(),{upper[i],upper[i+1],upper[i+2]});
    for(unsigned i=0;i+2<4;++i)panel.alphaTriangles.insert(panel.alphaTriangles.end(),{lower[i],lower[i+1],lower[i+2]});
    quad(panel,x0,y0,x1,Y(S(in.top,W(4.f))),line);quad(panel,x0,y0,X(S(in.left,W(18.f))),y1,line);
    quad(panel,x0,Y(A(W(4.f),in.bottom)),x1,y1,line);quad(panel,X(A(W(18.f),in.right)),y0,x1,y1,line);
    return out;
}
// Countdown timer HUD (element class 168e10, mod008 build 48fea0; maps 289-321, Rufus's soul). Built once per +3b clear,
// in GS context 2 with ALPHA_2 0x44: REGLIST sprites (PRIM 356, RGBAQ, UV, XYZ2, UV, XYZ2) A and B over the field
// resource image (the frame), a Gouraud strip (PRIM 24c: RGBAQ, XYZ2 x2, three times), then up to five glyph sprites
// (minutes tens unless under 10, minutes, the colon, seconds tens, seconds) over the uploader image the builder's
// 4430c0 call names. The native side observes each register the builder stores (the store words checked, the register
// read from the word) and the uploader query, never the packet; the plate is drawn by the native UI layer.
NativeUiSprite nativeTimerSprite(uint32_t colour,uint64_t uv0,uint64_t xyz0,uint64_t uv1,uint64_t xyz1,uint32_t width,uint32_t height){
    // REGLIST UV: U bits 0-13, V bits 16-29 (texels x16); XYZ2: X bits 0-15, Y bits 16-31 (12.4), Z bits 32-63.
    NativeUiSprite s;s.colour=colour;s.depth=uint32_t(xyz1>>32);
    const auto x0=int32_t(xyz0&0xffff),y0=int32_t((xyz0>>16)&0xffff),x1=int32_t(xyz1&0xffff),y1=int32_t((xyz1>>16)&0xffff);
    s.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
    s.uv={float(uv0&0x3fff)/float(16*width),float((uv0>>16)&0x3fff)/float(16*height),float(uv1&0x3fff)/float(16*width),float((uv1>>16)&0x3fff)/float(16*height)};
    return s;
}
std::vector<bozo::render::Vertex> nativeTimerStrip(const std::array<uint32_t,3> &colours,const std::array<uint64_t,6> &xyz){
    // Six XYZ2 after three RGBAQ (two each), drawn as a triangle strip: triangles (k, k+1, k+2).
    std::array<bozo::render::Vertex,6> v{};
    for(unsigned k=0;k<6;++k){v[k].x=float(xyz[k]&0xffff)/16;v[k].y=float((xyz[k]>>16)&0xffff)/16;v[k].z=float(uint32_t(xyz[k]>>32));v[k].rgba=colours[k/2];}
    std::vector<bozo::render::Vertex> out;for(unsigned k=0;k+2<6;++k)out.insert(out.end(),{v[k],v[k+1],v[k+2]});
    return out;
}
namespace {
struct TimerCapture {
    uint32_t element=0;bool open=false;NativeUiText text;
    std::shared_ptr<const bozo::render::Texture> frame,digits;uint32_t frameW=0,frameH=0,digitsW=0,digitsH=0;
    uint64_t words[5]{};unsigned spriteStage=0;bool late=false;
    std::array<uint32_t,3> stripColours{};std::array<uint64_t,6> stripXyz{};unsigned colours=0,points=0;
};
std::map<const Runtime *,TimerCapture> &timerCaptures(){static std::map<const Runtime *,TimerCapture> m;return m;}
constexpr std::pair<uint32_t,uint32_t> kTimerSites[]={{0x490220,0xfe020000},{0x490228,0xae170008},{0x490258,0xfe020000},{0x4902a4,0xfe020008},
    {0x4902e4,0xfe030000},{0x4902e8,0xfe020008},{0x49033c,0xfe040000},{0x490348,0xae170008},{0x4903ac,0xfe020000},{0x4903b4,0xfe0f0008},
    {0x490404,0xfe030000},{0x490430,0xfe030008},{0x490580,0xfe060000},{0x490584,0xae120008},{0x49058c,0xfe0a0000},{0x490590,0xfe050008},
    {0x490598,0xae130000},{0x49059c,0xfe040008},{0x4905a4,0xfe030000},{0x4905a8,0xae020008},{0x4905b0,0xfe0e0000},{0x4905b4,0xfe0d0008},
    {0x490640,0x0240202d},{0x4909e4,0xfe040000},{0x4909e8,0xae170008},{0x490a14,0xfe030000},{0x490a4c,0xfe030008},{0x490a8c,0xfe040000},
    {0x490a90,0xfe030008},{0x490ad8,0xa2a3003b}};
}
std::optional<bool> nativeTimerInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc<0x490220 || pc>0x490ad8)return std::nullopt;
    const auto site=std::find_if(std::begin(kTimerSites),std::end(kTimerSites),[&](const auto &x){return x.first==pc;});
    if(site==std::end(kTimerSites))return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=site->second)return std::nullopt;   // another overlay at these addresses
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);
    auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
    if(!c || !owner || !textures)throw std::runtime_error("native timer HUD requires its builder");
    auto &cap=timerCaptures()[rt];
    const auto reg=[&](){return c->r[(site->second>>16)&31].ud[0];};   // the register the checked store word names
    if(pc==0x490220){
        // Sprite A's PRIM: the build has passed its gates (+3b clear, the uploader ready) and written ALPHA_2 / TEX0_2.
        const auto element=c->r[21].uw[0];record(rt,element,0x60);
        if(value<uint32_t>(rt,element)!=0x168e10 || reg()!=0x356)throw std::runtime_error("native timer HUD escaped its element");
        const auto resource=value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c);record(rt,resource,0x240);
        if(c->r[18].uw[0]!=resource || value<uint32_t>(rt,resource)!=0x165b40 || value<uint64_t>(rt,0x3140f0)!=0x44)
            throw std::runtime_error("native timer HUD escaped its resource or blend");
        const auto image=textures->nativeTextures().imageAsset(resource);
        const unsigned tw=value<uint8_t>(rt,resource+0x238),th=value<uint8_t>(rt,resource+0x239);
        if(!image || tw>10 || th>10 || image->width!=(1u<<tw) || image->height!=(1u<<th))throw std::runtime_error("native timer HUD has no published resource image");
        cap=TimerCapture{};cap.element=element;cap.open=true;cap.frame=image->picture(0);cap.frameW=1u<<tw;cap.frameH=1u<<th;
        cap.spriteStage=1;cap.late=false;return false;}
    if(!cap.open)throw std::runtime_error("native timer HUD store outside its build");
    const auto beginSprite=[&](bool late){if(reg()!=0x356)throw std::runtime_error("native timer HUD sprite PRIM differs");cap.spriteStage=1;cap.late=late;};
    const auto spriteStore=[&](unsigned stage){   // 1 RGBAQ, 2 UV, 3 XYZ2, 4 UV, 5 XYZ2
        if(cap.spriteStage!=stage)throw std::runtime_error("native timer HUD sprite stores out of order");
        cap.words[stage-1]=stage==1?uint64_t(uint32_t(reg())):reg();
        if(stage<5){++cap.spriteStage;return;}
        const bool late=cap.late;auto sprite=nativeTimerSprite(uint32_t(cap.words[0]),cap.words[1],cap.words[2],cap.words[3],cap.words[4],late?cap.digitsW:cap.frameW,late?cap.digitsH:cap.frameH);
        sprite.picture=late?cap.digits:cap.frame;(late?cap.text.lateIcons:cap.text.icons).push_back(std::move(sprite));cap.spriteStage=0;};
    switch(pc){
    case 0x490228:case 0x490348:case 0x4909e8:spriteStore(1);break;
    case 0x490258:case 0x4903ac:case 0x490a14:spriteStore(2);break;
    case 0x4902a4:case 0x4903b4:case 0x490a4c:spriteStore(3);break;
    case 0x4902e4:case 0x490404:case 0x490a8c:spriteStore(4);break;
    case 0x4902e8:case 0x490430:case 0x490a90:spriteStore(5);break;
    case 0x49033c:beginSprite(false);break;
    case 0x4909e4:if(!cap.digits)throw std::runtime_error("native timer HUD glyph before its uploader image");beginSprite(true);break;
    case 0x490580:if(reg()!=0x24c || cap.colours || cap.points)throw std::runtime_error("native timer HUD strip PRIM differs");break;
    case 0x490584:case 0x490598:case 0x4905a8:
        if(cap.colours!=cap.points/2 || cap.points%2)throw std::runtime_error("native timer HUD strip stores out of order");
        cap.stripColours[cap.colours++]=uint32_t(reg());break;
    case 0x49058c:case 0x490590:case 0x49059c:case 0x4905a4:case 0x4905b0:case 0x4905b4:
        if(cap.points>=6 || cap.colours!=cap.points/2+1)throw std::runtime_error("native timer HUD strip stores out of order");
        cap.stripXyz[cap.points++]=reg();
        if(pc==0x4905b4)cap.text.alphaTriangles=nativeTimerStrip(cap.stripColours,cap.stripXyz);
        break;
    case 0x490640:{   // before 4430c0(uploader = s2, index = s0, sp+150): the glyphs' TEX0 is this entry's (TEX0_2 at 49062c / 490638)
        const auto uploader=c->r[18].uw[0],index=c->r[16].uw[0];record(rt,uploader,0x12b0);
        if(value<uint32_t>(rt,uploader)!=0x165630 || !(value<uint8_t>(rt,uploader+0x12ac)&1) || index>=16)throw std::runtime_error("native timer HUD glyphs have no ready uploader entry");
        const auto entry=uploader+0x10a8+0x18*index;const auto tex0=value<uint64_t>(rt,entry);const auto icon=textures->nativeTextures().imageAsset(entry);
        const unsigned tw=unsigned(tex0>>26)&15,th=unsigned(tex0>>30)&15;
        if(!icon || icon->width!=(1u<<tw) || icon->height!=(1u<<th) || ((tex0>>56)&0x1f))throw std::runtime_error("native timer HUD glyph image is not published");
        cap.digits=icon->picture(0);cap.digitsW=1u<<tw;cap.digitsH=1u<<th;break;}
    case 0x490ad8:{   // sb 1, +3b: the build is complete
        if(cap.element!=c->r[21].uw[0] || cap.spriteStage)throw std::runtime_error("native timer HUD build ended inside a sprite");
        auto plate=std::make_shared<NativeUiText>(std::move(cap.text));plate->element=cap.element;plate->iconsCaptured=true;
        owner->nativeUiTexts().plates[cap.element]=std::move(plate);cap=TimerCapture{};break;}
    }
    return false;   // every original instruction stays compiled; its packet is never sent
}
// Shop item picture (element class 167cf0; Coriander's shop, chapter 3, and the Spring's stone plate, map 109). Its
// build 469e20 (mod003) calls the owner layer's method +bc with a1 = element +40: 4a3500 in the shop (mod023, the shop
// overlay at 0x495500), 4a17a0 at the Spring (mod024). Each writes ALPHA_2 (0x44) / TEX0_2 for an uploader entry,
// then one REGLIST sprite (PRIM 356, RGBAQ, UV, XYZ2, UV, XYZ2): the selected item's picture or the stone plate. Its
// uploader query (before 4430c0) and each sprite store are observed, never the packet; 469e20's +3b store (469e94)
// ends the build: the plate is that sprite, or nothing when no picture was written.
namespace {
struct ShopCapture {uint32_t element=0;std::shared_ptr<const bozo::render::Texture> picture;uint32_t width=0,height=0;
    uint64_t words[5]{};unsigned stage=0;bool plate=false;std::vector<NativeUiSprite> sprites;};
std::map<const Runtime *,ShopCapture> &shopCaptures(){static std::map<const Runtime *,ShopCapture> m;return m;}
// {pc, word, stage}: stage 6 = the uploader query, 0 = PRIM, 1..5 = RGBAQ, UV, XYZ2, UV, XYZ2.
using ShopSite=std::array<uint32_t,3>;
constexpr ShopSite kShopPlateSites[]={{0x469fc0,0x27a600b8,6},
    {0x46a1a4,0xfe620000,0},{0x46a1ac,0xae740008,1},{0x46a1d4,0xfe620000,2},{0x46a210,0xfe620008,3},{0x46a250,0xfe620000,4},{0x46a26c,0xfe620008,5},
    {0x46a2a8,0xfe630000,0},{0x46a2b0,0xae740008,1},{0x46a2d4,0xfe630000,2},{0x46a2d8,0xfe620008,3},{0x46a314,0xfe620000,4},{0x46a318,0xfe630008,5},
    {0x46a380,0xfe640000,0},{0x46a388,0xae740008,1},{0x46a3b8,0xfe640000,2},{0x46a3bc,0xfe630008,3},{0x46a3f4,0xfe640000,4},{0x46a3fc,0xfe630008,5}};
constexpr ShopSite kShopPictureSites[]={{0x4a3644,0x0240202d,6},{0x4a38c4,0xfe630000,0},{0x4a38d0,0xae750008,1},{0x4a3904,0xfe640000,2},
    {0x4a393c,0xfe640008,3},{0x4a3964,0xfe640000,4},{0x4a3990,0xfe630008,5}};
constexpr ShopSite kSpringPlateSites[]={{0x4a1840,0x27a600a8,6},{0x4a1a08,0xfe640000,0},{0x4a1a10,0xae740008,1},{0x4a1a48,0xfe640000,2},
    {0x4a1a80,0xfe640008,3},{0x4a1ab0,0xfe640000,4},{0x4a1ad0,0xfe630008,5}};
struct ShopVariant {unsigned uploaderReg,indexReg,writerReg;const ShopSite *sites;size_t count;};
// 469eb0 (mod003): the plate both methods call first, three sprites (left, body, right) of the same entry in 686868.
constexpr ShopVariant kShopVariants[]={{19,18,21,kShopPlateSites,std::size(kShopPlateSites)},
    {18,16,20,kShopPictureSites,std::size(kShopPictureSites)},{4,5,21,kSpringPlateSites,std::size(kSpringPlateSites)}};
}
std::optional<bool> nativeShopPictureInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    const bool finish=pc==0x469e94;
    const ShopVariant *variant=nullptr;const ShopSite *site=nullptr;
    for(const auto &v:kShopVariants)for(size_t i=0;i<v.count;++i)if(v.sites[i][0]==pc){variant=&v;site=&v.sites[i];}
    if(!finish && !site)return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=(finish?0xa203003bu:(*site)[1]))return std::nullopt;   // another overlay
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);
    auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
    if(!c || !owner || !textures)throw std::runtime_error("native shop picture requires its builder");
    auto &cap=shopCaptures()[rt];
    if(finish){
        const auto element=c->r[16].uw[0];
        if(element<0x100000 || value<uint32_t>(rt,element)!=0x167cf0)return false;   // another class with this build: not ours
        auto plate=std::make_shared<NativeUiText>();plate->element=element;plate->iconsCaptured=true;
        if(cap.element==element){if(cap.stage)throw std::runtime_error("native shop picture build ended inside its sprite");
            plate->icons=std::move(cap.sprites);}
        owner->nativeUiTexts().plates[element]=std::move(plate);cap=ShopCapture{};return false;
    }
    const auto element=c->r[variant->writerReg].uw[0]-0x40;   // the element's writer (+40)
    if(element<0x100000 || value<uint32_t>(rt,element)!=0x167cf0)throw std::runtime_error("native shop picture escaped its element");
    const auto reg=[&](){return c->r[((*site)[1]>>16)&31].ud[0];};
    const unsigned stage=(*site)[2];
    if(stage==6){   // before 4430c0: TEX0_2 / ALPHA_2 were written for this entry
        const auto uploader=c->r[variant->uploaderReg].uw[0],index=c->r[variant->indexReg].uw[0];record(rt,uploader,0x12b0);
        if(value<uint32_t>(rt,uploader)!=0x165630 || index>=16 || value<uint64_t>(rt,0x3140f0)!=0x44)throw std::runtime_error("native shop picture has no ready uploader entry");
        const auto entry=uploader+0x10a8+0x18*index;const auto tex0=value<uint64_t>(rt,entry);const auto icon=textures->nativeTextures().imageAsset(entry);
        const unsigned tw=unsigned(tex0>>26)&15,th=unsigned(tex0>>30)&15;
        if(!icon || icon->width!=(1u<<tw) || icon->height!=(1u<<th) || ((tex0>>56)&0x1f))throw std::runtime_error("native shop picture image is not published");
        // A build starts at the plate (469eb0); the method's own picture follows it in the same build.
        const bool plateQuery=variant==&kShopVariants[0];
        if(cap.stage)throw std::runtime_error("native shop picture query inside a sprite");
        if(plateQuery || cap.element!=element || !cap.plate)cap=ShopCapture{};
        cap.plate=plateQuery;cap.element=element;cap.picture=icon->picture(0);cap.width=1u<<tw;cap.height=1u<<th;return false;
    }
    if(cap.element!=element || !cap.picture)throw std::runtime_error("native shop picture store before its uploader query");
    if(stage==0){if(reg()!=0x356 || cap.stage)throw std::runtime_error("native shop picture PRIM differs");cap.stage=1;return false;}
    if(cap.stage!=stage)throw std::runtime_error("native shop picture stores out of order");
    cap.words[stage-1]=stage==1?uint64_t(uint32_t(reg())):reg();
    if(stage<5){++cap.stage;return false;}
    auto sprite=nativeTimerSprite(uint32_t(cap.words[0]),cap.words[1],cap.words[2],cap.words[3],cap.words[4],cap.width,cap.height);
    sprite.picture=cap.picture;cap.sprites.push_back(std::move(sprite));cap.stage=0;
    return false;   // every original instruction stays compiled; its packet is never sent
}
// Dialogue picture (element class 167ef0, build 46ba60 -> 46bb60, mod003; Coriander's merchant talk). The same
// shape as the shop picture: ALPHA_2 / TEX0_2 for uploader +388 entry +38c, one REGLIST sprite (PRIM 356) of that
// picture, then a 4-vertex Gouraud strip (PRIM 24c: RGBAQ, XYZ2, XYZ2, RGBAQ, XYZ2, XYZ2) fading 303030 from
// alpha 0 to the layer's: its shadow band. Observed at each store; 46bacc (+3b) ends the plate.
namespace {
struct DialogCapture {uint32_t element=0;std::shared_ptr<const bozo::render::Texture> picture;uint32_t width=0,height=0;
    uint64_t words[5]{};unsigned stage=0,strip=0;std::array<uint32_t,2> colours{};std::array<uint64_t,4> xyz{};NativeUiText text;};
std::map<const Runtime *,DialogCapture> &dialogCaptures(){static std::map<const Runtime *,DialogCapture> m;return m;}
constexpr std::pair<uint32_t,uint32_t> kDialogSites[]={{0x46bcc8,0x00628025},{0x46be24,0xfe630000},{0x46be28,0xae700008},{0x46be8c,0xfe620000},
    {0x46bed8,0xfe6a0008},{0x46bf00,0xfe680000},{0x46bf34,0xfe670008},{0x46c020,0xfe620000},{0x46c024,0xae650008},{0x46c030,0xfe6a0000},
    {0x46c034,0xfe640008},{0x46c03c,0xae660000},{0x46c040,0xfe630008},{0x46c048,0xfe670000},{0x46bacc,0xa203003b}};
}
std::optional<bool> nativeDialogPictureInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc<0x46bacc || pc>0x46c048)return std::nullopt;
    const auto site=std::find_if(std::begin(kDialogSites),std::end(kDialogSites),[&](const auto &x){return x.first==pc;});
    if(site==std::end(kDialogSites))return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=site->second)return std::nullopt;
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);
    auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
    if(!c || !owner || !textures)throw std::runtime_error("native dialogue picture requires its builder");
    auto &cap=dialogCaptures()[rt];
    const auto reg=[&](){return c->r[(site->second>>16)&31].ud[0];};
    if(pc==0x46bacc){   // 46ba60's +3b store: the build is complete
        const auto element=c->r[16].uw[0];
        if(element<0x100000 || value<uint32_t>(rt,element)!=0x167ef0)throw std::runtime_error("native dialogue picture build outside its class");
        if(cap.element==element && (cap.stage || (cap.strip && cap.strip!=6)))throw std::runtime_error("native dialogue picture build ended inside a shape");
        auto plate=std::make_shared<NativeUiText>(cap.element==element?std::move(cap.text):NativeUiText{});plate->element=element;plate->iconsCaptured=true;
        owner->nativeUiTexts().plates[element]=std::move(plate);cap=DialogCapture{};return false;
    }
    const auto element=c->r[17].uw[0]-0x40;   // s1: the element's writer (+40)
    if(element<0x100000 || value<uint32_t>(rt,element)!=0x167ef0)throw std::runtime_error("native dialogue picture escaped its element");
    if(pc==0x46bcc8){   // before 4430c0(uploader +388, entry +38c): TEX0_2 / ALPHA_2 written for this entry
        const auto layer=c->r[18].uw[0];record(rt,layer,0x390);
        const auto uploader=value<uint32_t>(rt,layer+0x388),index=value<uint32_t>(rt,layer+0x38c);record(rt,uploader,0x12b0);
        if(value<uint32_t>(rt,uploader)!=0x165630 || index>=16 || value<uint64_t>(rt,0x3140f0)!=0x44)throw std::runtime_error("native dialogue picture has no ready uploader entry");
        const auto entry=uploader+0x10a8+0x18*index;const auto tex0=value<uint64_t>(rt,entry);const auto icon=textures->nativeTextures().imageAsset(entry);
        const unsigned tw=unsigned(tex0>>26)&15,th=unsigned(tex0>>30)&15;
        if(!icon || icon->width!=(1u<<tw) || icon->height!=(1u<<th) || ((tex0>>56)&0x1f))throw std::runtime_error("native dialogue picture image is not published");
        cap=DialogCapture{};cap.element=element;cap.picture=icon->picture(0);cap.width=1u<<tw;cap.height=1u<<th;return false;
    }
    if(cap.element!=element || !cap.picture)throw std::runtime_error("native dialogue picture store before its uploader query");
    switch(pc){
    case 0x46be24:if(reg()!=0x356 || cap.stage)throw std::runtime_error("native dialogue picture PRIM differs");cap.stage=1;return false;
    case 0x46c020:if(reg()!=0x24c || cap.strip || cap.stage)throw std::runtime_error("native dialogue strip PRIM differs");cap.strip=1;return false;
    case 0x46c024:case 0x46c03c:{const unsigned want=pc==0x46c024?1:4;if(cap.strip!=want)throw std::runtime_error("native dialogue strip stores out of order");
        cap.colours[pc==0x46c024?0:1]=uint32_t(reg());++cap.strip;return false;}
    case 0x46c030:case 0x46c034:case 0x46c040:case 0x46c048:{
        const unsigned want=pc==0x46c030?2:pc==0x46c034?3:pc==0x46c040?5:6;const unsigned k=pc==0x46c030?0:pc==0x46c034?1:pc==0x46c040?2:3;
        if(cap.strip!=want)throw std::runtime_error("native dialogue strip stores out of order");
        cap.xyz[k]=reg();if(want<6){++cap.strip;return false;}
        std::array<bozo::render::Vertex,4> v{};
        for(unsigned i=0;i<4;++i){v[i].x=float(cap.xyz[i]&0xffff)/16;v[i].y=float((cap.xyz[i]>>16)&0xffff)/16;v[i].z=float(uint32_t(cap.xyz[i]>>32));v[i].rgba=cap.colours[i/2];}
        for(unsigned i=0;i+2<4;++i)cap.text.alphaTriangles.insert(cap.text.alphaTriangles.end(),{v[i],v[i+1],v[i+2]});
        return false;}
    }
    const unsigned stage=pc==0x46be28?1:pc==0x46be8c?2:pc==0x46bed8?3:pc==0x46bf00?4:5;   // RGBAQ, UV, XYZ2, UV, XYZ2
    if(cap.stage!=stage)throw std::runtime_error("native dialogue picture stores out of order");
    cap.words[stage-1]=stage==1?uint64_t(uint32_t(reg())):reg();
    if(stage<5){++cap.stage;return false;}
    auto sprite=nativeTimerSprite(uint32_t(cap.words[0]),cap.words[1],cap.words[2],cap.words[3],cap.words[4],cap.width,cap.height);
    sprite.picture=cap.picture;cap.text.icons.push_back(std::move(sprite));cap.stage=0;
    return false;
}
// Uploader-picture sprite elements (the shop's family, class +1c = 4489a0): a build that, once per +3b clear, writes
// ALPHA_2 / TEX0_2 for one uploader entry and REGLIST sprites (PRIM 356, RGBAQ, UV, XYZ2, UV, XYZ2) of that picture.
// Each spec lists the uploader query site (registers holding the uploader and entry), the register holding the
// element's writer (+40) and every sprite store with its stage; the build's +3b store ends the plate. Observed, never
// the packet.
namespace {
struct UploaderSpriteSpec {uint32_t cls,finishPc,queryPc,queryWord;unsigned uploaderReg,indexReg,writerReg;uint32_t finishWord;unsigned finishReg;
    std::vector<std::array<uint32_t,3>> stores;   // pc, store word, stage (0 PRIM, 1 RGBAQ, 2 UV, 3 XYZ2, 4 UV, 5 XYZ2)
    uint32_t indexOffset=0,gateOffset=0;};   // entry read from element + indexOffset; a zero element + gateOffset = not this path
const std::vector<UploaderSpriteSpec> &uploaderSpriteSpecs(){
    static const std::vector<UploaderSpriteSpec> specs={
        // 167c00 (Coriander's shop): build 469780 -> layer method 4a24c0 (mod023); uploader / entry at shop manager
        // [48eee0] +167e4 / +168b8, two sprites of that picture in one NLOOP 2 tag.
        {0x167c00,0x4697f4,0x4a25d0,0x0220202d,17,16,20,0xa203003b,16,{{0x4a2788,0xfe230000,0},{0x4a278c,0xae300008,1},{0x4a285c,0xfe230000,2},{0x4a288c,0xfe230008,3},
            {0x4a28c4,0xfe270000,4},{0x4a28e0,0xfe220008,5},{0x4a28ec,0xfe260000,0},{0x4a28f0,0xae300008,1},{0x4a2958,0xfe260000,2},
            {0x4a2974,0xfe240008,3},{0x4a29b0,0xfe240000,4},{0x4a29b4,0xfe230008,5}}},
        // 167df0 (Coriander's shop): its own build 46a600 (mod003); uploader / entry at [35dea0] +8c4 / +8c8, four sprites of
        // that picture over three tags; the +3b store (46ae90) is on s5.
        {0x167df0,0x46ae90,0x46a728,0x0220202d,17,16,20,0xa2a3003b,21,{{0x46a930,0xfe620000,0},{0x46a938,0xae770008,1},{0x46a968,0xfe620000,2},
            {0x46a9b4,0xfe620008,3},{0x46aa00,0xfe630000,4},{0x46aa04,0xfe620008,5},{0x46aa70,0xfe630000,0},{0x46aa7c,0xae770008,1},{0x46aad4,0xfe660000,2},
            {0x46aaf0,0xfe660008,3},{0x46ab30,0xfe660000,4},{0x46ab34,0xfe680008,5},{0x46ac1c,0xfe630000,0},{0x46ac28,0xae640008,1},{0x46ac68,0xfe630000,2},
            {0x46ac94,0xfe770008,3},{0x46acd8,0xfe630000,4},{0x46acdc,0xfe700008,5},{0x46ae00,0xfe630000,0},{0x46ae04,0xae720008,1},{0x46ae28,0xfe630000,2},
            {0x46ae2c,0xfe770008,3},{0x46ae54,0xfe630000,4},{0x46ae58,0xfe700008,5}}},
        // 16d040 (the shop overlay mod023): build 4a4b20 -> layer method +c8 = 4a4520; one sprite of uploader s2 entry s1.
        {0x16d040,0x4a4b94,0x4a4618,0x0240202d,18,17,20,0xa203003b,16,{{0x4a4894,0xfe630000,0},{0x4a4898,0xae760008,1},{0x4a48dc,0xfe620000,2},
            {0x4a48f8,0xfe620008,3},{0x4a4920,0xfe620000,4},{0x4a493c,0xfe620008,5}}},
        // 16d780 (the Spring page, mod024; Serdberg map 109): its own build 4a3840; uploader element +5c, entry +60 before the
        // 4430c0 call (a0 / a1), one sprite; the +3b store (4a3cc0) is on s5.
        {0x16d780,0x4a3cc0,0x4a38e0,0x8c6300c4,4,5,20,0xa2a4003b,21,{{0x4a3b90,0xfce40000,0},{0x4a3b98,0xace80008,1},{0x4a3be8,0xfce90000,2},
            {0x4a3c38,0xfce60008,3},{0x4a3c60,0xfce60000,4},{0x4a3c90,0xfce30008,5}}},
        // 16be30 (the Sealstones page's list, mod021; camp menu > Sealstones > List with stones held): its own build 495640,
        // word for word the Spring page's pattern; uploader element +5c, entry +60 (a0 / a1 before 4430c0), one sprite; the
        // +3b store (495abc) is on s5.
        {0x16be30,0x495abc,0x4956e0,0x8c6300c4,4,5,20,0xa2a4003b,21,{{0x49598c,0xfce40000,0},{0x495994,0xace80008,1},{0x4959e0,0xfce90000,2},
            {0x495a34,0xfce60008,3},{0x495a5c,0xfce60000,4},{0x495a8c,0xfce30008,5}}},
        // 16c4a0 (the Sealstones guide's picture, mod021; Sealstones > Guide > a topic): its own build 49daf0, the whole
        // picture (UV 0,0 to 512,256) of uploader [[4a1200] +348] entry +54 (a2 / a1 at 49dc54), alpha element +28 alone;
        // the +3b store (49dedc) is on s1.
        {0x16c4a0,0x49dedc,0x49dc54,0x00051840,6,5,16,0xa224003b,17,{{0x49de08,0xfd0d0000,0},{0x49de0c,0xad090008,1},{0x49de14,0xfd000000,2},
            {0x49de70,0xfd030008,3},{0x49de7c,0xfd0b0000,4},{0x49deac,0xfd030008,5}}},
        // 167fe0 (the symbol sprite, mod003 build 46c3a0) when element +58 names an uploader (camp menu > Sealstones >
        // Holding): entry element +5c, uploader a0 at 46c458 (before the 4430c0 call), one sprite; its +3b store 46caa4 is
        // the symbol handler's, which publishes this capture (finishPc 0 here).
        {0x167fe0,0,0x46c458,0x8ea5005c,4,0,20,0,21,{{0x46c9ac,0xfcc40000,0},{0x46c9b4,0xacc50008,1},{0x46c9f8,0xfcc40000,2},
            {0x46ca18,0xfcc40008,3},{0x46ca54,0xfcc40000,4},{0x46ca74,0xfcc30008,5}},0x5c,0x58},
        // 16c2e0 (a held stone's info picture, mod021; Sealstones > Holding > Info): build 497e30 calls the page method 498270
        // (a0 page = element +54, a1 writer s4); uploader page +be8, entry +bec (a0 / a1 at 4983d8), the stone's sprite and,
        // with page +c04 >= 0, a pulsing grey one of the same picture; the +3b store (497e9c) is on s0.
        {0x16c2e0,0x497e9c,0x4983d8,0x27a600b8,4,5,20,0xa203003b,16,{{0x49859c,0xfe420000,0},{0x4985a0,0xae530008,1},{0x4985dc,0xfe430000,2},
            {0x4985e0,0xfe420008,3},{0x498600,0xfe420000,4},{0x498604,0xfe470008,5},{0x498854,0xfe420000,0},{0x49885c,0xae430008,1},
            {0x49888c,0xfe420000,2},{0x4988ac,0xfe420008,3},{0x4988e4,0xfe420000,4},{0x498904,0xfe420008,5}}},
        // 16c2b0 (its sibling on the Info screen): build 497d40 calls the page method 497f20 (a1 writer s1); uploader page +be8,
        // entry +bf0 (a0 / a1 at 498068), one sprite of the whole 128 x 128 picture; the +3b store (497dac) is on s0.
        {0x16c2b0,0x497dac,0x498068,0x27a60078,4,5,17,0xa203003b,16,{{0x498188,0xfd2c0000,0},{0x49818c,0xad300008,1},{0x498198,0xfd200000,2},
            {0x49820c,0xfd230008,3},{0x498218,0xfd2a0000,4},{0x498230,0xfd230008,5}}},
        // 16c190 (the Sealstones list's picture, mod021; Sealstones > List with a stone held): its own build 496a50, one
        // sprite of uploader [[4a1200] +348] entry [4a1200] +39c (a0 / a1 at 496bc4); the +3b store (496e24) is on s1.
        {0x16c190,0x496e24,0x496bc4,0x27a600a8,4,5,16,0xa224003b,17,{{0x496d14,0xfcea0000,0},{0x496d1c,0xacf40008,1},{0x496d3c,0xfce30000,2},
            {0x496d9c,0xfce30008,3},{0x496dc8,0xfce30000,4},{0x496df4,0xfce30008,5}}},
        // 16d7e0 / 16d7b0 (the Spring page's held stone pictures, mod024; Serdberg map 109 with a stone held): builds 4a3640 /
        // 4a3750 call the page methods 4a2b50 / 4a3240, word for word mod021's 498270 / 497f20 (16c2e0 / 16c2b0): uploader
        // page +be8, entry +bec / +bf0; 4a2b50 adds a pulsing sprite with page +c08 >= 0. The +3b stores are on s0.
        {0x16d7e0,0x4a36ac,0x4a2cb8,0x27a600b8,4,5,20,0xa203003b,16,{{0x4a2e80,0xfe420000,0},{0x4a2e84,0xae530008,1},{0x4a2ec0,0xfe430000,2},
            {0x4a2ec4,0xfe420008,3},{0x4a2ee4,0xfe420000,4},{0x4a2ee8,0xfe470008,5},{0x4a3140,0xfe420000,0},{0x4a3148,0xae430008,1},
            {0x4a3178,0xfe420000,2},{0x4a3198,0xfe420008,3},{0x4a31d0,0xfe420000,4},{0x4a31f0,0xfe420008,5}}},
        {0x16d7b0,0x4a37bc,0x4a3388,0x27a60078,4,5,17,0xa203003b,16,{{0x4a34bc,0xfd930000,0},{0x4a34c0,0xad900008,1},{0x4a34c8,0xfd800000,2},
            {0x4a354c,0xfd830008,3},{0x4a3558,0xfd8d0000,4},{0x4a3570,0xfd830008,5}}},
    };
    return specs;
}
struct UploaderSpriteCapture {uint32_t element=0;std::shared_ptr<const bozo::render::Texture> picture;uint32_t width=0,height=0;
    uint64_t words[5]{};int stage=-1;NativeUiText text;};
std::map<std::pair<const Runtime *,uint32_t>,UploaderSpriteCapture> &uploaderSpriteCaptures(){static std::map<std::pair<const Runtime *,uint32_t>,UploaderSpriteCapture> m;return m;}
}
std::optional<bool> nativeUploaderSpriteInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    const UploaderSpriteSpec *spec=nullptr;uint32_t word=0;int stage=-2;
    for(const auto &s:uploaderSpriteSpecs()){
        if(s.finishPc && pc==s.finishPc){spec=&s;word=s.finishWord;stage=-3;break;}
        if(pc==s.queryPc){spec=&s;word=s.queryWord;stage=-1;break;}
        for(const auto &st:s.stores)if(st[0]==pc){spec=&s;word=st[1];stage=int(st[2]);break;}
        if(spec)break;
    }
    if(!spec)return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=word)return std::nullopt;   // another overlay here
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);
    auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
    if(!c || !owner || !textures)throw std::runtime_error("native uploader sprite requires its builder");
    auto &cap=uploaderSpriteCaptures()[{rt,spec->cls}];
    if(stage==-3){
        const auto element=c->r[spec->finishReg].uw[0];
        if(element<0x100000 || value<uint32_t>(rt,element)!=spec->cls)return false;   // the same build code for another class
        if(cap.element==element && cap.stage>=0)throw std::runtime_error("native uploader sprite build ended inside a sprite");
        auto plate=std::make_shared<NativeUiText>(cap.element==element?std::move(cap.text):NativeUiText{});plate->element=element;plate->iconsCaptured=true;
        owner->nativeUiTexts().plates[element]=std::move(plate);cap=UploaderSpriteCapture{};return false;
    }
    const auto element=c->r[spec->writerReg].uw[0]-0x40;
    if(element<0x100000 || value<uint32_t>(rt,element)!=spec->cls)throw std::runtime_error(std::format("native uploader sprite {:x} escaped its element",spec->cls));
    if(spec->gateOffset && !value<uint32_t>(rt,element+spec->gateOffset))return false;   // the build's other source
    if(stage==-1){
        const auto uploader=c->r[spec->uploaderReg].uw[0];
        const auto index=spec->indexOffset?value<uint32_t>(rt,element+spec->indexOffset):c->r[spec->indexReg].uw[0];record(rt,uploader,0x12b0);
        if(value<uint32_t>(rt,uploader)!=0x165630 || index>=16 || value<uint64_t>(rt,0x3140f0)!=0x44)
            throw std::runtime_error(std::format("native uploader sprite {:x} has no ready uploader entry (uploader {:x} class {:x} entry {})",spec->cls,uploader,value<uint32_t>(rt,uploader),index));
        const auto entry=uploader+0x10a8+0x18*index;const auto tex0=value<uint64_t>(rt,entry);const auto icon=textures->nativeTextures().imageAsset(entry);
        const unsigned tw=unsigned(tex0>>26)&15,th=unsigned(tex0>>30)&15;
        if(!icon || icon->width!=(1u<<tw) || icon->height!=(1u<<th) || ((tex0>>56)&0x1f))throw std::runtime_error("native uploader sprite image is not published");
        cap=UploaderSpriteCapture{};cap.element=element;cap.picture=icon->picture(0);cap.width=1u<<tw;cap.height=1u<<th;return false;
    }
    if(cap.element!=element || !cap.picture)throw std::runtime_error("native uploader sprite store before its uploader query");
    const auto reg=c->r[(word>>16)&31].ud[0];
    if(stage==0){if(reg!=0x356 || cap.stage>=0)throw std::runtime_error("native uploader sprite PRIM differs");cap.stage=1;return false;}
    if(cap.stage!=stage)throw std::runtime_error("native uploader sprite stores out of order");
    cap.words[stage-1]=stage==1?uint64_t(uint32_t(reg)):reg;
    if(stage<5){++cap.stage;return false;}
    auto sprite=nativeTimerSprite(uint32_t(cap.words[0]),cap.words[1],cap.words[2],cap.words[3],cap.words[4],cap.width,cap.height);
    sprite.picture=cap.picture;cap.text.icons.push_back(std::move(sprite));cap.stage=-1;
    return false;
}
// Bottom bar 167c00 with the default layer method +bc, 469810 (mod003; the Spring page's bottom layer, family 16e030):
// three REGLIST Gouraud strips (PRIM 24c; RGBAQ, XYZ2, XYZ2 twice: four vertices, two colours each): the black bar and
// its two coloured lines. Each store is observed in order (a1 = element + 40 throughout); after the last one (469c70)
// the strips join the element's capture, which 469780's +3b store (4697f4, the 167c00 uploader spec) publishes.
namespace {
struct BarCapture {uint32_t element=0;unsigned stage=0;uint32_t colour=0;std::vector<bozo::render::Vertex> points;};
std::map<const Runtime *,BarCapture> &barCaptures(){static std::map<const Runtime *,BarCapture> m;return m;}
// {pc, word}: per strip PRIM, RGBAQ, XYZ2, XYZ2, RGBAQ, XYZ2, XYZ2; then the cursor advance after the last store.
constexpr std::pair<uint32_t,uint32_t> kBarSites[]={
    {0x469a00,0xfd2d0000},{0x469a04,0xad220008},{0x469a50,0xfd2b0000},{0x469a78,0xfd2b0008},{0x469a84,0xad220000},{0x469aa4,0xfd2c0008},{0x469ab0,0xfd2b0000},
    {0x469ab8,0xfd2d0000},{0x469b18,0xad2b0008},{0x469b60,0xfd260000},{0x469b64,0xfd2a0008},{0x469bbc,0xad2c0000},{0x469bdc,0xfd2b0008},{0x469be8,0xfd260000},
    {0x469bf0,0xfd2a0000},{0x469bf4,0xad2c0008},{0x469bfc,0xfd2b0000},{0x469c00,0xfd260008},{0x469c60,0xad260000},{0x469c64,0xfd240008},{0x469c6c,0xfd230000},
    {0x469c70,0x25290010}};
}
std::optional<bool> nativeBottomBarInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc<0x469a00 || pc>0x469c70)return std::nullopt;
    const auto site=std::find_if(std::begin(kBarSites),std::end(kBarSites),[&](const auto &x){return x.first==pc;});
    if(site==std::end(kBarSites))return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=site->second)return std::nullopt;   // another overlay
    if(!c)throw std::runtime_error("native bottom bar requires its builder");
    const unsigned stage=unsigned(site-std::begin(kBarSites));
    const auto element=c->r[5].uw[0]-0x40;
    if(element<0x100000 || value<uint32_t>(rt,element)!=0x167c00)throw std::runtime_error("native bottom bar escaped its element");
    auto &cap=barCaptures()[rt];
    const auto reg=c->r[(site->second>>16)&31].ud[0];
    if(stage==21){
        if(cap.element!=element || cap.stage!=21 || cap.points.size()!=12)throw std::runtime_error("native bottom bar strips incomplete");
        auto &ui=uploaderSpriteCaptures()[{rt,0x167c00u}];
        if(ui.element!=element){if(ui.stage>=0)throw std::runtime_error("native bottom bar inside another sprite");ui=UploaderSpriteCapture{};ui.element=element;}
        for(size_t s=0;s<12;s+=4)for(size_t i=0;i<2;++i)
            ui.text.alphaTriangles.insert(ui.text.alphaTriangles.end(),{cap.points[s+i],cap.points[s+i+1],cap.points[s+i+2]});
        cap=BarCapture{};return false;
    }
    const unsigned kind=stage%7;   // 0 PRIM, 1 / 4 RGBAQ, else XYZ2
    if(stage==0)cap=BarCapture{.element=element};
    if(cap.element!=element || cap.stage!=stage)throw std::runtime_error("native bottom bar stores out of order");
    if(kind==0){if(reg!=0x24c)throw std::runtime_error("native bottom bar PRIM differs");}
    else if(kind==1 || kind==4)cap.colour=uint32_t(reg);
    else{bozo::render::Vertex v{};v.x=float(reg&0xffff)/16;v.y=float((reg>>16)&0xffff)/16;v.z=float(uint32_t(reg>>32));v.rgba=cap.colour;cap.points.push_back(v);}
    ++cap.stage;
    return false;   // every original instruction stays compiled; its packet is never sent
}
// Shop highlight bar (element class 16d010, mod023 build 4a4bb0): one REGLIST Gouraud strip (PRIM 24c) of 8 vertices,
// c0c080 transparent at both ends and with the layer's alpha in the middle; its positions go through 125090, so the
// stored XYZ2 words are observed (each vertex takes the last RGBAQ stored), never recomputed. 4a4e34 (+3b) ends it.
namespace {
struct StripCapture {uint32_t element=0;bool open=false;uint32_t colour=0;std::vector<bozo::render::Vertex> points;};
std::map<const Runtime *,StripCapture> &stripCaptures(){static std::map<const Runtime *,StripCapture> m;return m;}
// pc, store word, kind (0 PRIM, 1 RGBAQ, 2 XYZ2, 3 end)
constexpr std::array<uint32_t,3> kShopStripSites[]={{0x4a4cc0,0xfea20008,0},{0x4a4cc8,0xfea70000,1},{0x4a4d1c,0xfea20008,2},{0x4a4d50,0xfea60000,2},
    {0x4a4d58,0xfea30008,1},{0x4a4d84,0xfea60000,2},{0x4a4d8c,0xfea30008,2},{0x4a4dc0,0xfea30000,2},{0x4a4dc8,0xfea20008,2},{0x4a4ddc,0xfea20000,1},
    {0x4a4dfc,0xfea40008,2},{0x4a4e0c,0xfea50000,2},{0x4a4e34,0xa203003b,3}};
}
std::optional<bool> nativeShopStripInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc<0x4a4cc0 || pc>0x4a4e34)return std::nullopt;
    const auto site=std::find_if(std::begin(kShopStripSites),std::end(kShopStripSites),[&](const auto &x){return x[0]==pc;});
    if(site==std::end(kShopStripSites))return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=(*site)[1])return std::nullopt;   // another overlay
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
    if(!c || !owner)throw std::runtime_error("native shop bar requires its builder");
    const auto element=c->r[16].uw[0];
    if(element<0x100000 || value<uint32_t>(rt,element)!=0x16d010)throw std::runtime_error("native shop bar escaped its element");
    auto &cap=stripCaptures()[rt];const auto reg=c->r[((*site)[1]>>16)&31].ud[0];
    switch((*site)[2]){
    case 0:if(reg!=0x24c)throw std::runtime_error("native shop bar PRIM differs");cap=StripCapture{};cap.element=element;cap.open=true;break;
    case 1:if(!cap.open || cap.element!=element)throw std::runtime_error("native shop bar colour outside its strip");cap.colour=uint32_t(reg);break;
    case 2:{if(!cap.open || cap.element!=element)throw std::runtime_error("native shop bar point outside its strip");
        bozo::render::Vertex v{};v.x=float(reg&0xffff)/16;v.y=float((reg>>16)&0xffff)/16;v.z=float(uint32_t(reg>>32));v.rgba=cap.colour;cap.points.push_back(v);break;}
    case 3:{auto plate=std::make_shared<NativeUiText>();plate->element=element;plate->iconsCaptured=true;
        if(cap.open && cap.element==element){if(cap.points.size()!=8)throw std::runtime_error("native shop bar strip is not 8 points");
            for(size_t i=0;i+2<cap.points.size();++i)plate->alphaTriangles.insert(plate->alphaTriangles.end(),{cap.points[i],cap.points[i+1],cap.points[i+2]});}
        owner->nativeUiTexts().plates[element]=std::move(plate);cap=StripCapture{};break;}
    }
    return false;
}
// The Spring page's name tab writer 49fac0 (mod024, layer family 16db40 +c4; Serdberg map 109): the base ornament
// 449580 (its plate is captured at 449790), then one Gouraud strip (PRIM 24c, REGLIST: RGBAQ, XYZ2, XYZ2 three times)
// of six vertices in 2b41ad, alpha 0 at the first pair and the layer's at the rest: the red underline. Each store is
// observed in order; 49fe64 (the writer's cursor store, s1 = element + 40) appends the strip to the ornament's plate.
namespace {
struct SpringTabCapture {uint32_t element=0;unsigned stage=0;uint32_t colour=0;std::vector<bozo::render::Vertex> points;};
std::map<const Runtime *,SpringTabCapture> &springTabCaptures(){static std::map<const Runtime *,SpringTabCapture> m;return m;}
// {pc, word}: PRIM, RGBAQ, XYZ2, XYZ2, RGBAQ, XYZ2, XYZ2, RGBAQ, XYZ2, XYZ2, then the cursor store.
constexpr std::pair<uint32_t,uint32_t> kSpringTabSites[]={{0x49fd0c,0xfd220000},{0x49fd1c,0xad220008},{0x49fd94,0xfd2a0000},{0x49fdc8,0xfd2b0008},
    {0x49fdd4,0xad250000},{0x49fdf0,0xfd270008},{0x49fe04,0xfd270000},{0x49fe08,0xad250008},{0x49fe4c,0xfd240000},{0x49fe5c,0xfd230008},{0x49fe64,0xae29000c}};
}
std::optional<bool> nativeSpringTabInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc<0x49fd0c || pc>0x49fe64)return std::nullopt;
    const auto site=std::find_if(std::begin(kSpringTabSites),std::end(kSpringTabSites),[&](const auto &x){return x.first==pc;});
    if(site==std::end(kSpringTabSites))return std::nullopt;
    if(!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=site->second)return std::nullopt;   // another overlay
    auto *d=vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services);auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
    if(!c || !owner)throw std::runtime_error("native Spring name tab requires its builder");
    const unsigned stage=unsigned(site-std::begin(kSpringTabSites));
    const auto element=c->r[17].uw[0]-0x40,layer=c->r[18].uw[0];   // s1 = element + 40, s2 = layer
    if(element<0x100000 || value<uint32_t>(rt,element)!=0x165e00 || value<uint32_t>(rt,element+0x54)!=layer || value<uint32_t>(rt,layer+0x10)!=0x16db40)
        throw std::runtime_error("native Spring name tab escaped its element/layer");
    auto &cap=springTabCaptures()[rt];
    const auto reg=c->r[(site->second>>16)&31].ud[0];
    if(stage==0){if(reg!=0x24c)throw std::runtime_error("native Spring name tab PRIM differs");cap=SpringTabCapture{};cap.element=element;cap.stage=1;return false;}
    if(cap.element!=element || cap.stage!=stage)throw std::runtime_error("native Spring name tab stores out of order");
    if(stage==10){
        if(cap.points.size()!=6)throw std::runtime_error("native Spring name tab strip is not 6 points");
        const auto ornament=owner->nativeUiTexts().plate(element);
        if(!ornament || ornament->icons.empty())throw std::runtime_error("native Spring name tab has no ornament plate");
        auto merged=std::make_shared<NativeUiText>(*ornament);
        for(size_t i=0;i+2<cap.points.size();++i)merged->alphaTriangles.insert(merged->alphaTriangles.end(),{cap.points[i],cap.points[i+1],cap.points[i+2]});
        owner->nativeUiTexts().plates[element]=std::move(merged);cap=SpringTabCapture{};return false;
    }
    if(stage==1 || stage==4 || stage==7)cap.colour=uint32_t(reg);
    else{bozo::render::Vertex v{};v.x=float(reg&0xffff)/16;v.y=float((reg>>16)&0xffff)/16;v.z=float(uint32_t(reg>>32));v.rgba=cap.colour;cap.points.push_back(v);}
    ++cap.stage;
    return false;   // every original instruction stays compiled; its packet is never sent
}
// Path A of family 168010's writer: the ornament element whose 449580 call came from 46cc3c, until its strip (46cfdc).
static std::map<const Runtime *,uint32_t> &nameTabPending(){static std::map<const Runtime *,uint32_t> pending;return pending;}
std::optional<bool> nativeNamePlateInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(auto timer=nativeTimerInstruction(c,rt,pc))return timer;
    if(auto shop=nativeShopPictureInstruction(c,rt,pc))return shop;
    if(auto tab=nativeSpringTabInstruction(c,rt,pc))return tab;
    if(auto bar=nativeBottomBarInstruction(c,rt,pc))return bar;
    if(auto dialog=nativeDialogPictureInstruction(c,rt,pc))return dialog;
    if(auto sprites=nativeUploaderSpriteInstruction(c,rt,pc))return sprites;
    if(auto bar=nativeShopStripInstruction(c,rt,pc))return bar;
    if(pc==0x448d70){
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures || c->r[21].uw[0]<0x100000)throw std::runtime_error("native prompt bar requires its builder");
        const auto element=c->r[21].uw[0],resource=c->r[17].uw[0];record(rt,element,0x60);
        const auto layer=value<uint32_t>(rt,element+0x54);record(rt,layer,0xe0);record(rt,resource,0x240);
        if(value<uint32_t>(rt,element)!=0x165c30 || c->r[20].uw[0]!=element+0x40 || value<uint32_t>(rt,resource)!=0x165b40 ||
           value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c)!=resource)
            throw std::runtime_error("native prompt bar escaped its element/resource");
        const auto image=textures->nativeTextures().imageAsset(resource);
        NativeBarInputs in;in.x1=c->fu[23];in.y0=c->fu[21];in.y1=c->fu[20];in.cap=c->fu[24];in.right=c->fu[22];
        in.colour=c->r[18].uw[0];in.depth=value<uint32_t>(rt,layer+0xc4);
        in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
        if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
            throw std::runtime_error("native prompt bar has no published resource image");
        if((in.colour&0x00ffffffu)!=0x808080u)throw std::runtime_error("unqualified native prompt bar colour");
        const auto table=value<uint32_t>(rt,resource+0x224);record(rt,table+0x160,0x20);
        for(unsigned i=0;i<6;++i){in.rects[0][i]=value<uint16_t>(rt,table+0x160+2*i);in.rects[1][i]=value<uint16_t>(rt,table+0x170+2*i);}
        auto bar=std::make_shared<NativeUiText>(nativeBar(in,image->picture(0)));bar->element=element;bar->iconsCaptured=true;
        owner->nativeUiTexts().plates[element]=std::move(bar);
        return false; // The original builder continues; its packet is never sent.
    }
    if(pc==0x479c58){
        // Save menu entry box (element class 1683e0, build 4799c0; Coriander's save point, chapter 3). The builder writes,
        // once per +3b clear, a REGLIST sprite (PRIM 246: sprite, ABE, context 2) filled 54768a from (X0,Y0) to (X2,Y2)
        // and two 3-point line strips (PRIM 24a): light afbbc4 (X0,Y2) (X0,Y0) (X2,Y0), dark 363840 (X2',Y0) (X2',Y2')
        // (X0,Y2'), with X = int(ox + sx x), Y = int(oy + sy y) from the screen table [35e170] +840..+84c, x = layer +40 +
        // element +18 (+20 for X2, X2' = x2 - 1), y = layer +44 + element +1c (+24), alpha int(layer +e0 element +28 / 128)
        // and Z = layer +c4 + element +2c. At its last store (479c58) the inputs are read and computed here in PS2 words;
        // the packet is never read. Lines are drawn as one-pixel quads.
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
        const auto element=c?c->r[4].uw[0]:0u;
        if(!c || !owner || element<0x100000)throw std::runtime_error("native save menu box requires its builder");
        record(rt,element,0x60);const auto layer=value<uint32_t>(rt,element+0x14),table=value<uint32_t>(rt,0x35e170);
        if(value<uint32_t>(rt,element)!=0x1683e0 || layer<0x100000 || table<0x100000)throw std::runtime_error("native save menu box escaped its element");
        record(rt,layer,0xe0);record(rt,table+0x840,0x10);
        namespace F=bozo::ps2f;uint32_t flags=0;
        const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
        const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
        const auto I=[](uint32_t v){return int32_t(F::toInt(v));};
        const auto w=[&](uint32_t at){return value<uint32_t>(rt,at);};
        const uint32_t sx=w(table+0x840),sy=w(table+0x844),ox=w(table+0x848),oy=w(table+0x84c),one=0x3f800000u;
        const uint32_t x=A(w(layer+0x40),w(element+0x18)),y=A(w(layer+0x44),w(element+0x1c));
        const uint32_t x2=A(x,w(element+0x20)),y2=A(y,w(element+0x24));
        const int32_t X0=I(A(ox,M(x,sx))),Y0=I(A(oy,M(y,sy))),X2=I(A(ox,M(sx,x2))),Y2=I(A(oy,M(sy,y2)));
        const int32_t X2m=I(A(ox,M(sx,S(x2,one)))),Y2m=I(A(oy,M(sy,S(y2,one))));
        const uint32_t alpha=uint32_t(I(F::div(M(w(layer+0xe0),w(element+0x28)),0x43000000u,flags)))<<24;
        const uint32_t z=w(layer+0xc4)+w(element+0x2c);
        const auto rgba=[](uint32_t gs){return gs;};   // GS RGBAQ low word: R, G, B, A bytes
        const auto vtx=[&](int32_t X,int32_t Y,uint32_t colour){bozo::render::Vertex v{};v.x=X/16.f;v.y=Y/16.f;v.z=float(z);v.rgba=rgba(colour);return v;};
        const auto quad=[&](float x0,float y0,float x1,float y1,uint32_t colour,std::vector<bozo::render::Vertex> &out){
            bozo::render::Vertex a{},b{},cc{},dd{};for(auto *v:{&a,&b,&cc,&dd}){v->z=float(z);v->rgba=colour;}
            a.x=x0;a.y=y0;b.x=x1;b.y=y0;cc.x=x0;cc.y=y1;dd.x=x1;dd.y=y1;out.insert(out.end(),{a,b,cc,b,dd,cc});};
        auto box=std::make_shared<NativeUiText>();box->element=element;box->iconsCaptured=true;
        const uint32_t fill=alpha|0x54768au,light=alpha|0xafbbc4u,dark=alpha|0x363840u;
        {const auto a=vtx(X0,Y0,fill),b=vtx(X2,Y0,fill),cc=vtx(X0,Y2,fill),dd=vtx(X2,Y2,fill);box->alphaTriangles.insert(box->alphaTriangles.end(),{a,b,cc,b,dd,cc});}
        const float x0f=X0/16.f,y0f=Y0/16.f,x2f=X2/16.f,y2f=Y2/16.f,x2m=X2m/16.f,y2m=Y2m/16.f;
        quad(x0f,y0f,x0f+1,y2f,light,box->alphaTriangles);quad(x0f,y0f,x2f,y0f+1,light,box->alphaTriangles);   // left, top
        quad(x2m,y0f,x2m+1,y2m,dark,box->alphaTriangles);quad(x0f,y2m,x2m+1,y2m+1,dark,box->alphaTriangles);   // right, bottom
        owner->nativeUiTexts().plates[element]=std::move(box);
        return false;   // the original builder finishes; its packet is never sent
    }
    if(pc==0x49beb8){
        // Speaker diagram (mod017 element class 16b100, build 49ba80; Settings > Environment > Speaker Position). Once per +3b
        // clear: four Gouraud lines (PRIM 2c9) from the centre C = (192, 160) + layer +40/+44 to (192, 32), (192, 288),
        // (32, 160), (352, 160), 80808080 at C fading to alpha 0, then a 32-segment line ellipse (PRIM 2c1, 80808080) of
        // radii 112 x 89.6 by 11.25 degrees, closed; Z = layer +c4 + element +2c. At its +3b store (49beb8) the game's own
        // scalar results are read: the centre and ends in t5 / t3 / t2 (X | Y << 16) and s7 / s6 (with Z above), the ellipse
        // points as 32 (X, Y) words at sp +d0. The packet is never read; lines are drawn as one-pixel quads.
        if(value<uint32_t>(rt,pc)!=0xa2a4003bu)return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
        const auto element=c?c->r[21].uw[0]:0u;
        if(!c || !owner || element<0x100000)throw std::runtime_error("native speaker diagram requires its builder");
        if(value<uint32_t>(rt,element)!=0x16b100)return false;   // the same code for another class
        const auto sp=c->r[29].uw[0];record(rt,sp+0xd0,0x100);
        const float z=float(c->r[20].ud[0]>>32);
        const auto point=[](uint64_t w){return std::array<float,2>{float(w&0xffff)/16,float((w>>16)&0xffff)/16};};   // 12.4, GS offset included
        const auto quad=[&](std::array<float,2> a,std::array<float,2> b,uint32_t ca,uint32_t cb,std::vector<bozo::render::Vertex> &out){
            const float dx=b[0]-a[0],dy=b[1]-a[1],len=std::sqrt(dx*dx+dy*dy);if(len<=0)return;
            const float nx=-dy/len*0.5f,ny=dx/len*0.5f;bozo::render::Vertex v[4]{};
            v[0].x=a[0]+nx;v[0].y=a[1]+ny;v[0].rgba=ca;v[1].x=b[0]+nx;v[1].y=b[1]+ny;v[1].rgba=cb;
            v[2].x=a[0]-nx;v[2].y=a[1]-ny;v[2].rgba=ca;v[3].x=b[0]-nx;v[3].y=b[1]-ny;v[3].rgba=cb;
            for(auto &x:v)x.z=z;out.insert(out.end(),{v[0],v[1],v[2],v[1],v[3],v[2]});};
        auto out=std::make_shared<NativeUiText>();out->element=element;out->iconsCaptured=true;
        constexpr uint32_t solid=0x80808080u,clear=0x00808080u;
        const auto centre=point(c->r[13].ud[0]);
        for(const uint64_t end:{c->r[11].ud[0],c->r[10].ud[0],c->r[23].ud[0],c->r[22].ud[0]})quad(centre,point(end),solid,clear,out->alphaTriangles);
        std::array<std::array<float,2>,32> ring;
        for(unsigned i=0;i<32;++i)ring[i]={float(value<uint32_t>(rt,sp+0xd0+8*i)&0xffff)/16,float(value<uint32_t>(rt,sp+0xd4+8*i)&0xffff)/16};
        for(unsigned i=0;i<32;++i)quad(ring[i],ring[(i+1)%32],solid,solid,out->alphaTriangles);
        owner->nativeUiTexts().plates[element]=std::move(out);
        return false;   // the original builder finishes; its packet is never sent
    }
    if(pc==0x498364){
        // Dungeon picture pair (mod024 element class 16d5b0, build 497cd0; R1 in a dungeon, map 96): once per +3b clear, one
        // or two sprites (PRIM 356) of resource [[48e048] +5c] (class 165b40, TEX0 at TBP 800, log2 sizes +238 / +239). Origin
        // x = 512 layer +40 / 640 + (800 - frame width / 2), y = 512.96 layer +44 / 480 + (800 - frame height / 2); colour
        // 808080 with alpha uint(layer +e0 element +28 / 128); Z = layer +c4. With [element +40] +5b0 set: rect table +1b0 over
        // [16x, 16(x + w)] x [16y, 16(y + h)], then rect +190 over the same box moved right by 1638.4; else rect +190 alone.
        // At its +3b store (498364, s5 element) the inputs are read and computed here in PS2 words; the packet is never read.
        if(value<uint32_t>(rt,pc)!=0xa2a5003bu)return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures)throw std::runtime_error("native dungeon picture requires its builder");
        const auto element=c->r[21].uw[0];if(element<0x100000 || value<uint32_t>(rt,element)!=0x16d5b0)return false;   // the same code for another class
        record(rt,element,0x60);const auto layer=value<uint32_t>(rt,element+0x14),writer=value<uint32_t>(rt,element+0x40);
        const auto resource=value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c);
        if(layer<0x100000 || writer<0x100000 || value<uint32_t>(rt,resource)!=0x165b40)throw std::runtime_error("native dungeon picture escaped its element/resource");
        record(rt,layer,0xe0);record(rt,writer+0x5b0,4);record(rt,resource,0x240);
        const auto table=value<uint32_t>(rt,resource+0x224);record(rt,table+0x190,0x30);
        const unsigned tw=value<uint8_t>(rt,resource+0x238),th=value<uint8_t>(rt,resource+0x239);
        const auto image=textures->nativeTextures().imageAsset(resource);
        if(!image || tw>10 || th>10 || image->width!=(1u<<tw) || image->height!=(1u<<th))throw std::runtime_error("native dungeon picture has no published resource image");
        namespace F=bozo::ps2f;uint32_t flags=0;
        const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
        const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};const auto D=[&](uint32_t a,uint32_t b){return F::div(a,b,flags);};
        const auto I=[](uint32_t v){return int32_t(F::toInt(v));};const auto U=[](uint32_t v){return F::fromInt(v);};
        const auto w=[&](uint32_t at){return value<uint32_t>(rt,at);};
        const auto display=w(0x35de60);record(rt,display+0x3c6c,4);
        const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
        const auto ox=U(uint32_t(0x800-half(value<int16_t>(rt,display+0x3c6c)))),oy=U(uint32_t(0x800-half(value<int16_t>(rt,display+0x3c6e))));
        constexpr uint32_t k16=0x41800000u,k128=0x43000000u,k2p31=0x4f000000u,k512=0x44000000u,k640=0x44200000u,kY=0x44003d70u,k480=0x43f00000u,kStep=0x44cccccdu;
        uint32_t x=A(D(M(k512,w(layer+0x40)),k640),ox),y=A(D(M(kY,w(layer+0x44)),k480),oy);
        const auto a=D(M(w(element+0x28),w(layer+0xe0)),k128);
        const uint32_t alpha=std::bit_cast<float>(k2p31)<=std::bit_cast<float>(a)?uint32_t(I(S(a,k2p31)))|0x80000000u:uint32_t(I(a));
        const uint32_t colour=alpha<<24|0x808080u,z=w(layer+0xc4);
        auto out=std::make_shared<NativeUiText>();out->element=element;out->iconsCaptured=true;
        const float texW=float(1u<<tw)*16,texH=float(1u<<th)*16;
        const auto rect=[&](uint32_t at){std::array<uint16_t,6> r{};for(unsigned i=0;i<6;++i)r[i]=value<uint16_t>(rt,table+at+2*i);return r;};
        const auto sprite=[&](int32_t x0,int32_t y0,int32_t x1,int32_t y1,const std::array<uint16_t,6> &r){
            const auto t=nativePictureUv(r,tw,th);NativeUiSprite s;s.colour=colour;s.depth=z;s.picture=image->picture(0);
            s.fixedCorners={std::array<int32_t,2>{x0,y0},{x1,y0},{x0,y1},{x1,y1}};
            s.uv={float(t[0])/texW,float(t[1])/texH,float(t[2])/texW,float(t[3])/texH};out->icons.push_back(std::move(s));};
        uint32_t x0=M(k16,x),y0=M(k16,y);
        if(w(writer+0x5b0)){
            const auto r=rect(0x1b0);x=M(k16,A(x,U(r[4])));y=M(k16,A(y,U(r[5])));
            sprite(I(x0),I(y0),I(x),I(y),r);x0=A(x0,kStep);x=A(x,kStep);
        }else{const auto r=rect(0x190);x=M(k16,A(x,U(r[4])));y=M(k16,A(y,U(r[5])));}
        sprite(I(x0),I(y0),I(x),I(y),rect(0x190));
        owner->nativeUiTexts().plates[element]=std::move(out);
        return false;   // the original builder finishes; its packet is never sent
    }
    if(pc==0x4819a8){
        // Equip page's list highlight (mod003 element class 1688e0, build 481650; Equip > a slot's list > Triangle). The
        // builder writes, once per +3b clear, one REGLIST packet (PRIM 24c: gouraud triangle strip, ABE, context 2) of three
        // 4-vertex strips over rows Y0..Y2: Xa..Xb fading in (alpha 0 at Xa), Xb..Xc solid, Xc..Xd fading out, where
        // x = layer +40 + element +18, x2 = x + element +20, Xa = x - 12, Xb = x + 8, Xc = x2 - 8, Xd = x2 + 12 and
        // y = layer +44 + element +1c, y2 = y + element +24, each X = int(ox + sx v), Y = int(oy + sy v) through the screen
        // table [35e170] +840..+84c. The colour by element +50 (1 182080, 2 802818, 3 105818, else none) with alpha
        // int(layer +e0 element +28 / 128); Z = layer +c4 + element +2c. At its +3b store (4819a8) the inputs are read and
        // computed here in PS2 words; the packet is never read.
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
        const auto element=c?c->r[4].uw[0]:0u;
        if(!c || !owner || element<0x100000)throw std::runtime_error("native equip highlight requires its builder");
        record(rt,element,0x60);const auto layer=value<uint32_t>(rt,element+0x14),table=value<uint32_t>(rt,0x35e170);
        if(value<uint32_t>(rt,element)!=0x1688e0 || layer<0x100000 || table<0x100000)throw std::runtime_error("native equip highlight escaped its element");
        record(rt,layer,0xe4);record(rt,table+0x840,0x10);
        namespace F=bozo::ps2f;uint32_t flags=0;
        const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
        const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
        const auto I=[](uint32_t v){return int32_t(F::toInt(v));};
        const auto w=[&](uint32_t at){return value<uint32_t>(rt,at);};
        const uint32_t sx=w(table+0x840),sy=w(table+0x844),ox=w(table+0x848),oy=w(table+0x84c),k8=0x41000000u,k12=0x41400000u;
        const uint32_t x=A(w(layer+0x40),w(element+0x18)),y=A(w(layer+0x44),w(element+0x1c)),x2=A(x,w(element+0x20)),y2=A(y,w(element+0x24));
        const int32_t Xa=I(A(ox,M(S(x,k12),sx))),Xb=I(A(ox,M(A(k8,x),sx))),Xc=I(A(ox,M(sx,S(x2,k8)))),Xd=I(A(ox,M(sx,A(k12,x2))));
        const int32_t Y0=I(A(oy,M(y,sy))),Y2=I(A(oy,M(sy,y2)));
        const uint32_t alpha=uint32_t(I(F::div(M(w(layer+0xe0),w(element+0x28)),0x43000000u,flags)))<<24;
        const auto mode=w(element+0x50);
        const uint32_t rgb=mode==1?0x182080u:mode==2?0x802818u:mode==3?0x105818u:0u;
        const uint32_t solid=rgb?alpha|rgb:0u,edge=rgb;   // the outer edges: the same colour, alpha 0
        const uint32_t z=w(layer+0xc4)+w(element+0x2c);
        auto bar=std::make_shared<NativeUiText>();bar->element=element;bar->iconsCaptured=true;
        const auto vtx=[&](int32_t X,int32_t Y,uint32_t colour){bozo::render::Vertex v{};v.x=X/16.f;v.y=Y/16.f;v.z=float(z);v.rgba=colour;return v;};
        const auto strip=[&](int32_t X0,uint32_t c0,int32_t X1,uint32_t c1){   // strip order (X0,Y0) (X1,Y0) (X0,Y2) (X1,Y2)
            const auto a=vtx(X0,Y0,c0),b=vtx(X1,Y0,c1),cc=vtx(X0,Y2,c0),dd=vtx(X1,Y2,c1);bar->alphaTriangles.insert(bar->alphaTriangles.end(),{a,b,cc,b,dd,cc});};
        strip(Xa,edge,Xb,solid);strip(Xb,solid,Xc,solid);strip(Xc,solid,Xd,edge);
        owner->nativeUiTexts().plates[element]=std::move(bar);
        return false;   // the original builder finishes; its packet is never sent
    }
    if(pc==0x481d20){
        // Equip page gauge (mod003 element class 168910, build 4819c0; Equip > an item with skill progress). The builder
        // writes, once per +3b clear, one REGLIST packet: a flat quad (PRIM 244: triangle strip, ABE, context 2) of colour
        // 101010 from (x + 2, y + 2) to (x + w, y + h), then two strips (PRIM 24c): the fill 2068e0 from (x, y) to
        // (x + f, y + h - 2) and the rest 404040 from (x + f, y) to (x + w - 2, y + h - 2), where x = layer +40 + element
        // +18, y = layer +44 + element +1c, w = element +20, h = element +24, f = (w - 2) element +50 / 100, each X =
        // int(ox + sx v), Y = int(oy + sy v) through the screen table [35e170] +840..+84c; alpha int(layer +e0 element +28 /
        // 128); Z = layer +c4 + element +2c. At its +3b store (481d20) the inputs are read and computed here in PS2 words
        // in the builder's order; the packet is never read.
        if(value<uint32_t>(rt,pc)!=0xa099003bu)return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
        const auto element=c?c->r[4].uw[0]:0u;
        if(!c || !owner || element<0x100000)throw std::runtime_error("native equip gauge requires its builder");
        if(value<uint32_t>(rt,element)!=0x168910)return false;   // the same code for another class
        record(rt,element,0x60);const auto layer=value<uint32_t>(rt,element+0x14),table=value<uint32_t>(rt,0x35e170);
        if(layer<0x100000 || table<0x100000)throw std::runtime_error("native equip gauge escaped its element");
        record(rt,layer,0xe4);record(rt,table+0x840,0x10);
        namespace F=bozo::ps2f;uint32_t flags=0;
        const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
        const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
        const auto I=[](uint32_t v){return int32_t(F::toInt(v));};
        const auto w=[&](uint32_t at){return value<uint32_t>(rt,at);};
        const uint32_t sx=w(table+0x840),sy=w(table+0x844),ox=w(table+0x848),oy=w(table+0x84c),k2=0x40000000u,k100=0x42c80000u;
        const uint32_t alpha=uint32_t(I(F::div(M(w(layer+0xe0),w(element+0x28)),0x43000000u,flags)))<<24;
        const uint32_t x=A(w(layer+0x40),w(element+0x18)),y=A(w(layer+0x44),w(element+0x1c)),width=w(element+0x20);
        const uint32_t fill=F::div(M(S(width,k2),w(element+0x50)),k100,flags);
        const int32_t Ya=I(A(oy,M(A(k2,y),sy))),Yb=I(A(oy,M(y,sy)));
        const int32_t X1=I(A(ox,M(A(k2,x),sx))),X0=I(A(ox,M(x,sx))),X2=I(A(ox,M(sx,A(x,fill))));
        const uint32_t xw=A(x,width),yh=A(y,w(element+0x24));
        const int32_t X3=I(A(ox,M(sx,xw))),X4=I(A(ox,M(sx,S(xw,k2))));
        const int32_t Yc=I(A(oy,M(sy,S(yh,k2)))),Yd=I(A(oy,M(sy,yh)));
        const uint32_t z=w(layer+0xc4)+w(element+0x2c);
        auto gauge=std::make_shared<NativeUiText>();gauge->element=element;gauge->iconsCaptured=true;
        const auto vtx=[&](int32_t X,int32_t Y,uint32_t colour){bozo::render::Vertex v{};v.x=X/16.f;v.y=Y/16.f;v.z=float(z);v.rgba=colour;return v;};
        const auto quad=[&](int32_t X0_,int32_t Y0_,int32_t X1_,int32_t Y1_,uint32_t colour){   // strip order (X0,Y0) (X1,Y0) (X0,Y1) (X1,Y1)
            const auto a=vtx(X0_,Y0_,colour),b=vtx(X1_,Y0_,colour),cc=vtx(X0_,Y1_,colour),dd=vtx(X1_,Y1_,colour);
            gauge->alphaTriangles.insert(gauge->alphaTriangles.end(),{a,b,cc,b,dd,cc});};
        quad(X1,Ya,X3,Yd,alpha|0x101010u);quad(X0,Yb,X2,Yc,alpha|0x2068e0u);quad(X2,Yb,X4,Yc,alpha|0x404040u);
        owner->nativeUiTexts().plates[element]=std::move(gauge);
        return false;   // the original builder finishes; its packet is never sent
    }
    if(pc==0x449790){
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures || c->r[20].uw[0]<0x100040)throw std::runtime_error("native ornament requires its builder");
        // Family 168010's writer 46cb50 calls this base (path A, 46cc3c; its return address is 449580's saved ra, SP+a0) and
        // then adds a strip of its own, captured at 46cfdc onto this plate.
        if(value<uint32_t>(rt,c->r[29].uw[0]+0xa0)==0x46cc44)nameTabPending()[rt]=c->r[20].uw[0]-0x40;
        const auto layer=c->r[21].uw[0],element=c->r[20].uw[0]-0x40,resource=c->r[17].uw[0];
        record(rt,element,0x60);record(rt,layer,0x290);record(rt,resource,0x240);
        if(value<uint32_t>(rt,element)!=0x165e00 || value<uint32_t>(rt,element+0x54)!=layer || value<uint32_t>(rt,resource)!=0x165b40 ||
           value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c)!=resource)
            throw std::runtime_error("native ornament escaped its element/resource");
        const auto image=textures->nativeTextures().imageAsset(resource);
        NativeOrnamentInputs in;in.left=c->fu[21];in.right=c->fu[20];in.top=c->fu[22];in.colour=c->r[19].uw[0];in.depth=value<uint32_t>(rt,layer+0xc4);
        in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
        if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
            throw std::runtime_error("native ornament has no published resource image");
        if((in.colour&0x00ffffffu)!=0x808080u)throw std::runtime_error("unqualified native ornament colour");
        const auto table=value<uint32_t>(rt,resource+0x224);record(rt,table+0x90,0x20);
        for(unsigned i=0;i<6;++i){in.rects[0][i]=value<uint16_t>(rt,table+0xa0+2*i);in.rects[1][i]=value<uint16_t>(rt,table+0x90+2*i);}
        auto ornament=std::make_shared<NativeUiText>(nativeOrnament(in,image->picture(0)));ornament->element=element;ornament->iconsCaptured=true;
        owner->nativeUiTexts().plates[element]=std::move(ornament);
        return false; // The original builder continues; its packet is never sent.
    }
    if(pc==0x4516f0 || pc==0x451b64){
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures)throw std::runtime_error("native pause element requires its builder");
        if(pc==0x4516f0){
            // Logo 166ef0 (4514f0) after its ALPHA/TEX0 writes: x f21, y f20,
            // colour s4, depth s1, rect s0 = table +30, resource s2, writer s5.
            const auto element=c->r[21].uw[0]-0x40,resource=c->r[18].uw[0];record(rt,element,0x60);record(rt,resource,0x240);
            const auto layer=value<uint32_t>(rt,element+0x54);record(rt,layer,0xe0);
            const auto table=value<uint32_t>(rt,resource+0x224);
            if(value<uint32_t>(rt,element)!=0x166ef0 || value<uint32_t>(rt,resource)!=0x165b40 || value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c)!=resource ||
               c->r[16].uw[0]!=table+0x30 || c->r[17].uw[0]!=value<uint32_t>(rt,layer+0xc4))
                throw std::runtime_error("native pause logo escaped its element/resource");
            const auto image=textures->nativeTextures().imageAsset(resource);
            NativePauseLogoInputs in;in.x=c->fu[21];in.y=c->fu[20];in.colour=c->r[20].uw[0];in.depth=c->r[17].uw[0];
            in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
            if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
                throw std::runtime_error("native pause logo has no published resource image");
            if((in.colour&0x00ffffffu)!=0x808080u)throw std::runtime_error("unqualified native pause logo colour");
            record(rt,table+0x30,12);for(unsigned i=0;i<6;++i)in.rect[i]=value<uint16_t>(rt,table+0x30+2*i);
            auto logo=std::make_shared<NativeUiText>(nativePauseLogo(in,image->picture(0)));logo->element=element;logo->iconsCaptured=true;
            owner->nativeUiTexts().plates[element]=std::move(logo);
        }else{
            // Bar 1670a0 (451a60) after its black rectangle: x f21, y f20 (scaled,
            // before the origin), origin s2/s1, layer s3, writer s0.
            const auto element=c->r[16].uw[0]-0x40,layer=c->r[19].uw[0];record(rt,element,0x60);record(rt,layer,0xe0);
            if(value<uint32_t>(rt,element)!=0x1670a0 || value<uint32_t>(rt,element+0x54)!=layer || !(value<uint8_t>(rt,element+0x50)&1))
                throw std::runtime_error("native pause bar escaped its element");
            const auto display=value<uint32_t>(rt,0x35de60);record(rt,display,0x3c70);
            const auto half=[](int32_t v){return v>=0?v>>1:(v+1)>>1;};
            NativePauseBarInputs in;in.x=c->fu[21];in.y=c->fu[20];in.depth=value<uint32_t>(rt,layer+0xc4);
            in.originX=0x800-half(value<int16_t>(rt,display+0x3c6c));in.originY=0x800-half(value<int16_t>(rt,display+0x3c6e));
            if(c->r[18].sw[0]!=in.originX || c->r[17].sw[0]!=in.originY)throw std::runtime_error("native pause bar origin differs from the display");
            auto bar=std::make_shared<NativeUiText>(nativePauseBar(in));bar->element=element;bar->iconsCaptured=true;
            owner->nativeUiTexts().plates[element]=std::move(bar);
        }
        return false; // The original builder continues; its packet is never sent.
    }
    if(pc==0x4696d0){
        // The plate line 167bd0's "built" store (s1 element; s0 its colour, t0 depth << 32, a3 / a1 Y0 / Y1 << 16, f5 / f4
        // X0 / X1, f9 / f8 the scales): the strip is computed from the element, these registers only confirm the build.
        if(value<uint32_t>(rt,pc)!=0xa226003bu)return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
        if(!c || !owner)throw std::runtime_error("native plate line requires its builder");
        const auto element=c->r[17].uw[0];record(rt,element,0x30);const auto layer=value<uint32_t>(rt,element+0x14);record(rt,layer,0xe0);
        if(value<uint32_t>(rt,element)!=0x167bd0u || value<uint32_t>(rt,layer)!=0x152060)throw std::runtime_error("native plate line escaped its class or layer");
        NativePlateLineInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);
        in.x=value<uint32_t>(rt,element+0x18);in.y=value<uint32_t>(rt,element+0x1c);in.width=value<uint32_t>(rt,element+0x20);in.height=value<uint32_t>(rt,element+0x24);
        in.alpha=value<uint32_t>(rt,element+0x28);in.layerAlpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0xc4)+value<uint32_t>(rt,element+0x2c);
        in.wide=(value<uint8_t>(rt,value<uint32_t>(rt,0x48e048)+0xde)>>5)&1;
        const auto context=value<uint32_t>(rt,0x35de60);in.frameWidth=value<int16_t>(rt,context+0x3c6c);in.frameHeight=value<int16_t>(rt,context+0x3c6e);
        const auto e=nativePlateLineEdges(in);
        if(c->r[16].uw[0]!=e.colour || c->r[8].ud[0]!=uint64_t(in.depth)<<32 || c->r[7].sd[0]!=int64_t(e.Y0)<<16 || c->r[5].sd[0]!=int64_t(e.Y1)<<16 ||
           c->fu[5]!=e.x0 || c->fu[4]!=e.x1)
            throw std::runtime_error(std::format("native plate line differs from its build (s0 {:x}/{:x}, a3 {:x}/{:x}, a1 {:x}/{:x}, f5 {:x}/{:x}, f4 {:x}/{:x})",
                c->r[16].uw[0],e.colour,c->r[7].ud[0],uint64_t(int64_t(e.Y0)<<16),c->r[5].ud[0],uint64_t(int64_t(e.Y1)<<16),c->fu[5],e.x0,c->fu[4],e.x1));
        auto result=std::make_shared<NativeUiText>();result->alphaTriangles=nativePlateLine(in);
        result->element=element;result->iconsCaptured=true;owner->nativeUiTexts().plates[element]=std::move(result);
        return false;   // the original builder continues; its packet is never sent
    }
    if(pc==0x46caa4 || pc==0x468614){
        // The "built" flag store of the symbol sprite 167fe0 (46caa4: s5 element; f8 its x scale, f6 / f5 / f3 / f2 its
        // edges times 16, the UVs on the stack) or the highlight bar 167b20 (468614: a0 element; t0 the outer colour, t8 / a2
        // two XYZ words; a1 and v1 are reloaded before it).
        if(value<uint32_t>(rt,pc)!=(pc==0x46caa4?0xa2a5003bu:0xa08a003bu))return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures)throw std::runtime_error("native symbol/highlight element requires its builder");
        const auto element=c->r[pc==0x46caa4?21:4].uw[0],sp=c->r[29].uw[0];record(rt,element,0x70);
        const auto layer=value<uint32_t>(rt,element+0x14);record(rt,layer,0xe0);
        if(value<uint32_t>(rt,element)!=(pc==0x46caa4?0x167fe0u:0x167b20u) || value<uint32_t>(rt,layer)!=0x152060)
            throw std::runtime_error("native symbol/highlight element escaped its class or layer");
        std::shared_ptr<NativeUiText> result;
        if(pc==0x468614){
            const auto display=value<uint32_t>(rt,0x35e170);record(rt,display+0x840,0x10);
            NativeHighlightInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);
            in.x=value<uint32_t>(rt,element+0x18);in.y=value<uint32_t>(rt,element+0x1c);in.width=value<uint32_t>(rt,element+0x20);in.height=value<uint32_t>(rt,element+0x24);
            in.alpha=value<uint32_t>(rt,element+0x28);in.layerAlpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0xc4)+value<uint32_t>(rt,element+0x2c);
            in.scaleX=value<uint32_t>(rt,display+0x840);in.scaleY=value<uint32_t>(rt,display+0x844);in.offsetX=value<uint32_t>(rt,display+0x848);in.offsetY=value<uint32_t>(rt,display+0x84c);
            const auto e=nativeHighlightEdges(in);
            const auto xyz=[&](int32_t x,int32_t y){return uint64_t(in.depth)<<32|uint32_t(x)|uint32_t(y)<<16;};
            if(c->r[8].uw[0]!=e.outer || c->r[24].ud[0]!=xyz(e.x[0],e.y[0]) || c->r[6].ud[0]!=xyz(e.x[2],e.y[0]))
                throw std::runtime_error(std::format("native highlight bar differs from its build (t0 {:x}/{:x}, t8 {:x}/{:x}, a2 {:x}/{:x})",
                    c->r[8].uw[0],e.outer,c->r[24].ud[0],xyz(e.x[0],e.y[0]),c->r[6].ud[0],xyz(e.x[2],e.y[0])));
            result=std::make_shared<NativeUiText>();result->alphaTriangles=nativeHighlight(in);
        }else{
            const auto type=value<int8_t>(rt,element+0x64);
            if(value<uint32_t>(rt,element+0x58)){
                // The uploader source (element +58 / +5c): its sprite was captured at its stores (UploaderSpriteSpec 167fe0).
                auto &cap=uploaderSpriteCaptures()[{rt,0x167fe0u}];
                if(cap.element!=element || cap.stage!=-1 || cap.text.icons.size()!=1)throw std::runtime_error("native symbol sprite's uploader picture was not captured");
                result=std::make_shared<NativeUiText>(std::move(cap.text));cap=UploaderSpriteCapture{};
                result->element=element;result->iconsCaptured=true;owner->nativeUiTexts().plates[element]=std::move(result);
                return false;
            }
            const auto resource=value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c);record(rt,resource,0x240);
            if(value<uint32_t>(rt,resource)!=0x165b40)throw std::runtime_error("native symbol sprite escaped its resource");
            const auto image=textures->nativeTextures().imageAsset(resource);
            NativeSymbolInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);
            in.x=value<uint32_t>(rt,element+0x18);in.y=value<uint32_t>(rt,element+0x1c);in.width=value<uint32_t>(rt,element+0x20);in.height=value<uint32_t>(rt,element+0x24);
            in.alpha=value<uint32_t>(rt,element+0x28);in.layerAlpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0xc4);in.type=type;
            in.wide=(value<uint8_t>(rt,value<uint32_t>(rt,0x48e048)+0xde)>>5)&1;
            const auto context=value<uint32_t>(rt,0x35de60);in.frameWidth=value<int16_t>(rt,context+0x3c6c);in.frameHeight=value<int16_t>(rt,context+0x3c6e);
            in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
            if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
                throw std::runtime_error("native symbol sprite has no published resource image");
            const auto rect=value<uint32_t>(rt,resource+0x224)+(type==2?0x50u:type==3?0x1d0u:type==4?0x1e0u:0x40u);record(rt,rect,12);
            for(unsigned i=0;i<6;++i)in.rect[i]=value<uint16_t>(rt,rect+2*i);
            const auto e=nativeSymbolEdges(in);const auto uv=nativePictureUv(in.rect,in.log2Width,in.log2Height);
            if(c->fu[8]!=e.scaleX || c->fu[6]!=e.x0 || c->fu[5]!=e.x1 || c->fu[3]!=e.ya || c->fu[2]!=e.yb)throw std::runtime_error("native symbol sprite edges differ from its build");
            if(value<int16_t>(rt,sp+0xb8)!=uv[0] || value<int16_t>(rt,sp+0xba)!=uv[1] || value<int16_t>(rt,sp+0xbc)!=uv[2] || value<int16_t>(rt,sp+0xbe)!=uv[3])
                throw std::runtime_error("native symbol sprite UVs differ from its build");
            result=std::make_shared<NativeUiText>(nativeSymbol(in,image->picture(0)));
        }
        result->element=element;result->iconsCaptured=true;owner->nativeUiTexts().plates[element]=std::move(result);
        return false;   // the original builder continues; its packet is never sent
    }
    if(pc==0x46cfdc){
        // Path A's last store: the strip after the ornament (NativeNameTabInputs). The ornament's plate was captured at 449790
        // in this same call (pending); s2 still holds the text bounds, f6 R, a1 / a0 the outer column's two XYZ words.
        if(value<uint32_t>(rt,pc)!=0xfd430000u)return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
        if(!c || !owner)throw std::runtime_error("native name tab strip requires its builder");
        const auto layer=c->r[21].uw[0],element=c->r[20].uw[0]-0x40,text=c->r[18].uw[0];
        auto &pending=nameTabPending();const auto it=pending.find(rt);
        if(it==pending.end() || it->second!=element)throw std::runtime_error("native name tab strip without its ornament");
        pending.erase(it);
        record(rt,element,0x60);record(rt,layer,0x370);
        if(value<uint32_t>(rt,element)!=0x165e00 || value<uint32_t>(rt,element+0x54)!=layer || value<uint32_t>(rt,layer+0x10)!=0x168010 || value<uint8_t>(rt,layer+0x365))
            throw std::runtime_error("native name tab strip escaped its element/layer");
        NativeNameTabInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);in.extra=value<uint32_t>(rt,layer+0x288);
        in.width=value<uint32_t>(rt,text+8);in.alpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0x224);
        const auto context=value<uint32_t>(rt,0x35de60);in.frameWidth=value<int16_t>(rt,context+0x3c6c);in.frameHeight=value<int16_t>(rt,context+0x3c6e);
        auto strip=nativeNameTabStrip(in);
        const auto xyz=[](const bozo::render::Vertex &v){return uint32_t(int32_t(v.x*16))|uint32_t(int32_t(v.y*16))<<16;};
        if(c->fu[6]!=nativeNameTabEdges(in).right || c->r[5].uw[0]!=xyz(strip[16]) || c->r[4].uw[0]!=xyz(strip[17]))
            throw std::runtime_error("native name tab strip differs from its build");
        const auto ornament=owner->nativeUiTexts().plate(element);
        if(!ornament || ornament->icons.empty())throw std::runtime_error("native name tab strip has no ornament plate");
        auto merged=std::make_shared<NativeUiText>(*ornament);merged->alphaTriangles.insert(merged->alphaTriangles.end(),strip.begin(),strip.end());
        owner->nativeUiTexts().plates[element]=std::move(merged);
        return false;   // the original writer continues; its packet is never sent
    }
    if(pc==0x46d080 || pc==0x46d538){
        // Family 168010's writer 46cb50, path B (see NativeNameTabInputs): 46d080 reads the text bounds' width (s2, 2ef860's
        // result); 46d538 stores the finished cursor, every input still live (layer s5, writer s4 = element + 40,
        // resource s3, L / R in f23 / f21, rect +210's UVs on the stack).
        if(value<uint32_t>(rt,pc)!=(pc==0x46d080?0xc6420008u:0xae92000cu))return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures)throw std::runtime_error("native name tab requires its builder");
        static std::map<const Runtime *,std::pair<uint32_t,uint32_t>> bounds;   // writer -> text bounds, from 46d080 to 46d538
        const auto layer=c->r[21].uw[0],writer=c->r[20].uw[0];
        if(pc==0x46d080){bounds[rt]={writer,c->r[18].uw[0]};return false;}
        const auto it=bounds.find(rt);if(it==bounds.end() || it->second.first!=writer)throw std::runtime_error("native name tab finished without its text bounds");
        const auto text=it->second.second;bounds.erase(it);
        const auto element=writer-0x40,sp=c->r[29].uw[0];record(rt,element,0x60);record(rt,layer,0x370);
        const auto resource=value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c);record(rt,resource,0x240);
        if(value<uint32_t>(rt,element)!=0x165e00 || value<uint32_t>(rt,element+0x54)!=layer || value<uint32_t>(rt,layer+0x10)!=0x168010 ||
           !value<uint8_t>(rt,layer+0x365) || c->r[19].uw[0]!=resource || value<uint32_t>(rt,resource)!=0x165b40)
            throw std::runtime_error("native name tab escaped its element/layer/resource");
        const auto image=textures->nativeTextures().imageAsset(resource);
        NativeNameTabInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);in.extra=value<uint32_t>(rt,layer+0x288);
        in.width=value<uint32_t>(rt,text+8);in.alpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0x224);
        in.mirrored=(value<uint8_t>(rt,layer+0x367)&15)==3;
        const auto context=value<uint32_t>(rt,0x35de60);in.frameWidth=value<int16_t>(rt,context+0x3c6c);in.frameHeight=value<int16_t>(rt,context+0x3c6e);
        in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
        if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
            throw std::runtime_error("native name tab has no published resource image");
        const auto table=value<uint32_t>(rt,resource+0x224);record(rt,table+0x200,0x20);
        for(unsigned i=0;i<6;++i){in.cap[i]=value<uint16_t>(rt,table+0x200+2*i);in.body[i]=value<uint16_t>(rt,table+0x210+2*i);}
        const auto edges=nativeNameTabEdges(in);const auto uv=nativePictureUv(in.body,in.log2Width,in.log2Height);
        if(c->fu[23]!=edges.left || c->fu[21]!=edges.right)throw std::runtime_error("native name tab edges differ from its build");
        if(value<int16_t>(rt,sp+0xb8)!=uv[0] || value<int16_t>(rt,sp+0xba)!=uv[1] || value<int16_t>(rt,sp+0xbc)!=uv[2] || value<int16_t>(rt,sp+0xbe)!=uv[3])
            throw std::runtime_error("native name tab UVs differ from its build");
        auto tab=std::make_shared<NativeUiText>(nativeNameTab(in,image->picture(0)));tab->element=element;tab->iconsCaptured=true;
        owner->nativeUiTexts().plates[element]=std::move(tab);
        return false;   // the original writer continues; its packet is never sent
    }
    if(pc==0x468950 || pc==0x468e58){
        // The "built" flag store of the shadow frame 167b50 (468950: a0 element, sp its frame) or the picture 167b80
        // (468e58: s5 element). Every scalar is recomputed from the element, its layer, the display records and the
        // resource; the build's own stack results (edges, alpha; UVs) are cross-checked.
        if(value<uint32_t>(rt,pc)!=(pc==0x468950?0xa083003bu:0xa2a4003bu))return std::nullopt;   // another overlay
        auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
        auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
        if(!c || !owner || !textures)throw std::runtime_error("native picture/frame element requires its builder");
        const auto element=c->r[pc==0x468950?4:21].uw[0],sp=c->r[29].uw[0];record(rt,element,0x60);
        const auto layer=value<uint32_t>(rt,element+0x14);record(rt,layer,0xe0);
        if(value<uint32_t>(rt,element)!=(pc==0x468950?0x167b50u:0x167b80u) || value<uint32_t>(rt,layer)!=0x152060)
            throw std::runtime_error("native picture/frame element escaped its class or layer");
        std::shared_ptr<NativeUiText> result;
        if(pc==0x468950){
            const auto display=value<uint32_t>(rt,0x35e170);record(rt,display+0x840,0x10);
            NativeShadowFrameInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);
            in.x=value<uint32_t>(rt,element+0x18);in.y=value<uint32_t>(rt,element+0x1c);in.width=value<uint32_t>(rt,element+0x20);in.height=value<uint32_t>(rt,element+0x24);
            in.alpha=value<uint32_t>(rt,element+0x28);in.layerAlpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0xc4);
            in.scaleX=value<uint32_t>(rt,display+0x840);in.scaleY=value<uint32_t>(rt,display+0x844);in.offsetX=value<uint32_t>(rt,display+0x848);in.offsetY=value<uint32_t>(rt,display+0x84c);
            const auto e=nativeShadowFrameEdges(in);
            for(unsigned k=0;k<4;++k)if(value<int32_t>(rt,sp+8*k)!=e.x[k] || value<int32_t>(rt,sp+8*k+4)!=e.y[k])throw std::runtime_error("native shadow frame edges differ from its build");
            if(value<uint32_t>(rt,sp+0x28) || value<uint32_t>(rt,sp+0x2c)!=e.alpha)throw std::runtime_error("native shadow frame colours differ from its build");
            result=std::make_shared<NativeUiText>(nativeShadowFrame(in));
        }else{
            const auto resource=value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c);record(rt,resource,0x240);
            if(c->r[19].uw[0]!=resource || value<uint32_t>(rt,resource)!=0x165b40)throw std::runtime_error("native picture element escaped its resource");
            const auto image=textures->nativeTextures().imageAsset(resource);
            NativePictureInputs in;in.layerX=value<uint32_t>(rt,layer+0x40);in.layerY=value<uint32_t>(rt,layer+0x44);
            in.x=value<uint32_t>(rt,element+0x18);in.y=value<uint32_t>(rt,element+0x1c);in.scale=value<uint32_t>(rt,element+0x54);
            in.alpha=value<uint32_t>(rt,element+0x28);in.layerAlpha=value<uint32_t>(rt,layer+0xe0);in.depth=value<uint32_t>(rt,layer+0xc4);
            const auto context=value<uint32_t>(rt,0x35de60);in.frameWidth=value<int16_t>(rt,context+0x3c6c);in.frameHeight=value<int16_t>(rt,context+0x3c6e);
            in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
            if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
                throw std::runtime_error("native picture element has no published resource image");
            const auto rect=value<uint32_t>(rt,resource+0x224)+0x1f0;record(rt,rect,12);
            for(unsigned i=0;i<6;++i)in.rect[i]=value<uint16_t>(rt,rect+2*i);
            const auto uv=nativePictureUv(in.rect,in.log2Width,in.log2Height);
            if(c->r[17].uw[0]!=rect || value<int16_t>(rt,sp+0x98)!=uv[0] || value<int16_t>(rt,sp+0x9a)!=uv[1] || value<int16_t>(rt,sp+0x9c)!=uv[2] || value<int16_t>(rt,sp+0x9e)!=uv[3])
                throw std::runtime_error("native picture element UVs differ from its build");
            result=std::make_shared<NativeUiText>(nativePicture(in,image->picture(0)));
        }
        result->element=element;result->iconsCaptured=true;owner->nativeUiTexts().plates[element]=std::move(result);
        return false;   // the original builder continues; its packet is never sent
    }
    if(pc!=0x4653e8 && pc!=0x465b38 && pc!=0x465f08)return std::nullopt;
    if(pc==0x465f08){
        // The tail is reached exactly when the capture at 4653e8 decided it is.
        auto *dd=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;auto *o=dd?vp2s::nativeCast<UiTextOwner>(&dd->host()):nullptr;
        if(!c || !o || c->r[17].uw[0]<0x100040)throw std::runtime_error("native name plate tail requires its builder");
        const auto captured=o->nativeUiTexts().plate(c->r[17].uw[0]-0x40);
        if(!captured || captured->lateIcons.size()!=1){
            const auto layer=c->r[18].uw[0],uploader=layer>=0x100000?value<uint32_t>(rt,layer+0x26c):0u;
            throw std::runtime_error(std::format("native name plate tail was not captured: plate={} icons={} layer={:x} +270={:x} uploader={:x} done={}",
                bool(captured),captured?captured->lateIcons.size():0,layer,layer>=0x100000?value<uint32_t>(rt,layer+0x270):0u,uploader,uploader?value<uint8_t>(rt,uploader+0x12ac)&1:0));}
        return false;
    }
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;auto *textures=d?vp2s::nativeCast<TextureOwner>(&d->host()):nullptr;
    if(!c || !owner || !textures || c->r[17].uw[0]<0x100040)throw std::runtime_error("native name plate requires its builder");
    const auto layer=c->r[18].uw[0],element=c->r[17].uw[0]-0x40,resource=c->r[21].uw[0];
    record(rt,element,0x60);record(rt,layer,0x2b0);record(rt,resource,0x240);
    if(value<uint32_t>(rt,element)!=0x167820 || value<uint32_t>(rt,element+0x54)!=layer || value<uint32_t>(rt,resource)!=0x165b40 ||
       value<uint32_t>(rt,value<uint32_t>(rt,0x48e048)+0x5c)!=resource)
        throw std::runtime_error("native name plate escaped its element/resource");
    const auto image=textures->nativeTextures().imageAsset(resource);
    NativeNamePlateInputs in;in.x=c->fu[24];in.y=c->fu[23];in.length=c->fu[28];in.colour=c->r[22].uw[0];in.depth=c->r[30].uw[0];
    in.tailOffset=value<uint32_t>(rt,layer+0x2a4);
    in.log2Width=value<uint8_t>(rt,resource+0x238);in.log2Height=value<uint8_t>(rt,resource+0x239);
    if(!image || in.log2Width>10 || in.log2Height>10 || image->width!=(1u<<in.log2Width) || image->height!=(1u<<in.log2Height))
        throw std::runtime_error("native name plate has no published resource image");
    const auto table=value<uint32_t>(rt,resource+0x224);record(rt,table+0xb0,0xb0);
    const uint32_t offsets[3]={0xb0,0x140,0x150};
    for(unsigned k=0;k<3;++k)for(unsigned i=0;i<6;++i)in.rects[k][i]=value<uint16_t>(rt,table+offsets[k]+2*i);
    // (the general record may be moved: decomp/moved.h; widescreen as the site 465600)
    in.narrowCap=((*vp2s::guestBytes(rt,value<uint32_t>(rt,0x48e04c)+3,1)>>4)&1) && !widescreenRequested();
    // 4653cc/4653e0: path B when the text size s0 < 29 or layer +2ac bit 0 (mirrored).
    in.pathB=pc==0x465b38;in.mirror=value<uint8_t>(rt,layer+0x2ac)&1;
    if(in.pathB!=(c->r[16].sw[0]<29 || in.mirror))throw std::runtime_error("native name plate path differs from its condition");
    const auto context=value<uint32_t>(rt,0x35de60);in.frameWidth=value<int16_t>(rt,context+0x3c6c);in.frameHeight=value<int16_t>(rt,context+0x3c6e);
    if((in.colour&0x00ffffffu)!=0x808080u)throw std::runtime_error("unqualified native name plate colour");
    // The tail's conditions, evaluated as 465ee0 does (nothing changes them in between).
    std::shared_ptr<const bozo::render::Texture> iconPicture;
    const auto uploader=value<uint32_t>(rt,layer+0x26c);
    if(value<uint32_t>(rt,layer+0x270) && uploader){record(rt,uploader,0x12b0);
        if(value<uint32_t>(rt,uploader)!=0x165630)throw std::runtime_error("native name plate tail has no texture uploader");
        if(value<uint8_t>(rt,uploader+0x12ac)&1){
            const auto index=value<uint32_t>(rt,layer+0x284);if(index>=16)throw std::runtime_error("native name plate image entry outside the uploader");
            const auto entry=uploader+0x10a8+0x18*index;const auto tex0=value<uint64_t>(rt,entry);
            const auto icon=textures->nativeTextures().imageAsset(entry);
            in.icon=true;in.textSize=c->r[16].sw[0];in.alpha=value<uint32_t>(rt,layer+0xe0);in.alphaScale=value<uint32_t>(rt,layer+0x298);
            in.iconLog2Width=unsigned(tex0>>26)&15;in.iconLog2Height=unsigned(tex0>>30)&15;
            const auto rect=value<uint32_t>(rt,layer+0x268);record(rt,rect,12);for(unsigned i=0;i<6;++i)in.iconRect[i]=value<uint16_t>(rt,rect+2*i);
            if(!icon || icon->width!=(1u<<in.iconLog2Width) || icon->height!=(1u<<in.iconLog2Height) || ((tex0>>56)&0x1f))
                throw std::runtime_error("native name plate image has no published uploader entry");
            iconPicture=icon->picture(0);
        }
    }
    auto plate=std::make_shared<NativeUiText>(nativeNamePlate(in,image->picture(0),std::move(iconPicture)));plate->element=element;plate->iconsCaptured=true;
    owner->nativeUiTexts().plates[element]=std::move(plate);
    return false; // The original scalar builder continues; its packet is never sent.
}
std::optional<bool> nativeUiTextInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x2e74f0 && pc!=0x2e7520 && pc!=0x2e7550 && pc!=0x2e757c && pc!=0x2e75a0 && pc!=0x2f0de0 && pc!=0x2eeb80 && pc!=0x2e83e4 && pc!=0x2ec9e4 && pc!=0x4c9f78)return std::nullopt;
    // mod028 4c9f78 (sw s1, 0x60(s5)): the battle text item callback 4c8fb0 commits its sprite cursor.
    if(pc==0x4c9f78 && (!rt || !vp2s::guestBytes(rt,pc,4) || value<uint32_t>(rt,pc)!=0xaeb10060u))return std::nullopt;
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=d?vp2s::nativeCast<UiTextOwner>(&d->host()):nullptr;
    auto *assets=d?vp2s::nativeCast<AssetOwner>(&d->host()):nullptr;
    if(!c || !owner || !assets)throw std::runtime_error("native UI text requires glyph/provenance owners");
    auto &texts=owner->nativeUiTexts();const auto sp=c->r[29].uw[0];
    if(pc==0x2ec9e4){
        const auto layer=c->r[4].uw[0];
        if(c->pc!=0x2ec9c0 || c->r[5].uw[0]!=layer+0xb0)throw std::runtime_error("native UI layer requires its complete original producer");
        const auto submission=texts.layer(rt,layer);owner->drawNativeUiLayer(submission);
        c->r[4].sd[0]=static_cast<int32_t>(submission.object);
        return true; // Copied native draws accepted; original compiled completion follows.
    }else if(pc==0x4c9f78){
        texts.battleGlyph(rt,owner->nativeGlyphs(),assets->nativeAssets(),c->r[21].uw[0],c->r[17].uw[0]);
    }else if(pc==0x2e74f0){
        if(c->pc!=pc || sp<0x50 || (sp&15) || !vp2s::guestBytes(rt,sp-0x50,0x50))throw std::runtime_error("native text emitter requires its complete original entry");
        texts.enter(rt,sp-0x50,c->r[4].uw[0],c->r[5].uw[0],c->r[6].sw[0]);
    }else if(pc==0x2f0de0 || pc==0x2eeb80){
        if(c->pc!=pc)throw std::runtime_error("native text release requires its destructor entry");
        if(c->r[4].uw[0]){
            const auto element=c->r[4].uw[0];
            if(pc==0x2eeb80 && value<uint32_t>(rt,element)!=0x15a350)throw std::runtime_error("native text 15a350 destructor outside its class");
            type(rt,element);
            auto *sprites=vp2s::nativeCast<UiSpriteOwner>(&d->host());
            if(sprites && sprites->nativeUiSprites().buildingText(element))throw std::runtime_error("native text destroyed during icon capture");
            texts.release(element);
        }
    }else if(pc==0x2e83e4){
        // Original scalar layout has finished its FPU rounding and RGB/alpha
        // calculation. Observe those game-code results, never packet contents.
        NativeUiGlyphPlacement p;
        p.fixedBox={c->r[16].sw[0],c->r[25].sw[0],c->r[24].sw[0],c->r[15].sw[0]};
        p.fixedShadowOffset={c->r[14].sw[0],c->r[13].sw[0]};
        p.depth=c->r[6].uw[0];p.colour=c->r[8].uw[0]|c->r[3].uw[0];p.shadowColour=c->r[9].uw[0];
        texts.place(sp+0x80,c->r[4].uw[0],p);
    }else if(pc==0x2e7520)texts.activate(sp,c->r[19].uw[0],c->r[18].uw[0],c->r[17].sw[0]);
    else if(pc==0x2e75a0)texts.finish(sp,c->r[19].uw[0]);
    else{
        if(pc==0x2e757c && c->r[25].uw[0]==0x4c8fb0u){texts.beginBattleGlyph(rt,sp,c->r[19].uw[0],c->r[18].uw[0],c->r[16].uw[0]);return false;}
        if(c->r[25].uw[0]!=(pc==0x2e757c?0x2e7e90u:0x2e76a0u))throw std::runtime_error("unported overridden native text item callback");
        texts.capture(rt,owner->nativeGlyphs(),assets->nativeAssets(),sp,c->r[19].uw[0],c->r[18].uw[0],c->r[16].uw[0],pc==0x2e7550);
    }
    return false; // Every original CPU instruction and real virtual callback stays compiled.
}
}
