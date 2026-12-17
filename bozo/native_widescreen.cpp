#include "native_widescreen.h"
#include "decomp/guest_bytes.h"
#include "native_sticks.h"
#include "native_pad_icons.h"
#include "native_frame.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <set>
namespace vp2s {
namespace {
std::atomic<bool> requested{false};
std::mutex offscreenLock;std::set<uint32_t> offscreenCameras;
uint8_t *flagByte(Runtime *rt){
    if(!rt)return nullptr;const auto *p=vp2s::guestBytes(rt,0x1d3690,4);if(!p)return nullptr;
    uint32_t record;std::memcpy(&record,p,4);
    if(record<0x100000 || record>=0x2000000 || (record&3))return nullptr;
    return vp2s::guestBytes(rt,record+3,1);
}
}
std::atomic<bool> stretched{[]{const char *v=std::getenv("VP2S_WIDESCREEN_STYLE");return v && std::string(v)=="stretched";}()};
std::mutex displayLock;std::filesystem::path displayFile;
void requestWidescreen(bool on){requested.store(on,std::memory_order_relaxed);}
bool widescreenStretched(){return stretched.load(std::memory_order_relaxed);}
void loadDisplaySettings(const std::filesystem::path &file){
    std::lock_guard l(displayLock);displayFile=file;
    if(std::getenv("VP2S_WIDESCREEN_STYLE"))return;   // a test's own choice
    std::ifstream in(file);std::string line;
    while(std::getline(in,line)){
        const auto eq=line.find('=');if(line.empty() || line[0]=='#' || eq==std::string::npos)continue;
        auto trim=[](std::string t){const auto a=t.find_first_not_of(" \t\r"),b=t.find_last_not_of(" \t\r");return a==std::string::npos?std::string():t.substr(a,b-a+1);};
        const auto key=trim(line.substr(0,eq)),value=trim(line.substr(eq+1));
        if(key=="widescreen_style")stretched.store(value=="stretched",std::memory_order_relaxed);
        else if(key=="button_icons")loadButtonIconsChoice(value=="playstation"?1:value=="xbox"?2:0);
        else if(key=="game_rate")setGameRate(value=="120"?120:60);
        else if(key=="stick_dead_zone")setStickDeadZone(value=="game"?kStickDeadZoneGame:std::atoi(value.c_str()));
    }
}
void saveDisplaySettings(){
    std::lock_guard l(displayLock);if(displayFile.empty())return;
    std::ofstream out(displayFile,std::ios::trunc);
    const int icons=buttonIconsChoice();
    out<<"# widescreen_style: full (16:9 shows more at the sides, true proportions) or stretched (as the PS2's own 16:9 on a\n"
         "# TV or PCSX2: the game's zoom-out, its 4:3 picture stretched to 16:9). Used while Widescreen is on.\n"
         "widescreen_style = "<<(widescreenStretched()?"stretched":"full")<<"\n"
         "# button_icons: auto (as the controller in use: an Xbox pad shows Xbox buttons), playstation or xbox.\n"
         "button_icons = "<<(icons==1?"playstation":icons==2?"xbox":"auto")<<"\n"
         "# game_rate: the game's own updates a second, 60 (the PS2's) or 120.\n"
         "game_rate = "<<gameRate()<<"\n"
         "# stick_dead_zone: how far a stick moves before it counts, game (the PS2's 25%) or a percent, 0 to 20.\n"
         "stick_dead_zone = "<<(stickDeadZone()==kStickDeadZoneGame?std::string("game"):std::to_string(stickDeadZone()))<<"\n";
}
void setWidescreenStretched(bool on){stretched.store(on,std::memory_order_relaxed);saveDisplaySettings();}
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
