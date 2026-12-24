#include "common.h"
#include "vtable.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "fe/screenkeyboard.h"
#include "ui/uiscreen.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festatecharselect.h"
#include "fe/fecustom.h"

//100%
INCLUDE_ASM("fe/festatedebug", cScreenKeyboard_initScreenKeyboard);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
struct cUIText;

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
    cUIText* textObj;
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("keyboard_arrLeft"));
    if (textObj != 0)
    {
        textObj->setVisible(1);
        textObj->setAsciiString("<-");
    }
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("keyboard_arrRight"));
    if (textObj != 0)
    {
        textObj->setVisible(1);
        textObj->setAsciiString("->");
    }
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("keyboard_end"));
    if (textObj != 0)
    {
        textObj->setVisible(1);
        textObj->setAsciiString("END");
    }
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("cursor_arrLeft"));
    if (textObj != 0)
        textObj->setVisible(0);
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("cursor_arrRight"));
    if (textObj != 0)
        textObj->setVisible(0);
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("cursor_end"));
    if (textObj != 0)
        textObj->setVisible(0);
    char name[0x20];
    char ch[2];
    ch[1] = 0;
    ch[0] = 'A';
    for (int i = 0; i < 26; i++)
    {
        getKeyObjName(i + 10, name);
        textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0)
            textObj->setAsciiString(ch);
        getCursorObjName(i + 10, name);
        textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0)
            textObj->setVisible(0);
        ch[0]++;
    }
    ch[0] = '0';
    for (int j = 0; j < 10; j++)
    {
        getKeyObjName(j, name);
        textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0)
            textObj->setAsciiString(ch);
        getCursorObjName(j, name);
        textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32(name));
        if (textObj != 0)
            textObj->setVisible(0);
        ch[0]++;
    }
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("cursor_A"));
    if (textObj != 0)
        textObj->setVisible(1);
    setInputText("mypro1");
    textObj = (cUIText*)screen->getObjectByHashName(GetHashValue32("profilename"));
    if (textObj != 0)
        textObj->setAsciiString(mHiScoreName);
}
#endif

//100%
INCLUDE_ASM("fe/festatedebug", cScreenKeyboard_onInput);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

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
    cUIThing* keyObject = (cUIThing*)getObjectByHashName(GetHashValue32(buf));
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
    keyObject = (cUIThing*)getObjectByHashName(GetHashValue32(buf));
    if (keyObject) {
        keyObject->setVisible(1);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatedebug", cFEStateCharSelect_cFEStateCharSelect);
#ifdef SKIP_ASM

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
    cFECustom* mgr = (cFECustom*)mpEngine->mpCustom;
    for (; i < n; i++) {
        mask &= ~mgr->getPlayerCtrlMask((signed char)i);
    }
    mCtrlBits = mask;
}
#endif

