#pragma once
#include <atomic>
#include <thread>
#include <x86intrin.h>
namespace vp2s {
// Waits for another of the game's threads, which needs microseconds: it spins and keeps its core. To yield
// (std::this_thread::yield, Sleep(0)) on a PC with other work gives the core to another program for a whole time slice:
// a quarter of a slow frame's time went there. The mesh workers run above normal priority, so they get a core without it.
// After kLongWait (a file being read under a lock) it yields.
template<class Done> void waitBriefly(const Done &done){
    constexpr uint64_t kLongWait=10'000'000;   // ~3 ms of time-stamp counter
    for(const auto start=__rdtsc();!done();){if(__rdtsc()-start<kLongWait)_mm_pause();else std::this_thread::yield();}
}
// A lock for a few instructions, taken by the game thread and the mesh workers together. libwinpthread's mutex puts a
// waiter to sleep in the system at once and wakes it there: in a scene of several characters that was a twentieth of the
// game thread's frame.
class ShortLock {
public:
    void lock(){while(held.exchange(true,std::memory_order_acquire))waitBriefly([&]{return !held.load(std::memory_order_relaxed);});}
    void unlock(){held.store(false,std::memory_order_release);}
private:
    std::atomic<bool> held{false};
};
}
