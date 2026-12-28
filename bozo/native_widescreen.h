#pragma once
#include "bozo/runtime.h"
#include <cstdint>
#include <filesystem>
#include <optional>
namespace vp2s {
// Widescreen (the Video tab's Widescreen and the game's own boot question "Select screen size", kept in step by the
// window): the main picture is shown kWideFactor wider (the 4:3 frame's 640 game pixels become 853.3, the window
// shows 16:9) with the same vertical view: the cameras keep their 4:3 focal length and the game's frustum is widened
// by the same factor, so the game itself keeps what comes into view at the sides. Off headless (tests, bench).
inline constexpr float kWideFactor=4.f/3.f;
void requestWidescreen(bool on);   // any thread
bool widescreenRequested();
// The world and the picture (online co-op, docs/COOP_DESIGN.md "Presentation"). widescreenRequested() is the world's shape:
// what the game computes with (the frustum it keeps, its zoom, where its markers stop), so it is the same on every
// machine of a session. widescreenShown() is this machine's own picture, which only drawing asks for: a 4:3 player sees the
// middle of the wide world, with the same cameras, and a cutscene whole (it is framed for 16:9). Without a choice
// of its own a machine shows the world as it is.
enum class OwnPicture : uint8_t { World, Standard };
void setOwnPicture(OwnPicture);   // any thread
bool widescreenShown();
// The 16:9 style (issue #12): "full" (the default: the views widened, true proportions, the 4:3 height) or "stretched"
// (as the PS2's own 16:9 answer on a TV or PCSX2: the game's zoom-out, its 4:3 picture stretched to 16:9, everything a
// third wider). Kept in the user folder's display.ini (widescreen_style = full / stretched); VP2S_WIDESCREEN_STYLE
// over it (tests). Any thread.
bool widescreenStretched();
void setWidescreenStretched(bool on);              // saved to the file loadDisplaySettings named
void loadDisplaySettings(const std::filesystem::path &file);   // also the button icons' choice (native_pad_icons.h)
void saveDisplaySettings();
// The game's answer to "Select screen size" (the general record [1d3690] +03, bit 0x10 = 16:9), or nothing before the
// record exists. Its hash (+18) covers +24..+d5 only.
std::optional<bool> gameWidescreenFlag(Runtime *);
void setGameWidescreenFlag(Runtime *,bool);
// Cameras seen drawing into an offscreen target (the event camera's picture): their frustum stays as the game makes it.
void noteOffscreenCamera(uint32_t camera);
bool wideCamera(uint32_t camera);
// The game's own 16:9 answer zooms the field camera out (mod003 379838: +228 = 0.8148 x zoom); with the real
// widescreen the view keeps its 4:3 height instead.
// The cameras' shape (+238, y scale over x scale). The game has two for a frame of w x h: 15/14 * 4/3 * h/w for a 4:3
// screen, and the same with 16/9 for its 16:9 answer: everything 4/3 taller, for a television that stretches the picture
// 4/3 sideways. Widescreen here shows more at the sides instead, so its cameras take the 4:3 shape (issue #25: with the
// other one characters were a third too tall). The game writes the shape when a map or battle starts, so a change of
// screen size in a running game is put right here too. Once a frame, before the game's own update.
void noteShapeCamera(uint32_t camera);
void updateCameraShapes(Runtime *rt,uint64_t frame);
bool nativeWidescreenInstruction(R5900Context *,Runtime *,uint32_t pc);
}
