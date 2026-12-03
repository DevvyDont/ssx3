#include "common.h"
#include "vtable.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "fe/screenkeyboard.h"
#include "ui/uiscreen.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festatecharselect.h"

//100%
INCLUDE_ASM("fe/festatedebug", cScreenKeyboard_initScreenKeyboard);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* s) __asm__("cUIText_setAsciiString__FP7cUITextPCc");
extern "C" void cScreenKeyboard_setInputText(void* self, char* s);
extern "C" void cScreenKeyboard_getKeyObjName(void* self, int id, char* buf);
extern "C" void cScreenKeyboard_getCursorObjName(void* self, int id, char* buf);
extern char str_keyboard_arrLeft[];
extern char str_keyboard_arrRight[];
extern char str_keyboard_end[];
extern char str_cursor_arrLeft[];
extern char str_cursor_arrRight[];
extern char str_cursor_end[];
extern char str_cursor_A[];
extern char str_profilename[];
extern char str_lt_dash[];
extern char str_dash_gt[];
extern char str_END[];
extern char str_mypro1[];

/**
 * Sets up an on-screen keyboard on a screen: key labels, hidden cursors and the starting text "mypro1".
 *
 * "keyboard_arrLeft", "keyboard_arrRight" and "keyboard_end" are shown as "<-", "->" and "END"; each
 * "keyboard_A" to "keyboard_Z" and "keyboard_0" to "keyboard_9" gets its character, and every "cursor_"
 * object but "cursor_A" is hidden. The input text (+0xEC) becomes "mypro1" and is shown in "profilename".
 *
 * @param screen  the screen holding the keyboard (On Tour mpScreen)
 */
void cScreenKeyboard::initScreenKeyboard(cUIScreen* screen)
{
    cUIThing* textObj;
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_keyboard_arrLeft));
    if (textObj != 0)
    {
        textObj->setVisible(1);
        cUIText_setAsciiString((cUIText*)textObj, str_lt_dash);
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_keyboard_arrRight));
    if (textObj != 0)
    {
        textObj->setVisible(1);
        cUIText_setAsciiString((cUIText*)textObj, str_dash_gt);
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_keyboard_end));
    if (textObj != 0)
    {
        textObj->setVisible(1);
        cUIText_setAsciiString((cUIText*)textObj, str_END);
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_cursor_arrLeft));
    if (textObj != 0)
        textObj->setVisible(0);
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_cursor_arrRight));
    if (textObj != 0)
        textObj->setVisible(0);
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_cursor_end));
    if (textObj != 0)
        textObj->setVisible(0);
    char name[0x20];
    char ch[2];
    ch[1] = 0;
    ch[0] = 'A';
    for (int i = 0; i < 26; i++)
    {
        cScreenKeyboard_getKeyObjName(((char*)this), i + 10, name);
        textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        if (textObj != 0)
            cUIText_setAsciiString((cUIText*)textObj, ch);
        cScreenKeyboard_getCursorObjName(((char*)this), i + 10, name);
        textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        if (textObj != 0)
            textObj->setVisible(0);
        ch[0]++;
    }
    ch[0] = '0';
    for (int j = 0; j < 10; j++)
    {
        cScreenKeyboard_getKeyObjName(((char*)this), j, name);
        textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        if (textObj != 0)
            cUIText_setAsciiString((cUIText*)textObj, ch);
        cScreenKeyboard_getCursorObjName(((char*)this), j, name);
        textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        if (textObj != 0)
            textObj->setVisible(0);
        ch[0]++;
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_cursor_A));
    if (textObj != 0)
        textObj->setVisible(1);
    cScreenKeyboard_setInputText(((char*)this), str_mypro1);
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(screen, GetHashValue32(str_profilename));
    if (textObj != 0)
        cUIText_setAsciiString((cUIText*)textObj, mHiScoreName);
}
#endif

//100%
INCLUDE_ASM("fe/festatedebug", cScreenKeyboard_onInput);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);

/**
 * Handles one input event on the on-screen debug keyboard: moves the key cursor or presses the highlighted key, and
 * moves the highlight to match.
 *
 * Before acting, it builds the highlighted key's object name for the current key index (mCurrentKey) with
 * getCursorObjName() and hides that screen object (found with cUIScreen_getObjectByHashName()); after acting it does
 * the same for the new index and shows it. Only the first matching input is handled, in this order: isLeft
 * kbMoveLeft(), isRight kbMoveRight(), isUp kbMoveUp(), isDown kbMoveDown() (cursor moves), isNext
 * pressKey() (types the key), isRShift2 toggleShift() (toggles mShiftOn).
 *
 * @param pInput  the UI input to read
 * @return always true (input consumed)
 */
bool cScreenKeyboard::onInput(const cUIInput* pInput)
{
    char buf[0x20];
    getCursorObjName(mCurrentKey, buf);
    cUIThing* keyObject = (cUIThing*)cUIScreen_getObjectByHashName(this, GetHashValue32(buf));
    if (keyObject) {
        keyObject->setVisible(0);
    }
    if (pInput->isLeft()) {
        kbMoveLeft();
    } else if (pInput->isRight()) {
        kbMoveRight();
    } else if (pInput->isUp()) {
        kbMoveUp();
    } else if (pInput->isDown()) {
        kbMoveDown();
    } else if (pInput->isNext()) {
        pressKey();
    } else if (pInput->isRShift2()) {
        toggleShift();
    }
    getCursorObjName(mCurrentKey, buf);
    keyObject = (cUIThing*)cUIScreen_getObjectByHashName(this, GetHashValue32(buf));
    if (keyObject) {
        keyObject->setVisible(1);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatedebug", cFEStateCharSelect_cFEStateCharSelect);
#ifdef SKIP_ASM
extern "C" unsigned char cFECustom_getPlayerCtrlMask(void* self, signed char a1);

/**
 * Constructs the character-select state for one rider slot: base cUIState, cFEStateCharSelect_vtbl, state id 9.
 *
 * Runs the cUIState constructor cUIState_cUIState(), stores cFEStateCharSelect_vtbl and mHashName 9, sets +0x54 to 1,
 * mUserNum (+0x44) to @p count and clears +0x48 and +0x4C. mCtrlBits (+0x15) starts at 0xFF with the controller mask of
 * every earlier rider slot (0 .. @p count - 1, cFECustom_getPlayerCtrlMask() on the engine's FE custom object) removed, so a
 * controller that already picked a character cannot drive this one. cFECustom_getNextState() and cFECustom_getPrevState()
 * allocate it (144 bytes, "cFEStateCharSelect").
 *
 * @param owner  the UI engine (mpEngine)
 * @param count  the rider slot choosing now (0 = first player); stored as mUserNum
 */
cFEStateCharSelect::cFEStateCharSelect(cUIEngine* owner, signed char count) : cFEState(owner)
{
    signed char n = count;
    int i = 0;
    unsigned char mask = 0xFF;
    mHashName = 9;
    mbIsFirst = 1;
    mUserNum = n;
    mpSelectedCharWidget = 0;
    mCheatCharID = 0;
    void* mgr = (void*)mpEngine->mpCustom;
    for (; i < n; i++) {
        mask &= ~cFECustom_getPlayerCtrlMask(mgr, i);
    }
    mCtrlBits = mask;
}
#endif

