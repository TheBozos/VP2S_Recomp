#pragma once
#include "bozo/runtime.h"
#include "bozo/state.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace vp2s {
// Debug teleport (--warp). The game changes map with event-script op 0x3a
// (handler 3af3b0): args map, entry, x, y, z, camera (-1), facing in degrees.
// It builds a request (class 1656c0, 443b10) and queues it on the field
// manager (3d6140). A warp makes the next script instruction fetch of any
// running interpreter (class 1620e0, step 3ee150, fetch 3ee288) read one such
// instruction from free low RAM; the game's own handler does the rest.
struct WarpRequest {int32_t map=0,entry=0,x=0,y=0,z=0,camera=-1,facing=0;};
// "map,x,y,z[,facing[,entry]]", or "MAP" alone: that map's most used entry
// point in `table` (tools/vp2_warps.py). Throws on a malformed list or an
// unknown map.
WarpRequest parseWarp(const std::string &text,const std::string &table);
void armNativeWarp(const WarpRequest &request);
bool nativeWarpPending();
// Every row of the warp table (tools/vp2_warps.py), in file order: the map's entry points, most used first.
struct WarpRow {int32_t map=0,entry=0,x=0,y=0,z=0,facing=0,uses=0;};
std::vector<WarpRow> loadWarpTable(const std::string &table);
// The 8 words the interpreter reads: (0x3a << 8) | 7, then the 7 arguments.
std::array<uint32_t,8> warpInstruction(const WarpRequest &request);
// Debug battle launcher (--battle). Battles start with event-script op 0x38
// (handler 3a0b90): arg0 = (stage << 16) | battle id (stage 0: the field's
// default, field manager +ae), arg1 = flags (low 24 bits; 0xff = a formation
// follows inline, as the Lost Forest's map script does) | (byte << 24). The
// game's scripted battles pass 0x01000100. The handler advances the pc itself
// from the count byte of the blob word at the pc, so the injection points the
// pc at the snippet relative to the blob, and that interpreter's next fetch
// gets its own pc back.
struct BattleRequest {uint32_t battle=0,stage=0,flags=0x01000100;};
// "ID[,stage[,flags]]" (decimal or 0x hex). Throws on malformed values or an id
// outside 0..0xfffe (0xffff selects the area table).
BattleRequest parseBattle(const std::string &text);
void armNativeBattle(const BattleRequest &request);
void armCommandLineBattle(const BattleRequest &);   // --battle: the state the run starts from does not drop it
void armedBattleFollowsStates();   // no such state: every one loaded says whether a battle is armed (a co-op guest takes the host's)
bool nativeBattlePending();
// --net-hold with --battle: the battle waits for the online session, so that a guest who comes in after the host's first
// frame does not find it begun (its own order then stayed pending: the co-op tests failed so on a busy PC).
void holdBattleForSession(bool hold);
// The armed battle (not started yet) goes with a save state, and a loaded state replaces this machine's: the state says
// whether its battle already started. So an online guest that loads the host's state starts the battle exactly when the
// host does (both are armed by --battle), never a second time.
void serializeNativeBattle(bozo::state::Archive &archive);
// Arming may come from another thread (the window's F2 panel): the requests are guarded by a lock.
// The words the handler reads: (0x38 << 8) | 2, arg0, arg1; or, for flags whose low byte is 0xff (a field
// encounter's form), (0x38 << 8) | 6 with a one-entry inline formation.
std::vector<uint32_t> battleInstruction(const BattleRequest &request);
// Debug zone teleport (--zone ID). A map script places its walk-in triggers with op 0x3d (handler 3abf70: id,
// x, y, z, width, height, depth, angle, kind, argument, script target) and its "press here" spots with op 0x3c;
// each becomes an object on the field manager's zone list ([48e048] + 2c, a ring through +8). Every frame the
// party member's field update (417380) tests its position (+a0) against them (3ab500 -> 3aa5f0): the zone's
// +20 x y z, +30 depth below y, +40 width, +44 length, +50 rotation, +1c bit 1 enabled, +18 id, +34 target,
// +90 kind. The teleport moves the leader (manager +18) to the zone's centre at the map interpreter's next
// step, so the game's own test fires the zone and its own script runs the event.
void armNativeZone(int32_t id);
// --move X,Y,Z: the same step moves the leader to that field position (to stand next to an object a script placed
// with op 0x10, such as an Einherjar's sword, which the player examines rather than walks into).
void armNativeMove(float x,float y,float z);
bool nativeZonePending();
// Einherjar join (the camp Cheats list's "Add" row, --join ID[,ID...]): the game's own join, script op 0x6c sub-op 17 with
// var0 = 1 (mode 1: this character) and var1 = id - 30, as the story joins Mithra (handler 3c1f00: 3c1d20's level, then
// 3b5d50 creates or rejoins the record). Injected like the battle into the map interpreter's next fetch, followed by
// var0 / var1 restored to the script's own values and the resume tag. Ids 30..69 (the einherjar; tools: past/einherjar).
void armNativeJoin(uint32_t id,bool fromGame=false);   // fromGame: the camp page (every machine alike), allowed online
bool nativeJoinPending();
bool nativeJoinQueued(uint32_t id);   // that id waits for the field
std::vector<uint32_t> joinInstructions(uint32_t id,uint32_t var0,uint32_t var1);
// The same mode-1 join run at once from a game context (the camp menu, where no script interpreter steps: user 2026-12-03,
// "I need to completely leave the menus for the einherjars to be added?"): 3c1d20's level, then 3b5d50(_, id, level) on a
// copy of the context (neither reads the interpreter). nullopt when that field-engine code is not loaded (the caller queues
// armNativeJoin instead), else whether 3b5d50 took the character (false: the roster is full).
std::optional<bool> joinEinherjarNow(R5900Context *,Runtime *,uint32_t id);
std::optional<bool> nativeWarpInstruction(R5900Context *,Runtime *,uint32_t pc);
}
