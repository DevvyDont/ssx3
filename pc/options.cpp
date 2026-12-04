// pc/options.cpp: PC entries in the game's Options screens (round P1; notes/port/TELEMETRY.md). Host build only.
//
// Game Options (cFEStateOptionsGame, the screen "19game_opt") has two entries that open PS2-only popups: "6" Screen
// Position (the TV's overscan offsets) and "7" Video Calibration. On the PC, entry "7" is the performance overlay's
// toggle (host/plat/perf, settings perf_overlay): its label shows the state, and selecting it switches the overlay at
// once and writes perf_overlay to settings.ini, instead of opening the calibration popup. The screen data (from the
// disc) is unchanged. Hooks: options_game_screen (onCreateScreen's end) and options_game_select (onWidgetEvent's
// kONNEXT; it returns 1 for entry "7", so the PS2 code is skipped).
#define HOST 1
#include "pc_hook.h"

#include "fe/festateoptionsgame.h"
#include "ui/uigroup.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/perf.h"
#include "../host/plat/settings.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

namespace {

/** cUIThing::getType's values (src/ui/uivector.cpp: cUIGroup_getType, cUIMenu_getType, cUIText_getType). */
enum { kUIGroup = 0x10, kUIMenu = 0x13, kUIText = 0x17 };

/** The first text object at or under @p thing (depth-first through groups and menus), or 0. */
cUIText* FindText(cUIThing* thing, int depth)
{
    if (!thing || depth > 4)
        return 0;
    char type = thing->getType();
    if (type == kUIText)
        return (cUIText*)thing;
    if (type != kUIGroup && type != kUIMenu)
        return 0;
    cList& children = ((cUIGroup*)thing)->mList;
    for (cListNode* n = children.first(); n && n != &children.mEnd; n = n->next()) {
        cUIText* text = FindText((cUIThing*)n, depth + 1);
        if (text)
            return text;
    }
    return 0;
}

/** Entry "7" of @p state's screen, or 0. */
cUIThing* Entry7(cFEStateOptionsGame* state)
{
    return state && state->mpScreen ? state->mpScreen->getObjectByHashName(GetHashValue32("7")) : 0;
}

/** Entry "7"'s label: the overlay's state, in the menu's sentence case ("Screen position"). */
void Label(cFEStateOptionsGame* state)
{
    cUIThing* entry = Entry7(state);
    cUIText* text = FindText(entry, 0);
    static int sLogged;
    if (!sLogged++)
        HostLog("pc", "options: Game Options entry 7 (type 0x%x): %s", entry ? (unsigned char)entry->getType() : 0,
                text ? "the performance overlay's toggle" : "no text found: left as it is");
    if (text)
        text->setAsciiString(PlatPerfOverlayOn() ? "Performance overlay: On" : "Performance overlay: Off");
}

} // namespace

/** Game Options was built (onCreateScreen): entry "7" becomes the performance overlay's toggle. */
extern "C" void PcHook_options_game_screen(struct cFEStateOptionsGame* state)
{
    Label(state);
}

/** Game Options' select (kONNEXT) on @p widget: entry "7" switches the overlay and saves it. @return 1 for "7" */
extern "C" int PcHook_options_game_select(struct cFEStateOptionsGame* state, struct cUIThing* widget)
{
    if (!widget || widget->mHashName != GetHashValue32("7"))
        return 0;
    int on = !PlatPerfOverlayOn();
    PlatPerfSetOverlay(on);
    PlatSettingSet("perf_overlay", on ? "1" : "0");
    Label(state);
    return 1;
}
