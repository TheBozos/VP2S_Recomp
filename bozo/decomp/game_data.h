// The game's persistent data (what the memory card saves): the game-data manager's block table, the general record
// (money), the roster of party records, the inventory and the item table. Views over guest RAM (decomp/guest.h).
//
// The game keeps most fields XOR-keyed and under checksums (its anti-cheat over RAM). The views give both the raw
// words and the plain values, and the checksum formulas, written down once here.
#pragma once

#include "decomp/guest.h"
#include "decomp/guest_bytes.h"

namespace vp2s::decomp {

// The game-data manager's block table (0x1d3690): 16 block pointers, their ids at +0x40.
constexpr uint32_t kBlockTable=0x1d3690,kBlockCount=16,kBlockIds=0x40;
constexpr uint32_t kRosterBlock=2,kStoryBlock=3;
// The inventory: [0x35ec18] -> one u32 per item id, (held 1 << 24) | (count << 16) | id, not keyed.
// The item table: [0x35ec08] -> 0x38 bytes per item, +0x30 its stack limit (0: none given, 99 is used then).
constexpr uint32_t kInventoryPointer=0x35ec18,kItemTablePointer=0x35ec08;
constexpr uint32_t kItemSize=0x38,kItemStackLimit=0x30,kItemIds=0x2ef;

// The block with this id (0 when absent), and the general record (the table's first pointer).
inline uint32_t blockWithId(Runtime *rt,uint32_t id){
    for(uint32_t i=0;i<kBlockCount;++i){
        uint32_t blockId,block;
        if(!loadWord(rt,kBlockTable+kBlockIds+4*i,blockId) || blockId!=id)continue;
        if(!loadWord(rt,kBlockTable+4*i,block))return 0;
        return block;}
    return 0;
}
// A block's size: from the block to its heap chunk's end. The chunk's header (the allocator's: size with the header,
// a tag 0x4058xxxx, the next chunk = this chunk's end) is 0x20 bytes before the block, or more when the block starts
// past a prefix of its chunk (the roster: 0x10). 0 when no header is found.
inline uint32_t blockSize(Runtime *rt,uint32_t block){
    block&=0x1fffffff;
    for(uint32_t back=0x20;back<=0x60;back+=0x10){
        const uint32_t header=block-back;uint32_t size=0,tag=0,next=0;
        if(!loadWord(rt,header,size) || !loadWord(rt,header+4,tag) || !loadWord(rt,header+8,next))return 0;
        if((tag>>16)==0x4058 && size>back && size<=0x100000 && (next&0x1fffffff)==header+size)return size-back;
    }
    return 0;
}

// The general record ([0x1d3690], 0x130 bytes). Money at +6c, XOR kMoneyKey, at most 99 999 999. The record's hash at
// +18, seeded by +04, runs over bytes +24..+d5 (mod003 3d7a40, checked at 3d7a94):
// h = (byte << 8) + ((h * 0x343fd + 0x269ec3) >> 1).
struct GeneralRecord : View {
    using View::View;
    static constexpr uint32_t kSeed=0x04,kHash=0x18,kHashedFrom=0x24,kHashedTo=0xd6,kMoney=0x6c;
    static constexpr uint32_t kMoneyKey=0x37ce67a3,kMoneyMax=99999999;
    static GeneralRecord of(Runtime *rt){return globalPointer<GeneralRecord>(rt,kBlockTable);}
    uint32_t moneyRaw()const{return word(kMoney);}
    uint32_t money()const{return moneyRaw()^kMoneyKey;}
    uint32_t hash()const{return word(kHash);}
    // The hash the game computes over the record now (0 when the record is not there).
    uint32_t computeHash()const{
        uint32_t h;if(!loadWord(rt,at+kSeed,h))return 0;
        const auto *bytes=vp2s::guestBytes(rt,at+kHashedFrom,kHashedTo-kHashedFrom);if(!bytes)return 0;
        for(unsigned i=0;i<kHashedTo-kHashedFrom;++i)h=(uint32_t(bytes[i])<<8)+((h*0x343fdu+0x269ec3u)>>1);
        return h;}
};

// A party record: the roster's (block 2: 36 records of 0x140; records 0..3 are the battle party, in the order of the
// attack buttons square, cross, triangle, circle) or a battle copy (0x160 apart, a unit's +818). Same layout.
//   +00 id half (id = (lh +0 ^ 0x3f97) ^ ((+1c & 0x7fff) ^ 0x3b9a); 0 for an empty record)
//   +04 EXP ^0x6cdf397e     +08 base max HP ^0x358ff46b   +0c max HP ^0x7db9fc97   +10 HP ^0x1c6f7603
//   +14 flags checksum = +1c ^ (+04 ^ (raw +62 + +30))
//   +18 HP checksum    = +1c ^ ((+10 + 0x1d9) ^ (+08 + +0c))  (raw words: what the game's HP setter writes)
//   +1c salt           +30 (a word in the flags checksum)
//   +5a kind ^0x65 (& 3 == 1: a party member)   +62 flags ^0xa9c3 (0x20 fallen; 0x0002, 0x0800 incapacitated)
//   +12e level ^0xb9
struct PartyRecord : View {
    using View::View;
    static constexpr uint32_t kSize=0x140,kRosterRecords=36,kBattleParty=4;
    static constexpr uint32_t kIdHalf=0x00,kExp=0x04,kBaseMaxHp=0x08,kMaxHp=0x0c,kHp=0x10,kFlagsCheck=0x14,kHpCheck=0x18,
                              kSalt=0x1c,kFlagsExtra=0x30,kKind=0x5a,kFlags=0x62,kLevel=0x12e;
    static constexpr uint16_t kIdKey=0x3f97,kIdSaltKey=0x3b9a,kFlagsKey=0xa9c3;
    static constexpr uint32_t kExpKey=0x6cdf397e,kBaseMaxHpKey=0x358ff46b,kMaxHpKey=0x7db9fc97,kHpKey=0x1c6f7603;
    static constexpr uint8_t kKindKey=0x65,kLevelKey=0xb9;
    static constexpr uint16_t kFallen=0x20,kIncapacitated=0x822;   // 0x822: fallen and the two incapacitating statuses
    // The roster's first record (0 when the roster is not loaded), and record `index` of it.
    static uint32_t rosterBase(Runtime *rt){
        const uint32_t first=blockWithId(rt,kRosterBlock);
        return first<kGameLow || first+kSize*kRosterRecords>kGameHigh?0:first;}
    static PartyRecord roster(Runtime *rt,uint32_t index){const uint32_t b=rosterBase(rt);return PartyRecord(rt,b?b+kSize*index:0);}

