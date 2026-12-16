// Battle records (mod027 / mod028): the battle object, its units, the battle control object, the Soul Crush gauge.
// Views over guest RAM (decomp/guest.h). Unknown so far: where AP lives, the battle menu's layout, which module owns
// the control object.
#pragma once

#include "decomp/game_data.h"
#include "decomp/guest.h"

namespace vp2s::decomp {

constexpr uint32_t kBattleScenePointer=0x1d366c;   // [0x1d366c]: the scene that holds the running battle

// A battle unit (a party member or an enemy).
//   +b9 state (1 stand, 2 follow the leader: the AI, 3 walk by stick; set by 41e330)
//   +e0 attack buttons, halfword ^0x3e7f (square 0x8000, cross 0x4000, triangle 0x1000, circle 0x2000)
//   +150 position (x, y, z)   +170 walk direction   +2f8 the unit's id (the leader is the unit whose +2f8 is the control
//   object's +70)   +351 (& 3 looks like a pad index; a unit on pad 1 never attacks: meaning unknown)
//   +818 its party record (a battle copy, decomp/game_data.h PartyRecord)
struct BattleUnit : View {
    using View::View;
    static constexpr uint32_t kState=0xb9,kButtons=0xe0,kPosition=0x150,kWalk=0x170,kId=0x2f8,kPadIndex=0x351,kRecord=0x818;
    static constexpr uint16_t kButtonsKey=0x3e7f,kFaceButtons=0xf000;
    enum State : uint8_t { Stand=1, Follow=2, StickWalk=3 };
    uint8_t state()const{return get<uint8_t>(kState);}
    uint16_t buttonsRaw()const{return get<uint16_t>(kButtons);}
    // The face button the unit attacks on (one bit of 0xf000).
    uint16_t attackButton()const{return uint16_t((buttonsRaw()^kButtonsKey)&kFaceButtons);}
    Vec3 position()const{return vec3(kPosition);}
    uint32_t id()const{return word(kId);}
    PartyRecord record()const{return follow<PartyRecord>(kRecord);}
};

// The battle object (class 0x16f7a0). The scene holds a pointer to it somewhere in +c000..+d800: a variable-length
// block earlier in the scene moves it (seen at +cb28 from a dungeon map, +cb88 from map 79, +cd68), so it is found by
// its class. Party units at +34..+40 (formation order; the first empty slot ends the party), enemies at +44..+60.
// In the scene, beside the battle pointer: +12 the Soul Crush gauge (halfword ^0xe51f, 325 per point shown, 32500 =
// 100) and +44 the four party battle-record slots.
struct Battle : View {
    using View::View;
    static constexpr uint32_t kClass=0x16f7a0,kSearchFrom=0xc000,kSearchTo=0xd800;
    static constexpr uint32_t kPartyUnits=0x34,kEnemyUnits=0x44,kPartySize=4,kEnemySlots=8;
    static constexpr uint32_t kSlotGauge=0x12,kSlotPartyRecords=0x44;   // offsets from the scene's battle pointer
    // The scene's word that points at the running battle (0 outside battle).
    static uint32_t sceneSlot(Runtime *rt){
        uint32_t scene,object,vtable;
        if(!loadWord(rt,kBattleScenePointer,scene) || !inGame(scene))return 0;
        for(uint32_t at=scene+kSearchFrom;at<scene+kSearchTo;at+=4)
            if(loadWord(rt,at,object) && inGame(object) && loadWord(rt,object,vtable) && vtable==kClass)return at;
        return 0;
    }
    // The running battle (false outside battle).
    static Battle running(Runtime *rt){const uint32_t slot=sceneSlot(rt);return Battle(rt,slot?load<uint32_t>(rt,slot):0);}

    BattleUnit partyUnit(uint32_t i)const{return follow<BattleUnit>(kPartyUnits+4*i);}
    BattleUnit enemyUnit(uint32_t i)const{return follow<BattleUnit>(kEnemyUnits+4*i);}
    // The party units in formation order, up to the first empty slot.
    int members()const{int n=0;while(n<int(kPartySize) && partyUnit(uint32_t(n)))++n;return n;}
    // The formation index of a unit (-1: not a party member).
    int formationIndex(uint32_t unit)const{for(int i=0;i<members();++i)if(partyUnit(uint32_t(i)).at==unit)return i;return -1;}
};

// The battle control object ([0x36d880], the battle module's; named "pad manager" in older notes):
//   +20 Soul Crush gauge guard: (gauge + its +56) ^ 0x9ed7, 16 bits (the game reads 0 when it fails, 37a18c)
//   +53 bit 7   +56 the guard's salt   +68 the gauge's owner record (gauge at its +fa, speed +60, tiles +f0)
//   +70 the leader's unit id   +7c the pad record (+48 / +4c left stick, as 11fa00 leaves it)
//   +80 display (+8) and battle camera rows (+18)   +8c a record whose +8 bit 1 is the cheat flag (saved)
//   +ac / +b0 pads 0-1 held, +b4 / +b8 pressed
struct BattleControl : View {
    using View::View;
    static constexpr uint32_t kPointer=0x36d880;
    static constexpr uint32_t kGaugeGuard=0x20,kGaugeSalt=0x56,kGaugeOwner=0x68,kLeaderId=0x70,kPadRecord=0x7c,kDisplay=0x80;
    static constexpr uint32_t kOwnerGauge=0xfa;
    static constexpr uint16_t kGuardKey=0x9ed7,kGaugeKey=0xe51f,kGaugePerPoint=325;
    static BattleControl of(Runtime *rt){return globalPointer<BattleControl>(rt,kPointer);}
    uint32_t leaderId()const{return word(kLeaderId);}
    uint32_t padRecord()const{return word(kPadRecord);}
    uint32_t gaugeOwner()const{return word(kGaugeOwner);}
};

// The pad record the battle reads ([control +7c]): +48 / +4c the left stick, signed words.
struct PadRecord : View {
    using View::View;
    static constexpr uint32_t kLeftStick=0x48;
};
// The pad configuration ([0x35dda0], the frame object: decomp/frame.h FrameObject): +2a6 the stick dead zone; per stick axis a (2..3 for the left stick) its limit
// byte +29e + a and its signed centre byte +2ec + a, as 11fa00 reads them (bozo/native_sticks.h stickAxis).
struct PadConfig : View {
    using View::View;
    static constexpr uint32_t kPointer=0x35dda0,kDeadZone=0x2a6,kAxisLimit=0x29e,kAxisCentre=0x2ec;
    static PadConfig of(Runtime *rt){return globalPointer<PadConfig>(rt,kPointer);}
    uint8_t deadZone()const{return get<uint8_t>(kDeadZone);}
    uint8_t axisLimit(uint32_t axis)const{return get<uint8_t>(kAxisLimit+axis);}
    int8_t axisCentre(uint32_t axis)const{return get<int8_t>(kAxisCentre+axis);}
};

}
