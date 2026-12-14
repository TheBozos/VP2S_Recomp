#pragma once
#include "bozo/runtime.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
#include <vector>
// The Settings page's Video and Quit tabs (user 2026-12-03: "Have the video / quit options available from the main menu
// too", "In the settings"). The page (overlay mod017, the title's SETTINGS and the camp's Settings) lists three tabs,
// Game / Environment / Controls, in the camp menu's list widget (layout variant 6); a tab's rows are drawn by its panel
// (class 16af60's +18, built by 4995b0) from a row table (497670: Game). With the switch on the list has six: Video and
// Graphics show the window's settings in the Game page's own look (the panel builds them as the Game page, from the
// port's tables; user 2026-12-03: "allow borderless and multiple resolutions too": the panel holds 13 choices, so they
// take two pages) and edit them through Change / Undo / Default as the game's tabs do; Quit asks the game's own Yes / No
// question and ends the game on Yes.
namespace vp2s {
// The window's settings the Video and Graphics tabs show (bozo::app::video::Settings, reduced to the tabs' choices).
struct SettingsVideo {
    enum class Display{Window,Borderless,FullScreen};
    bool widescreen=false;Display display=Display::Window;int width=1280,height=960;
    bool stretched=false;   // with widescreen: the PS2's own 16:9, stretched (native_widescreen.h)
    // The frame rate as the window takes it (bozo::app::video::Settings::frameRate): 0 the game's 60, -1 the monitor's, n a
    // second (no vsync), Renderer::kFrameRateUnlimited as fast as the PC draws. Above 60 the pictures between the game's
    // own are drawn between them (each model between its two frames' matrices).
    int frameRate=0;
    bool antiAliasing=false,textureFilter=false,pauseInBackground=false;
    // The Japanese dub from the player's Japanese disc (native_language.h); the Graphics tab offers it when that disc is found.
    bool japaneseVoices=false;
    // The text language (native_language.h: "en" or a European disc's code), from the next start.
    std::string text="en";
    // The button icons (native_pad_icons.h): 0 auto, 1 PlayStation, 2 Xbox.
    int buttonIcons=0;
    // The game's own updates a second (native_frame.h): 60 or 120.
    int gameRate=60;
    // What the window offers (read only, not compared): window / full-screen sizes that fit the monitor.
    std::vector<std::pair<int,int>> sizes;
    bool operator==(const SettingsVideo &o)const{
        return widescreen==o.widescreen && stretched==o.stretched && display==o.display && width==o.width && height==o.height && frameRate==o.frameRate &&
               antiAliasing==o.antiAliasing && textureFilter==o.textureFilter && pauseInBackground==o.pauseInBackground &&
               japaneseVoices==o.japaneseVoices && text==o.text && buttonIcons==o.buttonIcons && gameRate==o.gameRate;}
};
// The window (bozo/main.cpp) connects the tab to its settings: read (nullopt: no window, the tab shows the defaults and
// changes nothing), write (applied and saved to video.ini) and quit (asks the game to end).
void setSettingsVideoBridge(std::function<std::optional<SettingsVideo>()> read,std::function<void(const SettingsVideo &)> write);
void setSettingsQuit(std::function<void()> quit);
// On by default; VP2S_SETTINGS_TABS=0 keeps the game's three tabs.
bool settingsTabsOn();
// The mod017 sites (tools/vp2_bozo_kernel.py) and their handler.
bool settingsTabsSite(uint32_t pc);
std::optional<bool> nativeSettingsTabsInstruction(R5900Context *,Runtime *,uint32_t pc);
// The camp menu's layout row site (463ba0 / 463f44) for `menu` showing variant 6: the five-tab row's address.
std::optional<uint32_t> settingsTabsRow(Runtime *,uint32_t menu);
// The text store 2f07dc (element s2, bank s3, id s1): the tabs' labels, help lines, the question and the panel's rows.
bool settingsTabsText(R5900Context *,Runtime *);
}
