// The story block's readers (game-data block 3, kStoryBlock; tools/vp2_decomp_census.py), decompiled as resumable
// routines: each opens with the block lookup (block_lookup.h), whose three calls are its sites.
#include "decomp/block_lookup.h"
#include "decomp/game_data.h"

namespace vp2s::decomp {
void linkStoryRoutines(){}
}

namespace {
using vp2s::decomp::Call;
using vp2s::decomp::kStoryBlock;

// The story flags: 1024 bits from +694 of the story block, flag n at byte n / 8, bit n % 8.
constexpr uint32_t kStoryFlags=0x694,kStoryFlagCount=1024;

// The prologue every 0x20-byte-frame reader shares: ra at +10, s0 at +0, s0 = the argument register `from`.
void enterWithS0(const Call &call,int from){
    R5900Context *const ctx=call.ctx;
    ctx->r[29].ud[0]=Call::sx32(ctx->r[29].uw[0]-0x20);
    call.store<uint64_t>(ctx->r[29].uw[0]+0x10,ctx->r[31].ud[0]);
    call.save128(ctx->r[29].uw[0],16);
    ctx->r[16].ud[0]=ctx->r[from].ud[0];
}
void leaveWithS0(const Call &call){
    R5900Context *const ctx=call.ctx;
    ctx->r[31].ud[0]=call.load<uint64_t>(ctx->r[29].uw[0]+0x10);
    call.load128(ctx->r[29].uw[0],16);
    ctx->r[29].ud[0]=Call::sx32(ctx->r[29].uw[0]+0x20);
}

// Bit n of the bytes from `base` of the story block, as the game tests it everywhere: byte n / 8 (rounded toward
// zero: (n + 7) >> 3 when negative), bit n & 7 (less 8 when n is negative, the shift taken mod 32). Leaves v0 the
// result, v1 the bit's shift, a0 the byte, as the original.
bool storyBit(const Call &call,uint32_t story,uint32_t base,int32_t n){
    R5900Context *const ctx=call.ctx;
    const int32_t byte=n<0?(n+7)>>3:n>>3;
    const uint32_t bits=call.load<uint8_t>(story+uint32_t(byte)+base);
    uint32_t bit=uint32_t(n)&7;
    if(n<0 && bit!=0)bit-=8;
    const bool set=(bits&(1u<<(bit&31)))!=0;
    ctx->r[2].ud[0]=set?1:0;
    ctx->r[3].ud[0]=Call::sx32(bit);
    ctx->r[4].ud[0]=bits;
    return set;
}

constexpr uint32_t kFlagCalls[3]={0x440bf4,0x440bfc,0x440c08};
constexpr vp2s::decomp::Site kFlagSites[]={{0x440bf4,0x10d0f0},{0x440bfc,0x1010a0},{0x440c08,0x1012b0}};
}

// bool Story::flag(this, int n) (mod003 440be0, the most called reader: 135 000 calls in the bench): story flag n,
// false past the last. A negative n reads below the flags as the original does (its shifts kept: (n + 7) >> 3, the
// bit (n & 7) - 8 taken mod 32).
VP2S_RESUMABLE(0x440be0,"Story::flag",0x27bdffe0u,kFlagSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    if(call.resumedAt==0x440be0)enterWithS0(call,5);
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kFlagCalls,call.resumedAt))return;
    const int32_t n=ctx->r[16].sw[0];
    R(3)=Call::sx32(uint32_t(n>>3));
    if(n<int32_t(kStoryFlagCount))storyBit(call,ctx->r[2].uw[0],kStoryFlags,n);
    else R(2)=0;
    leaveWithS0(call);
}

namespace {
constexpr uint32_t kFieldList=0x482800,kFieldListHead=0x20,kFieldRecord=0x10;   // mod003's field file list
constexpr uint32_t kStoryVariant=0x1a0;   // the story block's word that picks a field's variant
constexpr uint32_t kVariantCalls[3]={0x4404d4,0x4404dc,0x4404e8};
constexpr vp2s::decomp::Site kVariantSites[]={{0x4404d4,0x10d0f0},{0x4404dc,0x1010a0},{0x4404e8,0x1012b0}};
}

// int Story::fieldVariant(int field) (mod003 4404c0): byte +B of the field list's record `field` (its first variant)
// plus twice the story's variant word (+1A0).
VP2S_RESUMABLE(0x4404c0,"Story::fieldVariant",0x27bdffe0u,kVariantSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    if(call.resumedAt==0x4404c0)enterWithS0(call,4);
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kVariantCalls,call.resumedAt))return;
    const uint32_t record=ctx->r[16].uw[0]*kFieldRecord;   // sll 4
    const uint32_t first=call.load<uint8_t>(kFieldList+kFieldListHead+record+0xb);
    const uint32_t variant=call.load<uint32_t>(ctx->r[2].uw[0]+kStoryVariant);
    R(2)=Call::sx32(first+(variant<<1));
    R(3)=first;R(4)=Call::sx32(record);   // left behind
    leaveWithS0(call);
}

