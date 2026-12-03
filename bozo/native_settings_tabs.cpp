#include "native_settings_tabs.h"
#include "native_camp_cheats.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string_view>
namespace vp2s {
namespace {
// The Settings page (overlay mod017, mode 0xc of the camp: 495580 makes it, 495760 runs it). Its object (class 16af50):
// +4 camp, +c the camp's menu, +10 / +14 message banks (title, help), +18 the panel, +1c tab (1..3), +20 the tab's
// sub-list row (Change / Undo / Default), +68 state.
constexpr uint32_t kSettingsClass=0x16af50;
// The panel (class 16af60, 0x2990 bytes): +fc its message bank, +250 + 0x11c i its row labels (12), +fa0 + 0x11c k the
// rows' choices (13), +292c the row table, +2930 rows, +2934 the edited row, +2938 + 4 row the chosen value, +2970 tab,
// +297c non-zero while its rows are edited.
constexpr uint32_t kLabels=0x250,kChoices=0xfa0,kElement=0x11c;
// Port data below the game's image (native_camp_cheats.h uses 0x82000 .. 0x82840): the panel and its real tab (the panel
// itself is told 1, the Game page, while Video or Quit is shown), the menu showing the tabs, the five-tab layout row,
// the row tables and the strings.
constexpr uint32_t kPanel=0x83000,kTab=0x83004,kMenu=0x83008,kTabsRow=0x83010,kVideoTable=0x83040,kQuitTable=0x83090,
                   kVideoChoices=0x830a0,kText=0x83100;   // kText + 0x40 * slot
constexpr uint32_t kVideoTab=4,kQuitTab=5,kTabs=5,kVideoRows=6;
// Message ids the port's rows carry (valid in the panel's bank: the Game page's first label and choices); the text site
// replaces what they show by the element.
constexpr uint16_t kLabelId=1,kChoiceIds[2]={2,3};

std::mutex lock;
std::function<std::optional<SettingsVideo>()> readVideo;
std::function<void(const SettingsVideo &)> writeVideo;
std::function<void()> quitGame;
// A change written is applied by the window at its next frame: until the window reports it (or a second passes), the
// tab shows what was written.
std::optional<SettingsVideo> pending;std::chrono::steady_clock::time_point pendingSince;
SettingsVideo undoTo;

uint32_t word(Runtime *rt,uint32_t at){
    if(at<0x80000 || at>0x1fffffc || (at&3))return 0;
    uint32_t v=0;if(const auto *p=rt->memory.hostPointer(at,4))std::memcpy(&v,p,4);return v;
}
void put(Runtime *rt,uint32_t at,uint32_t v){if(auto *p=rt->memory.hostPointer(at,4))std::memcpy(p,&v,4);}
void putHalf(Runtime *rt,uint32_t at,uint16_t v){if(auto *p=rt->memory.hostPointer(at,2))std::memcpy(p,&v,2);}
void putByte(Runtime *rt,uint32_t at,uint8_t v){if(auto *p=rt->memory.hostPointer(at,1))*p=v;}
// The game's message encoding (native_camp_cheats.cpp): ASCII - 0x1f ('?' 0x20), space 0x0e, '.' 0x19, '-' 0x0b. Letters,
// '?' and these only: a colon or an apostrophe has no glyph known to be there.
uint32_t text(Runtime *rt,unsigned slot,std::string_view s){
    s=s.substr(0,47);const uint32_t at=kText+0x40*slot;
    auto *p=static_cast<uint8_t *>(rt->memory.hostPointer(at,uint32_t(s.size())+1));if(!p)return at;
    for(char c:s)*p++=c==' '?0x0e:c=='.'?0x19:c=='-'?0x0b:uint8_t(c-0x1f);
    *p=0;return at;
}
struct VideoRow{std::string_view label,choices[2],help;};
constexpr std::array<VideoRow,kVideoRows> kVideo={{
    {"Screen Size",{"Standard","Widescreen"},"Widescreen shows more at the sides."},
    {"Display",{"Window","Full Screen"},"Full Screen covers the whole monitor."},
    {"Frame Rate",{"Normal","Smooth"},"Smooth draws frames between the game frames."},
    {"Anti-aliasing",{"Off","On"},"Smooth the edges of the 3D."},
    {"Texture Filtering",{"Off","On"},"Sharper textures at a distance."},
    {"Pause When Inactive?",{"Yes","No"},"Hold the game while another window is active."}}};
// The text slots: tab labels, tab help lines, the question, the rows' labels, choices and help lines, the Quit page.
enum Slot:unsigned{kVideoLabel,kQuitLabel,kVideoHelp,kQuitHelp,kQuestion,kQuitRow,kRowLabel,kRowChoice=kRowLabel+kVideoRows,
                   kRowHelp=kRowChoice+2*kVideoRows};

SettingsVideo current(){
    std::lock_guard l(lock);
    std::optional<SettingsVideo> now=readVideo?readVideo():std::nullopt;
    if(pending){
        if((now && *now==*pending) || std::chrono::steady_clock::now()-pendingSince>std::chrono::seconds(1))pending.reset();
        else return *pending;
    }
    return now.value_or(SettingsVideo{});
}
void write(const SettingsVideo &v){
    std::lock_guard l(lock);
    if(!writeVideo)return;   // no window (headless): nothing to change
    std::fprintf(stderr,"[vp2s:settings] Video: widescreen %d, full screen %d, smooth %d, anti-aliasing %d, texture filter %d, pause %d\n",
                 v.widescreen,v.fullscreen,v.smooth,v.antiAliasing,v.textureFilter,v.pauseInBackground);
    pending=v;pendingSince=std::chrono::steady_clock::now();writeVideo(v);
}
bool *field(SettingsVideo &v,unsigned row){
    switch(row){case 0:return &v.widescreen;case 1:return &v.fullscreen;case 2:return &v.smooth;case 3:return &v.antiAliasing;
                case 4:return &v.textureFilter;default:return &v.pauseInBackground;}
}
// The choice shown for a row (0 the first). Pause When Inactive? lists Yes first.
uint32_t choiceOf(const SettingsVideo &v,unsigned row){SettingsVideo c=v;const bool on=*field(c,row);return row==5?(on?0:1):(on?1:0);}
void choose(SettingsVideo &v,unsigned row,uint32_t choice){*field(v,row)=row==5?choice==0:choice==1;}

uint32_t settingsOf(Runtime *rt,uint32_t menu){
    const uint32_t camp=word(rt,menu+0x12c),s=camp?word(rt,camp+0x40):0;
    return s && word(rt,s)==kSettingsClass?s:0;
}
// The tab the panel shows: the port's record for it, else its own +2970.
uint32_t realTab(Runtime *rt,uint32_t panel){return word(rt,kPanel)==panel?word(rt,kTab):word(rt,panel+0x2970);}
void putTables(Runtime *rt){
    // Rows: y, label id, choices, then count and the Game rows' 2, 1, 0. Choices: column, line, id.
    for(unsigned r=0;r<kVideoRows;++r){
        const uint32_t row=kVideoTable+12*r,choices=kVideoChoices+8*r;
        putHalf(rt,row,uint16_t(66*r));putHalf(rt,row+2,kLabelId);put(rt,row+4,choices);
        putByte(rt,row+8,2);putByte(rt,row+9,2);putByte(rt,row+10,1);putByte(rt,row+11,0);
        for(unsigned k=0;k<2;++k){putByte(rt,choices+4*k,uint8_t(k));putByte(rt,choices+4*k+1,0);putHalf(rt,choices+4*k+2,kChoiceIds[k]);}
    }
    // Quit: one row, a label and no choices.
    putHalf(rt,kQuitTable,0);putHalf(rt,kQuitTable+2,kLabelId);put(rt,kQuitTable+4,0);put(rt,kQuitTable+8,0x00010202);
}
// The panel's values from the window's settings (498fa0's part for the port's tabs), and back (4988b0's).
void fillValues(Runtime *rt,uint32_t panel,uint32_t tab){
    if(tab!=kVideoTab)return;
    const SettingsVideo v=current();
    for(unsigned r=0;r<kVideoRows;++r)put(rt,panel+0x2938+4*r,choiceOf(v,r));
}
void applyValues(Runtime *rt,uint32_t panel,uint32_t tab){
    if(tab!=kVideoTab)return;
    SettingsVideo v=current();
    for(unsigned r=0;r<kVideoRows;++r)choose(v,r,std::min(word(rt,panel+0x2938+4*r),1u));
    if(!(v==current()))write(v);
}
void quit(){
    std::fprintf(stderr,"[vp2s:settings] Quit: the game ends\n");
    std::function<void()> f;{std::lock_guard l(lock);f=quitGame;}
    if(f)f();
}
constexpr uint32_t kSites[]={0x495bec,0x495c84,0x495ca0,0x495ca8,0x495cb0,0x496028,0x4961d8,0x496268,0x497154,0x497160,0x4976c0,
                             0x4988d4,0x498fa4,0x499898};
}
void setSettingsVideoBridge(std::function<std::optional<SettingsVideo>()> read,std::function<void(const SettingsVideo &)> write){
    std::lock_guard l(lock);readVideo=std::move(read);writeVideo=std::move(write);
}
void setSettingsQuit(std::function<void()> f){std::lock_guard l(lock);quitGame=std::move(f);}
bool settingsTabsOn(){
    static const bool on=[]{const char *v=std::getenv("VP2S_SETTINGS_TABS");return !v || std::string_view(v)!="0";}();
    return on;
}
bool settingsTabsSite(uint32_t pc){return std::find(std::begin(kSites),std::end(kSites),pc)!=std::end(kSites);}
std::optional<uint32_t> settingsTabsRow(Runtime *rt,uint32_t menu){
    if(!rt || !settingsTabsOn())return std::nullopt;
    // Title 8 (Settings), five entries 25 apart (list height 25 n - 10, as the game's rows), labels from 0x2c: Game,
    // Environment, Controls, then 0x2f / 0x30, which the text site names Video and Quit.
    put(rt,kTabsRow,8);put(rt,kTabsRow+4,25*kTabs-10);put(rt,kTabsRow+8,kTabs);put(rt,kTabsRow+12,0x2c);
    put(rt,kMenu,menu);
    return kTabsRow;
}
std::optional<bool> nativeSettingsTabsInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(!settingsTabsSite(pc))return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native settings tabs site has no CPU record");
    if(!settingsTabsOn())return false;
    const auto reg=[&](int i){return c->r[i].uw[0];};
    const auto set=[&](int i,uint32_t v){c->r[i].ud[0]=v;};
    switch(pc){
    case 0x495bec:{
        // State 2 (the tab list), the highlight moved from a0 to s2 (the game wraps over three: 1 up -> 3, 3 down -> 1):
        // over five instead, before the highlight, help line, feather and panel follow s2. v1: the pad's repeat bits.
        const uint32_t s=reg(17),from=reg(4);
        const uint32_t to=(reg(3)&0x10)?(from>1?from-1:kTabs):(from<kTabs?from+1:1);
        set(18,to);put(rt,s+0x1c,to);
        return false;
    }
    case 0x495c84:   // Confirm on a tab: the feather stays on Quit (Quit asks at once, the list stays).
        if(word(rt,reg(17)+0x1c)==kQuitTab){set(5,kQuitTab);return true;}
        return false;
    case 0x495ca0:{  // `sw v1, 0x2088(a0)`: the tab's sub-list is variant tab + 6; Video takes the Game tab's (7).
        const uint32_t tab=word(rt,reg(17)+0x1c);
        if(tab==kVideoTab){undoTo=current();set(3,7);return false;}
        return tab==kQuitTab;  // Quit: no sub-list
    }
    case 0x495ca8:return word(rt,reg(17)+0x1c)==kQuitTab;   // no list change for Quit
    case 0x495cb0:   // the next state: Quit goes to the question (state 7, Undo's: bank +14, message 0x38)
        if(word(rt,reg(17)+0x1c)==kQuitTab){set(2,6);return true;}
        return false;
    case 0x496028:case 0x496268:{
        // State 8 (Undo answered Yes) / 10 (Default answered Yes): the tab's own restore. v1 0 takes none of the game's;
        // the panel is then rebuilt (497140 with 0) and state 3 shows the sub-list again.
        const uint32_t tab=word(rt,reg(17)+0x1c);
        if(tab==kVideoTab){write(pc==0x496028?undoTo:SettingsVideo{});set(3,0);return true;}
        if(tab==kQuitTab && pc==0x496028){quit();set(3,0);return true;}
        return false;
    }
    case 0x4961d8:   // after the question: Quit's No returns to the tab list (state 1), not to a sub-list (3)
        if(word(rt,reg(17)+0x1c)==kQuitTab){set(2,1);return true;}
        return false;
    case 0x497154:   // 497140(panel, tab): the tab shown now, against the one asked for
        set(2,realTab(rt,reg(16)));return true;
    case 0x497160:{  // its store: the port's record of the real tab; the panel itself is told Game for Video and Quit
        const uint32_t tab=reg(5);
        put(rt,kPanel,reg(16));put(rt,kTab,tab);
        if(tab>=kVideoTab)set(5,1);
        return false;
    }
    case 0x4976c0:{  // the Game page's build (497670) after it set its table: the port's table for Video and Quit
        const uint32_t panel=reg(4),tab=realTab(rt,panel);
        if(tab==kVideoTab || tab==kQuitTab){
            putTables(rt);
            put(rt,panel+0x292c,tab==kVideoTab?kVideoTable:kQuitTable);put(rt,panel+0x2930,tab==kVideoTab?kVideoRows:1);
        }
        return false;
    }
    case 0x4988d4:case 0x498fa4:{
        // 4988b0 (the panel's values written to the game's settings) / 498fa0 (read from them) switch on +2970: the port's
        // tabs do their own and leave the game's settings alone (a0 / a1 0 takes no case).
        const uint32_t panel=reg(4),tab=realTab(rt,panel);
        if(tab!=kVideoTab && tab!=kQuitTab)return false;
        if(pc==0x4988d4){applyValues(rt,panel,tab);set(4,0);}
        else{fillValues(rt,panel,tab);set(5,0);}
        return true;
    }
    case 0x499898:   // the panel's set-up (4995b0) clears its tab: so does the port's record
        put(rt,kPanel,reg(18));put(rt,kTab,0);
        return false;
    }
    return false;
}
bool settingsTabsText(R5900Context *c,Runtime *rt){
    if(!settingsTabsOn())return false;
    const uint32_t element=c->r[18].uw[0],id=c->r[17].uw[0],bank=c->r[19].uw[0];
    const uint32_t menu=word(rt,kMenu);
    if(!menu || word(rt,menu+0x10)!=camp::kMenuClass)return false;
    const auto answer=[&](uint32_t at){c->r[2].ud[0]=at;return true;};
    // The list's fourth and fifth labels (0x2f, 0x30: the sub-list's Change and Undo in the game).
    if(word(rt,menu+0x2088)==6 && word(rt,menu+0x2080)==kTabs && bank==word(rt,menu+0x2098))
        for(unsigned k=3;k<kTabs;++k)
            if(element==menu+camp::kEntries+k*camp::kEntrySize+camp::kEntryText && id==0x2c+k)
                return answer(text(rt,k==3?kVideoLabel:kQuitLabel,k==3?"Video":"Quit"));
    const uint32_t s=settingsOf(rt,menu);if(!s)return false;
    const uint32_t state=word(rt,s+0x68),tab=word(rt,s+0x1c);
    if(bank==word(rt,s+0x14)){
        // The tab list's help line (0x39 + tab; the sub-list's are 0x3c + row, from state 3).
        if((state==1 || state==2) && tab==kVideoTab && id==0x3d)return answer(text(rt,kVideoHelp,"Adjust video options."));
        if((state==1 || state==2) && tab==kQuitTab && id==0x3e)return answer(text(rt,kQuitHelp,"Quit the game."));
        if(tab==kQuitTab && id==0x38)return answer(text(rt,kQuestion,"Quit the game?"));
    }
    const uint32_t panel=word(rt,s+0x18);if(!panel)return false;
    const uint32_t shown=realTab(rt,panel);
    if((shown!=kVideoTab && shown!=kQuitTab) || bank!=word(rt,panel+0xfc))return false;
    for(unsigned r=0;r<kVideoRows;++r)
        if(element==panel+kLabels+kElement*r){
            if(shown==kQuitTab)return r==0 && answer(text(rt,kQuitRow,"Close the game and return to the desktop."));
            return answer(text(rt,kRowLabel+r,kVideo[r].label));
        }
    if(shown==kVideoTab){
        for(unsigned k=0;k<2*kVideoRows;++k)
            if(element==panel+kChoices+kElement*k)return answer(text(rt,kRowChoice+k,kVideo[k/2].choices[k%2]));
        // The edited row's help line (the Game page's 0x40 + row, while the rows are edited).
        if(id>=0x40 && id<0x40+kVideoRows && word(rt,panel+0x297c)!=0)return answer(text(rt,kRowHelp+id-0x40,kVideo[id-0x40].help));
    }
    return false;
}
}
