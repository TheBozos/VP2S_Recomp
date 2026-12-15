#pragma once
// The sticks' dead zone (issue #18). The game reads its sticks through 11FA00 (main), which drops the first 32 of each
// axis's 128 (byte +2A6 of the pad object per port, set to 0x20 at 1201d0) and gives the rest: 25% of the stick's
// travel ignored, on a PS2 pad's drift. The engine drops a further 10% (bozo::app::input::stickDeadZone). The player
// picks one dead zone for both (display.ini stick_dead_zone, F2 > Game): Game keeps the PS2's 25% (the game's own
// code, the engine's 10%); a smaller one sets the engine's, and 11FA00 runs natively with it, spreading the rest so
// a stick pushed all the way gives what it gave.
#include "bozo/context.h"
#include <cstdint>
namespace vp2s {
constexpr int kStickDeadZoneGame=-1;
int stickDeadZone();               // percent of the stick's travel, or kStickDeadZoneGame
void setStickDeadZone(int percent);   // kStickDeadZoneGame or 0..20
void installStickDeadZone(Runtime &rt);
// The engine's own dead zone, told each change (the window: bozo::app::input::setStickDeadZone).
void setEngineStickDeadZone(void (*hook)(float));
// One axis as 11FA00 gives it: `raw` the pad byte (0x80 the centre), `centre` the port's trim (+2EC), `gameZone` its
// dead zone (+2A6), `limit` its clamp (+29E), `zone` the dead zone used (in the game's 128ths).
int32_t stickAxis(uint8_t raw,int8_t centre,unsigned gameZone,unsigned limit,unsigned zone);
}
