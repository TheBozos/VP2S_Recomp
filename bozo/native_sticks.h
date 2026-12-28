#pragma once
// The sticks' dead zone (issue #18). The game reads its sticks through 11FA00 (main), which drops the first 32 of each
// axis's 128 (byte +2A6 of the pad object per port, set to 0x20 at 1201d0) and gives the rest: 25% of the stick's
// travel ignored, on a PS2 pad's drift. The engine drops a further 10% (bozo::app::input::stickDeadZone). The player
// picks one dead zone for both (display.ini stick_dead_zone, F2 > Game): Game keeps the PS2's 25% (the game's own
// code, the engine's 10%); a smaller one sets the engine's, and 11FA00 runs natively with it, spreading the rest so
// a stick pushed all the way gives what it gave.
#include "bozo/context.h"
#include "bozo/libs/pad.h"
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
// The sticks' range (issue #32; display.ini stick_range, F2 > Game): the percent of its travel at which a stick counts
// as pushed all the way, 100 (as it is) down to 50. In the field Alicia runs only past 92 of 128 (72%); from 56 she
// turns and creeps, while a jump carries her and a battle already walks at full speed (measured at 80). A worn stick, a handheld's or
// one Steam Input shortens stays below that. The PS2's own stick reached its end well before that point.
int stickRange();
void setStickRange(int percent);
// One stick (0x80 the centre) with that range: both axes by the same factor, so its direction is kept.
void rangedStick(uint8_t &x,uint8_t &y,int percent);
// The player's own devices with the range applied. The furthest push of player 1's left stick goes in the log, each 10%
// further one once: a report about walking shows how far the stick reached.
class RangedPads final:public bozo::libs::PadInput{
public:
    explicit RangedPads(bozo::libs::PadInput &devices):devices_(devices){}
    void read(uint32_t frame,int player,bozo::libs::PadInputState &out) override;
    void rumble(int player,bool weak,uint8_t strong) override{devices_.rumble(player,weak,strong);}
private:
    bozo::libs::PadInput &devices_;int reached_=0;
};
}