    int id()const{uint32_t salt;const auto *p=rt?vp2s::guestBytes(rt,at,2):nullptr;if(!p || !loadWord(rt,at+kSalt,salt))return -1;
        uint16_t raw;std::memcpy(&raw,p,2);return int(uint16_t((raw^kIdKey)^((salt&0x7fff)^kIdSaltKey)));}
    uint32_t salt()const{return word(kSalt);}
    uint32_t exp()const{return word(kExp)^kExpKey;}
    uint32_t hp()const{return word(kHp)^kHpKey;}
    uint32_t maxHp()const{return word(kMaxHp)^kMaxHpKey;}
    uint32_t baseMaxHp()const{return word(kBaseMaxHp)^kBaseMaxHpKey;}
    uint16_t flagsRaw()const{return get<uint16_t>(kFlags);}
    uint16_t flags()const{return uint16_t(flagsRaw()^kFlagsKey);}
    uint8_t kind()const{return uint8_t(get<uint8_t>(kKind)^kKindKey);}
    uint8_t level()const{return uint8_t(get<uint8_t>(kLevel)^kLevelKey);}
    bool partyMember()const{return (kind()&3)==1;}

    // The checksums over raw words, as the game computes them.
    static uint32_t hpChecksum(uint32_t baseRaw,uint32_t maxRaw,uint32_t hpRaw,uint32_t salt){return salt^((hpRaw+0x1d9)^(baseRaw+maxRaw));}
    static uint32_t flagsChecksum(uint32_t expRaw,uint16_t flagsRaw,uint32_t extra,uint32_t salt){return salt^(expRaw^(uint32_t(flagsRaw)+extra));}
    bool hpConsistent()const{return hpChecksum(word(kBaseMaxHp),word(kMaxHp),word(kHp),salt())==word(kHpCheck);}
    bool flagsConsistent()const{return flagsChecksum(word(kExp),flagsRaw(),word(kFlagsExtra),salt())==word(kFlagsCheck);}
};

// The inventory slot of an item id, and the item table's entry.
struct Inventory : View {
    using View::View;
    static Inventory of(Runtime *rt){return globalPointer<Inventory>(rt,kInventoryPointer);}
    uint32_t slot(uint32_t id)const{return word(4*id);}
    void setSlot(uint32_t id,uint32_t v)const{set<uint32_t>(4*id,v);}
    static uint32_t slotFor(uint32_t id,uint32_t count){return count?(1u<<24)|(count<<16)|id:id;}
    // The count held of `id` (0 when the slot is not that item's).
    uint32_t count(uint32_t id)const{const uint32_t s=slot(id);return (s&0xffff)==id?(s>>16)&0xff:0;}
};
struct ItemTable : View {
    using View::View;
    static ItemTable of(Runtime *rt){return globalPointer<ItemTable>(rt,kItemTablePointer);}
    uint8_t stackLimit(uint32_t id)const{return get<uint8_t>(id*kItemSize+kItemStackLimit);}
};

}
