// Field records (mod003, the field engine): the field manager, field objects (the leader), map trigger zones and the
// field camera. Views over guest RAM (decomp/guest.h).
#pragma once

#include "decomp/guest.h"

namespace vp2s::decomp {

// A field object (the leader and the other actors): +a0 / +a4 / +a8 its position.
struct FieldObject : View {
    using View::View;
    static constexpr uint32_t kPosition=0xa0;
    Vec3 position()const{return vec3(kPosition);}
    void setPosition(const Vec3 &p)const{set(kPosition,p);}
};

// A map trigger zone (an entry of the field manager's zone ring, +2c): +8 the next entry, +18 its id, +1c flags (bit 1:
// on), +20 / +24 / +28 its centre (y: the floor it stands on), +34 its target, +90 its kind.
struct MapZone : View {
    using View::View;
    static constexpr uint32_t kNext=0x08,kId=0x18,kFlags=0x1c,kCentre=0x20,kTarget=0x34,kKind=0x90;
    static constexpr uint32_t kOn=2;
    uint32_t next()const{return word(kNext);}
    int32_t id()const{return get<int32_t>(kId);}
    bool on()const{return word(kFlags)&kOn;}
    Vec3 centre()const{return vec3(kCentre);}
    uint32_t target()const{return word(kTarget);}
    uint8_t kind()const{return get<uint8_t>(kKind);}
};

// The field camera ([0x1ca090]), also the field manager's +14:
//   +a0 flags (bit 0x40: it follows the leader, the player is in control; clear in every event, tutorial window and
//   map change seen)   +260 the eye   +2f0 the view matrix (row-major, view y points down the screen)   +330 the
//   projection   +460 / +500 the culling frustum's points and normals (written by 207fcc / 208080)   +5a0 FOGCOL
//   +5a8 the fog's a, b (F = a + b / w)
struct FieldCamera : View {
    using View::View;
    static constexpr uint32_t kPointer=0x1ca090;
    static constexpr uint32_t kFlags=0xa0,kEye=0x260,kView=0x2f0,kProjection=0x330,kFrustumPoints=0x460,kFrustumNormals=0x500,
                              kFogColour=0x5a0,kFog=0x5a8;
    static constexpr uint32_t kFollowsLeader=0x40;
    static FieldCamera of(Runtime *rt){return globalPointer<FieldCamera>(rt,kPointer);}
    bool followsLeader()const{return word(kFlags)&kFollowsLeader;}
    std::array<float,16> view()const{return matrix(kView);}
};

// The field manager ([0x48e048]; the object itself sits at 0x48e1d0):
//   +08 the map (its +c4: the collision object, queried by 3e6d30)   +14 the camera   +18 the leader
//   +28 the map's script interpreter   +2c the zone ring
//   +98 vblanks waited a frame (= +9c + 1)   +9c the frame skip (1: the 30 fps lock)   +a0 the step multiplier (1 + +9c)
//   +a8 the speed factor (the step: +dc * +a0 * +a8)   +dc   +df bit 7: the 30 fps lock (set by 3d4f60)
// [0x48e1e8] is the same leader (its +2c4: the vertical speed).
struct FieldManager : View {
    using View::View;
    static constexpr uint32_t kPointer=0x48e048;
    static constexpr uint32_t kMap=0x08,kCamera=0x14,kLeader=0x18,kInterpreter=0x28,kZones=0x2c,kWait=0x98,kSkip=0x9c,
                              kStepMultiplier=0xa0,kSpeed=0xa8,kStepBase=0xdc,kLockFlags=0xdf;
    static constexpr uint32_t kMapCollision=0xc4;
    static constexpr uint8_t k30FpsLock=0x80;
    static FieldManager of(Runtime *rt){return globalPointer<FieldManager>(rt,kPointer);}
    FieldObject leader()const{return follow<FieldObject>(kLeader);}
    FieldCamera camera()const{return follow<FieldCamera>(kCamera);}
    uint32_t interpreter()const{return word(kInterpreter);}
    uint32_t zones()const{return word(kZones);}
    // The map's collision object ([+8] + c4; 0 when no map is loaded).
    uint32_t collision()const{const View map=follow<View>(kMap);return map?map.word(kMapCollision):0;}
};

}
