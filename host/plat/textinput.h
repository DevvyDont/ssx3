/**
 * @file textinput.h
 * @brief Host platform layer: the USB keyboard (Sony's libusbkb) and typing into the game's on-screen keyboard (round
 * K4, docs/port/INPUT.md "Text input"). Never compiled by the PS2 build.
 *
 * The PS2 game reads a USB keyboard through libusbkb: kbReader_* (dirtysock/kbreader) polls it once per logic step
 * (cSSXApp::preUpdate -> cUsbKeyboard::update), translates each new key code (its own US key-map, the virtual key,
 * and sceUsbKbCnvRawCode for the character) into cUsbKeyboard's ring, and cFEInput hands one key per step to the
 * top UI state. The on-screen keyboard (cKeyboardPopup::onInputBegin) types a key's character into its box, and turns
 * Backspace, Enter and the arrows into its own keys. This module is libusbkb: one keyboard, plugged in unless
 * `classic` = 1 (the PS2 without a USB keyboard, as the host was before this round).
 *
 * The keys it reports come from the PC keyboard, and only while the game's on-screen keyboard has the input
 * (PlatTextEntryReport, from pc/textentry.cpp): each character the user's layout types (SDL_EVENT_TEXT_INPUT) becomes
 * the US key code and Shift state whose character it is, so the game's own translation gives it back; Backspace,
 * Enter and Left / Right are those keys; Home / End / Delete are the arrows and Backspace they stand for. Esc holds
 * Triangle (the menus' Previous) on the keyboard's pad. Meanwhile the keyboard's pad bindings give nothing
 * (plat/input: PlatTextEntryActive), and SDL's text input is on.
 *
 * Threads: everything runs on the EE main thread (the window's pump, the game's logic step, the pc/ hook), except
 * PlatTextPadSample (the thread that delivers the vblank, plat/input's PlatInputSample).
 *
 * Test hook: SSX3_TEXT_SCRIPT="FRAME:TOKEN,TOKEN..;FRAME:.." (Windows) pushes SDL events at pad frame FRAME: t=TEXT
 * a text-input event, down=KEY / up=KEY a key press or release (SDL scancode names; grave: the console's key), KEY
 * both; round H7: ctrl+KEY / shift+KEY hold that modifier with it (ctrl+V pastes). SSX3_CLIPBOARD=TEXT: the clipboard.
 */
#ifndef HOST_PLAT_TEXTINPUT_H
#define HOST_PLAT_TEXTINPUT_H
#ifdef __cplusplus
extern "C" {
#endif

/** The on-screen keyboard's state, as pc/textentry.cpp reports it each logic step while the keyboard updates. */
typedef struct sPlatTextEntry {
    int up;                         ///< the keyboard is the top state and takes the input
    unsigned int allowed[4];        ///< the ASCII characters its box takes: bit (c & 31) of allowed[c >> 5]
    int cursor;                     ///< the cursor (cKeyboardPopup::miCursorPos)
    int length;                     ///< the text's length
    int maxChars;                   ///< its maximum (cKeyboardPopup::miMaxCharacters)
    int clearOnFirst;               ///< the first key clears the text (cKeyboardPopup::mbClearOnFirst)
} sPlatTextEntry;

/** The on-screen keyboard's report for this logic step (EE main thread). Not calling it for 3 steps ends the entry. */
void PlatTextEntryReport(const sPlatTextEntry* entry);

/** 1 while the on-screen keyboard has the input and the PC keyboard types into it. */
int PlatTextEntryActive(void);
/**
 * Round H7: types the clipboard's first line into the on-screen keyboard (Ctrl+V and Shift+Insert do it; pc/textentry's
 * pad Paste too): each character the box takes, as if typed (a small letter as its capital in a box of capitals); the
 * rest are refused (PlatTextTakeRefused). @return the characters offered (0: no entry up, or an empty clipboard)
 */
int PlatTextPaste(void);
/** Round H7: the characters the box refused (typed or pasted) since the last call, at most @p max. @return how many */
int PlatTextTakeRefused(char* out, int max);
/**
 * Round H7: the system clipboard's text (SDL3; the Linux host has none). The test hook SSX3_CLIPBOARD=TEXT stands in
 * for it (set and get work on that copy, so a test never touches the player's clipboard). @return 1 when set
 */
int PlatClipboardSet(const char* text);
/** Round H7: the clipboard's text into @p out (@p size bytes, cut). @return its length (0: none) */
int PlatClipboardGet(char* out, int size);

/**
 * Every SDL event, before plat/console's (plat/window). Keys are only looked at (plat/input still tracks them); a
 * text-input event while the entry is active is taken. @return 1 when the event was taken
 */
int PlatTextSdlEvent(const void* sdlEvent);

/** Once per window pump, before its events (plat/window): the script's events, SDL's text input on / off. */
void PlatTextPump(void* sdlWindow);

/** Called with each pad sample of the keyboard's player (plat/input): holds Triangle while Esc's Previous lasts. */
void PlatTextPadSample(float* values, int count);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_TEXTINPUT_H */
