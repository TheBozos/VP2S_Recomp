#include "native_cheats.h"
#include "native_env.h"
#include "native_camp_cheats.h"
#include "native_frame.h"
#include "native_sticks.h"
#include "native_widescreen.h"
#include <type_traits>
#if __has_include("bozo/net/rules.h")
#include "bozo/net/rules.h"
#endif
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <format>
#include <map>
#include <string>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
namespace vp2s {
const std::vector<NativeCheatSwitch> &nativeCheatSwitches(){
    using C=NativeCheats;
    static const std::vector<NativeCheatSwitch> list={
        {"infiniteAp",&C::infiniteAp,"Infinite AP and attacks","Inf AP","AP never runs out in battle."},
        {"cheapSkills",&C::cheapSkills,"Attacks and spells cost 1 AP","1 AP Skills","Attacks and spells cost 1 AP."},
        {"cheapHeavenly",&C::cheapHeavenly,"Heavenly Punishment costs 15 AP","Heavenly 15","Heavenly Punishment 15 AP."},
        {"freeDash",&C::freeDash,"Dashing costs no AP","Free Dash","Dashing costs no AP."},
        {"menuAlways",&C::menuAlways,"Battle menu always available","Menu Ready","No wait for the battle menu."},
        {"autoAttack",&C::autoAttack,"Auto attack","Auto Attack","The party attacks by itself."},
        {"crystals40k",&C::crystals40k,"40000 crystals per battle","Crystal 40k","40000 crystals per battle."},
        {"fullGauge",&C::fullGauge,"Special attack gauge full after one hit","Full Gauge","One hit fills the special gauge."},
        {"fastSkills",&C::fastSkills,"Skills mastered in one battle","Fast Skills","One win masters equipped skills."},
        {"lateCharacters",&C::lateCharacters,"Late-game characters allowed early","Late Chars","Late characters fight early."},
        {"noEncounters",&C::noEncounters,"No encounters (Elusive Air Law)","Encounters","Turn random battles off."},
        {"infinitePhotons",&C::infinitePhotons,"No photon limit","Inf Photons","No limit of 3 photons."},
        {"party36",&C::party36,"36 characters, not 33","36 Members","Up to 36 characters."},
        {"equipAll",&C::equipAll,"Everyone equips everything","Equip All","Anyone equips anything."},
        {"dupeAttacks",&C::dupeAttacks,"Same attack set more than once","Dupe Attack","Set an attack more than once."},
        {"skillPoints36",&C::skillPoints36,"36 skill points","36 SP","Characters get 36 SP."},
        {"sealstoneSwaps",&C::sealstoneSwaps,"No limit on sealstone withdrawals","Seal Swaps","No sealstone withdrawal limit."},
        {"unlockSealstones",&C::unlockSealstones,"Restoring a sealstone restores them all","All Seals","Restore one to restore all."},
        {"keepCharacters",&C::keepCharacters,"The story no longer removes characters","Keep Party","The story removes no one."},
        {"floatCircle",&C::floatCircle,"Hold Circle to float (field: jump, then hold)","Circle Fly","Jump then hold Circle to float."},
        {"weaponMods",&C::weaponMods,"Stronger Ether Laser, Ether set, Angel Slayer, Gungnir, Bloody Murder","Weapon Mods","Stronger legendary weapons."},
        {"noAliciaShadow",&C::noAliciaShadow,"No Alicia's shadow","Lead Shadow","Show or hide the leader shadow."},
        {"noShadows",&C::noShadows,"No other shadows","Shadows","Show or hide other shadows."},
        {"noSkyBloom",&C::noSkyBloom,"No bright sky and blur","Sky Bloom","Show or hide sky glow and blur."},
        {"noSun",&C::noSun,"No sun","Sun","Show or hide the sun."},
        {"noOverlay",&C::noOverlay,"No screen overlay","Overlay","Show or hide the screen overlay."},
        {"noForestFilter",&C::noForestFilter,"No Lost Forest purple filter","Forest Tint","Lost Forest purple filter."},
        {"noFoliageShadows",&C::noFoliageShadows,"No Lost Forest foliage shadows","Leaf Shadow","Lost Forest foliage shadows."},
    };
    return list;
}
namespace {
std::atomic<bool> keepThem{false};
std::filesystem::path keptFile;   // set once before the game runs
std::string keptText;             // what the file holds, as keptCheatsText writes it
// The player's on / off choices under the names the file uses.
template<class F> void eachKept(NativeCheats &c,F &&f){
    f("campEntry",c.campEntry);f("infiniteHealth",c.infiniteHealth);f("weakEnemies",c.weakEnemies);
    f("alwaysDrop",c.alwaysDrop);f("itemsAt90",c.itemsAt90);
    for(const auto &s:nativeCheatSwitches())f(s.name,c.*(s.flag));
}
std::string keptCheatsText(){
    auto &c=nativeCheats();
    std::string t=std::string("# F2 > Cheats > Keep my cheats: on, the cheats below are on again at the next start.\nkeep = ")+(keepThem?"on":"off")+"\n";
    if(!keepThem)return t;
    t+="expMultiplier = "+std::to_string(c.expMultiplier.load())+"\n";
    eachKept(c,[&](const char *name,const std::atomic<bool> &on){t+=std::string(name)+" = "+(on?"on":"off")+"\n";});
    return t;
}
}
bool keepCheats(){return keepThem;}
void setKeepCheats(bool on){keepThem=on;}
void loadKeptCheats(const std::filesystem::path &file){
    keptFile=file;keepThem=false;
    std::map<std::string,std::string> values;
    {std::ifstream in(file);std::string line;
     const auto trim=[](std::string t){const auto a=t.find_first_not_of(" \t\r"),b=t.find_last_not_of(" \t\r");return a==std::string::npos?std::string():t.substr(a,b-a+1);};
     while(std::getline(in,line)){const auto eq=line.find('=');if(line.empty() || line[0]=='#' || eq==std::string::npos)continue;
         values[trim(line.substr(0,eq))]=trim(line.substr(eq+1));}}
    if(values["keep"]=="on"){
        keepThem=true;auto &c=nativeCheats();std::string on;
        if(const int m=std::atoi(values["expMultiplier"].c_str());m>=1){c.expMultiplier=std::min(m,1000);if(m>1)on+=" expMultiplier";}
        eachKept(c,[&](const char *name,std::atomic<bool> &flag){const auto v=values.find(name);if(v==values.end())return;
            flag=v->second=="on";if(flag && &flag!=&c.campEntry)on+=std::string(" ")+name;});
        std::fprintf(stderr,"[vp2s:cheats] kept from the last time:%s\n",on.empty()?" none":on.c_str());
    }
    keptText=keptCheatsText();
}
void updateKeptCheats(){
    if(keptFile.empty())return;
    auto now=keptCheatsText();if(now==keptText)return;
    keptText=std::move(now);   // a folder that cannot be written is tried again at the next change, not every frame
    std::ofstream out(keptFile,std::ios::trunc);out<<keptText;out.flush();
    if(!out)std::fprintf(stderr,"[vp2s:cheats] the kept cheats could not be written\n");
}
bool onlineSession(){
#if __has_include("bozo/net/rules.h")
    return bozo::net::live();
#else
    return false;
#endif
}
namespace {
NativeCheats &sessionCheats(){static NativeCheats c;return c;}
SessionSettings &sessionValues(){static SessionSettings s;return s;}
std::atomic<bool> sessionRequest{false};
// Every switch (not the requests nor the values read back for the panel), in a fixed order: the state's layout.
template<class C,class F> void eachSwitch(C &c,F &&f){
    f(c.infiniteHealth);f(c.weakEnemies);f(c.strongParty);f(c.undying);f(c.soulCrush);f(c.allItems);f(c.defeatEnemies);f(c.fellEnemies);
    f(c.campEntry);f(c.expMultiplier);f(c.alwaysDrop);f(c.itemsAt90);f(c.infiniteAp);f(c.freeDash);f(c.cheapSkills);f(c.cheapHeavenly);
    f(c.menuAlways);f(c.autoAttack);f(c.lateCharacters);f(c.crystals40k);f(c.noEncounters);f(c.infinitePhotons);f(c.party36);f(c.equipAll);
    f(c.dupeAttacks);f(c.skillPoints36);f(c.sealstoneSwaps);f(c.unlockSealstones);f(c.keepCharacters);f(c.floatCircle);f(c.weaponMods);
    f(c.noAliciaShadow);f(c.noShadows);f(c.noSkyBloom);f(c.noSun);f(c.noOverlay);f(c.noForestFilter);f(c.noFoliageShadows);
    f(c.fullGauge);f(c.fastSkills);   // new ones at the end: a state's list is read by place
}
std::vector<int64_t> switchValues(NativeCheats &c){std::vector<int64_t> v;eachSwitch(c,[&](auto &s){v.push_back(int64_t(s.load()));});return v;}
SessionSettings ownSettings(){return {gameRate(),stickDeadZone(),widescreenStretched()};}
}
const NativeCheats &activeCheats(){return onlineSession()?sessionCheats():nativeCheats();}
bool onlineGuest(){
#if __has_include("bozo/net/rules.h")
    return bozo::net::guest();
#else
    return false;
#endif
}
namespace {
// One-shot requests (money, items, party copies): this machine's own outside a session; in one only the host takes
// them (then resyncs, noteSessionRequest), a guest's wait.
bool requestsHere(){
#if __has_include("bozo/net/rules.h")
    return !bozo::net::guest();
#else
    return true;
#endif
}
template<class T,class V> V takeRequest(std::atomic<T> &request,V none){
    if(!requestsHere())return none;
    const V v=V(request.exchange(none));
    if(v!=none && onlineSession())noteSessionRequest();
    return v;
}
}
const SessionSettings &sessionSettings(){return sessionValues();}
NativeCheats &campCheats(){return onlineSession()?sessionCheats():nativeCheats();}
void campCheatsChanged(){
#if __has_include("bozo/net/rules.h")
    if(!onlineSession() || bozo::net::guest())return;
#else
    return;
#endif
    const auto now=switchValues(sessionCheats());size_t k=0;
    eachSwitch(nativeCheats(),[&](auto &s){s.store(static_cast<std::remove_cvref_t<decltype(s.load())>>(now[k++]));});
}
void noteSessionRequest(){sessionRequest.store(true);}
void serializeSessionSettings(bozo::state::Archive &a){
    auto &session=sessionCheats();auto &values=sessionValues();
    if(!a.loading()){   // the host's capture (or a player's own save): the session takes this machine's settings now
        const auto own=switchValues(nativeCheats());size_t k=0;eachSwitch(session,[&](auto &s){s.store(static_cast<std::remove_cvref_t<decltype(s.load())>>(own[k++]));});
        values=ownSettings();sessionRequest.store(false);}
    auto list=switchValues(session);int32_t rate=values.gameRate,zone=values.deadZone;bool stretched=values.stretched;
    bozo::state::fields(a,list,rate,zone,stretched);
    if(a.loading()){size_t k=0;eachSwitch(session,[&](auto &s){if(k<list.size())s.store(static_cast<std::remove_cvref_t<decltype(s.load())>>(list[k]));++k;});
        values={rate,zone,stretched};sessionRequest.store(false);}
}
std::string sessionChange(){
    if(!onlineSession())return {};
    if(sessionRequest.load())return "a cheat action";
    const auto own=ownSettings(),&s=sessionValues();
    if(own.gameRate!=s.gameRate)return std::format("game rate {} -> {}",s.gameRate,own.gameRate);
    if(own.deadZone!=s.deadZone)return std::format("dead zone {} -> {}",s.deadZone,own.deadZone);
    if(own.stretched!=s.stretched)return std::format("16:9 style {} -> {}",s.stretched?"stretched":"pillarbox",own.stretched?"stretched":"pillarbox");
    const auto a=switchValues(sessionCheats()),b=switchValues(nativeCheats());
    for(size_t k=0;k<a.size() && k<b.size();++k)if(a[k]!=b[k])return std::format("cheat switch {} {} -> {}",k,a[k],b[k]);
    return a.size()!=b.size()?std::string("cheat list"):std::string();
}
uint64_t sessionSettingsDigest(){
    const auto &s=sessionValues();uint64_t h=14695981039346656037ull;
    const auto mix=[&](int64_t v){for(int i=0;i<8;++i){h^=uint8_t(uint64_t(v)>>(8*i));h*=1099511628211ull;}};
    mix(s.gameRate);mix(s.deadZone);mix(s.stretched);for(const auto v:switchValues(sessionCheats()))mix(v);
    return h;
}
bool sessionResyncWanted(){return !sessionChange().empty();}
NativeCheats &nativeCheats(){
    static NativeCheats cheats;
    static const bool fromEnvironment=[]{
        // Headless tests: VP2S_CHEAT_INFINITE_HEALTH=1.
        if(const char *v=VP2S_ENV("VP2S_CHEAT_INFINITE_HEALTH"))cheats.infiniteHealth=v[0]=='1';
        if(const char *v=VP2S_ENV("VP2S_CHEAT_WEAK_ENEMIES"))cheats.weakEnemies=v[0]=='1';
        if(const char *v=VP2S_ENV("VP2S_CHEAT_STRONG_PARTY"))cheats.strongParty=uint32_t(std::clamp(std::atol(v),0L,99999L));
        if(const char *v=VP2S_ENV("VP2S_CHEAT_UNDYING"))cheats.undying=v[0]=='1';
        if(const char *v=VP2S_ENV("VP2S_CHEAT_ALL_ITEMS"))cheats.allItems=std::clamp(std::atoi(v),0,99);
        if(const char *v=VP2S_ENV("VP2S_CHEAT_SOUL_CRUSH"))cheats.soulCrush=std::clamp(std::atoi(v),0,100);
        if(const char *v=VP2S_ENV("VP2S_CHEAT_DEFEAT_ENEMIES")){cheats.defeatEnemies=v[0]=='1' || v[0]=='2';cheats.fellEnemies=v[0]=='2';}
        if(const char *v=VP2S_ENV("VP2S_CHEAT_MONEY"))cheats.setMoney=std::strtoll(v,nullptr,10);
        if(const char *v=VP2S_ENV("VP2S_CHEAT_MENU"))cheats.campEntry=v[0]=='1';
        if(const char *v=VP2S_ENV("VP2S_CHEAT_EXP"))cheats.expMultiplier=std::atoi(v);
        if(const char *v=VP2S_ENV("VP2S_CHEAT_ALWAYS_DROP"))cheats.alwaysDrop=v[0]=='1';
        if(const char *v=VP2S_ENV("VP2S_CHEAT_ITEMS_90"))cheats.itemsAt90=v[0]=='1';
        // Issue #6 switches, VP2S_CHEAT_SITES=infiniteAp,noSun,...
        if(const char *v=VP2S_ENV("VP2S_CHEAT_SITES")){const std::string list=std::string(",")+v+",";
            for(const auto &sw:nativeCheatSwitches())if(list.find(std::string(",")+sw.name+",")!=std::string::npos)cheats.*(sw.flag)=true;}
        // Party copies for tests: VP2S_CHEAT_COPY=<from>:<slot>[,...] (roster index, party slot 0..3 or -1 for the
        // reserve), applied one per frame once the roster is loaded (copyRequests()).
        if(const char *v=VP2S_ENV("VP2S_CHEAT_GIVE")){char *end=nullptr;cheats.giveItem=int(std::strtol(v,&end,0));
            cheats.giveCount=end && *end==':'?int(std::strtol(end+1,nullptr,0)):99;}
        return true;}();
    (void)fromEnvironment;return cheats;
}
namespace {
bool readWord(Runtime *rt,uint32_t at,uint32_t &v){const auto *p=rt->memory.hostPointer(at,4);if(!p || at<0x100000 || at>0x1fffffc)return false;std::memcpy(&v,p,4);return true;}
void writeWord(Runtime *rt,uint32_t at,uint32_t v){if(auto *p=rt->memory.hostPointer(at,4))std::memcpy(p,&v,4);}
// HP checksum +18 = +1c ^ ((+10 + 0x1d9) ^ (+08 + +0c)): what the game's HP setter writes after +10.
uint32_t hpChecksum(uint32_t base,uint32_t maxHp,uint32_t hp,uint32_t salt){return salt^((hp+0x1d9)^(base+maxHp));}
// A live party member's record: party kind, valid HP checksum, not fallen (flag 0x20). Its HP becomes its
// maximum, and the checksum is rewritten as the game rewrites it, so the anti-cheat checks still pass.
void restoreHealth(Runtime *rt,uint32_t record){
    uint32_t base,maxHp,hp,check,salt;const auto *kind=rt->memory.hostPointer(record+0x5a,1);const auto *flags=rt->memory.hostPointer(record+0x62,2);
    if(!kind || !flags || ((*kind^party::kKindKey)&3)!=1)return;
    if(!readWord(rt,record+0x8,base) || !readWord(rt,record+0xc,maxHp) || !readWord(rt,record+0x10,hp) || !readWord(rt,record+0x18,check) || !readWord(rt,record+0x1c,salt))return;
    if(hpChecksum(base,maxHp,hp,salt)!=check)return;   // not a consistent record: leave it to the game
    uint16_t f;std::memcpy(&f,flags,2);if((f^party::kFlagsKey)&0x20)return;   // fallen: no revival under the battle's feet
    const uint32_t full=(maxHp^party::kMaxHpKey)^party::kHpKey;
    if(full==hp)return;
    writeWord(rt,record+0x10,full);writeWord(rt,record+0x18,hpChecksum(base,maxHp,full,salt));
}
// Undying (test sweeps): a party battle record with flag 0x0002, 0x0800 (incapacitating statuses: battles 0x63, 0xcb)
// or 0x0020 (fallen) loses them, under the flags checksum
// +14 = +1c ^ (+04 ^ (+62 + +30)) (the raw +62 halfword), and its HP is back at its maximum under +18.
void undie(Runtime *rt,uint32_t record){
    const auto *kind=rt->memory.hostPointer(record+0x5a,1);auto *flags=rt->memory.hostPointer(record+0x62,2);
    if(!kind || !flags || ((*kind^party::kKindKey)&3)!=1)return;
    uint32_t exp,check,salt,extra,base,maxHp,hp,hpCheck;
    if(!readWord(rt,record+4,exp) || !readWord(rt,record+0x14,check) || !readWord(rt,record+0x1c,salt) || !readWord(rt,record+0x30,extra) ||
       !readWord(rt,record+0x8,base) || !readWord(rt,record+0xc,maxHp) || !readWord(rt,record+0x10,hp) || !readWord(rt,record+0x18,hpCheck))return;
    uint16_t raw;std::memcpy(&raw,flags,2);
    if((salt^(exp^(uint32_t(raw)+extra)))!=check || hpChecksum(base,maxHp,hp,salt)!=hpCheck)return;   // not consistent: leave it
    const uint16_t f=raw^party::kFlagsKey;if(!(f&0x822))return;
    const uint16_t cleared=uint16_t((f&~0x822)^party::kFlagsKey);std::memcpy(flags,&cleared,2);
    writeWord(rt,record+0x14,salt^(exp^(uint32_t(cleared)+extra)));
    const uint32_t full=(maxHp^party::kMaxHpKey)^party::kHpKey;writeWord(rt,record+0x10,full);writeWord(rt,record+0x18,hpChecksum(base,maxHp,full,salt));
}
// Strong party (test sweeps): a live party member's battle record gets base and max HP `value` and full HP, the +18
// checksum rewritten over all three (it sums +08 and +0c).
void strengthen(Runtime *rt,uint32_t record,uint32_t value){
    uint32_t base,maxHp,hp,check,salt;const auto *kind=rt->memory.hostPointer(record+0x5a,1);const auto *flags=rt->memory.hostPointer(record+0x62,2);
    if(!kind || !flags || ((*kind^party::kKindKey)&3)!=1)return;
    if(!readWord(rt,record+0x8,base) || !readWord(rt,record+0xc,maxHp) || !readWord(rt,record+0x10,hp) || !readWord(rt,record+0x18,check) || !readWord(rt,record+0x1c,salt))return;
    if(hpChecksum(base,maxHp,hp,salt)!=check)return;
    uint16_t f;std::memcpy(&f,flags,2);if((f^party::kFlagsKey)&0x20)return;
    const uint32_t b=value^party::kBaseMaxHpKey,m=value^party::kMaxHpKey,h=value^party::kHpKey;
    if(b==base && m==maxHp && h==hp)return;
    writeWord(rt,record+0x8,b);writeWord(rt,record+0xc,m);writeWord(rt,record+0x10,h);writeWord(rt,record+0x18,hpChecksum(b,m,h,salt));
}
}
// The party's general record (the game-data manager's [1d3690], 0x130 bytes): money at +6c (XOR kMoneyKey, at
// most 99 999 999) under the record's hash at +18, seeded by +04 over bytes +24..+d5 (mod003 3d7a40, also its
// check at 3d7a94): h = (byte << 8) + ((h * 0x343fd + 0x269ec3) >> 1).
static uint32_t generalHash(Runtime *rt,uint32_t record){
    uint32_t h;if(!readWord(rt,record+4,h))return 0;const auto *bytes=rt->memory.hostPointer(record+0x24,0xd6-0x24);if(!bytes)return 0;
    for(unsigned i=0;i<0xd6-0x24;++i)h=(uint32_t(bytes[i])<<8)+((h*0x343fdu+0x269ec3u)>>1);
    return h;
}
static void applyMoney(Runtime *rt){
    auto &cheats=nativeCheats();uint32_t record,value,hash;
    if(!readWord(rt,0x1d3690,record) || !readWord(rt,record+0x6c,value) || !readWord(rt,record+0x18,hash) || generalHash(rt,record)!=hash){cheats.money=-1;return;}
    auto wanted=takeRequest(cheats.setMoney,int64_t(-1));
    if(onlineSession())if(const auto camp=sessionCheats().setMoney.exchange(-1);camp>=0)wanted=camp;   // the camp page's, on every machine
    if(wanted>=0){value=uint32_t(std::min<int64_t>(wanted,party::kMoneyMax))^party::kMoneyKey;writeWord(rt,record+0x6c,value);writeWord(rt,record+0x18,generalHash(rt,record));}
    cheats.money=value^party::kMoneyKey;
}
// Items: a requested count written into the item's inventory slot (0 empties it), at most the item's own stack
// limit; then the counts read back for the panel. The slots are checked to be the identity layout first.
static void applyItems(Runtime *rt){
    auto &cheats=nativeCheats();uint32_t inventory,table,first,second;
    if(!readWord(rt,party::kInventory,inventory) || !readWord(rt,party::kItemTable,table) || !readWord(rt,inventory,first) ||
       !readWord(rt,inventory+4,second) || (first&0xffff)!=0 || (second&0xffff)!=1){cheats.inventoryKnown=false;return;}
    const int id=takeRequest(cheats.giveItem,-1);
    if(id>=0 && unsigned(id)<NativeCheats::kItems){
        const auto *limit=rt->memory.hostPointer(table+uint32_t(id)*0x38+0x30,1);
        const int count=std::clamp(cheats.giveCount.load(),0,limit && *limit?int(*limit):99);
        writeWord(rt,inventory+4u*uint32_t(id),count?(1u<<24)|(uint32_t(count)<<16)|uint32_t(id):uint32_t(id));}
    if(activeCheats().itemsAt90)
        for(unsigned i=0;i<0x2ee;++i){
            if((i>=0x2a2 && i<=0x2a7) || i==0x2b1)continue;   // key items, as the pnach's list
            uint32_t slot=0;if(!readWord(rt,inventory+4*i,slot) || (slot&0xffff)!=i)continue;
            const int now=int((slot>>16)&0xff);if(!now)continue;   // only items held
            const auto *limit=rt->memory.hostPointer(table+i*0x38+0x30,1);
            const int count=std::min(90,limit && *limit?int(*limit):99);
            if(now<count)writeWord(rt,inventory+4*i,(1u<<24)|(uint32_t(count)<<16)|i);}
    if(const int all=activeCheats().allItems;all>0){
        static std::array<uint8_t,NativeCheats::kItems> held{};
        for(unsigned i=0;i<NativeCheats::kItems;++i){
            const auto *limit=rt->memory.hostPointer(table+i*0x38+0x30,1);if(!limit || !*limit)continue;
            const int count=std::min(all,int(*limit));uint32_t slot=0;readWord(rt,inventory+4*i,slot);
            const int now=(slot&0xffff)==i?int((slot>>16)&0xff):0;
            if(held[i]==count && now<count)std::fprintf(stderr,"[vp2s:cheats] item used: %03x (%d left)\n",i,now);
            held[i]=uint8_t(count);
            if(now!=count)writeWord(rt,inventory+4*i,(1u<<24)|(uint32_t(count)<<16)|i);}}
    for(unsigned i=0;i<NativeCheats::kItems;++i){uint32_t slot=0;readWord(rt,inventory+4*i,slot);cheats.counts[i]=(slot&0xffff)==i?uint8_t(slot>>16):0;}
    cheats.inventoryKnown=true;
}
// EXP (user 2026-12-08: x10 left the party's "next" EXP negative). Multiplying a rise of the persistent records after
// the battle raised the EXP past the level the game had already settled (level-ups are decided in the grant, 2f6180),
// so the menu's next = threshold(level + 1) - EXP went below 0. Multiplied at each character's grant next (da2844c), the
// levels followed but the results screen still showed the battle's own total (user: "the exp cheat doesn't work"). The
// battle's total is multiplied now, as the game stores it (+42c, before its checksum): the screen shows it and the
// grants split it.
std::optional<bool> nativeExpTotalInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x3d4134)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native EXP total site has no CPU record");
    uint32_t instruction=0;if(!readWord(rt,pc,instruction) || instruction!=0x00861026)return false;   // another overlay's code
    const int multiplier=std::clamp(activeCheats().expMultiplier.load(),1,1000);
    const auto total=int32_t(c->r[4].uw[0]);
    constexpr int64_t kMost=0x75584b-0x2e76b;   // the game's own clamp just before (3d4118..3d4130)
    if(multiplier>1 && total>0){const auto scaled=std::min<int64_t>(int64_t(total)*multiplier,kMost);c->r[4].ud[0]=uint64_t(scaled);
        std::fprintf(stderr,"[vp2s:cheats] EXP x%d on the battle's total: %d -> %lld\n",multiplier,int(total),(long long)scaled);}
    else{static const bool trace=VP2S_ENV("VP2S_CHEAT_EXP_TRACE")!=nullptr;if(trace)std::fprintf(stderr,"[vp2s:cheats] battle's EXP total %d, multiplier x%d\n",int(total),multiplier);}
    return false;
}
// Drops (issue #9, the pnach codes D0410CC4 / D03E2EC8 as native sites).
std::optional<bool> nativeDropInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc!=0x410cc0 && pc!=0x3e2ec4)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native drop site has no CPU record");
    uint32_t instruction=0;
    if(!readWord(rt,pc,instruction) || instruction!=(pc==0x410cc0?0x0050082bu:0x24030459u))return false;   // another overlay's code
    static const bool trace=VP2S_ENV("VP2S_CHEAT_DROP_TRACE")!=nullptr;
    if(trace)std::fprintf(stderr,"[vp2s:cheats] %s: %s\n",pc==0x410cc0?"enemy drop roll":"bonus item grade",
                          pc==0x410cc0?(c->r[2].uw[0]<c->r[16].uw[0]?"drops":"no drop"):(c->r[4].uw[0]==0x459?"given":"not given"));
    if(!activeCheats().alwaysDrop)return false;
    if(trace)std::fprintf(stderr,"[vp2s:cheats] forced by the drop cheat\n");
    if(pc==0x410cc0)c->r[16].ud[0]=0x12af98;   // above every roll (mod 0x12af98): `sltu at, v0, s0` is 1, the item drops
    else c->r[4].ud[0]=0x459;                  // the grade test 3e2ec8 passes: the bonus item is given
    return false;
}
// Issue #6 sites. Each acts as the pnach's patched instruction would (return true: the original is replaced), or sets
// the register a patched branch tests in the instruction just before it (the branch then goes the pnach's way).
namespace {
using Flag=std::atomic<bool> NativeCheats::*;
struct CheatSite { uint32_t pc,word; Flag flag; const char *name; };
constexpr CheatSite kCheatSites[]={
    // mod028 (battle). The AP stores: +22 holds AP ^ 2839 - a0b (3a8ca0 a dash, 405e18 / 41a00c an action): skipped.
    {0x3a8ca0,0xa4a80022,&NativeCheats::freeDash,"dash AP store"},
    {0x405e18,0xa4e30022,&NativeCheats::infiniteAp,"AP store"},
    {0x41a00c,0xa5030022,&NativeCheats::infiniteAp,"AP store"},
    {0x41a368,0xdfbf0040,&NativeCheats::infiniteAp,"action allowed (41a250)"},
    {0x41a528,0x2442ff67,&NativeCheats::cheapSkills,"battle skill AP cost"},
    {0x371cb0,0x3063ffff,&NativeCheats::menuAlways,"battle menu cooldown"},
    {0x46e59c,0x3063ffff,&NativeCheats::menuAlways,"battle menu cooldown"},
    {0x3a0018,0x00821024,&NativeCheats::autoAttack,"attack button"},
    {0x398e10,0x00031ffe,&NativeCheats::lateCharacters,"late-game character check"},
    {0x3d39ec,0x2610d98a,&NativeCheats::crystals40k,"crystal reward"},
    {0x3954f8,0x348596fd,&NativeCheats::fullGauge,"special gauge"},
    {0x4139c0,0x348596fd,&NativeCheats::fullGauge,"special gauge"},
    {0x3d09fc,0x02c2b021,&NativeCheats::fastSkills,"skill progress"},
    // mod001 (resident): the AP cost of an attack (306754) and of a spell (3067b4).
    {0x306754,0x2442ffd9,&NativeCheats::cheapSkills,"attack AP cost"},
    {0x3067b4,0x2442ff93,&NativeCheats::cheapSkills,"spell AP cost"},
    // mod003 (field).
    {0x41cb1c,0x02a0202d,&NativeCheats::noEncounters,"encounter gauge"},
    {0x413c08,0x2a020003,&NativeCheats::infinitePhotons,"photon limit"},
    {0x3b5e58,0x2a620021,&NativeCheats::party36,"party size limit"},
    // mod014 (Equip), mod018 (attack sets), mod022 (skills), mod024 (sealstones).
    {0x49d758,0x30a500ff,&NativeCheats::equipAll,"can equip"},
    {0x49d764,0x00000000,&NativeCheats::equipAll,"can equip"},
    {0x499af0,0x28a30004,&NativeCheats::dupeAttacks,"attack already set"},
    {0x496314,0x2861000d,&NativeCheats::skillPoints36,"skill points cap"},
    {0x496320,0x2403000c,&NativeCheats::skillPoints36,"skill points"},
    {0x49e094,0x92030002,&NativeCheats::sealstoneSwaps,"withdrawals left"},
    {0x4a0158,0x92230002,&NativeCheats::sealstoneSwaps,"withdrawals left"},
    {0x4a0bc8,0x8063135f,&NativeCheats::sealstoneSwaps,"withdrawal allowed"},
    {0x4a1420,0x92440002,&NativeCheats::sealstoneSwaps,"withdrawals left"},
    {0x49a6ac,0x0002143f,&NativeCheats::unlockSealstones,"restored sealstone"},
    {0x49a934,0x826205e8,&NativeCheats::unlockSealstones,"restore all sealstones"},
    {0x3bb5c8,0x0100282d,&NativeCheats::keepCharacters,"party member removal"},
    // mod001 graphics.
    {0x2b7c68,0x0283082a,&NativeCheats::noAliciaShadow,"Alicia's shadow"},
    {0x246c24,0x46010036,&NativeCheats::noShadows,"shadows"},
    {0x2dbe1c,0x9023dfa4,&NativeCheats::noSkyBloom,"sky bloom and blur"},
    {0x256158,0x4600a034,&NativeCheats::noSun,"sun"},
    {0x220634,0x928305a4,&NativeCheats::noOverlay,"screen overlay"},
    {0x2e0bec,0x90238980,&NativeCheats::noForestFilter,"Lost Forest filter"},
    {0x23e1a4,0x0040802d,&NativeCheats::noFoliageShadows,"Lost Forest foliage shadows"},
};
void setReg(R5900Context *c,unsigned r,int64_t v){c->r[r].ud[0]=uint64_t(v);}
int64_t reg(const R5900Context *c,unsigned r){return int64_t(c->r[r].ud[0]);}
}
std::optional<bool> nativeCheatSiteInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(pc==party::kDuplicateCheckSite){
        // The battle's duplicate check: `xor v1, a1, v1` gives member a2's id, which the `bne a3, v1` after it compares
        // with member t5's; equal, the game loops forever (3af1f8). Party copies are the same character on purpose, so the
        // ids read as different. Only copies make two party records with one id: the normal game never reaches it, and a
        // save with copies still starts its battles when the panel's cheats are off (they are not saved).
        if(!c || !rt)throw std::runtime_error("native duplicate check site has no CPU record");
        uint32_t instruction=0;
        if(!readWord(rt,pc,instruction) || instruction!=party::kDuplicateCheckWord)return false;   // another overlay's code
        const uint64_t id=c->r[5].ud[0]^c->r[3].ud[0];
        if(id!=c->r[7].ud[0]){c->r[3].ud[0]=id;return true;}
        static std::atomic<bool> told{false};
        if(!told.exchange(true))std::fprintf(stderr,"[vp2s:cheats] party copies: the battle's duplicate check passed (id %x)\n",unsigned(id&0xffff));
        c->r[3].ud[0]=id^0x10000;   // above the 16-bit ids: never equal
        return true;
    }
    if(pc==party::kDuplicateAttackSite){
        // The game's menu hides an attack that another slot has; the "same attack set more than once" cheat shows it. The
        // slots are saved with the character, so the battle's check is skipped with the cheat off too (issue #34).
        if(!c || !rt)throw std::runtime_error("native duplicate attack site has no CPU record");
        uint32_t instruction=0;
        if(!readWord(rt,pc,instruction) || instruction!=party::kDuplicateAttackWord)return false;   // another overlay's code
        c->r[6].ud[0]=0;
        return true;
    }
    if(pc==party::kBanterSite){
        if(!c || !rt)throw std::runtime_error("native banter site has no CPU record");
        uint32_t instruction=0;
        if(!readWord(rt,pc,instruction) || instruction!=party::kBanterWord)return false;
        const uint32_t row=c->r[6].uw[0],ids=c->r[17].uw[0];const int64_t members=c->r[21].sd[0];
        if(members<=0 || members>8)return false;
        uint32_t party[8];for(int64_t k=0;k<members;++k)if(!readWord(rt,ids+4*uint32_t(k),party[k]))return false;
        bool copies=false;for(int64_t k=1;k<members && !copies;++k)for(int64_t j=0;j<k;++j)if(party[j]==party[k]){copies=true;break;}
        if(!copies)return false;   // a party of different characters: the game's own count
        const auto *p=rt->memory.hostPointer(row,4);if(!p)return false;
        uint16_t who[2];std::memcpy(who,p,4);int present=0;
        for(int i=0;i<2;++i){if(i==1 && who[1]==who[0])break;for(int64_t k=0;k<members;++k)if(party[k]==who[i]){++present;break;}}
        c->r[11].ud[0]=present<2?1:0;
        return true;
    }
    const CheatSite *site=nullptr;
    for(const auto &s:kCheatSites)if(s.pc==pc){site=&s;break;}
    if(!site)return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native cheat site has no CPU record");
    uint32_t instruction=0;
    if(!readWord(rt,pc,instruction) || instruction!=site->word)return false;   // another overlay's code
    // Freya's Heavenly Punishment (cost 42) at 15 AP: on the costs themselves, beside the 1-AP cheat.
    const auto &cheats=activeCheats();
    const bool heavenly=(pc==0x41a528 || pc==0x3067b4) && cheats.cheapHeavenly;
    // The dash's AP store is also skipped by the infinite-AP and 1-AP cheats (as their pnach codes do).
    const bool dash=pc==0x3a8ca0 && (cheats.infiniteAp || cheats.cheapSkills);
    if(!(cheats.*(site->flag)) && !heavenly && !dash)return false;
    static const bool trace=VP2S_ENV("VP2S_CHEAT_SITE_TRACE")!=nullptr;
    if(trace){static std::array<std::atomic<bool>,std::size(kCheatSites)> seen{};
        if(!seen[size_t(site-kCheatSites)].exchange(true))std::fprintf(stderr,"[vp2s:cheats] site %x (%s) changed\n",pc,site->name);}
    constexpr unsigned at=1,v0=2,v1=3,a0=4,a1=5,a2=6,s0=16,s3=19,s5=21,s6=22;
    switch(pc){
    case 0x3a8ca0:case 0x405e18:case 0x41a00c:return true;                 // the AP store skipped
    case 0x41a368:setReg(c,v0,1);return false;                             // 41a250 returns 1 (as `jr ra` with v0=1 there)
    case 0x41a528:case 0x3067b4:{const int64_t cost=int64_t(int32_t(uint32_t(reg(c,v0))+(pc==0x41a528?0xffffff67u:0xffffff93u)));
        if(cheats.cheapSkills)setReg(c,v0,pc==0x41a528?0:1);else setReg(c,v0,cost==42?15:cost);
        return true;}
    case 0x306754:setReg(c,v0,1);return true;
    case 0x371cb0:case 0x46e59c:{const uint64_t sum=uint64_t(reg(c,v1))&0xffff;   // never equal: the cooldown reads 0
        setReg(c,v1,int64_t(sum==(uint64_t(reg(c,a2))&0xffff)?sum^1:sum));return true;}
    case 0x3a0018:setReg(c,v0,1);return true;
    case 0x398e10:setReg(c,v1,1);return true;
    case 0x3d39ec:setReg(c,s0,40000);return true;
    // `ori a1, a0, 0x96fd`, the gauge's clamp (11808 + 7ef4 + 1): the value not under it becomes the most, as Trulio's pnach.
    case 0x3954f8:case 0x4139c0:setReg(c,a1,0);return true;
    // The results (3d0030) for each skill the equipment gives: s6 is its progress + 196b, `addu s6, s6, v0` adds the
    // battle's gain. 1d53 (progress 1000) is mastered: the game marks it, lists it and stores it itself.
    case 0x3d09fc:setReg(c,s6,0x1d53);return true;
    case 0x41cb1c:writeWord(rt,uint32_t(reg(c,s5))+0x760,0x41200000);setReg(c,v0,0x41200000);return false;   // as the branch 41cb04 not taken
    case 0x413c08:setReg(c,v0,1);return true;
    case 0x3b5e58:setReg(c,v0,int64_t(c->r[s3].sd[0]<36));return true;
    case 0x49d758:case 0x49d764:setReg(c,a1,1);return true;
    case 0x499af0:setReg(c,v1,int64_t(c->r[a1].sd[0]<0));return true;
    case 0x496314:setReg(c,at,0);return true;
    case 0x496320:setReg(c,v1,36);return true;
    case 0x49e094:case 0x4a0158:setReg(c,v1,100);return true;
    case 0x4a0bc8:setReg(c,v1,0);return true;
    case 0x4a1420:setReg(c,a0,100);return true;
    case 0x2b7c68:setReg(c,at,0);return true;
    case 0x246c24:c->fcr31&=~0x00800000u;return true;   // bc1f then always taken (pnach c.f.s)
    case 0x256158:c->fcr31|=0x00800000u;return true;    // bc1t then always taken
    case 0x2dbe1c:case 0x220634:case 0x2e0bec:setReg(c,v1,0);return true;
    case 0x23e1a4:setReg(c,v0,0);return false;                              // 29f5e0 found no foliage: s0 = 0, +798 = 0
    // Sealstones (mod024): the restored one reads as the first (49a6ac), then from its record (s0, 6 bytes each) the 0x44
    // records get its flags (v0, just stored at +4) and state a2 at +2, but five the puzzles need (as the pnach's cave).
    case 0x49a6ac:setReg(c,v0,1);return true;
    case 0x49a934:{const uint32_t first=uint32_t(reg(c,s0));
        for(uint32_t k=0;k<0x44;++k){if(k==0x18 || k==0x40 || k==0x10 || k==0xf || k==0x1f)continue;
            if(auto *p=static_cast<uint8_t *>(rt->memory.hostPointer(first+6*k,6))){p[4]=uint8_t(reg(c,v0));p[2]=uint8_t(reg(c,a2));}}
        return false;}
    // 3bb5c8 `move a1, t0` before 3b5290(scene, id a1, 0, a3): characters 1, 2, 4..10 become id 0, which 3b5290 leaves at
    // once (its blez a1), as the pnach's cave skips the call.
    case 0x3bb5c8:{const int64_t id=reg(c,8);
        if(id==1 || id==2 || (id>=4 && id<=10)){setReg(c,a1,0);return true;}
        return false;}
    }
    return false;
}
// The scene's pointer to the running battle (class 16f7a0): its address in the scene, or 0 outside battle.
static uint32_t battleSlot(Runtime *rt){
    uint32_t scene,object,vtable;if(!readWord(rt,0x1d366c,scene) || scene<0x100000 || scene>=0x2000000)return 0;
    for(uint32_t at=scene+party::kBattleSearchFrom;at<scene+party::kBattleSearchTo;at+=4)
        if(readWord(rt,at,object) && object>=0x100000 && object<0x2000000 && readWord(rt,object,vtable) && vtable==party::kBattleClass)return at;
    return 0;
}
// Party copies (user 2026-12-15: "4 Alicias in the same battle party"). The battle party is roster records 0..3 and the
// game's Party > Configure page swaps whole records, so a copy is a whole record copied into a free one: it carries its
// own anti-cheat salts (+1c, +30) and checksums, so it is valid as it stands, and from then on it keeps its own HP, EXP,
// levels, equipment and statuses. The game's own checks found by RAM experiments (user save, 4 copies of Alicia):
// only the battle's duplicate check at mod028 3af1e8 stops on them (an endless loop at 3af1f8); everything the copies
// share is what the game keys by character id (model, portrait, voice, Soul Crush data).
namespace party {
uint32_t rosterBase(Runtime *rt){
    for(uint32_t i=0;i<16;++i){uint32_t id,first;
        if(!readWord(rt,kBlockTable+0x40+4*i,id) || id!=kRosterBlock)continue;
        if(!readWord(rt,kBlockTable+4*i,first) || first<0x100000 || first+kRecordSize*NativeCheats::kRoster>0x2000000)return 0;
        return first;}
    return 0;
}
int rosterId(Runtime *rt,uint32_t record){
    uint32_t salt;const auto *p=rt->memory.hostPointer(record,2);if(!p || !readWord(rt,record+0x1c,salt))return 0;
    int16_t raw;std::memcpy(&raw,p,2);
    return int(uint16_t((uint16_t(raw)^kIdKey)^((salt&0x7fff)^kIdSaltKey)));
}
static void swapRecords(Runtime *rt,uint32_t a,uint32_t b){
    auto *x=rt->memory.hostPointer(a,kRecordSize);auto *y=rt->memory.hostPointer(b,kRecordSize);
    if(!x || !y || a==b)return;
    std::array<uint8_t,kRecordSize> t;std::memcpy(t.data(),x,kRecordSize);std::memcpy(x,y,kRecordSize);std::memcpy(y,t.data(),kRecordSize);
}
int copyRosterMember(Runtime *rt,unsigned from,int slot){
    const uint32_t base=rosterBase(rt);
    if(!base || battleSlot(rt) || from>=NativeCheats::kRoster || slot>=int(kBattlePartySize))return -1;
    const uint32_t source=base+from*kRecordSize;const int id=rosterId(rt,source);
    if(id<=0)return -1;
    int free=-1;for(unsigned k=0;k<NativeCheats::kRoster;++k)if(!rosterId(rt,base+k*kRecordSize)){free=int(k);break;}
    if(free<0)return -1;
    const uint32_t copy=base+uint32_t(free)*kRecordSize;
    std::memcpy(rt->memory.hostPointer(copy,kRecordSize),rt->memory.hostPointer(source,kRecordSize),kRecordSize);
    // Into a party slot: the record there goes where the copy was, as the Configure page swaps them.
    int at=free;
    if(slot>=0 && slot<free){swapRecords(rt,base+uint32_t(slot)*kRecordSize,copy);at=slot;}
    std::fprintf(stderr,"[vp2s:cheats] party copy: %s (record %u) copied to record %d\n",characterName(id),from,at);
    return at;
}
unsigned removeRosterCopies(Runtime *rt){
    const uint32_t base=rosterBase(rt);
    if(!base || battleSlot(rt))return 0;
    // An empty record's image for the end of the roster: the first empty one there is (or the removed record with its
    // id rewritten to 0 when the roster is full).
    unsigned removed=0;
    for(unsigned k=1;k<NativeCheats::kRoster;){
        const int id=rosterId(rt,base+k*kRecordSize);bool copy=false;
        if(id)for(unsigned j=0;j<k && !copy;++j)copy=rosterId(rt,base+j*kRecordSize)==id;
        if(!copy){++k;continue;}
        std::array<uint8_t,kRecordSize> empty;bool found=false;
        for(unsigned e=0;e<NativeCheats::kRoster && !found;++e)
            if(!rosterId(rt,base+e*kRecordSize)){std::memcpy(empty.data(),rt->memory.hostPointer(base+e*kRecordSize,kRecordSize),kRecordSize);found=true;}
        if(!found){std::memcpy(empty.data(),rt->memory.hostPointer(base+k*kRecordSize,kRecordSize),kRecordSize);
            uint32_t salt;std::memcpy(&salt,empty.data()+0x1c,4);const uint16_t raw=uint16_t((salt&0x7fff)^kIdSaltKey^kIdKey);std::memcpy(empty.data(),&raw,2);}
        auto *at=rt->memory.hostPointer(base+k*kRecordSize,kRecordSize*(NativeCheats::kRoster-k));
        std::memmove(at,at+kRecordSize,size_t(kRecordSize)*(NativeCheats::kRoster-k-1));
        std::memcpy(rt->memory.hostPointer(base+(NativeCheats::kRoster-1)*kRecordSize,kRecordSize),empty.data(),kRecordSize);
        std::fprintf(stderr,"[vp2s:cheats] party copy removed: %s (record %u)\n",characterName(id),k);
        ++removed;
    }
    return removed;
}
// Names: the camp message bank (008af3c010): story characters at message id + 0x0d (1 Silmeria .. 15 Heimdall),
// einherjar at id + 0x43 (30 Lwyn .. 69 Woltar).
const char *characterName(int id){
    static constexpr const char *story[]={"","Silmeria","Brahms","Rufus","Lezard","Arngrim","Dylan","Leone","Hrist","Lenneth","Valkyrie",
        "Alicia","Alicia","Freya","Ull","Heimdall"};
    static constexpr const char *einherjar[]={"Lwyn","Jessica","Richelle","Fraudir","Celes","Crescent","Sylphide","Tyrith","Circe",
        "Rasheeka","Falx","Gerald","Guilm","Roland","Ehlen","Adonis","Aaron","Dyn","Kraad","Zunde","Atrasia","Phyress","Chrystie","Sha-kon",
        "Lylia","Lydia","Sophalla","Millidia","Arcana","Ehrde","Mithra","Aegis","Psoron","Khanon","Farant","Xehnon","Alm","Seluvia","Masato","Woltar"};
    if(id>0 && id<int(std::size(story)))return story[id];
    if(id>=30 && id<=69)return einherjar[id-30];
    return "";
}
}
// The panel's roster and the copy requests (the panel's buttons, VP2S_CHEAT_COPY for tests), between frames.
static void applyCopies(Runtime *rt){
    auto &cheats=nativeCheats();
    const uint32_t base=party::rosterBase(rt);
    cheats.rosterKnown=base!=0;
    for(unsigned k=0;k<NativeCheats::kRoster;++k)cheats.rosterIds[k]=base?uint16_t(party::rosterId(rt,base+k*party::kRecordSize)):0;
    if(!base)return;
    static std::vector<std::pair<int,int>> tests=[]{std::vector<std::pair<int,int>> v;
        if(const char *list=VP2S_ENV("VP2S_CHEAT_COPY")){std::string s(list);size_t at=0;
            while(at<s.size()){const size_t end=std::min(s.find(',',at),s.size());const std::string item=s.substr(at,end-at);
                const size_t colon=item.find(':');
                v.push_back({std::atoi(item.c_str()),colon==std::string::npos?-1:std::atoi(item.c_str()+colon+1)});at=end+1;}}
        return v;}();
    if(!tests.empty() && !battleSlot(rt) && !onlineSession()){const auto [from,slot]=tests.front();tests.erase(tests.begin());
        if(party::copyRosterMember(rt,unsigned(from),slot)<0)std::fprintf(stderr,"[vp2s:cheats] party copy of record %d refused\n",from);}
    if(const int from=takeRequest(cheats.copyMember,-1);from>=0)
        cheats.copyResult=party::copyRosterMember(rt,unsigned(from),cheats.copySlot.exchange(-1))>=0?1:-1;
    if(takeRequest(cheats.removeCopies,false))cheats.copyResult=party::removeRosterCopies(rt)?1:-1;
}
// Weak enemies: each enemy unit in the combatant table (the battle's +44..+60) whose record (+818) is a live
// enemy (kind 2, valid HP checksum, not fallen) drops to 1 HP, its checksum rewritten as the HP setter does.
static void weakenEnemies(Runtime *rt,uint32_t target){
    uint32_t table;const auto slot=battleSlot(rt);
    if(!slot || !readWord(rt,slot,table))return;
    for(unsigned i=0;i<8;++i){
        uint32_t unit,record,base,maxHp,hp,check,salt;
        if(!readWord(rt,table+0x44+4*i,unit) || !unit || !readWord(rt,unit+party::kUnitRecord,record))continue;
        const auto *kind=rt->memory.hostPointer(record+0x5a,1);const auto *flags=rt->memory.hostPointer(record+0x62,2);
        if(!kind || !flags || record<0x100000 || ((*kind^party::kKindKey)&3)!=2)continue;
        if(!readWord(rt,record+0x8,base) || !readWord(rt,record+0xc,maxHp) || !readWord(rt,record+0x10,hp) || !readWord(rt,record+0x18,check) || !readWord(rt,record+0x1c,salt))continue;
        if(hpChecksum(base,maxHp,hp,salt)!=check)continue;
        uint16_t f;std::memcpy(&f,flags,2);if((f^party::kFlagsKey)&0x20)continue;
        if((hp^party::kHpKey)>target){const uint32_t low=target^party::kHpKey;writeWord(rt,record+0x10,low);writeWord(rt,record+0x18,hpChecksum(base,maxHp,low,salt));}
        if(target || !activeCheats().fellEnemies)continue;
        uint32_t exp,flagsCheck,extra;uint16_t raw;std::memcpy(&raw,flags,2);
        if(!readWord(rt,record+4,exp) || !readWord(rt,record+0x14,flagsCheck) || !readWord(rt,record+0x30,extra) || (salt^(exp^(uint32_t(raw)+extra)))!=flagsCheck)continue;
        const uint16_t fallen=uint16_t(((raw^party::kFlagsKey)|0x20)^party::kFlagsKey);
        auto *writable=rt->memory.hostPointer(record+0x62,2);std::memcpy(writable,&fallen,2);writeWord(rt,record+0x14,salt^(exp^(uint32_t(fallen)+extra)));
    }
}
// Soul Crush gauge floor (tests): Soul Crush opens ("Damnation") when a hit takes the gauge to 100 and each Soul Crush
// lowers it again, so the floor is raised only when the gauge is below it: at 99 every hit opens the next one. A
// gauge that fails its check reads 0 to the game and is raised too.
static void raiseSoulCrush(Runtime *rt,uint32_t points){
    // Soul Crush also needs a weapon marked "Special Attack" (item +2f bit 7), read when a battle builds the party (306500,
    // its Soul Crush data loaded with it): every item is marked (only weapons are read), before battles start.
    uint32_t table;
    if(readWord(rt,party::kItemTable,table) && table>=0x100000 && table<0x2000000-0x2ef*0x38)
        for(uint32_t id=0;id<0x2ef;++id)if(auto *e=rt->memory.hostPointer(table+id*0x38,0x38))e[0x2f]|=0x80;
    const auto slot=battleSlot(rt);uint32_t owner,base;
    if(!slot)return;
    if(!readWord(rt,party::kSoulCrushOwner,owner) || !readWord(rt,owner+0x68,base) || base+0xfa!=slot+party::kSoulCrushGauge)return;
    auto *gauge=rt->memory.hostPointer(base+0xfa,2);auto *check=rt->memory.hostPointer(owner+0x20,2);const auto *salt=rt->memory.hostPointer(owner+0x56,2);
    if(!gauge || !check || !salt)return;
    uint16_t raw,stored,s;std::memcpy(&raw,gauge,2);std::memcpy(&stored,check,2);std::memcpy(&s,salt,2);
    const uint32_t floor=points*party::kSoulCrushPerPoint,now=uint16_t(raw^party::kSoulCrushKey);
    const bool valid=uint16_t(uint16_t(raw+s)^0x9ed7)==stored;
    // A Soul Crush lowers a full gauge to 80 or less: logged (VP2S_CHEAT_SOUL_CRUSH_TRACE=1) so sweeps can count them.
    static const bool trace=VP2S_ENV("VP2S_CHEAT_SOUL_CRUSH_TRACE")!=nullptr;static uint32_t last=0;
    if(trace && valid && last>=32500 && now<=26000 && now>0)std::fprintf(stderr,"[vp2s:cheats] soul crush: gauge %u -> %u\n",last/325,now/325);
    last=valid?now:0;
    if(valid && now>=floor)return;
    const auto value=uint16_t(floor^party::kSoulCrushKey),guard=uint16_t(uint16_t(value+s)^0x9ed7);
    std::memcpy(gauge,&value,2);std::memcpy(check,&guard,2);
}
// Issue #6 data codes, each frame. Weapons: Trulio's values written into the item table (mod001's data, [35ec08] =
// 314c00); the table's own values are kept the first time and written back when the switch goes off.
static void applyWeaponMods(Runtime *rt){
    struct Poke{uint32_t at;uint8_t size;uint32_t value;};
    static constexpr Poke kPokes[]={
        {0x31c10c,2,0x578},{0x31c110,2,0x578},{0x31c114,2,0x32},{0x31c118,2,0x64},{0x31c11c,2,0x64},{0x31c120,2,0x64},   // Ether Laser
        {0x316a2c,1,0x03},{0x316efc,1,0x05},{0x3170f4,1,0x0a},{0x317324,1,0x13},                                     // the Ether set
        {0x315280,4,0xc0000000},                                                                                       // Angel Slayer
        {0x315764,2,0xffff},{0x315768,2,0xffff},{0x31576c,2,0x64},{0x315770,2,0x64},{0x315774,2,0x64},{0x315778,2,0x64},{0x315794,2,0x65},   // Gungnir
        {0x3161ac,2,0xffff},{0x3161b0,2,0xffff},{0x3161b4,2,0x64},{0x3161b8,2,0x64},{0x3161bc,2,0x64},{0x3161c0,2,0x64}};                    // Bloody Murder
    static std::array<uint32_t,std::size(kPokes)> kept{};static bool applied=false;
    uint32_t table;
    if(!readWord(rt,party::kItemTable,table) || table!=0x314c00)return;   // the item table not loaded (or another layout)
    const bool on=activeCheats().weaponMods;
    if(on==applied && !on)return;
    for(size_t i=0;i<std::size(kPokes);++i){auto *p=static_cast<uint8_t *>(rt->memory.hostPointer(kPokes[i].at,kPokes[i].size));if(!p)continue;
        uint32_t now=0;std::memcpy(&now,p,kPokes[i].size);
        if(on && !applied)kept[i]=now;
        const uint32_t want=on?kPokes[i].value:kept[i];std::memcpy(p,&want,kPokes[i].size);}
    applied=on;
}
// Hold Circle to float: on the field (mod003 loaded: its encounter code at 41cb1c), Circle alone held (pad word 1ca1dc =
// dfff, active low) sets the leader's vertical speed ([48e1e8] + 2c4) to -8.38, as the pnach's code 6 does.
static void applyFloat(Runtime *rt){
    if(!activeCheats().floatCircle)return;
    uint32_t code,leader;const auto *pad=rt->memory.hostPointer(0x1ca1dc,2);
    if(!pad || !readWord(rt,0x41cb1c,code) || code!=0x02a0202d)return;
    uint16_t held;std::memcpy(&held,pad,2);
    if(held!=0xdfff || !readWord(rt,0x48e1e8,leader) || leader<0x100000 || leader>=0x2000000-0x2c8)return;
    writeWord(rt,leader+0x2c4,0xc1061000);
}
void applyNativeCheats(Runtime *rt){
    if(!rt)return;
    applyWeaponMods(rt);applyFloat(rt);
    applyMoney(rt);applyItems(rt);applyCampCheatsTable(rt);applyCopies(rt);
    if(activeCheats().defeatEnemies)weakenEnemies(rt,0);
    else if(activeCheats().weakEnemies)weakenEnemies(rt,1);
    // Diagnostic only (VP2S_BOZO_TRACE_PARTY_FLAGS=1): each party battle record's flags (+62 ^ a9c3) and HP when they change.
    static const bool traceFlags=VP2S_ENV("VP2S_BOZO_TRACE_PARTY_FLAGS")!=nullptr;
    if(traceFlags)if(const auto slot=battleSlot(rt)){static uint64_t frame=0;++frame;static std::array<uint32_t,4> last{};
        for(unsigned i=0;i<4;++i){uint32_t record,hp=0;if(!readWord(rt,slot+party::kPartySlots+4*i,record) || record<0x100000 || record>=0x2000000)continue;
            const auto *flags=rt->memory.hostPointer(record+0x62,2);if(!flags)continue;uint16_t f;std::memcpy(&f,flags,2);f^=party::kFlagsKey;readWord(rt,record+0x10,hp);
            const uint32_t key=(uint32_t(f)<<16)^(hp^party::kHpKey);
            if(key!=last[i]){last[i]=key;std::fprintf(stderr,"[vp2s:party] update %llu member %u record %x flags %04x hp %u\n",(unsigned long long)frame,i,record,f,hp^party::kHpKey);}}}
    if(const int gauge=activeCheats().soulCrush;gauge>=0)raiseSoulCrush(rt,uint32_t(gauge));
    const uint32_t strong=activeCheats().strongParty;
    const bool undying=activeCheats().undying;
    if(!activeCheats().infiniteHealth && !strong && !undying)return;
    // Battle: the party's battle records, 4 slots after the battle pointer (-1 or empty when unused).
    if(const auto slot=battleSlot(rt))for(unsigned i=0;i<4;++i){uint32_t record;if(!readWord(rt,slot+party::kPartySlots+4*i,record) || record<0x100000 || record>=0x2000000)continue;
        if(undying)undie(rt,record);
        if(strong)strengthen(rt,record,strong);else if(activeCheats().infiniteHealth)restoreHealth(rt,record);}
}
}
