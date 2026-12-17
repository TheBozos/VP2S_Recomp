#include "native_camp_cheats.h"
#include "decomp/guest_bytes.h"
#include "native_env.h"
#include "native_cheats.h"
#include "native_warp.h"
#include "native_settings_tabs.h"
#include "native_coop.h"
#include <array>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <format>
#include <stdexcept>
#include <string_view>
namespace vp2s {
namespace {
bool word(Runtime *rt,uint32_t at,uint32_t &v){
    if(!rt || at<0x80000 || at>0x1fffffc || (at&3))return false;
    const auto *p=vp2s::guestBytes(rt,at,4);if(!p)return false;std::memcpy(&v,p,4);return true;
}
uint32_t word(Runtime *rt,uint32_t at){uint32_t v=0;word(rt,at,v);return v;}
uint16_t half(Runtime *rt,uint32_t at){uint16_t v=0;if(const auto *p=vp2s::guestBytes(rt,at,2))std::memcpy(&v,p,2);return v;}
void put(Runtime *rt,uint32_t at,uint32_t v){if(auto *p=vp2s::guestBytes(rt,at,4))std::memcpy(p,&v,4);}
void putFloat(Runtime *rt,uint32_t at,float f){uint32_t v;std::memcpy(&v,&f,4);put(rt,at,v);}
void putByte(Runtime *rt,uint32_t at,uint8_t v){if(auto *p=vp2s::guestBytes(rt,at,1))*p=v;}
// The camp message encoding (tools/vp2_item_names.py): letters byte - 0x1f, space 0x0e, '.' 0x19; digits are the font's
// own codes 0x01..0x0a (the font record's +34 base, 1, as 2e8f50 maps them).
// At most 47 characters: each string has a 0x40-byte slot.
void putText(Runtime *rt,uint32_t at,std::string_view text){
    text=text.substr(0,47);
    auto *p=static_cast<uint8_t *>(vp2s::guestBytes(rt,at,uint32_t(text.size())+1));if(!p)return;
    for(char c:text)*p++=c==' '?0x0e:c=='.'?0x19:c=='-'?0x0b:c>='0' && c<='9'?uint8_t(c-'0'+1):uint8_t(c-0x1f);
    *p=0;
}
// String slots: kLabel (main entry), kHelp (main help), then the title, the list help and one per row.
// The list help has a 0x40-byte slot of its own past the scrolled map (0x82200..0x82213): at 0x82090 it had 0x20 bytes,
// and longer lines ran into row 0's text. The rows' texts sit past the card names (0x82840, up to 16 rows): from 0x820b0
// a sixth row ran into the scrolled map.
constexpr uint32_t kTitle=0x82070,kListHelp=0x82240,kRowText=0x82840;   // kRowText + 0x40 * row
void putPortData(Runtime *rt){
    static constexpr uint8_t map[9]={1,2,3,4,6,7,8,9,uint8_t(camp::kAction)};
    if(auto *p=vp2s::guestBytes(rt,camp::kMap,sizeof map))std::memcpy(p,map,sizeof map);
    putText(rt,camp::kLabel,"Cheats");
    putText(rt,camp::kHelp,"Turn cheats on or off.");
    putText(rt,kTitle,"Cheats");
    // The Cheats list's layout row: title, list height (25 per entry - 10, as the game's rows), count, first label.
    put(rt,camp::kRow,camp::kTitleId);put(rt,camp::kRow+4,25*camp::kRows-10);put(rt,camp::kRow+8,camp::kRows);put(rt,camp::kRow+12,camp::kFirstRowId);
}
// The Einherjar page's layout row (title, no rows) and title.
void putEinherjarData(Runtime *rt){
    // No rows: the left list keeps only its frame; the einherjar are on the party cards.
    put(rt,camp::kEinRow,camp::kTitleId);put(rt,camp::kEinRow+4,0);put(rt,camp::kEinRow+8,0);put(rt,camp::kEinRow+12,camp::kFirstRowId);
    putText(rt,camp::kEinTitle,"Einherjar");
    const uint32_t cursor=word(rt,camp::kEinCursor);if(cursor<1 || cursor>camp::kEinRows)put(rt,camp::kEinCursor,1);
    if(word(rt,camp::kEinScroll)>camp::kEinCount-camp::kEinRows)put(rt,camp::kEinScroll,0);
}
// The early-game layout row (1), recognised whole: as shipped (190, 8) or as set here (215, 9).
bool layoutRow(Runtime *rt,uint32_t &count){
    const uint32_t row=camp::kLayout+0x10;uint32_t title,height,first;
    return word(rt,row,title) && word(rt,row+4,height) && word(rt,row+8,count) && word(rt,row+12,first) && title==3 && first==0x13 &&
           ((height==0xbe && count==8) || (height==0xd7 && count==9));
}
// The camp the Cheats entry was installed in (its action map is the port's).
bool ourCamp(Runtime *rt,uint32_t campObject){
    uint32_t slot,map;return word(rt,camp::kCampSlot,slot) && slot==campObject && word(rt,campObject+0xc4,map) && (map==camp::kMap || map==camp::kSealMapCopy);
}
// The Sealstones list scrolled by one (Equip .. Data, Cheats): its map then names actions 2..10.
bool scrolled(Runtime *rt,uint32_t campObject){
    return word(rt,campObject+0xc4)==camp::kSealMapCopy && word(rt,camp::kScrolled)==1;
}
void putSealMap(Runtime *rt,bool scroll){
    uint8_t map[9];for(unsigned k=0;k<9;++k)map[k]=uint8_t(k+1+(scroll?1:0));
    if(auto *p=vp2s::guestBytes(rt,camp::kSealMapCopy,sizeof map))std::memcpy(p,map,sizeof map);
    put(rt,camp::kScrolled,scroll?1:0);
}
uint32_t listScroll(Runtime *rt){return std::min(word(rt,camp::kListScroll),camp::entries()-camp::kRows);}
uint32_t menuOf(Runtime *rt,uint32_t campObject){
    uint32_t menu,vtable;
    if(!word(rt,campObject+0x60,menu) || !word(rt,menu+0x10,vtable) || vtable!=camp::kMenuClass)throw std::runtime_error("native camp cheats: camp without its menu");
    return menu;
}
// The feather cursor (camp +4c) to list entry k (1-based), as 4774e0 / 463aa0 place it.
void featherTo(Runtime *rt,uint32_t campObject,uint32_t menu,unsigned k){
    float mx,my;const uint32_t x=word(rt,menu+0x40),y=word(rt,menu+0x44);std::memcpy(&mx,&x,4);std::memcpy(&my,&y,4);
    const uint32_t feather=word(rt,campObject+0x4c);
    putFloat(rt,feather+0x218,48.0f+mx);putFloat(rt,feather+0x21c,144.0f+(my+25.0f*float(k-1)));
    putFloat(rt,feather+0x2a0,60.0f*0.05f);put(rt,feather+0x2b0,0);putByte(rt,feather+0x2b8,0);
}
// The feather beside party card k (1-based): the cards stand 82 pixels apart (45edd0's 2ef0c0 placement); 126 / 205 put its
// tip at the first card's left edge (measured on screen).
void featherToCard(Runtime *rt,uint32_t campObject,unsigned k){
    static const float fx=[]{const char *v=VP2S_ENV("VP2S_EIN_FX");return v?float(std::atof(v)):205.0f;}(),
                       fy=[]{const char *v=VP2S_ENV("VP2S_EIN_FY");return v?float(std::atof(v)):126.0f;}(),
                       fs=[]{const char *v=VP2S_ENV("VP2S_EIN_FS");return v?float(std::atof(v)):82.0f;}();
    const uint32_t feather=word(rt,campObject+0x4c);
    putFloat(rt,feather+0x218,fx);putFloat(rt,feather+0x21c,fy+fs*float(k-1));
    putFloat(rt,feather+0x2a0,60.0f*0.05f);put(rt,feather+0x2b0,0);putByte(rt,feather+0x2b8,0);
}
// The help object (camp +54, 477470's +400 bank / +408 id): a different placeholder id each change makes it re-read.
void showHelp(Runtime *rt,uint32_t campObject){
    const uint32_t help=word(rt,campObject+0x54);
    put(rt,help+0x400,word(rt,campObject+0x88));put(rt,help+0x408,word(rt,help+0x408)==camp::kHelpId?camp::kHelpId+1:camp::kHelpId);
}
void refreshText(Runtime *rt,uint32_t element){putByte(rt,element+0x119,1);putByte(rt,element+0x3c,1);}
// The list switch every page action makes (4616ec..4616f8): variant, no disabled entries, transition 4.
void switchList(Runtime *rt,uint32_t menu,uint32_t variant){put(rt,menu+0x2088,variant);put(rt,menu+0x207c,0);put(rt,menu+0x2090,4);put(rt,menu+0x2094,0);}
// The party cards (class 167380, camp +64 + 4 k): mod003 45edd0(card, record, slot) fills them from a roster record. An
// einherjar not yet joined has no record, so the Einherjar page writes the fields 45edd0 would for that id: the
// portrait (child 37c: id +458, flags +460, redraw +3b9), the second id element (child 464: +538, redraw +4a1), the
// name (child 9ac: bank +abc, message id + 0x43 at +ac0, +ac4 0, +ac5 1, shown +9e8 / +9e9), and hides what needs a
// record (the slot button 2e8 / 2e9, level e4c / e4d, HP b04 / b05 / c1c / c1d, EXP d34 / d35, statuses f65 / 1035 /
// 1105 / 11d5, bars 579 / 695 / 7b1 / 8cd). The cards' own code draws them. Each touched field's value is kept first
// (port RAM, kCardSave + 0x80 * card) and written back when the page closes.
struct CardField{uint16_t at;uint8_t size;};
constexpr CardField kCardFields[]={{0x458,4},{0x460,4},{0x538,4},{0xabc,4},{0xac0,4},{0x3b9,1},{0x4a1,1},{0x9e8,1},{0x9e9,1},{0xac4,1},{0xac5,1},
    {0x2e8,1},{0x2e9,1},{0xe4c,1},{0xe4d,1},{0xb04,1},{0xb05,1},{0xc1c,1},{0xc1d,1},{0xd34,1},{0xd35,1},{0xf65,1},{0x1035,1},{0x1105,1},{0x11d5,1},
    {0x579,1},{0x695,1},{0x7b1,1},{0x8cd,1}};
constexpr unsigned kCards=4;
constexpr uint32_t kCardSave=0x82500,kCardsShown=0x82700,kCardName=0x82740;   // kCardName + 0x40 * card: a joined one's name   // kCardSave + 0x80 * card + 4 * field; kCardsShown: 1 while the page owns them
uint32_t card(Runtime *rt,uint32_t campObject,unsigned k){return word(rt,campObject+0x64+4*k);}
uint32_t fieldValue(Runtime *rt,uint32_t at,uint8_t size){if(size==4)return word(rt,at);const auto *p=vp2s::guestBytes(rt,at,1);return p?*p:0;}
void setField(Runtime *rt,uint32_t at,uint8_t size,uint32_t v){if(size==4)put(rt,at,v);else putByte(rt,at,uint8_t(v));}
// id 0: the card shown empty (past the 40).
void showEinherjarCard(Runtime *rt,uint32_t c,int id){
    for(const auto &f:kCardFields)if(f.size==1)putByte(rt,c+f.at,0);
    if(id<30 || id>69)return;
    put(rt,c+0x458,uint32_t(id));put(rt,c+0x460,0);putByte(rt,c+0x3b9,1);
    put(rt,c+0x538,uint32_t(id));putByte(rt,c+0x4a1,1);
    put(rt,c+0xabc,word(rt,c+0x1270));put(rt,c+0xac0,uint32_t(id+0x43));putByte(rt,c+0xac4,0);putByte(rt,c+0xac5,1);putByte(rt,c+0x9e8,1);putByte(rt,c+0x9e9,1);
}
void takeCards(Runtime *rt,uint32_t campObject){
    if(word(rt,kCardsShown)==1)return;
    for(unsigned k=0;k<kCards;++k){const uint32_t c=card(rt,campObject,k);if(c<0x100000)continue;
        for(size_t i=0;i<std::size(kCardFields);++i)put(rt,kCardSave+0x80*k+4*uint32_t(i),fieldValue(rt,c+kCardFields[i].at,kCardFields[i].size));}
    put(rt,kCardsShown,1);
}
// Einherjar first .. first + 3 (list indices) on the four cards.
void showCards(Runtime *rt,uint32_t campObject,uint32_t first){
    first=std::min(first,40u-kCards);
    for(unsigned k=0;k<kCards;++k){const uint32_t c=card(rt,campObject,k);if(c>=0x100000)showEinherjarCard(rt,c,int(30+first+k));}
}
void giveCardsBack(Runtime *rt,uint32_t campObject){
    if(word(rt,kCardsShown)!=1)return;
    for(unsigned k=0;k<kCards;++k){const uint32_t c=card(rt,campObject,k);if(c<0x100000)continue;
        for(size_t i=0;i<std::size(kCardFields);++i)setField(rt,c+kCardFields[i].at,kCardFields[i].size,word(rt,kCardSave+0x80*k+4*uint32_t(i)));
        putByte(rt,c+0x3b9,1);putByte(rt,c+0x4a1,1);putByte(rt,c+0x9e8,1);putByte(rt,c+0xac5,1);}   // redraw what the party had (the name: +3c and +119 of its element 9ac)
    put(rt,kCardsShown,0);
}
// The camp's Cheats mode, each frame: the pad as the main list reads it (+124 repeat: 0x10 up, 0x40 down; +122 pressed
// against the configured confirm / cancel buttons, 4615a0 and 4618e8), sound effects through +e0 (0 move, 1 confirm,
// 2 cancel).
void runMode(Runtime *rt,uint32_t campObject){
    const uint32_t menu=menuOf(rt,campObject);
    if(word(rt,menu+0x2090)!=0)return;                 // the list is still changing
    const uint32_t config=word(rt,word(rt,0x35e170)+0x814);
    const uint16_t repeat=half(rt,campObject+0x124),pressed=half(rt,campObject+0x122);
    const uint16_t confirm=uint16_t(half(rt,config+0x14)^0x75fa),cancel=uint16_t((half(rt,config+0x16)^0x5643)|(half(rt,config+0xe)^0x1806));
    uint32_t cursor=std::clamp(word(rt,camp::kCursor),1u,camp::kRows);
    const uint32_t count=camp::entries(),scroll=std::min(word(rt,camp::kListScroll),count-camp::kRows),entry=scroll+cursor-1;
    if(pressed&cancel){
        // Back to the main list: mode 3 from its first state (4613e0 re-enters it at +bc, Cheats).
        switchList(rt,menu,word(rt,campObject+0xb8));
        put(rt,campObject+0xd0,uint32_t(-3));put(rt,campObject+0xe0,2);
        return;
    }
    if((pressed&confirm) && entry==camp::einherjarEntry()){
        // The Einherjar list: its layout row, then the list switch and its mode from the first state, as Cheats opens.
        putEinherjarData(rt);takeCards(rt,campObject);showCards(rt,campObject,word(rt,camp::kEinScroll));
        switchList(rt,menu,camp::kEinVariant);
        put(rt,menu+0x208c,1);put(rt,campObject+0xd0,uint32_t(-int32_t(camp::kEinMode)));
        featherToCard(rt,campObject,word(rt,camp::kEinCursor));showHelp(rt,campObject);put(rt,campObject+0xe0,1);
        return;
    }
    if((pressed&confirm) && (entry==camp::kCopyRow || entry==camp::kRemoveCopiesRow)){
        // Party copies: the first party member (the square) copied into the first free record (a reserve member the
        // game's Party > Configure page places), or every copy taken out. The buzzer when nothing could be done.
        const bool done=entry==camp::kCopyRow?party::copyRosterMember(rt,0,-1)>=0:party::removeRosterCopies(rt)>0;
        showHelp(rt,campObject);put(rt,campObject+0xe0,done?1:3);
        return;
    }
    if(pressed&confirm){
        camp::confirmRow(entry);
        refreshText(rt,menu+camp::kEntries+(cursor-1)*camp::kEntrySize+camp::kEntryText);
        showHelp(rt,campObject);put(rt,campObject+0xe0,1);
        return;
    }
    // Up / Down: the highlight moves over the nine rows; past the first or the ninth the entries scroll by one, and from
    // the last entry Down wraps to the first (Up from the first to the last).
    uint32_t moved=cursor,top=scroll;
    if(repeat&0x40){if(cursor<camp::kRows)moved=cursor+1;else if(scroll+camp::kRows<count)top=scroll+1;else{moved=1;top=0;}}
    else if(repeat&0x10){if(cursor>1)moved=cursor-1;else if(scroll>0)top=scroll-1;else{moved=camp::kRows;top=count-camp::kRows;}}
    if(moved==cursor && top==scroll)return;
    if(top!=scroll){
        put(rt,camp::kListScroll,top);
        for(unsigned k=0;k<camp::kRows;++k){putText(rt,kRowText+0x40*k,camp::rowLabel(top+k,rt));refreshText(rt,menu+camp::kEntries+k*camp::kEntrySize+camp::kEntryText);}
    }
    put(rt,camp::kCursor,moved);
    put(rt,menu+0x208c,moved);put(rt,menu+0x2090,3);put(rt,menu+0x2094,0);   // the list's own highlight (461560)
    featherTo(rt,campObject,menu,moved);showHelp(rt,campObject);put(rt,campObject+0xe0,0);
}
// The Einherjar list's mode: Up / Down move the highlight, scrolling the nine rows over the 40 at the ends (and wrapping
// from the last to the first); Confirm joins the highlighted one at once; Cancel returns to the Cheats list.
void runEinherjarList(R5900Context *c,Runtime *rt,uint32_t campObject){
    const uint32_t menu=menuOf(rt,campObject);
    if(word(rt,menu+0x2090)!=0)return;
    const uint32_t config=word(rt,word(rt,0x35e170)+0x814);
    const uint16_t repeat=half(rt,campObject+0x124),pressed=half(rt,campObject+0x122);
    const uint16_t confirm=uint16_t(half(rt,config+0x14)^0x75fa),cancel=uint16_t((half(rt,config+0x16)^0x5643)|(half(rt,config+0xe)^0x1806));
    const uint32_t cursor=std::clamp(word(rt,camp::kEinCursor),1u,camp::kEinRows),scroll=std::min(word(rt,camp::kEinScroll),camp::kEinCount-camp::kEinRows);
    if(pressed&cancel){
        giveCardsBack(rt,campObject);
        // The Einherjar entry is the last: the list scrolled to its end, the entry on the ninth row.
        putPortData(rt);put(rt,camp::kListScroll,camp::entries()-camp::kRows);
        for(unsigned k=0;k<camp::kRows;++k)putText(rt,kRowText+0x40*k,camp::rowLabel(camp::entries()-camp::kRows+k,rt));
        switchList(rt,menu,camp::kVariant);put(rt,camp::kCursor,camp::kRows);put(rt,menu+0x208c,camp::kRows);
        put(rt,campObject+0xd0,uint32_t(-int32_t(camp::kMode)));
        featherTo(rt,campObject,menu,camp::kRows);showHelp(rt,campObject);put(rt,campObject+0xe0,2);
        return;
    }
    if(pressed&confirm){
        const uint32_t id=30+scroll+cursor-1;
        // The game's own join at once (the camp menu stops every script interpreter); queued for the field only when the
        // field engine is not loaded. A full roster or an einherjar already in it buzzes.
        bool took=false;
        if(!camp::joined(rt,int(id)) && !nativeJoinQueued(id)){
            if(const auto now=joinEinherjarNow(c,rt,id)){took=*now;if(took)showCards(rt,campObject,scroll);}
            else{armNativeJoin(id,true);took=true;}
        }
        showHelp(rt,campObject);put(rt,campObject+0xe0,took?1:3);
        return;
    }
    // Up / Down: the feather moves over the four cards; past the first or the fourth the cards scroll by one, and from
    // the last einherjar Down wraps to the first (Up from the first to the last).
    uint32_t to=cursor,top=scroll;
    if(repeat&0x40){if(cursor<camp::kEinRows)to=cursor+1;else if(scroll<camp::kEinCount-camp::kEinRows)top=scroll+1;else{to=1;top=0;}}
    else if(repeat&0x10){if(cursor>1)to=cursor-1;else if(scroll>0)top=scroll-1;else{to=camp::kEinRows;top=camp::kEinCount-camp::kEinRows;}}
    else return;
    put(rt,camp::kEinCursor,to);put(rt,camp::kEinScroll,top);
    if(top!=scroll)showCards(rt,campObject,top);
    if(to!=cursor)featherToCard(rt,campObject,to);
    showHelp(rt,campObject);put(rt,campObject+0xe0,0);
}
}
namespace camp {
// The einherjar's names, ids 30..69: the camp message bank (008af3c010) from 0x61 Lwyn to 0x88 Woltar, message = id + 0x43.
std::string einherjarName(int id){
    static constexpr std::array<const char *,40> names={"Lwyn","Jessica","Richelle","Fraudir","Celes","Crescent","Sylphide","Tyrith","Circe",
        "Rasheeka","Falx","Gerald","Guilm","Roland","Ehlen","Adonis","Aaron","Dyn","Kraad","Zunde","Atrasia","Phyress","Chrystie","Sha-kon",
        "Lylia","Lydia","Sophalla","Millidia","Arcana","Ehrde","Mithra","Aegis","Psoron","Khanon","Farant","Xehnon","Alm","Seluvia","Masato","Woltar"};
    return id>=30 && id<=69?names[size_t(id-30)]:"";
}
std::string einherjarHelp(Runtime *rt,int id){
    return joined(rt,id)?einherjarName(id)+" is in the party.":nativeJoinQueued(uint32_t(id))?einherjarName(id)+" joins on the field.":"Confirm: "+einherjarName(id)+" joins.";
}
std::string einherjarLabel(Runtime *rt,int id){
    return joined(rt,id)?einherjarName(id)+" joined":nativeJoinQueued(uint32_t(id))?einherjarName(id)+" joins":einherjarName(id);
}
bool joined(Runtime *rt,int id){
    if(!rt)return false;
    for(unsigned i=0;i<16;++i){
        if(word(rt,0x1d3690+0x40+4*i)!=2)continue;
        const uint32_t first=word(rt,0x1d3690+4*i);if(first<0x100000 || first>0x1ff0000)return false;
        for(unsigned k=0;k<36;++k){const uint32_t r=first+k*0x140;
            const int got=(int16_t(half(rt,r))^0x3f97)^int((word(rt,r+0x1c)&0x7fff)^0x3b9a);if(got==id)return true;}
        return false;
    }
    return false;
}
constexpr unsigned kFirstSwitch=8;
unsigned entries(){return kFirstSwitch+unsigned(nativeCheatSwitches().size())+1;}
unsigned einherjarEntry(){return entries()-1;}
std::string rowLabel(unsigned row,Runtime *rt){
    (void)rt;auto &c=campCheats();
    if(row>=kFirstSwitch && row<einherjarEntry()){const auto &sw=nativeCheatSwitches()[row-kFirstSwitch];
        const bool on=c.*(sw.flag),hides=std::string_view(sw.name).starts_with("no");
        return std::string(sw.campLabel)+((on!=hides)?" On":" Off");}
    switch(row){
    case 0:return c.infiniteHealth?"Health On":"Health Off";
    case 1:return c.weakEnemies?"Foes 1 HP":"Foes Off";
    case 2:return std::format("EXP x{}",std::clamp(c.expMultiplier.load(),1,1000));
    case 3:return "Money Max";
    case 4:return c.alwaysDrop?"Drops 100%":"Drops Off";
    case 5:return c.itemsAt90?"Items x90 On":"Items x90 Off";
    case kCopyRow:return "Copy Leader";
    case kRemoveCopiesRow:return "Remove Copies";
    default:return "Einherjar";
    }
}
std::string rowHelp(unsigned row){
    if(row>=kFirstSwitch && row<einherjarEntry())return nativeCheatSwitches()[row-kFirstSwitch].campHelp;
    switch(row){
    case 0:return "Party HP stays full in battle.";
    case 1:return "Enemies drop to 1 HP in battle.";
    case 2:return "EXP gains x1 x2 x3 x5 x10 x100 x1000";
    case 3:return "Set money to 99999999.";
    case 4:return "Battle items always drop.";
    case 5:return "Items you own stay at 90.";
    case kCopyRow:return "Copy the first party member.";
    case kRemoveCopiesRow:return "Remove every party copy.";
    default:return "Add einherjar to the party.";   // help lines stay short: the help element's glyphs are bounded
    }
}
void confirmRow(unsigned row){
    auto &c=campCheats();
    struct Done{~Done(){campCheatsChanged();}}done;
    if(row>=kFirstSwitch && row<einherjarEntry()){auto &flag=c.*(nativeCheatSwitches()[row-kFirstSwitch].flag);flag=!flag;return;}
    switch(row){
    case 0:c.infiniteHealth=!c.infiniteHealth;break;
    case 1:c.weakEnemies=!c.weakEnemies;break;
    case 2:{const int m=c.expMultiplier;c.expMultiplier=m<2?2:m<3?3:m<5?5:m<10?10:m<100?100:m<1000?1000:1;break;}
    case 3:c.setMoney=party::kMoneyMax;break;
    case 4:c.alwaysDrop=!c.alwaysDrop;break;
    case 5:c.itemsAt90=!c.itemsAt90;break;
    default:break;   // the Einherjar entry opens its list (runMode)
    }
}
}
void applyCampCheatsTable(Runtime *rt){
    if(!rt)return;
    const bool on=activeCheats().campEntry;
    uint32_t count;if(!layoutRow(rt,count))return;
    if(on)putPortData(rt);
    const uint32_t row=camp::kLayout+0x10;
    if(count!=(on?9u:8u)){put(rt,row+4,on?0xd7u:0xbeu);put(rt,row+8,on?9u:8u);}
}
std::optional<bool> nativeCampCheatsInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(settingsTabsSite(pc))return nativeSettingsTabsInstruction(c,rt,pc);   // the Settings page's Video / Quit tabs (mod017)
    if(pc!=camp::kSetupSite && pc!=camp::kTextSite && pc!=camp::kActionSite && pc!=camp::kRowSite && pc!=camp::kSwitchRowSite && pc!=camp::kModeSite &&
       pc!=camp::kSealSetupSite && pc!=camp::kScrollSite && pc!=camp::kTextIdSite)
        return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native camp cheats site has no CPU record");
    if(pc==camp::kSealSetupSite){
        // 4634d0, both set-up paths joined: with Sealstones (c0 = 9, map 48db38) the port's copy of the map, unscrolled.
        const auto campObject=c->r[18].uw[0];
        if(!activeCheats().campEntry || word(rt,campObject+0xc4)!=camp::kSealMap || word(rt,campObject+0xc0)!=9)return false;
        putPortData(rt);putSealMap(rt,false);
        put(rt,campObject+0xc4,camp::kSealMapCopy);put(rt,camp::kCampSlot,campObject);put(rt,camp::kCursor,1);
        return false;
    }
    if(pc==camp::kScrollSite){
        // 461540 `sw s0, 0xbc(s1)`: the cursor moved from a1 to s0 (the game wraps 9 -> 1 on down, 1 -> 9 on up). The
        // Sealstones list scrolls instead: down from Data shows Cheats under it, up from Items shows Items again.
        const auto campObject=c->r[17].uw[0],from=c->r[5].uw[0],to=c->r[16].uw[0];
        if(!ourCamp(rt,campObject) || word(rt,campObject+0xc4)!=camp::kSealMapCopy)return false;
        const bool was=scrolled(rt,campObject);bool now=was;uint32_t cursor=to;
        if(from==9 && to==1){if(!was){now=true;cursor=9;}else now=false;}
        else if(from==1 && to==9){if(was){now=false;cursor=1;}else now=true;}
        if(now!=was){
            putSealMap(rt,now);
            const uint32_t menu=menuOf(rt,campObject);
            for(unsigned k=0;k<9;++k)refreshText(rt,menu+camp::kEntries+k*camp::kEntrySize+camp::kEntryText);
        }
        c->r[16].ud[0]=cursor;     // the store, the highlight (208c), the feather and +c8 = map[s0 - 1] follow it
        return false;
    }
    if(pc==camp::kTextIdSite){
        // 2f07d0, before 2f1880(display, bank a1 = s3, id a2 = s1): a scrolled Sealstones list's slot k reads label k + 1.
        const auto element=c->r[18].uw[0],id=c->r[6].uw[0];uint32_t campObject;
        if(!word(rt,camp::kCampSlot,campObject) || !ourCamp(rt,campObject) || !scrolled(rt,campObject))return false;
        const uint32_t menu=word(rt,campObject+0x60);
        if(word(rt,menu+0x2088)!=0 || element<menu+camp::kEntries+camp::kEntryText)return false;
        const uint32_t at=element-(menu+camp::kEntries+camp::kEntryText);
        if(at%camp::kEntrySize || at/camp::kEntrySize>8 || id!=camp::kSealFirstLabel+at/camp::kEntrySize)return false;
        c->r[6].ud[0]=id+1;        // slot 8 reads 0x13, which the store site names Cheats
        return false;
    }
    if(pc==camp::kSetupSite){
        // 4634b0..4634c8 (no Sealstones yet): b8 = 1, c0 = 8, then `sw v0, 0xc4(s2)` with v0 = the map 48db48.
        const auto campObject=c->r[18].uw[0];uint32_t count,row;
        if(c->r[2].uw[0]!=camp::kGameMap || !word(rt,campObject+0xc0,count) || count!=8)
            throw std::runtime_error("unported native camp set-up: not the early-game action map");
        if(!activeCheats().campEntry || !layoutRow(rt,row) || row!=9)return false;
        putPortData(rt);
        put(rt,campObject+0xc0,9);put(rt,camp::kCampSlot,campObject);put(rt,camp::kCursor,1);
        c->r[2].ud[0]=camp::kMap;   // the store then names the port's nine-action map
        return false;
    }
    if(pc==camp::kActionSite){
        // 4618d8 `addiu v1, zero, 3` (no page for this action: the buzzer through +e0). Cheats: its list instead.
        const auto campObject=c->r[17].uw[0];
        if(!ourCamp(rt,campObject) || word(rt,campObject+0xc8)!=camp::kAction)return false;
        const uint32_t menu=menuOf(rt,campObject);
        putPortData(rt);put(rt,camp::kCursor,1);put(rt,camp::kListScroll,0);
        for(unsigned k=0;k<camp::kRows;++k)putText(rt,kRowText+0x40*k,camp::rowLabel(k,rt));
        switchList(rt,menu,camp::kVariant);put(rt,menu+0x208c,1);
        put(rt,campObject+0xd0,uint32_t(-int32_t(camp::kMode)));   // 4610bc: mode kMode from its first state
        featherTo(rt,campObject,menu,1);showHelp(rt,campObject);
        c->r[3].ud[0]=1;            // +e0 = 1: the confirm sound, as a page action plays
        return true;
    }
    if(pc==camp::kRowSite || pc==camp::kSwitchRowSite){
        // 463ba0 `addu a0, v1, v0` / 463f44 `addu v1, v1, a1`: the layout row of +2088 (table + 16 * variant).
        const bool first=pc==camp::kRowSite;const auto menu=c->r[first?19:4].uw[0];
        const uint32_t variant=word(rt,menu+0x2088);
        if(variant==6)   // the Settings tabs: five with Video and Quit (native_settings_tabs.h)
            if(const auto row=settingsTabsRow(rt,menu)){c->r[first?4:3].ud[0]=*row;return true;}
        if(variant!=camp::kVariant && variant!=camp::kEinVariant)return false;
        c->r[first?4:3].ud[0]=variant==camp::kVariant?camp::kRow:camp::kEinRow;
        return true;
    }
    if(pc==camp::kModeSite){
        // 4610d4 `sltiu at, v1, 0xe`: the camp's mode (+d0) picks its state function; kMode is past the table.
        const auto campObject=c->r[16].uw[0];
        coop::campRunning(rt,campObject);   // co-op: the camp is open (its opener's pad drives it, native_coop.h)
        if(c->r[3].uw[0]==camp::kMode && ourCamp(rt,campObject))runMode(rt,campObject);
        if(c->r[3].uw[0]==camp::kEinMode && ourCamp(rt,campObject))runEinherjarList(c,rt,campObject);
        return false;
    }
    // 2f07dc `sw v0, 0xfc(s2)`: element s2's string (v0) for bank s3, id s1 (2f1880's answer).
    if(settingsTabsText(c,rt))return false;
    const auto element=c->r[18].uw[0],id=c->r[17].uw[0],bank=c->r[19].uw[0];
    uint32_t campObject;
    if(!word(rt,camp::kCampSlot,campObject) || !ourCamp(rt,campObject))return false;
    // The Einherjar page's cards: an einherjar already in the party reads "Name - In party" (the card's own bank, +abc).
    if(word(rt,kCardsShown)==1 && id>=30+0x43 && id<=69+0x43)
        for(unsigned k=0;k<kCards;++k)if(element==card(rt,campObject,k)+0x9ac){
            const int einherjar=int(id)-0x43;
            if(camp::joined(rt,einherjar)){putText(rt,kCardName+0x40*k,camp::einherjarName(einherjar)+" - In party");c->r[2].ud[0]=kCardName+0x40*k;}
            return false;
        }
    if(bank!=word(rt,campObject+0x88))return false;
    const uint32_t menu=word(rt,campObject+0x60),variant=word(rt,menu+0x2088);
    if(id==camp::kLabelId && variant==1 && element==menu+camp::kEntries+8*camp::kEntrySize+camp::kEntryText && word(rt,menu+0x2080)==9){
        c->r[2].ud[0]=camp::kLabel;return false;}
    if(id==camp::kSealFirstLabel+8 && variant==0 && scrolled(rt,campObject) && element==menu+camp::kEntries+8*camp::kEntrySize+camp::kEntryText){
        c->r[2].ud[0]=camp::kLabel;return false;}
    if(variant==camp::kVariant){
        if(element==menu+camp::kTitleText && id==camp::kTitleId){c->r[2].ud[0]=kTitle;return false;}
        for(unsigned k=0;k<camp::kRows;++k)
            if(element==menu+camp::kEntries+k*camp::kEntrySize+camp::kEntryText && id==camp::kFirstRowId+k){
                putText(rt,kRowText+0x40*k,camp::rowLabel(listScroll(rt)+k,rt));c->r[2].ud[0]=kRowText+0x40*k;return false;}
    }
    if(variant==camp::kEinVariant){
        if(element==menu+camp::kTitleText && id==camp::kTitleId){c->r[2].ud[0]=camp::kEinTitle;return false;}
        const uint32_t scroll=std::min(word(rt,camp::kEinScroll),camp::kEinCount-camp::kEinRows);
        for(unsigned k=0;k<camp::kEinRows;++k)
            if(element==menu+camp::kEntries+k*camp::kEntrySize+camp::kEntryText && id==camp::kFirstRowId+k){
                putText(rt,camp::kEinText+0x40*k,camp::einherjarLabel(rt,int(30+scroll+k)));c->r[2].ud[0]=camp::kEinText+0x40*k;return false;}
    }
    if(id==camp::kHelpId || id==camp::kHelpId+1){
        const uint32_t mode=word(rt,campObject+0xd0);   // -kMode until 4610bc takes it
        if(mode==camp::kEinMode || mode==uint32_t(-int32_t(camp::kEinMode))){
            const int id=int(30+std::min(word(rt,camp::kEinScroll),camp::kEinCount-camp::kEinRows)+std::clamp(word(rt,camp::kEinCursor),1u,camp::kEinRows)-1);
            putText(rt,kListHelp,camp::einherjarHelp(rt,id));c->r[2].ud[0]=kListHelp;}
        else if(mode==camp::kMode || mode==uint32_t(-int32_t(camp::kMode))){
            putText(rt,kListHelp,camp::rowHelp(listScroll(rt)+std::clamp(word(rt,camp::kCursor),1u,camp::kRows)-1));c->r[2].ud[0]=kListHelp;}
        else if(id==camp::kHelpId && word(rt,campObject+0xc8)==camp::kAction)c->r[2].ud[0]=camp::kHelp;
    }
    return false;
}
}
