#pragma once
#include "bozo/runtime.h"
#include <cstdint>
#include <optional>
namespace vp2s {
// The game's code checks (mod028, after a battle's victory): CRC-32 (MSB first, one of three polynomials picked at
// random from a table) over a block given by a header (data +4, length +8), a bit at a time, yielding to the other
// threads (SignalSema + WaitSema) every 0x12001 bytes; the result is compared with the header's value for that
// polynomial. Run as compiled they took 74 + 112 ms in the two frames after the battle (user: "fps drops").
// Native sites at each loop's head (4319a0 / 431b58 poly at SP+b0 / SP+a0; 3ad560 poly in s3) take the bytes up to the
// next yield, but one, with a table: the loop then does that byte, its yield and its end test as compiled, with the
// registers as the loop would leave them. Observes (the head instruction runs as compiled).
std::optional<bool> nativeCodeCheckInstruction(R5900Context *,Runtime *,uint32_t pc);
// One byte at a time as the game's loop does (for the test).
uint32_t codeCheckCrcBits(uint32_t state,uint32_t poly,const uint8_t *bytes,size_t count);
}