namespace {
// The script's condition codes (a 16-bit code + 0x2000, by its top nibble):
constexpr uint32_t kObjectResult=0x424,kObjectLocals=0x428;   // the script object's last result, its local words
constexpr uint32_t kStoryWords=0x194,kStoryBits=0x4,kStoryTemporaryBits=0x184;
constexpr uint32_t kConditionCalls[3]={0x3ed3b8,0x3ed3c0,0x3ed3cc};
constexpr vp2s::decomp::Site kConditionSites[]={{0x3ed3b8,0x10d0f0},{0x3ed3c0,0x1010a0},{0x3ed3cc,0x1012b0}};
}

// A script variable's value by its code c (the decoding Script::condition and Script::value share), after the story
// block's lookup: v0 the value, v1 / a0 / a1 as the original's compare chain and bit test leave them.
static void readVariable(const Call &call,uint32_t c,uint32_t object,uint32_t story){
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    const uint32_t kind=c&0xf000;
    R(4)=kind;
    R(3)=kind==0x5000 || kind==0x4000?0x4000:kind==0x3000 || kind==0x2000?0x2000:0x1000;
    switch(kind){
    case 0x0000:R(2)=Call::sx32(call.load<uint32_t>(object+kObjectLocals+((c&0xfff)<<2)));break;
    case 0x1000:
        R(3)=Call::sx32((c&0xfff)<<2);
        R(2)=Call::sx32(call.load<uint32_t>(story+kStoryWords+((c&0xfff)<<2)));
        break;
    case 0x2000:case 0x3000:case 0x4000:
        R(5)=Call::sx32((c&0xffff)-0x2000);
        storyBit(call,story,kStoryBits,ctx->r[5].sw[0]);
        break;
    case 0x5000:
        R(5)=c&0xfff;
        storyBit(call,story,kStoryTemporaryBits,ctx->r[5].sw[0]);
        break;
    default:R(2)=0;break;
    }
}

// bool Script::condition(ScriptObject *object, uint16_t code) (mod003 3ed380): the value a condition code names, as a
// truth value. With c = code + 0x2000:
//   0xffff (code 0xdfff)  the object's last result (+424), no block lookup;
//   0x0nnn                the object's local word n (+428);
//   0x1nnn                the story word n (+194);
//   0x2000..0x4fff        the story bit c - 0x2000 (from +4);
//   0x5nnn                the story's temporary bit n (+184, cleared by Story::clearTemporary);
//   above                 false.
VP2S_RESUMABLE(0x3ed380,"Script::condition",0x27bdffd0u,kConditionSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    if(call.resumedAt==0x3ed380){
        R(29)=Call::sx32(ctx->r[29].uw[0]-0x30);
        R(3)=R(5)&0xffff;
        call.store<uint64_t>(ctx->r[29].uw[0]+0x20,R(31));
        R(2)=0xffff;
        call.save128(ctx->r[29].uw[0]+0x10,17);
        call.save128(ctx->r[29].uw[0],16);
        R(16)=Call::sx32(ctx->r[3].uw[0]+0x2000);
        R(17)=R(4);
        if(R(16)==0xffff){R(2)=Call::sx32(call.load<uint32_t>(ctx->r[17].uw[0]+kObjectResult));goto done;}
    }
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kConditionCalls,call.resumedAt))return;
    readVariable(call,ctx->r[16].uw[0],ctx->r[17].uw[0],ctx->r[2].uw[0]);
done:
    R(31)=call.load<uint64_t>(ctx->r[29].uw[0]+0x20);
    call.load128(ctx->r[29].uw[0]+0x10,17);
    R(2)=R(2)!=0?1:0;
    call.load128(ctx->r[29].uw[0],16);
    R(29)=Call::sx32(ctx->r[29].uw[0]+0x30);
}

namespace {
constexpr uint32_t kValueCalls[3]={0x3ed6d0,0x3ed6d8,0x3ed6e4};
constexpr vp2s::decomp::Site kValueSites[]={{0x3ed6d0,0x10d0f0},{0x3ed6d8,0x1010a0},{0x3ed6e4,0x1012b0}};
constexpr uint32_t kSetCalls[3]={0x3ed538,0x3ed540,0x3ed54c};
constexpr vp2s::decomp::Site kSetSites[]={{0x3ed538,0x10d0f0},{0x3ed540,0x1010a0},{0x3ed54c,0x1012b0}};

// Story bit n from `base` set to `on`, as the game writes it (the byte and bit as storyBit finds them). Leaves a0 the
// byte less the bit (64-bit nor), a1 the byte, a2 its address less `base`, a3 the bit's shift, v1 the byte written.
void setStoryBit(const Call &call,uint32_t story,uint32_t base,int32_t n,bool on){
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    uint32_t bit=uint32_t(n)&7;
    if(n<0 && bit!=0)bit-=8;
    const int32_t byte=n<0?(n+7)>>3:n>>3;
    const uint32_t at=story+uint32_t(byte);
    const uint64_t old=call.load<uint8_t>(at+base);
    const uint64_t cleared=old&~uint64_t(Call::sx32(1u<<(bit&31)));
    const uint64_t written=cleared|Call::sx32(uint32_t(on?1:0)<<(bit&31));
    call.store<uint8_t>(at+base,uint8_t(written));
    R(3)=written;R(4)=cleared;R(5)=old;R(6)=Call::sx32(at);R(7)=Call::sx32(bit);
}
}

