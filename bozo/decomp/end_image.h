#pragma once
// The end-of-run image the checks compare (moved::writeInPlace): what is done to it once every moved record is at its home.
#include <cstdint>
#include <functional>
namespace vp2s::decomp::moved {
extern std::function<void(uint8_t *)> beforeEndImage;
}
namespace vp2s::decomp {
void sampleKept();   // VP2S_DECOMP_TRACE_KEPT (clean.cpp): at each frame's end
}
