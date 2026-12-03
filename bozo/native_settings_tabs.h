#pragma once
#include "bozo/runtime.h"
#include <cstdint>
#include <functional>
#include <optional>
// The Settings page's Video and Quit tabs (user 2026-12-03: "Have the video / quit options available from the main menu
// too", "In the settings"). The page (overlay mod017, the title's SETTINGS and the camp's Settings) lists three tabs,
// Game / Environment / Controls, in the camp menu's list widget (layout variant 6); a tab's rows are drawn by its panel
// (class 16af60's +18, built by 4995b0) from a row table (497670: Game). With the switch on the list has five: Video
// shows the window's settings in the Game page's own look (the panel builds it as the Game page, from the port's table)
// and edits them through Change / Undo / Default as the game's tabs do; Quit asks the game's own Yes / No question and
// ends the game on Yes.
namespace vp2s {
// The window's settings the Video tab shows (bozo::app::video::Settings, reduced to the tab's two-way choices).
struct SettingsVideo {
    bool widescreen=false,fullscreen=false,smooth=false,antiAliasing=false,textureFilter=false,pauseInBackground=false;
    bool operator==(const SettingsVideo &)const=default;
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