// int Script::value(ScriptObject *object, uint16_t code) (mod003 3ed6a0): the value of the variable `code` names
// (readVariable's kinds, the code taken as is; 0xffff the object's last result, no block lookup).
VP2S_RESUMABLE(0x3ed6a0,"Script::value",0x27bdffd0u,kValueSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    if(call.resumedAt==0x3ed6a0){
        R(29)=Call::sx32(ctx->r[29].uw[0]-0x30);
        R(2)=0xffff;
        call.store<uint64_t>(ctx->r[29].uw[0]+0x20,R(31));
        call.save128(ctx->r[29].uw[0]+0x10,17);
        call.save128(ctx->r[29].uw[0],16);
        R(16)=R(5);
        R(17)=R(4);
        if(R(16)==0xffff){R(2)=Call::sx32(call.load<uint32_t>(ctx->r[17].uw[0]+kObjectResult));goto done;}
    }
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kValueCalls,call.resumedAt))return;
    readVariable(call,ctx->r[16].uw[0],ctx->r[17].uw[0],ctx->r[2].uw[0]);
done:
    R(31)=call.load<uint64_t>(ctx->r[29].uw[0]+0x20);
    call.load128(ctx->r[29].uw[0]+0x10,17);
    call.load128(ctx->r[29].uw[0],16);
    R(29)=Call::sx32(ctx->r[29].uw[0]+0x30);
}

// void Script::setVariable(ScriptObject *object, uint16_t code, int value) (mod003 3ed500): the variable `code` names
// set to `value` (a bit to value != 0); 0xffff the object's last result.
VP2S_RESUMABLE(0x3ed500,"Script::setVariable",0x27bdffc0u,kSetSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    if(call.resumedAt==0x3ed500){
        R(29)=Call::sx32(ctx->r[29].uw[0]-0x40);
        R(3)=0xffff;
        call.store<uint64_t>(ctx->r[29].uw[0]+0x30,R(31));
        call.save128(ctx->r[29].uw[0]+0x20,18);
        call.save128(ctx->r[29].uw[0]+0x10,17);
        R(18)=R(4);
        call.save128(ctx->r[29].uw[0],16);
        R(17)=R(5);
        R(16)=R(6);
        if(R(17)==0xffff){call.store<uint32_t>(ctx->r[18].uw[0]+kObjectResult,ctx->r[16].uw[0]);goto done;}
    }
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kSetCalls,call.resumedAt))return;
    {
        const uint32_t c=ctx->r[17].uw[0],object=ctx->r[18].uw[0],story=ctx->r[2].uw[0],value=ctx->r[16].uw[0];
        const uint32_t kind=c&0xf000;
        R(4)=kind;
        R(3)=kind==0x5000 || kind==0x4000?0x4000:kind==0x3000 || kind==0x2000?0x2000:0x1000;
        switch(kind){
        case 0x0000:
            R(3)=Call::sx32(((c&0xfff)<<2)+object);
            call.store<uint32_t>(object+kObjectLocals+((c&0xfff)<<2),value);
            break;
        case 0x1000:
            R(3)=Call::sx32(((c&0xfff)<<2)+story);
            call.store<uint32_t>(story+kStoryWords+((c&0xfff)<<2),value);
            break;
        case 0x2000:case 0x3000:case 0x4000:
            setStoryBit(call,story,kStoryBits,int32_t((c&0xffff)-0x2000),ctx->r[16].ud[0]!=0);
            break;
        case 0x5000:
            setStoryBit(call,story,kStoryTemporaryBits,int32_t(c&0xfff),ctx->r[16].ud[0]!=0);
            break;
        default:break;
        }
    }
done:
    R(31)=call.load<uint64_t>(ctx->r[29].uw[0]+0x30);
    call.load128(ctx->r[29].uw[0]+0x20,18);
    call.load128(ctx->r[29].uw[0]+0x10,17);
    call.load128(ctx->r[29].uw[0],16);
    R(29)=Call::sx32(ctx->r[29].uw[0]+0x40);
}

namespace {
// mod003's sorted list of variant files (s16, ended by -1), from 486b40; the entry before it at 486b3e.
constexpr uint32_t kVariantFiles=0x486b40,kFieldFile=0x4;   // a field list record's file - 1 (+4, s16)
constexpr uint32_t kNearCalls[3]={0x440678,0x440680,0x44068c};
constexpr vp2s::decomp::Site kNearSites[]={{0x440578,0},{0x440678,0x10d0f0},{0x440680,0x1010a0},{0x44068c,0x1012b0}};
int64_t sx16(uint64_t v){return int64_t(int16_t(uint16_t(v)));}
}

