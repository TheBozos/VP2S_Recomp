#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_env.h"
#include "native_media_buffer.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/port.h"
#include <cstring>
#include <stdexcept>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
namespace vp2s {
namespace {
uint32_t word(Runtime *rt,uint32_t at){
    if(!rt || at<0x100000 || at>0x2000000-4)throw std::runtime_error("native media buffer metadata outside EE RAM");
    uint32_t v;std::memcpy(&v,guestBytes(rt,at,4),4);return v;
}
void validate(Runtime *rt,uint32_t object,uint32_t type=0x159af0){
    if((object&15) || object<0x100000 || object>0x2000000-0xce4f0 || word(rt,object+0xce4ec)!=type ||
       word(rt,object+0xc9990)!=0x190 || word(rt,object+0xc99a0)!=0xc8000 || word(rt,object+0xce4e0)!=0x320 ||
       int32_t(word(rt,object+0xc99c8))<=0 || word(rt,object+0xc99cc)!=0x158ff8)
        throw std::runtime_error("unported native media buffer constructor/shape");
}
}
void NativeMediaBuffers::begin(Runtime *rt,uint32_t stack,uint32_t object){
    validate(rt,object);
    if(pending.contains(stack) || prepared.contains(object))throw std::runtime_error("native media buffer initialization repeats");
    for(const auto &[at,entry]:pending)if(entry->object==object)throw std::runtime_error("native media buffer has an active initializer");
    auto decoder=factory();if(!decoder)throw std::runtime_error("native media buffer has no native video decoder");
    auto entry=std::make_shared<NativeMediaBuffer>();entry->object=object;entry->capacity=0xc8000;
    entry->semaphore=word(rt,object+0xc99c8);entry->decoder=std::move(decoder);pending.emplace(stack,std::move(entry));
}
void NativeMediaBuffers::finish(Runtime *rt,uint32_t stack){
    const auto entry=pending.at(stack);const auto existing=prepared.find(entry->object);
    validate(rt,entry->object,existing==prepared.end()?0x159af0:0x159ac0);
    if(existing!=prepared.end() && (existing->second!=entry || !entry->inputResetPending))throw std::runtime_error("native media input reset lost its decoder transition");
    if(word(rt,entry->object+0xc99c8)!=entry->semaphore || word(rt,entry->object+0xc9994) || word(rt,entry->object+0xc9998) ||
       word(rt,entry->object+0xc999c) || word(rt,entry->object+0xc99d0)!=1 || word(rt,entry->object+0xce4e4) || word(rt,entry->object+0xce4e8))
        throw std::runtime_error("native media buffer did not complete its CPU reset");
    prepared.emplace(entry->object,entry);entry->inputResetPending=false;pending.erase(stack);
}
void NativeMediaBuffers::beginInputReset(Runtime *rt,uint32_t stack,uint32_t object){
    validate(rt,object,0x159ac0);auto entry=prepared.at(object);
    if(!entry->created || !entry->decoder || !entry->inputResetPending || pending.contains(stack))throw std::runtime_error("native movie input reset has no completed decoder reset");
    for(const auto &[at,active]:pending)if(active==entry)throw std::runtime_error("native movie input reset repeats");
    pending.emplace(stack,std::move(entry));
}
void NativeMediaBuffers::release(uint32_t object){
    for(const auto &[at,entry]:pending)if(entry->object==object)throw std::runtime_error("native media buffer released during initialization");
    for(const auto &[at,entry]:creations)if(entry.owner->object==object)throw std::runtime_error("native media buffer released during stream creation");
    for(const auto &[at,entry]:resets)if(entry.owner->object==object)throw std::runtime_error("native media buffer released during decoder reset");
    for(const auto &[at,entry]:demuxes)if(entry.owner->object==object)throw std::runtime_error("native media buffer released during PSS parsing");
    if(prepared.contains(object))endPresentation(object);
    prepared.erase(object);
}
void NativeMediaBuffers::preparePacing(Runtime *rt,uint32_t object,uint64_t fieldCycles){
    const auto entry=prepared.at(object);
    if(!fieldCycles || entry->pacingFieldCycles || word(rt,object+0xce4ec)!=0x159ac0 || word(rt,object+0x15e600) ||
       word(rt,object+0x15e604) || word(rt,object+0x15e608)!=0x90000)
        throw std::runtime_error("unported native movie pacing initialization");
    // A native field-duration contract for the later presentation scheduler.
    // No timer register, count or status is stored or returned to game code.
    entry->pacingFieldCycles=fieldCycles;
}
void NativeMediaBuffers::initialize(Runtime *rt,uint32_t parent){
    if(parent<0x100000 || parent>0x2000000-0x15e780 || word(rt,parent+0x15e77c)!=0x159bf8)
        throw std::runtime_error("native MPEG initialization has no typed movie constructor");
    auto entry=prepared.at(parent+0xc0);
    if(!entry->decoder || !entry->pacingFieldCycles || entry->initialized)throw std::runtime_error("native MPEG initialization escaped its prepared decoder lifetime");
    entry->initialized=true;
}
void NativeMediaBuffers::beginCreation(Runtime *rt,uint32_t stack,uint32_t object,uint32_t mp,uint32_t work,uint32_t bytes){
    auto entry=prepared.at(object);
    if(!entry->initialized || entry->created || creations.contains(stack) || mp!=object+0xce500 || work<0x100000 ||
       work>0x2000000 || bytes>0x2000000-work || mp>0x2000000-0x44 || word(rt,object+0xce4ec)!=0x159ac0)
        throw std::runtime_error("native MPEG creation escaped its decoder/work allocation");
    for(const auto &[at,creation]:creations)if(creation.owner==entry)throw std::runtime_error("native MPEG decoder has an active stream constructor");
    creations.emplace(stack,Creation{std::move(entry),mp,work,bytes});
}
void NativeMediaBuffers::creationEntry(uint32_t stack,uint32_t mp,uint32_t work,uint32_t bytes)const{
    const auto &entry=creations.at(stack);
    if(entry.mp!=mp || entry.work!=work || entry.bytes!=bytes)throw std::runtime_error("native MPEG constructor input changed before original entry");
}
void NativeMediaBuffers::finishCreation(Runtime *rt,uint32_t stack,uint32_t result){
    const auto entry=creations.at(stack);
    if(result>1)throw std::runtime_error("native MPEG constructor returned an unknown result");
    if(result){
        const auto aligned=(entry.work+3)&~3u;
        if(aligned<entry.work || aligned-entry.work>entry.bytes || word(rt,entry.mp+0x40)!=aligned ||
           word(rt,entry.mp) || word(rt,entry.mp+4) || word(rt,entry.mp+8) || (aligned&63))
            throw std::runtime_error("native MPEG constructor did not publish its original CPU records");
        entry.owner->mp=entry.mp;entry.owner->work=aligned;entry.owner->workBytes=entry.bytes-(aligned-entry.work);entry.owner->created=true;
    }
    creations.erase(stack);
}
std::shared_ptr<NativeMediaBuffer> NativeMediaBuffers::stream(Runtime *rt,uint32_t mp)const{
    if(mp<0xce500)throw std::runtime_error("native MPEG stream pointer outside owner range");
    auto entry=prepared.at(mp-0xce500);
    if(!entry->initialized || !entry->created || entry->inputResetPending || entry->mp!=mp || word(rt,mp+0x40)!=entry->work)
        throw std::runtime_error("native MPEG stream has no live original work record");
    for(const auto &[at,reset]:resets)if(reset.owner==entry)throw std::runtime_error("native MPEG stream is resetting");
    for(const auto &[at,demux]:demuxes)if(demux.owner==entry)throw std::runtime_error("native MPEG stream has an active PSS parser");
    return entry;
}
void NativeMediaBuffers::validateCallback(Runtime *rt,uint32_t mp,uint32_t type,uint32_t data)const{
    const auto entry=stream(rt,mp);
    if(type>=entry->callbacks.size() || data!=entry->object)throw std::runtime_error("unported native MPEG callback owner/type");
}
void NativeMediaBuffers::captureCallback(Runtime *rt,uint32_t mp,uint32_t type){
    auto entry=stream(rt,mp);
    if(type>=entry->callbacks.size())throw std::runtime_error("native MPEG callback type outside range");
    const auto at=entry->work+type*12+0xc;
    entry->callbacks[type]={word(rt,at),word(rt,at+4),word(rt,at+8),true};
}
void NativeMediaBuffers::validateStreamRegistration(Runtime *rt,uint32_t mp)const{
    const auto entry=stream(rt,mp);const auto pool=word(rt,entry->work+0x60),count=word(rt,entry->work+0x64);
    if(count>=64 || pool<entry->work || uint64_t(pool)+0x800>uint64_t(entry->work)+entry->workBytes)
        throw std::runtime_error("native MPEG stream-handler pool escaped its original allocation");
}
void NativeMediaBuffers::captureStreams(Runtime *rt,uint32_t mp){
    auto entry=stream(rt,mp);const auto pool=word(rt,entry->work+0x60),count=word(rt,entry->work+0x64);
    if(count>64 || pool<entry->work || uint64_t(pool)+uint64_t(count)*32>uint64_t(entry->work)+entry->workBytes)
        throw std::runtime_error("native MPEG stream-handler results exceed original allocation");
    std::vector<NativeMediaBuffer::StreamCallback> result;
    for(uint32_t i=0;i<count;++i){const auto at=pool+i*32;
        const auto wide=[&](uint32_t address){return uint64_t(word(rt,address))|(uint64_t(word(rt,address+4))<<32);};
        result.push_back({wide(at),wide(at+8),{word(rt,at+0x10),word(rt,at+0x14),word(rt,at+0x18),true}});
    }
    entry->streams=std::move(result);
}
void NativeMediaBuffers::beginReset(Runtime *rt,uint32_t stack,uint32_t mp){
    auto entry=stream(rt,mp);
    if(resets.contains(stack))throw std::runtime_error("native MPEG reset stack repeats");
    for(const auto &[at,demux]:demuxes)if(demux.owner==entry)throw std::runtime_error("native MPEG reset during PSS parsing");
    auto decoder=factory();if(!decoder)throw std::runtime_error("native MPEG reset has no new decoder");
    resets.emplace(stack,Reset{std::move(entry),std::move(decoder)});
}
void NativeMediaBuffers::resetEntry(uint32_t stack,uint32_t mp)const{
    if(resets.at(stack).owner->mp!=mp)throw std::runtime_error("native MPEG reset entry changed its stream");
}
void NativeMediaBuffers::resetHelper(uint32_t stack,uint32_t work)const{
    if(resets.at(stack).owner->work!=work)throw std::runtime_error("native MPEG reset helper changed its work record");
}
void NativeMediaBuffers::finishReset(Runtime *rt,uint32_t stack){
    const auto &reset=resets.at(stack);const auto entry=reset.owner;
    for(uint32_t offset:{0u,4u,8u,0xc0u,0x128u,0x858u,0x878u,0x1c0u})
        if(word(rt,entry->work+offset))throw std::runtime_error("native MPEG reset left an original CPU state record active");
    if(word(rt,entry->mp+8) || word(rt,entry->work+0x98)!=0xffffffff || word(rt,entry->work+0x828)!=1)
        throw std::runtime_error("native MPEG reset did not finish its original software initialization");
    endPresentation(entry->object);
    entry->decoder=std::move(resets.at(stack).decoder);entry->video={};entry->presentationStarted=false;entry->presentationClosed=false;
    entry->presentationBase=entry->displayedPictures=0;entry->inputResetPending=true;resets.erase(stack);
}
void NativeMediaBuffers::beginDemux(Runtime *rt,uint32_t stack,uint32_t mp,uint32_t input,uint32_t bytes,uint32_t ring,uint32_t capacity){
    auto entry=stream(rt,mp);const auto expected=(entry->object+0xce5c0+63)&~63u;
    if(ring!=expected || capacity!=0x90000 || input<ring || input>=ring+capacity || bytes>capacity || bytes<8 ||
       uint64_t(ring)+capacity>0x2000000 || demuxes.contains(stack))throw std::runtime_error("native PSS parser has no bounded original movie ring");
    for(const auto &[at,demux]:demuxes)if(demux.owner==entry)throw std::runtime_error("native PSS parser reentry");
    const auto pool=word(rt,entry->work+0x60),count=word(rt,entry->work+0x64);
    if(count!=entry->streams.size() || count>64 || pool<entry->work || uint64_t(pool)+uint64_t(count)*32>uint64_t(entry->work)+entry->workBytes)
        throw std::runtime_error("native PSS parser lost its registered stream table");
    for(uint32_t i=0;i<count;++i){const auto at=pool+i*32;const auto &s=entry->streams[i];
        const auto wide=[&](uint32_t a){return uint64_t(word(rt,a))|(uint64_t(word(rt,a+4))<<32);};
        if(wide(at)!=s.pattern || wide(at+8)!=s.mask || word(rt,at+0x10)!=s.callback.function || word(rt,at+0x14)!=s.callback.data || word(rt,at+0x18)!=s.callback.gp)
            throw std::runtime_error("native PSS stream registration changed outside its owner");
    }
    demuxes.emplace(stack,Demux{std::move(entry),ring,capacity,input,bytes});
}
void NativeMediaBuffers::demuxEntry(uint32_t stack,uint32_t mp,uint32_t input,uint32_t bytes,uint32_t ring,uint32_t capacity)const{
    const auto &d=demuxes.at(stack);
    if(mp!=d.owner->mp || input!=d.input || bytes!=d.bytes || ring!=d.ring || capacity!=d.capacity)
        throw std::runtime_error("native PSS parser entry changed its admitted ring");
}
void NativeMediaBuffers::finishDemux(uint32_t stack,uint32_t consumed){
    if(consumed>demuxes.at(stack).bytes)throw std::runtime_error("native PSS parser consumed beyond its input");
    demuxes.erase(stack);
}
void NativeMediaBuffers::finishPss(Runtime *rt,uint32_t stack,uint32_t consumed){
    const auto &d=demuxes.at(stack);
    if(consumed>d.bytes)throw std::runtime_error("native PSS parser consumed beyond its input");
    if(d.bytes-consumed>=4){
        uint32_t code=0;
        for(unsigned i=0;i<4;++i){const auto at=d.ring+(uint64_t(d.input-d.ring)+consumed+i)%d.capacity;
            code=(code<<8)|*guestBytes(rt,uint32_t(at),1);
        }
        if(code==0x1b9){
            d.owner->video.finishInput(*d.owner->decoder);
            if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native movie reached PSS program end\n");
        }
    }
    finishDemux(stack,consumed);
}
bool NativeMediaBuffers::videoPayload(Runtime *rt,R5900Context *c){
    const auto stack=c->r[29].uw[0];const auto &d=demuxes.at(stack);const auto desc=c->r[5].uw[0];
    if(c->pc!=0x2b90a0 || c->r[31].uw[0]!=0x1f4810 || c->r[4].uw[0]!=d.owner->mp ||
       c->r[6].uw[0]!=d.owner->object || desc!=stack+0x80 || word(rt,desc)!=6)
        throw std::runtime_error("native movie payload escaped the original PSS callback");
    bool registered=false;
    for(const auto &s:d.owner->streams)if(s.callback.function==0x2b90a0 && s.callback.data==d.owner->object && s.callback.gp==c->r[28].uw[0])registered=true;
    if(!registered)throw std::runtime_error("native movie payload lost its registered GP/data");
    const auto payload=word(rt,desc+8),bytes=word(rt,desc+12);
    if(payload<d.ring || payload>=d.ring+d.capacity || !bytes || bytes>d.bytes || bytes>d.capacity)
        throw std::runtime_error("native movie payload exceeds original PSS ring");
    std::vector<uint8_t> packet(bytes);const auto first=std::min(bytes,d.ring+d.capacity-payload);
    std::memcpy(packet.data(),guestBytes(rt,payload,first),first);
    if(first<bytes)std::memcpy(packet.data()+first,guestBytes(rt,d.ring,bytes-first),bytes-first);
    const auto timestamp=[&](uint32_t at){return int64_t(uint64_t(word(rt,at))|(uint64_t(word(rt,at+4))<<32));};
    const auto accepted=d.owner->video.accept(*d.owner->decoder,packet.data(),packet.size(),timestamp(desc+16),timestamp(desc+24));
    if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native coded payload bytes=%u accepted=%u pictures=%zu submitted=%llu\n",bytes,accepted,d.owner->video.pictures.size(),(unsigned long long)d.owner->video.submittedPictures);
    return accepted;
}
void NativeMediaBuffers::validateAudioPayload(Runtime *rt,R5900Context *c,uint32_t function)const{
    const auto stack=c->r[29].uw[0];const auto &d=demuxes.at(stack);const auto desc=c->r[5].uw[0],data=c->r[6].uw[0];
    if(c->pc!=function || c->r[31].uw[0]!=0x1f4810 || c->r[4].uw[0]!=d.owner->mp ||
       data!=d.owner->object+0x15e680 || desc!=stack+0x80 || word(rt,desc)!=6 || word(rt,data)!=d.owner->object+0xce580)
        throw std::runtime_error("native movie audio escaped original PSS callback ownership");
    bool registered=false;
    for(const auto &s:d.owner->streams)if(s.callback.function==function && s.callback.data==data && s.callback.gp==c->r[28].uw[0])registered=true;
    const auto payload=word(rt,desc+8),bytes=word(rt,desc+12),buffer=word(rt,data+12),capacity=word(rt,data+24);
    if(!registered || payload<d.ring || payload>=d.ring+d.capacity || bytes<4 || bytes>d.bytes || bytes>d.capacity ||
       word(rt,d.owner->object+0x15e608)!=d.capacity || buffer<0x100000 || uint64_t(buffer)+capacity>0x2000000 ||
       !capacity || word(rt,data+16)>=capacity || word(rt,data+20)>capacity)
        throw std::runtime_error("native movie audio CPU copy exceeds its allocated rings");
    if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] original audio payload bytes=%u function=%x\n",bytes,function);
}
int NativeMediaBuffers::advanceMovie(Runtime *rt,uint32_t object,uint64_t now,MediaBufferOwner &presenter){
    auto entry=stream(rt,object+0xce500);const auto parent=object-0xc0;
    validate(rt,object,0x159ac0);
    if(object<0x1000c0 || word(rt,parent)!=0x159b30 || word(rt,parent+0x15e77c)!=0x159bf8 || !entry->pacingFieldCycles)
        throw std::runtime_error("native movie consumer lost its typed movie/clock owner");
    const auto status=word(rt,object+0x15e648);
    if(status>3 || word(rt,object+0x15e658)!=entry->displayedPictures)
        throw std::runtime_error("native movie application state changed outside its consumer");
    const auto store=[&](uint32_t at,uint32_t v){std::memcpy(guestBytes(rt,at,4),&v,4);};
    const auto close=[&]{
        endPresentation(object);
        store(object+0x15e648,3);return -1;
    };
    if(status==1 || status==3)return close();
    const auto &video=entry->video;
    if(entry->presentationStarted){
        if(!video.frameRateNumerator || !video.frameRateDenominator)throw std::runtime_error("native movie presentation has no sequence clock");
        const auto due=entry->presentationBase+entry->displayedPictures*bozo::port::kEeClockHz*video.frameRateDenominator/video.frameRateNumerator;
        if(now<due)return 0;
    }
    if(video.finished())return close();
    bozo::libs::YuvPicture picture;
    if(!entry->video.takePicture(*entry->decoder,picture))return 0;
    if(!video.frameRateNumerator || !video.frameRateDenominator)throw std::runtime_error("native decoded movie has no sequence frame rate");
    // The game's picture queue holds the picture's scale at +80c4 / +80c8 (374324 / 42e894: 1 x 1 on a 16:9 screen, 1 x 0.75
    // between black bars on a 4:3 one), which its own draw 2bc6e8 takes.
    std::array<float,2> scale{1,1};
    if(const auto at=word(rt,object+0x15e640);at>=0x100000 && at<0x2000000-0x80cc)for(unsigned i=0;i<2;++i){
        const auto v=std::bit_cast<float>(word(rt,at+0x80c4+i*4));if(v>0.1f && v<=2.f)scale[i]=v;}
    presenter.presentNativeMovie(object,picture,entry->displayedPictures+1,scale);
    entry->closePresentation=[&presenter,object]{presenter.closeNativeMovie(object);};
    if(!entry->presentationStarted){entry->presentationBase=now;entry->presentationStarted=true;}
    ++entry->displayedPictures;
    // These are application picture dimensions/counters, published only after
    // a real decoded picture reaches the native presenter. No ViBuf/IPU state.
    store(entry->mp,uint32_t(picture.width));store(entry->mp+4,uint32_t(picture.height));store(entry->mp+8,uint32_t(entry->displayedPictures));
    store(object+0x15e654,1);store(object+0x15e658,uint32_t(entry->displayedPictures));
    // The game's picture queue (made by its player, its pictures unused here) counts the pictures shown at +80c0: an event's
    // subtitles each wait for one (op 5e, 3c0c10). Left at 0, they all came after the movie, over a black screen (issue #32).
    if(const auto queue=word(rt,object+0x15e640);queue>=0x100000 && queue<0x2000000-0x80c4)store(queue+0x80c0,uint32_t(entry->displayedPictures));
    if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native movie presented=%llu size=%dx%d rate=%u/%u\n",(unsigned long long)entry->displayedPictures,picture.width,picture.height,video.frameRateNumerator,video.frameRateDenominator);
    return 0;
}
bool NativeMediaBuffers::presentationReady(Runtime *rt,uint32_t audio,uint32_t originalOutput)const{
    if(audio<0x15e680)throw std::runtime_error("native audio presentation check has no owner");
    const auto object=audio-0x15e680;const auto entry=stream(rt,object+0xce500);
    if(word(rt,audio+0x2c)!=object-0xc0 || word(rt,object+0x15e640)!=originalOutput)
        throw std::runtime_error("native audio presentation check changed its output owner");
    // The original branch only asks whether presentation has begun. It no
    // longer reads the retired CPU queue of hardware-uploaded movie frames.
    return entry->presentationStarted && !entry->presentationClosed;
}
void NativeMediaBuffers::endPresentation(uint32_t object){
    const auto entry=prepared.at(object);
    if(entry->closePresentation){entry->closePresentation();entry->closePresentation={};}
    entry->presentationClosed=true;
}
void NativeMediaBuffers::stateLoaded(){
    for(const auto &[object,entry]:prepared)if(entry->closePresentation){entry->closePresentation();entry->closePresentation={};}
    pending.clear();creations.clear();resets.clear();demuxes.clear();prepared.clear();
}
bool NativeMediaBuffers::referenceEmpty(Runtime *rt,uint32_t mp)const{
    if(mp<0xce500)throw std::runtime_error("native movie reference query has no owner");
    const auto entry=prepared.at(mp-0xce500);
    if(!entry->created || !entry->initialized || entry->inputResetPending || entry->mp!=mp || word(rt,mp+0x40)!=entry->work)
        throw std::runtime_error("native movie reference query escaped its live decoder");
    return entry->presentationClosed && entry->video.finished();
}
std::shared_ptr<const NativeMediaBuffer> NativeMediaBuffers::buffer(uint32_t object)const{
    const auto it=prepared.find(object);return it==prepared.end()?nullptr:it->second;
}
std::optional<bool> nativeMediaBufferInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x2bbfc0 && pc!=0x2bc1d0 && pc!=0x2bc1e0 && pc!=0x2ba670 && pc!=0x1ef6f8 && pc!=0x1ef914 && pc!=0x1f0438 && pc!=0x1f04a0 && pc!=0x1efa30 && pc!=0x1f4590 && pc!=0x1f4940 && pc!=0x2bdac0 && pc!=0x2bd9b0 && pc!=0x2bd5d8 && pc!=0x2be3d0 && pc!=0x2bea60)return std::nullopt;
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=d?vp2s::nativeCast<MediaBufferOwner>(&d->host()):nullptr;
    if(!owner || !c)throw std::runtime_error("native movie input requires a media-buffer owner");
    const auto sp=c->r[29].uw[0];
    if(pc==0x2be3d0 || pc==0x2bea60){
        if(c->pc!=pc || word(rt,c->r[4].uw[0]+0x15e77c)!=0x159bf8)throw std::runtime_error("native movie stop requires original typed entry");
        owner->nativeMediaBuffers().endPresentation(c->r[4].uw[0]+0xc0);
    }else if(pc==0x2bd5d8){
        const auto base=c->r[2].uw[0];
        if(c->r[1].uw[0]!=base+0x10000)throw std::runtime_error("native audio readiness requires original output-check continuation");
        c->r[2].ud[0]=owner->nativeMediaBuffers().presentationReady(rt,c->r[20].uw[0],base)?1:0;return true;
    }else if(pc==0x2bdac0 || pc==0x2bd9b0){
        owner->nativeMediaBuffers().validateAudioPayload(rt,c,pc);
    }else if(pc==0x1f4590){
        if(c->pc!=pc || sp<0x150 || (sp&15))throw std::runtime_error("native PSS parser requires complete original entry");
        owner->nativeMediaBuffers().demuxEntry(sp-0x150,c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0],c->r[8].uw[0]);
    }else if(pc==0x1f4940){
        owner->nativeMediaBuffers().finishPss(rt,sp,c->r[2].uw[0]);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] original PSS parser consumed=%u\n",c->r[2].uw[0]);
    }else if(pc==0x1f0438){
        if(c->pc!=pc || sp<0x20 || (sp&15))throw std::runtime_error("native MPEG reset requires complete original entry");
        owner->nativeMediaBuffers().resetEntry(sp-0x20,c->r[4].uw[0]);
    }else if(pc==0x1efa30){
        if(c->r[31].uw[0]!=0x1f0474)throw std::runtime_error("unported native MPEG reset helper caller");
        owner->nativeMediaBuffers().resetHelper(sp,c->r[4].uw[0]);
    }else if(pc==0x1f04a0){
        if(c->r[2].uw[0]!=1)throw std::runtime_error("native MPEG reset returned an unknown result");
        owner->nativeMediaBuffers().finishReset(rt,sp);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native decoder reset completed\n");
    }else if(pc==0x1ef6f8){
        if(c->pc!=pc || sp<0x50 || (sp&15))throw std::runtime_error("native MPEG creation requires complete original entry");
        owner->nativeMediaBuffers().creationEntry(sp-0x50,c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0]);
    }else if(pc==0x1ef914){
        owner->nativeMediaBuffers().finishCreation(rt,sp,c->r[2].uw[0]);
        if(c->r[2].uw[0] && VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native decoder owns original MPEG software records\n");
    }
    else if(pc==0x2ba670){
        if(c->pc!=0x2ba614 || c->r[2].uw[0]!=0x83)throw std::runtime_error("native movie pacing requires original initializer continuation");
        owner->nativeMediaBuffers().preparePacing(rt,c->r[16].uw[0],d->kernel().field());return true;
    }else if(pc==0x2bbfc0){
        if(c->pc!=pc || sp<0x20 || (sp&15))throw std::runtime_error("unported native media-buffer reset caller");
        if(c->r[31].uw[0]==0x2bc3e0)owner->nativeMediaBuffers().begin(rt,sp-0x20,c->r[4].uw[0]);
        else if(c->r[31].uw[0]==0x2b9bb4)owner->nativeMediaBuffers().beginInputReset(rt,sp-0x20,c->r[4].uw[0]);
        else throw std::runtime_error("unported native media-buffer reset caller");
    }else if(pc==0x2bc1d0){
        owner->nativeMediaBuffers().finish(rt,sp);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native decoder owns prepared movie input\n");
    }
    else{
        if(c->pc!=pc)throw std::runtime_error("native media buffer release requires original destructor entry");
        owner->nativeMediaBuffers().release(c->r[4].uw[0]);
    }
    return false; // Original CPU initialization/return remains; no transport job exists.
}
bool nativeMediaLibrary(R5900Context *c,Runtime *rt,uint32_t target){
    if(target!=0x1f02a0 && target!=0x1ef6f8 && target!=0x1f0510 && target!=0x1f4990 && target!=0x1f0438 && target!=0x1f4590 && target!=0x2b90a0 && target!=0x2b9560 && target!=0x1f04c8)return false;
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=d?vp2s::nativeCast<MediaBufferOwner>(&d->host()):nullptr;
    if(!owner || !c || c->pc!=target)throw std::runtime_error("native MPEG requires its declared API entry");
    if(target==0x1f04c8){
        if(c->r[31].uw[0]!=0x2be12c)throw std::runtime_error("unported native movie reference-query caller");
        c->r[2].sd[0]=owner->nativeMediaBuffers().referenceEmpty(rt,c->r[4].uw[0])?1:0;c->pc=c->r[31].uw[0];return true;
    }
    if(target==0x2b9560){
        if(c->r[31].uw[0]!=0x2be220)throw std::runtime_error("unported native movie picture consumer caller");
        c->r[2].sd[0]=owner->nativeMediaBuffers().advanceMovie(rt,c->r[4].uw[0],d->now(c),*owner);
        c->pc=c->r[31].uw[0];return true;
    }
    if(target==0x2b90a0){
        c->r[2].sd[0]=owner->nativeMediaBuffers().videoPayload(rt,c)?1:0;c->pc=c->r[31].uw[0];return true;
    }
    if(target==0x1f4590){
        const auto sp=c->r[29].uw[0];auto original=rt->functions.generated(target);
        if(c->r[31].uw[0]!=0x2bdf80 || sp<0x150 || (sp&15) || !original)throw std::runtime_error("unported native PSS parser caller");
        owner->nativeMediaBuffers().beginDemux(rt,sp-0x150,c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0],c->r[8].uw[0]);
        original(rt->memory.flat(),c,rt);return true;
    }
    if(target==0x1ef6f8){
        const auto sp=c->r[29].uw[0];auto original=rt->functions.generated(target);
        if(c->r[31].uw[0]!=0x2ba524 || sp<0x50 || (sp&15) || !original)throw std::runtime_error("unported native MPEG creation caller");
        owner->nativeMediaBuffers().beginCreation(rt,sp-0x50,c->r[17].uw[0],c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0]);
        original(rt->memory.flat(),c,rt);return true;
    }
    if(target==0x1f0438){
        const auto sp=c->r[29].uw[0];auto original=rt->functions.generated(target);
        if(c->r[31].uw[0]!=0x2b9ba0 || sp<0x20 || (sp&15) || !original)throw std::runtime_error("unported native MPEG reset caller");
        owner->nativeMediaBuffers().beginReset(rt,sp-0x20,c->r[4].uw[0]);original(rt->memory.flat(),c,rt);return true;
    }
    if(target==0x1f0510){
        const auto mp=c->r[4].uw[0],type=c->r[5].uw[0];
        constexpr uint32_t returns[6]={0x2ba544,0x2ba564,0x2ba584,0x2ba5a4,0x2ba5e4,0x2ba5c4};
        constexpr uint32_t functions[6]={0x2b9550,0x2b9330,0x2b9300,0x2b92e0,0x2b9320,0x2b92a0};
        auto original=rt->functions.generated(target);
        if(type>=6 || c->r[31].uw[0]!=returns[type] || c->r[6].uw[0]!=functions[type] || !original)
            throw std::runtime_error("unported native MPEG callback-registration caller/function");
        owner->nativeMediaBuffers().validateCallback(rt,mp,type,c->r[7].uw[0]);
        original(rt->memory.flat(),c,rt);
        if(c->pc!=returns[type])throw std::runtime_error("native MPEG scalar callback registration did not return");
        owner->nativeMediaBuffers().captureCallback(rt,mp,type);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native callback type=%u function=%x\n",type,functions[type]);
        return true;
    }
    if(target==0x1f4990){
        const auto mp=c->r[4].uw[0],type=c->r[5].uw[0],channel=c->r[6].uw[0];
        if(mp<0xce500 || c->r[31].uw[0]!=0x2ba3c8)throw std::runtime_error("unported native MPEG stream wrapper");
        const auto object=mp-0xce500;const auto sp=c->r[29].uw[0];const auto *saved=guestBytes(rt,sp,8);uint64_t caller=0;
        if((sp&15) || !saved)throw std::runtime_error("native MPEG stream wrapper has no bounded original stack");std::memcpy(&caller,saved,8);
        unsigned slot;
        if(type==0 && channel==0)slot=0;else if(type==4 && channel<=1)slot=1+channel;
        else throw std::runtime_error("unported native MPEG stream type/channel");
        constexpr uint32_t callers[3]={0x2be738,0x2be75c,0x2be780},functions[3]={0x2b90a0,0x2bdac0,0x2bd9b0};
        auto original=rt->functions.generated(target);
        if(caller!=callers[slot] || c->r[7].uw[0]!=functions[slot] || c->r[8].uw[0]!=object+(slot?0x15e680:0) || !original)
            throw std::runtime_error("unported native MPEG stream callback provenance");
        owner->nativeMediaBuffers().validateStreamRegistration(rt,mp);original(rt->memory.flat(),c,rt);
        if(c->pc!=0x2ba3c8)throw std::runtime_error("native MPEG scalar stream registration did not return");
        owner->nativeMediaBuffers().captureStreams(rt,mp);
        if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native stream type=%u channel=%u\n",type,channel);
        return true;
    }
    if(c->r[31].uw[0]!=0x2be6dc)throw std::runtime_error("unported native MPEG initialization caller");
    owner->nativeMediaBuffers().initialize(rt,c->r[19].uw[0]);
    if(VP2S_ENV("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:media] native MPEG initializer ready\n");
    // This USA SDK initializer returns 1. The native decoder was actually
    // constructed by the input-buffer owner; no SDK/private/device state runs.
    c->r[2].sd[0]=1;c->pc=c->r[31].uw[0];return true;
}
}
