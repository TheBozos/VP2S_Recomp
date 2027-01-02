#pragma once
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <string>
// How much of the game's own glow and soft focus the picture gets (F2 > Video, issue #48; saved in display.ini).
// Drawing only: the game's state, save states and co-op do not see them.
namespace vp2s {
// The halos around what is bright (native_dof.cpp, effects A and B), in percent: 100 as the PS2, 50, 0 none.
inline std::atomic<int> glowPercent{[]{const char *v=std::getenv("VP2S_GLOW");return v?std::clamp(std::atoi(v),0,100):100;}()};
// The filter some places lay over the whole picture, blurred copies of itself (native_frame_filter.h).
inline std::atomic<bool> softFocus{[]{const char *v=std::getenv("VP2S_SOFT_FOCUS");return !v || std::string(v)!="0";}()};
inline int glow(){return glowPercent.load(std::memory_order_relaxed);}
inline void setGlow(int percent){glowPercent.store(percent<=0?0:percent<75?50:100,std::memory_order_relaxed);}
inline bool softFocusOn(){return softFocus.load(std::memory_order_relaxed);}
inline void setSoftFocus(bool on){softFocus.store(on,std::memory_order_relaxed);}
}