// int Story::nearVariant(int field, bool before) (mod003 440520): the variant file listed nearest the field's own file
// f (its record's +4, plus 1) in the sorted list at 486b40: with `before`, the last one below the first entry above f
// (or the first entry); without, the closer of the two around it (the one below on a tie... as the original compares:
// below unless (above - f) <= (f - below)); past the list's end its last entry. Plus Story::fieldVariant's sum.
VP2S_RESUMABLE(0x440520,"Story::nearVariant",0x27bdffd0u,kNearSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto lh=[&call](uint32_t at){return uint64_t(int64_t(int16_t(call.load<uint16_t>(at))));};
    switch(call.resumedAt){
    case 0x440520:break;
    case 0x440578:goto search;
    case 0x440678:case 0x440680:case 0x44068c:goto lookUp;
    default:std::abort();
    }
    R(29)=Call::sx32(ctx->r[29].uw[0]-0x30);
    call.store<uint64_t>(ctx->r[29].uw[0]+0x20,R(31));
    call.save128(ctx->r[29].uw[0]+0x10,17);
    R(1)=0x480000;
    call.save128(ctx->r[29].uw[0],16);
    R(2)=0;
    R(16)=Call::sx32(ctx->r[4].uw[0]<<4);   // the field's record
    R(6)=lh(kVariantFiles);                 // a2: the first entry
    R(3)=uint64_t(sx16(lh(kFieldList+kFieldListHead+kFieldFile+ctx->r[16].uw[0])+1));   // v1: the file
    R(4)=Call::sx32(0xffffffffu);
    if(R(6)==R(4))goto found;
    R(7)=uint64_t(sx16(R(3)));
    R(8)=Call::sx32(kVariantFiles);
search:
    for(;;){
        R(3)=lh(ctx->r[8].uw[0]);
        R(1)=int64_t(R(7))<int64_t(R(3))?1:0;
        if(R(1)!=0)break;   // the first entry above the file
        R(8)=Call::sx32(ctx->r[8].uw[0]+2);
        R(3)=lh(ctx->r[8].uw[0]);
        R(2)=Call::sx32(ctx->r[2].uw[0]+1);
        if(R(3)==R(4))goto found;   // the list's end
        if(call.checkpoint(32,0x440578)){call.left=true;return;}
    }
    if(R(5)!=0){   // before: the entry below (the first when there is none)
        R(17)=R(6)<<48;
        if(R(2)==0){R(17)=uint64_t(int64_t(R(17))>>48);goto found;}
        R(3)=0x480000;R(4)=Call::sx32(ctx->r[2].uw[0]<<1);
        R(3)=Call::sx32(kVariantFiles-2+ctx->r[4].uw[0]);
        R(17)=lh(ctx->r[3].uw[0]);
        goto found;
    }
    R(3)=0x480000;
    if(R(2)==0){
        R(4)=Call::sx32(ctx->r[2].uw[0]<<1);
        R(3)=Call::sx32(kVariantFiles+ctx->r[4].uw[0]);
        R(17)=lh(ctx->r[3].uw[0]);
        goto found;
    }
    {   // the closer of the entries around the file
        const uint32_t index=ctx->r[2].uw[0]<<1;
        R(3)=Call::sx32(kVariantFiles-2+index);
        R(4)=Call::sx32(kVariantFiles+index);
        R(5)=lh(ctx->r[4].uw[0]);
        R(17)=lh(ctx->r[3].uw[0]);
        R(3)=uint64_t(sx16(Call::sx32(ctx->r[5].uw[0]-ctx->r[7].uw[0])));
        R(4)=uint64_t(sx16(Call::sx32(ctx->r[7].uw[0]-ctx->r[17].uw[0])));
        R(1)=int64_t(R(4))<int64_t(R(3))?1:0;
        if(R(1)==0)R(17)=R(5);
    }
found:
    R(3)=0x480000;
    R(4)=Call::sx32(ctx->r[2].uw[0]<<1);
    R(3)=Call::sx32(kVariantFiles+ctx->r[4].uw[0]);
    R(2)=Call::sx32(0xffffffffu);
    R(3)=lh(ctx->r[3].uw[0]);
    if(R(3)==R(2)){   // at the list's end: its last entry
        R(2)=Call::sx32(kVariantFiles-2+ctx->r[4].uw[0]);
        R(17)=lh(ctx->r[2].uw[0]);
    }
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kNearCalls,call.resumedAt==0x440578?0x440520:call.resumedAt))return;
    {
        const uint32_t first=call.load<uint8_t>(kFieldList+kFieldListHead+ctx->r[16].uw[0]+0xb);
        const uint32_t variant=call.load<uint32_t>(ctx->r[2].uw[0]+kStoryVariant);
        R(3)=uint64_t(sx16(R(17)));
        R(4)=first;
        R(31)=call.load<uint64_t>(ctx->r[29].uw[0]+0x20);
        call.load128(ctx->r[29].uw[0]+0x10,17);
        call.load128(ctx->r[29].uw[0],16);
        R(2)=Call::sx32(ctx->r[3].uw[0]+first+(variant<<1));
        R(29)=Call::sx32(ctx->r[29].uw[0]+0x30);
    }
}

