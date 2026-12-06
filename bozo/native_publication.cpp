#include "native_publication.h"
#include "native_env.h"
#include "bozo/render/renderer.h"
#include <cmath>
#include <cstdlib>
namespace vp2s {
void NativeFramePublisher::next(const NativeFrameTarget &target){
    if(!std::isfinite(target.width) || !std::isfinite(target.height) || target.width<1 || target.height<1 || target.width>2048 || target.height>2048)
        throw std::runtime_error("native frame publication dimensions outside bounds");
    auto &renderer=bozo::render::Renderer::instance();renderer.setEnabled(true);renderer.setPresentsAlone(true);
    // The GS's colour arithmetic (truncating bytes): the scene's brightness matches the PS2's (user 2026-11-30: "Round
    // down like GS"). VP2S_BOZO_EXACT_ARITHMETIC=1 shows the exact float result, for comparisons only.
    static const bool exact=VP2S_ENV("VP2S_BOZO_EXACT_ARITHMETIC")!=nullptr;
    renderer.setGsArithmetic(!exact);
    // 0x114550 sets up a target, returns, then scene/UI code draws into it.
    // The next completed wait admits publication before that list is reset.
    if(building)renderer.endFrame();
    bozo::render::Screen screen;screen.width=target.displayWidth();screen.height=target.height;
    screen.originX=2048-target.displayWidth()/2;screen.originY=2048-target.height/2;
    renderer.beginFrame(screen);building=true;
}
}
