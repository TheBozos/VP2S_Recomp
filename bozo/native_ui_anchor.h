#pragma once
#include "bozo/render/renderer.h"
#include <array>
#include <utility>
#include <vector>
namespace vp2s {
// Widescreen UI: the game lays its 2D out on its 640-wide frame (centred on 2048). In a wider picture each cluster of
// overlapping pieces (a window and its text, a gauge and its digits) near a side keeps its distance to that side: it
// moves out by the width gained on each side. Anything else (a dialog, a full-screen menu, a marker over a monster)
// stays where the game puts it.
struct UiBox {float x0=1,y0=1,x1=0,y1=0;bool empty()const{return x0>x1;}void add(float x,float y);};
// Where a piece goes: x' = 2048 + (x - 2048) * scale + dx. A piece across the whole frame (a menu's backdrop, a bar
// from edge to edge) is stretched to the picture's width (scale) and joins no cluster.
struct UiPlace {float dx=0,scale=1;float x(float x)const{return 2048.f+(x-2048.f)*scale+dx;}};
// The clusters already placed this frame (unshifted boxes): a piece overlapping one moves with it, whichever of the
// game's draw paths drew it (the battle's "Hit" text with its sprite).
// A cluster that continues one of the frame before (same top and bottom, same left or right side: a line of text being
// typed in) keeps that one's shift: the event caption typed from x 37 moved to the edge, then jumped back once it was
// wide enough to count as a dialog.
class UiAnchors {
    std::vector<std::pair<UiBox,float>> current,previous;
public:
    void nextFrame(){previous.swap(current);current.clear();}
    // Each piece's x shift (an empty box: never moved). GS coordinates.
    std::vector<UiPlace> shifts(const std::vector<UiBox> &boxes,float gameWidth,float displayWidth);
};
UiAnchors &uiAnchors();
UiBox uiBox(const bozo::render::Vertex *vertices,size_t count,UiBox box={});
// The place as a matrix (column-major, as Renderer::draw takes it).
std::array<float,16> uiShift(const UiPlace &);
}