namespace {
// A field object's state fields (the class of mod003 3f1a60's callers).
constexpr uint32_t kObjState=0x174,kObjPrevious=0x17c,kObjArgA=0x180,kObjArgB=0x184,kObjChild=0x188;
constexpr uint32_t kObjTimer=0x19c,kObjFlags=0x1a9;
constexpr uint32_t kStoryStatesOn=0x2820;   // s16: zero holds every object's state flags
constexpr uint32_t kProjectionPointer=0x35ddb0,kProjectionReset=0x10e5d0;
constexpr uint32_t kStateCalls[3]={0x3f1b50,0x3f1b58,0x3f1b64};
constexpr vp2s::decomp::Site kStateSites[]={
    {0x3f1aa8,0x10e5d0},{0x3f1b24,0x10e5d0},{0x3f1b3c,0},
    {0x3f1b50,0x10d0f0},{0x3f1b58,0x1010a0},{0x3f1b64,0x1012b0},
};
}

// bool FieldObject::setState(this, int state, int a, int b) (mod003 3f1a60). The same state again: false, and a
// negative one resets the projection's fade (10e5d0(projection, 0, -1)). Otherwise, unless the state is -2, a child
// object goes (its virtual +24) after its flag bit 3 (cleared, bit 1 set) reset the fade too; the previous state is
// kept (+17C), the new one set; when the story's +2820 is set, the arguments (+180, +184), flags bits 0..2 = 1, 0, 0 and
// the timer 15.0 (+19C). True.
VP2S_RESUMABLE(0x3f1a60,"FieldObject::setState",0x27bdffb0u,kStateSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    switch(call.resumedAt){
    case 0x3f1a60:break;
    case 0x3f1aa8:goto same;
    case 0x3f1b24:goto dropChild;
    case 0x3f1b3c:goto dropped;
    case 0x3f1b50:case 0x3f1b58:case 0x3f1b64:goto lookUp;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x50);
    call.store<uint64_t>(W(29)+0x40,R(31));
    call.save128(W(29)+0x30,19);
    call.save128(W(29)+0x20,18);
    R(19)=R(4);
    call.save128(W(29)+0x10,17);
    R(18)=R(5);
    call.save128(W(29),16);
    R(17)=R(6);
    R(2)=lw(W(4)+kObjState);
    R(16)=R(7);
    if(R(2)==R(18)){
        R(1)=0x360000;
        if(int64_t(R(18))<0){
            R(5)=0;
            R(4)=lw(kProjectionPointer);
            R(6)=Call::sx32(0xffffffffu);
            if(call.guest(kProjectionReset,0x3f1aa8))return;
        }
    same:
        R(2)=0;
        goto done;
    }
    R(2)=Call::sx32(0xfffffffeu);
    if(R(18)==R(2))goto change;
    R(2)=lw(W(19)+kObjChild);
    if(R(2)==0)goto change;
    R(4)=call.load<uint8_t>(W(19)+kObjFlags);
    R(2)=(R(4)<<60)>>63;   // flag bit 3
    R(3)=0;
    if(R(2)!=0){
        R(2)=R(4)&Call::sx32(0xfffffff7u);
        R(1)=0x360000;
        call.store<uint8_t>(W(19)+kObjFlags,uint8_t(W(2)));
        R(3)=2;
        R(4)=call.load<uint8_t>(W(19)+kObjFlags);
        R(5)=0;
        R(2)=(R(4)&Call::sx32(0xfffffffdu))|R(3);
        call.store<uint8_t>(W(19)+kObjFlags,uint8_t(W(2)));
        R(4)=lw(kProjectionPointer);
        R(6)=Call::sx32(0xffffffffu);
        if(call.guest(kProjectionReset,0x3f1b24))return;
    }
dropChild:
    R(4)=lw(W(19)+kObjChild);
    R(25)=lw(W(4));
    R(25)=lw(W(25)+0x24);
    if(call.guest(W(25),0x3f1b3c))return;   // the child's virtual +24
dropped:
    call.store<uint32_t>(W(19)+kObjChild,0);
change:
    R(2)=lw(W(19)+kObjState);
    call.store<uint32_t>(W(19)+kObjPrevious,W(2));
    call.store<uint32_t>(W(19)+kObjState,W(18));
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kStateCalls,call.resumedAt))return;
    R(2)=uint64_t(int64_t(int16_t(call.load<uint16_t>(W(2)+kStoryStatesOn))));
    if(R(2)==0){R(2)=1;goto done;}
    call.store<uint32_t>(W(19)+kObjArgA,W(17));
    call.store<uint32_t>(W(19)+kObjArgB,W(16));
    {
        const uint64_t old=call.load<uint8_t>(W(19)+kObjFlags);
        const uint64_t first=(old&Call::sx32(0xfffffffeu))|1;   // bit 0 set
        call.store<uint8_t>(W(19)+kObjFlags,uint8_t(first));
        const uint64_t second=call.load<uint8_t>(W(19)+kObjFlags)&Call::sx32(0xfffffffdu);   // bit 1 cleared
        call.store<uint8_t>(W(19)+kObjFlags,uint8_t(second));
        const uint64_t third=call.load<uint8_t>(W(19)+kObjFlags)&Call::sx32(0xfffffffbu);    // bit 2 cleared
        call.store<uint8_t>(W(19)+kObjFlags,uint8_t(third));
        R(10)=old;R(8)=first;R(6)=second;R(4)=third;   // left behind
        R(9)=1;R(7)=0;R(5)=0;R(3)=0x41700000;
        call.store<uint32_t>(W(19)+kObjTimer,0x41700000u);   // 15.0f
        R(2)=1;
    }
