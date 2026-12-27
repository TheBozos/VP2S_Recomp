#include "native_cast.h"
#include "native_conditional_sites.h"
#include "native_screen_rect.h"
#include "decomp/guest_bytes.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/ops_fpu.h"
#include <bit>
#include <cstring>
#include <format>
#include <stdexcept>
namespace vp2s {
namespace {
template<class T>T value(Runtime *rt,uint32_t at){
    if(!rt || at<0x100000 || at>0x2000000-sizeof(T))throw std::runtime_error("native screen rectangle outside EE RAM");
    T v;std::memcpy(&v,vp2s::guestBytes(rt,at,sizeof(T)),sizeof(T));return v;
}
}
// Flag byte +0xf5 of class 0x161230: the constructor (3d4b90) writes bits 0..4 only.
// The builder (3d3660) reads bits 2..4 (skip, pause gate, hidden); bits 0..1 steer the
// timer update and auto-destroy (3d46c0..3d47e4), and no class method reads bits 5..7.
// Bit 3 gates the draw on the field state: 3d4fe0(0x48e048, 8) is bit 5 of byte [*48e048] +de; set, the builder draws
// nothing (skipFade), clear, it draws as without the bit (Serdberg map 106's press-here spot). Bits 2 and 4 are unported.
constexpr uint8_t kFadeDrawFlags=0x14;
constexpr uint8_t kFadePauseGate=0x08;
bool fadeGateClosed(Runtime *rt,uint32_t object){
    return (value<uint8_t>(rt,object+0xf5)&kFadePauseGate) && (value<uint8_t>(rt,value<uint32_t>(rt,0x48e048)+0xde)&0x20);
}
// 3d37cc: ALPHA_2 = the qword at 3140e0 + 8 index, index = 2 for +f4 0 (0x44, normal), 1 for +f4 2 (0x148, additive:
// Cs As + Cd), 7 for +f4 1 (0x6), else +f4 itself. The table has 11 entries (0x0 0x148 0x44 0x142 0x49 0x46 0x9 0x6 0x54
// 0x58 0x52; the next qword is other data): chapter 5's event 524 fades with +f4 9 (0x58, Cs Ad + Cd).
uint64_t fadeAlpha(Runtime *rt,uint32_t object){
    const int8_t blend=int8_t(value<uint8_t>(rt,object+0xf4));const int index=blend==2?1:blend==1?7:blend==0?2:blend;
    if(index<0 || index>10)throw std::runtime_error(std::format("native fade blend index {} outside its table",index));
    return value<uint64_t>(rt,0x3140e0+8*uint32_t(index));
}
void NativeScreenRects::captureFade(Runtime *rt,const R5900Context *c){
    const auto object=c->r[17].uw[0];
    if(value<uint32_t>(rt,object)!=0x161230 || value<uint32_t>(rt,object+0x90)!=0x1612ac ||
       value<uint8_t>(rt,object+0xf2) || value<uint8_t>(rt,object+0xf3) || (value<uint8_t>(rt,object+0xf5)&kFadeDrawFlags))
        throw std::runtime_error(std::format("unported native fade type/mode (object {:x} class {:x}/{:x} f2..f5 {:x} {:x} {:x} {:x})",object,
            value<uint32_t>(rt,object),value<uint32_t>(rt,object+0x90),value<uint8_t>(rt,object+0xf2),value<uint8_t>(rt,object+0xf3),
            value<uint8_t>(rt,object+0xf4),value<uint8_t>(rt,object+0xf5)));
    const auto source=value<uint32_t>(rt,0x35de60);
    NativeScreenRect rect{.object=object,.colour=c->r[10].uw[0],.depth=c->r[16].uw[0],
        .x=c->r[5].sw[0],.y=c->r[6].sw[0],.right=c->r[7].sw[0],.bottom=c->r[8].sw[0],
        .sourceWidth=value<int16_t>(rt,source+0x3c6c),.sourceHeight=value<int16_t>(rt,source+0x3c6e),.alpha=fadeAlpha(rt,object),.context2=true};
    for(unsigned i=0;i<4;++i)if(((rect.alpha>>(2*i))&3)==3)throw std::runtime_error("native fade ALPHA factor 3");
    if(c->r[4].uw[0]!=value<uint32_t>(rt,object+0xc4) || rect.colour!=value<uint32_t>(rt,object+0xa0) ||
       rect.depth!=value<uint32_t>(rt,object+0xc0)+value<uint8_t>(rt,object+0xf1) || rect.depth>0xffffff ||
       rect.x || rect.y || rect.right!=rect.sourceWidth || rect.bottom!=rect.sourceHeight ||
       rect.sourceWidth<1 || rect.sourceWidth>2048 || rect.sourceHeight<1 || rect.sourceHeight>2048)
        throw std::runtime_error("native flat fade escaped original rectangle producer");
    fades[object]=rect;
}
bool NativeScreenRects::skipFade(Runtime *rt,uint32_t stack,uint32_t object){
    if(value<uint32_t>(rt,object)!=0x161230 || (value<uint8_t>(rt,object+0x63) && !fadeGateClosed(rt,object)))return false;
    if(calls.contains(stack) || skipped.contains(stack))throw std::runtime_error("native fade publication stack reused");
    const auto writer=value<uint32_t>(rt,object+0xc4);
    if(!writer || value<uint32_t>(rt,writer+8)!=value<uint32_t>(rt,writer+12))
        throw std::runtime_error("native unbuilt fade has writer content");
    skipped.emplace(stack,object);return true;
}
std::array<bozo::render::Vertex,12> nativeFadeWipe(const NativeFadeWipeInputs &in){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto W=[](int32_t v){return F::fromInt(uint32_t(v));};
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto S=[&](uint32_t a,uint32_t b){return F::sub(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    // 3d36fc: the screen box from the presentation size (sra rounds toward 0 here, sizes > 0).
    const int32_t left=0x800-(in.width>>1),top=0x800-(in.height>>1),right=0x800+(in.width>>1),bottom=0x800+(in.height>>1);
    const int32_t w=right-left,h=bottom-top;
    const uint32_t step=0x42e60000u,two=0x40000000u,max=0x457ff000u;   // 115, 2, 4095
    const uint32_t travel=M(F::div(in.time,in.duration,flags),W(w+0x1cc+h));
    uint32_t edge[12];const bool leftward=(in.to&0xff000000u)==0x80000000u;
    edge[0]=A(W(left),S(W(leftward?w:w+0x1cc),travel));edge[1]=A(edge[0],W(h));
    for(unsigned i=1;i<5;++i){edge[2*i]=leftward?A(step,edge[2*i-2]):S(edge[2*i-2],step);edge[2*i+1]=leftward?A(step,edge[2*i-1]):S(edge[2*i-1],step);}
    if(leftward){edge[10]=A(M(two,W(w)),edge[8]);edge[11]=A(W(w),edge[9]);}
    else{edge[10]=S(edge[8],W(w));edge[11]=S(edge[9],M(two,W(w)));}
    for(auto &e:edge){if(!F::lt(e,max))e=max;else if(F::lt(e,0))e=0;}
    const uint32_t from=leftward?in.from:in.to,to=leftward?in.to:in.from;
    const uint32_t range=S(W(int32_t(to>>24)),W(int32_t(from>>24)));
    std::array<bozo::render::Vertex,12> strip{};
    for(unsigned i=0;i<6;++i){
        const uint32_t colour=i<5?((from&0xffffffu)|(F::toInt(M(range,in.ramp[i]))<<24)):to;
        for(unsigned k=0;k<2;++k){auto &v=strip[2*i+k];
            v.x=float(int32_t(F::toInt(M(0x41800000u,edge[2*i+k]))))/16.f;v.y=float(k?top:bottom);v.z=float(in.depth);v.rgba=colour;}
    }
    return strip;
}
std::array<bozo::render::Vertex,18> nativeFadeCircle(const NativeFadeCircleInputs &in,const TrigCoefficients &trig){
    namespace F=bozo::ps2f;uint32_t flags=0;
    const auto A=[&](uint32_t a,uint32_t b){return F::add(a,b,flags);};
    const auto M=[&](uint32_t a,uint32_t b){return F::mul(a,b,flags);};
    const auto I=[](uint32_t f){return int32_t(F::toInt(f));};
    const auto W=[](int32_t v){return F::fromInt(uint32_t(v));};
    // The 16-bit XYZ2 fields (the builder ORs the sign-extended words, so a negative x would spill into y).
    const auto gs=[](int32_t v){if(v<0 || v>0xffff)throw std::runtime_error("native circle fade vertex outside the GS range");return float(v)/16.f;};
    const uint32_t scale=0x3f700000u,sixteen=0x41800000u,step=0x3ec90fdbu;   // 0.9375, 16, pi/8
    const uint32_t radiusX=A(M(scale,W(in.width)),in.centreX&0x7fffffffu),radiusY=A(M(scale,W(in.height)),in.centreY&0x7fffffffu);
    std::array<bozo::render::Vertex,18> fan{};
    fan[0]={.x=gs((I(in.centreX)+0x800)<<4),.y=gs((I(in.centreY)+0x800)<<4),.z=float(in.depth),.rgba=in.inner};
    uint32_t angle=0;
    for(unsigned k=1;k<18;++k){
        const float a=std::bit_cast<float>(angle);
        const uint32_t sine=std::bit_cast<uint32_t>(fullSine(a,trig).value),cosine=std::bit_cast<uint32_t>(fullCosine(a,trig).value);
        const int32_t y=I(M(sixteen,A(in.centreY,W(I(M(radiusY,sine^0x80000000u))+0x800))));
        const int32_t x=I(M(sixteen,A(in.centreX,W(I(M(radiusX,cosine))+0x800))));
        fan[k]={.x=gs(x),.y=gs(y),.z=float(in.depth),.rgba=in.outer};
        angle=A(angle,step);
    }
    return fan;
}
NativeScreenRect NativeScreenRects::beginFade(Runtime *rt,uint32_t stack,uint32_t object){
    if(value<uint32_t>(rt,object)==0x161230 && value<uint8_t>(rt,object+0xf3)==2){
        // Mode 2 (3d4178): ALPHA_2 from the +f4 = 0 entry 3140f0 (0x44), then 120fa0's packet: a 6-register
        // REGLIST (PRIM 24d, centre, ring 1, NOP) and two 8-pair RGBAQ/XYZ2 REGLISTs (352 bytes; with 120fa0 / 120f70's 32, 384). Colours as mode 1
        // (+f2 = 0: centre +a0, ring +98; otherwise centre +9c, ring +a0).
        if(calls.contains(stack))throw std::runtime_error("native fade publication stack reused");
        if(!value<uint8_t>(rt,object+0x63) || value<uint8_t>(rt,object+0x64)!=1 || value<uint8_t>(rt,object+0xf4) ||
           (value<uint8_t>(rt,object+0xf5)&kFadeDrawFlags) || value<uint64_t>(rt,0x3140f0)!=0x44)
            throw std::runtime_error("native circle fade has no completed builder");
        const auto scene=value<uint32_t>(rt,0x35ddf8);const auto layer=value<uint8_t>(rt,object+0x65);
        if(layer>1 || value<uint32_t>(rt,scene+0x40a8+layer*4)!=object || value<uint8_t>(rt,scene+0x40dc+layer)!=1)
            throw std::runtime_error("native fade has no pending scene owner");
        const bool swapped=value<uint8_t>(rt,object+0xf2)!=0;
        NativeFadeCircleInputs in{.centreX=value<uint32_t>(rt,object+0xc8),.centreY=value<uint32_t>(rt,object+0xcc),
            .width=value<int32_t>(rt,object+0xb8),.height=value<int32_t>(rt,object+0xbc),
            .inner=value<uint32_t>(rt,object+(swapped?0x9c:0xa0)),.outer=value<uint32_t>(rt,object+(swapped?0xa0:0x98)),
            .depth=value<uint32_t>(rt,object+0xc0)+value<uint8_t>(rt,object+0xf1)};
        if(in.depth>0xffffff)throw std::runtime_error("native circle fade depth outside 24 bits");
        const auto buffer=value<uint32_t>(rt,object+0xc4),base=value<uint32_t>(rt,buffer),begin=value<uint32_t>(rt,buffer+12),end=value<uint32_t>(rt,buffer+8);
        if(uint64_t(base)+0x40!=begin || uint64_t(begin)+384!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,buffer+16))*8)
            throw std::runtime_error(std::format("native circle fade writer has additional/unowned content (base {:x} begin {:x} end {:x} qwords {:x})",
                base,begin,end,value<uint32_t>(rt,buffer+16)));
        auto trig=nativeTrigCoefficients(rt);std::memcpy(&trig.halfPi,vp2s::guestBytes(rt,0x35da9c,4),4);   // 214210's own pi/2
        NativeScreenRect rect{.object=object,.colour=in.inner,.depth=in.depth,.fan=true,.fanVertices=nativeFadeCircle(in,trig),.context2=true};
        calls.emplace(stack,Lease{rect,buffer,begin,end});return rect;
    }
    if(value<uint32_t>(rt,object)==0x161230 && value<uint8_t>(rt,object+0xf3)==4){
        // Mode 4 (wipe): the builder's whole packet is the blend (ALPHA_2 from the
        // +f4 = 0 table entry 3140f0 = 0x44), PRIM 24c and the 6-pair strip: 256 bytes.
        if(calls.contains(stack))throw std::runtime_error("native fade publication stack reused");
        if(!value<uint8_t>(rt,object+0x63) || value<uint8_t>(rt,object+0x64)!=1 || value<uint8_t>(rt,object+0xf2) || value<uint8_t>(rt,object+0xf4) ||
           (value<uint8_t>(rt,object+0xf5)&kFadeDrawFlags) || value<uint64_t>(rt,0x3140f0)!=0x44)
            throw std::runtime_error("native wipe fade has no completed builder");
        const auto scene=value<uint32_t>(rt,0x35ddf8);const auto layer=value<uint8_t>(rt,object+0x65);
        if(layer>1 || value<uint32_t>(rt,scene+0x40a8+layer*4)!=object || value<uint8_t>(rt,scene+0x40dc+layer)!=1)
            throw std::runtime_error("native fade has no pending scene owner");
        const auto source=value<uint32_t>(rt,0x35de60);
        NativeFadeWipeInputs in{.from=value<uint32_t>(rt,object+0x98),.to=value<uint32_t>(rt,object+0x9c),.time=value<uint32_t>(rt,object+0xa4),
            .duration=value<uint32_t>(rt,object+0xa8),.width=value<int16_t>(rt,source+0x3c6c),.height=value<int16_t>(rt,source+0x3c6e),
            .depth=value<uint32_t>(rt,object+0xc0)+value<uint8_t>(rt,object+0xf1)};
        for(unsigned i=0;i<5;++i)in.ramp[i]=value<uint32_t>(rt,0x488430+4*i);
        if(in.width<2 || in.width>2048 || in.height<2 || in.height>2048 || in.depth>0xffffff ||
           value<int32_t>(rt,object+0xb8)!=2*(in.width>>1) || value<int32_t>(rt,object+0xbc)!=2*(in.height>>1))
            throw std::runtime_error("native wipe fade outside its screen box");
        const auto buffer=value<uint32_t>(rt,object+0xc4),base=value<uint32_t>(rt,buffer),begin=value<uint32_t>(rt,buffer+12),end=value<uint32_t>(rt,buffer+8);
        if(uint64_t(base)+0x40!=begin || uint64_t(begin)+256!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,buffer+16))*8)
            throw std::runtime_error("native wipe fade writer has additional/unowned content");
        NativeScreenRect rect{.object=object,.colour=in.to,.depth=in.depth,.sourceWidth=in.width,.sourceHeight=in.height,.wipe=true,.strip=nativeFadeWipe(in),.context2=true};
        calls.emplace(stack,Lease{rect,buffer,begin,end});return rect;
    }
    if(value<uint32_t>(rt,object)==0x161230 && value<uint8_t>(rt,object+0xf3)==1){
        // Mode 1 (3d38e0): ALPHA_2 from the +f4 = 0 entry 3140f0 (0x44), then one
        // REGLIST packet (120fa0, 6 qwords): PRIM 24c and four RGBAQ/XYZ2 pairs,
        // a two-colour Gouraud quad. Colours: +f2 = 0 gives a = +a0, b = +98,
        // otherwise a = +9c, b = +a0; vertices (+d0,+d4) a, (+d8,+dc) b,
        // (+e8,+ec) a, (+e0,+e4) b, each +0x800; depth +c0 + +f1. 128 bytes.
        if(calls.contains(stack))throw std::runtime_error("native fade publication stack reused");
        if(!value<uint8_t>(rt,object+0x63) || value<uint8_t>(rt,object+0x64)!=1 || value<uint8_t>(rt,object+0xf4) ||
           (value<uint8_t>(rt,object+0xf5)&kFadeDrawFlags) || value<uint64_t>(rt,0x3140f0)!=0x44)
            throw std::runtime_error(std::format("native gradient fade has no completed builder (object {:x} +63 {} +64 {} f2..f5 {:x} {:x} {:x} {:x} alpha {:x})",object,
                value<uint8_t>(rt,object+0x63),value<uint8_t>(rt,object+0x64),value<uint8_t>(rt,object+0xf2),value<uint8_t>(rt,object+0xf3),
                value<uint8_t>(rt,object+0xf4),value<uint8_t>(rt,object+0xf5),value<uint64_t>(rt,0x3140f0)));
        const auto scene=value<uint32_t>(rt,0x35ddf8);const auto layer=value<uint8_t>(rt,object+0x65);
        if(layer>1 || value<uint32_t>(rt,scene+0x40a8+layer*4)!=object || value<uint8_t>(rt,scene+0x40dc+layer)!=1)
            throw std::runtime_error("native fade has no pending scene owner");
        const bool swapped=value<uint8_t>(rt,object+0xf2)!=0;
        const uint32_t a=value<uint32_t>(rt,object+(swapped?0x9c:0xa0)),b=value<uint32_t>(rt,object+(swapped?0xa0:0x98));
        const uint32_t depth=value<uint32_t>(rt,object+0xc0)+value<uint8_t>(rt,object+0xf1);
        if(depth>0xffffff)throw std::runtime_error("native gradient fade depth outside 24 bits");
        const auto buffer=value<uint32_t>(rt,object+0xc4),base=value<uint32_t>(rt,buffer),begin=value<uint32_t>(rt,buffer+12),end=value<uint32_t>(rt,buffer+8);
        if(uint64_t(base)+0x40!=begin || uint64_t(begin)+128!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,buffer+16))*8)
            throw std::runtime_error("native gradient fade writer has additional/unowned content");
        NativeScreenRect rect{.object=object,.colour=a,.depth=depth,.wipe=true,.stripVertices=4,.context2=true};
        const uint32_t corners[4]={0xd0,0xd8,0xe8,0xe0};
        for(unsigned i=0;i<4;++i){const int32_t x=value<int32_t>(rt,object+corners[i]),y=value<int32_t>(rt,object+corners[i]+4);
            // XYZ2 keeps 12.4 bits: the game's (v + 0x800) << 4 must fit 16 bits.
            if(x<-0x800 || x>=0x800 || y<-0x800 || y>=0x800)throw std::runtime_error("native gradient fade vertex outside the GS range");
            auto &v=rect.strip[i];v.x=float(x+0x800);v.y=float(y+0x800);v.z=float(depth);v.rgba=(i&1)?b:a;}
        calls.emplace(stack,Lease{rect,buffer,begin,end});return rect;
    }
    if(calls.contains(stack))throw std::runtime_error("native fade publication stack reused");
    auto it=fades.find(object);
    if(it==fades.end() || value<uint32_t>(rt,object)!=0x161230 || !value<uint8_t>(rt,object+0x63) || value<uint8_t>(rt,object+0x64)!=1 ||
       value<uint8_t>(rt,object+0xf2) || value<uint8_t>(rt,object+0xf3) || (value<uint8_t>(rt,object+0xf5)&kFadeDrawFlags))
        throw std::runtime_error(std::format("native fade has no completed flat builder (object {:x} class {:x} captured {} +63 {} +64 {} f2..f5 {:x} {:x} {:x} {:x})",object,
            value<uint32_t>(rt,object),it!=fades.end(),value<uint8_t>(rt,object+0x63),value<uint8_t>(rt,object+0x64),value<uint8_t>(rt,object+0xf2),
            value<uint8_t>(rt,object+0xf3),value<uint8_t>(rt,object+0xf4),value<uint8_t>(rt,object+0xf5)));
    const auto scene=value<uint32_t>(rt,0x35ddf8);const auto layer=value<uint8_t>(rt,object+0x65);
    if(layer>1 || value<uint32_t>(rt,scene+0x40a8+layer*4)!=object || value<uint8_t>(rt,scene+0x40dc+layer)!=1)
        throw std::runtime_error("native fade has no pending scene owner");
    const auto buffer=value<uint32_t>(rt,object+0xc4),base=value<uint32_t>(rt,buffer),begin=value<uint32_t>(rt,buffer+12),end=value<uint32_t>(rt,buffer+8);
    if(uint64_t(base)+0x40!=begin || uint64_t(begin)+96!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,buffer+16))*8)
        throw std::runtime_error("native fade writer has additional/unowned content");
    calls.emplace(stack,Lease{it->second,buffer,begin,end});return it->second;
}
// mod003 class 1655a0 (interface 16561c at +90): the letterbox the game draws over its own 4:3 picture (16:9 bars, e.g.
// the "CHAPTER ONE" card). Its builder 4427e0 runs only while the game's screen size answer ([48e04c] +3 bit 0x10) is
// 4:3 and +a0 bit 0 is set: it restarts the writer at +94 (base + 0x40), writes the state defaults (442660) and ALPHA_2
// from 3140f0 (120860), then two flat rectangles through 120a80 (x, y, right, bottom, depth +9c, colour
// trunc(2 x +98) << 24) in the source picture's box (w = 2 (width / 2), h = 2 (height / 2)):
//   band = trunc(0.5 (h - 9 (h / 12))), top (0, 0, w + 64, band), bottom (0, trunc(h - band), w + 64, trunc(h)).
// 288 bytes in all. Its draw 4427a0 sets +64 and submits the writer through 120eb0 (a1 = object + 90); this owner
// begins at that call's delay slot 4427c4 and, as the console's queue does once the bars are drawn, reports the object
// done: the patched return enters its notify 442780 (4427d0 gives it the object). Without it the scene's next drain waits
// for ever when no text follows the bars in the layer (every 4:3 cutscene). Each rectangle is checked against the
// XYZ2 words the builder wrote (context 2, PRIM 244, ALPHA_2 0x44): they draw natively, the words stay unread.
std::array<NativeScreenRect,2> NativeScreenRects::beginLetterbox(Runtime *rt,uint32_t stack,uint32_t object){
    namespace F=bozo::ps2f;uint32_t flags=0;
    if(calls.contains(stack))throw std::runtime_error("native letterbox publication stack reused");
    if(value<uint32_t>(rt,object)!=0x1655a0 || value<uint32_t>(rt,object+0x90)!=0x16561c || value<uint8_t>(rt,object+0x63)!=1 ||
       !(value<uint8_t>(rt,object+0xa0)&1) || (*vp2s::guestBytes(rt,value<uint32_t>(rt,0x48e04c)+3,1)&0x10) || value<uint64_t>(rt,0x3140f0)!=0x44)
        throw std::runtime_error("native letterbox has no completed 4:3 builder");
    const auto source=value<uint32_t>(rt,0x35de60);
    const int32_t sourceWidth=value<int16_t>(rt,source+0x3c6c),sourceHeight=value<int16_t>(rt,source+0x3c6e);
    if(sourceWidth<2 || sourceWidth>2048 || sourceHeight<2 || sourceHeight>2048)throw std::runtime_error("native letterbox source outside its range");
    const uint32_t level=F::mul(0x40000000u,value<uint32_t>(rt,object+0x98),flags);   // 2 x +98
    if(!F::lt(level,0x43800000u) || F::lt(level,0))throw std::runtime_error("native letterbox alpha outside a byte");
    const uint32_t colour=F::toInt(level)<<24,depth=value<uint32_t>(rt,object+0x9c);
    if(depth>0xffffff)throw std::runtime_error("native letterbox depth outside 24 bits");
    const int32_t w=2*(sourceWidth>>1),h=2*(sourceHeight>>1);const uint32_t height=F::fromInt(uint32_t(h));
    const int32_t band=int32_t(F::toInt(F::mul(0x3f000000u,F::sub(height,F::mul(0x41100000u,F::div(height,0x41400000u,flags),flags),flags),flags)));
    const int32_t boxes[2][4]={{0,0,w+64,band},{0,int32_t(F::toInt(F::sub(height,F::fromInt(uint32_t(band)),flags))),w+64,int32_t(F::toInt(height))}};
    const auto writer=value<uint32_t>(rt,object+0x94),base=value<uint32_t>(rt,writer),begin=value<uint32_t>(rt,writer+12),end=value<uint32_t>(rt,writer+8);
    if(uint64_t(base)+0x40!=begin || uint64_t(begin)+288!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,writer+16))*8)
        throw std::runtime_error("native letterbox writer has additional/unowned content");
    std::array<NativeScreenRect,2> rects;
    for(unsigned i=0;i<2;++i){
        auto &r=rects[i];r={.object=object,.colour=colour,.depth=depth,.x=boxes[i][0],.y=boxes[i][1],.right=boxes[i][2],.bottom=boxes[i][3],
                            .sourceWidth=sourceWidth,.sourceHeight=sourceHeight,.context2=true};
        // Rectangle i at begin + a0 + 40 i: GIF tag, PRIM, RGBAQ, then XYZ2 (x0,y0) (x1,y0) (x0,y1) (x1,y1).
        const uint32_t at=(begin&0x1ffffff)+0xa0+0x40*i;
        const auto gs=[&](int32_t v,int32_t size){return uint64_t(uint32_t((0x800-size/2+v)<<4)&0xffffu);};
        bool same=value<uint64_t>(rt,at+0x10)==0x244 && value<uint32_t>(rt,at+0x18)==colour;
        for(unsigned k=0;k<4;++k){const uint64_t want=gs(k&1?r.right:r.x,sourceWidth)|gs(k&2?r.bottom:r.y,sourceHeight)<<16|uint64_t(depth)<<32;
            same=same && value<uint64_t>(rt,at+0x20+8*k)==want;}
        if(!same)throw std::runtime_error(std::format("native letterbox rectangle {} differs from its builder's ({},{},{},{} colour {:08x})",i,r.x,r.y,r.right,r.bottom,colour));
    }
    calls.emplace(stack,Lease{rects[0],writer,begin,end});return rects;
}
void NativeScreenRects::skipLetterbox(uint32_t stack,uint32_t object){
    if(calls.contains(stack) || skipped.contains(stack))throw std::runtime_error("native letterbox publication stack reused");
    skipped.emplace(stack,object);   // nothing built (an empty writer: 120eb0 leaves it alone); still reported done
}
// mod003 class 167170 (interface 1671ec at +90): the pause's owner. Opened over the area map (START, "Controls"), its
// builder 452500 darkens the map (+c5 bit 5; the field's pause draws its frozen frame instead, class 1670d0): writer +9c
// restarted at base + 0x40, ALPHA_2 from 3140f0 (120860), then one flat rectangle through 120a80 across the source
// picture (w = 2 (width / 2), h = 2 (height / 2)), depth ffffaa, colour trunc(0.8 x +b0) << 24. 96 bytes. Its submit
// 4524c0 and notify 4524a0 are the letterbox's in shape: this owner begins at the call's delay slot 4524e4, and the
// patched return reports the object done (4524f0 gives the notify the object). The words are checked, not drawn from.
NativeScreenRect NativeScreenRects::beginPauseSheet(Runtime *rt,uint32_t stack,uint32_t object){
    namespace F=bozo::ps2f;uint32_t flags=0;
    if(calls.contains(stack))throw std::runtime_error("native pause sheet publication stack reused");
    if(value<uint32_t>(rt,object)!=0x167170 || value<uint32_t>(rt,object+0x90)!=0x1671ec || value<uint8_t>(rt,object+0x63)!=1 ||
       !(value<uint8_t>(rt,object+0xc5)&0x20) || value<uint64_t>(rt,0x3140f0)!=0x44)
        throw std::runtime_error("native pause sheet has no completed builder");
    const auto source=value<uint32_t>(rt,0x35de60);
    const int32_t sourceWidth=value<int16_t>(rt,source+0x3c6c),sourceHeight=value<int16_t>(rt,source+0x3c6e);
    if(sourceWidth<2 || sourceWidth>2048 || sourceHeight<2 || sourceHeight>2048)throw std::runtime_error("native pause sheet source outside its range");
    const auto writer=value<uint32_t>(rt,object+0x9c),base=value<uint32_t>(rt,writer),begin=value<uint32_t>(rt,writer+12),end=value<uint32_t>(rt,writer+8);
    if(uint64_t(base)+0x40!=begin || uint64_t(begin)+96!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,writer+16))*8)
        throw std::runtime_error("native pause sheet writer has additional/unowned content");
    const uint32_t level=F::mul(0x3f4ccccdu,value<uint32_t>(rt,object+0xb0),flags);   // 0.8 x +b0, a 0..128 ramp
    if(!F::lt(level,0x43800000u) || F::lt(level,0))throw std::runtime_error("native pause sheet alpha outside a byte");
    NativeScreenRect r{.object=object,.colour=F::toInt(level)<<24,.depth=0xffffaa,.right=2*(sourceWidth>>1),.bottom=2*(sourceHeight>>1),
                       .sourceWidth=sourceWidth,.sourceHeight=sourceHeight,.context2=true};
    // begin + 20: GIF tag, PRIM, RGBAQ, then XYZ2 (x0,y0) (x1,y0) (x0,y1) (x1,y1).
    const uint32_t at=(begin&0x1ffffff)+0x20;
    const auto gs=[](int32_t v,int32_t size){return uint64_t(uint32_t((0x800-size/2+v)<<4)&0xffffu);};
    bool same=value<uint64_t>(rt,at+0x10)==0x244 && value<uint32_t>(rt,at+0x18)==r.colour;
    for(unsigned k=0;k<4;++k)same=same && value<uint64_t>(rt,at+0x20+8*k)==(gs(k&1?r.right:0,sourceWidth)|gs(k&2?r.bottom:0,sourceHeight)<<16|uint64_t(r.depth)<<32);
    if(!same)throw std::runtime_error(std::format("native pause sheet differs from its builder's (colour {:08x})",r.colour));
    calls.emplace(stack,Lease{r,writer,begin,end});return r;
}
void NativeScreenRects::releaseFade(uint32_t object){
    for(const auto &[stack,call]:calls)if(call.rect.object==object)throw std::runtime_error("native fade destroyed during publication");
    fades.erase(object);
}
NativeScreenRect NativeScreenRects::begin(Runtime *rt,uint32_t stack,uint32_t object){
    if(calls.contains(stack))throw std::runtime_error("native screen rectangle invocation repeats");
    if(value<uint32_t>(rt,object)!=0x15bc00 || value<uint32_t>(rt,object+0x90)!=0x15bc7c ||
       value<uint8_t>(rt,object+0xf3) || value<uint8_t>(rt,object+0xf4))
        throw std::runtime_error("unported native screen rectangle mode/type");
    const auto scene=value<uint32_t>(rt,0x35ddf8);
    const auto layer=value<uint8_t>(rt,object+0x65);
    if(layer>1 || value<uint32_t>(rt,scene+0x40a8+layer*4)!=object || value<uint8_t>(rt,scene+0x40dc+layer)!=1)
        throw std::runtime_error("native screen rectangle has no pending scene object");
    NativeScreenRect rect{.object=object,.colour=value<uint32_t>(rt,object+0x9c),
        .depth=value<uint32_t>(rt,object+0xbc)+value<uint8_t>(rt,object+0xf1),
        .x=value<int32_t>(rt,object+0xac),.y=value<int32_t>(rt,object+0xb0),
        .right=value<int32_t>(rt,object+0xb4),.bottom=value<int32_t>(rt,object+0xb8)};
    const auto source=value<uint32_t>(rt,0x35de60);
    rect.sourceWidth=value<int16_t>(rt,source+0x3c6c);rect.sourceHeight=value<int16_t>(rt,source+0x3c6e);
    if(rect.right<rect.x || rect.bottom<rect.y || rect.right>8192 || rect.bottom>8192 || rect.x < -8192 || rect.x>8192 || rect.y < -8192 || rect.y>8192 || rect.depth>0xffffff)
        throw std::runtime_error("native screen rectangle dimensions/depth outside admitted range");
    if(rect.sourceWidth<1 || rect.sourceWidth>2048 || rect.sourceHeight<1 || rect.sourceHeight>2048)
        throw std::runtime_error("native screen rectangle source dimensions outside admitted range");
    const auto writer=value<uint32_t>(rt,object+0xc0),base=value<uint32_t>(rt,writer),
        begin=value<uint32_t>(rt,writer+12),end=value<uint32_t>(rt,writer+8);
    // Mode 0's exact writer extent: native defaults, blend selection, rectangle.
    // Contents are not decoded. Original scalar flush keeps their bookkeeping.
    if(uint64_t(base)+0x40!=begin || uint64_t(begin)+224!=end || uint64_t(end)+16>uint64_t(base)+uint64_t(value<uint32_t>(rt,writer+16))*8)
        throw std::runtime_error("native screen rectangle writer has additional/unowned content");
    calls.emplace(stack,Lease{rect,writer,begin,end});return rect;
}
std::array<bozo::render::Vertex,6> nativeScreenRectangleVertices(const NativeScreenRect &rect){
    const bool right[6]={false,true,false,true,true,false},bottom[6]={false,false,true,false,true,true};
    std::array<bozo::render::Vertex,6> vertices;
    for(unsigned i=0;i<6;++i){
        vertices[i].x=float(2048-rect.sourceWidth/2+(right[i]?rect.right:rect.x));
        vertices[i].y=float(2048-rect.sourceHeight/2+(bottom[i]?rect.bottom:rect.y));
        vertices[i].z=float(rect.depth);vertices[i].rgba=rect.colour;
    }
    return vertices;
}
void NativeScreenRects::retire(Runtime *rt,R5900Context *c){
    auto &lease=calls.at(c->r[29].uw[0]+0x30);
    if(lease.retired || c->r[17].uw[0]!=lease.writer || c->r[9].uw[0]!=lease.rect.object+0x90 ||
       c->r[16].uw[0]!=lease.end+16 || c->r[2].uw[0]!=lease.begin || c->r[5].uw[0]!=2 || c->r[6].uw[0] || c->r[8].uw[0]!=(lease.end+16-lease.begin)/16 ||
       value<uint32_t>(rt,lease.writer+8)!=lease.end || value<uint32_t>(rt,lease.writer+12)!=lease.begin)
        throw std::runtime_error("native screen rectangle changed during original flush");
    lease.retired=true;
}
void NativeScreenRects::flushed(Runtime *rt,uint32_t stack){
    auto &lease=calls.at(stack);
    if(!lease.retired || lease.flushed || value<uint32_t>(rt,lease.writer+8)!=lease.end+16 || value<uint32_t>(rt,lease.writer+12)!=lease.end+16)
        throw std::runtime_error("native screen rectangle did not finish its scalar flush");
    lease.flushed=true;
}
uint32_t NativeScreenRects::complete(uint32_t stack){
    if(const auto it=skipped.find(stack);it!=skipped.end()){const auto object=it->second;skipped.erase(it);return object;}
    const auto lease=calls.at(stack);if(!lease.flushed)throw std::runtime_error("native screen rectangle completed before its flush");
    calls.erase(stack);return lease.rect.object;
}
std::optional<bool> nativeScreenRectInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(!nativeScreenRectSite(pc))return std::nullopt;   // its sites: native_conditional_sites.h
    if(pc!=0x3721a4 && pc!=0x3721b0 && pc!=0x3d38d4 && pc!=0x3d363c && pc!=0x3d364c && pc!=0x3d49b0 && pc!=0x4427c4 && pc!=0x4427d0 && pc!=0x4524e4 && pc!=0x4524f0 && pc!=0x120f4c && pc!=0x120f58)return std::nullopt;
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=d?vp2s::nativeCast<ScreenRectOwner>(&d->host()):nullptr;
    if(!owner || !c){if(pc==0x120f4c || pc==0x120f58)return std::nullopt;throw std::runtime_error("native screen rectangle requires an owner");}
    auto &rects=owner->nativeScreenRects();const auto sp=c->r[29].uw[0];
    if(pc==0x3d38d4)rects.captureFade(rt,c);
    else if(pc==0x3d49b0)rects.releaseFade(c->r[4].uw[0]);
    else if(pc==0x3d363c){
        if(rects.skipFade(rt,sp,c->r[4].uw[0]))return false;
        const auto rect=rects.beginFade(rt,sp,c->r[4].uw[0]);
        try{owner->drawNativeScreenRect(rect);}catch(...){rects.cancel(sp);throw;}
    }else if(pc==0x3d364c)c->r[4].sd[0]=int32_t(rects.complete(sp));
    else if(pc==0x3721a4){
        if(c->pc!=0x372180 || c->r[5].uw[0]!=c->r[4].uw[0]+0x90)throw std::runtime_error("native screen rectangle requires its complete producer");
        const auto rect=rects.begin(rt,sp,c->r[4].uw[0]);
        try{owner->drawNativeScreenRect(rect);}catch(...){rects.cancel(sp);throw;}
    }else if(pc==0x4427c4){
        // The letterbox's draw 4427a0: its submission call's delay slot (a1 = object + 90 already set).
        const auto object=c->r[4].uw[0];
        if((c->pc!=0x4427a0 && c->pc!=0x4427c0) || !object || c->r[5].uw[0]!=object+0x90)throw std::runtime_error("native letterbox requires its draw method");
        const auto writer=value<uint32_t>(rt,object+0x94);
        if(!writer || value<uint32_t>(rt,writer+8)==value<uint32_t>(rt,writer+12)){rects.skipLetterbox(sp,object);return false;}   // not built this frame
        const auto bars=rects.beginLetterbox(rt,sp,object);
        try{for(const auto &bar:bars)owner->drawNativeScreenRect(bar);}catch(...){rects.cancel(sp);throw;}
    }else if(pc==0x4524e4){
        // The pause owner's submit 4524c0: its submission call's delay slot (a1 = object + 90 already set).
        const auto object=c->r[4].uw[0];
        if((c->pc!=0x4524c0 && c->pc!=0x4524e0) || !object || c->r[5].uw[0]!=object+0x90)throw std::runtime_error("native pause sheet requires its submit method");
        const auto writer=value<uint32_t>(rt,object+0x9c);
        if(!writer || value<uint32_t>(rt,writer+8)==value<uint32_t>(rt,writer+12)){rects.skipLetterbox(sp,object);return false;}   // not built this frame
        const auto rect=rects.beginPauseSheet(rt,sp,object);
        try{owner->drawNativeScreenRect(rect);}catch(...){rects.cancel(sp);throw;}
    }else if(pc==0x4427d0 || pc==0x4524f0){
        c->r[4].sd[0]=static_cast<int32_t>(rects.complete(sp));
    }else if(pc==0x3721b0){
        if(c->pc!=0x3721a8)throw std::runtime_error("native screen rectangle completion escaped its return");
        c->r[4].sd[0]=static_cast<int32_t>(rects.complete(sp));
    }else{
        if(!rects.active(sp+0x30))return std::nullopt;
        if(pc==0x120f4c)rects.retire(rt,c);else rects.flushed(rt,sp+0x30);
    }
    return false; // Preserve the original scalar instruction, including both delay slots.
}
}
