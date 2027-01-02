// Floor reflections (F2 > Game, off by default; display.ini floor_reflections): smooth stone and wooden floors, and some waters, mirror
// what stands on them, a screen-space reflection added to the native frame. The PS2 draws none. Only floors drawn with a
// texture named in native_reflection_floors.h take part: the game has no material data, and grass or earth must not shine.
// Ambient occlusion (F2 > Game, off by default; display.ini ambient_occlusion) is drawn at the same place, before them: corners, and
// what is under or behind things, a little darker. In every 3D frame, on what is dark enough to show it.
// The engine calls both between two of a frame's batches (Renderer::setDrawInFrame).
#pragma once
#include "bozo/render/renderer.h"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <optional>
#include <vector>
namespace vp2s {
inline std::atomic<bool> floorReflectionsSetting{false};
inline bool floorReflections(){   // VP2S_FLOOR_REFLECTIONS=0/1 (tests) goes before the setting
    static const int forced=[]{const char *v=std::getenv("VP2S_FLOOR_REFLECTIONS");return v && *v?(*v!='0'?1:0):-1;}();
    return forced>=0?forced==1:floorReflectionsSetting.load(std::memory_order_relaxed);
}
inline void setFloorReflections(bool on){floorReflectionsSetting.store(on,std::memory_order_relaxed);}
inline std::atomic<bool> ambientOcclusionSetting{false};
inline bool ambientOcclusion(){   // VP2S_AMBIENT_OCCLUSION=0/1 (tests) goes before the setting
    static const int forced=[]{const char *v=std::getenv("VP2S_AMBIENT_OCCLUSION");return v && *v?(*v!='0'?1:0):-1;}();
    return forced>=0?forced==1:ambientOcclusionSetting.load(std::memory_order_relaxed);
}
inline void setAmbientOcclusion(bool on){ambientOcclusionSetting.store(on,std::memory_order_relaxed);}
struct ReflectiveFloor;
const ReflectiveFloor *reflectiveFloor(uint64_t textureIdentity);   // null: this texture does not reflect
// Tests, before the table's. VP2S_REFLECTION_FLOORS=<identity>[:strength[:spread]],... does the same in a running game.
void addReflectiveFloor(uint64_t textureIdentity,float strength=1,float spread=1);
// Level water, likewise (VP2S_REFLECTION_WATERS): blended over its bed. Left alone where the game draws the shore upside down in it.
const ReflectiveFloor *reflectiveWater(uint64_t textureIdentity);
void addReflectiveWater(uint64_t textureIdentity,float strength=1,float spread=1,float waves=0,float solid=0);
struct ReflectionPoint {uint64_t texture=0;uint32_t mesh=0;float x=0,y=0,z=0;};   // y: the height over the water
bool mirroredBelow(const std::vector<ReflectionPoint> &points,float reach);   // a mesh's points one after another
// A camera as a batch's matrix gives it: view space is x right, y up, z into the screen, in the matrix's own w unit.
struct ReflectionView {
    float fx=0,fy=0,cx=0,cy=0;   // focal lengths and centre, GS pixels
    float a=0,b=0;               // GS Z = a / w + b
};
std::optional<ReflectionView> reflectionView(const float *matrix,const bozo::render::Screen &screen);
struct ReflectionPlane {float n[3]={},d=0;};   // n . p = d, n towards the eye
using BatchMatrix=std::function<const float *(size_t)>;   // a batch's matrix as presented (between two frames)
// The level surface most is seen of among the reflective batches before `end`; `last`, the one before it, unless another is half as
// large again: of two storeys alike in size the reflection would go from one to the other as the camera moves.
std::optional<ReflectionPlane> reflectionPlane(const bozo::render::Renderer::Frame &frame,size_t end,const ReflectionView &view,
                                               const BatchMatrix &matrixOf,const ReflectionPlane *last=nullptr,bool waters=false);
bool samePlane(const ReflectionPlane &a,const ReflectionPlane &b);   // from one picture to the next, the camera moving
// The batches to draw the reflections before (floors: after the scene, before the effects that write no depth and
// the HUD; water: after the water itself), SIZE_MAX: none in this frame.
struct ReflectionPoints {size_t floor=SIZE_MAX,water=SIZE_MAX;};
ReflectionPoints reflectionPoints(const bozo::render::Renderer::Frame &frame);
// Has both drawn into the renderer's frames, as the settings say. Before the window runs, or on the present thread.
void drawEffectsInFrames(bozo::render::Renderer &renderer);
}
