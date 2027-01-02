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
    std::vector<UiBox> menus,menusBefore;
public:
    void nextFrame(){previous.swap(current);current.clear();menusBefore.swap(menus);menus.clear();pointsBefore.swap(points);points.clear();}
    // A place of the scene the game writes a name at (the world map's towns), from the frame's centre: x in 640ths of the
    // game's width, y in rows. A piece there belongs to the scene and keeps its place, however near a side it is.
    void scenePoint(float x,float y){if(points.size()<64)points.push_back({x,y});}
    // Each piece's x shift (an empty box: never moved). GS coordinates. scene: pieces the game projects onto the scene
    // (uiSceneClass): they keep their place, and no other piece takes it from them.
    // shown: what the scissors let show of each piece (uiShownBox), taken where a panel holds a list. Elsewhere the full
    // box counts: a card sliding in from outside its scissor keeps the place it had there (the Items page's party).
    // scissors: the scissors themselves. A panel around one holds a list (a shop's), which stays in the middle.
    std::vector<UiPlace> shifts(const std::vector<UiBox> &boxes,float gameWidth,float displayWidth,bool scene=false,const std::vector<UiBox> &shown={},
                                 const std::vector<UiBox> &scissors={});
    // The menus' pointer (the feather): it goes where the window its tip points at goes. Its body lies over the window
    // before it (the camp menu's ring, the skill list), and taken as a piece like any other it stayed with that one.
    // The battle's command menu (Items, Magic, Change Weapon) stands on the plate of the character it is for, and the
    // plates stay in the middle: so does it, with the words a layer draws over it. Only while it shows: it is still drawn,
    // all transparent, while a target is chosen, and the target's caption at the same place belongs at the side.
    void battleMenu(const std::vector<UiBox> &boxes){UiBox all;for(const auto &b:boxes)if(!b.empty()){all.add(b.x0,b.y0);all.add(b.x1,b.y1);}if(!all.empty())menus.push_back(all);}
    UiPlace pointerPlace(const UiBox &pointer,float gameWidth,float displayWidth);
    // The field map's panel (160 of 512 wide), which R2 grows to the whole frame and back: from its place at the left side it
    // grows as wide as the picture, its left edge staying there. By its width alone it jumped to the middle half way, and the
    // place's name, which comes in with its last step, was taken for a piece of it and stayed in the middle.
    UiPlace mapPanel(const UiBox &panel,float gameWidth,float displayWidth);
};
UiAnchors &uiAnchors();
// What shows of a piece inside the scissor set before it (none: all of it; nothing left: empty).
inline UiBox uiShownBox(UiBox b,const UiBox &clip){
    if(b.empty() || clip.empty())return b;
    b.x0=b.x0<clip.x0?clip.x0:b.x0;b.x1=b.x1>clip.x1?clip.x1:b.x1;b.y0=b.y0<clip.y0?clip.y0:b.y0;b.y1=b.y1>clip.y1?clip.y1:b.y1;
    return b.x0>b.x1 || b.y0>b.y1?UiBox{}:b;}
// A picture (at most half the frame wide) that lies on a plate from edge to edge.
inline bool uiPictureOnPlate(const UiBox &picture,const UiBox &plate,float gameWidth){
    return !picture.empty() && !plate.empty() && plate.x1-plate.x0>=gameWidth*0.96f && picture.x1-picture.x0<=gameWidth/2 &&
        picture.x0>=plate.x0 && picture.x1<=plate.x1 && picture.y1>=plate.y0 && picture.y0<=plate.y1;}
// The battle's pieces that follow the scene, by their object's class: the marker over the target (16ef10), the arrow at
// the leader's feet (16ee30) and the damage numbers (175760). Near a side they were taken for HUD pieces and jumped
// outwards, away from the enemy (issue 24).
constexpr bool uiSceneClass(uint32_t type){return type==0x16ef10 || type==0x16ee30 || type==0x175760;}
// The same for a layer's text: the battle's floating words (1748d0), a letter each. The word went to the side, the marker
// under it did not.
constexpr bool uiSceneTextClass(uint32_t type){return type==0x1748d0;}
// The opening movie's staff credits (15bd70): placed on the movie, which Widescreen shows 4/3 wider, and so are they. The
// game makes them 4/3 taller for it (373a34).
constexpr bool uiMovieTextClass(uint32_t type){return type==0x15bd70;}
// The battle's result page (its title and labels, the numbers, the crystals, the lines): one page in the middle. Placed
// piece by piece, the money's unit went to the right side and the title jumped between the sides as it came in.
constexpr bool uiBattleResultClass(uint32_t type){return type==0x170fb0 || type==0x171060 || type==0x171110 || type==0x1711c0;}
// The layer of a sealstone's effects ("Party Effects", "Area Effects" and a line for each, on entering a map or when a stone
// is moved): bars that come in from the sides and lie largely outside the frame. By their whole length (65 % of the frame)
// the titles counted as across it and stayed, while the lines under them went to the sides: what lies in the frame counts.
constexpr bool uiSideBarLayer(uint32_t type){return type==0x168010;}
inline UiBox uiInFrame(UiBox b,float gameWidth){
    const float left=2048.f-gameWidth/2,right=2048.f+gameWidth/2;const auto in=[&](float x){return x<left?left:x>right?right:x;};
    if(!b.empty()){b.x0=in(b.x0);b.x1=in(b.x1);}return b;}
// The layer under the overall map (R2): the treasure chest and the map with how much of each is found, one line. Piece by
// piece, the first half went to the side and the map's "84%" stayed behind.
constexpr bool uiOneLineLayer(uint32_t type){return type==0x16d5e0;}
inline void uiJoin(std::vector<UiBox> &boxes){UiBox all;for(const auto &b:boxes)if(!b.empty()){all.add(b.x0,b.y0);all.add(b.x1,b.y1);}
    for(auto &b:boxes)if(!b.empty())b=all;}
constexpr bool uiBattleMenuClass(uint32_t type){return type==0x171cf0;}
// The feather and its glow in the menus' picture sheet (texels 0..39 x 176..215 and 216..255 of 256, half a texel inside).
constexpr bool uiPointerPicture(const std::array<float,4> &uv){
    return uv[0]==0.5f/256 && uv[2]==39.5f/256 &&
        ((uv[1]==176.5f/256 && uv[3]==215.5f/256) || (uv[1]==216.5f/256 && uv[3]==255.5f/256));}
UiBox uiBox(const bozo::render::Vertex *vertices,size_t count,UiBox box={});
// The place as a matrix (column-major, as Renderer::draw takes it).
std::array<float,16> uiShift(const UiPlace &);
}
