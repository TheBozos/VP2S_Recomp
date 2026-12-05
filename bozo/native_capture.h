#pragma once
#include <string>
namespace vp2s {
void captureNativeFrame(const std::string &path);
// Headless runs with captures: draw the newest published frame in the capture context, so the renderer's blocking depth
// reads (Renderer::setDepthBlocking) take the tiles asked for from it. False with no frame to draw.
bool presentNativeFrameForDepth();
}
