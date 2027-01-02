#pragma once
#include "bozo/runtime.h"
#include "bozo/state.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>
// Cheats (the F2 panel's Cheats tab, bozo/main.cpp). They change values only the way the game itself does: through
// its own setters, so its anti-cheat checksums (party records +14/+18/+34, docs/BOZO_MIGRATION.md) stay valid.
namespace vp2s {
struct NativeCheats {
    std::atomic<bool> infiniteHealth{false};   // party HP held at its maximum in battle
    std::atomic<bool> weakEnemies{false};      // live enemies in battle held at 1 HP (one hit wins)
    // Test sweeps only (VP2S_CHEAT_STRONG_PARTY=<hp>, no menu entry): live party members' battle records get this base
    // and max HP and are held full, so a late battle can be run with an early save's party (0: off).
    std::atomic<uint32_t> strongParty{0};
    // Test sweeps only (VP2S_CHEAT_UNDYING=1, no menu entry): party battle records lose the incapacitating flags
    // 0x0002 / 0x0800 (statuses, battles 0x63 / 0xcb) and 0x0020 (fallen) each frame and get their HP back, so a battle runs on.
    std::atomic<bool> undying{false};
    // Tests only (VP2S_CHEAT_SOUL_CRUSH=<value>, env, no menu entry): the battle's Soul Crush gauge kept at least at that
    // value each frame (99: every hit opens a Soul Crush) and every weapon marked "Special Attack", so pad scripts reach Soul Crushes (sweeps of their effects).
    std::atomic<int> soulCrush{-1};
    // Tests only (VP2S_CHEAT_ALL_ITEMS=<count>, env, no menu entry): every item the table allows held at that count, each
    // use logged ("item used"), so pad scripts can walk the battle Items list (sweeps of item effects).
    std::atomic<int> allItems{0};
    // Test sweeps only (VP2S_CHEAT_DEFEAT_ENEMIES=1, no menu entry): live enemies drop to 0 HP under their checksum, so
    // the game's own death check and victory flow run without the party having to reach them.
    std::atomic<bool> defeatEnemies{false};
    // VP2S_CHEAT_DEFEAT_ENEMIES=2 also marks them fallen (flag 0x0020 under the flags checksum, as undying clears it): VP2
    // runs an enemy's death on a hit, which a sweep's pad script may never land.
    std::atomic<bool> fellEnemies{false};
    // The camp menu's Cheats entry (bozo/native_camp_cheats.cpp): on in the window, VP2S_CHEAT_MENU=1 for tests.
    std::atomic<bool> campEntry{false};
    std::atomic<int64_t> setMoney{-1};          // a request: the party's money (OTH) becomes this, then -1
    std::atomic<int64_t> money{-1};             // the money last read (-1: not known yet)
    // EXP: battle gains multiplied by this (1: off), on the battle's total (nativeExpTotalInstruction): shown on the
    // results screen and split before the level-up check, so the levels follow the multiplied EXP.
    std::atomic<int> expMultiplier{1};
    // Drops (issue #9): every item roll in battle succeeds (nativeDropInstruction): an enemy's own drop (mod028 410cc0)
    // and the battle's bonus item (3e2ec4), as the pnach codes D03E2EC8/D0410CC4 do on a PS2.
    std::atomic<bool> alwaysDrop{false};
    // Items x90 (issue #9): every item held (not the key items 2a2..2a7, 2b1 nor ids from 2ee) is raised to 90 each
    // frame, at most its stack limit, as the pnach's code cave at mod020 49ebb4 does when the item list is read.
    std::atomic<bool> itemsAt90{false};
    // Issue #6 (Trulio's SLUS-21452 pnach): each is a native site of nativeCheatSiteInstruction that does what the
    // pnach's instruction patch does, while it is on. Nothing is written into the game's code, so its code checksums
    // never see a change and the pnach's "Disable Anti-Cheat Systems" code is not needed.
    std::atomic<bool> infiniteAp{false};       // AP is never spent and every action stays allowed (no attack limit)
    std::atomic<bool> freeDash{false};         // dashing in battle costs no AP
    std::atomic<bool> cheapSkills{false};      // attacks and spells cost 1 AP, battle skills 0
    std::atomic<bool> cheapHeavenly{false};    // Freya's Heavenly Punishment costs 15 AP instead of 42
    std::atomic<bool> menuAlways{false};       // the battle menu has no cooldown
    std::atomic<bool> autoAttack{false};       // party members attack as if their button were held
    std::atomic<bool> fullGauge{false};        // issue #9: any gain fills the special attack (Soul Crush) gauge
    std::atomic<bool> fastSkills{false};       // issue #9: a won battle masters the skills the equipment gives
    std::atomic<bool> lateCharacters{false};   // late-game characters in battle early no longer stop the game
    std::atomic<bool> crystals40k{false};      // a battle's crystal reward becomes 40000
    std::atomic<bool> noEncounters{false};     // the Elusive Air Law sealstone's effect: no encounter
    std::atomic<bool> infinitePhotons{false};  // no limit of 3 photons
    std::atomic<bool> party36{false};          // up to 36 characters, not 33
    std::atomic<bool> equipAll{false};         // every character can equip every weapon and armour
    std::atomic<bool> dupeAttacks{false};      // the same attack can be set more than once
    std::atomic<bool> skillPoints36{false};    // characters get 36 skill points
    std::atomic<bool> sealstoneSwaps{false};   // no limit on sealstone withdrawals
    std::atomic<bool> unlockSealstones{false}; // restoring a sealstone restores them all (but five puzzle ones)
    std::atomic<bool> keepCharacters{false};   // the story no longer takes characters 1, 2, 4..10 out of the party
    std::atomic<bool> floatCircle{false};      // on the field, holding Circle alone lifts the leader (jump, then hold)
    std::atomic<bool> weaponMods{false};       // Trulio's changes to Ether Laser, the Ether set, Angel Slayer, Gungnir, Bloody Murder
    // Graphics switches (issue #6, also pnach codes): off removes that effect.
    std::atomic<bool> noAliciaShadow{false},noShadows{false},noSkyBloom{false},noSun{false},noOverlay{false},noForestFilter{false},noFoliageShadows{false};
    // Party copies (user 2026-12-15: four Alicias in one battle party). The battle party is the roster's records 0..3
    // (save block 2, 36 records of 0x140; the game's Party > Configure page swaps records), so a copy is a second record
    // of the same character: its own HP, EXP, levels, equipment and statuses. Requests, applied between frames:
    // copyMember (a roster index) is copied into the first free record, then swapped into party slot copySlot (0..3, the
    // square / cross / triangle / circle positions) unless it is -1; removeCopies takes out every record whose character
    // an earlier record already has. Refused in battle. The battle's own duplicate check (a hang) is passed by
    // nativeCheatSiteInstruction (mod028 3af1e8).
    std::atomic<int> copyMember{-1},copySlot{-1};
    std::atomic<bool> removeCopies{false};
    std::atomic<int> copyResult{0};            // the last request's outcome for the panel: 1 done, -1 refused, 0 none
    // Read each frame for the panel: the roster's character ids (0: an empty record).
    static constexpr unsigned kRoster=36;
    std::array<std::atomic<uint16_t>,kRoster> rosterIds{};
    std::atomic<bool> rosterKnown{false};
    // Items: a request (id, count; -1 none) and, read each frame, the count held of every item id.
    static constexpr unsigned kItems=0x2ef;
    std::atomic<int> giveItem{-1},giveCount{0};
    std::atomic<bool> inventoryKnown{false};
    std::array<std::atomic<uint8_t>,kItems> counts{};
};
NativeCheats &nativeCheats();
// An online co-op session is live: every machine must compute the same game, so what one machine's settings change in
// it (cheats, teleports, debug injections) is off. The game-side cheat code reads activeCheats(): this machine's
// switches, or all off during a session (the requests wait until it ends). A switch's own RAM already in the game (a
// cheat applied before the session) is in the host's state, so every machine has it; nothing is undone during one.
bool onlineSession();
bool onlineGuest();   // this machine is a guest of a live session
const NativeCheats &activeCheats();
// User 2026-12-16: "sync the host to everyone, so players can still play with cheats". During a session every machine
// uses the session's settings: the host's cheat switches, Game Rate, stick dead zone and 16:9 style as they were when
// the host captured the session's state (they travel in it: serializeSessionSettings). A change on the host (a
// switch, a setting, a one-shot request such as money or items, applied on the host) makes the host send its state
// again (the engine's resync), so every machine takes it at the same frame. A guest's own choices wait until the
// session ends. Outside a session: this machine's own (activeCheats() == nativeCheats()).
struct SessionSettings {int gameRate=60,deadZone=-1;bool stretched=false;};
const SessionSettings &sessionSettings();
void serializeSessionSettings(bozo::state::Archive &a);   // writing: the session takes this machine's own first
// The host's own differ from the session's, or a request was applied online: the host should resync (game thread).
// The host asks at most every few seconds until a capture takes the change.
bool sessionResyncWanted();
// What differs from the session's settings on the host ("" when nothing does), for the log.
std::string sessionChange();
// The session's shared settings and cheat switches as one number (the same on every machine of a session).
uint64_t sessionSettingsDigest();
void noteSessionRequest();   // a one-shot request applied on the host while live
// The camp menu's Cheats page runs on every machine alike (the opener's pad): online it shows and changes the session's
// copy (campCheats), and campCheatsChanged() keeps the host's own in step (no resync to undo it).
NativeCheats &campCheats();
void campCheatsChanged();
// Party record layout (persistent records [1d3694] + i*0x140; battle copies 0x160 apart), its XOR keys.
namespace party {
constexpr uint32_t kHpKey=0x1c6f7603,kMaxHpKey=0x7db9fc97,kBaseMaxHpKey=0x358ff46b,kFlagsKey=0xa9c3;
constexpr uint8_t kLevelKey=0xb9,kKindKey=0x65;
constexpr uint32_t kMoneyKey=0x37ce67a3,kMoneyMax=99999999;
// Inventory: [35ec18] -> one u32 per item id, (flag 1 << 24) | (count << 16) | id, unencoded. Item table: [35ec08],
// 0x38 bytes per item, +30 its stack limit (99 for most).
constexpr uint32_t kExpKey=0x6cdf397e;   // +04, under the flags checksum +14
constexpr uint32_t kInventory=0x35ec18,kItemTable=0x35ec08;
// Battle combatants: the scene [1d366c] holds a pointer to the battle (class 16f7a0) at +cb88 when started from map 79,
// but a variable-length block earlier in the scene moves it (+cb28 from a dungeon map: field encounters), so it is
// found by its class in +c000..+d800 (seen at +cb28, +cb88 and +cd68). Party units +34..+40, enemy units +44..+60 of the battle, each unit's record at
// +818; the party's battle records also sit in four slots 0x44 after the battle pointer.
// The Soul Crush gauge: a halfword 0x12 after the battle pointer in the scene, XOR e51f, 325 per point shown (32500 =
// 100). Its owner [36d880] (the battle module's) points at it from +68 (+fa there) and guards it at +20: (gauge + its
// +56) ^ 9ed7, 16 bits; the game reads 0 when that fails (37a18c). Found by RAM diffs of battle 0x18 frames showing 25,
// 14, 25, 14, 0.
constexpr uint32_t kSoulCrushGauge=0x12,kSoulCrushKey=0xe51f,kSoulCrushPerPoint=325,kSoulCrushOwner=0x36d880;
constexpr uint32_t kBattleClass=0x16f7a0,kBattleSearchFrom=0xc000,kBattleSearchTo=0xd800,kPartySlots=0x44,kUnitRecord=0x818;
// The roster: save block 2 (the block table at 1d3690: 16 pointers, their ids at +40), 36 records of 0x140; the
// character id of a record is (lh +0 ^ 3f97) ^ ((+1c & 7fff) ^ 3b9a), 0 for an empty record. The battle party is
// records 0..3, in the order of the attack buttons (square, cross, triangle, circle).
constexpr uint32_t kBlockTable=0x1d3690,kRosterBlock=2,kRecordSize=0x140,kBattlePartySize=4;
constexpr uint16_t kIdKey=0x3f97,kIdSaltKey=0x3b9a;
// The battle's duplicate check (mod028 3af188..3af224, at battle start): party members t5 and a2 with the same id
// (a3 == v1 after `xor v1, a1, v1` at 3af1e8) end in an endless loop at 3af1f8.
constexpr uint32_t kDuplicateCheckSite=0x3af1e8,kDuplicateCheckWord=0x00a31826;
// The battle's duplicate attack check (mod028 3af3b0..3af47c, for each used attack slot of each party member): another
// slot with the same attack ends in an endless loop at 3af450, and nothing else comes of it. The site is its loop
// condition (`slti a2, a1, 4`): never true, so no slot is compared.
constexpr uint32_t kDuplicateAttackSite=0x3af478,kDuplicateAttackWord=0x28a60004;
// The battle's banter pick (mod028 3b9d30..3b9e9c, the 51 two-character rows at 50ecf0): a row qualifies when s4, the
// party members (ids at s1, s5 of them) matching either of its characters, is 2 or more (`slti t3, s4, 2` at 3b9dd0).
// Copies of one character made every row of that character qualify; the builder then found no speaker, left the task's
// count (+1c) unset and the task read past its 8 units (a stop at 36dca8). With copies in the party it counts the row's
// characters present instead, as the game does for a party of different characters.
constexpr uint32_t kBanterSite=0x3b9dd0,kBanterWord=0x2a8b0002;
uint32_t rosterBase(Runtime *);   // 0 when the roster is not loaded
int rosterId(Runtime *,uint32_t record);
// The copy's record index, or -1 (no roster, in battle, an empty source, no free record).
int copyRosterMember(Runtime *,unsigned from,int slot);
// How many copies were taken out (the roster closed up behind each, an empty record last).
unsigned removeRosterCopies(Runtime *);
// The character's name (story characters 1..15, einherjar 30..69), "" when unknown.
const char *characterName(int id);
}
// At each frame's end (the game's thread, between frames): live party members in battle back to full HP, and a
// money request applied.
void applyNativeCheats(Runtime *);
// The EXP multiplier on the battle's total (mod028 3d4134 `xor v0, a0, a2`: the total a0, clamped by the game, encoded
// into the results' +42c at 3d4138 before its checksum). The results screen shows the multiplied total and 3d0030
// splits it between the party before the level-up check 2f6180. Observes: the xor itself runs as compiled.
std::optional<bool> nativeExpTotalInstruction(R5900Context *,Runtime *,uint32_t pc);
// Drops: mod028 410cc0 `sltu at, v0, s0` (a random value mod 1224600 below the enemy's drop chance s0) gets s0 above any
// roll; 3e2ec4 `addiu v1, zero, 0x459` (the bonus item given when a0, a battle grade + 0x454, is 0x459) gets a0 = 0x459.
// Both sites run as compiled after it; s0 and a0 are rewritten by the game right after.
std::optional<bool> nativeDropInstruction(R5900Context *,Runtime *,uint32_t pc);
// Issue #6: one site per pnach instruction patch (or the instruction that sets the patched branch's condition), each
// checked against its original word, so another module's code at the same address is left alone.
// The issue #6 switches by name (VP2S_CHEAT_SITES, the F2 panel), in the panel's order.
// campLabel / campHelp: the camp menu's Cheats list (its font has letters, digits, space, '.', '-' and '%'); a "no..."
// switch reads "<campLabel> Off" while on.
struct NativeCheatSwitch { const char *name; std::atomic<bool> NativeCheats::*flag; const char *label,*campLabel,*campHelp; };
const std::vector<NativeCheatSwitch> &nativeCheatSwitches();
// F2 > Cheats > Keep my cheats (issue #9), off by default: the player's switches and EXP multiplier are kept in a file
// (cheats.ini in the user folder) and are on again at the next start. One-shot actions (money, items, copies) and the test
// switches are not. loadKeptCheats names the file and takes its choices; updateKeptCheats, once a frame on the game's
// thread, writes it when a choice changed, in the panel or in the camp menu. Without a file name neither does anything.
void loadKeptCheats(const std::filesystem::path &file);
void updateKeptCheats();
bool keepCheats();
void setKeepCheats(bool on);
// The sites (module, pc, word) are listed in tools/vp2_bozo_kernel.py CHEAT_SITES.
std::optional<bool> nativeCheatSiteInstruction(R5900Context *,Runtime *,uint32_t pc);
}
