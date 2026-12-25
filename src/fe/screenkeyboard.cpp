#include "vtable.h"
#include "common.h"
#include "online/onlineevent.h"
#include "fe/debuglobbymenus.h"
#include "fe/debugfe.h"
#include "fe/screenkeyboard.h"
#include "ui/uistate.h"
#include "fe/feinput.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "be/beintplayer.h"
#include "be/beintnetwork.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "ui/uigroup.h"
#include "ui/uiscreen.h"
#include "ui/uivector.h"
#include "visualfx/visualeffectsman.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festatecharselect.h"
#include "fe/fecustom.h"
#include "bx/bxutil.h"

//100%
INCLUDE_ASM("fe/screenkeyboard", cScreenKeyboard_cScreenKeyboard1);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned short* tAttrScreen_tAttrScreen(unsigned short* p);
extern "C" int cList_cList(void* p);
extern "C" int cUIThing_cUIThing(void* p, int a1, int a2);

#if RETAIL_VTABLES
/**
 * Constructs an on-screen keyboard (cScreenKeyboard) for a UI state, with its default options.
 *
 * Builds the cUIScreen part like cScreenKeyboard_cScreenKeyboard (list links, cUIScreen_vtbl, tAttrScreen_tAttrScreen
 * at +0x14, the lists at +0x18 and +0xB4, the root group cUIThing_cUIThing at +0x40 with cUIGroup_vtbl), stores @p parentState
 * at +0xD0 and the keyboard vtable cScreenKeyboard_vtbl, then sets the keyboard's fields (On Tour names): mIncludeNumbers
 * (+0xD8), mIncludeShift (+0xDC) and mIncludeSpace (+0xE0) 0, mShiftOn (+0xE4) and mFirstKey (+0xE8) 1, an empty input
 * text (+0xEC), mCursorPos (+0x16C) 0, mCurrentKey (+0x170) 10 (the "A" key) and mMaxChars (+0xD4) 45. No caller of it
 * is known (none in the C sources or the asm).
 *
 * @param parentState  the owning UI state; cScreenKeyboard::pressKey calls its virtual slot 19 after each key press
 * @return @p self
 */
extern "C" void* cScreenKeyboard_cScreenKeyboard1(cScreenKeyboard* self, cUIState* parentState)
{
    self->mpNext = (cListNode*)self;
    self->mpPrev = (cListNode*)self;
    self->mpBuffer = 0;
    self->mpScreenHeader = 0;
    VPTR_OF(cListNode, self) = (void**)cUIScreen_vtbl;
    tAttrScreen_tAttrScreen((unsigned short*)(&self->mAttrScreen));
    cList_cList(&self->mThreads);
    self->mpKeyframeBlock = 0;
    self->mpObjectBlock = 0;
    self->mppObjectList = 0;
    cUIThing_cUIThing(&self->mRootGroup, 0, 0);
    VPTR_OF(cListNode, &self->mRootGroup) = (void**)cUIGroup_vtbl;
    cList_cList(&self->mRootGroup.mList);
    self->mpState = parentState;
    VPTR_OF(cListNode, self) = (void**)cScreenKeyboard_vtbl;
    self->mIncludeNumbers = 0;
    self->mIncludeShift = 0;
    self->mIncludeSpace = 0;
    self->mShiftOn = 1;
    self->mFirstKey = 1;
    self->mCurrentKey = 10;
    self->mMaxChars = 45;
    self->mHiScoreName[0] = 0;
    self->mCursorPos = 0;
    return ((char*)self);
}
#else
/**
 * Constructs an on-screen keyboard for a UI state, with its default options: the cUIScreen part for @p parentState,
 * then no numbers, shift or space keys, shift on, the first key press pending, the cursor on the "A" key, an input text
 * of up to 45 characters, empty, and the cursor at its start. No caller of it is known.
 *
 * @param parentState  the owning UI state; pressKey calls its virtual slot 19 after each key press
 */
