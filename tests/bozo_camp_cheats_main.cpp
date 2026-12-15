// The camp menu's Cheats entry (bozo/native_camp_cheats.cpp) against a synthetic camp and menu laid out as the game's
// (mod003 463484 set-up, 462628 menu, 48dc70 layout rows): switch off, nothing changes; on, the ninth entry, its list
// variant, its mode's moves / toggles / cancel, and the refusals.
#include "native_camp_cheats.h"
#include "native_cheats.h"
#include "native_warp.h"
#include "bozo/ee/dispatcher.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
namespace {
void check(bool ok,const char *what){if(!ok)throw std::runtime_error(std::string("camp cheats assertion failed: ")+what);}
struct Host:bozo::ee::Host{
    void libraryCall(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("library");}
    void vu0Microprogram(bozo::ee::Dispatcher &,R5900Context *,uint32_t)override{throw std::runtime_error("VU");}
    void ioRead(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,uint64_t[2])override{throw std::runtime_error("device");}
    void ioWrite(bozo::ee::Dispatcher &,R5900Context *,uint32_t,uint32_t,const uint64_t[2])override{throw std::runtime_error("device");}
    void fault(bozo::ee::Dispatcher &,R5900Context *,const std::string &s)override{throw std::runtime_error(s);}
};
uint32_t word(Runtime &rt,uint32_t at){uint32_t v;std::memcpy(&v,rt.memory.hostPointer(at,4),4);return v;}
void put(Runtime &rt,uint32_t at,uint32_t v){std::memcpy(rt.memory.hostPointer(at,4),&v,4);}
void put16(Runtime &rt,uint32_t at,uint16_t v){std::memcpy(rt.memory.hostPointer(at,2),&v,2);}
std::string text(Runtime &rt,uint32_t at){
    std::string s;for(const auto *p=rt.memory.hostPointer(at,1);*p;++p)s+=*p==0x0e?' ':*p==0x19?'.':*p==0x0b?'-':*p<=0x0a?char('0'+*p-1):char(*p+0x1f);return s;}
using namespace vp2s::camp;
}
int main(){try{
    Host host;bozo::ee::Dispatcher d(host);auto &rt=d.runtime();auto &cheats=vp2s::nativeCheats();
    constexpr uint32_t campObject=0xc62a20,menu=0x106c350,feather=0x5a0000,help=0x5a1000,display=0x67f000,config=0x67f800,bank=4;
    // The layout rows 0..1 as shipped, the menu (vtable, position, variant 1 listing 8), the camp (bank, objects).
    const uint32_t rows[2][4]={{3,0xd7,9,0xa},{3,0xbe,8,0x13}};
    for(unsigned r=0;r<2;++r)for(unsigned k=0;k<4;++k)put(rt,kLayout+16*r+4*k,rows[r][k]);
    put(rt,menu+0x10,kMenuClass);put(rt,menu+0x2088,1);put(rt,menu+0x2080,8);put(rt,menu+0x40,0x41200000);put(rt,menu+0x44,0);
    put(rt,campObject+0x60,menu);put(rt,campObject+0x4c,feather);put(rt,campObject+0x54,help);put(rt,campObject+0x88,bank);put(rt,campObject+0xb8,1);
    // The pad configuration 4615a0 / 4618e8 read: confirm 0x2000 (cross), cancel 0x4000 (circle).
    put(rt,0x35e170,display);put(rt,display+0x814,config);put16(rt,config+0x14,0x2000^0x75fa);put16(rt,config+0x16,0x4000^0x5643);put16(rt,config+0xe,0x1806);
    const std::vector<uint8_t> before(rt.memory.flat(),rt.memory.flat()+0x2000000);
    // Switch off: the table pass writes nothing, the set-up keeps the game's map.
    cheats.campEntry=false;vp2s::applyCampCheatsTable(&rt);
    check(!std::memcmp(before.data(),rt.memory.flat(),before.size()),"the switch off wrote guest RAM");
    R5900Context c{};c.r[18].ud[0]=campObject;c.r[2].ud[0]=kGameMap;put(rt,campObject+0xc0,8);
    check(vp2s::nativeCampCheatsInstruction(&c,&rt,kSetupSite)==false && c.r[2].uw[0]==kGameMap && word(rt,campObject+0xc0)==8,"set-up with the switch off");
    check(!vp2s::nativeCampCheatsInstruction(&c,&rt,0x4634cc).has_value(),"another site claimed");
    // Switch on: row 1 lists nine (height 215), the set-up names the port's map and nine entries.
    cheats.campEntry=true;vp2s::applyCampCheatsTable(&rt);
    check(word(rt,kLayout+0x18)==9 && word(rt,kLayout+0x14)==0xd7 && word(rt,kLayout+8)==9,"row 1 lists nine, row 0 untouched");
    check(vp2s::nativeCampCheatsInstruction(&c,&rt,kSetupSite)==false && c.r[2].uw[0]==kMap && word(rt,campObject+0xc0)==9 && word(rt,kCampSlot)==campObject,"set-up");
    const uint8_t map[9]={1,2,3,4,6,7,8,9,10};check(!std::memcmp(rt.memory.hostPointer(kMap,9),map,9),"the nine-action map");
    put(rt,campObject+0xc4,kMap);put(rt,menu+0x2080,9);
    // The ninth label and the help line on Cheats; the eighth entry and other ids stay the game's.
    c.r[18].ud[0]=menu+kEntries+8*kEntrySize+kEntryText;c.r[17].ud[0]=kLabelId;c.r[19].ud[0]=bank;c.r[2].ud[0]=0x1234;
    vp2s::nativeCampCheatsInstruction(&c,&rt,kTextSite);check(c.r[2].uw[0]==kLabel && text(rt,kLabel)=="Cheats","ninth label");
    c.r[18].ud[0]=menu+kEntries+7*kEntrySize+kEntryText;c.r[2].ud[0]=0x1234;
    vp2s::nativeCampCheatsInstruction(&c,&rt,kTextSite);check(c.r[2].uw[0]==0x1234,"eighth label untouched");
    put(rt,campObject+0xc8,kAction);c.r[18].ud[0]=help+0x100;c.r[17].ud[0]=kHelpId;c.r[2].ud[0]=0x1234;
    vp2s::nativeCampCheatsInstruction(&c,&rt,kTextSite);check(c.r[2].uw[0]==kHelp && text(rt,kHelp)=="Turn cheats on or off.","help line");
    c.r[19].ud[0]=bank+1;c.r[2].ud[0]=0x1234;vp2s::nativeCampCheatsInstruction(&c,&rt,kTextSite);check(c.r[2].uw[0]==0x1234,"another bank untouched");
    // Confirm on Cheats: the list switches to variant 11, the camp to the Cheats mode, the confirm sound.
    R5900Context a{};a.r[17].ud[0]=campObject;
    check(vp2s::nativeCampCheatsInstruction(&a,&rt,kActionSite)==true && a.r[3].uw[0]==1,"the action site plays confirm");
    check(word(rt,menu+0x2088)==kVariant && word(rt,menu+0x2090)==4 && word(rt,campObject+0xd0)==uint32_t(-int32_t(kMode)),"list and mode switched");
    put(rt,campObject+0xc8,8);R5900Context b{};b.r[17].ud[0]=campObject;b.r[3].ud[0]=3;
    check(vp2s::nativeCampCheatsInstruction(&b,&rt,kActionSite)==false && b.r[3].uw[0]==3,"another action keeps the buzzer");
    put(rt,campObject+0xc8,kAction);
    // The layout row of variant 11 is the port's (9 rows shown from 0x25, height 215); variant 1 stays the table's.
    R5900Context r{};r.r[19].ud[0]=menu;r.r[4].ud[0]=0x1234;
    check(vp2s::nativeCampCheatsInstruction(&r,&rt,kRowSite)==true && r.r[4].uw[0]==kRow && word(rt,kRow+8)==kRows && kRows==9 && word(rt,kRow+4)==215,"variant 11 row");
    put(rt,menu+0x2088,1);r.r[4].ud[0]=0x1234;check(vp2s::nativeCampCheatsInstruction(&r,&rt,kRowSite)==false && r.r[4].uw[0]==0x1234,"variant 1 row");
    put(rt,menu+0x2088,kVariant);
    // The mode: the list idle (2090 = 0); down moves to row 2, confirm toggles weak enemies, cancel returns to the main list.
    put(rt,campObject+0xd0,kMode);put(rt,menu+0x2090,0);R5900Context m{};m.r[16].ud[0]=campObject;m.r[3].ud[0]=kMode;
    put16(rt,campObject+0x124,0x40);vp2s::nativeCampCheatsInstruction(&m,&rt,kModeSite);put16(rt,campObject+0x124,0);
    check(word(rt,kCursor)==2 && word(rt,menu+0x208c)==2 && word(rt,menu+0x2090)==3,"down moves to row 2");
    put(rt,menu+0x2090,0);cheats.weakEnemies=false;put16(rt,campObject+0x122,0x2000);
    vp2s::nativeCampCheatsInstruction(&m,&rt,kModeSite);put16(rt,campObject+0x122,0);
    check(cheats.weakEnemies && rowLabel(1)=="Foes 1 HP" && word(rt,campObject+0xe0)==1,"confirm toggles row 2");
    put16(rt,campObject+0x122,0x4000);vp2s::nativeCampCheatsInstruction(&m,&rt,kModeSite);
    check(word(rt,menu+0x2088)==1 && word(rt,campObject+0xd0)==uint32_t(-3) && word(rt,campObject+0xe0)==2,"cancel returns to the main list");
    cheats.weakEnemies=false;
    // EXP cycles x1 x2 x3 x5 x10 x1.
    cheats.expMultiplier=1;for(const int want:{2,3,5,10,100,1000,1}){confirmRow(2);check(cheats.expMultiplier==want,"EXP cycle");}
    // Issue #9: drops and items x90 toggle from rows 5 and 6.
    cheats.alwaysDrop=false;cheats.itemsAt90=false;confirmRow(4);confirmRow(5);
    check(cheats.alwaysDrop && cheats.itemsAt90 && rowLabel(4)=="Drops 100%" && rowLabel(5)=="Items x90 On","drops and items x90 on");
    confirmRow(4);confirmRow(5);check(!cheats.alwaysDrop && !cheats.itemsAt90 && rowLabel(4)=="Drops Off" && rowHelp(5)=="Items you own stay at 90.","and off");
    // The Einherjar row opens its list (variant 12, mode 0x21): nine names from Lwyn, Down past the ninth scrolls, Confirm
    // queues the game's own join (the row reads "joins"), a character in the roster reads "joined", Cancel goes back.
    check(rowLabel(einherjarEntry(),&rt)=="Einherjar" && einherjarEntry()==entries()-1 && entries()==9+vp2s::nativeCheatSwitches().size(),"Einherjar row label");
    // Party copies: two action rows after the first six (Confirm acts in runMode, confirmRow leaves every cheat alone).
    check(rowLabel(kCopyRow)=="Copy Leader" && rowLabel(kRemoveCopiesRow)=="Remove Copies" && rowHelp(kCopyRow)=="Copy the first party member.","copy rows");
    // Issue #6: the switches follow the first eight entries; a "no..." switch reads Off while on.
    cheats.infiniteAp=false;check(rowLabel(8)=="Inf AP Off" && rowHelp(8)=="AP never runs out in battle.","switch row off");
    confirmRow(8);check(cheats.infiniteAp && rowLabel(8)=="Inf AP On","confirm turns it on");confirmRow(8);check(!cheats.infiniteAp,"and off");
    {unsigned sun=0;for(unsigned k=0;k<vp2s::nativeCheatSwitches().size();++k)if(std::string(vp2s::nativeCheatSwitches()[k].name)=="noSun")sun=8+k;
     check(rowLabel(sun)=="Sun On","the sun shown");confirmRow(sun);check(cheats.noSun && rowLabel(sun)=="Sun Off","hidden");confirmRow(sun);}
    // Down past the ninth row scrolls the list; from the last entry Down wraps to the first; Up from the first to the last.
    {put(rt,campObject+0xd0,kMode);put(rt,menu+0x2088,kVariant);put(rt,kCursor,1);put(rt,kListScroll,0);put16(rt,campObject+0x122,0);
     auto move=[&](uint16_t v){put(rt,menu+0x2090,0);put16(rt,campObject+0x124,v);vp2s::nativeCampCheatsInstruction(&m,&rt,kModeSite);put16(rt,campObject+0x124,0);};
     for(unsigned k=0;k<8;++k)move(0x40);check(word(rt,kCursor)==9 && word(rt,kListScroll)==0,"down to the ninth row");
     move(0x40);check(word(rt,kCursor)==9 && word(rt,kListScroll)==1 && text(rt,0x82840)=="Foes Off","past it the list scrolls");
     for(unsigned k=0;k<entries();++k)move(0x40);check(word(rt,kListScroll)<=entries()-kRows,"scroll stays in range");
     put(rt,kCursor,1);put(rt,kListScroll,0);move(0x10);check(word(rt,kCursor)==9 && word(rt,kListScroll)==entries()-kRows,"up from the first wraps to the last");
     put(rt,kListScroll,0);put(rt,kCursor,1);}
    // Four party cards (class 167380 at camp +64..+70): what the page writes and gives back.
    for(unsigned k=0;k<4;++k){const uint32_t cd=0x700000+0x2000*k;put(rt,campObject+0x64+4*k,cd);put(rt,cd+0x458,11+k);put(rt,cd+0xac0,0x5b+k);put(rt,cd+0x1270,bank);
        *rt.memory.hostPointer(cd+0xb05,1)=1;*rt.memory.hostPointer(cd+0x9e8,1)=0;}
    put(rt,campObject+0xd0,kMode);put(rt,menu+0x2088,kVariant);put(rt,menu+0x2090,0);put(rt,kListScroll,entries()-kRows);put(rt,kCursor,kRows);put16(rt,campObject+0x122,0);
    put16(rt,campObject+0x122,0x2000);vp2s::nativeCampCheatsInstruction(&m,&rt,kModeSite);put16(rt,campObject+0x122,0);
    check(word(rt,menu+0x2088)==kEinVariant && word(rt,campObject+0xd0)==uint32_t(-int32_t(kEinMode)) && word(rt,kEinCursor)==1 && word(rt,kEinScroll)==0,"the list opens");
    check(word(rt,0x700000+0x458)==30 && word(rt,0x700000+0xac0)==30+0x43 && word(rt,0x706000+0x458)==33 && *rt.memory.hostPointer(0x700000+0xb05,1)==0 &&
          *rt.memory.hostPointer(0x700000+0x3b9,1)==1 && *rt.memory.hostPointer(0x700000+0x9e9,1)==1,"the cards show Lwyn .. Fraudir, stats hidden");
    put(rt,menu+0x2088,kEinVariant);r.r[19].ud[0]=menu;r.r[4].ud[0]=0x1234;
    check(vp2s::nativeCampCheatsInstruction(&r,&rt,kRowSite)==true && r.r[4].uw[0]==kEinRow && word(rt,kEinRow+8)==0 && word(rt,kEinRow+4)==0,"variant 12 row: no list rows");
    // The help line names the highlighted card's einherjar and what Confirm does.
    check(einherjarHelp(&rt,30)=="Confirm: Lwyn joins.","help on Lwyn");
    put(rt,campObject+0xd0,kEinMode);put(rt,menu+0x2090,0);R5900Context e{};e.r[16].ud[0]=campObject;e.r[3].ud[0]=kEinMode;
    const auto press=[&](uint16_t at,uint16_t v){put16(rt,campObject+at,v);vp2s::nativeCampCheatsInstruction(&e,&rt,kModeSite);put16(rt,campObject+at,0);put(rt,menu+0x2090,0);};
    // Down moves the feather over the four cards, then the cards scroll: five downs show Jessica .. Celes, Celes highlighted.
    for(int k=0;k<3;++k)press(0x124,0x40);
    check(word(rt,kEinCursor)==4 && word(rt,kEinScroll)==0 && word(rt,0x700000+0x458)==30,"down moves over the cards");
    for(int k=0;k<2;++k)press(0x124,0x40);
    check(word(rt,kEinCursor)==4 && word(rt,kEinScroll)==2 && word(rt,0x700000+0x458)==32 && word(rt,0x706000+0x458)==35,"past the fourth the cards scroll");
    check(!vp2s::nativeJoinPending(),"no join before confirm");
    press(0x122,0x2000);check(vp2s::nativeJoinQueued(35) && einherjarHelp(&rt,35)=="Crescent joins on the field." && word(rt,campObject+0xe0)==1,"confirm queues the join");
    press(0x122,0x2000);check(word(rt,campObject+0xe0)==3,"a queued one buzzes");
    for(int k=0;k<40;++k)press(0x124,0x40);check(word(rt,kEinScroll)<=36 && word(rt,kEinCursor)>=1 && word(rt,kEinCursor)<=4,"scroll stays in range");
    put(rt,kEinCursor,1);put(rt,kEinScroll,0);press(0x124,0x10);
    check(word(rt,kEinCursor)==4 && word(rt,kEinScroll)==36 && word(rt,0x706000+0x458)==69,"up from the first wraps to Woltar on the last card");
    {const auto w=vp2s::joinInstructions(32,7,9);
     check(w.size()==34 && w[16]==0x6c01 && w[17]==17 && w[12]==2 && w[22]==7 && w[30]==9,"join words: var1 = id - 30, 6c 17, vars restored");}
    constexpr uint32_t roster=0x660000;put(rt,0x1d3690+4,roster);put(rt,0x1d3690+0x44,2);
    put16(rt,roster+0x140,uint16_t(32^0x3f97^0x3b9a));put(rt,roster+0x140+0x1c,0);
    check(joined(&rt,32) && einherjarHelp(&rt,32)=="Richelle is in the party." && !joined(&rt,33) && einherjarName(53)=="Sha-kon","a joined einherjar reads joined");
    {R5900Context n{};n.r[18].ud[0]=0x700000+0x9ac;n.r[17].ud[0]=32+0x43;n.r[19].ud[0]=0x77;n.r[2].ud[0]=0x1234;
     vp2s::nativeCampCheatsInstruction(&n,&rt,kTextSite);check(text(rt,n.r[2].uw[0])=="Richelle - In party","a joined one's card reads In party");
     n.r[17].ud[0]=33+0x43;n.r[2].ud[0]=0x1234;vp2s::nativeCampCheatsInstruction(&n,&rt,kTextSite);check(n.r[2].uw[0]==0x1234,"another card keeps its name");}
    press(0x122,0x4000);
    check(word(rt,0x700000+0x458)==11 && word(rt,0x700000+0xac0)==0x5b && word(rt,0x706000+0x458)==14 && *rt.memory.hostPointer(0x700000+0xb05,1)==1 &&
          *rt.memory.hostPointer(0x700000+0x9e8,1)==1,"cancel gives the party its cards back");
    check(word(rt,menu+0x2088)==kVariant && word(rt,campObject+0xd0)==uint32_t(-int32_t(kMode)) && word(rt,kCursor)==kRows && word(rt,kListScroll)==entries()-kRows && word(rt,campObject+0xe0)==2,"cancel returns to Cheats");
    put(rt,menu+0x2088,kVariant);put(rt,campObject+0xd0,kMode);
    // Refusals: a set-up whose map is not the early game's.
    c.r[18].ud[0]=campObject;c.r[2].ud[0]=0x48db38;bool refused=false;
    try{vp2s::nativeCampCheatsInstruction(&c,&rt,kSetupSite);}catch(const std::runtime_error &){refused=true;}
    check(refused,"a foreign map refused");
    // With Sealstones: the set-up tail (4634d0) takes a copy of the map [1..9]; down from Data scrolls (cursor stays
    // on slot 9, the map names 2..10, slot k reads label k + 1, slot 9 "Cheats"); up from Items scrolls back.
    put(rt,menu+0x2088,0);put(rt,campObject+0xc4,kSealMap);put(rt,campObject+0xc0,9);
    R5900Context s{};s.r[18].ud[0]=campObject;
    check(vp2s::nativeCampCheatsInstruction(&s,&rt,kSealSetupSite)==false && word(rt,campObject+0xc4)==kSealMapCopy && word(rt,kScrolled)==0,"Sealstones set-up");
    R5900Context m2{};m2.r[17].ud[0]=campObject;m2.r[5].ud[0]=9;m2.r[16].ud[0]=1;
    vp2s::nativeCampCheatsInstruction(&m2,&rt,kScrollSite);
    const uint8_t up[9]={2,3,4,5,6,7,8,9,10};
    check(m2.r[16].uw[0]==9 && word(rt,kScrolled)==1 && !std::memcmp(rt.memory.hostPointer(kSealMapCopy,9),up,9),"down from Data scrolls");
    check(*rt.memory.hostPointer(menu+kEntries+3*kEntrySize+kEntryText+0x119,1)==1,"scrolling refreshes the labels");
    R5900Context t{};t.r[18].ud[0]=menu+kEntries+3*kEntrySize+kEntryText;t.r[6].ud[0]=kSealFirstLabel+3;
    vp2s::nativeCampCheatsInstruction(&t,&rt,kTextIdSite);check(t.r[6].uw[0]==kSealFirstLabel+4,"slot 4 reads the next label");
    t.r[6].ud[0]=0x30;vp2s::nativeCampCheatsInstruction(&t,&rt,kTextIdSite);check(t.r[6].uw[0]==0x30,"another id untouched");
    c.r[18].ud[0]=menu+kEntries+8*kEntrySize+kEntryText;c.r[17].ud[0]=kSealFirstLabel+8;c.r[19].ud[0]=bank;c.r[2].ud[0]=0x1234;
    vp2s::nativeCampCheatsInstruction(&c,&rt,kTextSite);check(c.r[2].uw[0]==kLabel,"scrolled slot 9 is Cheats");
    m2.r[5].ud[0]=3;m2.r[16].ud[0]=4;vp2s::nativeCampCheatsInstruction(&m2,&rt,kScrollSite);check(m2.r[16].uw[0]==4 && word(rt,kScrolled)==1,"an inner move keeps the scroll");
    m2.r[5].ud[0]=1;m2.r[16].ud[0]=9;vp2s::nativeCampCheatsInstruction(&m2,&rt,kScrollSite);
    check(m2.r[16].uw[0]==1 && word(rt,kScrolled)==0 && *rt.memory.hostPointer(kSealMapCopy,1)==1,"up from Items scrolls back");
    // Off again: row 1 back to the game's 8 / 190.
    cheats.campEntry=false;vp2s::applyCampCheatsTable(&rt);check(word(rt,kLayout+0x18)==8 && word(rt,kLayout+0x14)==0xbe,"row 1 restored");
    std::puts("camp cheats: off unchanged, entry, label, help, list, mode, einherjar row, refusals ok");
    return 0;
}catch(const std::exception &e){std::fprintf(stderr,"%s\n",e.what());return 1;}}
