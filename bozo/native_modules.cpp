#include "decomp/guest_bytes.h"
#include "native_cast.h"
#include "native_kernel.h"
#include "native_modules.h"
#include "bozo/ee/dispatcher.h"
#include "bozo/libs/libraries.h"
#include <cstring>
#include <stdexcept>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <format>
namespace vp2s {
uint32_t NativeCommandReplies::submit(bozo::libs::Libraries &libraries,uint32_t command,
        std::span<const uint8_t> data,uint32_t extraDestination,std::span<const uint8_t> extra) {
    auto *dispatcher=libraries.dispatcher();
    if(!dispatcher)throw std::runtime_error("native EE reply requires the attached application");
    if(data.size()<16 || data.size()>112 || (command&0x80000000u))throw std::runtime_error("invalid native EE user reply");
    auto &rt=dispatcher->runtime();
    const auto pointer=[&](uint32_t address,size_t bytes){
        auto *out=bytes<=UINT32_MAX?rt.memory.hostPointer(address,static_cast<uint32_t>(bytes)):nullptr;
        if(!out || uint64_t(address)+bytes>0x2000000u)throw std::runtime_error("native EE reply span outside application RAM");
        return out;
    };
    const auto word=[&](uint32_t address){uint32_t value;std::memcpy(&value,pointer(address,4),4);return value;};
    // These are the game's own SDK software callback records, written by its
    // retained SetCmdBuffer/AddCmdHandler/RemoveCmdHandler functions.
    const auto table=word(0x1df82c),count=word(0x1df830);
    if(!table || command>=count || uint64_t(table)+uint64_t(command)*12+12>0x2000000u)
        throw std::runtime_error(std::format("native EE user reply has no handler table: command {}, table 0x{:x}, count {}",command,table,count));
    const uint32_t record=table+command*12,callback=word(record),argument=word(record+4),gp=word(record+8);
    if(!callback || (!rt.functions.generated(callback) && !rt.functions.override(callback)))
        throw std::runtime_error(std::format("native EE user reply requires linked handler 0x{:x}",callback));
    auto *extraOut=extra.empty()?nullptr:pointer(extraDestination,extra.size());
    if(serial==0x7fffffffu)throw std::runtime_error("native EE reply jobs exhausted");
    const auto buffer=libraries.gameHeap().allocate(static_cast<uint32_t>(data.size()));
    if(!buffer)throw std::runtime_error("native EE reply allocation failed");
    auto *out=pointer(buffer,data.size());std::copy(data.begin(),data.end(),out);
    if(extraOut)std::copy(extra.begin(),extra.end(),extraOut);
    bozo::ee::QueuedHandler handler;handler.kind=bozo::ee::kInvokeSifCommand;handler.pc=callback;
    handler.a[0]=buffer;handler.a[1]=argument;handler.gp=gp;
    // The kernel runs a queued handler's end only for a completion frame:
    // without it every reply's message buffer stayed allocated.
    handler.completion=true;
    libraries.queueHandler(handler,[buffer](bozo::libs::Libraries &owner,bozo::libs::Guest &){owner.gameHeap().release(buffer);});
    return ++serial;
}
ModuleResult NativeServiceModules::loadBuffer(std::span<const uint8_t> buffer,std::span<const uint8_t> args) {
    for(const char *name:{"sio2man.irx","sio2d.irx","ds2o_d.irx","mcman.irx","mcserv.irx",
                         "Sound_Device_Library.irx","Csi_.irx","Csd_.irx","Csm_.irx","Dbc_Manager.irx"}) {
        std::ifstream file(root/name,std::ios::binary);
        std::vector<uint8_t> original{std::istreambuf_iterator<char>(file),{}};
        if(original.empty() || buffer.size()!=((original.size()+15)&~size_t(15)) ||
           !std::equal(original.begin(),original.end(),buffer.begin()))continue;
        if((std::string_view(name)=="Dbc_Manager.irx" || std::string_view(name)=="ds2o_d.irx" ||
            std::string_view(name)=="Sound_Device_Library.irx" || std::string_view(name)=="Csm_.irx" ||
            std::string_view(name)=="Csd_.irx" || std::string_view(name)=="Csi_.irx") && startCustom) {
            if(auto it=services.find(name);it!=services.end())return {it->second,0};
            const auto result=startCustom(name,args);
            if(result!=0)throw std::runtime_error("native custom service initialization failed");
            const int32_t id=static_cast<int32_t>(services.size()+1);services.emplace(name,id);
            std::fprintf(stderr,"[vp2s:module] compiled native service owns %s id=%d\n",name,id);
            return {id,result};
        }
        // These two libraries only transport controller/card transactions.
        // The native EE services own those transactions. The later custom
        // Dbc_Manager/controller protocol has its own explicit native provider.
        if(std::string_view(name)!="sio2man.irx" && std::string_view(name)!="sio2d.irx" &&
           std::string_view(name)!="mcman.irx" && std::string_view(name)!="mcserv.irx")
            throw std::runtime_error(std::string("unported native service module: ")+name);
        if(!ready || !ready())throw std::runtime_error("native pad/card service is not installed");
        if(!args.empty())throw std::runtime_error("unported native system-module arguments");
        auto [it,inserted]=services.try_emplace(name,static_cast<int32_t>(services.size()+1));
        std::fprintf(stderr,"[vp2s:module] native pad/card service owns %s id=%d\n",name,it->second);
        return {it->second,0};
    }
    throw std::runtime_error("unidentified native service module buffer");
}
uint32_t ModuleBuffers::allocate(uint32_t bytes) {
    if(!bytes || bytes>64u*1024*1024 || uint64_t(next)+bytes+16>=0x70000000ull)
        throw std::runtime_error("invalid/exhausted native module buffer allocation");
    const auto handle=next;std::vector<uint8_t> data(bytes);
    buffers.emplace(handle,std::move(data));next+=((bytes+15)&~15u)+16;
    return handle;
}
bool ModuleBuffers::release(uint32_t h) {return buffers.erase(h)!=0;}
std::span<const uint8_t> ModuleBuffers::view(uint32_t h) const {
    auto it=buffers.find(h);
    if(it==buffers.end())throw std::runtime_error("unknown native module buffer handle");
    return it->second;
}
void ModuleBuffers::validate(uint32_t dest,size_t size) const {
    auto it=buffers.upper_bound(dest);
    if(it==buffers.begin())throw std::runtime_error(std::format("native transfer has no destination buffer: 0x{:x}, {} bytes",dest,size));
    --it;const uint64_t offset=uint64_t(dest)-it->first;
    if(offset>it->second.size() || size>it->second.size()-offset)
        throw std::runtime_error("native transfer exceeds destination buffer");
}
void ModuleBuffers::copy(uint32_t dest,std::span<const uint8_t> data) {
    validate(dest,data.size());auto it=std::prev(buffers.upper_bound(dest));
    if(data.empty())return;
    std::memcpy(it->second.data()+dest-it->first,data.data(),data.size());
}
uint32_t ModuleBuffers::completeTransfer() {
    if(transferId==0x7fffffffu)throw std::runtime_error("native transfer handles exhausted");
    return ++transferId;
}
void ModuleBuffers::reset(){buffers.clear();next=0x40000000;transferId=0;}

namespace {
ModuleOwner &ownerFor(Runtime *rt,R5900Context *ctx) {
    auto *d=rt?vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services):nullptr;
    auto *o=d?vp2s::nativeCast<ModuleOwner>(&d->host()):nullptr;
    if(!ctx || !o)throw std::runtime_error("native module service requires per-run ownership");
    return *o;
}
}
void loadNativeModule(uint8_t *,R5900Context *ctx,Runtime *rt) {
    auto *d=rt ? vp2s::nativeCast<bozo::ee::Dispatcher>(rt->services) : nullptr;
    auto *owner=d ? vp2s::nativeCast<ModuleOwner>(&d->host()) : nullptr;
    if(!ctx || !owner || (ctx->pc!=0x1401b8 && ctx->pc!=0x13fba8))
        throw std::runtime_error("native SDK module loading requires a per-run service owner");
    const bool buffer=ctx->pc==0x13fba8;
    if(!buffer && ctx->r[8].uw[0]!=0)throw std::runtime_error("unported asynchronous native SDK module load mode");
    const uint32_t pathAt=ctx->r[4].uw[0],bytes=ctx->r[5].uw[0],argsAt=ctx->r[6].uw[0],resultAt=ctx->r[7].uw[0];
    auto *out=guestBytes(rt,resultAt,4);
    const auto *args=bytes?guestBytes(rt,argsAt,bytes):nullptr;
    if(!out || bytes>252 || (bytes && !args))throw std::runtime_error("invalid native SDK module argument/result buffer");
    std::string path;
    for(uint32_t i=0;!buffer && i<252;++i) {
        if(pathAt>0xffffffffu-i)throw std::runtime_error("invalid native SDK module path");
        const auto *c=guestBytes(rt,pathAt+i,1);
        if(!c)throw std::runtime_error("invalid native SDK module path");
        if(!*c)break;
        path.push_back(static_cast<char>(*c));
        if(i==251)throw std::runtime_error("native SDK module path too long");
    }
    if(!buffer && path.empty())throw std::runtime_error("empty native SDK module path");
    const auto result=buffer?owner->loadNativeModuleBuffer(pathAt,{args,bytes}):owner->loadNativeModule(path,{args,bytes});
    std::memcpy(out,&result.startResult,4);
    ctx->r[2].sd[0]=result.id;ctx->r[2].ud[1]=0;ctx->pc=ctx->r[31].uw[0];
}
void nativeModuleTransfer(uint8_t *,R5900Context *ctx,Runtime *rt) {
    auto &owner=ownerFor(rt,ctx);auto &buffers=owner.moduleBuffers();
    const uint32_t count=ctx->r[5].uw[0];
    if(count>32)throw std::runtime_error("native module transfer batch too large");
    struct Copy {uint32_t dest;std::vector<uint8_t> data;};std::vector<Copy> batch;
    for(uint32_t i=0;i<count;++i) {
        const auto address=uint64_t(ctx->r[4].uw[0])+uint64_t(i)*16;
        auto *p=address<=0xffffffffu?guestBytes(rt,static_cast<uint32_t>(address),16):nullptr;
        if(!p)throw std::runtime_error("invalid native module transfer descriptor");
        uint32_t words[4];std::memcpy(words,p,16);
        if(words[3]!=0)throw std::runtime_error(std::format("unported native module transfer attributes 0x{:x}: source 0x{:x}, destination 0x{:x}, {} bytes",words[3],words[0],words[1],words[2]));
        std::vector<uint8_t> source(words[2]);
        if(words[2] && !guestCopy(rt,words[0],words[2],source.data()))throw std::runtime_error("invalid native module transfer source");
        owner.validateNativeTransfer(words[1],words[2]);
        batch.push_back({words[1],std::move(source)});
    }
    const auto token=count?buffers.completeTransfer():0;
    for(const auto &copy:batch)owner.copyNativeTransfer(copy.dest,copy.data);
    if(count)dynamic_cast<bozo::ee::Dispatcher &>(*rt->services).kernel().irq(true,5);
    ctx->r[2].sd[0]=token;ctx->r[2].ud[1]=0;ctx->pc=ctx->r[31].uw[0];
}
void nativeModuleTransferStatus(uint8_t *,R5900Context *ctx,Runtime *rt) {
    ownerFor(rt,ctx); // Native copies finish before their real job handle returns.
    ctx->r[2].sd[0]=-1;ctx->r[2].ud[1]=0;ctx->pc=ctx->r[31].uw[0];
}
void sendNativeCommand(uint8_t *,R5900Context *ctx,Runtime *rt) {
    auto &owner=ownerFor(rt,ctx);
    if(ctx->pc!=0x13a3f0)throw std::runtime_error("native command sender requires its guarded SDK entry");
    const auto command=ctx->r[4].uw[0],mode=ctx->r[5].uw[0],packetAt=ctx->r[6].uw[0],bytes=ctx->r[7].uw[0];
    const auto finish=[&](uint32_t result){ctx->r[2].sd[0]=static_cast<int32_t>(result);ctx->r[2].ud[1]=0;ctx->pc=ctx->r[31].uw[0];};
    if(bytes<16 || bytes>112){finish(0);return;}
    if(mode&~5u)throw std::runtime_error("unported native command send mode");
    const auto input=[&](uint32_t address,uint32_t size){
        // The CPU sound producer uses the uncached spelling of its ordinary
        // EE heap allocation. Resolve that explicit data alias only; hardware,
        // scratch and other address domains remain outside this API.
        const auto canonical=address>=0x20000000u && address<0x22000000u?address-0x20000000u:address;
        // guestCopy: the sent bytes may run past the buffer into a moved record (decomp/guest_bytes.h).
        std::vector<uint8_t> data(size);
        if(uint64_t(canonical)+size>0x2000000u || !guestCopy(rt,canonical,size,data.data()))
            throw std::runtime_error(std::format("native command source outside EE RAM: command={:x} address={:x} size={} caller={:x}",command,address,size,ctx->r[31].uw[0]));
        return data;
    };
    auto packet=input(packetAt,bytes);
    const auto signedExtra=ctx->r[10].sw[0];
    const uint32_t extraBytes=signedExtra>0?uint32_t(signedExtra):0,destination=extraBytes?ctx->r[9].uw[0]:0;
    if(extraBytes>0xffffffu)throw std::runtime_error("native command extra data exceeds header capacity");
    std::vector<uint8_t> extra;
    if(extraBytes){owner.validateNativeTransfer(destination,extraBytes);extra=input(ctx->r[8].uw[0],extraBytes);}
    const uint32_t header[3]={bytes|(extraBytes<<8),destination,command};
    std::memcpy(packet.data(),header,sizeof(header));
    // Submission queues an owned message; no callback runs before the real data writes.
    const auto job=owner.submitNativeCommand(command,packet);
    if(extraBytes)owner.copyNativeTransfer(destination,extra);
    std::memcpy(guestBytes(rt,packetAt,bytes),packet.data(),bytes);
    finish(job);
}
void freeNativeModuleBuffer(uint8_t *,R5900Context *ctx,Runtime *rt) {
    const bool freed=ownerFor(rt,ctx).moduleBuffers().release(ctx->r[4].uw[0]);
    ctx->r[2].sd[0]=freed?0:-1;ctx->r[2].ud[1]=0;ctx->pc=ctx->r[31].uw[0];
}
}
