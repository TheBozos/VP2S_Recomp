#include "native_widescreen.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
namespace vp2s {
namespace {
std::atomic<bool> requested{false};
std::mutex offscreenLock;std::set<uint32_t> offscreenCameras;
uint8_t *flagByte(Runtime *rt){
    if(!rt)return nullptr;const auto *p=rt->memory.hostPointer(0x1d3690,4);if(!p)return nullptr;
    uint32_t record;std::memcpy(&record,p,4);
    if(record<0x100000 || record>=0x2000000 || (record&3))return nullptr;
    return rt->memory.hostPointer(record+3,1);
}
}
void requestWidescreen(bool on){requested.store(on,std::memory_order_relaxed);}
bool widescreenRequested(){return requested.load(std::memory_order_relaxed);}
std::optional<bool> gameWidescreenFlag(Runtime *rt){
    const auto *b=flagByte(rt);if(!b)return std::nullopt;return (*b&0x10)!=0;
}
void setGameWidescreenFlag(Runtime *rt,bool on){
    if(auto *b=flagByte(rt))*b=uint8_t(on?(*b|0x10):(*b&~0x10));
}
void noteOffscreenCamera(uint32_t camera){std::lock_guard l(offscreenLock);
    if(offscreenCameras.insert(camera).second && std::getenv("VP2S_BOZO_TRACE_QUEUES"))std::fprintf(stderr,"[vp2s:widescreen] camera %x draws offscreen: kept 4:3\n",camera);}
bool wideCamera(uint32_t camera){
    if(!widescreenRequested())return false;
    std::lock_guard l(offscreenLock);return !offscreenCameras.contains(camera);
}
bool nativeWidescreenInstruction(R5900Context *c,Runtime *,uint32_t pc){
    // 379834 dsrl32 v1, v1, 31 (the answer's bit, shifted up by 379830): 0 takes the 4:3 zoom (+c8) at 379838.
    if(pc!=0x379834)return false;
    // The site replaces the shift (the branch after it stays compiled).
    c->r[3].ud[0]=widescreenRequested()?0:c->r[3].ud[0]>>63;
    return true;
}
}
