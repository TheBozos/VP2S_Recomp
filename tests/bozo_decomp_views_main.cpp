// The typed views (bozo/decomp/*.h) against records built by hand with the game's layouts: the plain values, the
// checksums the game computes, the battle found by its class, the field manager's pointers, and addresses outside the
// game's memory read as absent.
#include "decomp/battle.h"
#include "decomp/field.h"
#include "decomp/game_data.h"
#include "decomp/script.h"
#include "bozo/ee/dispatcher.h"

#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

namespace {
int failures=0;
void check(bool ok,const char *what){if(!ok){std::fprintf(stderr,"FAIL: %s\n",what);++failures;}}
struct Host:bozo::ee::Host{
    void libraryCall(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("library");}
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("VU");}
    void ioRead(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,uint64_t[2])override{throw std::runtime_error("device");}
    void ioWrite(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,const uint64_t[2])override{throw std::runtime_error("device");}
    void fault(bozo::ee::Dispatcher &,R5900Context *,const std::string &s)override{throw std::runtime_error(s);}
};
void put(Runtime &rt,uint32_t at,uint32_t v){std::memcpy(rt.memory.hostPointer(at,4),&v,4);}
template<class T> void put(Runtime &rt,uint32_t at,T v){std::memcpy(rt.memory.hostPointer(at,sizeof v),&v,sizeof v);}
}

