#include "native_widescreen.h"
#include "native_ui_anchor.h"
#include "native_reflections.h"
#include "native_sticks.h"
#include "native_pad_icons.h"
#include "native_frame.h"
#include "native_picture_effects.h"
#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <map>
#include <optional>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <string>
#include <utility>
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
        else if(key=="floor_reflections")setFloorReflections(value=="on");
        else if(key=="ambient_occlusion")setAmbientOcclusion(value=="on");
        else if(key=="stick_dead_zone")setStickDeadZone(value=="game"?kStickDeadZoneGame:std::atoi(value.c_str()));
        else if(key=="glow")setGlow(value=="off"?0:value=="half"?50:100);
        else if(key=="soft_focus")setSoftFocus(value!="off");
        else if(key=="stick_range")setStickRange(value.empty()?100:std::atoi(value.c_str()));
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
         "# floor_reflections: on (smooth stone and wooden floors and some waters mirror what stands on them) or off (as on the PS2).\n"
         "floor_reflections = "<<(floorReflections()?"on":"off")<<"\n"
         "# ambient_occlusion: on (corners, and what is under or behind things, are a little darker) or off (as on the PS2).\n"
         "ambient_occlusion = "<<(ambientOcclusion()?"on":"off")<<"\n"
         "# stick_dead_zone: how far a stick moves before it counts, game (the PS2's 25%) or a percent, 0 to 20.\n"
         "stick_dead_zone = "<<(stickDeadZone()==kStickDeadZoneGame?std::string("game"):std::to_string(stickDeadZone()))<<"\n"
         "# stick_range: the percent of its travel at which a stick counts as pushed all the way, 50 to 100.\n"
         "stick_range = "<<stickRange()<<"\n"
         "# glow: the game's halo around bright things, normal (the PS2's), half or off.\n"
         "glow = "<<(glow()==0?"off":glow()<100?"half":"normal")<<"\n"
         "# soft_focus: the blur some places lay over the whole picture, on (the PS2's) or off.\n"
         "soft_focus = "<<(softFocusOn()?"on":"off")<<"\n";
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
namespace {
// A camera seen, with its class pointer at the time: the game frees cameras (each battle's, a cutscene's) and puts other
// things in their place, where the old shape can still lie about. The number alone once marked a freed camera as changed,
// a byte in the middle of a battle's effect script (battle 0xa7 with Widescreen: a jump to 0).
struct ShapeCamera{uint32_t type=0;bool title=false;};
std::set<uint32_t> usedCameras;               // since the last update: alive
std::map<uint32_t,ShapeCamera> shapeCameras;  // all seen: for a change of screen size only
std::map<uint32_t,ShapeCamera> tallCameras;   // those whose 16:9 shape was taken away; title: their 16:9 lens too
// The title's 16:9 cameras (mod002 360f9c, 3610a0, 3611a4) also take a 105 degree lens for the 4:3 one's 90: its picture
// keeps its height and gets narrower instead. The lens goes with the shape.
constexpr uint32_t kTitleLens=0x3fc90fdb,kWideTitleLens=0x3fea9280;
constexpr uint32_t kFieldCameraPointer=0x1ca090,kFrameTargetPointer=0x35de60;
template<class T>std::optional<T> guest(Runtime *rt,uint32_t at){
    if(at<0x100000 || at>0x2000000-sizeof(T) || (at&(sizeof(T)-1)))return std::nullopt;
    const auto *p=rt->memory.hostPointer(at,sizeof(T));if(!p)return std::nullopt;T v;std::memcpy(&v,p,sizeof(T));return v;
}
}
// Called where the game works out a camera's planes, which it does in the update that changes the camera (its shape too).
void noteShapeCamera(uint32_t camera){usedCameras.insert(camera);}
void updateCameraShapes(Runtime *rt,uint64_t frame){
    static std::optional<bool> was;static uint64_t last=0;
    const auto used=std::exchange(usedCameras,{});
    const auto flag=gameWidescreenFlag(rt);if(!flag)return;
    const bool tall=*flag && !widescreenRequested();   // the game's 16:9, shown stretched
    // A change of mode, or another moment loaded: the field camera may hold the other mode's shape.
    const bool changed=was!=tall || frame!=last+1;was=tall;last=frame;
    const auto target=guest<uint32_t>(rt,kFrameTargetPointer);if(!target)return;
    const auto width=guest<int16_t>(rt,*target+0x3c6c),height=guest<int16_t>(rt,*target+0x3c6e);
    if(!width || !height || *width<64 || *width>2048 || *height<64 || *height>2048)return;
    const float standard=15.f/14*4/3*float(*height)/float(*width),wide=standard*4/3;
    const auto set=[&](uint32_t camera,float from,float to){
        const auto shape=guest<float>(rt,camera+0x238);if(!shape || std::fabs(*shape-from)>from*2e-4f)return false;
        auto *dirty=rt->memory.hostPointer(camera+0x44a,1);auto *at=rt->memory.hostPointer(camera+0x238,4);if(!dirty || !at)return false;
        std::memcpy(at,&to,4);*dirty=1;return true;};
    const auto lens=[&](uint32_t camera,uint32_t from,uint32_t to){
        auto *at=rt->memory.hostPointer(camera+0x224,4);uint32_t now=0;if(at)std::memcpy(&now,at,4);
        if(!at || now!=from)return false;std::memcpy(at,&to,4);return true;};
    const auto field=guest<uint32_t>(rt,kFieldCameraPointer);
    const auto see=[&](uint32_t camera){if(const auto type=guest<uint32_t>(rt,camera);type && *type)shapeCameras[camera].type=*type;};
    if(shapeCameras.size()>256)shapeCameras.clear();
    for(const auto camera:used)see(camera);
    if(field && *field)see(*field);
    std::erase_if(shapeCameras,[&](const auto &seen){return guest<uint32_t>(rt,seen.first)!=seen.second.type;});
    if(!tall){
        const auto standardShape=[&](uint32_t camera,const ShapeCamera &seen){
            if(set(camera,wide,standard))tallCameras[camera]={seen.type,lens(camera,kWideTitleLens,kTitleLens)};};
        if(changed)for(const auto &[camera,seen]:shapeCameras)standardShape(camera,seen);
        else for(const auto &[camera,seen]:shapeCameras)if(used.contains(camera) || (field && camera==*field))standardShape(camera,seen);
        return;}
    if(changed && field && shapeCameras.contains(*field))tallCameras.try_emplace(*field,shapeCameras[*field]);
    for(const auto &[camera,seen]:tallCameras)
        if(guest<uint32_t>(rt,camera)==seen.type && set(camera,standard,wide) && seen.title)lens(camera,kTitleLens,kWideTitleLens);
    tallCameras.clear();
}
namespace {
// The game's other reads of its answer that make things narrower or taller for a television to stretch (camera shapes,
// name plates, map markers, pictures, the menu's and the battle's portraits): tools/vp2_bozo_kernel.py SCREEN_SITES.
// Each is dsrl32 rd, rt, 31.
struct ShapeSite{uint32_t pc,word;};
constexpr ShapeSite kShapeSites[]={
    {0x360f90,0x00031ffe},{0x361094,0x000427fe},{0x361198,0x00031ffe},{0x36ec94,0x000427fe},{0x373a34,0x000217fe},
    {0x3742f0,0x000427fe},{0x37ab10,0x00031ffe},{0x37b210,0x000217fe},{0x37bc30,0x000427fe},{0x42e860,0x000217fe},
    {0x448cfc,0x000217fe},{0x45cbd8,0x000217fe},{0x465600,0x000217fe},{0x465d6c,0x000217fe},{0x4660cc,0x00031ffe},
    {0x4666b0,0x000217fe},{0x479e98,0x000217fe},{0x4a368c,0x000217fe},{0x4918f4,0x000217fe},{0x492428,0x00031ffe},{0x388a8c,0x000217fe},
    {0x44ecc4,0x000217fe},{0x4bd95c,0x000217fe}};
// The battle's pieces placed on the scene (uiSceneClass) are drawn up to the sides of the 4:3 picture only: the marker
// over the target (386b10) hidden past +-316 and held within +-276 of the centre, the arrow at the leader's feet (384630)
// past +-288, the damage numbers (501820, 501b80) past +-316. Each site is lui rt, the limit's upper half; Widescreen
// shows 96 more on each side (288 x kWideFactor - 288).
struct SideSite{uint32_t pc,word;uint16_t wide;};
constexpr SideSite kSideSites[]={
    {0x387390,0x3c03439e,0x43ce},{0x3873a4,0x3c03c39e,0xc3ce},{0x3873e8,0x3c03438a,0x43ba},{0x387408,0x3c03c38a,0xc3ba},
    {0x384cb0,0x3c044390,0x43c0},{0x384ce4,0x3c04c390,0xc3c0},
    {0x501a7c,0x3c03c39e,0xc3ce},{0x501a90,0x3c03439e,0x43ce},{0x501cb0,0x3c02c39e,0xc3ce},{0x501cc4,0x3c02439e,0x43ce}};
}
// Cutscene zooms (field manager +c8): the game's, and the one Widescreen shows the whole height with (379834).
constexpr uint32_t kSceneZoom=0x3f4ccccd,kWideSceneZoom=0x3f888889;
constexpr float kWideAnswerZoom=0.814815f;   // 379844..37984c: the zoom of the game's own 16:9 answer
static uint32_t wideSceneCamera=0;           // the field camera while it holds kWideSceneZoom
static void scenePlace(Runtime *rt,uint32_t at,float down){
    const auto x=guest<float>(rt,at),y=guest<float>(rt,at+4);if(widescreenRequested() && x && y)uiAnchors().scenePoint(*x,*y+down);}
