#pragma once
#include "bozo/runtime.h"
#include <cstdint>
#include <optional>
#include <string>
// The camp menu's Cheats entry (user 2026-11-30: a real game entry, not a native look-alike). Before Sealstones are
// unlocked the camp menu lists 8 of its 9 entry slots; with the switch on (NativeCheats::campEntry) the ninth becomes
// "Cheats", action 10. Confirm opens the Cheats list in the menu's own list widget (layout variant 11), run by a camp
// mode of the port's own (docs/BOZO_MIGRATION.md, "The camp menu's Cheats entry").
namespace vp2s {
// With Sealstones unlocked the nine slots are all used: the main list scrolls (Equip .. Data, Cheats).
// Sites (mod003): the camp set-up's action map store 4634c8, the default action 4618d8, the layout row address in
// 463b00 / 463ec0 (463ba0, 463f44), the camp mode dispatch 4610d4; (mod001) the text string store 2f07dc.
std::optional<bool> nativeCampCheatsInstruction(R5900Context *,Runtime *,uint32_t pc);
// Between frames: the layout table's early-game row (9 entries with the switch on, the game's 8 off) and the port's
// data in guest RAM.
void applyCampCheatsTable(Runtime *);
namespace camp {
constexpr uint32_t kSetupSite=0x4634c8,kTextSite=0x2f07dc,kActionSite=0x4618d8,kRowSite=0x463ba0,kSwitchRowSite=0x463f44,kModeSite=0x4610d4;
constexpr uint32_t kGameMap=0x48db48;                  // the early-game action map [1,2,3,4,6,7,8,9]
constexpr uint32_t kLayout=0x48dc70;                   // layout rows, 16 bytes: title id, list height, count, first label id
constexpr uint32_t kMenuClass=0x167730;                // the menu object's vtable (+10), built at 462628
constexpr uint32_t kAction=10,kHelpId=0x33+kAction;    // help line id = 0x33 + action
constexpr uint32_t kLabelId=0x13+8;                    // what the ninth slot's label id becomes (first + 8)
constexpr uint32_t kEntries=0x4e0,kEntrySize=0x310,kEntryText=0x198,kTitleText=0x1fc;
constexpr uint32_t kVariant=11;                        // the Cheats list's layout variant (the game's are 0..10)
constexpr uint32_t kMode=0x20;                         // the Cheats list's camp mode (+d0; the game's are 0..13)
// kRows: the rows shown (the list's height, as the main list's nine); the list scrolls over all its entries (entries()).
constexpr uint32_t kRows=9,kFirstRowId=0x25,kTitleId=9;// placeholder ids the text site replaces (valid in the bank)
// With Sealstones (all nine slots used): the main list scrolls by one entry to show Cheats as a tenth. Sites (mod003)
// the set-up's common tail 4634d0 and the cursor store 461540; (mod001) the string lookup's id 2f07d0.
constexpr uint32_t kSealSetupSite=0x4634d0,kScrollSite=0x461540,kTextIdSite=0x2f07d0;
constexpr uint32_t kSealMap=0x48db38;                  // the Sealstones action map [1..9]
constexpr uint32_t kSealFirstLabel=0xa;                // layout row 0's first label (Items .. Data: 0xa .. 0x12)
// Port data below the game's image (the PS2 kernel's RAM; 0x80000 holds the warp snippet): saved with save states.
constexpr uint32_t kMap=0x82000,kCampSlot=0x82010,kCursor=0x82014,kRow=0x82018,kLabel=0x82030,kHelp=0x82050;
constexpr uint32_t kSealMapCopy=0x82200,kScrolled=0x82210;   // the scrolled list's map ([1..9] or [2..10]) and state
constexpr uint32_t kListScroll=0x82220;                     // the Cheats list's first entry shown (0..entries() - kRows)
// The Cheats list's entries: the first six, the party copy actions (kCopyRow: the first party member copied into a
// free roster record, placed with the game's Party > Configure; kRemoveCopiesRow: every copy out, NativeCheats), the
// issue #6 switches (nativeCheatSwitches()), then Einherjar. Label and help line for the current cheat values; Confirm
// on an entry.
constexpr unsigned kCopyRow=6,kRemoveCopiesRow=7;
unsigned entries();
std::string rowLabel(unsigned entry,Runtime *rt=nullptr);
std::string rowHelp(unsigned entry);
void confirmRow(unsigned entry);
// The last row opens the Einherjar page (layout variant 12 with no rows, camp mode 0x21): the four party cards show the
// einherjar (ids 30..69) with portrait and name, the feather on the highlighted card, scrolling past the fourth; Confirm joins the highlighted one through the game's own join
// (native_warp.h), Cancel returns to the Cheats list. Names: the camp bank's 0x61 + id - 30 (message 008af3c010).
unsigned einherjarEntry();   // the last entry
constexpr uint32_t kEinVariant=12,kEinMode=0x21,kEinRows=4,kEinCount=40;   // kEinRows: the four party cards
// Port data (with the others below the game's image): its layout row, cursor (card 1..4), scroll (0..36), title, row texts.
constexpr uint32_t kEinRow=0x82280,kEinCursor=0x82290,kEinScroll=0x82294,kEinTitle=0x822a0,kEinText=0x822c0;   // + 0x40 * row
std::string einherjarName(int id);
// A row of the list: the name, "joins" once queued, "joined" once in the roster.
std::string einherjarLabel(Runtime *rt,int id);
// The help line on that page: what Confirm does for the highlighted one.
std::string einherjarHelp(Runtime *rt,int id);
bool joined(Runtime *rt,int id);
}
}
