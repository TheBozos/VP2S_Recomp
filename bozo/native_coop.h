#pragma once
#include "bozo/runtime.h"
#include "bozo/libs/pad.h"
#include <array>
#include <cstdint>
// Online co-op (docs/COOP_DESIGN.md). Every player runs the game (BozoEngine's lockstep netplay, only the pads on the
// wire); this file decides, the same way on every machine, which player's buttons drive which battle character.
//
// In battle each party unit attacks on its own face button (unit+0xe0, halfword XOR 0x3e7f: □ 0x8000, × 0x4000,
// △ 0x1000, ○ 0x2000), read from the game's pad 0. The game's pad 0 is composed here: the host's pad without the
// buttons of the guests' characters, plus each guest's presses of their own characters' buttons. So a guest's press is
// exactly the host's press of that button would have been (verified: identical battle results), and the host's press
// of a guest's button does nothing. Outside battle pad 0 is the host's alone.
//
// (unit+0x351 & 3 is read as a pad index by the attack checks at mod028 39f840/39fcc8/39fff8, but a unit set to pad 1
// never attacks: the byte means more than that. Not used.)
namespace vp2s {
namespace coop {
constexpr uint32_t kUnitButtons=0xe0,kUnitButtonsKey=0x3e7f;
constexpr uint32_t kBattlePartyUnits=0x34;   // the battle's four party units, formation order (+0x44.. are enemies)
// The player (0 host, 1-3 guests) who owns each party slot, by player count (user 2026-12-15: formation order; 2 players:
// host 1-2, guest 3-4; 3: host 1-2, guests 3 and 4; 4: one each).
std::array<uint8_t,4> partyOwners(int players);
// Players in the session: 1 outside one. Tests without a network: VP2S_COOP_PLAYERS=2..4 with --pad-script2 (player 2).
int players();
// The game's EE memory (the game's thread reads it when the bridge samples pad 0).
void bind(Runtime *rt);
// The face buttons each player owns in the running battle (PadButton bits; all zero outside battle or alone). Read live
// from guest RAM, so it is the same on every machine at the same point of the same frame (nothing kept between frames).
std::array<uint16_t,4> ownedButtons();
// The game's pad 0 from every player's pad (`read(player, state)`): see the comment above.
template<class Read> void composeHostPad(bozo::libs::PadInputState &host,Read &&read){
    const auto owned=ownedButtons();
    uint16_t guests=0;for(int p=1;p<4;++p)guests|=owned[p];
    if(!guests)return;
    host.buttons&=uint16_t(~guests);
    for(unsigned k=0;k<12;++k)if(guests&bozo::libs::kPadPressureOrder[k])host.pressure[k]=0;
    for(int p=1;p<4;++p){
        if(!owned[p])continue;
        bozo::libs::PadInputState guest;read(p,guest);
        host.buttons|=uint16_t(guest.buttons&owned[p]);
        for(unsigned k=0;k<12;++k)if(owned[p]&bozo::libs::kPadPressureOrder[k])host.pressure[k]=guest.pressure[k];
    }
}
}
}