bool nativeWidescreenInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(const auto *site=std::ranges::find(kShapeSites,pc,&ShapeSite::pc);site!=std::end(kShapeSites)){
        const auto word=guest<uint32_t>(rt,pc);if(!word || *word!=site->word)return false;   // another overlay's code
        const unsigned rt_=(site->word>>16)&31,rd=(site->word>>11)&31;
        // The movies (3742f0, 42e860) and the opening's credits (373a34) keep the game's answer: 16:9 pictures, shown as such.
        const bool movie=pc==0x3742f0 || pc==0x42e860 || pc==0x373a34;
        c->r[rd].ud[0]=widescreenRequested() && !movie?0:c->r[rt_].ud[0]>>63;
        // The world map (mod010) writes a name at a town's place: sp+1e0 is that place from the frame's centre, 16 rows up.
        if(pc==0x4918f4)scenePlace(rt,c->r[29].uw[0]+0x1e0,16);
        return true;}
    if(const auto *site=std::ranges::find(kSideSites,pc,&SideSite::pc);site!=std::end(kSideSites)){
        const auto word=guest<uint32_t>(rt,pc);if(!word || *word!=site->word)return false;
        const uint32_t high=widescreenRequested()?site->wide:site->word&0xffff;
        c->r[(site->word>>16)&31].ud[0]=uint64_t(int64_t(int32_t(high<<16)));return true;}
    // The map's other names (mod010 492380): their place, moved to its side of the town. The site is lui v0, 43a0.
    if(pc==0x492620){const auto word=guest<uint32_t>(rt,pc);if(!word || *word!=0x3c0243a0)return false;
        scenePlace(rt,c->r[29].uw[0]+0x170,0);c->r[2].ud[0]=0x43a00000;return true;}
    // 379834 dsrl32 v1, v1, 31 (the answer's bit, shifted up by 379830): 0 takes the 4:3 zoom (+c8) at 379838.
    // The depth of field takes the camera's zoom (+230, its focal length) as its lens: 20a0a0 lwc1 f6, 0x230(s2). A cutscene
    // shown whole at kWideSceneZoom would get a longer lens than the game's own 16:9 (0.8148, 379844), so more blur and a
    // thinner sharp range: Alicia's face blurred by the water in Solde (issue #29). The lens stays the game's.
    if(pc==0x20a0a0){
        const auto word=guest<uint32_t>(rt,pc);if(!word || *word!=0xc6460230)return false;
        const uint32_t camera=c->r[18].uw[0];const auto focal=guest<float>(rt,camera+0x230);if(!focal)return false;
        const float lens=widescreenRequested() && camera==wideSceneCamera?*focal*(kWideAnswerZoom/std::bit_cast<float>(kWideSceneZoom)):*focal;
        std::memcpy(&c->fu[6],&lens,4);return true;}
    if(pc!=0x379834)return false;
    // Cutscenes (+c8 is 0.8, 37a690) are framed for 16:9: a 4:3 screen shows them between black bars at 0.8, 16:9 the whole
    // height at 0.8 with the 4/3 taller shape. With the 4:3 shape that height is 0.8 * 4/3 (updateCameraShapes).
    if(auto *zoom=rt?rt->memory.hostPointer(c->r[19].uw[0]+0xc8,4):nullptr){uint32_t now;std::memcpy(&now,zoom,4);
        if(const auto want=widescreenRequested()?kWideSceneZoom:kSceneZoom;now==kSceneZoom || now==kWideSceneZoom){
            if(now!=want)std::memcpy(zoom,&want,4);
            wideSceneCamera=want==kWideSceneZoom?c->r[16].uw[0]:0;}
        else wideSceneCamera=0;}
    // The site replaces the shift (the branch after it stays compiled).
    c->r[3].ud[0]=widescreenRequested()?0:c->r[3].ud[0]>>63;
    return true;
}
}
