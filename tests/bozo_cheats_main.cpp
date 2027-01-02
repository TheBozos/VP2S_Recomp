// The cheats (bozo/native_cheats.cpp) against synthetic records built with the game's layouts: every value they
// write must keep the record's own anti-cheat checksum valid, and with every cheat off nothing changes.
#include "native_cheats.h"
#include "bozo/ee/dispatcher.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace {
void check(bool ok,const char *what){if(!ok)throw std::runtime_error(std::string("cheat assertion failed: ")+what);}
struct Host:bozo::ee::Host{
    void libraryCall(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("library");}
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("VU");}
    void ioRead(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,uint64_t[2])override{throw std::runtime_error("device");}
    void ioWrite(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,const uint64_t[2])override{throw std::runtime_error("device");}
    void fault(bozo::ee::Dispatcher &,R5900Context *,const std::string &s)override{throw std::runtime_error(s);}
};
using namespace vp2s::party;
uint32_t word(Runtime &rt,uint32_t at){uint32_t v;std::memcpy(&v,rt.memory.hostPointer(at,4),4);return v;}
void put(Runtime &rt,uint32_t at,uint32_t v){std::memcpy(rt.memory.hostPointer(at,4),&v,4);}
uint32_t hpCheck(Runtime &rt,uint32_t r){return word(rt,r+0x1c)^((word(rt,r+0x10)+0x1d9)^(word(rt,r+8)+word(rt,r+0xc)));}
uint32_t flagsCheck(Runtime &rt,uint32_t r){uint16_t f;std::memcpy(&f,rt.memory.hostPointer(r+0x62,2),2);return word(rt,r+0x1c)^(word(rt,r+4)^(f+word(rt,r+0x30)));}
// A party member as the game keeps one: HP, max HP, EXP, flags, kind, both checksums.
void member(Runtime &rt,uint32_t r,uint32_t hp,uint32_t maxHp,uint32_t exp,uint16_t flags){
    put(rt,r+4,exp^kExpKey);put(rt,r+8,maxHp^kBaseMaxHpKey);put(rt,r+0xc,maxHp^kMaxHpKey);put(rt,r+0x10,hp^kHpKey);
    put(rt,r+0x1c,0x3ef25439);put(rt,r+0x30,0x21089ce9);*rt.memory.hostPointer(r+0x5a,1)=kKindKey^1;
    const uint16_t f=flags^kFlagsKey;std::memcpy(rt.memory.hostPointer(r+0x62,2),&f,2);
    put(rt,r+0x18,hpCheck(rt,r));put(rt,r+0x14,flagsCheck(rt,r));
}
uint32_t generalHash(Runtime &rt,uint32_t r){uint32_t h=word(rt,r+4);const auto *b=rt.memory.hostPointer(r+0x24,0xb2);for(unsigned i=0;i<0xb2;++i)h=(uint32_t(b[i])<<8)+((h*0x343fdu+0x269ec3u)>>1);return h;}
}
int main(){try{
    Host host;bozo::ee::Dispatcher d(host);auto &rt=d.runtime();auto &cheats=vp2s::nativeCheats();
    constexpr uint32_t battle=0x57f810,alicia=0x87c140,rufus=0x87c2a0,persistent=0x65d8c0,general=0x65d5e0,inventory=0x660660,table=0x314c00;
    put(rt,0x1d366c,battle);put(rt,battle+0xcbcc,alicia);put(rt,battle+0xcbd0,rufus);put(rt,battle+0xcbd4,0xffffffff);put(rt,battle+0xcbd8,0xffffffff);
    member(rt,alicia,63,100,0,0);member(rt,rufus,0,100,0,0x20);   // Rufus fallen
    put(rt,0x1d3694,persistent);member(rt,persistent,100,100,120,0);member(rt,persistent+0x140,100,100,80,0);
    put(rt,0x1d3690,general);put(rt,general+4,0x12345678);put(rt,general+0x6c,500^kMoneyKey);put(rt,general+0x18,generalHash(rt,general));
    // Combatants: the battle (class 16f7a0) at [*1d366c + cb88] (map-79 layout), enemy units from +44, each record at
    // +818; a live enemy and a fallen one.
    constexpr uint32_t combatants=0x5a0000,live=0x5a1000,fallen=0x5a2000,liveRecord=0x5a3000,fallenRecord=0x5a3200;
    put(rt,battle+0xcb88,combatants);put(rt,combatants,0x16f7a0u);put(rt,combatants+0x44,live);put(rt,combatants+0x48,fallen);
    put(rt,live+kUnitRecord,liveRecord);put(rt,fallen+kUnitRecord,fallenRecord);
    member(rt,liveRecord,600,816,0,0);member(rt,fallenRecord,0,816,0,0x20);
    for(const uint32_t r:{liveRecord,fallenRecord})*rt.memory.hostPointer(r+0x5a,1)=kKindKey^2;
    put(rt,kInventory,inventory);put(rt,kItemTable,table);for(uint32_t i=0;i<999;++i)put(rt,inventory+4*i,i);
    *rt.memory.hostPointer(table+0xe7*0x38+0x30,1)=99;*rt.memory.hostPointer(table+0x10*0x38+0x30,1)=1;
    const std::vector<uint8_t> before(rt.memory.flat(),rt.memory.flat()+0x2000000);
    // Every cheat off: nothing written, the money and counts read.
    vp2s::applyNativeCheats(&rt);
    check(!std::memcmp(before.data(),rt.memory.flat(),before.size()),"a cheat wrote with every cheat off");
    check(cheats.money==500 && cheats.inventoryKnown && cheats.counts[0xe7]==0,"reads with every cheat off");
    // Infinite health: Alicia back to 100 with a valid HP checksum; fallen Rufus untouched.
    cheats.infiniteHealth=true;vp2s::applyNativeCheats(&rt);cheats.infiniteHealth=false;
    check((word(rt,alicia+0x10)^kHpKey)==100 && hpCheck(rt,alicia)==word(rt,alicia+0x18),"Alicia healed under her checksum");
    check((word(rt,rufus+0x10)^kHpKey)==0,"a fallen member is not revived");
    // Strong party: Alicia's base / max / HP become 30000 under the HP checksum; fallen Rufus untouched.
    {const std::vector<uint8_t> saved(rt.memory.flat(),rt.memory.flat()+0x2000000);
     cheats.strongParty=30000;vp2s::applyNativeCheats(&rt);cheats.strongParty=0;
     check((word(rt,alicia+8)^kBaseMaxHpKey)==30000 && (word(rt,alicia+0xc)^kMaxHpKey)==30000 && (word(rt,alicia+0x10)^kHpKey)==30000 &&
           hpCheck(rt,alicia)==word(rt,alicia+0x18),"strong party under the HP checksum");
     check((word(rt,rufus+0xc)^kMaxHpKey)==100,"strong party leaves the fallen alone");
     std::memcpy(rt.memory.flat(),saved.data(),saved.size());}
    // Undying: fallen Rufus (0x20) and a 0x0002 status lose those flags under the flags checksum, HP back to max.
    {const std::vector<uint8_t> saved(rt.memory.flat(),rt.memory.flat()+0x2000000);
     member(rt,alicia,70,100,0,0x0402);
     cheats.undying=true;vp2s::applyNativeCheats(&rt);cheats.undying=false;
     const auto flagsOf=[&](uint32_t r){uint16_t f;std::memcpy(&f,rt.memory.hostPointer(r+0x62,2),2);return uint16_t(f^kFlagsKey);};
     check(flagsOf(rufus)==0 && (word(rt,rufus+0x10)^kHpKey)==100 && hpCheck(rt,rufus)==word(rt,rufus+0x18) && flagsCheck(rt,rufus)==word(rt,rufus+0x14),"undying revives a fallen member under both checksums");
     check(flagsOf(alicia)==0x0400 && (word(rt,alicia+0x10)^kHpKey)==100 && flagsCheck(rt,alicia)==word(rt,alicia+0x14),"undying clears 0x0002 and keeps other statuses");
     std::memcpy(rt.memory.flat(),saved.data(),saved.size());}
    // A battle started from a dungeon map: the scene's battle pointer and party slots 0x60 lower (+cb28 / +cb6c).
    {const std::vector<uint8_t> saved(rt.memory.flat(),rt.memory.flat()+0x2000000);
     for(uint32_t at=0xcb88;at<=0xcbd8;at+=4)put(rt,battle+at,0);
     put(rt,battle+0xcb28,combatants);put(rt,battle+0xcb6c,alicia);member(rt,alicia,40,100,0,0);
     cheats.infiniteHealth=true;vp2s::applyNativeCheats(&rt);cheats.infiniteHealth=false;
     check((word(rt,alicia+0x10)^kHpKey)==100 && hpCheck(rt,alicia)==word(rt,alicia+0x18),"healed with the dungeon layout");
     std::memcpy(rt.memory.flat(),saved.data(),saved.size());}
    // Weak enemies: the live enemy drops to 1 HP under its checksum; the fallen one stays at 0; party records untouched.
    cheats.weakEnemies=true;vp2s::applyNativeCheats(&rt);cheats.weakEnemies=false;
    check((word(rt,liveRecord+0x10)^kHpKey)==1 && hpCheck(rt,liveRecord)==word(rt,liveRecord+0x18),"a live enemy at 1 HP under its checksum");
    check((word(rt,fallenRecord+0x10)^kHpKey)==0,"a fallen enemy is left alone");
    check((word(rt,alicia+0x10)^kHpKey)==100,"party records are not enemies");
    // Defeat enemies (test sweeps): the live enemy drops to 0 HP under its checksum; the party is untouched.
    member(rt,liveRecord,600,816,0,0);*rt.memory.hostPointer(liveRecord+0x5a,1)=kKindKey^2;
    cheats.defeatEnemies=true;vp2s::applyNativeCheats(&rt);cheats.defeatEnemies=false;
    check((word(rt,liveRecord+0x10)^kHpKey)==0 && hpCheck(rt,liveRecord)==word(rt,liveRecord+0x18),"a live enemy at 0 HP under its checksum");
    check((word(rt,alicia+0x10)^kHpKey)==100,"defeat leaves the party alone");
    // Defeat with the fallen flag (=2): also flag 0x20 under the flags checksum; the party's flags untouched.
    {member(rt,liveRecord,600,816,0,0);*rt.memory.hostPointer(liveRecord+0x5a,1)=kKindKey^2;
     const auto flagsOf=[&](uint32_t r){uint16_t f;std::memcpy(&f,rt.memory.hostPointer(r+0x62,2),2);return uint16_t(f^kFlagsKey);};
     const auto party=flagsOf(alicia);
     cheats.defeatEnemies=true;cheats.fellEnemies=true;vp2s::applyNativeCheats(&rt);cheats.defeatEnemies=false;cheats.fellEnemies=false;
     check((word(rt,liveRecord+0x10)^kHpKey)==0 && (flagsOf(liveRecord)&0x20) && flagsCheck(rt,liveRecord)==word(rt,liveRecord+0x14),"a defeated enemy marked fallen under the flags checksum");
     check(flagsOf(alicia)==party,"fallen marking leaves the party alone");}
    // Money: 123456 under the general record's hash; above the cap clamps to 99 999 999.
    cheats.setMoney=123456;vp2s::applyNativeCheats(&rt);
    check((word(rt,general+0x6c)^kMoneyKey)==123456 && generalHash(rt,general)==word(rt,general+0x18) && cheats.money==123456,"money under its hash");
    cheats.setMoney=1000000000;vp2s::applyNativeCheats(&rt);check((word(rt,general+0x6c)^kMoneyKey)==99999999,"money cap");
    // Items: 50 Union Plumes (id e7), then removed; an item whose limit is 1 takes 1.
    cheats.giveCount=50;cheats.giveItem=0xe7;vp2s::applyNativeCheats(&rt);
    check(word(rt,inventory+4*0xe7)==((1u<<24)|(50u<<16)|0xe7u) && cheats.counts[0xe7]==50,"give 50");
    cheats.giveCount=0;cheats.giveItem=0xe7;vp2s::applyNativeCheats(&rt);check(word(rt,inventory+4*0xe7)==0xe7 && cheats.counts[0xe7]==0,"remove");
    cheats.giveCount=99;cheats.giveItem=0x10;vp2s::applyNativeCheats(&rt);check(((word(rt,inventory+0x40)>>16)&0xff)==1,"the item's stack limit");
    // Items x90 (issue #9): held items rise to 90 (at most their limit); key items, ids from 2ee and items not held stay.
    put(rt,inventory+4*0xe7,(1u<<24)|(5u<<16)|0xe7u);put(rt,inventory+4*0x2a2,(1u<<24)|(1u<<16)|0x2a2u);put(rt,inventory+4*0x2ee,(1u<<24)|(2u<<16)|0x2eeu);
    put(rt,inventory+4*0xe8,0xe8);cheats.itemsAt90=true;vp2s::applyNativeCheats(&rt);cheats.itemsAt90=false;
    check(word(rt,inventory+4*0xe7)==((1u<<24)|(90u<<16)|0xe7u) && cheats.counts[0xe7]==90,"a held item rises to 90");
    check(((word(rt,inventory+0x40)>>16)&0xff)==1 && word(rt,inventory+4*0xe8)==0xe8,"limit 1 kept, an item not held stays absent");
    check(((word(rt,inventory+4*0x2a2)>>16)&0xff)==1 && ((word(rt,inventory+4*0x2ee)>>16)&0xff)==2,"key items untouched");
    put(rt,inventory+4*0xe7,(1u<<24)|(4u<<16)|0xe7u);vp2s::applyNativeCheats(&rt);check(((word(rt,inventory+4*0xe7)>>16)&0xff)==4,"off: counts untouched");
    // EXP x3 on the battle's total as the game stores it: the results screen shows it and the grants split it before the
    // game's level-up check; the records are never rewritten after the grant (that left "next" < 0).
    cheats.expMultiplier=3;
    const uint32_t r=persistent;put(rt,r+4,150^kExpKey);put(rt,r+0x14,flagsCheck(rt,r));   // EXP risen outside a grant
    vp2s::applyNativeCheats(&rt);vp2s::applyNativeCheats(&rt);
    check((word(rt,r+4)^kExpKey)==150 && (word(rt,r+0x144)^kExpKey)==80,"no record rewritten between frames");
    // The battle's total (a0 at 3d4134 `xor v0, a0, a2`, before it is encoded into +42c): 5843 becomes 17529.
    put(rt,0x3d4134,0x00861026);put(rt,0x3d4138,0x00861026);
    R5900Context total{};total.r[4].ud[0]=5843;
    check(vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134)==false && total.r[4].ud[0]==17529,"battle's EXP total x3 before it is stored");
    total.r[4].ud[0]=5000000;vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134);check(total.r[4].ud[0]==0x75584b-0x2e76b,"total capped at the game's own clamp");
    total.r[4].ud[0]=0;vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134);check(total.r[4].ud[0]==0,"no EXP, nothing");
    check(!vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4138).has_value() && !vp2s::nativeExpTotalInstruction(&total,&rt,0x3d0590).has_value(),"other addresses not claimed");
    put(rt,0x3d4134,0x00000000);total.r[4].ud[0]=30;vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134);check(total.r[4].ud[0]==30,"another overlay's code untouched");
    put(rt,0x3d4134,0x00861026);cheats.expMultiplier=100;total.r[4].ud[0]=1075;vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134);check(total.r[4].ud[0]==107500,"x100");
    cheats.expMultiplier=1000;total.r[4].ud[0]=10000;vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134);check(total.r[4].ud[0]==0x75584b-0x2e76b,"x1000 stops at the game's own clamp");
    cheats.expMultiplier=1;total.r[4].ud[0]=30;vp2s::nativeExpTotalInstruction(&total,&rt,0x3d4134);check(total.r[4].ud[0]==30,"x1 leaves the total");
    // Drops (issue #9): the enemy's roll s0 above every value mod 0x12af98, the bonus item's grade a0 = 0x459; only with
    // the cheat on and the site's own instruction in memory.
    {R5900Context drop{};put(rt,0x410cc0,0x0050082b);put(rt,0x3e2ec4,0x24030459);
     drop.r[16].ud[0]=5;drop.r[4].ud[0]=0x456;cheats.alwaysDrop=false;
     check(vp2s::nativeDropInstruction(&drop,&rt,0x410cc0)==false && vp2s::nativeDropInstruction(&drop,&rt,0x3e2ec4)==false && drop.r[16].ud[0]==5 && drop.r[4].ud[0]==0x456,"drops off: rolls untouched");
     cheats.alwaysDrop=true;vp2s::nativeDropInstruction(&drop,&rt,0x410cc0);vp2s::nativeDropInstruction(&drop,&rt,0x3e2ec4);
     check(drop.r[16].ud[0]==0x12af98 && drop.r[4].ud[0]==0x459,"drops on: both rolls pass");
     put(rt,0x410cc0,0);drop.r[16].ud[0]=5;vp2s::nativeDropInstruction(&drop,&rt,0x410cc0);check(drop.r[16].ud[0]==5,"another overlay's code untouched");
     check(!vp2s::nativeDropInstruction(&drop,&rt,0x410cc4).has_value(),"other addresses not claimed");cheats.alwaysDrop=false;}
    // Issue #6 sites: off leaves the instruction to run; on replaces it (or sets the branch's register); another
    // overlay's code at the address is left alone.
    {R5900Context x{};put(rt,0x405e18,0xa4e30022);put(rt,0x413c08,0x2a020003);put(rt,0x41a528,0x2442ff67);put(rt,0x256158,0x4600a034);put(rt,0x371cb0,0x3063ffff);
     check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x405e18)==false,"infinite AP off: the AP store runs");
     cheats.infiniteAp=true;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x405e18)==true,"infinite AP on: the AP store skipped");cheats.infiniteAp=false;
     x.r[2].ud[0]=0;cheats.infinitePhotons=true;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x413c08)==true && x.r[2].ud[0]==1,"photons: the limit test passes");cheats.infinitePhotons=false;
     x.r[2].ud[0]=0x99+42;cheats.cheapHeavenly=true;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x41a528)==true && x.r[2].ud[0]==15,"Heavenly Punishment 42 -> 15");
     x.r[2].ud[0]=0x99+20;vp2s::nativeCheatSiteInstruction(&x,&rt,0x41a528);check(x.r[2].ud[0]==20,"other costs kept");cheats.cheapHeavenly=false;
     x.r[2].ud[0]=0x99+20;cheats.cheapSkills=true;vp2s::nativeCheatSiteInstruction(&x,&rt,0x41a528);check(x.r[2].ud[0]==0,"1-AP cheat: battle skills free");cheats.cheapSkills=false;
     x.fcr31=0;cheats.noSun=true;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x256158)==true && (x.fcr31&0x800000),"no sun: its branch taken");cheats.noSun=false;
     x.r[3].ud[0]=0x11234;x.r[6].ud[0]=0x1234;cheats.menuAlways=true;vp2s::nativeCheatSiteInstruction(&x,&rt,0x371cb0);
     check(x.r[3].ud[0]==0x1235,"menu: the cooldown check never matches");cheats.menuAlways=false;
     put(rt,0x405e18,0);cheats.infiniteAp=true;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x405e18)==false,"another overlay's code untouched");cheats.infiniteAp=false;
     check(!vp2s::nativeCheatSiteInstruction(&x,&rt,0x405e1c).has_value(),"other addresses not claimed");}
    // Party copies: a roster (save block 2 at 1d3690 + 4, id 2 at +44) of Alicia (0x0b), Rufus (3) and empty records.
    // A copy is the whole record in the first free one, or swapped into a party slot; removing closes the roster up.
    {constexpr uint32_t roster=0x6a0000;put(rt,0x1d3690+0x44,2);put(rt,0x5a0000,0);put(rt,0x1d3694,roster);   // no battle running
     auto setId=[&](uint32_t r,uint16_t id,uint32_t salt){put(rt,r+0x1c,salt);const uint16_t raw=uint16_t(id^((salt&0x7fff)^kIdSaltKey)^kIdKey);std::memcpy(rt.memory.hostPointer(r,2),&raw,2);};
     for(uint32_t k=0;k<36;++k){std::memset(rt.memory.hostPointer(roster+k*0x140,0x140),int(k+1),0x140);setId(roster+k*0x140,0,0x1000+k);}
     member(rt,roster,208,208,3851,0);setId(roster,0x0b,0x3ef25439);put(rt,roster+0x18,hpCheck(rt,roster));put(rt,roster+0x14,flagsCheck(rt,roster));
     setId(roster+0x140,3,0x2222);
     auto id=[&](unsigned k){return vp2s::party::rosterId(&rt,roster+k*0x140);};
     check(vp2s::party::rosterBase(&rt)==roster && id(0)==0x0b && id(1)==3 && id(2)==0,"roster read");
     check(vp2s::party::copyRosterMember(&rt,0,-1)==2 && id(2)==0x0b && !std::memcmp(rt.memory.hostPointer(roster,0x140),rt.memory.hostPointer(roster+0x280,0x140),0x140),"copy to the reserve");
     check(hpCheck(rt,roster+0x280)==word(rt,roster+0x298) && flagsCheck(rt,roster+0x280)==word(rt,roster+0x294),"the copy's checksums hold");
     check(vp2s::party::copyRosterMember(&rt,0,1)==1 && id(1)==0x0b && id(3)==3,"copy into the cross slot: Rufus to the reserve");
     check(vp2s::party::copyRosterMember(&rt,5,-1)==-1 && vp2s::party::copyRosterMember(&rt,0,4)==-1,"an empty record or a bad slot refused");
     const std::vector<uint8_t> last(rt.memory.flat()+roster+35*0x140,rt.memory.flat()+roster+36*0x140);
     check(vp2s::party::removeRosterCopies(&rt)==2 && id(0)==0x0b && id(1)==3 && id(2)==0 && id(3)==0,"copies removed, the roster closed up");
     check(!std::memcmp(rt.memory.flat()+roster+33*0x140,last.data(),0x140) && id(34)==0 && id(35)==0,"empty records follow");
     // In battle (the battle class found in the scene) nothing is copied or removed.
     put(rt,0x5a0000,kBattleClass);check(vp2s::party::copyRosterMember(&rt,0,-1)==-1 && id(2)==0,"no copy in battle");}
    // The battle's duplicate check: different ids pass as compiled; equal ids read as different; another overlay's code alone.
    {R5900Context x{};put(rt,kDuplicateCheckSite,kDuplicateCheckWord);
     x.r[5].ud[0]=0x1234;x.r[3].ud[0]=0x1234^0x0b;x.r[7].ud[0]=3;
     check(vp2s::nativeCheatSiteInstruction(&x,&rt,kDuplicateCheckSite)==true && x.r[3].ud[0]==0x0b,"different ids: the xor as compiled");
     x.r[3].ud[0]=0x1234^0x0b;x.r[7].ud[0]=0x0b;vp2s::nativeCheatSiteInstruction(&x,&rt,kDuplicateCheckSite);check(x.r[3].ud[0]!=x.r[7].ud[0],"same id: no endless loop");
     put(rt,kDuplicateCheckSite,0);check(vp2s::nativeCheatSiteInstruction(&x,&rt,kDuplicateCheckSite)==false,"another overlay's code untouched");}
    // The battle's duplicate attack check: no slot is compared, cheat on or off; another overlay's code alone.
    {R5900Context x{};put(rt,kDuplicateAttackSite,kDuplicateAttackWord);x.r[5].ud[0]=0;x.r[6].ud[0]=1;
     check(vp2s::nativeCheatSiteInstruction(&x,&rt,kDuplicateAttackSite)==true && x.r[6].ud[0]==0,"same attack in two slots: no endless loop");
     put(rt,kDuplicateAttackSite,0);check(vp2s::nativeCheatSiteInstruction(&x,&rt,kDuplicateAttackSite)==false,"another overlay's code untouched there");}
    // The banter pick: a party of different characters runs the game's own test; with copies a row qualifies only when
    // both of its characters are in the party.
    {R5900Context x{};put(rt,kBanterSite,kBanterWord);constexpr uint32_t row=0x6c0000,ids=0x6c0100;
     put(rt,row,0x0003000b);x.r[6].ud[0]=row;x.r[17].ud[0]=ids;x.r[21].ud[0]=4;
     for(uint32_t k=0;k<4;++k)put(rt,ids+4*k,k?0x20+k:0x0b);
     check(vp2s::nativeCheatSiteInstruction(&x,&rt,kBanterSite)==false,"different characters: the game's test");
     for(uint32_t k=0;k<4;++k)put(rt,ids+4*k,0x0b);x.r[11].ud[0]=7;
     check(vp2s::nativeCheatSiteInstruction(&x,&rt,kBanterSite)==true && x.r[11].ud[0]==1,"four Alicias: the Alicia-Rufus row does not qualify");
     put(rt,ids+4,3);check(vp2s::nativeCheatSiteInstruction(&x,&rt,kBanterSite)==true && x.r[11].ud[0]==0,"with Rufus it does");}
    // Issue #9: one hit fills the gauge (its clamp's bound becomes 0), one win masters a skill (progress 1000).
    {R5900Context x{};put(rt,0x3954f8,0x348596fd);put(rt,0x4139c0,0x348596fd);put(rt,0x3d09fc,0x02c2b021);
     for(const uint32_t pc:{0x3954f8u,0x4139c0u,0x3d09fcu})check(vp2s::nativeCheatSiteInstruction(&x,&rt,pc)==false,"gauge and skills as compiled with the cheats off");
     cheats.fullGauge=true;
     for(const uint32_t pc:{0x3954f8u,0x4139c0u}){x.r[5].ud[0]=7;check(vp2s::nativeCheatSiteInstruction(&x,&rt,pc)==true && x.r[5].ud[0]==0,"the gauge is full after a hit");}
     x.r[22].ud[0]=0x196b+40;x.r[2].ud[0]=12;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x3d09fc)==false,"each of the two cheats alone");
     cheats.fastSkills=true;check(vp2s::nativeCheatSiteInstruction(&x,&rt,0x3d09fc)==true && x.r[22].ud[0]==0x196b+1000,"a skill mastered in one battle");
     cheats.fullGauge=cheats.fastSkills=false;}
    // Keep my cheats (issue #9): off, nothing but the choice is written; on, the switches come back at the next start.
    {const auto file=std::filesystem::temp_directory_path()/"vp2s_cheats_check.ini";std::error_code gone;std::filesystem::remove(file,gone);
     const auto text=[&]{std::ifstream in(file);return std::string(std::istreambuf_iterator<char>(in),{});};
     const auto reset=[&]{for(const auto &s:vp2s::nativeCheatSwitches())cheats.*(s.flag)=false;
         cheats.infiniteHealth=cheats.weakEnemies=cheats.alwaysDrop=cheats.itemsAt90=false;cheats.campEntry=true;cheats.expMultiplier=1;};
     reset();vp2s::loadKeptCheats(file);check(!vp2s::keepCheats(),"cheats are not kept by default");
     cheats.infiniteHealth=true;vp2s::updateKeptCheats();check(!std::filesystem::exists(file),"nothing is written before the player asks");
     vp2s::setKeepCheats(true);cheats.noEncounters=true;cheats.expMultiplier=10;cheats.campEntry=false;cheats.setMoney=5;cheats.undying=true;vp2s::updateKeptCheats();
     check(text().find("undying")==std::string::npos && text().find("oney")==std::string::npos,"requests and test switches are not kept");
     cheats.setMoney=-1;cheats.undying=false;reset();vp2s::loadKeptCheats(file);
     check(vp2s::keepCheats() && cheats.infiniteHealth && cheats.noEncounters && cheats.expMultiplier==10 && !cheats.campEntry && !cheats.weakEnemies && !cheats.freeDash,"kept cheats come back, the others stay off");
     cheats.noEncounters=false;vp2s::updateKeptCheats();reset();vp2s::loadKeptCheats(file);check(cheats.infiniteHealth && !cheats.noEncounters,"a cheat turned off stays off");
     {std::ofstream out(file,std::ios::trunc);out<<"keep = on\nexpMultiplier = junk\nunknown = on\nfreeDash = on\n";}
     reset();vp2s::loadKeptCheats(file);check(cheats.freeDash && cheats.expMultiplier==1 && cheats.campEntry,"a damaged file: what can be read is taken");
     vp2s::setKeepCheats(false);vp2s::updateKeptCheats();reset();vp2s::loadKeptCheats(file);check(!vp2s::keepCheats() && !cheats.freeDash,"no longer kept");
     std::filesystem::remove(file,gone);vp2s::loadKeptCheats({});}
    std::printf("cheats: health, weak enemies, money, items and EXP keep the game's checksums; nothing written with cheats off\n");
    return 0;
}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