cScreenKeyboard::cScreenKeyboard(cUIState* parentState) : cUIScreen(parentState)
{
    mIncludeNumbers = 0;
    mIncludeShift = 0;
    mIncludeSpace = 0;
    mShiftOn = 1;
    mFirstKey = 1;
    mCurrentKey = kKeyFirstLetter;
    mMaxChars = 45;
    mHiScoreName[0] = 0;
    mCursorPos = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", setInputText__15cScreenKeyboardPCc);
#ifdef SKIP_ASM
/**
 * Sets the on-screen keyboard's input text and puts the cursor at its end.
 *
 * Copies @p text into the input buffer at +0xEC (strcpy, no length check) and stores its length in mCursorPos (+0x16C).
 * cScreenKeyboard::initScreenKeyboard calls it with "mypro1".
 *
 * @param text  the new text
 */
void cScreenKeyboard::setInputText(const char* text)
{
    char* buf = mHiScoreName;
    strcpy(buf, text);
    mCursorPos = strlen(buf);
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", kbMoveLeft__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Moves the on-screen keyboard's selection one key left, wrapping within the row.
 *
 * Keys are 4 rows of 10 (0-9 digits, 10-35 A-Z, 36 arrLeft, 37 arrRight, 38 spc, 39 end) in mCurrentKey (+0x170). The
 * first key of a row (0, 10, 20, 30) wraps to the last (+9); from 39 it jumps to 37 when mIncludeSpace (+0xE0) is 0,
 * skipping the space key; otherwise it steps back one. Called by the keyboard's input handler cScreenKeyboard::onInput.
 */
void cScreenKeyboard::kbMoveLeft()
{
    int keyIndex = mCurrentKey;
    if (keyIndex == 0 || keyIndex == kKeysPerRow || keyIndex == 2 * kKeysPerRow || keyIndex == 3 * kKeysPerRow) {
        mCurrentKey += 9;
    } else if (keyIndex == kKeyEnd && mIncludeSpace == 0) {
        mCurrentKey = kKeyRight;
    } else {
        mCurrentKey -= 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", kbMoveRight__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Moves the on-screen keyboard's selection one key right, wrapping within the row.
 *
 * The last key of a row (9, 19, 29, 39) wraps to the first (-9); from 37 it jumps to 39 when mIncludeSpace (+0xE0) is
 * 0, skipping the space key; otherwise mCurrentKey (+0x170) steps forward one. Called by the keyboard's input handler
 * cScreenKeyboard::onInput.
 */
void cScreenKeyboard::kbMoveRight()
{
    int keyIndex = mCurrentKey;
    if (keyIndex == kKeysPerRow - 1 || keyIndex == 2 * kKeysPerRow - 1 || keyIndex == 3 * kKeysPerRow - 1
        || keyIndex == kKeyEnd) {
        mCurrentKey -= 9;
    } else if (keyIndex == kKeyRight && mIncludeSpace == 0) {
        mCurrentKey = kKeyEnd;
    } else {
        mCurrentKey += 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", kbMoveUp__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Moves the on-screen keyboard's selection one row up, wrapping from the top row to the bottom one.
 *
 * From the digit row (0-9) it goes to the bottom row (+30), or to 39 from key 8 when mIncludeSpace (+0xE0) is 0 (key 38
 * is the space). From the A-J row (10-19) with mIncludeNumbers (+0xD8) 0 it skips the hidden digit row and goes to the
 * bottom row (+20), again 39 from key 18 without space. Otherwise mCurrentKey (+0x170) goes up one row (-10). Called by
 * the keyboard's input handler cScreenKeyboard::onInput.
 */
void cScreenKeyboard::kbMoveUp()
{
    int keyIndex = mCurrentKey;
    if (keyIndex >= 0 && keyIndex < 10) {
        if (keyIndex == kKeySpace - 3 * kKeysPerRow && mIncludeSpace == 0) {
            mCurrentKey = kKeyEnd;
        } else {
            mCurrentKey += 30;
        }
    } else if (keyIndex >= 10 && keyIndex < 20 && mIncludeNumbers == 0) {
        if (keyIndex == kKeySpace - 2 * kKeysPerRow && mIncludeSpace == 0) {
            mCurrentKey = kKeyEnd;
        } else {
            mCurrentKey += 20;
        }
    } else {
        mCurrentKey -= 10;
    }
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", kbMoveDown__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Moves the on-screen keyboard's selection one row down, wrapping from the bottom row to the top one.
 *
 * From the bottom row (30-39) it goes to the digit row (-30) when mIncludeNumbers (+0xD8) is set, else to the A-J row
 * (-20). From key 28 with mIncludeSpace (+0xE0) 0 it goes to 39 (skipping the space key 38). Otherwise mCurrentKey
 * (+0x170) goes down one row (+10). Called by the keyboard's input handler cScreenKeyboard::onInput.
 */
void cScreenKeyboard::kbMoveDown()
{
    int keyIndex = mCurrentKey;
    if (keyIndex >= 30 && keyIndex < 40) {
        if (mIncludeNumbers != 0) {
            mCurrentKey = keyIndex - 30;
        } else {
            mCurrentKey = keyIndex - 20;
        }
    } else if (keyIndex == kKeySpace - kKeysPerRow && mIncludeSpace == 0) {
        mCurrentKey = kKeyEnd;
    } else {
        mCurrentKey += 10;
    }
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", toggleShift__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Toggles the on-screen keyboard's shift (mShiftOn, +0xE4), which cScreenKeyboard::pressKey uses to choose upper case.
 *
 * @return the new mShiftOn value
 */
int cScreenKeyboard::toggleShift()
{
    int toggled = mShiftOn ^ 1;
    mShiftOn = toggled;
    return toggled;
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", getPasswordText__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Returns the on-screen keyboard's input text masked as a password: one '*' per character, in the buffer at +0x12C.
 *
 * @return the masked text (+0x12C)
 */
char* cScreenKeyboard::getPasswordText()
{
    int n = strlen(mHiScoreName);
    int i;
    for (i = 0; i < n; i++) {
        mPasswordText[i] = '*';
    }
    mPasswordText[n] = 0;
    return mPasswordText;
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", pressKey__15cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Applies the on-screen keyboard's selected key (mCurrentKey) to the input text mHiScoreName, then notifies the owning
 * state.
 *
 * The digit keys write a digit and the letter keys a letter (lower case unless mShiftOn is set) at mCursorPos;
 * kKeySpace writes a space. kKeyLeft (arrLeft) moves the cursor back one and cuts the text there; kKeyRight (arrRight)
 * moves it forward one and writes a terminator at the new place. Moving forward stops below mMaxChars. Finally the
 * owner state (mpState) gets an onWidgetEvent with no widget and kONKEYBOARDEND for kKeyEnd or kONKEYBOARDKEY for any
 * other key. Called by the keyboard's input handler onInput.
 *
 * Likely bugs: the digit and space keys do not write a terminator after the new character (the letter keys do), so
 * characters cut off by arrLeft come back after typing a digit or a space; arrRight at the end of the text leaves the
 * old terminator in place, so what is typed after it is hidden.
 */
void cScreenKeyboard::pressKey()
{
    int k = mCurrentKey;
    if (k >= 0 && k < kKeyFirstLetter) {
        mHiScoreName[mCursorPos] = mCurrentKey + '0';
        if (mCursorPos + 1 < mMaxChars)
            mCursorPos = mCursorPos + 1;
    } else if (k >= kKeyFirstLetter && k < kKeyLeft) {
        int letterBase = !mShiftOn ? 'a' : 'A';
        mHiScoreName[mCursorPos] = letterBase + (mCurrentKey - kKeyFirstLetter);
        if (mCursorPos + 1 < mMaxChars)
            mCursorPos = mCursorPos + 1;
        mHiScoreName[mCursorPos] = 0;
    } else if (k == kKeyLeft) {
        if (mCursorPos > 0)
            mCursorPos = mCursorPos - 1;
        mHiScoreName[mCursorPos] = 0;
    } else if (k == kKeyRight) {
        if (mCursorPos + 1 < mMaxChars)
            mCursorPos = mCursorPos + 1;
        mHiScoreName[mCursorPos] = 0;
    } else if (k == kKeySpace) {
        mHiScoreName[mCursorPos] = ' ';
        if (mCursorPos + 1 < mMaxChars)
            mCursorPos = mCursorPos + 1;
    }
    if (mCurrentKey == kKeyEnd)
        mpState->onWidgetEvent(0, cUIState::kONKEYBOARDEND);
    else
        mpState->onWidgetEvent(0, cUIState::kONKEYBOARDKEY);
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", getKeyObjName__15cScreenKeyboardiPc);
#ifdef SKIP_ASM
struct sStr10 { char c[10]; };
extern sStr10 str_keyboard;

/**
 * Builds the UI object name of a keyboard key: "keyboard_" plus the key's label.
 *
 * Starts @p dst with "keyboard_" (str_keyboard) and appends the digit for 0-9, the upper-case letter for 10-35, or
 * "arrLeft", "arrRight", "spc" or "end" for 36..39; other values leave just the prefix.
 * cScreenKeyboard::initScreenKeyboard uses it to find the key objects.
 *
 * @param keyIndex  key index (0-39)
 * @param dst  output buffer (at least 18 bytes)
 */
void cScreenKeyboard::getKeyObjName(int keyIndex, char* dst)
{
    char buf[2];
    *(sStr10*)dst = str_keyboard;
    if (keyIndex < 10) {
        buf[0] = keyIndex + '0';
        buf[1] = 0;
        strcat(dst, buf);
    } else if (keyIndex < 36) {
        buf[0] = keyIndex + 'A' - 10;
        buf[1] = 0;
        strcat(dst, buf);
    } else if (keyIndex == kKeyLeft) {
        strcat(dst, "arrLeft");
    } else if (keyIndex == kKeyRight) {
        strcat(dst, "arrRight");
    } else if (keyIndex == kKeySpace) {
        strcat(dst, "spc");
    } else if (keyIndex == kKeyEnd) {
        strcat(dst, "end");
    }
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", getCursorObjName__15cScreenKeyboardiPc);
#ifdef SKIP_ASM
struct sStr8 { char c[8]; };
extern char str_cursor[];

/**
 * Builds the UI object name of a keyboard key's cursor: "cursor_" plus the key's label.
 *
 * Starts @p dst with "cursor_" (str_cursor) and appends the digit for 0-9, the upper-case letter for 10-35, or
 * "arrLeft", "arrRight", "spc" or "end" for 36..39. The keyboard's input handler cScreenKeyboard::onInput uses it to hide the old
 * cursor and show the new one; cScreenKeyboard::initScreenKeyboard to hide every cursor but the one on "A".
 *
 * @param keyIndex  key index (0-39)
 * @param dst  output buffer (at least 16 bytes)
 */
void cScreenKeyboard::getCursorObjName(int keyIndex, char* dst)
{
    char buf[2];
    *(sStr8*)dst = *(sStr8*)str_cursor;
    if (keyIndex < 10) {
        buf[0] = keyIndex + '0';
        buf[1] = 0;
        strcat(dst, buf);
    } else if (keyIndex < 36) {
        buf[0] = keyIndex + 'A' - 10;
        buf[1] = 0;
        strcat(dst, buf);
    } else if (keyIndex == kKeyLeft) {
        strcat(dst, "arrLeft");
    } else if (keyIndex == kKeyRight) {
        strcat(dst, "arrRight");
    } else if (keyIndex == kKeySpace) {
        strcat(dst, "spc");
    } else if (keyIndex == kKeyEnd) {
        strcat(dst, "end");
    }
}
#endif

//100%
INCLUDE_ASM("fe/screenkeyboard", initScreenKeyboard__15cScreenKeyboardP9cUIScreen);
#ifdef SKIP_ASM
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
INCLUDE_ASM("fe/screenkeyboard", onInput__15cScreenKeyboardPC8cUIInput);
#ifdef SKIP_ASM
/**
 * Handles one input event on the on-screen debug keyboard: moves the key cursor or presses the highlighted key, and
 * moves the highlight to match.
 *
 * Before acting, it builds the highlighted key's object name for the current key index (mCurrentKey) with
 * getCursorObjName() and hides that screen object (found with cUIScreen::getObjectByHashName()); after acting it does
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