done:
    R(31)=call.load<uint64_t>(W(29)+0x40);
    call.load128(W(29)+0x30,19);
    call.load128(W(29)+0x20,18);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x50);
}

namespace {
// The story block's 8 slots (+714, 8 bytes: +0 the owner, +4 s16 an id 1..100, +6 bit 0: owned) and the tables a
// slot's id reaches: [35ec18]+F9C (6 bytes an id, +3 an index) and [35ec10] (12 bytes an index, +0 / +1 two kinds).
constexpr uint32_t kStorySlots=0x714,kSlotCount=8,kSlotSize=8,kSlotBlocked=0x2f;
constexpr uint32_t kIdTablePointer=0x35ec18,kIdTable=0xf9c,kKindTablePointer=0x35ec10;
constexpr uint32_t kSlotCalls[3]={0x454bdc,0x454be4,0x454bf0};
constexpr vp2s::decomp::Site kSlotSites[]={
    {0x454bdc,0x10d0f0},{0x454be4,0x1010a0},{0x454bf0,0x1012b0},{0x454c10,0},{0x454d00,0},
};
}

// bool Story::slotHasKind(this, int kind, int owner) (mod003 454bc0): over the story's active slots (an id, and the
// owner's when owned): false at once if any slot's kinds hold 0x2f (blocked); then true if any slot's kinds hold
// `kind`. A slot's kinds: its id's index (byte +3 of [35ec18]+F9C, 6 bytes an id), then bytes +0 / +1 of
// [35ec10] (12 bytes an index); an id or index past 100 reads 0, an id <= 0 the index at address 3, as the original.
VP2S_RESUMABLE(0x454bc0,"Story::slotHasKind",0x27bdffd0u,kSlotSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lh=[&call](uint32_t at){return uint64_t(int64_t(int16_t(call.load<uint16_t>(at))));};
    auto sext16=[](uint64_t v){return uint64_t(int64_t(int16_t(uint16_t(v))));};
    auto lt=[](uint64_t a,int64_t b)->uint64_t{return int64_t(a)<b?1:0;};
    // The slot `s` (register) still counts (an id, the owner's when owned): its id left in `id`.
    auto active=[&](int s,int id,int scratch)->bool{
        R(id)=lh(W(s)+4);
        if(R(id)==0)return false;
        R(scratch)=call.load<uint8_t>(W(s)+6)&1;
        if(R(scratch)!=0){
            R(scratch)=Call::sx32(call.load<uint32_t>(W(s)));
            if(R(scratch)!=R(16))return false;
        }
        return true;
    };
    // The id's record in [35ec18]+F9C (0 when the id is <= 0 or past 100).
    auto idRecord=[&](int id,int out){
        R(out)=0;
        if(int64_t(R(id))<=0)return;
        R(1)=lt(R(id),101);
        if(R(1)==0){R(out)=0;return;}
        R(id)=Call::sx32(W(id)-1);
        R(out)=Call::sx32(W(id)<<1);
        R(out)=Call::sx32(W(out)+W(id));
        R(out)=Call::sx32(W(out)<<1);
        R(out)=Call::sx32(W(4)+W(out));
        R(out)=Call::sx32(W(out)+kIdTable);
    };
    switch(call.resumedAt){
    case 0x454bc0:break;
    case 0x454bdc:case 0x454be4:case 0x454bf0:goto lookUp;
    case 0x454c10:goto blocked;
    case 0x454d00:goto matching;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x30);
    call.store<uint64_t>(W(29)+0x20,R(31));
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    R(17)=R(5);
    R(16)=R(6);
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kSlotCalls,call.resumedAt))return;
    R(1)=0x360000;
    R(6)=Call::sx32(W(2)+kStorySlots);
    R(4)=Call::sx32(call.load<uint32_t>(kIdTablePointer));
    R(5)=0;
    R(3)=Call::sx32(call.load<uint32_t>(kKindTablePointer));
    R(9)=kSlotBlocked;
blocked:   // the first pass: a6 the slot, a1 its number; t0 the id, t2 the index, a3 a kind
    for(;;){
        if(active(6,8,7)){
            idRecord(8,7);
            R(10)=call.load<uint8_t>(W(7)+3);
            R(7)=Call::sx32(W(10)+1);
            R(8)=sext16(R(7));
            R(1)=lt(R(8),101);
            if(R(1)!=0)R(7)=call.load<uint8_t>(W(3)+Call::sx32(W(10)*12));
            else R(7)=0;
            const bool first=R(7)==R(9);
            R(1)=lt(R(8),101);
            if(first){R(2)=0;goto done;}
            R(8)=R(10)&0xff;
            if(R(1)!=0)R(7)=call.load<uint8_t>(W(3)+uint32_t(Call::sx32(W(8)*12))+1);
            else R(7)=0;
            if(R(7)==R(9)){R(2)=0;goto done;}
        }
        R(5)=Call::sx32(W(5)+1);
        R(7)=lt(R(5),int64_t(kSlotCount));
        R(6)=Call::sx32(W(6)+kSlotSize);
        if(R(7)==0)break;
        if(call.checkpoint(32,0x454c10)){call.left=true;return;}
    }
    R(2)=Call::sx32(W(2)+kStorySlots);
    R(5)=0;
