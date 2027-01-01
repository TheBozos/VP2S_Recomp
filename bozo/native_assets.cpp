#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_env.h"
#include "native_assets.h"
#include "native_language.h"
#include "native_fis_convert.h"
#include "native_mesh_convert.h"
#include "native_models.h"
#include "native_textures.h"
#include "bozo/ee/dispatcher.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <format>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
namespace vp2s {
namespace {
uint32_t endOf(uint32_t at,uint32_t bytes){
    const uint32_t limit=at>=0x70000000 && at<0x70004000?0x70004000:0x2000000;
    if(at>=limit || bytes>limit-at)throw std::runtime_error(std::format("native asset range outside CPU storage: address={:x} bytes={:x}",at,bytes));
    return at+bytes;
}
uint32_t storageAddress(uint32_t at){
    // Keep scratch addresses disjoint from RAM aliases in provenance. The
    // actual bytes are owned/written by the native memory library as usual.
    if(at>=0x70000000 && at<0x70004000)return at;
    return NativeAssets::address(at);
}
AssetOrigin advance(AssetOrigin origin,uint32_t bytes){
    if(bytes>std::numeric_limits<uint32_t>::max()-origin.offset)throw std::runtime_error("native asset offset overflow");
    origin.offset+=bytes;return origin;
}
uint32_t word(Runtime *rt,uint32_t at){
    at=NativeAssets::address(at);endOf(at,4);uint32_t value;
    std::memcpy(&value,guestBytes(rt,at,4),4);return value;
}
}
uint32_t NativeAssets::address(uint32_t at){
    // The game uses physical, uncached-accelerated and KSEG aliases of EE RAM.
    // Reject other address spaces instead of wrapping arbitrary device pointers.
    const uint32_t segment=at&0xf0000000u;
    if(segment!=0 && segment!=0x20000000u && segment!=0x30000000u && segment!=0x80000000u && segment!=0xa0000000u)
        throw std::runtime_error("native asset address is not EE RAM");
    at&=0x0fffffffu;endOf(at,0);return at;
}
void NativeAssets::assign(uint32_t at,uint32_t bytes,std::optional<AssetOrigin> value){
    at=storageAddress(at);const uint32_t end=endOf(at,bytes);if(!bytes)return;
    // Diagnostic (VP2S_BOZO_WATCH_ASSET=<hex>): every identity change over that address.
    static const uint32_t watch=[]{const char *s=VP2S_ENV("VP2S_BOZO_WATCH_ASSET");return s?uint32_t(std::strtoul(s,nullptr,16)):0u;}();
    if(watch && watch>=at && watch<end)std::fprintf(stderr,"[vp2s:assets] %x: %x+%x becomes %s\n",watch,at,bytes,
        value?std::format("{:x}/{}+{:x}",value->disc,value->part,value->offset).c_str():"unknown");
    std::vector<Range> next;next.reserve(ranges.size()+2);
    for(const auto &r:ranges){
        if(r.end<=at || r.begin>=end){next.push_back(r);continue;}
        if(r.begin<at)next.push_back({r.begin,at,r.origin});
        if(r.end>end)next.push_back({end,r.end,advance(r.origin,end-r.begin)});
    }
    if(value)next.push_back({at,end,*value});
    if(value && value->kind==AssetOrigin::Kind::Part && !value->offset)decoded.push_back({at,end,*value});
    std::sort(next.begin(),next.end(),[](const Range &a,const Range &b){return a.begin<b.begin;});
    ranges=std::move(next);
}
void NativeAssets::checkWrite(uint32_t at,uint32_t bytes,uint32_t worker)const{
    at=storageAddress(at);const uint32_t end=endOf(at,bytes);if(!bytes)return;
    for(const auto &[job,d]:jobs)if(at<d.destination+d.size && d.destination<end && job!=worker)
        throw std::runtime_error(std::format("another producer overwrote an unfinished native asset job (write {:x}+{:x}, job {:x} to {:x}+{:x}, worker {:x})",
            at,bytes,job,d.destination,d.size,worker));
    if(worker && std::none_of(steps.begin(),steps.end(),[&](const auto &s){return s.second==worker;}))
        throw std::runtime_error("asset worker copy has no active invocation");
}
// The game frees a heap block (118230): a decode job whose destination lies inside it can never finish, whether or not
// its completion step was seen (chapter 4's Dipan map 183 frees such a job's buffer on the way to map 184). The job is
// dropped (logged) and the block's bytes lose their identity as on any free; a job running a worker step still stops.
void NativeAssets::release(uint32_t at,uint32_t bytes,const uint8_t *host){
    at=storageAddress(at);const uint32_t end=endOf(at,bytes);
    if(host)for(const auto &r:ranges){
        const uint32_t lo=std::max(at,r.begin),hi=std::min(end,r.end);if(lo>=hi)continue;
        retired.push_back({lo,hi,advance(r.origin,lo-r.begin),std::vector<uint8_t>(host+(lo-at),host+(hi-at))});retiredBytes+=hi-lo;
    }
    constexpr size_t retiredLimit=32u<<20;
    while(retiredBytes>retiredLimit){retiredBytes-=retired.front().bytes.size();retired.erase(retired.begin());}
    for(auto it=jobs.begin();it!=jobs.end();){
        const auto &[job,d]=*it;
        const bool running=std::any_of(steps.begin(),steps.end(),[&](const auto &s){return s.second==job;});
        if(!running && d.destination>=at && d.destination+d.size<=end){
            std::fprintf(stderr,"[vp2s:assets] job %x (%x+%x) dropped: its buffer was freed\n",job,d.destination,d.size);
            it=jobs.erase(it);}
        else ++it;
    }
    overwrite(at,bytes);
}
void NativeAssets::overwrite(uint32_t at,uint32_t bytes){checkWrite(at,bytes);assign(at,bytes,std::nullopt);}
void NativeAssets::discRead(uint32_t at,uint32_t sectors,uint32_t lbn){
    if(sectors>0x2000000/2048)throw std::runtime_error("native asset disc read too large");
    checkWrite(at,sectors*2048);
    assign(at,sectors*2048,AssetOrigin{AssetOrigin::Kind::Disc,uint64_t(lbn)*2048,0,0});
}
void NativeAssets::copy(uint32_t to,uint32_t from,uint32_t bytes,uint32_t worker){
    to=storageAddress(to);from=storageAddress(from);endOf(to,bytes);const uint32_t end=endOf(from,bytes);
    checkWrite(to,bytes,worker);
    // Snapshot first: an overlapping copy must not resolve its own new mapping.
    std::vector<Range> copied;
    for(const auto &r:ranges){
        const uint32_t lo=std::max(from,r.begin),hi=std::min(end,r.end);
        if(lo<hi)copied.push_back({to+lo-from,to+hi-from,advance(r.origin,lo-r.begin)});
    }
    assign(to,bytes,std::nullopt);
    for(const auto &r:copied)assign(r.begin,r.end-r.begin,r.origin);
}
std::optional<AssetOrigin> NativeAssets::origin(uint32_t at)const{
    at=storageAddress(at);
    // A sliced decode is unavailable until the original compiled worker reports
    // completion; interim raw memcpy calls cannot publish partially ready data.
    for(const auto &[job,d]:jobs)if(at>=d.destination && at<d.destination+d.size)return std::nullopt;
    // ranges stay sorted and disjoint (assign), so the one that can hold `at` is the last to begin at or before it.
    const auto it=std::upper_bound(ranges.begin(),ranges.end(),at,[](uint32_t a,const Range &r){return a<r.begin;});
    if(it!=ranges.begin() && at<std::prev(it)->end)return advance(std::prev(it)->origin,at-std::prev(it)->begin);
    return std::nullopt;
}
std::optional<AssetOrigin> NativeAssets::retiredOrigin(uint32_t at,uint32_t bytes,const uint8_t *now)const{
    at=storageAddress(at);const uint32_t end=endOf(at,bytes);if(!bytes || !now)return std::nullopt;
    for(auto r=retired.rbegin();r!=retired.rend();++r)
        if(at>=r->begin && end<=r->end){
            if(std::memcmp(now,r->bytes.data()+(at-r->begin),bytes)!=0)return std::nullopt;
            return advance(r->origin,at-r->begin);}
    return std::nullopt;
}
bool NativeAssets::wasFreed(uint32_t at)const{
    at=storageAddress(at);return std::any_of(retired.begin(),retired.end(),[&](const Retired &r){return at>=r.begin && at<r.end;});
}
std::string NativeAssets::describe(uint32_t at)const{
    at=storageAddress(at);std::string out;const Range *before=nullptr,*after=nullptr;
    for(const auto &r:ranges){
        if(at>=r.begin && at<r.end)out+=std::format("in {:x}-{:x} kind={} disc={:x}/{}+{:x}; ",r.begin,r.end,int(r.origin.kind),r.origin.disc,r.origin.part,r.origin.offset);
        if(r.end<=at && (!before || r.end>before->end))before=&r;
        if(r.begin>at && (!after || r.begin<after->begin))after=&r;
    }
    if(before)out+=std::format("before {:x}-{:x} disc={:x}/{}+{:x}; ",before->begin,before->end,before->origin.disc,before->origin.part,before->origin.offset);
    if(after)out+=std::format("after {:x}-{:x} disc={:x}/{}+{:x}; ",after->begin,after->end,after->origin.disc,after->origin.part,after->origin.offset);
    for(const auto &[job,d]:jobs)if(at>=d.destination && at<d.destination+d.size)out+=std::format("job {:x} decoding {:x}+{:x}; ",job,d.destination,d.size);
    return out;
}
std::optional<AssetOrigin> NativeAssets::origin(uint32_t at,uint32_t bytes)const{
    at=storageAddress(at);const auto end=endOf(at,bytes);if(!bytes)return std::nullopt;
    for(const auto &[job,d]:jobs)if(at<d.destination+d.size && d.destination<end)return std::nullopt;
    std::optional<AssetOrigin> first;auto cursor=at;
    // From the first range that ends past `at` (sorted and disjoint: their ends rise too).
    for(auto it=std::partition_point(ranges.begin(),ranges.end(),[&](const Range &r){return r.end<=at;});it!=ranges.end();++it){const auto &r=*it;
        if(r.end<=cursor)continue;if(r.begin>cursor)return std::nullopt;
        const auto value=advance(r.origin,cursor-r.begin);
        if(!first)first=value;else if(value!=advance(*first,cursor-at))return std::nullopt;
        cursor=std::min(end,r.end);if(cursor==end)return first;
    }
    return std::nullopt;
}
void NativeAssets::begin(uint32_t stack,uint32_t chain,uint32_t destination,uint32_t part,uint32_t job){
    if(calls.contains(stack))throw std::runtime_error("active asset invocation stack reused");
    auto source=origin(chain);
    // A part of a part (a file loaded from a resource that was itself loaded
    // as a part, such as the camp menu's portraits): its chain lies in decoded
    // memory, so name it by that memory's own identity. Bit 63 keeps these
    // derived names apart from every disc byte offset.
    if(source && source->kind==AssetOrigin::Kind::Part){
        uint64_t h=source->disc*0x9e3779b97f4a7c15ull^(uint64_t(source->part)<<32|source->offset);
        h^=h>>29;h*=0xbf58476d1ce4e5b9ull;h^=h>>32;
        source=AssetOrigin{AssetOrigin::Kind::Disc,h|1ull<<63,0,0};
    }
    calls.emplace(stack,Invocation{source,storageAddress(destination),part,job});
}
void NativeAssets::finish(uint32_t stack,bool success,uint32_t size){
    auto it=calls.find(stack);if(it==calls.end())throw std::runtime_error("asset publication without invocation");
    const Invocation call=it->second;calls.erase(it);
    if(!success)return;
    endOf(call.destination,size);
    std::optional<AssetOrigin> result;
    if(call.chain){uint64_t chain=call.chain->disc+call.chain->offset;
        if(const auto usa=languagePartChain(chain,call.part))chain=*usa;   // a language disc's rebuilt chain: a USA part
        result=AssetOrigin{AssetOrigin::Kind::Part,chain,call.part,0};}
    if(call.job){
        if(jobs.contains(call.job))throw std::runtime_error("unfinished native asset job reused");
        overwrite(call.destination,size);jobs.emplace(call.job,Decode{call.destination,size,result});
    }else {checkWrite(call.destination,size);assign(call.destination,size,result);}
}
std::vector<std::tuple<uint32_t,uint32_t,AssetOrigin>> NativeAssets::takeDecoded(){
    std::vector<std::tuple<uint32_t,uint32_t,AssetOrigin>> out;for(const auto &r:decoded)out.emplace_back(r.begin,r.end,r.origin);decoded.clear();return out;
}
void NativeAssets::beginStep(uint32_t stack,uint32_t job){
    if(!steps.emplace(stack,job).second)throw std::runtime_error("active asset worker stack reused");
}
void NativeAssets::finishStep(uint32_t stack,bool complete){
    auto it=steps.find(stack);if(it==steps.end())throw std::runtime_error("asset worker return without invocation");
    const uint32_t job=it->second;steps.erase(it);if(!complete)return;
    auto found=jobs.find(job);if(found==jobs.end())return; // A job begun before provenance tracking has no inferred identity.
    const Decode decoded=found->second;jobs.erase(found);
    assign(decoded.destination,decoded.size,decoded.origin);
}
std::optional<bool> nativeAssetInstruction(uint8_t *,R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x102650 && pc!=0x102998 && pc!=0x105a30 && pc!=0x105b58 && pc!=0x105940 && pc!=0x105a10 && pc!=0x118230)return std::nullopt;
    auto *dispatcher=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *owner=dispatcher?vp2s::nativeCast<AssetOwner>(&dispatcher->host()):nullptr;
    if(!owner || !c)throw std::runtime_error("native asset publication requires an owner");
    auto &assets=owner->nativeAssets();const uint32_t sp=c->r[29].uw[0];
    // Diagnostic only (VP2S_BOZO_TRACE_ASSETS): who asks for each part load, from which chain.
    static const bool traceAssets=VP2S_ENV("VP2S_BOZO_TRACE_ASSETS")!=nullptr;
    if(traceAssets && (pc==0x102650 || pc==0x105a30)){const auto chain=c->r[pc==0x102650?5:6].uw[0];const auto from=assets.origin(chain);
        std::fprintf(stderr,"[vp2s:asset] load pc=%x ra=%x a0=%x a1=%x a2=%x a3=%x t0=%x s0=%x s1=%x s2=%x s3=%x chain=%x origin=%llx/%u+%x\n",pc,c->r[31].uw[0],c->r[4].uw[0],c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0],c->r[8].uw[0],
            c->r[16].uw[0],c->r[17].uw[0],c->r[18].uw[0],c->r[19].uw[0],chain,from?(unsigned long long)from->disc:0ull,from?from->part:0u,from?from->offset:0u);}
    if(pc==0x102650)assets.begin(sp-0xa0,c->r[5].uw[0],c->r[6].uw[0],c->r[7].uw[0]);
    else if(pc==0x102998)assets.finish(sp,c->r[2].uw[0]!=0,c->r[2].uw[0]?word(rt,c->r[17].uw[0]+8):0);
    else if(pc==0x105a30)assets.begin(sp-0x60,c->r[6].uw[0],c->r[7].uw[0],c->r[8].uw[0],c->r[5].uw[0]);
    else if(pc==0x105b58)assets.finish(sp,c->r[2].uw[0]!=0,c->r[2].uw[0]?word(rt,c->r[19].uw[0]+8):0);
    else if(pc==0x105940)assets.beginStep(sp-0x30,c->r[5].uw[0]);
    else if(pc==0x105a10)assets.finishStep(sp,c->r[2].uw[0]!=0);
    else {
        // Original heap block: 0x20-byte software header, total size at +0.
        // Invalidate before coalescing changes that header. Published native
        // assets own immutable files and keep no pointer into this allocation.
        const uint32_t at=NativeAssets::address(c->r[4].uw[0]);
        if(at<0x20)throw std::runtime_error("invalid native asset heap free");
        const uint32_t bytes=word(rt,at-0x20);
        if(bytes<0x20 || bytes-0x20>0x2000000-at){
            uint32_t caller=0;if(c->r[31].uw[0]==0x100b90)if(auto *saved=guestBytes(rt,sp+0x20,4))std::memcpy(&caller,saved,4);
            uint32_t buffer=0,bufferCaller=0,bufferFlags=0;
            if(caller==0x43fe60){if(auto *p=guestBytes(rt,sp,4))std::memcpy(&buffer,p,4);
                if(auto *p=guestBytes(rt,sp+0x60,4))std::memcpy(&bufferCaller,p,4);
                if(auto *p=guestBytes(rt,buffer+0x16,1))bufferFlags=*p;}
            throw std::runtime_error(std::format("invalid native asset heap block: pointer={:x} total={:x} flags={:x} heap={:x} magic={:x} deleteCaller={:x} buffer={:x} bufferCaller={:x} bufferFlags={:x}",
                at,bytes,word(rt,at-0x1c),word(rt,at-0x10),word(rt,at-4),caller,buffer,bufferCaller,bufferFlags));
        }
        static const uint32_t watch=[]{const char *s=VP2S_ENV("VP2S_BOZO_WATCH_ASSET");return s?uint32_t(std::strtoul(s,nullptr,16)):0u;}();
        if(watch && watch>=at && watch<at+bytes-0x20){uint32_t caller=0;if(auto *saved=guestBytes(rt,sp+0x20,4))std::memcpy(&caller,saved,4);
            std::fprintf(stderr,"[vp2s:assets] free %x+%x ra=%x caller=%x s0=%x s1=%x s2=%x\n",at,bytes-0x20,c->r[31].uw[0],caller,c->r[16].uw[0],c->r[17].uw[0],c->r[18].uw[0]);}
        decomp::moved::objectsBack(at,bytes-0x20,"freed");   // a moved heap object: its last bytes stay in the freed memory
        // The guest RAM itself, not guestBytes: a freed pool (a battle's 13 MB, events 541-546) holds moved records, and
        // only the asset ranges in it are read, never a record.
        assets.release(at,bytes-0x20,rt->memory.hostPointer(at,bytes-0x20));   // raw RAM
        // Cleaned routines against their drafts: an ended thread's stack is a freed block, with only the draft's saved
        // registers in it. What a freed block held is not compared. (=2: left alone, for the card load, where the game draws
        // a model once more after freeing its file.)
        static const bool compared=[]{const char *v=VP2S_ENV("VP2S_DECOMP_SCRUB");return v && *v!='2';}();
        if(compared)std::memset(rt->memory.flat()+at,0,bytes-0x20);
    }
    // Development only (VP2S_BOZO_CAPTURE_ASSETS=<folder>, e.g. build_usa/extract/assets): each decoded part whose
    // disc file the offline extractors cannot open (battle file 1722, frame 75120: not an SLZ chain, not a p@Ck
    // pack) is written the first time the game decodes it, under their naming (<nibble>/<disc:010x>_<part:03>,
    // .pack or .bin), for the next mesh and texture conversions. Existing files are never replaced.
    static const char *captureAssets=VP2S_ENV("VP2S_BOZO_CAPTURE_ASSETS");
    // Parts held since before a loaded state (their decode was never seen) are written too, once each: with
    // VP2S_BOZO_CAPTURE_HELD=1, every tracked part not yet on disk (e.g. a battle file whose decrypt key the offline
    // extractor lacks, held since the battle started).
    auto parts=assets.takeDecoded();
    if(captureAssets && VP2S_ENV("VP2S_BOZO_CAPTURE_HELD")){static bool once=false;if(!once){once=true;for(auto &h:assets.held())parts.push_back(h);}}
    for(const auto &[begin,end,origin]:parts){
        // A language disc's own picture (title menu, chapter titles, place cards: bozo/native_language.h keeps the
        // ones that differ from the USA disc's): converted from the decoded bytes, it replaces the USA picture of
        // its key. One the converter does not read keeps the USA picture.
        // Its models too (the title menu's words are pictures inside file 10's RMAC): the meshes as a native pack,
        // and each picture the model holds.
        // Its text blocks with strings the USA block lacks: ids put back in USA order (the game's modules are the USA ones).
        // A mixed pack's chain (the battle interface's, file 1781: its USA identity kept) is searched for its pictures.
        if(languageOwnChain(origin.disc) || languageMixedChain(origin.disc))
            layLanguageText(origin.disc,origin.part,guestBytes(rt,begin,end-begin),end-begin);
        if(languageOwnChain(origin.disc) && end-begin>=0x80){renumberLanguageText(origin.disc,origin.part,guestBytes(rt,begin,end-begin),end-begin);
            fitTextToSystemFont(rt,guestBytes(rt,begin,end-begin),end-begin);}
        const bool ownChain=languageOwnChain(origin.disc);
        if((ownChain || languageMixedChain(origin.disc)) && end-begin>=0x40)
            if(const auto *bytes=guestBytes(rt,begin,end-begin);bytes && (!std::memcmp(bytes,"FIS",4) || !std::memcmp(bytes,"RMAC",4) || !std::memcmp(bytes,"p@Ck",4))){
                const size_t size=end-begin;
                if(auto *textures=vp2s::nativeCast<TextureOwner>(&dispatcher->host()))
                    for(size_t at=0;at+0x40<=size;at+=0x10){
                        if(std::memcmp(bytes+at,"FIS",4))continue;
                        uint32_t key[2];std::memcpy(key,bytes+at+0x14,8);
                        if(!ownChain && !languageMixedPicture(key[0],key[1]))continue;
                        if(auto picture=convertFisTexture(bytes+at,size-at)){
                            textures->nativeTextures().addLanguagePicture({key[0],key[1]},std::move(*picture));}
                        if(!at && bytes[0]=='F')break;}
                if(bytes[0]=='R')
                    if(auto *models=vp2s::nativeCast<ModelOwner>(&dispatcher->host()))
                        if(auto pack=convertMeshPack(bytes,size))models->nativeModels().addLanguagePack(origin.disc,origin.part,std::move(*pack));
            }
        if(!captureAssets || (origin.disc>>63))continue;
        const auto *bytes=guestBytes(rt,begin,end-begin);if(!bytes || end-begin<4)continue;
        const auto folder=std::filesystem::path(captureAssets)/std::format("{:x}",origin.disc>>28);
        const auto stem=std::format("{:010x}_{:03}",origin.disc,origin.part);
        // Any extension counts: tools/extract.py names its parts by type (.rmac, .lctp, ...), and a second copy
        // as .bin made the texture index list the part twice.
        static std::map<std::filesystem::path,std::set<std::string>> stems;
        auto known=stems.find(folder);
        if(known==stems.end()){known=stems.emplace(folder,std::set<std::string>{}).first;std::error_code ec;
            for(const auto &e:std::filesystem::directory_iterator(folder,ec))known->second.insert(e.path().stem().string());}
        if(!known->second.insert(stem).second)continue;
        std::filesystem::create_directories(folder);
        const auto path=folder/(stem+(std::memcmp(bytes,"p@Ck",4)?".bin":".pack"));
        std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char *>(bytes),end-begin);
        std::fprintf(stderr,"[vp2s:asset] captured %s (%u bytes)\n",path.string().c_str(),end-begin);
    }
    return false; // All CPU instructions, including the load at each return, remain compiled game code.
}
}

namespace vp2s {
void NativeAssets::serialize(bozo::state::Archive &a){
    auto n=bozo::state::count(a,ranges.size());if(a.loading())ranges.resize(n);
    for(auto &r:ranges)bozo::state::fields(a,r.begin,r.end,r.origin);
    const auto byKey=[&](auto &m,auto each){auto k=bozo::state::count(a,m.size());
        if(a.loading()){m.clear();for(uint64_t i=0;i<k;++i){uint32_t key=0;bozo::state::io(a,key);each(m[key]);}}
        else for(auto &[key,v]:m){uint32_t copy=key;bozo::state::io(a,copy);each(v);}};
    byKey(calls,[&](Invocation &v){state::optional(a,v.chain);bozo::state::fields(a,v.destination,v.part,v.job);});
    byKey(jobs,[&](Decode &v){bozo::state::fields(a,v.destination,v.size);state::optional(a,v.origin);});
    bozo::state::io(a,steps);
}
}
