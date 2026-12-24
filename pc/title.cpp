// pc/title.cpp: the title screen on the PC (round T1, docs/port/TEXT.md). Host build only; never compiled by the
// PS2 build.
//
// The PS2's title ("06title", cFEStateTitle) continues on Start or Cross. With the setting title_any_input (1, the
// default; classic = 1 gives 0) any key, gamepad button or left click continues: plat/anyinput notes the press and
// holds Start on that player's pad, so the game's own Start path runs (the menu's sound and animation, then the next
// state). The prompt ("tReal", pc/text.cpp: Press any button / Press any key) follows the device used last: when the
// prompts' family changes, the text is marked uncached, and cUIText::render2D looks it up again before it draws, so
// the new text shows in the same frame, with no blank one.
#define HOST 1
#include "pc_hook.h"

#include "classic.h"
#include "fe/festatetitle.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "../host/gfx/prompts.h"
#include "../host/plat/anyinput.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

#include <stdlib.h>

int GetHashValue32(const char* name) __asm__("GetHashValue32__FPc");
extern int gTitleScreenDelay;       // src/fe/ovstates.cpp: 0 once the title's menu has focus

namespace {

int sOn = -1;                       ///< title_any_input (classic: 0), read again when the settings change
unsigned int sGen;
int sFamily = -1;                   ///< the prompts' family the prompt was last looked up for

/** 1 when any input continues the title: title_any_input (classic gives 0). */
int On()
{
    if (sOn < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        int on = atoi(PcSettingOr("title_any_input", "0")) != 0;
        if (on != sOn)
            HostLog("title", "any key, button or click continues the title: %s (title_any_input)", on ? "on" : "off");
        sOn = on;
    }
    return sOn;
}

/** The title's prompt widget ("tReal"), or 0. */
cUIThing* Prompt(cFEStateTitle* state)
{
    cUIScreen* screen = state->mpScreen;
    return screen ? screen->getObjectByHashName(GetHashValue32("tReal")) : 0;
}

} // namespace

/**
 * The hook in cFEStateTitle::onUpdate (include/pc_hook.h), every frame the title updates.
 *
 * Marks the prompt uncached when the prompts' family changes (its text follows the device: pc/text.cpp). Once the
 * title's menu has focus and the title is the top state, a fresh press other than Start or Cross (those the game
 * takes itself) holds Start on the pressing player's pad.
 *
 * @param state  the title state
 */
extern "C" void PcHook_title_update(struct cFEStateTitle* state)
{
    if (!On()) {
        sFamily = -1;
        return;
    }
    int device;
    int family = PcPromptFamily(-1, &device);
    if (family != sFamily) {
        cUIThing* prompt = Prompt(state);
        if (prompt) {
            prompt->setCached(false);   // render2D looks the text up again (cUIText::updateLocale) before drawing
            sFamily = family;
        }
    }
    int player = PlatAnyInputTake();
    if (player < 0 || gTitleScreenDelay != 0 || !state->mpEngine
        || state->mpEngine->mStateStack.getTopState() != (void*)state)
        return;
    HostLog("title", "player %d pressed: continuing (Start)", player + 1);
    PlatAnyInputPressStart(player);
}
