#pragma once
#include "native_assets.h"
#include <array>
#include <map>
namespace vp2s {
// The field emitter class 154180 and the battle's subclass 16f680 (mod028 overrides its
// update/draw slots; the producer 22eadc and the record layout are the base class's).
// 1725d0 is a second battle subclass (mod028 update 3d4e30, base producer 22e650 and draw 22f140).
// 175920 (battle 0x1b) is 1725d0 with a gated producer: 3d58e0 skips on its +b10/+b11 bytes and a global flag,
// else calls 22e650 (with the step at 35dee8 zeroed for that call when +b11 bit 1 is set); destructor 500900.
// 1781c0 (mod037, field map 142): its producer 5153e0 places the emitter relative to the camera (compiled), then calls
// 175920's gated producer 3d58e0 (so the base producer 22e650); its draw is the base 22f140, +44 the base 22fa50.
// Its siblings 178870 (producer 51bed0) and 178ce0 (51d200) do their own set-up, then call 3d58e0 too; every other slot
// but destructor and update is shared. 179ee0 / 17a590 / 17aa00 are word-identical copies of these three vtables.
// Battle stages: 177c00 (mod036, battle 0x2f; producer 514710) and 17c2d0 (mod045, 0x30; 515130) do their own set-up
// and call 3d58e0 like 1781c0; 18a6e0 (mod164, 0xbb) keeps the base producer 22e650. All keep the base draw 22f140 and
// +4c..+5c slots. 17ae30 (mod042, scripted battle 0x5f on map 416; producer 514460) places its emitter relative to the
// camera like 1781c0 (the same camera offset block at 514574), then calls 3d58e0; base draw and +4c..+5c as well.
// 177400 (mod035, Audoula Temple's field encounters): 177c00's layout, its producer 514710 and slot code byte for byte
// the same as mod036's (so set-up, then 3d58e0); base draw 22f140 and +4c..+5c.
// 17c870 (mod047, chapter 4's snowfield map 468): producer 514ec0 does its own set-up (compiled) and ends calling 3d58e0, like
// 1781c0's family; base draw 22f140 and +4c..+5c.
// 175a20 (chapter 6's event map 533): every slot is 175920's (the gated producer 3d58e0, update 3d4e30, base draw 22f140)
// but its destructor 500b40, which sets its own type and 16f680's, then calls the same base destructor 230350.
// 176b10 (mod032, map 286: an einherjar spot's dungeon): producer 515130 does its own set-up (3d52c0, 5151e0) and ends calling
// 3d58e0, like 17c2d0; base draw 22f140 and +4c..+5c.
// 179050 (mod038 = pack module 0x26, battle stage 19 = file 1800): 178ce0's slots (the same shared mod001 methods, its own
// shifted); producer 5157b0 does its own set-up (3d52c0, 515c10) and ends calling 3d58e0; base draw 22f140. Its emitter
// class 179370 runs copies of mod001's steps (kResidentCopies) and mod037's linear step. 179b70 (the same module): 178870's
// slots, producer 51d5a0 = 178870's 51bed0 (3d52c0, its helper twice, 3d58e0); emitter class 179830 runs the copies of
// 284050 / 2847e0 / 2929e0. 179700 (the same module): 178ce0's slots, producer 51c270 = 178ce0's 51d200.
inline bool particleClass(uint32_t vtable){return vtable==0x154180 || vtable==0x16f680 || vtable==0x1725d0 || vtable==0x175920 || vtable==0x1781c0 || vtable==0x178870 || vtable==0x178ce0 || vtable==0x179ee0 || vtable==0x17a590 || vtable==0x17aa00 ||
    vtable==0x177c00 || vtable==0x17c2d0 || vtable==0x18a6e0 || vtable==0x17ae30 || vtable==0x177400 || vtable==0x17c870 || vtable==0x175a20 || vtable==0x176b10 || vtable==0x179050 || vtable==0x179700 || vtable==0x179b70;}
struct ParticleBounds {std::array<float,4> minimum{},maximum{};};
inline constexpr uint32_t particleSphereSites[]={0x22efd8,0x22efdc,0x22efe0,0x22efe4,0x22efe8,0x22efec,0x22eff0,0x22eff4,0x22eff8,0x22effc,0x22f004,0x22f008,0x22f010,0x22f014,0x22f018};
// A mode-3 emitter publishes explicit point chunks into the game's two RAM
// buffers. This owns software records/cursors only, with no transfer device.
class NativeParticles {
    struct Build {uint32_t object,emitter,base,limit,next,index,chunks=0,points=0;unsigned pending=0;bool boundsReady=false;ParticleBounds bounds;bool boundsPublished=false;};
    std::map<uint32_t,Build> builds;
public:
    void begin(Runtime *,R5900Context *);
    void publish(Runtime *,R5900Context *,NativeAssets &);
    void retire(Runtime *,R5900Context *,uint32_t);
    void finish(Runtime *,R5900Context *);
    void publishSphere(Runtime *,R5900Context *);
    void includePoint(uint32_t producerFrame,uint32_t emitter,const std::array<float,4> &);
    // The box minimum (VU vf26) overwritten by an emitter that uses vf26 as scratch (mod164 532f04), kept as the game has it.
    void replaceMinimum(uint32_t producerFrame,uint32_t emitter,const std::array<float,4> &);
    void validateEmitter(uint32_t producerFrame,uint32_t emitter)const;
    void validateDraw(uint32_t object)const;
    const ParticleBounds &bounds(uint32_t producerFrame,uint32_t emitter)const;
    size_t outstanding()const{return builds.size();}
};
class ParticleOwner {
public:
    virtual ~ParticleOwner()=default;
    virtual NativeParticles &nativeParticles()=0;
};
std::optional<bool> nativeParticleInstruction(R5900Context *,Runtime *,uint32_t);
}
