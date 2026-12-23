// The game state the port owns outside guest RAM (docs/DECOMP_PLAN.md): the decompilation track moves game state out of
// the 32 MB EE RAM image into native C++ structures, one subsystem at a time. What moves lands here, as a "world part":
// deterministic state that every machine of a co-op session must hold alike.
//
// The world is one save-state section ("vp2s-world", optional: a state written before it loads, and each part's
// `absent` takes the part from where an older state kept it, usually guest RAM). Because it is a state section:
//   - save states and the state a joining co-op guest receives carry it, as they carry RAM;
//   - the lockstep compares it on every machine as well as RAM (NetplayOptions::hashSections names it);
//   - the RAM-hash bench reads its hash beside the RAM's (VP2S_BOZO_END_RAM also prints "[vp2s:world] hash=").
// Rules for a part: no pointers into the host, no host clock, no per-machine settings (those are presentation: they
// stay out of the world); the same frames with the same pads give the same bytes on every machine. Each part is its own
// nested section, read only when present, so parts can be added later without breaking older states.
#pragma once

#include "bozo/state.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct Runtime;

namespace vp2s::world {

constexpr const char *kSection="vp2s-world";
// The parts that hold guest memory itself (Part::memory): a section of their own, before the port's other ones, whose
// owners read that memory as they load.
constexpr const char *kMemorySection="vp2s-moved";

struct Part {
    std::string name;
    std::function<void(bozo::state::Archive &)> serialize;   // both ways, fixed field order
    std::function<void(Runtime *)> absent;                   // an older state without this part: take it from there
    bool memory=false;                                       // in kMemorySection
};
// Registered once at start-up (static initialisers of the owners), in a fixed order: the order is the section's layout.
void add(Part part);
// The state section for host.native.stateSections() (loads and saves every part; absent: each part's absent).
bozo::state::Section section(Runtime *rt);
bozo::state::Section memorySection(Runtime *rt);   // to be added before every other section of the port
// The world's bytes as a save state writes them, and their hash (the bench, tests).
std::vector<uint8_t> bytes();
uint64_t hash();

}
