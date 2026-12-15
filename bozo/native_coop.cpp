#include "native_coop.h"
#include "native_env.h"
#if __has_include("bozo/net/rules.h")
#include "bozo/net/rules.h"
#define VP2S_HAS_NETPLAY 1
#endif
#include <atomic>
#include <cstdlib>
#include <cstring>
namespace vp2s {
namespace coop {
namespace {
std::atomic<Runtime *> memory{nullptr};
bool word(Runtime *rt,uint32_t at,uint32_t &v){
    const auto *p=rt->memory.hostPointer(at,4);if(!p || at<0x100000 || at>0x1fffffc)return false;std::memcpy(&v,p,4);return true;}
// The scene's running battle (class 16f7a0, found in the scene's +c000..+d800 like the cheats do), 0 outside battle.
uint32_t battle(Runtime *rt){
    uint32_t scene,object,vtable;if(!word(rt,0x1d366c,scene) || scene<0x100000 || scene>=0x2000000)return 0;
    for(uint32_t at=scene+0xc000;at<scene+0xd800;at+=4)
        if(word(rt,at,object) && object>=0x100000 && object<0x2000000 && word(rt,object,vtable) && vtable==0x16f7a0)return object;
    return 0;
}
}
std::array<uint8_t,4> partyOwners(int players){
    switch(players){
    case 2:return {0,0,1,1};
    case 3:return {0,0,1,2};
    case 4:return {0,1,2,3};
    default:return {0,0,0,0};
    }
}
int players(){
    static const int forced=[]{const char *v=VP2S_ENV("VP2S_COOP_PLAYERS");return v?std::atoi(v):0;}();
    if(forced>=1 && forced<=4)return forced;
#ifdef VP2S_HAS_NETPLAY
    return bozo::net::live()?2:1;
#else
    return 1;
#endif
}
void bind(Runtime *rt){memory.store(rt);}
std::array<uint16_t,4> ownedButtons(){
    std::array<uint16_t,4> owned{};
    const int n=players();Runtime *rt=memory.load();
    if(n<2 || !rt)return owned;   // one player: the game as it is
    const uint32_t b=battle(rt);if(!b)return owned;
    const auto owners=partyOwners(n);
    for(uint32_t i=0;i<4;++i){
        uint32_t unit;if(!word(rt,b+kBattlePartyUnits+4*i,unit) || unit<0x100000 || unit>=0x2000000)continue;
        const auto *at=rt->memory.hostPointer(unit+kUnitButtons,2);if(!at)continue;
        uint16_t buttons;std::memcpy(&buttons,at,2);
        owned[owners[i]]|=uint16_t((buttons^kUnitButtonsKey)&0xf000);   // one face button per unit
    }
    owned[0]=0;   // the host's own buttons stay as they are
    return owned;
}
}
}
