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
constexpr uint32_t kRows=4,kFirstRowId=0x25,kTitleId=9;// placeholder ids the text site replaces (valid in the bank)
// With Sealstones (all nine slots used): the main list scrolls by one entry to show Cheats as a tenth. Sites (mod003)
// the set-up's common tail 4634d0 and the cursor store 461540; (mod001) the string lookup's id 2f07d0.
constexpr uint32_t kSealSetupSite=0x4634d0,kScrollSite=0x461540,kTextIdSite=0x2f07d0;
constexpr uint32_t kSealMap=0x48db38;                  // the Sealstones action map [1..9]
constexpr uint32_t kSealFirstLabel=0xa;                // layout row 0's first label (Items .. Data: 0xa .. 0x12)
// Port data below the game's image (the PS2 kernel's RAM; 0x80000 holds the warp snippet): saved with save states.
constexpr uint32_t kMap=0x82000,kCampSlot=0x82010,kCursor=0x82014,kRow=0x82018,kLabel=0x82030,kHelp=0x82050;
constexpr uint32_t kSealMapCopy=0x82200,kScrolled=0x82210;   // the scrolled list's map ([1..9] or [2..10]) and state
// The Cheats list's rows: label and help line for the current cheat values; Confirm on a row.
std::string rowLabel(unsigned row);
std::string rowHelp(unsigned row);
void confirmRow(unsigned row);
}
}
