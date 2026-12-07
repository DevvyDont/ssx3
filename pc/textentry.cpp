// pc/textentry.cpp: the PC keyboard types into the game's on-screen keyboard (round K4, notes/port/INPUT.md "Text
// input"). Host build only; never compiled by the PS2 build.
//
// The PS2 game already let a USB keyboard type into its on-screen keyboard (cKeyboardPopup::onInputBegin takes
// cFEInput's typed keys); host/plat/textinput.c is that keyboard (libusbkb). This feature tells it, each logic step,
// whether the on-screen keyboard has the input, and what its box takes: then the PC keyboard types into the box and
// does not play as a pad meanwhile. Setting keyboard_typing (1, the default; classic = 1 gives 0: the keyboard stays a
// pad, as without a USB keyboard on the PS2).
#define HOST 1
#include "pc_hook.h"
#include "textentry.h"

#include "classic.h"
#include "fe/keyboardpopup.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uithing.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"
#include "../host/plat/textinput.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The on-screen keyboard's characters per key (fe/fepopup.cpp): the regular set (digits, capitals) and the
// alternate one (symbols, small letters); '*' marks a blank key, '@' in both a key with no character.
extern signed char cKeyboardPopup_m_KeyValues[];
extern signed char cKeyboardPopup_m_AltValues[];
extern int cFEStateNet_fePath;          // 1: the PS2's online path, where the keyboard's Square opens its help

namespace {

int sOn = -1;                       ///< keyboard_typing (classic: 0), read again when the settings change
unsigned int sGen;

/** 1 when the keyboard types into the on-screen keyboard: keyboard_typing (classic gives 0). */
int On()
{
    if (sOn < 0 || sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        int on = atoi(PcSettingOr("keyboard_typing", "0")) != 0;
        if (on != sOn)
            HostLog("textinput", "the keyboard types into the game's on-screen keyboard: %s (keyboard_typing)",
                    on ? "on" : "off");
        sOn = on;
    }
    return sOn;
}

/** The key cKeyboardPopup::updateToAscii selects for character @p c (its search), or -1. */
int KeyFor(int c)
{
    for (int i = 0; i < eKeyboard_Count; i++) {
        int key = cKeyboardPopup_m_KeyValues[i], alt = cKeyboardPopup_m_AltValues[i];
        if ((key == c || alt == c) && key != '*' && (key != '@' || alt != key))
            return i;
    }
    return -1;
}

/**
 * The characters @p kb's box takes: those whose key is selectable in the key set that holds the character (the
 * regular set for cKeyboardPopup_m_KeyValues, the alternate one for cKeyboardPopup_m_AltValues), so typing gives no
 * character the pad could not. The PS2 checked the set of the on-screen Shift / Caps state instead
 * (cKeyboardPopup::allowSelection), so a USB keyboard could type "!" or "*" where the pad's keys leave them out (the
 * profile name). '`' follows '~' (the game types '~' for it).
 */
void AllowedSet(const cKeyboardPopup* kb, unsigned int allowed[4])
{
    memset(allowed, 0, 4 * sizeof allowed[0]);
    for (int c = 0x20; c < 0x7F; c++) {
        int i = KeyFor(c);
        if (i < 0 || !(cKeyboardPopup_m_KeyValues[i] == c ? kb->mbRegular[i] : kb->mbAlternate[i]))
            continue;
        allowed[c >> 5] |= 1u << (c & 31);
        if (c == '~')
            allowed['`' >> 5] |= 1u << ('`' & 31);
    }
}

/** Round H7: a keyboard's rules beyond its keys (PcTextEntryRules). */
struct Rules {
    const cKeyboardPopup* kb;   ///< 0: none
    int capitals;
    char refused[16];
    char reason[64], title[64];
    int shownFor;               ///< logic steps the reason stays in the title (0: the title is shown)
};
Rules sRules;

/** The rules of @p kb, or 0. */
Rules* RulesOf(const cKeyboardPopup* kb)
{
    return kb && sRules.kb == kb ? &sRules : 0;
}

/** Plays the game's UI sound @p which on @p kb's engine. */
void Sound(cKeyboardPopup* kb, int which)
{
    if (kb->mpEngine && kb->mpEngine->mpSound)
        kb->mpEngine->mpSound->playSound(which);
}

} // namespace

void PcTextEntryRulesEnd(struct cKeyboardPopup* kb)
{
    if (kb && sRules.kb == kb)
        memset(&sRules, 0, sizeof sRules);
}

void PcTextEntryRules(struct cKeyboardPopup* kb, int capitals, const char* refused, const char* title,
                      const char* reason)
{
    memset(&sRules, 0, sizeof sRules);
    sRules.kb = kb;
    sRules.capitals = capitals;
    snprintf(sRules.refused, sizeof sRules.refused, "%s", refused ? refused : "");
    snprintf(sRules.title, sizeof sRules.title, "%s", title ? title : "");
    snprintf(sRules.reason, sizeof sRules.reason, "%s", reason ? reason : "");
}