matching:   // the second pass: v0 the slot; a3 the id, t0 the index, a2 a kind
    for(;;){
        if(active(2,7,6)){
            idRecord(7,6);
            R(8)=call.load<uint8_t>(W(6)+3);
            R(6)=Call::sx32(W(8)+1);
            R(7)=sext16(R(6));
            R(1)=lt(R(7),101);
            if(R(1)!=0)R(6)=call.load<uint8_t>(W(3)+Call::sx32(W(8)*12));
            else R(6)=0;
            if(R(17)==R(6)){R(2)=1;goto done;}
            R(1)=lt(R(7),101);
            R(6)=0;
            if(R(1)!=0){
                R(7)=R(8)&0xff;
                R(6)=call.load<uint8_t>(W(3)+uint32_t(Call::sx32(W(7)*12))+1);
            }
            if(R(17)==R(6)){R(2)=1;goto done;}
        }
        R(5)=Call::sx32(W(5)+1);
        R(6)=lt(R(5),int64_t(kSlotCount));
        R(2)=Call::sx32(W(2)+kSlotSize);
        if(R(6)==0)break;
        if(call.checkpoint(32,0x454d00)){call.left=true;return;}
    }
    R(2)=0;
done:
    R(31)=call.load<uint64_t>(W(29)+0x20);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x30);
}

namespace {
// A field sound source (+18 its sound: a sound id in the low half, a choice in the top byte; +28 the playing voice;
// +2C its volume; +30 / +34 its pan / place; +5C the voice object it follows). The sound player is [35ddb0]; the
// story block keeps the sound volume setting at +2822 (percent).
constexpr uint32_t kSoundPlayer=0x35ddb0,kSoundVolume=0x2822,kPartyFlags=0x48e048,kPadState=0x48e04c;
constexpr uint32_t kSoundCalls[3]={0x3ef348,0x3ef350,0x3ef35c};
constexpr vp2s::decomp::Site kSoundSites[]={
    {0x3ef348,0x10d0f0},{0x3ef350,0x1010a0},{0x3ef35c,0x1012b0},{0x3ef3ac,0},{0x3ef3d4,0x3ef9f0,true},
    {0x3ef428,0},{0x3ef494,0x111430},{0x3ef4c4,0x110da0},{0x3ef4e0,0},{0x3ef54c,0x111430},{0x3ef57c,0x111430},
};
}

