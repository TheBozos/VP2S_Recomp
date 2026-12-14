#pragma once
#include "native_textures.h"
#include <cstdint>
#include <vector>
namespace vp2s {
// The controller buttons the game's own art shows (report 201377: "Xbox layout icons"): the PlayStation's, as on the
// disc, or an Xbox pad's. The art is four texture pages (tools: the texture dump of the camp menu and a battle, then a
// search of every texture for copies of their icon rows, 2026-12-14): the system page 00494853:41 (the help line's
// buttons, L1 / R1 / L2 / R2, SELECT), the camp menu's party cards 00494853:3e, the battle HUD's party slots
// 6972756b:11c and Soul Crush 6972756b:146. With Xbox icons each picture made from one of them has its PlayStation
// symbols replaced at the pixels: the symbol taken out (each pixel as the same set's other buttons show it there), the
// letter drawn in its place (A / B / X / Y at cross / circle / square / triangle, LB / RB / LT / RT, BACK), in the
// symbol's own colour from that picture's palette part; the Xbox colours where the art colours a button as its own
// PlayStation colour. Pages whose pixels are not the USA disc's (a language disc's own copy) are left alone.
enum class ButtonIcons:uint8_t{PlayStation,Xbox};
// What the pictures show now (any thread). Set by the window from the player's choice and controller, by tests from
// VP2S_BUTTON_ICONS (xbox / playstation).
ButtonIcons buttonIcons();
void setButtonIcons(ButtonIcons);
// The player's choice (the Graphics tab's Button Icons): 0 automatic (the controller player 1 uses: an Xbox pad shows
// Xbox icons, anything else the disc's), 1 PlayStation, 2 Xbox. Kept in display.ini (native_widescreen.h).
int buttonIconsChoice();
void setButtonIconsChoice(int);   // saved
void loadButtonIconsChoice(int);  // read from the file, not saved
// True for the four pages above (any copy of them).
bool hasPadIcons(const TextureKey &);
// Rewrite the icons of `rgba` (a picture of `asset`: its texels with palette part `part`, or a palette of the game's
// for an 8-bit page) for the current style. No change for PlayStation icons or a page that is not the disc's.
void applyPadIcons(const NativeTextureAsset &asset,unsigned part,std::vector<uint32_t> &rgba);
}
