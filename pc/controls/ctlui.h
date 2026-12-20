// pc/controls/ctlui.h: round C6, the Controls page's drawing shared by its Controllers tab (pc/controls.cpp) and the
// controller page (pc/controls/devicepage.cpp): docs/port/CONTROLS.md 6.6. Host build only.
//
// Both pages are tabbed menus on the game's "11my_rules" screen (pc/optionsmenu.h); what the game's widgets cannot
// show (a controller's badge and status, the live views) is drawn with pc/ui over them, at the place of the screen's
// objects: the front end's 640 x 480 layout is centred on pc/ui's canvas (1080 high) at any aspect, so a layout x is
// canvas (width - 1440) / 2 + x * 2.25 and a layout y is y * 2.25.
#ifndef PC_CONTROLS_CTLUI_H
#define PC_CONTROLS_CTLUI_H

struct cUIEngine;
struct cUIState;
struct tARGB;

/** A layout x / y (the front end's 640 x 480 units) on pc/ui's canvas. */
float PcCtlX(float x);
float PcCtlY(float y);
/** A layout length on the canvas. */
inline float PcCtlLen(float n) { return n * 2.25f; }
/** A front-end colour (A R G B, 0..1) as pc/ui's (0xAABBGGRR), its alpha times @p alpha. */
unsigned int PcCtlColour(const tARGB& c, float alpha);
/** The live views' dark panel, and the help bar's text colour (pc/ui's 0xAABBGGRR). */
const unsigned int kPcCtlPanel = 0xC0302010u, kPcCtlHelpInk = 0xFF1A1A1Au;

/** A controller badge's kind (drawn shapes and letters, no logos). */
enum ePcCtlBadge { kPcCtlBadgeXbox, kPcCtlBadgePS, kPcCtlBadgeSwitch, kPcCtlBadgeKeyboard, kPcCtlBadgeOther };
/** The badge of an ePlatDevice. */
int PcCtlBadgeOf(int device);
/** Draws badge @p kind @p h high, its left edge at @p x and its middle at @p cy. @return its width */
float PcCtlBadge(float x, float cy, float h, int kind, float alpha);

/** A status chip's look. */
enum ePcCtlChip {
    kPcCtlChipActive,               ///< drives a player (lime)
    kPcCtlChipDuplicate,            ///< the same controller as another (amber)
    kPcCtlChipWaiting,              ///< connected, drives no one yet (grey)
    kPcCtlChipOff                   ///< not used, ignored, not connected (dark)
};
/** Draws a chip with @p text, @p h high, its right edge at @p right and its middle at @p cy. @return its width */
float PcCtlChip(float right, float cy, float h, const char* text, int look, float alpha);

/** A controller drawn whole (the controller page): its outline in the box @p x, @p y, @p w (its height 0.6 w). */
void PcCtlOutline(float x, float y, float w, unsigned int fill, unsigned int line, float alpha);

/**
 * A new Controls page on tab @p tab (0 Controllers, 1 Gamepad, 2 Keyboard, 3 General), its Controllers tab focused on
 * controller @p id (0: the first line; "keyboard": the keyboard's). pc/controls.cpp.
 */
cUIState* PcNewControlsAt(cUIEngine* engine, int tab, const char* id);
/** A new controller page for controller @p id. pc/controls/devicepage.cpp. */
cUIState* PcNewDevicePage(cUIEngine* engine, const char* id);
/** A new keyboard's page (round C6: its player and layout). pc/controls/devicepage.cpp. */
cUIState* PcNewKeyboardPage(cUIEngine* engine);

#endif /* PC_CONTROLS_CTLUI_H */