// int SoundSource::start(this) (mod003 3ef2f0): 0 at once while the pad state's mode (bits 3..4 of [48e04c]+2) is
// 2 for a source flagged 0x800000. The volume is +2C scaled by the sound setting (/100); the followed voice object
// (+5C) is stopped (virtual +64) unless it is held (+61). A plain sound (top byte 0) plays its id (111430, kind 0);
// a chosen one asks 3ef9f0 which (-2: none): choice 1 / 3 play the picked id as kind 2 / 4, choice 2 a stream
// (110da0), but choices 1 and 3 give -1 while any of the 4 party cards' +148 is set. The voice goes to +28; 0.
VP2S_RESUMABLE(0x3ef2f0,"SoundSource::start",0x27bdffc0u,kSoundSites)
{
    R5900Context *const ctx=call.ctx;
    auto R=[ctx](int r)->uint64_t&{return ctx->r[r].ud[0];};
    auto W=[ctx](int r){return ctx->r[r].uw[0];};
    auto lw=[&call](uint32_t at){return Call::sx32(call.load<uint32_t>(at));};
    // The party's four cards (12 bytes apart from [48e048]+48): 1 when one has +148 set (v0), from card v1 on.
    auto partyBusy=[&](uint32_t loop)->int{   // 1 busy, 0 free, -1 left
        for(;;){
            R(2)=uint64_t(int64_t(int8_t(call.load<uint8_t>(W(4)+0x148))));
            R(2)=(R(2)!=0?1:0)^1;
            const bool free=R(2)!=0;
            R(2)=1;
            if(!free)return 1;
            R(3)=Call::sx32(W(3)+1);
            R(2)=int64_t(R(3))<4?1:0;
            R(4)=Call::sx32(W(4)+12);
            if(R(2)==0){R(2)=0;return 0;}
            if(call.checkpoint(32,loop)){call.left=true;return -1;}
        }
    };
    // 111430(player, id, voice object, kind, place, volume, pan): kind 2 / 4 for choices 1 / 3.
    auto playPicked=[&](uint32_t kind,uint32_t site)->bool{
        R(1)=0x360000;
        R(4)=lw(kSoundPlayer);
        R(9)=R(16);
        R(5)=lw(W(29)+0x38);
        R(6)=lw(W(17)+0x5c);
        R(8)=lw(W(17)+0x34);
        R(10)=lw(W(17)+0x30);
        R(7)=kind;
        return call.guest(0x111430,site);
    };
    switch(call.resumedAt){
    case 0x3ef2f0:break;
    case 0x3ef348:case 0x3ef350:case 0x3ef35c:goto lookUp;
    case 0x3ef3ac:goto stopped;
    case 0x3ef3d4:goto picked;
    case 0x3ef428:goto choiceOne;
    case 0x3ef494:case 0x3ef4c4:case 0x3ef54c:case 0x3ef57c:goto played;
    case 0x3ef4e0:goto choiceThree;
    default:std::abort();
    }
    R(29)=Call::sx32(W(29)-0x40);
    R(1)=0x490000;
    call.store<uint64_t>(W(29)+0x20,R(31));
    R(2)=0x800000;
    call.save128(W(29)+0x10,17);
    call.save128(W(29),16);
    R(17)=R(4);
    R(3)=lw(W(4)+0x18);
    R(2)=R(3)&R(2);
    R(4)=lw(kPadState);
    if(R(2)!=0){
        R(3)=call.load<uint8_t>(W(4)+2);
        R(3)=((R(3)<<59)>>62)&0xff;
        R(2)=0;
        if(R(3)==2)goto done;
    }
    R(16)=lw(W(17)+0x2c);
lookUp:
    if(vp2s::decomp::lookUpBlock(call,kStoryBlock,kSoundCalls,call.resumedAt))return;
    R(3)=uint64_t(int64_t(int16_t(call.load<uint16_t>(W(2)+kSoundVolume))));
    R(4)=lw(W(17)+0x5c);
    R(3)=bozo::mult(ctx->hi,ctx->lo,W(16),W(3));
    R(2)=0x51eb851f;
    bozo::mult(ctx->hi,ctx->lo,W(2),W(3));   // /100
    R(2)=ctx->hi;
    R(3)=Call::sx32(W(3)>>31);
    R(2)=Call::sx32(uint32_t(int32_t(W(2))>>5));
    R(16)=Call::sx32(W(2)+W(3));
    if(R(4)!=0){
        R(2)=call.load<uint8_t>(W(4)+0x61);
        if(R(2)==0){
            R(25)=lw(W(4));
            R(25)=lw(W(25)+0x64);
            if(call.guest(W(25),0x3ef3ac))return;   // the followed voice's stop
        }
    }
stopped:
    R(3)=lw(W(17)+0x18);
    R(2)=R(3)&0xffffffffff000000ull;
    R(4)=R(17);
    if(R(2)==0){   // a plain sound
        R(1)=0x360000;
        R(4)=lw(kSoundPlayer);
        R(5)=R(3)&0xffff;
        R(6)=lw(W(17)+0x5c);
        R(9)=R(16);
        R(8)=lw(W(17)+0x34);
        R(10)=lw(W(17)+0x30);
        R(7)=0;
        if(call.guest(0x111430,0x3ef57c))return;
        goto played;
    }
    R(5)=Call::sx32(W(29)+0x3c);
    R(6)=Call::sx32(W(29)+0x38);
    R(7)=Call::sx32(W(29)+0x34);
    if(call.direct(0x3ef9f0,0x3ef3d4))return;   // the choice
picked:
    if(R(2)==0){R(2)=Call::sx32(0xfffffffeu);goto done;}
    R(3)=lw(W(29)+0x3c);
    R(2)=3;
    if(R(3)==3){R(2)=2;goto three;}
    R(2)=2;
    if(R(3)==2){   // a stream: 110da0(player, id, voice object, place, volume, pan, 0)
        R(1)=0x360000;
        R(4)=lw(kSoundPlayer);
        R(8)=R(16);
        R(5)=lw(W(29)+0x34);
        R(6)=lw(W(17)+0x5c);
        R(7)=lw(W(17)+0x34);
        R(9)=lw(W(17)+0x30);
        R(10)=0;
        if(call.guest(0x110da0,0x3ef4c4))return;
        goto played;
    }
    R(2)=1;
    if(R(3)!=1)goto finished;
    R(1)=0x490000;
    R(2)=lw(kPartyFlags);
    R(3)=0;
    R(4)=lw(W(2)+0x48);
choiceOne:
    switch(partyBusy(0x3ef428)){
    case -1:return;
    case 1:R(2)=Call::sx32(0xffffffffu);goto done;
    default:break;
    }
    if(playPicked(2,0x3ef494))return;
    goto played;
three:
    R(1)=0x490000;
    R(2)=lw(kPartyFlags);
    R(3)=0;
    R(4)=lw(W(2)+0x48);
choiceThree:
    switch(partyBusy(0x3ef4e0)){
    case -1:return;
    case 1:R(2)=Call::sx32(0xffffffffu);goto done;
    default:break;
    }
    if(playPicked(4,0x3ef54c))return;
played:
    call.store<uint32_t>(W(17)+0x28,W(2));
finished:
    R(2)=0;
done:
    R(31)=call.load<uint64_t>(W(29)+0x20);
    call.load128(W(29)+0x10,17);
    call.load128(W(29),16);
    R(29)=Call::sx32(W(29)+0x40);
}
