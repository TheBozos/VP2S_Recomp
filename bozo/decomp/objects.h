// The heap objects moved out of guest RAM (objects.cpp), as moved.cpp uses them. The look-up is in moved.h.
#pragma once

#include <cstdint>

struct Runtime;
struct R5900Context;

namespace vp2s::decomp::moved {

void installObjects(Runtime &rt,bool on);   // binds the state part too: before the records' own
void takeObjects();                         // at the frame's pass: the objects allocated since, constructed by now
void objectsInPlace(bool in);               // every object's bytes at its home (a dump, a hash) / poisoned again
void objectsSummary();
// Moved blocks a kernel call is given go back to RAM: its pointers are in a0 / a1 (a semaphore, a thread, a status); the other registers hold leftovers.
void libraryGiven();                        // what the library call is given has been looked at
void kernelArguments(const R5900Context *ctx,uint32_t target);
// Debug (home_guard.cpp, VP2S_DECOMP_HOME_GUARD): objects.cpp opens a range's pages before it touches homes, closes them after.
void homeGuardInstall(uint8_t *ram);
void homeGuardOpen(uint32_t a,uint32_t n);
void homeGuardClose(uint32_t a,uint32_t n);
void codeLoaded();                          // new code is in place: the fixed data of what lay there goes back to RAM (code is read there)
void refreshAny();                          // moved.h g_any: a record or an object is out

}  // namespace vp2s::decomp::moved
namespace vp2s::decomp {
// One of the game's VU0 programs, by where it begins (tools/vp2_vu0_programs.py, from the disc); false: none known.
bool vu0Program(R5900Context *ctx,uint32_t entry);
}
