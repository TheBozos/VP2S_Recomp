#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_trail.h"
#include "bozo/ee/dispatcher.h"
#include <cstring>
#include <format>
#include <stdexcept>
namespace vp2s {
namespace {
template<class T>T value(Runtime *rt,uint32_t at){
    at&=0x1ffffffu;   // the writer's buffer is named through the uncached alias (0x30000000)
    if(!rt || at<0x100000 || at>0x2000000-sizeof(T))throw std::runtime_error("native trail outside EE RAM");
    T v;std::memcpy(&v,guestBytes(rt,at,sizeof(T)),sizeof(T));return v;
}
constexpr uint32_t kClass=0x1545f0,kJobClass=0x15466c,kSite=0x235088;
}
NativeTrail nativeTrail(Runtime *rt,uint32_t object){
    if(value<uint32_t>(rt,object)!=kClass || value<uint32_t>(rt,object+0x90)!=kJobClass)throw std::runtime_error("native trail outside its class");
    NativeTrail t;t.object=object;
    const auto wide=value<uint8_t>(rt,object+0x9b),high=value<uint8_t>(rt,object+0x9c);
    if(wide!=8 || high!=7)throw std::runtime_error(std::format("unported native trail image size 2^{} x 2^{}",wide,high));
    t.width=1u<<wide;t.height=1u<<high;
    // The packet (built by 2350a0 at the writer's buffer + 0x40): A+D records as (data, register) quadwords.
    const auto packet=value<uint32_t>(rt,value<uint32_t>(rt,object+0x12c));
    // The image's GS blocks: +124 = block << 6 (236820 from the allocator 113730).
    const auto blocks=value<uint32_t>(rt,object+0x124)>>6;if(!blocks || (blocks&31) || blocks>0x3fff)throw std::runtime_error("native trail image blocks invalid");
    const auto reg=[&](uint32_t offset,uint32_t id){
        if(value<uint64_t>(rt,packet+offset+8)!=id)
            throw std::runtime_error(std::format("unported native trail packet: register {:x} expected at +{:x}, found {:x}",id,offset,value<uint64_t>(rt,packet+offset+8)));
        return value<uint64_t>(rt,packet+offset);};
    const auto tag=[&](uint32_t offset,uint64_t expected){
        if(value<uint64_t>(rt,packet+offset)!=expected)throw std::runtime_error(std::format("unported native trail packet: GIF tag at +{:x}",offset));};
    // Set-up: FRAME_1 (the image, PSMCT32, nothing masked), SCISSOR_1 over the image, ALPHA_1 0x44.
    tag(0x50,0x1000000000000008ull);
    if(reg(0x90,0x4a)!=0 || reg(0xb0,0x4c)!=(uint64_t((t.width/64)<<16)|(blocks/32)) || reg(0xc0,0x40)!=((uint64_t(t.height-1)<<48)|(uint64_t(t.width-1)<<16)) ||
       reg(0xd0,0x42)!=0x44)throw std::runtime_error("unported native trail set-up");
    // Pass 1, the first frame of a cast: the image cleared (untextured sprites, RGBAQ 0, four 64-pixel strips);
    // the later passes come 0xe0 earlier. Otherwise: the image onto itself (TEX0 = its own blocks), sprites with UV.
    uint32_t at=0;
    if(value<uint64_t>(rt,packet+0xe0)==0x1000000000000003ull){
        if(reg(0xf0,0x47)!=0x30000 || reg(0x100,0x00)!=0x06 || reg(0x110,0x01)!=0 || value<uint64_t>(rt,packet+0x120)!=0x2400000000000004ull ||
           value<uint64_t>(rt,packet+0x128)!=0x55)throw std::runtime_error("unported native trail clear");
        t.clear=true;at=0xe0;
    }else{
        tag(0xe0,0x1000000000000005ull);
        const auto self=reg(0x100,0x06);const auto rgbaDecay=reg(0x110,0x01);
        if((self&0x3fff)!=blocks || reg(0x120,0x47)!=0x30000 || reg(0x130,0x00)!=0x156 || (rgbaDecay&0xffffff)!=0x808080)throw std::runtime_error("unported native trail pass 1");
        t.decay=uint8_t(rgbaDecay>>24);
    }
    // Pass 2: the frame (the pass 3 FRAME's blocks) into the image, ATST LESS 0x80, ALPHA Cs + Cd * FIX.
    tag(0x250-at,0x1000000000000005ull);
    const auto frame=reg(0x260-at,0x06),blend=reg(0x290-at,0x42);
    if(((frame>>20)&0x3f)!=0 || reg(0x270-at,0x01)!=0x80808080 || reg(0x280-at,0x47)!=0x30805 || reg(0x2a0-at,0x00)!=0x156 || (blend&0xff)!=0x29)
        throw std::runtime_error("unported native trail pass 2");
    t.gain=uint8_t(blend>>32);
    // Pass 3: back over the frame with DATE / DATM, ATST GREATER 0, ALPHA 0x44.
    tag(0x500-at,0x1000000000000008ull);
    const auto back=reg(0x520-at,0x4c),scissor=reg(0x540-at,0x40);
    if((back&0x1ff)*32!=(frame&0x3fff) || (back>>32)!=0 || (reg(0x550-at,0x06)&0x3fff)!=blocks || reg(0x560-at,0x47)!=0x3c00d || reg(0x570-at,0x00)!=0x156 || reg(0x580-at,0x42)!=0x44 ||
       (scissor&0x7ff)!=0 || ((scissor>>32)&0x7ff)!=0)throw std::runtime_error("unported native trail pass 3");
    t.frameWidth=uint32_t((scissor>>16)&0x7ff)+1;t.frameHeight=uint32_t((scissor>>48)&0x7ff)+1;
    if(((back>>16)&0x3f)*64!=t.frameWidth || ((frame>>14)&0x3f)*64!=t.frameWidth)throw std::runtime_error("native trail frame widths disagree");
    tag(0x590-at,0x1000000000000001ull);
    const auto rgbaBack=reg(0x5a0-at,0x01);if((rgbaBack&0xffffff)!=0x808080)throw std::runtime_error("unported native trail pass 3 colour");
    t.opacity=uint8_t(rgbaBack>>24);
    return t;
}
std::optional<bool> nativeTrailInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=kSite)return std::nullopt;
    if(!c)throw std::runtime_error("native trail site has no CPU record");
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=d?vp2s::nativeCast<TrailOwner>(&d->host()):nullptr;
    if(!owner)throw std::runtime_error("native trail requires its renderer owner");
    const auto object=c->r[4].uw[0];
    // The enqueue runs only for objects the scene listed with +96 set (21eda0 / 21f3dc), after their build.
    if(!value<uint8_t>(rt,object+0x96))throw std::runtime_error("native trail enqueued without its build");
    owner->drawNativeTrail(nativeTrail(rt,object));
    return false;   // the patched call runs the job's completion 235050(object)
}
}
