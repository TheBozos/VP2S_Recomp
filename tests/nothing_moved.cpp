// For the checks that link port code reading game data through decomp/guest_bytes.h but no game: no heap object is ever
// moved there, so every range is in guest RAM (decomp/objects.cpp answers this in the game).
#include "decomp/moved.h"

namespace vp2s::decomp::moved {
uint8_t *objectRange(uint32_t,uint32_t){return nullptr;}
}
