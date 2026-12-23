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
    std::vector<std::pair<float,float>> points,pointsBefore;
public:
    void nextFrame(){previous.swap(current);current.clear();pointsBefore.swap(points);points.clear();}
    // A place of the scene the game writes a name at (the world map's towns), from the frame's centre: x in 640ths of the
    // game's width, y in rows. A piece there belongs to the scene and keeps its place, however near a side it is.
    void scenePoint(float x,float y){if(points.size()<64)points.push_back({x,y});}
    // Each piece's x shift (an empty box: never moved). GS coordinates. scene: pieces the game projects onto the scene
    // (uiSceneClass): they keep their place, and no other piece takes it from them.
    std::vector<UiPlace> shifts(const std::vector<UiBox> &boxes,float gameWidth,float displayWidth,bool scene=false);
};
UiAnchors &uiAnchors();
// The battle's pieces that follow the scene, by their object's class: the marker over the target (16ef10), the arrow at
// the leader's feet (16ee30) and the damage numbers (175760). Near a side they were taken for HUD pieces and jumped
// outwards, away from the enemy (issue 24).
constexpr bool uiSceneClass(uint32_t type){return type==0x16ef10 || type==0x16ee30 || type==0x175760;}
UiBox uiBox(const bozo::render::Vertex *vertices,size_t count,UiBox box={});
// The place as a matrix (column-major, as Renderer::draw takes it).
std::array<float,16> uiShift(const UiPlace &);
}
