// The floor textures that reflect (native_reflections.h), by content: bozo::render::textureIdentity, the name an HD
// texture pack gives the same texture. Sorted.
// strength: how much of the mirrored picture is added (1: as first made); spread: how fast it blurs with the distance.
#pragma once
#include <cstdint>
namespace vp2s {
struct ReflectiveFloor {uint64_t texture=0;float strength=1,spread=1,waves=0,solid=0;};
inline constexpr ReflectiveFloor kReflectiveFloors[]={
    {0x0b1bc1e61ea526aaull,1.3f},   // carved stone terraces
    {0x0d67dbd08f3f2898ull},   // black and white marble
    {0x15355004d404af32ull,1,1.3f},   // wooden floors indoors
    {0x19751a2427a75ad1ull},   // the temples' cut slabs
    {0x1f6ba47fe61ea27bull,1.3f},   // carved stone terraces
    {0x32d3f5d510e20d9bull},   // the palace's cross tiles
    {0x44fb5aedbf1d67faull},   // the temples' cut slabs
    {0x5a6ca7376fa098caull,1.3f},   // carved stone terraces
    {0x609ad4030007a61dull},   // the temples' cut slabs
    {0x64433ec15d12d321ull},   // black and white marble
    {0x69391d6631ec036eull,1,1.3f},   // wooden floors indoors
    {0x6f91ac3f2dde49f2ull,1,1.3f},   // wooden floors indoors
    {0x6fc2332b1740c908ull},   // the palace's cross tiles
    {0x7345a5f28d5b25acull},   // the palace's cross tiles
    {0x8cbf937e775cd62cull},   // the temples' cut slabs
    {0x96038d164727564bull,1.3f},   // carved stone terraces
    {0x9f5a84f9639058c0ull,1.3f},   // carved stone terraces
    {0xaf171d0e5c7a0d5bull,1,1.3f},   // wooden floors indoors
    {0xd0d2a8ceafa43d70ull},   // the palace's cross tiles
    {0xd16f1d8df05660ddull,1.2f},   // black and white marble, a hall of large tiles
    {0xdd15aa4e9cb91a40ull},   // black and white marble
    {0xe0ac73aae36be9ecull,1,1.3f},   // wooden floors indoors
    {0xe4f7278e85555c20ull,1.3f},   // carved stone terraces
    {0xe8a2d37a3fd81bf1ull,1.3f},   // carved stone terraces
    {0xecf0030054bfd42bull},   // the temples' cut slabs
};
// Water. solid: 1 where dark clothes and stone stand in pale water: a dark image hides the bed like a bright one (level water only).
// waves: 0 for level water; else its mesh moves, and this is how far a slope of 1 throws the image, in its own units. Lakes that have the game's own reflection are found by their models (mirroredBelow), not here.
inline constexpr ReflectiveFloor kReflectiveWaters[]={
    {0x472016681a46f1c2ull,.4f,.1f,15},   // the golden forest's pools
    {0x7ff7339bcec4338cull,1,.3f},   // the stone city on the water
    {0x9264371cf02cc180ull,.9f,.04f,0,1},   // the flooded court of a story scene, pale flagstones under ankle-deep water
    {0x9eab8dd6ce9700bfull,.9f,.1f},   // the pond among reeds on map 323
};
}