int main(){
    using namespace vp2s::decomp;
    try{
        Host host;bozo::ee::Dispatcher d(host);auto *rt=&d.runtime();

        // The roster (block 2) and the story block (3) in the block table; the general record first.
        constexpr uint32_t general=0x65d5e0,roster=0x65d8c0,story=0x661000;
        put(*rt,kBlockTable,general);put(*rt,kBlockTable+4,roster);put(*rt,kBlockTable+8,story);
        put(*rt,kBlockTable+kBlockIds+4,kRosterBlock);put(*rt,kBlockTable+kBlockIds+8,kStoryBlock);
        put(*rt,kBlockTable+kBlockIds,0xffu);
        check(PartyRecord::rosterBase(rt)==roster,"the roster is block 2");
        check(StoryBlock::of(rt).at==story,"the story block is block 3");

        // A roster record: Alicia (id 11), 63 / 100 HP, 120 EXP, level 7, a party member, checksums as the game writes them.
        const auto r=PartyRecord::roster(rt,1);
        check(r.at==roster+PartyRecord::kSize,"record 1");
        const uint32_t salt=0x3ef25439,extra=0x21089ce9;
        put(*rt,r.at+PartyRecord::kSalt,salt);put(*rt,r.at+PartyRecord::kFlagsExtra,extra);
        put(*rt,r.at,uint16_t(11^PartyRecord::kIdKey^((salt&0x7fff)^PartyRecord::kIdSaltKey)));
        put(*rt,r.at+PartyRecord::kExp,120^PartyRecord::kExpKey);
        put(*rt,r.at+PartyRecord::kBaseMaxHp,100^PartyRecord::kBaseMaxHpKey);put(*rt,r.at+PartyRecord::kMaxHp,100^PartyRecord::kMaxHpKey);
        put(*rt,r.at+PartyRecord::kHp,63^PartyRecord::kHpKey);
        put(*rt,r.at+PartyRecord::kKind,uint8_t(1^PartyRecord::kKindKey));put(*rt,r.at+PartyRecord::kLevel,uint8_t(7^PartyRecord::kLevelKey));
        put(*rt,r.at+PartyRecord::kFlags,uint16_t(0x20^PartyRecord::kFlagsKey));
        // The checksums written out by hand (the cheats test's formulas): +18 and +14.
        const uint32_t hpCheck=salt^(((63^PartyRecord::kHpKey)+0x1d9)^((100^PartyRecord::kBaseMaxHpKey)+(100^PartyRecord::kMaxHpKey)));
        const uint32_t flagsCheck=salt^((120^PartyRecord::kExpKey)^(uint32_t(uint16_t(0x20^PartyRecord::kFlagsKey))+extra));
        put(*rt,r.at+PartyRecord::kHpCheck,hpCheck);put(*rt,r.at+PartyRecord::kFlagsCheck,flagsCheck);
        check(r.id()==11,"the id decodes");
        check(r.hp()==63 && r.maxHp()==100 && r.baseMaxHp()==100 && r.exp()==120,"HP and EXP decode");
        check(r.level()==7 && r.partyMember() && (r.flags()&PartyRecord::kFallen),"level, kind and flags decode");
        check(r.hpConsistent() && r.flagsConsistent(),"the checksums match the game's");
        put(*rt,r.at+PartyRecord::kHp,64^PartyRecord::kHpKey);
        check(!r.hpConsistent(),"an HP changed without its checksum fails");
        // An empty record: id 0 under its own salt (as removeRosterCopies writes one).
        const auto empty=PartyRecord::roster(rt,0);put(*rt,empty.at+PartyRecord::kSalt,0x1234u);
        put(*rt,empty.at,uint16_t((0x1234&0x7fff)^PartyRecord::kIdSaltKey^PartyRecord::kIdKey));
        check(empty.id()==0,"an empty record has id 0");

        // The general record: money and the record's hash.
        put(*rt,general+GeneralRecord::kSeed,0x12345678);put(*rt,general+GeneralRecord::kMoney,500^GeneralRecord::kMoneyKey);
        uint32_t h=0x12345678;for(uint32_t i=GeneralRecord::kHashedFrom;i<GeneralRecord::kHashedTo;++i)
            h=(uint32_t(*rt->memory.hostPointer(general+i,1))<<8)+((h*0x343fdu+0x269ec3u)>>1);
        const auto g=GeneralRecord::of(rt);
        check(g.money()==500 && g.computeHash()==h,"money and the general hash");

        // Inventory and the item table.
        constexpr uint32_t inventory=0x660660,table=0x314c00;
        put(*rt,kInventoryPointer,inventory);put(*rt,kItemTablePointer,table);
        put(*rt,inventory+4*5,Inventory::slotFor(5,12));put(*rt,table+5*kItemSize+kItemStackLimit,uint8_t(20));
        check(Inventory::of(rt).count(5)==12 && Inventory::of(rt).count(6)==0,"inventory counts");
        check(ItemTable::of(rt).stackLimit(5)==20,"an item's stack limit");

        // A battle: the scene's pointer found by the class wherever the scene's variable block put it.
        constexpr uint32_t scene=0x57f810,battle=0x600000,unit0=0x610000,unit1=0x611000,control=0x620000;
        put(*rt,kBattleScenePointer,scene);
        check(!Battle::running(rt),"no battle before its pointer is there");
        put(*rt,scene+0xcd68,battle);put(*rt,battle,Battle::kClass);
        put(*rt,battle+Battle::kPartyUnits,unit0);put(*rt,battle+Battle::kPartyUnits+4,unit1);put(*rt,battle+Battle::kPartyUnits+8,0xffffffffu);
        check(Battle::sceneSlot(rt)==scene+0xcd68 && Battle::running(rt).at==battle,"the battle is found by its class");
        const auto b=Battle::running(rt);
        check(b.members()==2 && b.formationIndex(unit1)==1 && b.formationIndex(0x612000)==-1,"the party ends at the first empty slot");
        put(*rt,unit1+BattleUnit::kButtons,uint16_t(0x4000^BattleUnit::kButtonsKey));put(*rt,unit1+BattleUnit::kState,uint8_t(BattleUnit::Follow));
        put(*rt,unit1+BattleUnit::kId,9u);put(*rt,unit1+BattleUnit::kRecord,r.at);
        const auto u=b.partyUnit(1);
        check(u.attackButton()==0x4000 && u.state()==BattleUnit::Follow && u.record().id()==11,"a unit's button, state and record");
        put(*rt,BattleControl::kPointer,control);put(*rt,control+BattleControl::kLeaderId,9u);
        check(BattleControl::of(rt).leaderId()==u.id(),"the leader id");

        // The field: manager, leader, camera.
        constexpr uint32_t manager=0x48e1d0,leader=0x700000,camera=0x710000;
        put(*rt,FieldManager::kPointer,manager);put(*rt,manager+FieldManager::kLeader,leader);put(*rt,manager+FieldManager::kCamera,camera);
        put(*rt,leader+FieldObject::kPosition,Vec3{1,2,3});put(*rt,camera+FieldCamera::kFlags,FieldCamera::kFollowsLeader);
        const auto f=FieldManager::of(rt);
        check(f.leader().position().y==2 && f.camera().followsLeader(),"the leader's position and the camera's follow flag");

        // Outside the game's memory: absent, reads 0, writes nothing.
        const View low(rt,0x80000),high(rt,0x2000000);
        check(!low && !high && low.word(0)==0,"the kernel area and past RAM are not game records");
        check(!View(rt,0x1fffffe).follow<View>(0),"a word that does not fit reads 0");
    }catch(const std::exception &e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
    if(failures)return 1;
    std::puts("decomp view tests passed");
    return 0;
}
