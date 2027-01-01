#pragma once
#include "bozo/libs/pad.h"
#include "bozo/native/compiled_libraries.h"
#include <array>
#include <cstdint>
namespace vp2s {
// DBC's game-owned 128-byte input record. No controller wire commands or device state.
using ControllerRecord=std::array<uint8_t,128>;
void produceControllerRecord(ControllerRecord &record,const bozo::libs::PadInputState &input,
    uint32_t sequence,uint32_t ready,bool pressure,const std::array<uint8_t,4> &capabilities);
class ControllerBridge {
    bozo::libs::Libraries &libraries;
    uint64_t samples=0;
    bool sending=false;   // a DBC send queued its copy and its completion (the semaphore signal) has not run yet
    void initialize(bozo::native::irx::Env &);
    void sample(bozo::native::irx::Env &);
public:
    explicit ControllerBridge(bozo::libs::Libraries &source):libraries(source){}
    void bind(bozo::native::irx::CompiledLibraries &);
    void reset(){samples=0;sending=false;}
    // The state holds the queued completion, so it holds `sending` too: one left on by the run before waited for a completion
    // that was gone, and no input reached the game again, in any state loaded after it. Exactly as saved: a sample that waits
    // to find out comes later than in the run that saved the state (and a co-op guest than in the host's).
    // A state older than this field: no send open, as when a new process loads it.
    bool sendOpen()const{return sending;}
    void stateLoaded(bool open){sending=open;}
    uint64_t sampleCount()const{return samples;}
};
}
