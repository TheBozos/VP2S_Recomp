// Languages from the player's other VP2 discs (optional add-ons over the USA game).
//
// The game finds every file through a table of (first sector, sectors) it decrypts into RAM at boot (0x1ca63c, sizes
// at +0x3000). A voice language is a set of whole files from another disc (the Japanese dub: 141 voice banks, lip sync
// inside): they are appended to the disc image after its last sector and their table entries point there. The table is
// in RAM, so save states carry it: the entries are checked and laid again between frames.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct Runtime;
namespace bozo::libs { class DiscImage; }

namespace vp2s {

// The game's file table as an image holds it, decrypted: (first sector, sectors) per file. Empty if unreadable.
std::vector<std::pair<uint32_t,uint32_t>> readDiscFileTable(const std::string &image);

// The voice banks a voice language swaps (file numbers; the Japanese disc differs from every other disc in these).
const std::vector<uint16_t> &voiceBankFiles();

// A VP2 disc of another region, known by its boot file: language code ("fr", "de", "it", "es", "ja") and name.
struct LanguageDisc{std::string path,code,name;};
// The language of an image (by SYSTEM.CNF's boot file), or nullopt-like empty code if it is not another VP2 disc.
LanguageDisc identifyLanguageDisc(const std::filesystem::path &image);
// Looks for the other discs (*.iso) in `folders`; the ones found are kept for the menus.
void findLanguageDiscs(const std::vector<std::filesystem::path> &folders);
const std::vector<LanguageDisc> &languageDiscs();
const LanguageDisc *languageDisc(const std::string &code);

// The disc whose voices play ("" = the USA disc's own). Takes effect between frames.
void setVoiceDisc(const std::string &image);
std::string voiceDisc();
// Voices by language: "en" (the USA disc's) or "ja" (needs the Japanese disc). Saved to the settings file when one is set.
bool japaneseVoicesOffered();
std::string voiceLanguage();
void setVoiceLanguage(const std::string &code);
// The player's language choices (language.ini in the user folder): read and applied, saved on each change after.
void loadLanguageSettings(const std::filesystem::path &file);

// Between frames: appends the chosen disc's voice banks to `disc` (once per disc, after it opened) and points the
// game's table at them, or back at the USA disc's own. Returns false if the chosen disc cannot be used (reported once).
bool applyLanguages(Runtime *rt,bozo::libs::DiscImage &disc,const std::string &usaImage);

}
