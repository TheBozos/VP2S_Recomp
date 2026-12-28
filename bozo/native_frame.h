#pragma once
#include "bozo/context.h"
#include <optional>
namespace vp2s {
bool nativeFrameInput(uint8_t *,R5900Context *,Runtime *,uint32_t pc);
void nativeBattleVsyncs(R5900Context *,Runtime *);
// The game's updates a second: 60 (the PS2's) or 120 (native_frame.cpp). Any thread.
int gameRate();
void setGameRate(int rate);
int runningGameRate();
void installGameRate(Runtime &rt);   // the camp menu's step, to keep menus at 60   // the rate this frame: gameRate() while the player is in control, else 60
// At 120: the per-update frame count halved at its native sites (mod003 +A0 loads, mod027 36ca38).
std::optional<bool> nativeGameRateInstruction(R5900Context *ctx,Runtime *rt,uint32_t pc);
// Cloth and hair between two calculations: called where the update list's entry returns (mod001 2bf058).
void nativeClothDone(R5900Context *ctx,Runtime *rt);
}
