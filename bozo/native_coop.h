#pragma once
#include "bozo/runtime.h"
#include "bozo/libs/pad.h"
#include <array>
#include <optional>
#include <functional>
#include <string>
#include <vector>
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
// The player (0 host, 1-3 guests) who owns each party slot, by player count and party size (user 2026-12-15: formation
// order; 2 players: host 1-2, guest 3-4; 3: host 1-2, guests 3 and 4; 4: one each. 2026-12-16: a smaller party gives
// each guest one character from its end, the host keeping the first: 2 members with 2 players = host 1, guest 2).
std::array<uint8_t,4> partyOwners(int players,int members);
// Players in the session: 1 outside one. Tests without a network: VP2S_COOP_PLAYERS=2..4 with --pad-script2 (player 2).
int players();
// The pad slot (0-3) of player `index` (0 the first, players()-1 the last): the session's slots in order, so a guest who
// left from the middle (slots 0, 2, 3 left) shifts the later ones down at the new epoch, the same on every machine.
// Outside a session the index itself.
int slotOf(int index);
// The game's EE memory (the game's thread reads it when the bridge samples pad 0).
void bind(Runtime *rt);
// The face buttons each player owns in the running battle (PadButton bits; all zero outside battle or alone). Read live
// from guest RAM, so it is the same on every machine at the same point of the same frame (nothing kept between frames).
std::array<uint16_t,4> ownedButtons();
// The player (0-3) who drives the battle unit on each face button, as the PS2 pad's bits: [0] triangle (0x1000),
// [1] circle (0x2000), [2] cross (0x4000), [3] square (0x8000); -1 for a button no unit has, or every -1 outside a
// battle or alone. For the on-screen player tags beside the battle HUD's button discs (drawn only, no game state).
std::array<int8_t,4> buttonPlayers();
// Battle movement (user 2026-12-16: "own stick moves own"): each guest's left stick walks their own characters, as the
// leader's stick walks the leader (the game's stick step 39b400(control, unit), called for the leader only at 3a7448;
// at its entry it runs first for each guest unit with that guest's stick). The host's stick walks the leader; the others follow it as before when their stick is idle.
constexpr uint32_t kMoveSite=0x39b400;
constexpr uint32_t kFollowSite=0x41e344;   // 41e330's `move s0, a1` (a battle unit's new state)
constexpr uint32_t kHideSite=0x489390;     // 489380's `move s1, a0` (a battle unit's setVisible(unit, on), vt+38)
constexpr uint32_t kFadeSite=0x48934c;     // 489340's `lwc1 f1, c(a1)` (a battle unit's colour alpha)
std::optional<bool> nativeMoveInstruction(R5900Context *c,Runtime *rt,uint32_t pc);
// The cull pass keeps a partly visible object drawn in a co-op session (guests look elsewhere; native_coop_move.cpp).
std::optional<bool> nativeKeepInstruction(R5900Context *c,Runtime *rt,uint32_t pc);
// Each player's pad of the running frame, by slot (main.cpp: the lockstep's input at the Libraries' framesEnded).
void setPadReader(std::function<void(int slot,bozo::libs::PadInputState &)> read);
// Menus (user 2026-12-15: "each player edits their own party members"; one menu at a time, shown on every screen).
// Any player opens the camp menu with their own SELECT on the field; while the camp runs, only the opener's pad drives
// it (the game's pad 0 is the opener's). Kept in the world (native_world.h, part "coop"), so every machine agrees; a
// state from before the world section had it in guest RAM at kMenuBase (taken from there when such a state loads).
constexpr uint32_t kMenuBase=0x84080,kMenuMagic=0x554e454d;   // "MENU"
// The camp's mode dispatch (every frame while the camp menu is open, on every machine).
void campRunning(Runtime *rt,uint32_t campObject);
// The camp object open now (0: none), as of the last frame.
uint32_t openCamp(Runtime *rt);
// The player whose pad drives the open camp menu (0: the host, or no menu).
int menuOwner(Runtime *rt);
// Pad 0's composition outside battle: the camp's opener, SELECT from any player on the field. True when it decided pad 0.
bool composeMenuPad(bozo::libs::PadInputState &host,const std::function<void(int,bozo::libs::PadInputState &)> &read,uint32_t frame);
// The game's pad 0 from every player's pad (`read(player, state)`): see the comment above.
template<class Read> void composeHostPad(bozo::libs::PadInputState &host,Read &&readSlot,uint32_t frame){
    const auto read=[&](int player,bozo::libs::PadInputState &out){readSlot(slotOf(player),out);};
    if(players()>1 && slotOf(0)!=0)read(0,host);   // the first player sits on another slot: pad 0 is theirs
    if(composeMenuPad(host,read,frame))return;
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
namespace vp2s {
namespace coop {
// Field ghosts (milestone 2). On the field the host plays; each guest is a ghost that flies freely through the host's map
// (left stick: across and along the camera's view; R1 / L1: up and down), drawn as their first character's portrait,
// half transparent. The ghosts live in the world (native_world.h, part "coop"), so they are in save states, in the
// session's hashes and in the state a joining guest receives; states from before the world section had them in guest
// RAM at kGhostBase.
constexpr uint32_t kGhostBase=0x84000,kGhostMagic=0x54534847;   // "GHST"
constexpr uint32_t kGhostLeader=0x48e048;   // [[kGhostLeader] + 0x18]: the field leader, position +a0 / +a4 / +a8
constexpr uint32_t kFieldCamera=0x1ca090;   // the field camera object; its view matrix at +2f0 (row-major)
constexpr float kGhostHalfSize=40.f;   // view-space half size of a ghost's portrait
// The runtime bind() was given (null before).
Runtime *boundRuntime();
// Registers the co-op world part ("coop": the ghosts and the camp opener; native_world.h). Called once before the
// world section is used (main.cpp; explicit, so a program that links this file only for other reasons has it too).
void addWorldPart();
struct Ghost { int player=0; float x=0,y=0,z=0; uint16_t portrait=0; };
// One frame of the ghosts, at the frame's end (every machine at the same frame): `read(player, state)` gives that
// frame's pad of each guest. Outside a session (or alone) the area is cleared and nothing else happens.
// The map's collision as one vertical column at a point: the heights of every surface it crosses, their count as the
// result (0: no floor there, outside the map or a building; -1: no collision loaded, nothing to keep to). A ghost stays
// over floor, between kGhostLow and kGhostHigh above it (user 2026-12-16: "keep it in the map").
using Column=std::function<int(const float (&at)[3],float *heights,int max)>;
template<class Read> void stepGhosts(Runtime *rt,Read &&read,const Column &column={});
void stepGhostsWith(Runtime *rt,const bozo::libs::PadInputState (&pads)[4],const Column &column={});
// The ghosts to draw now (none in battle, without a leader or alone).
std::vector<Ghost> ghosts(Runtime *rt);
// The portrait (FIS 0x30327076 index) of the player's first character, 0 when unknown (every party character has one).
uint16_t portraitOf(Runtime *rt,int player);
// Each guest's camera follows their own ghost (user 2026-12-16: "a ghost can fly around, and his camera follows it"):
// the host's field camera moved by (ghost - leader), the host's orientation kept. Only the drawing changes on that
// machine; what the game computes from its camera must stay the same everywhere, so the culling frustum (camera +460 /
// +500, native_frustum.cpp) is widened on every machine to hold every ghost's camera too (ghostOffsets).
// This machine's player index (0 the first player, the host usually; see slotOf), 0 outside a session
// (VP2S_COOP_LOCAL=n for tests without a network).
int localPlayer();
// The name player `index` chose (F2 > Online co-op), "" for none: for labels only (drawing), never for the game.
std::string playerName(int index);
// The world offsets (ghost - leader) of every ghost now: the same on every machine. Empty when there are none.
std::vector<std::array<float,3>> ghostOffsets(Runtime *rt);
// This machine's camera offset (its own ghost - leader); false on the host or without a ghost.
bool viewOffset(Runtime *rt,float (&offset)[3]);
// In battle, a guest's view (row-major, p' = M p) carried along with their own characters (the game's shot of the leader,
// moved by the centre of their characters - the leader), while the camera follows the leader (eased; the game's other
// shots stay). False: unchanged.
bool battleView(Runtime *rt,float (&view)[16]);
// A guest's battle stick (x right, y down) turned as their camera is turned from the game's (follow shot only).
std::optional<std::array<float,2>> battleStick(Runtime *rt,int player,float x,float y);
// A moment the host may send its state again for a settings change: walking the field, or in a battle. A guest cannot
// load a state during a movie (it plays on alone meanwhile, the host held); movies start from events, not from these.
bool calmMoment(Runtime *rt);
template<class Read> void stepGhosts(Runtime *rt,Read &&read,const Column &column){
    bozo::libs::PadInputState pads[4];
    for(int p=1;p<players() && p<4;++p)read(slotOf(p),pads[p]);
    stepGhostsWith(rt,pads,column);
}
}
}
