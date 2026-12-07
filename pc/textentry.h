// pc/textentry.h: the PC keyboard types into the game's on-screen keyboard (round K4; pc/textentry.cpp) and, round
// H7, a keyboard's rules for a box such as the online hub's lobby code (round UX2: its rider name). Host build only.
#ifndef PC_TEXTENTRY_H
#define PC_TEXTENTRY_H
struct cKeyboardPopup;
/**
 * Round H7: rules for on-screen keyboard @p kb beyond the keys it offers (cKeyboardPopup::setIncludeKey), until
 * another keyboard takes them. @p capitals: L1 / R1 (Shift, Caps) do nothing, so the small letters never show, and the
 * PC keyboard's small letters type capitals (plat/textinput). A character of @p refused typed or pasted plays the
 * game's error sound and shows @p reason in the keyboard's title for two seconds, then @p title again.
 */
void PcTextEntryRules(struct cKeyboardPopup* kb, int capitals, const char* refused, const char* title,
                      const char* reason);
/**
 * Round UX2: keyboard @p kb closed: its rules end (a later keyboard at the same address does not inherit them). A
 * keyboard with rules is the online hub's: it takes the PC keyboard's typing whatever keyboard_typing says (classic
 * aside: no USB keyboard), and @p refused "*" names every character its box refuses.
 */
void PcTextEntryRulesEnd(struct cKeyboardPopup* kb);
#endif /* PC_TEXTENTRY_H */