/**
 * Round UX2: the "L1 Shift" and "R1 Caps" prompts at the foot of the keyboard's screen ("Fullkeyboard") hidden, on a
 * keyboard of capitals only (L1 / R1 are taken there: PcHook_keyboard_input). The widgets by their hash names (their
 * names are not in the executable; found with SSX3_UI_TREE and SSX3_UI_LOG_DRAWS: HUB.md section 28): the L1 and R1
 * pictures and the words Shift and Caps. Every step, so no frame of the screen's own shows them again.
 */
static void HideShiftPrompts(cKeyboardPopup* kb)
{
    static const unsigned int kPrompts[] = {0x06F47762u, 0x07577FF4u, 0x07537762u, 0x0978E014u};
    cUIScreen* screen = kb->mpScreen;
    for (unsigned i = 0; screen && i < sizeof kPrompts / sizeof kPrompts[0]; i++) {
        cUIThing* w = screen->getObjectByHashName((int)kPrompts[i]);
        if (w && w->mAttr.mVisible)
            w->setVisible(0);
    }
}

/**
 * The hook in cKeyboardPopup::onInputBegin (include/pc_hook.h), before the keyboard looks at @p input. Round H7: a
 * pad's Paste on the keyboard's free button (Square: the keyboard uses it only on the PS2's online path, for its help)
 * types the clipboard into the box (plat/textinput); a keyboard of capitals only (PcTextEntryRules) ignores L1 / R1
 * (Shift and Caps would show the small letters it refuses). Off with keyboard_typing (classic), except on a keyboard
 * with rules (the online hub's: round UX2).
 *
 * @return 1 when the input was taken here (the keyboard does not see it)
 */
extern "C" int PcHook_keyboard_input(struct cKeyboardPopup* kb, struct cUIInput* input)
{
    if (!kb || !input || (!On() && !RulesOf(kb)))
        return 0;
    if (input->isOption() && cFEStateNet_fePath != 1) {
        if (PlatTextPaste() <= 0)
            Sound(kb, cUISoundInterface::kMenuError);       // nothing up, or nothing to paste
        return 1;
    }
    const Rules* r = RulesOf(kb);
    return r && r->capitals && (input->isLShift1() || input->isRShift1());
}

/**
 * The hook in cKeyboardPopup::onUpdate (include/pc_hook.h), every logic step the on-screen keyboard updates (it has
 * no popup over it). Reports to plat/textinput whether it has the input (the top state, still updating: an Enter or
 * cancel this step has popped it) and its box: the characters it takes, the cursor, the length and maximum, and
 * clear-on-first. Without a report for a few steps the typing ends (plat/textinput).
 *
 * @param kb  the on-screen keyboard
 */
extern "C" void PcHook_keyboard_update(struct cKeyboardPopup* kb)
{
    if (!On() && !RulesOf(kb))      // round UX2: the hub's keyboards (rules) type whatever keyboard_typing says
        return;
    sPlatTextEntry entry;
    memset(&entry, 0, sizeof entry);
    entry.up = kb->mpEngine && kb->mpEngine->mStateStack.getTopState() == (void*)kb
               && kb->mAttrBits.mMode == cUIState::kUPDATE;
    AllowedSet(kb, entry.allowed);
    entry.cursor = kb->miCursorPos;
    entry.length = (int)strlen(kb->mszEditString);
    entry.maxChars = kb->miMaxCharacters;
    entry.clearOnFirst = kb->mbClearOnFirst != 0;
    PlatTextEntryReport(&entry);
    // round H7: a refused character (typed or pasted) the keyboard's rules name: the game's error sound, and the
    // reason in the keyboard's title for two seconds
    char got[16];
    int n = PlatTextTakeRefused(got, sizeof got);
    Rules* r = RulesOf(kb);
    if (!r)
        return;
    if (r->capitals && (!kb->mbCapsOn || kb->mbShiftOn)) {
        kb->mbCapsOn = 1;           // its first transition follows the PC keyboard's Caps Lock (cUsbKeyboard)
        kb->mbShiftOn = false;
        kb->redrawScreen();
    }
    if (r->capitals)                // round UX2: L1 / R1 do nothing here: their prompts go
        HideShiftPrompts(kb);
    for (int i = 0; i < n; i++)
        if ((r->refused[0] == '*' && !r->refused[1])         // round UX2: "*", any character the box refuses
            || (r->refused[0] && strchr(r->refused, got[i] >= 'a' && got[i] <= 'z' ? got[i] - 32 : got[i]))) {
            Sound(kb, cUISoundInterface::kMenuError);
            kb->setStatic2(r->reason);
            r->shownFor = 120;
            break;
        }
    if (r->shownFor > 0 && --r->shownFor == 0)
        kb->setStatic2(r->title);
}
