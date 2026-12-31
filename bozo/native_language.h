// Languages from the player's other VP2 discs (optional add-ons over the USA game).
//
// The game finds every file through a table of (first sector, sectors) it decrypts into RAM at boot (0x1ca63c, sizes
// at +0x3000). A voice language is a set of whole files from another disc (the Japanese dub: 141 voice banks, lip sync
// inside): they are appended to the disc image after its last sector and their table entries point there. The table is
// in RAM, so save states carry it: the entries are checked and laid again between frames.
#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct Runtime;
struct R5900Context;
namespace bozo::libs { class DiscImage; }

namespace vp2s {

// The game's file table as an image holds it, decrypted: (first sector, sectors) per file. Empty if unreadable.
std::vector<std::pair<uint32_t,uint32_t>> readDiscFileTable(const std::string &image);

// The voice banks a voice language swaps (file numbers; the Japanese disc differs from every other disc in these).
const std::vector<uint16_t> &voiceBankFiles();

// A VP2 disc of another region, known by its boot file: language code ("fr", "de", "it", "es", "ja") and name.
struct LanguageDisc{std::string path,code,name,executable;};
// The language of an image (by SYSTEM.CNF's boot file), or nullopt-like empty code if it is not another VP2 disc.
LanguageDisc identifyLanguageDisc(const std::filesystem::path &image);
// Fan translations built over the USA disc (tools/language_text_files.py --list files in `folder`, the launcher's): their
// images then count as text discs of their own code. Call before findLanguageDiscs.
void loadFanTranslations(const std::filesystem::path &folder);
// Looks for the other discs (*.iso) in `folders`, and takes `files` (images named one by one: language.ini's disc=
// lines, which the launcher writes); the ones found are kept for the menus.
void findLanguageDiscs(const std::vector<std::filesystem::path> &folders,const std::vector<std::filesystem::path> &files={});
// language.ini's disc= lines (the images the player chose, anywhere): kept when the file is written again.
std::vector<std::filesystem::path> languageDiscFiles(const std::filesystem::path &settings);
const std::vector<LanguageDisc> &languageDiscs();
const LanguageDisc *languageDisc(const std::string &code);

// The disc whose voices play ("" = the USA disc's own). Takes effect between frames.
void setVoiceDisc(const std::string &image);
std::string voiceDisc();
// Voices by language: "en" (the USA disc's) or "ja" (needs the Japanese disc). Saved to the settings file when one is set.
bool japaneseVoicesOffered();
std::string voiceLanguage();
void setVoiceLanguage(const std::string &code);
// Text by language: "en" (the USA disc's) or a European disc's code ("fr", "de", "it", "es": a disc found whose text
// files are known). Saved when set; shown from the next start (the game reads its system font at boot).
std::vector<const LanguageDisc *> textLanguagesOffered();
std::string textLanguage();
// Whether a decoded part's chain is the language disc's own bytes (not one relabelled or rebuilt to a USA chain).
bool languageOwnChain(uint64_t chain);
// True for a USA chain whose bytes a language disc lays in a mixed pack (its pictures are the other disc's).
bool languageMixedChain(uint64_t chain);
// True for a picture (FIS tag, index) a mixed pack takes from the other disc: the only ones converted from its chain
// (the battle's target marker came out garbled when every picture in the chain was).
bool languageMixedPicture(uint32_t tag,uint32_t index);
// The text disc's picture for a USA key whose chain a mixed pack keeps from the USA disc (the battle interface's
// labels page), in the offline conversion's form (nullptr if none).
const std::vector<uint8_t> *languageOwnPicture(uint32_t tag,uint32_t index);
// A chain laid short because its text did not fit its place in the file (packInto: German files 24 and 25, the Japanese
// battle names) gets its whole part as soon as the game has decoded it, before anything reads it.
void layLanguageText(uint64_t chain,uint32_t part,uint8_t *bytes,size_t size);
// A decoded text block (mcps2lib) of a served chain whose disc adds strings the USA one lacks (French file 652, the
// save screen: 5 memory card messages after id 21): its id table is reordered in place so every USA id names the
// string it names on the USA disc, the added ones after them (the game's modules are the USA ones and ask by id).
void renumberLanguageText(uint64_t chain,uint32_t part,uint8_t *bytes,size_t size);
// A European text block laid while the USA system font is in RAM (a save state made in English): its accented
// letters, which that font lacks (they drew with no width: "Donnes", "quipement"), become the plain ones.
void fitTextToSystemFont(Runtime *rt,uint8_t *bytes,size_t size);
// The text language this run shows (the disc laid at its start: "en" without one); textLanguage() is the next start's.
std::string runningTextLanguage();
void setTextLanguage(const std::string &code);
// The player's language choices (language.ini in the user folder): read and applied, saved on each change after.
void loadLanguageSettings(const std::filesystem::path &file);

// The disc whose text shows ("" = the USA disc's own): its files that differ, served from sectors past the USA image
// (languageRead); each chain identical on the USA disc keeps its USA identity, so models and pictures stay native.
void setTextDisc(const std::string &image);
std::string textDisc();
// The files `image` (a language disc) changes by its text alone (tools/language_text_files.py, bozo/native_language_files.h).
std::vector<uint16_t> textFiles(const std::string &image);
// A byte of a served file (sectors past the USA image): the same byte of the USA file it stands in for (the title screen's
// pack, whose logo and copyright differ, keeps the USA one's layout). nullopt for any other byte.
std::optional<uint64_t> languageUsaFileByte(uint64_t byte);
// A part of a served chain rebuilt from both discs that is the USA chain's: that chain's byte (its USA identity).
std::optional<uint64_t> languagePartChain(uint64_t chainByte,uint32_t part);
// A read the game asked of those sectors: the bytes, and the identical chains in it (offset in the read, length, USA
// disc byte). nullopt for any other sector.
struct LanguageRead{std::vector<uint8_t> bytes;struct Piece{uint32_t at,length;uint64_t usaByte;};std::vector<Piece> pieces;};
std::optional<LanguageRead> languageRead(uint32_t lbn,uint32_t sectors);

// Between frames: lays the chosen voice disc after `disc` (once per disc, after it opened) and points the
// game's table at them, or back at the USA disc's own. Returns false if the chosen disc cannot be used (reported once).
bool applyLanguages(Runtime *rt,bozo::libs::DiscImage &disc,const std::string &usaImage);
// At start, once language.ini is read: the chosen discs' slow part of the first applyLanguages (the voice tables,
// the text layer) made on a thread of its own; applyLanguages takes it (waiting for it if it is not done).
void prepareLanguages(const std::string &usaImage);
// True once a text language is chosen and the game's table does not hold its files yet (laid at the next library call:
// the system font, file 8, is read at boot right after the table is decrypted).
bool textTablePending();
// The field overlay's file list byte counts for the served files (no-op without a text language).
void patchTextSizes(Runtime *rt);

// The event text's glyph split (mod001 2e90c0 / 2e90d8) read from the event font's own header (mcps 2.01: 0x12d).
std::optional<bool> nativeLanguageInstruction(R5900Context *,Runtime *,uint32_t pc);

}
