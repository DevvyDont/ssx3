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

#include "classic.h"
#include "fe/keyboardpopup.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"
#include "../host/plat/textinput.h"

#include <stdlib.h>
#include <string.h>

// The on-screen keyboard's characters per key (fe/fepopup.cpp): the regular set (digits, capitals) and the
// alternate one (symbols, small letters); '*' marks a blank key, '@' in both a key with no character.
extern signed char cKeyboardPopup_m_KeyValues[];
extern signed char cKeyboardPopup_m_AltValues[];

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

} // namespace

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
    if (!On())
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
}
